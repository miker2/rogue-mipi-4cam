// SPDX-License-Identifier: Apache-2.0
/*
 * dual_imu_reader.c
 *
 * Low-latency userspace dual TDK ICM-45686 reader for rogue-mipi-4cam Rev B
 * on Connect Tech Rogue AGX202 + Jetson AGX Orin (JetPack 7.x / Linux 6.8+).
 *
 * Zero external library dependencies: uses kernel <linux/spi/spidev.h> and
 * <linux/gpio.h> chardev v2 ioctls (hardware/IRQ CLOCK_MONOTONIC timestamps).
 *
 * Hardware serialization:
 *   Both /dev/spidevX.0 (U10, CAM_SPI_CS0) and /dev/spidevX.1 (J8, CAM_INT3)
 *   share CAM_SPI with cs-gpios configured in tegra234-rogue-mipi-4cam-imu-spidev.dts.
 *   Each SPI_IOC_MESSAGE is serialized by the kernel SPI controller mutex, and
 *   CAM_INT3 automatically tri-states U11 Bank 2 (external MISO) when HIGH.
 */

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <linux/gpio.h>
#include <linux/spi/spidev.h>
#include <poll.h>
#include <sched.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#include "icm45686_regs.h"

static volatile sig_atomic_t g_stop = 0;

static void on_signal(int sig)
{
	(void)sig;
	g_stop = 1;
}

static uint64_t ts_to_ns(const struct timespec *ts)
{
	return (uint64_t)ts->tv_sec * 1000000000ULL + (uint64_t)ts->tv_nsec;
}

static void add_ns(struct timespec *t, uint64_t ns)
{
	t->tv_sec  += (time_t)(ns / 1000000000ULL);
	t->tv_nsec += (long)(ns % 1000000000ULL);
	if (t->tv_nsec >= 1000000000L) {
		t->tv_nsec -= 1000000000L;
		t->tv_sec  += 1;
	}
}

static uint64_t monotonic_ns(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts_to_ns(&ts);
}

static void sleep_ms(long ms)
{
	struct timespec ts = { .tv_sec = ms / 1000, .tv_nsec = (ms % 1000) * 1000000L };
	nanosleep(&ts, NULL);
}

static void sleep_us(long us)
{
	struct timespec ts = { .tv_sec = us / 1000000L, .tv_nsec = (us % 1000000L) * 1000L };
	nanosleep(&ts, NULL);
}

#define ICM45686_FIFO_MAX_BURST_PKTS 128U
#define ICM45686_FIFO_MAX_BURST_BYTES (ICM45686_FIFO_MAX_BURST_PKTS * ICM45686_FIFO_PKT16_LEN)

static uint8_t g_spi_tx[1U + ICM45686_FIFO_MAX_BURST_BYTES];
static uint8_t g_spi_rx[1U + ICM45686_FIFO_MAX_BURST_BYTES];

struct imu_dev {
	const char *name;
	const char *spi_path;
	uint32_t    speed_hz;
	int         spi_fd;
	int         int_fd;
	bool        enabled;
	enum icm45686_accel_fs accel_fs;
	enum icm45686_gyro_fs  gyro_fs;
	enum icm45686_odr      odr;
};

struct config {
	const char *spi0_path;
	const char *spi1_path;
	uint32_t    spi0_hz;
	uint32_t    spi1_hz;
	const char *int1_chip;
	uint32_t    int1_line;
	const char *int2_chip;
	uint32_t    int2_line;
	const char *fsync_chip;
	uint32_t    fsync_line;
	const char *out_path;
	uint64_t    max_samples;
	enum icm45686_odr odr;
	uint16_t    watermark;
	double      poll_hz;
	bool        drdy_mode;
	bool        dual;
	bool        probe_only;
	bool        mock_test;
	bool        use_fsync_mon;
	bool        big_endian;
	bool        rt_sched;
};

static int spi_open_cfg(const char *path, uint32_t speed_hz)
{
	int fd = open(path, O_RDWR);
	if (fd < 0) {
		fprintf(stderr, "ERROR: open(%s): %s\n", path, strerror(errno));
		return -1;
	}
	uint8_t mode = SPI_MODE_0;
	uint8_t bits = 8;
	if (ioctl(fd, SPI_IOC_WR_MODE, &mode) < 0 ||
	    ioctl(fd, SPI_IOC_WR_BITS_PER_WORD, &bits) < 0 ||
	    ioctl(fd, SPI_IOC_WR_MAX_SPEED_HZ, &speed_hz) < 0) {
		fprintf(stderr, "ERROR: spi ioctl setup(%s): %s\n", path, strerror(errno));
		close(fd);
		return -1;
	}
	return fd;
}

static int spi_read_burst(int fd, uint32_t speed_hz, uint8_t reg, uint8_t *out, size_t len)
{
	if (len > ICM45686_FIFO_MAX_BURST_BYTES) {
		return -EINVAL;
	}
	g_spi_tx[0] = (uint8_t)(ICM45686_SPI_READ_BIT | (reg & 0x7FU));
	memset(&g_spi_tx[1], 0, len);

	struct spi_ioc_transfer tr = {
		.tx_buf = (uintptr_t)g_spi_tx,
		.rx_buf = (uintptr_t)g_spi_rx,
		.len = (uint32_t)(len + 1U),
		.speed_hz = speed_hz,
		.bits_per_word = 8,
	};
	if (ioctl(fd, SPI_IOC_MESSAGE(1), &tr) < 0) {
		return -errno;
	}
	memcpy(out, &g_spi_rx[1], len);
	return 0;
}

