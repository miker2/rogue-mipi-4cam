/* SPDX-License-Identifier: Apache-2.0 */
/*
 * icm45686_regs.h
 *
 * Register definitions & conversion helpers for the TDK InvenSense ICM-45686
 * (BalancedGyro, 6-axis IMU, datasheet DS-000577).
 *
 * NOTE: The ICM-45xxx register map is COMPLETELY DIFFERENT from legacy
 * ICM-42688-P registers (e.g., WHO_AM_I is 0x72 = 0xE9, NOT 0x75 = 0x47,
 * and default data endianness is LITTLE-ENDIAN, NOT big-endian!).
 *
 * Macros marked VERIFY_DS000577 should be double-checked against your exact
 * DS-000577 silicon revision / TDK Application Note AN-000478 during bring-up.
 */

#ifndef ROGUE_ICM45686_REGS_H
#define ROGUE_ICM45686_REGS_H

#include <stdint.h>
#include <stdbool.h>

/* ---- User Bank 0 Direct Registers (DS-000577) ---- */
#define ICM45686_REG_ACCEL_DATA_X1_UI       0x00
#define ICM45686_REG_ACCEL_DATA_X0_UI       0x01
#define ICM45686_REG_ACCEL_DATA_Y1_UI       0x02
#define ICM45686_REG_ACCEL_DATA_Y0_UI       0x03
#define ICM45686_REG_ACCEL_DATA_Z1_UI       0x04
#define ICM45686_REG_ACCEL_DATA_Z0_UI       0x05
#define ICM45686_REG_GYRO_DATA_X1_UI        0x06
#define ICM45686_REG_GYRO_DATA_X0_UI        0x07
#define ICM45686_REG_GYRO_DATA_Y1_UI        0x08
#define ICM45686_REG_GYRO_DATA_Y0_UI        0x09
#define ICM45686_REG_GYRO_DATA_Z1_UI        0x0A
#define ICM45686_REG_GYRO_DATA_Z0_UI        0x0B
#define ICM45686_REG_TEMP_DATA1_UI          0x0C
#define ICM45686_REG_TEMP_DATA0_UI          0x0D
#define ICM45686_UI_BURST_LEN               14   /* 0x00..0x0D inclusive */

#define ICM45686_REG_PWR_MGMT0              0x10
#define ICM45686_REG_FIFO_COUNT_0           0x12
#define ICM45686_REG_FIFO_COUNT_1           0x13
#define ICM45686_REG_FIFO_DATA              0x14 /* non-incrementing FIFO port */

#define ICM45686_REG_INT1_CONFIG0           0x16
#define ICM45686_REG_INT1_CONFIG1           0x17
#define ICM45686_REG_INT1_CONFIG2           0x18
#define ICM45686_REG_INT1_STATUS0           0x19

#define ICM45686_REG_ACCEL_CONFIG0          0x1B
#define ICM45686_REG_GYRO_CONFIG0           0x1C

#define ICM45686_REG_FIFO_CONFIG0           0x1D
#define ICM45686_FIFO_MODE_BYPASS           (0x00U << 6)
#define ICM45686_FIFO_MODE_STREAM           (0x01U << 6)
#define ICM45686_FIFO_MODE_STOP_FULL        (0x02U << 6)
#define ICM45686_FIFO_DEPTH_2K              0x07U /* 2 KB allocation */
#define ICM45686_FIFO_DEPTH_8K              0x1FU /* 8 KB max (APEX disabled) */

#define ICM45686_REG_FIFO_CONFIG1_0         0x1E /* Watermark threshold LSB (in packets) */
#define ICM45686_REG_FIFO_CONFIG1_1         0x1F /* Watermark threshold MSB (in packets) */

#define ICM45686_REG_FIFO_CONFIG2           0x20 /* Reset value 0x20: preserve bit 5 */
#define ICM45686_FIFO_CFG2_RESET_BASE       0x20U
#define ICM45686_FIFO_FLUSH                 (1U << 7)
#define ICM45686_FIFO_WM_GT_TH              (1U << 3) /* Trigger when count >= watermark */

#define ICM45686_REG_FIFO_CONFIG3           0x21
#define ICM45686_FIFO_IF_EN                 (1U << 0)
#define ICM45686_FIFO_ACCEL_EN              (1U << 1)
#define ICM45686_FIFO_GYRO_EN               (1U << 2)
#define ICM45686_FIFO_HIRES_EN              (1U << 3)
#define ICM45686_FIFO_CFG3_ACCEL_GYRO_16B \
	(ICM45686_FIFO_IF_EN | ICM45686_FIFO_ACCEL_EN | ICM45686_FIFO_GYRO_EN)

#define ICM45686_REG_FIFO_CONFIG4           0x22
#define ICM45686_FIFO_TMST_FSYNC_EN         (1U << 1) /* VERIFY_DS000577 */