static int spi_read_regs(int fd, uint32_t speed_hz, uint8_t reg, uint8_t *out, size_t len)
{
	return spi_read_burst(fd, speed_hz, reg, out, len);
}

static int spi_write_reg(int fd, uint32_t speed_hz, uint8_t reg, uint8_t val)
{
	uint8_t tx[2] = { (uint8_t)(reg & 0x7FU), val };
	uint8_t rx[2] = { 0, 0 };
	struct spi_ioc_transfer tr = {
		.tx_buf = (uintptr_t)tx,
		.rx_buf = (uintptr_t)rx,
		.len = 2,
		.speed_hz = speed_hz,
		.bits_per_word = 8,
	};
	if (ioctl(fd, SPI_IOC_MESSAGE(1), &tr) < 0) {
		return -errno;
	}
	return 0;
}

static int icm45686_wait_ireg_done(int fd, uint32_t speed_hz)
{
	for (int attempt = 0; attempt < 10; attempt++) {
		uint8_t misc2 = 0;
		int rc = spi_read_regs(fd, speed_hz, ICM45686_REG_MISC2, &misc2, 1);
		if (rc < 0) {
			return rc;
		}
		if (misc2 & ICM45686_MISC2_IREG_DONE) {
			return 0;
		}
		sleep_us(10);
	}
	return -ETIMEDOUT;
}

/* Indirect register write: single burst [0x7C, addr_hi, addr_lo, val] per DS-000577 */
static int icm45686_ireg_write(int fd, uint32_t speed_hz, uint16_t addr, uint8_t val)
{
	uint8_t tx[4] = {
		(uint8_t)(ICM45686_REG_IREG_ADDR_15_8 & 0x7FU),
		(uint8_t)((addr >> 8) & 0xFFU),
		(uint8_t)(addr & 0xFFU),
		val
	};
	uint8_t rx[4] = { 0 };
	struct spi_ioc_transfer tr = {
		.tx_buf = (uintptr_t)tx,
		.rx_buf = (uintptr_t)rx,
		.len = 4,
		.speed_hz = speed_hz,
		.bits_per_word = 8,
	};
	if (ioctl(fd, SPI_IOC_MESSAGE(1), &tr) < 0) {
		return -errno;
	}
	return icm45686_wait_ireg_done(fd, speed_hz);
}

/* Indirect register read: burst address [0x7C, addr_hi, addr_lo], wait done, read 0x7E */
static int icm45686_ireg_read(int fd, uint32_t speed_hz, uint16_t addr, uint8_t *out)
{
	uint8_t tx[3] = {
		(uint8_t)(ICM45686_REG_IREG_ADDR_15_8 & 0x7FU),
		(uint8_t)((addr >> 8) & 0xFFU),
		(uint8_t)(addr & 0xFFU)
	};
	uint8_t rx[3] = { 0 };
	struct spi_ioc_transfer tr = {
		.tx_buf = (uintptr_t)tx,
		.rx_buf = (uintptr_t)rx,
		.len = 3,
		.speed_hz = speed_hz,
		.bits_per_word = 8,
	};
	if (ioctl(fd, SPI_IOC_MESSAGE(1), &tr) < 0) {
		return -errno;
	}
	int rc = icm45686_wait_ireg_done(fd, speed_hz);
	if (rc < 0) {
		return rc;
	}
	return spi_read_regs(fd, speed_hz, ICM45686_REG_IREG_DATA, out, 1);
}

static int gpio_open_edge_irq(const char *chip_path, uint32_t line_offset, const char *consumer)
{
	int chip_fd = open(chip_path, O_RDONLY);
	if (chip_fd < 0) {
		fprintf(stderr, "ERROR: open(%s): %s\n", chip_path, strerror(errno));
		return -1;
	}

	struct gpio_v2_line_request req;
	memset(&req, 0, sizeof(req));
	req.offsets[0] = line_offset;
	req.num_lines = 1;
	req.config.flags = GPIO_V2_LINE_FLAG_INPUT | GPIO_V2_LINE_FLAG_EDGE_RISING;
	strncpy(req.consumer, consumer, sizeof(req.consumer) - 1);

	if (ioctl(chip_fd, GPIO_V2_GET_LINE_IOCTL, &req) < 0) {
		fprintf(stderr, "ERROR: GPIO_V2_GET_LINE_IOCTL(%s line %u): %s\n",
			chip_path, line_offset, strerror(errno));
		close(chip_fd);
		return -1;
	}
	close(chip_fd);

	int flags = fcntl(req.fd, F_GETFL, 0);
	if (flags >= 0) {
		(void)fcntl(req.fd, F_SETFL, flags | O_NONBLOCK);
	}
	return req.fd;
}

static int icm45686_probe(struct imu_dev *imu)
{
	uint8_t who = 0;
	int rc = spi_read_regs(imu->spi_fd, imu->speed_hz, ICM45686_REG_WHO_AM_I, &who, 1);
	if (rc < 0) {
		fprintf(stderr, "ERROR: [%s] WHO_AM_I read failed: %s\n", imu->name, strerror(-rc));
		return rc;
	}
	if (who != ICM45686_WHO_AM_I_VALUE) {
		fprintf(stderr, "ERROR: [%s] WHO_AM_I mismatch: got 0x%02X, expected 0x%02X\n",
			imu->name, who, ICM45686_WHO_AM_I_VALUE);
		return -ENODEV;
	}
	fprintf(stderr, "OK: [%s] %s WHO_AM_I = 0x%02X (ICM-45686 verified)\n",
		imu->name, imu->spi_path, who);
	return 0;
}

static int icm45686_init(struct imu_dev *imu, const struct config *cfg)
{
	int rc = spi_write_reg(imu->spi_fd, imu->speed_hz, ICM45686_REG_MISC2, ICM45686_MISC2_SOFT_RST);
	if (rc < 0) {
		return rc;
	}
	sleep_ms(5);

	rc = icm45686_probe(imu);
	if (rc < 0) {
		return rc;
	}

	if (cfg->big_endian) {
		rc = spi_write_reg(imu->spi_fd, imu->speed_hz,
				   ICM45686_REG_SREG_CTRL, ICM45686_SREG_DATA_BIG_ENDIAN_BIT);
		if (rc < 0) {
			return rc;
		}
	}

	/* Configure FSR + ODR BEFORE enabling sensors in PWR_MGMT0 */
	rc = spi_write_reg(imu->spi_fd, imu->speed_hz, ICM45686_REG_ACCEL_CONFIG0,
			   ICM45686_PACK_CFG0(imu->accel_fs, imu->odr));
	if (rc < 0) {
		return rc;
	}
	rc = spi_write_reg(imu->spi_fd, imu->speed_hz, ICM45686_REG_GYRO_CONFIG0,
			   ICM45686_PACK_CFG0(imu->gyro_fs, imu->odr));
	if (rc < 0) {
		return rc;
	}

	/* Pin 9 -> FSYNC input (NEVER 32 kHz CLKIN on Rev B shared FSYNC1!) */
	rc = spi_write_reg(imu->spi_fd, imu->speed_hz,
			   ICM45686_REG_IOC_PAD_SCENARIO_OVRD, ICM45686_PAD_OVRD_INT2_FSYNC);
	if (rc < 0) {
		return rc;
	}

	/* Enable hardware Timestamp & FSYNC delta engine (RMW SMC_CONTROL_0 @ 0xA258
	 * to preserve existing bits — DS-000577 reset value errata is 0x60, not 0x10). */
	uint8_t smc0 = 0;
	rc = icm45686_ireg_read(imu->spi_fd, imu->speed_hz, ICM45686_IREG_SMC_CONTROL_0, &smc0);
	if (rc < 0) {
		fprintf(stderr, "ERROR: [%s] SMC_CONTROL_0 read failed: %s\n", imu->name, strerror(-rc));
		return rc;
	}
	smc0 |= (uint8_t)(ICM45686_SMC_TMST_EN | ICM45686_SMC_TMST_FSYNC_EN);
	rc = icm45686_ireg_write(imu->spi_fd, imu->speed_hz, ICM45686_IREG_SMC_CONTROL_0, smc0);
	if (rc < 0) {
		fprintf(stderr, "ERROR: [%s] SMC_CONTROL_0 write failed: %s\n", imu->name, strerror(-rc));
		return rc;
	}

	/* INT1 push-pull, pulsed, active-high */
	rc = spi_write_reg(imu->spi_fd, imu->speed_hz,
			   ICM45686_REG_INT1_CONFIG2, ICM45686_INT1_CFG2_PP_PULSE_HIGH);
	if (rc < 0) {
		return rc;
	}

	if (!cfg->drdy_mode) {
		/* Configure 8 KB hardware FIFO in 16-byte packet mode with watermark IRQ.
		 * Note: watermark threshold registers are in PACKETS (not bytes). */
		uint8_t cfg2_base = (uint8_t)(ICM45686_FIFO_CFG2_RESET_BASE | ICM45686_FIFO_WM_GT_TH);

		rc = spi_write_reg(imu->spi_fd, imu->speed_hz, ICM45686_REG_FIFO_CONFIG0,
				   (uint8_t)(ICM45686_FIFO_MODE_BYPASS | ICM45686_FIFO_DEPTH_8K));
		if (rc < 0) return rc;

		rc = spi_write_reg(imu->spi_fd, imu->speed_hz, ICM45686_REG_FIFO_CONFIG1_0,
				   (uint8_t)(cfg->watermark & 0xFFU));
		if (rc < 0) return rc;
		rc = spi_write_reg(imu->spi_fd, imu->speed_hz, ICM45686_REG_FIFO_CONFIG1_1,
				   (uint8_t)((cfg->watermark >> 8) & 0xFFU));
		if (rc < 0) return rc;

		rc = spi_write_reg(imu->spi_fd, imu->speed_hz, ICM45686_REG_FIFO_CONFIG2, cfg2_base);
		if (rc < 0) return rc;

		rc = spi_write_reg(imu->spi_fd, imu->speed_hz, ICM45686_REG_FIFO_CONFIG3,
				   ICM45686_FIFO_CFG3_ACCEL_GYRO_16B);
		if (rc < 0) return rc;

		rc = spi_write_reg(imu->spi_fd, imu->speed_hz, ICM45686_REG_FIFO_CONFIG4,
				   ICM45686_FIFO_TMST_FSYNC_EN);
		if (rc < 0) return rc;

		/* Flush stale FIFO pointers before enabling Stream mode */
		rc = spi_write_reg(imu->spi_fd, imu->speed_hz, ICM45686_REG_FIFO_CONFIG2,
				   (uint8_t)(cfg2_base | ICM45686_FIFO_FLUSH));
		if (rc < 0) return rc;

		rc = spi_write_reg(imu->spi_fd, imu->speed_hz, ICM45686_REG_FIFO_CONFIG0,
				   (uint8_t)(ICM45686_FIFO_MODE_STREAM | ICM45686_FIFO_DEPTH_8K));
		if (rc < 0) return rc;

		if (cfg->poll_hz > 0.0) {
			/* Disable INT1 pin interrupts completely for zero-IRQ timer-paced draining */
			rc = spi_write_reg(imu->spi_fd, imu->speed_hz, ICM45686_REG_INT1_CONFIG0, 0x00U);
			if (rc < 0) return rc;

			fprintf(stderr, "OK: [%s] zero-IRQ FIFO poll mode @ %.0f Hz ODR, drained at %.1f Hz\n",
				imu->name, icm45686_odr_to_hz(imu->odr), cfg->poll_hz);
		} else {
			rc = spi_write_reg(imu->spi_fd, imu->speed_hz,
					   ICM45686_REG_INT1_CONFIG0, ICM45686_INT1_EN_FIFO_THS);
			if (rc < 0) return rc;

			fprintf(stderr, "OK: [%s] FIFO mode @ %.0f Hz, watermark=%u pkts (~%.1f IRQs/s)\n",
				imu->name, icm45686_odr_to_hz(imu->odr), cfg->watermark,
				icm45686_odr_to_hz(imu->odr) / (double)cfg->watermark);
		}
	} else {
		rc = spi_write_reg(imu->spi_fd, imu->speed_hz,
				   ICM45686_REG_INT1_CONFIG0, ICM45686_INT1_EN_DRDY);
		if (rc < 0) return rc;

		fprintf(stderr, "OK: [%s] legacy DRDY mode @ %.0f Hz (1 IRQ/sample)\n",
			imu->name, icm45686_odr_to_hz(imu->odr));
	}

	/* Enable Accel + Gyro in Low-Noise (LN) mode */
	rc = spi_write_reg(imu->spi_fd, imu->speed_hz,
			   ICM45686_REG_PWR_MGMT0, ICM45686_PWR_ACCEL_LN_GYRO_LN);
	if (rc < 0) {
		return rc;
	}
	sleep_ms(35); /* gyro/accel LN startup settling */
	return 0;
}