/* ---- Indirect Register Access (IREG / IPREG_TOP1, DS-000577) ---- */
#define ICM45686_REG_IREG_ADDR_15_8         0x7C
#define ICM45686_REG_IREG_ADDR_7_0          0x7D
#define ICM45686_REG_IREG_DATA              0x7E
#define ICM45686_IPREG_TOP1_BASE            0xA200U
#define ICM45686_IREG_SMC_CONTROL_0         (ICM45686_IPREG_TOP1_BASE + 0x58U) /* 0xA258 */
#define ICM45686_SMC_TMST_EN                (1U << 0)
#define ICM45686_SMC_TMST_FSYNC_EN          (1U << 1)

/* ---- 16-byte FIFO Packet Layout & Header Bits (DS-000577) ---- */
#define ICM45686_FIFO_PKT16_LEN             16U
#define ICM45686_FIFO_HDR_EXT               (1U << 7)
#define ICM45686_FIFO_HDR_ACCEL             (1U << 6)
#define ICM45686_FIFO_HDR_GYRO              (1U << 5)
#define ICM45686_FIFO_HDR_HIRES             (1U << 4)
#define ICM45686_FIFO_HDR_TMST              (1U << 3)
#define ICM45686_FIFO_HDR_FSYNC_TAG         (1U << 2)
#define ICM45686_FIFO_HDR_16B_MASK          0xF8U
#define ICM45686_FIFO_HDR_16B_EXPECT \
	(ICM45686_FIFO_HDR_ACCEL | ICM45686_FIFO_HDR_GYRO | ICM45686_FIFO_HDR_TMST) /* 0x68 */

/* Pin 9 (INT2/FSYNC/CLKIN) pad scenario override.
 * VERIFY_DS000577: Rev B shares FSYNC1 with IMX568 TRG pins -> configure Pin 9
 * strictly as FSYNC input, NEVER 32.768 kHz CLKIN! */
#define ICM45686_REG_IOC_PAD_SCENARIO_OVRD  0x31
#define ICM45686_PAD_OVRD_INT2_FSYNC        0x05 /* VERIFY_DS000577 PADS_INT2_CFG_OVRD + VAL */

#define ICM45686_REG_SREG_CTRL              0x63
#define ICM45686_SREG_DATA_BIG_ENDIAN_BIT   (1U << 1) /* VERIFY_DS000577 SREG_DATA_ENDIAN_SEL bit */

#define ICM45686_REG_WHO_AM_I               0x72
#define ICM45686_WHO_AM_I_VALUE             0xE9

#define ICM45686_REG_MISC2                  0x7F
#define ICM45686_MISC2_SOFT_RST             (1U << 1) /* 0x02 */
#define ICM45686_MISC2_IREG_DONE            (1U << 0) /* 0x01 */

/* ---- SPI Framing ---- */
#define ICM45686_SPI_READ_BIT               0x80U

/* ---- PWR_MGMT0 (0x10) ---- */
#define ICM45686_PWR_ACCEL_LN_GYRO_LN       0x0FU

/* ---- INT1_CONFIG0 (0x16) — VERIFY_DS000577 ---- */
#define ICM45686_INT1_EN_DRDY               (1U << 2)
#define ICM45686_INT1_EN_FIFO_THS           (1U << 1)

/* ---- INT1_CONFIG2 (0x18) ---- */
#define ICM45686_INT1_DRIVE_PUSHPULL        (0U << 2)
#define ICM45686_INT1_DRIVE_OPENDRAIN       (1U << 2)
#define ICM45686_INT1_MODE_PULSE            (0U << 1)
#define ICM45686_INT1_MODE_LATCH            (1U << 1)
#define ICM45686_INT1_POLARITY_LOW          (0U << 0)
#define ICM45686_INT1_POLARITY_HIGH         (1U << 0)

/* Push-pull, pulsed, active-high — matches Rev B hardware (U10 no pull, J8 R47 10k PD) */
#define ICM45686_INT1_CFG2_PP_PULSE_HIGH \
	(ICM45686_INT1_DRIVE_PUSHPULL | ICM45686_INT1_MODE_PULSE | ICM45686_INT1_POLARITY_HIGH)

/* ---- ACCEL_CONFIG0 (0x1B) Full-Scale Select [7:4] ---- */
enum icm45686_accel_fs {
	ICM45686_ACCEL_FS_32G = 0x0,
	ICM45686_ACCEL_FS_16G = 0x1,
	ICM45686_ACCEL_FS_8G  = 0x2,
	ICM45686_ACCEL_FS_4G  = 0x3,
	ICM45686_ACCEL_FS_2G  = 0x4,
};