static void write_csv_header(FILE *fp)
{
	fprintf(fp, "imu,sample_mono_ns,hw_fsync_tag,hw_tmst_or_fsync,fsync_seq,dt_since_fsync_ns,ax_mps2,ay_mps2,az_mps2,gx_rads,gy_rads,gz_rads,temp_c\n");
}

static void write_csv_row(FILE *fp, const char *imu_name, uint64_t sample_ns,
			  bool hw_fsync_tag, uint16_t hw_tmst_or_fsync,
			  uint64_t fsync_seq, int64_t dt_fsync_ns,
			  const struct icm45686_sample *s)
{
	fprintf(fp, "%s,%llu,%d,%u,%llu,%lld,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.3f\n",
		imu_name,
		(unsigned long long)sample_ns,
		hw_fsync_tag ? 1 : 0,
		(unsigned)hw_tmst_or_fsync,
		(unsigned long long)fsync_seq,
		(long long)dt_fsync_ns,
		s->ax_mps2, s->ay_mps2, s->az_mps2,
		s->gx_rads, s->gy_rads, s->gz_rads,
		s->temp_c);
}

static uint64_t backdate_sample_ns(uint64_t irq_ns, uint32_t total_pkts, uint32_t idx, uint64_t period_ns)
{
	uint64_t offset = (uint64_t)(total_pkts - 1U - idx) * period_ns;
	return (irq_ns > offset) ? (irq_ns - offset) : 0ULL;
}

static int drain_imu_fifo(struct imu_dev *imu, const struct config *cfg, FILE *fp,
			  uint64_t irq_ns, uint64_t fsync_seq, uint64_t last_fsync_ns,
			  uint64_t *total_samples)
{
	uint8_t cnt_buf[2] = {0};
	int rc = spi_read_regs(imu->spi_fd, imu->speed_hz, ICM45686_REG_FIFO_COUNT_0, cnt_buf, 2);
	if (rc < 0) {
		return rc;
	}
	/* ICM-45686 FIFO_COUNT reports PACKETS (not bytes) in packet mode. */
	uint16_t pkt_count = icm45686_unpack_u16(cnt_buf, cfg->big_endian);
	if (pkt_count == 0) {
		return 0;
	}

	const uint64_t period_ns = (uint64_t)(1000000000.0 / icm45686_odr_to_hz(imu->odr));
	uint8_t fifo_buf[ICM45686_FIFO_MAX_BURST_BYTES];
	uint32_t read_so_far = 0;

	while (read_so_far < pkt_count && (!cfg->max_samples || *total_samples < cfg->max_samples)) {
		uint32_t batch = (uint32_t)(pkt_count - read_so_far);
		if (batch > ICM45686_FIFO_MAX_BURST_PKTS) {
			batch = ICM45686_FIFO_MAX_BURST_PKTS;
		}
		rc = spi_read_burst(imu->spi_fd, imu->speed_hz, ICM45686_REG_FIFO_DATA,
				    fifo_buf, batch * ICM45686_FIFO_PKT16_LEN);
		if (rc < 0) {
			return rc;
		}

		for (uint32_t j = 0; j < batch; j++) {
			if (cfg->max_samples && *total_samples >= cfg->max_samples) {
				break;
			}
			const uint8_t *p = &fifo_buf[j * ICM45686_FIFO_PKT16_LEN];
			struct icm45686_fifo_pkt16 pkt;
			if (!icm45686_parse_fifo_pkt16(p, cfg->big_endian,
						       imu->accel_fs, imu->gyro_fs, &pkt)) {
				fprintf(stderr, "WARN: [%s] dropped FIFO pkt with header 0x%02X\n",
					imu->name, p[0]);
				continue;
			}
			uint64_t sample_ns = backdate_sample_ns(irq_ns, pkt_count, read_so_far + j, period_ns);
			int64_t dt_fsync = last_fsync_ns ? (int64_t)(sample_ns - last_fsync_ns) : -1;
			write_csv_row(fp, imu->name, sample_ns, pkt.fsync_tagged,
				      pkt.tmst_or_fsync_raw, fsync_seq, dt_fsync, &pkt.sample);
			(*total_samples)++;
		}
		read_so_far += batch;
	}
	return 0;
}