/* ---- GYRO_CONFIG0 (0x1C) Full-Scale Select [7:4] ---- */
enum icm45686_gyro_fs {
	ICM45686_GYRO_FS_4000DPS = 0x0,
	ICM45686_GYRO_FS_2000DPS = 0x1,
	ICM45686_GYRO_FS_1000DPS = 0x2,
	ICM45686_GYRO_FS_500DPS  = 0x3,
};

/* ---- ODR Codes [3:0] (VERIFY_DS000577!) ---- */
enum icm45686_odr {
	ICM45686_ODR_6400HZ = 0x3,
	ICM45686_ODR_3200HZ = 0x4,
	ICM45686_ODR_1600HZ = 0x5,
	ICM45686_ODR_800HZ  = 0x6,
	ICM45686_ODR_400HZ  = 0x7,
	ICM45686_ODR_200HZ  = 0x8,
	ICM45686_ODR_100HZ  = 0x9,
	ICM45686_ODR_50HZ   = 0xA,
};

#define ICM45686_PACK_CFG0(fs, odr) ((uint8_t)((((uint8_t)(fs) & 0x0FU) << 4) | ((uint8_t)(odr) & 0x0FU)))

/* ---- Constants & Conversion Helpers ---- */
#define ICM45686_GRAVITY_MPS2       9.80665
#define ICM45686_DEG2RAD            0.01745329251994329577
#define ICM45686_TEMP_SENS_UI       128.0 /* LSB / deg C (DS-000577 UI data regs) */
#define ICM45686_TEMP_SENS_FIFO     2.0   /* LSB / deg C (DS-000577 16-byte FIFO 1-byte temp) */
#define ICM45686_TEMP_OFFSET_C      25.0

struct icm45686_sample {
	int16_t raw_ax, raw_ay, raw_az;
	int16_t raw_gx, raw_gy, raw_gz;
	int16_t raw_temp;
	double  ax_mps2, ay_mps2, az_mps2;
	double  gx_rads, gy_rads, gz_rads;
	double  temp_c;
};

struct icm45686_fifo_pkt16 {
	struct icm45686_sample sample;
	uint8_t  header;
	bool     fsync_tagged;
	uint16_t tmst_or_fsync_raw;
};

static inline uint16_t icm45686_unpack_u16(const uint8_t *p, bool big_endian)
{
	return big_endian
		? (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1])
		: (uint16_t)(((uint16_t)p[1] << 8) | (uint16_t)p[0]);
}

static inline int16_t icm45686_unpack_i16(const uint8_t *p, bool big_endian)
{
	return (int16_t)icm45686_unpack_u16(p, big_endian);
}

static inline double icm45686_odr_to_hz(enum icm45686_odr odr)
{
	switch (odr) {
	case ICM45686_ODR_6400HZ: return 6400.0;
	case ICM45686_ODR_3200HZ: return 3200.0;
	case ICM45686_ODR_1600HZ: return 1600.0;
	case ICM45686_ODR_800HZ:  return 800.0;
	case ICM45686_ODR_400HZ:  return 400.0;
	case ICM45686_ODR_200HZ:  return 200.0;
	case ICM45686_ODR_100HZ:  return 100.0;
	case ICM45686_ODR_50HZ:   return 50.0;
	default:                  return 1600.0;
	}
}

static inline bool icm45686_parse_odr_hz(unsigned long hz, enum icm45686_odr *out)
{
	switch (hz) {
	case 6400: *out = ICM45686_ODR_6400HZ; return true;
	case 3200: *out = ICM45686_ODR_3200HZ; return true;
	case 1600: *out = ICM45686_ODR_1600HZ; return true;
	case 800:  *out = ICM45686_ODR_800HZ;  return true;
	case 400:  *out = ICM45686_ODR_400HZ;  return true;
	case 200:  *out = ICM45686_ODR_200HZ;  return true;
	case 100:  *out = ICM45686_ODR_100HZ;  return true;
	case 50:   *out = ICM45686_ODR_50HZ;   return true;
	default:   return false;
	}
}

static inline double icm45686_accel_g_per_lsb(enum icm45686_accel_fs fs)
{
	switch (fs) {
	case ICM45686_ACCEL_FS_32G: return 32.0 / 32768.0;
	case ICM45686_ACCEL_FS_16G: return 16.0 / 32768.0;
	case ICM45686_ACCEL_FS_8G:  return 8.0  / 32768.0;
	case ICM45686_ACCEL_FS_4G:  return 4.0  / 32768.0;
	case ICM45686_ACCEL_FS_2G:  return 2.0  / 32768.0;
	default:                    return 16.0 / 32768.0;
	}
}

static inline double icm45686_gyro_dps_per_lsb(enum icm45686_gyro_fs fs)
{
	switch (fs) {
	case ICM45686_GYRO_FS_4000DPS: return 4000.0 / 32768.0;
	case ICM45686_GYRO_FS_2000DPS: return 2000.0 / 32768.0;
	case ICM45686_GYRO_FS_1000DPS: return 1000.0 / 32768.0;
	case ICM45686_GYRO_FS_500DPS:  return 500.0  / 32768.0;
	default:                       return 2000.0 / 32768.0;
	}
}