static void put_i16(uint8_t *p, int16_t v, bool big_endian)
{
	uint16_t u = (uint16_t)v;
	if (big_endian) {
		p[0] = (uint8_t)((u >> 8) & 0xFFU);
		p[1] = (uint8_t)(u & 0xFFU);
	} else {
		p[0] = (uint8_t)(u & 0xFFU);
		p[1] = (uint8_t)((u >> 8) & 0xFFU);
	}
}

static int run_mock_test(FILE *fp, const struct config *cfg)
{
	const uint64_t target = cfg->max_samples ? cfg->max_samples : 16;
	const uint32_t wm = cfg->watermark;
	const double odr_hz = icm45686_odr_to_hz(cfg->odr);
	const uint64_t period_ns = (uint64_t)(1000000000.0 / odr_hz);
	const uint64_t fsync_stride = (uint64_t)(odr_hz / 30.0) ? (uint64_t)(odr_hz / 30.0) : 1ULL;
	const uint64_t t0 = monotonic_ns();
	const int n_imus = cfg->dual ? 2 : 1;

	uint64_t emitted = 0;
	uint64_t fsync_seq = 0;
	uint64_t last_fsync_ns = 0;
	uint64_t imu_idx[2] = { 0, 0 };
	uint64_t batch_num = 0;
	double   poll_accum = 0.0;
	uint64_t tick_ns = (cfg->poll_hz > 0.0)
		? (uint64_t)(1000000000.0 / cfg->poll_hz)
		: ((uint64_t)wm * period_ns);

	write_csv_header(fp);

	while (emitted < target) {
		uint32_t pkts = wm;
		if (cfg->poll_hz > 0.0) {
			poll_accum += odr_hz / cfg->poll_hz;
			pkts = (uint32_t)poll_accum;
			poll_accum -= (double)pkts;
		}
		uint64_t irq_ns = t0 + (batch_num + 1ULL) * tick_ns;
		batch_num++;
		if (pkts == 0) {
			continue;
		}
		for (int m = 0; m < n_imus && emitted < target; m++) {
			const char *name = (m == 0) ? "imu0_u10" : "imu1_j8";
			for (uint32_t j = 0; j < pkts && emitted < target; j++) {
				uint64_t sidx = imu_idx[m]++;
				uint64_t sample_ns = backdate_sample_ns(irq_ns, pkts, j, period_ns);
				bool tagged = (sidx % fsync_stride) == 0;
				uint16_t tmst_val = tagged
					? 125U /* simulated FSYNC-to-ODR delta (us) */
					: (uint16_t)((sidx * (uint64_t)(1000000.0 / odr_hz)) & 0xFFFFU);
				if (m == 0 && tagged) {
					fsync_seq++;
					last_fsync_ns = (sample_ns > 125000ULL) ? (sample_ns - 125000ULL) : sample_ns;
				}

				uint8_t raw[ICM45686_FIFO_PKT16_LEN] = {0};
				raw[0] = (uint8_t)(ICM45686_FIFO_HDR_16B_EXPECT | (tagged ? ICM45686_FIFO_HDR_FSYNC_TAG : 0U));
				put_i16(&raw[5], 2048, cfg->big_endian); /* az = +1g @ 16g */
				put_i16(&raw[7], (int16_t)(sidx * 10U), cfg->big_endian);
				raw[13] = (uint8_t)(int8_t)0; /* 25.0 C */
				put_i16(&raw[14], (int16_t)tmst_val, cfg->big_endian);

				struct icm45686_fifo_pkt16 pkt;
				if (!icm45686_parse_fifo_pkt16(raw, cfg->big_endian,
							       ICM45686_ACCEL_FS_16G,
							       ICM45686_GYRO_FS_2000DPS, &pkt)) {
					return 1;
				}
				int64_t dt_fsync = last_fsync_ns ? (int64_t)(sample_ns - last_fsync_ns) : -1;
				write_csv_row(fp, name, sample_ns, pkt.fsync_tagged,
					      pkt.tmst_or_fsync_raw, fsync_seq, dt_fsync, &pkt.sample);
				emitted++;
			}
		}
	}
	fflush(fp);
	return 0;
}

static void usage(const char *prog)
{
	fprintf(stderr,
		"Usage: %s [options]\n"
		"  --spi0 PATH         Onboard U10 spidev (default: /dev/spidev1.0)\n"
		"  --spi1 PATH         External J8 spidev (default: /dev/spidev1.1)\n"
		"  --spi0-hz HZ        SPI0 clock Hz (default: 24000000)\n"
		"  --spi1-hz HZ        SPI1 clock Hz (default: 12000000)\n"
		"  --odr HZ            ODR: 50,100,200,400,800,1600,3200,6400 (default: 1600)\n"
		"  --watermark N       FIFO watermark in packets 1..128 (default: 16 -> 100 IRQs/s @ 1600 Hz)\n"
		"  --poll-hz HZ        Zero-IRQ timer-paced FIFO drain (e.g. --odr 3200 --poll-hz 1000 --rt\n"
		"                      for 1 kHz closed-loop control with < 0.3125 ms sensor age)\n"
		"  --drdy-mode         Use legacy per-sample UI DRDY IRQ instead of FIFO watermark\n"
		"  --int1 CHIP:LINE    U10 INT1 gpiochip:line (e.g. /dev/gpiochip0:134)\n"
		"  --int2 CHIP:LINE    J8  INT  gpiochip:line\n"
		"  --fsync CHIP:LINE   Optional FSYNC1 edge monitor gpiochip:line\n"
		"  --single            Read onboard U10 only (skip J8)\n"
		"  --out FILE          CSV output path (default: stdout)\n"
		"  --count N           Stop after N total IMU samples (0 = unlimited)\n"
		"  --big-endian        Enable SREG_DATA_ENDIAN_SEL=1 (default: little-endian)\n"
		"  --rt                Request SCHED_FIFO priority 80\n"
		"  --probe-only        Only verify WHO_AM_I == 0xE9 on configured IMUs\n"
		"  --mock-test         Run offline 16-byte FIFO parser/CSV self-test without hardware\n",
		prog);
}

static bool parse_chip_line(const char *arg, const char **chip, uint32_t *line)
{
	const char *colon = strchr(arg, ':');
	if (!colon || colon == arg || colon[1] == '\0') {
		return false;
	}
	size_t clen = (size_t)(colon - arg);
	char *dup = strndup(arg, clen);
	if (!dup) {
		return false;
	}
	char *end = NULL;
	unsigned long val = strtoul(colon + 1, &end, 10);
	if (!end || *end != '\0') {
		free(dup);
		return false;
	}
	*chip = dup;
	*line = (uint32_t)val;
	return true;
}