static inline void icm45686_parse_ui_burst(const uint8_t buf[ICM45686_UI_BURST_LEN],
					   bool big_endian,
					   enum icm45686_accel_fs a_fs,
					   enum icm45686_gyro_fs g_fs,
					   struct icm45686_sample *out)
{
	const double a_scale = icm45686_accel_g_per_lsb(a_fs) * ICM45686_GRAVITY_MPS2;
	const double g_scale = icm45686_gyro_dps_per_lsb(g_fs) * ICM45686_DEG2RAD;

	out->raw_ax   = icm45686_unpack_i16(&buf[0],  big_endian);
	out->raw_ay   = icm45686_unpack_i16(&buf[2],  big_endian);
	out->raw_az   = icm45686_unpack_i16(&buf[4],  big_endian);
	out->raw_gx   = icm45686_unpack_i16(&buf[6],  big_endian);
	out->raw_gy   = icm45686_unpack_i16(&buf[8],  big_endian);
	out->raw_gz   = icm45686_unpack_i16(&buf[10], big_endian);
	out->raw_temp = icm45686_unpack_i16(&buf[12], big_endian);

	out->ax_mps2 = (double)out->raw_ax * a_scale;
	out->ay_mps2 = (double)out->raw_ay * a_scale;
	out->az_mps2 = (double)out->raw_az * a_scale;
	out->gx_rads = (double)out->raw_gx * g_scale;
	out->gy_rads = (double)out->raw_gy * g_scale;
	out->gz_rads = (double)out->raw_gz * g_scale;
	out->temp_c  = ((double)out->raw_temp / ICM45686_TEMP_SENS_UI) + ICM45686_TEMP_OFFSET_C;
}

/* Parse a 16-byte standard FIFO packet:
 *   [0]     header (expected: 0x68 = ACCEL+GYRO+TMST, or 0x6C with FSYNC_TAG_EN)
 *   [1..6]  accel X/Y/Z (int16)
 *   [7..12] gyro  X/Y/Z (int16)
 *   [13]    temperature (int8, 2 LSB/deg C, offset 25 C)
 *   [14..15] timestamp or FSYNC-to-ODR delta (uint16) */
static inline bool icm45686_parse_fifo_pkt16(const uint8_t pkt[ICM45686_FIFO_PKT16_LEN],
					     bool big_endian,
					     enum icm45686_accel_fs a_fs,
					     enum icm45686_gyro_fs g_fs,
					     struct icm45686_fifo_pkt16 *out)
{
	if ((pkt[0] & ICM45686_FIFO_HDR_16B_MASK) != ICM45686_FIFO_HDR_16B_EXPECT) {
		return false;
	}

	const double a_scale = icm45686_accel_g_per_lsb(a_fs) * ICM45686_GRAVITY_MPS2;
	const double g_scale = icm45686_gyro_dps_per_lsb(g_fs) * ICM45686_DEG2RAD;

	out->header            = pkt[0];
	out->fsync_tagged      = (pkt[0] & ICM45686_FIFO_HDR_FSYNC_TAG) != 0U;
	out->sample.raw_ax     = icm45686_unpack_i16(&pkt[1],  big_endian);
	out->sample.raw_ay     = icm45686_unpack_i16(&pkt[3],  big_endian);
	out->sample.raw_az     = icm45686_unpack_i16(&pkt[5],  big_endian);
	out->sample.raw_gx     = icm45686_unpack_i16(&pkt[7],  big_endian);
	out->sample.raw_gy     = icm45686_unpack_i16(&pkt[9],  big_endian);
	out->sample.raw_gz     = icm45686_unpack_i16(&pkt[11], big_endian);
	out->sample.raw_temp   = (int16_t)(int8_t)pkt[13];
	out->tmst_or_fsync_raw = icm45686_unpack_u16(&pkt[14], big_endian);

	out->sample.ax_mps2 = (double)out->sample.raw_ax * a_scale;
	out->sample.ay_mps2 = (double)out->sample.raw_ay * a_scale;
	out->sample.az_mps2 = (double)out->sample.raw_az * a_scale;
	out->sample.gx_rads = (double)out->sample.raw_gx * g_scale;
	out->sample.gy_rads = (double)out->sample.raw_gy * g_scale;
	out->sample.gz_rads = (double)out->sample.raw_gz * g_scale;
	out->sample.temp_c  = ((double)out->sample.raw_temp / ICM45686_TEMP_SENS_FIFO) + ICM45686_TEMP_OFFSET_C;
	return true;
}

#endif /* ROGUE_ICM45686_REGS_H */