int main(int argc, char **argv)
{
	struct config cfg = {
		.spi0_path = "/dev/spidev1.0",
		.spi1_path = "/dev/spidev1.1",
		.spi0_hz   = 24000000U,
		.spi1_hz   = 12000000U,
		.odr       = ICM45686_ODR_1600HZ,
		.watermark = 16U,
		.drdy_mode = false,
		.dual      = true,
	};

	static const struct option opts[] = {
		{ "spi0",       required_argument, NULL, 'a' },
		{ "spi1",       required_argument, NULL, 'b' },
		{ "spi0-hz",    required_argument, NULL, 'A' },
		{ "spi1-hz",    required_argument, NULL, 'B' },
		{ "odr",        required_argument, NULL, 'O' },
		{ "watermark",  required_argument, NULL, 'W' },
		{ "poll-hz",    required_argument, NULL, 'P' },
		{ "drdy-mode",  no_argument,       NULL, 'D' },
		{ "int1",       required_argument, NULL, '1' },
		{ "int2",       required_argument, NULL, '2' },
		{ "fsync",      required_argument, NULL, 'f' },
		{ "single",     no_argument,       NULL, 's' },
		{ "out",        required_argument, NULL, 'o' },
		{ "count",      required_argument, NULL, 'n' },
		{ "big-endian", no_argument,       NULL, 'E' },
		{ "rt",         no_argument,       NULL, 'r' },
		{ "probe-only", no_argument,       NULL, 'p' },
		{ "mock-test",  no_argument,       NULL, 'm' },
		{ "help",       no_argument,       NULL, 'h' },
		{ NULL, 0, NULL, 0 }
	};

	int opt;
	while ((opt = getopt_long(argc, argv, "h", opts, NULL)) != -1) {
		switch (opt) {
		case 'a': cfg.spi0_path = optarg; break;
		case 'b': cfg.spi1_path = optarg; break;
		case 'A': cfg.spi0_hz = (uint32_t)strtoul(optarg, NULL, 10); break;
		case 'B': cfg.spi1_hz = (uint32_t)strtoul(optarg, NULL, 10); break;
		case 'O': {
			unsigned long hz = strtoul(optarg, NULL, 10);
			if (!icm45686_parse_odr_hz(hz, &cfg.odr)) {
				fprintf(stderr, "ERROR: unsupported --odr %lu (valid: 50,100,200,400,800,1600,3200,6400)\n", hz);
				return 2;
			}
			break;
		}
		case 'W': {
			unsigned long wm = strtoul(optarg, NULL, 10);
			if (wm < 1 || wm > ICM45686_FIFO_MAX_BURST_PKTS) {
				fprintf(stderr, "ERROR: --watermark must be 1..%u packets\n", ICM45686_FIFO_MAX_BURST_PKTS);
				return 2;
			}
			cfg.watermark = (uint16_t)wm;
			break;
		}
		case 'P': {
			char *end = NULL;
			double hz = strtod(optarg, &end);
			if (!end || *end != '\0' || !(hz > 0.0) || hz > 10000.0) {
				fprintf(stderr, "ERROR: --poll-hz must be in (0, 10000]\n");
				return 2;
			}
			cfg.poll_hz = hz;
			break;
		}
		case 'D': cfg.drdy_mode = true; break;
		case '1':
			if (!parse_chip_line(optarg, &cfg.int1_chip, &cfg.int1_line)) {
				usage(argv[0]); return 2;
			}
			break;
		case '2':
			if (!parse_chip_line(optarg, &cfg.int2_chip, &cfg.int2_line)) {
				usage(argv[0]); return 2;
			}
			break;
		case 'f':
			if (!parse_chip_line(optarg, &cfg.fsync_chip, &cfg.fsync_line)) {
				usage(argv[0]); return 2;
			}
			cfg.use_fsync_mon = true;
			break;
		case 's': cfg.dual = false; break;
		case 'o': cfg.out_path = optarg; break;
		case 'n': cfg.max_samples = strtoull(optarg, NULL, 10); break;
		case 'E': cfg.big_endian = true; break;
		case 'r': cfg.rt_sched = true; break;
		case 'p': cfg.probe_only = true; break;
		case 'm': cfg.mock_test = true; break;
		case 'h':
		default:
			usage(argv[0]);
			return (opt == 'h') ? 0 : 2;
		}
	}

	signal(SIGINT, on_signal);
	signal(SIGTERM, on_signal);

	if (cfg.poll_hz > 0.0 && cfg.drdy_mode) {
		fprintf(stderr, "ERROR: --poll-hz cannot be combined with --drdy-mode\n");
		return 2;
	}

	FILE *fp = stdout;
	if (cfg.out_path) {
		fp = fopen(cfg.out_path, "w");
		if (!fp) {
			fprintf(stderr, "ERROR: fopen(%s): %s\n", cfg.out_path, strerror(errno));
			return 1;
		}
	}

	if (cfg.mock_test) {
		int rc = run_mock_test(fp, &cfg);
		if (fp != stdout) fclose(fp);
		return rc;
	}

	if (cfg.rt_sched) {
		struct sched_param sp = { .sched_priority = 80 };
		if (sched_setscheduler(0, SCHED_FIFO, &sp) < 0) {
			fprintf(stderr, "WARN: SCHED_FIFO failed (%s); continuing with default scheduler\n",
				strerror(errno));
		}
	}

	struct imu_dev imus[2] = {
		{
			.name = "imu0_u10",
			.spi_path = cfg.spi0_path,
			.speed_hz = cfg.spi0_hz,
			.spi_fd = -1, .int_fd = -1,
			.enabled = true,
			.accel_fs = ICM45686_ACCEL_FS_16G,
			.gyro_fs = ICM45686_GYRO_FS_2000DPS,
			.odr = cfg.odr,
		},
		{
			.name = "imu1_j8",
			.spi_path = cfg.spi1_path,
			.speed_hz = cfg.spi1_hz,
			.spi_fd = -1, .int_fd = -1,
			.enabled = cfg.dual,
			.accel_fs = ICM45686_ACCEL_FS_16G,
			.gyro_fs = ICM45686_GYRO_FS_2000DPS,
			.odr = cfg.odr,
		}
	};

	int rc = 0;
	for (int i = 0; i < 2; i++) {
		if (!imus[i].enabled) continue;
		imus[i].spi_fd = spi_open_cfg(imus[i].spi_path, imus[i].speed_hz);
		if (imus[i].spi_fd < 0) { rc = 1; goto cleanup; }
		if (cfg.probe_only) {
			if (icm45686_probe(&imus[i]) < 0) { rc = 1; goto cleanup; }
		} else {
			if (icm45686_init(&imus[i], &cfg) < 0) { rc = 1; goto cleanup; }
		}
	}
	if (cfg.probe_only) goto cleanup;

	int fsync_fd = -1;
	if (cfg.use_fsync_mon) {
		fsync_fd = gpio_open_edge_irq(cfg.fsync_chip, cfg.fsync_line, "rogue-fsync1-mon");
		if (fsync_fd < 0) { rc = 1; goto cleanup; }
	}

	write_csv_header(fp);
	uint64_t fsync_seq = 0;
	uint64_t last_fsync_ns = 0;
	uint64_t total_samples = 0;

	if (cfg.poll_hz > 0.0) {
		/* Zero-IRQ timer-paced FIFO drain loop for closed-loop control */
		uint64_t tick_ns = (uint64_t)(1000000000.0 / cfg.poll_hz);
		struct timespec next;
		clock_gettime(CLOCK_MONOTONIC, &next);

		while (!g_stop && (!cfg.max_samples || total_samples < cfg.max_samples)) {
			add_ns(&next, tick_ns);
			uint64_t now_ns = monotonic_ns();
			uint64_t next_ns = ts_to_ns(&next);
			if (now_ns > next_ns + 2ULL * tick_ns) {
				/* Resync after overrun rather than spinning */
				clock_gettime(CLOCK_MONOTONIC, &next);
				add_ns(&next, tick_ns);
			}

			int sr;
			while ((sr = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL)) == EINTR) {
				if (g_stop) break;
			}
			if (g_stop) break;

			if (fsync_fd >= 0) {
				struct gpio_v2_line_event ev;
				while (read(fsync_fd, &ev, sizeof(ev)) == (ssize_t)sizeof(ev)) {
					fsync_seq++;
					last_fsync_ns = ev.timestamp_ns;
				}
			}

			for (int i = 0; i < 2 && (!cfg.max_samples || total_samples < cfg.max_samples); i++) {
				if (!imus[i].enabled) continue;
				uint64_t drain_ns = monotonic_ns();
				int r = drain_imu_fifo(&imus[i], &cfg, fp, drain_ns,
						       fsync_seq, last_fsync_ns, &total_samples);
				if (r < 0) {
					fprintf(stderr, "WARN: [%s] FIFO drain failed: %s\n",
						imus[i].name, strerror(-r));
				}
			}
		}

		fflush(fp);
		if (fsync_fd >= 0) close(fsync_fd);
		goto cleanup;
	}

	if (!cfg.int1_chip || (cfg.dual && !cfg.int2_chip)) {
		fprintf(stderr, "ERROR: --int1 (and --int2 unless --single) required for IRQ capture (or use --poll-hz)\n");
		if (fsync_fd >= 0) close(fsync_fd);
		rc = 2;
		goto cleanup;
	}

	imus[0].int_fd = gpio_open_edge_irq(cfg.int1_chip, cfg.int1_line, "rogue-imu0-int1");
	if (imus[0].int_fd < 0) {
		if (fsync_fd >= 0) close(fsync_fd);
		rc = 1;
		goto cleanup;
	}
	if (cfg.dual) {
		imus[1].int_fd = gpio_open_edge_irq(cfg.int2_chip, cfg.int2_line, "rogue-imu1-int2");
		if (imus[1].int_fd < 0) {
			if (fsync_fd >= 0) close(fsync_fd);
			rc = 1;
			goto cleanup;
		}
	}

	struct pollfd pfds[3];
	nfds_t nfds = 0;
	int idx_imu0 = (int)nfds; pfds[nfds++] = (struct pollfd){ .fd = imus[0].int_fd, .events = POLLIN };
	int idx_imu1 = -1;
	if (cfg.dual) {
		idx_imu1 = (int)nfds; pfds[nfds++] = (struct pollfd){ .fd = imus[1].int_fd, .events = POLLIN };
	}
	int idx_fsync = -1;
	if (fsync_fd >= 0) {
		idx_fsync = (int)nfds; pfds[nfds++] = (struct pollfd){ .fd = fsync_fd, .events = POLLIN };
	}

	while (!g_stop && (!cfg.max_samples || total_samples < cfg.max_samples)) {
		int pr = poll(pfds, nfds, 500);
		if (pr < 0) {
			if (errno == EINTR) continue;
			fprintf(stderr, "ERROR: poll: %s\n", strerror(errno));
			rc = 1;
			break;
		}
		if (pr == 0) continue;

		/* Drain ALL queued FSYNC1 edges so subsequent IMU samples carry the latest frame tag */
		if (idx_fsync >= 0 && (pfds[idx_fsync].revents & POLLIN)) {
			struct gpio_v2_line_event ev;
			while (read(fsync_fd, &ev, sizeof(ev)) == (ssize_t)sizeof(ev)) {
				fsync_seq++;
				last_fsync_ns = ev.timestamp_ns;
			}
		}

		for (int i = 0; i < 2; i++) {
			int pidx = (i == 0) ? idx_imu0 : idx_imu1;
			if (pidx < 0 || !(pfds[pidx].revents & POLLIN)) continue;

			struct gpio_v2_line_event ev;
			uint64_t last_irq_ns = 0;
			bool got_irq = false;
			while (read(imus[i].int_fd, &ev, sizeof(ev)) == (ssize_t)sizeof(ev)) {
				last_irq_ns = ev.timestamp_ns;
				got_irq = true;
			}
			if (!got_irq) {
				continue;
			}

			if (!cfg.drdy_mode) {
				int r = drain_imu_fifo(&imus[i], &cfg, fp, last_irq_ns,
						       fsync_seq, last_fsync_ns, &total_samples);
				if (r < 0) {
					fprintf(stderr, "WARN: [%s] FIFO drain failed: %s\n",
						imus[i].name, strerror(-r));
				}
			} else {
				uint8_t burst[ICM45686_UI_BURST_LEN];
				int r = spi_read_regs(imus[i].spi_fd, imus[i].speed_hz,
						      ICM45686_REG_ACCEL_DATA_X1_UI, burst, sizeof(burst));
				if (r < 0) {
					fprintf(stderr, "WARN: [%s] burst read failed: %s\n",
						imus[i].name, strerror(-r));
					continue;
				}
				struct icm45686_sample s;
				icm45686_parse_ui_burst(burst, cfg.big_endian,
							imus[i].accel_fs, imus[i].gyro_fs, &s);
				int64_t dt_fsync = last_fsync_ns ? (int64_t)(last_irq_ns - last_fsync_ns) : -1;
				write_csv_row(fp, imus[i].name, last_irq_ns, false, 0, fsync_seq, dt_fsync, &s);
				total_samples++;
			}
		}
	}

	fflush(fp);
	if (fsync_fd >= 0) close(fsync_fd);

cleanup:
	for (int i = 0; i < 2; i++) {
		if (imus[i].int_fd >= 0) close(imus[i].int_fd);
		if (imus[i].spi_fd >= 0) close(imus[i].spi_fd);
	}
	if (fp != stdout) fclose(fp);
	return rc;
}
