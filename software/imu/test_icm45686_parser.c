// SPDX-License-Identifier: Apache-2.0
/* Host-runnable unit tests for icm45686_regs.h parsing, endianness, and scaling. */

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

#include "icm45686_regs.h"

static int approx(double a, double b, double tol)
{
	return fabs(a - b) <= tol;
}

int main(void)
{
	/* Verify DS-000577 WHO_AM_I & register constants differ from legacy ICM-42688-P */
	assert(ICM45686_REG_WHO_AM_I == 0x72);
	assert(ICM45686_WHO_AM_I_VALUE == 0xE9);
	assert(ICM45686_REG_PWR_MGMT0 == 0x10);
	assert(ICM45686_INT1_CFG2_PP_PULSE_HIGH == 0x01);
	assert(ICM45686_PACK_CFG0(ICM45686_ACCEL_FS_16G, ICM45686_ODR_400HZ) == 0x17);
	assert(ICM45686_PACK_CFG0(ICM45686_GYRO_FS_2000DPS, ICM45686_ODR_1600HZ) == 0x15);

	/* 1. Little-endian default (SREG_DATA_ENDIAN_SEL = 0)
	 *    ax = -2048 (-1g @ 16g), az = +2048 (+1g @ 16g),
	 *    gz = +16384 (+1000 dps @ 2000 dps), temp = +1280 (+35.0 C) */
	const uint8_t le_buf[ICM45686_UI_BURST_LEN] = {
		0x00, 0xF8, /* ax = -2048 LE */
		0x00, 0x00, /* ay = 0 */
		0x00, 0x08, /* az = +2048 LE */
		0x00, 0x00, /* gx = 0 */
		0x00, 0x00, /* gy = 0 */
		0x00, 0x40, /* gz = +16384 LE */
		0x00, 0x05, /* temp = +1280 LE -> 25 + 10 = 35 C */
	};
	struct icm45686_sample s;
	icm45686_parse_ui_burst(le_buf, false, ICM45686_ACCEL_FS_16G, ICM45686_GYRO_FS_2000DPS, &s);
	assert(s.raw_ax == -2048 && s.raw_az == 2048 && s.raw_gz == 16384 && s.raw_temp == 1280);
	assert(approx(s.ax_mps2, -ICM45686_GRAVITY_MPS2, 1e-6));
	assert(approx(s.az_mps2,  ICM45686_GRAVITY_MPS2, 1e-6));
	assert(approx(s.gz_rads,  1000.0 * ICM45686_DEG2RAD, 1e-6));
	assert(approx(s.temp_c,   35.0, 1e-9));

	/* 2. Big-endian optional mode (SREG_DATA_ENDIAN_SEL = 1) */
	const uint8_t be_buf[ICM45686_UI_BURST_LEN] = {
		0x08, 0x00, /* ax = +2048 BE (+2g @ 32g) */
		0x00, 0x00,
		0x00, 0x00,
		0x20, 0x00, /* gx = +8192 BE (+1000 dps @ 4000 dps) */
		0x00, 0x00,
		0x00, 0x00,
		0xFF, 0x80, /* temp = -128 BE -> 24.0 C */
	};
	icm45686_parse_ui_burst(be_buf, true, ICM45686_ACCEL_FS_32G, ICM45686_GYRO_FS_4000DPS, &s);
	assert(s.raw_ax == 2048 && s.raw_gx == 8192 && s.raw_temp == -128);
	assert(approx(s.ax_mps2, 2.0 * ICM45686_GRAVITY_MPS2, 1e-6));
	assert(approx(s.gx_rads, 1000.0 * ICM45686_DEG2RAD, 1e-6));
	assert(approx(s.temp_c,  24.0, 1e-9));

	/* 3. Verify FIFO, IREG, and ODR constants (DS-000577) */
	assert(ICM45686_REG_FIFO_CONFIG0 == 0x1D);
	assert(ICM45686_REG_FIFO_CONFIG1_0 == 0x1E);
	assert(ICM45686_REG_FIFO_CONFIG1_1 == 0x1F);
	assert(ICM45686_REG_FIFO_CONFIG2 == 0x20);
	assert(ICM45686_REG_FIFO_CONFIG3 == 0x21);
	assert(ICM45686_REG_FIFO_CONFIG4 == 0x22);
	assert(ICM45686_FIFO_CFG3_ACCEL_GYRO_16B == 0x07);
	assert(ICM45686_FIFO_TMST_FSYNC_EN == 0x02);
	assert(ICM45686_REG_IREG_ADDR_15_8 == 0x7C);
	assert(ICM45686_IREG_SMC_CONTROL_0 == 0xA258U);
	assert(ICM45686_SMC_TMST_EN == 0x01);
	assert(ICM45686_SMC_TMST_FSYNC_EN == 0x02);
	assert(ICM45686_FIFO_HDR_16B_EXPECT == 0x68);

	enum icm45686_odr odr = ICM45686_ODR_400HZ;
	assert(icm45686_parse_odr_hz(1600, &odr) && odr == ICM45686_ODR_1600HZ);
	assert(approx(icm45686_odr_to_hz(odr), 1600.0, 1e-9));
	assert(!icm45686_parse_odr_hz(1000, &odr)); /* not an ICM-45686 ODR */

	/* 4. 16-byte FIFO packet, little-endian, FSYNC-tagged (0x6C), temp +10 LSB (+30.0 C) */
	const uint8_t fifo_le_fsync[ICM45686_FIFO_PKT16_LEN] = {
		0x6C,       /* ACCEL+GYRO+TMST+FSYNC_TAG */
		0x00, 0xF8, /* ax = -2048 LE (-1g @ 16g) */
		0x00, 0x00, /* ay = 0 */
		0x00, 0x08, /* az = +2048 LE (+1g @ 16g) */
		0x00, 0x00, /* gx = 0 */
		0x00, 0x00, /* gy = 0 */
		0x00, 0x40, /* gz = +16384 LE (+1000 dps @ 2000 dps) */
		10,         /* temp = +10 int8 @ 2 LSB/C -> 25 + 5 = 30.0 C */
		0x7D, 0x00, /* tmst_or_fsync = 125 LE */
	};
	struct icm45686_fifo_pkt16 fpkt;
	assert(icm45686_parse_fifo_pkt16(fifo_le_fsync, false,
					 ICM45686_ACCEL_FS_16G, ICM45686_GYRO_FS_2000DPS, &fpkt));
	assert(fpkt.header == 0x6C && fpkt.fsync_tagged);
	assert(fpkt.tmst_or_fsync_raw == 125);
	assert(approx(fpkt.sample.ax_mps2, -ICM45686_GRAVITY_MPS2, 1e-6));
	assert(approx(fpkt.sample.az_mps2,  ICM45686_GRAVITY_MPS2, 1e-6));
	assert(approx(fpkt.sample.gz_rads,  1000.0 * ICM45686_DEG2RAD, 1e-6));
	assert(approx(fpkt.sample.temp_c,   30.0, 1e-9));

	/* 5. 16-byte FIFO packet, regular timestamp (0x68), negative temp (-4 -> 23.0 C), big-endian */
	const uint8_t fifo_be[ICM45686_FIFO_PKT16_LEN] = {
		0x68,       /* ACCEL+GYRO+TMST, not FSYNC tagged */
		0x08, 0x00, /* ax = +2048 BE (+2g @ 32g) */
		0x00, 0x00,
		0x00, 0x00,
		0x20, 0x00, /* gx = +8192 BE (+1000 dps @ 4000 dps) */
		0x00, 0x00,
		0x00, 0x00,
		0xFC,       /* temp = -4 int8 @ 2 LSB/C -> 25 - 2 = 23.0 C */
		0x12, 0x34, /* tmst = 0x1234 BE */
	};
	assert(icm45686_parse_fifo_pkt16(fifo_be, true,
					 ICM45686_ACCEL_FS_32G, ICM45686_GYRO_FS_4000DPS, &fpkt));
	assert(!fpkt.fsync_tagged && fpkt.tmst_or_fsync_raw == 0x1234);
	assert(approx(fpkt.sample.ax_mps2, 2.0 * ICM45686_GRAVITY_MPS2, 1e-6));
	assert(approx(fpkt.sample.gx_rads, 1000.0 * ICM45686_DEG2RAD, 1e-6));
	assert(approx(fpkt.sample.temp_c,  23.0, 1e-9));

	/* 6. Reject invalid / empty / extended / high-res FIFO headers */
	const uint8_t bad_hdrs[] = { 0x00, 0xFF, 0x80, 0x78, 0x48, 0x28 };
	uint8_t bad_pkt[ICM45686_FIFO_PKT16_LEN] = {0};
	for (size_t i = 0; i < sizeof(bad_hdrs); i++) {
		bad_pkt[0] = bad_hdrs[i];
		assert(!icm45686_parse_fifo_pkt16(bad_pkt, false,
						  ICM45686_ACCEL_FS_16G, ICM45686_GYRO_FS_2000DPS, &fpkt));
	}

	printf("PASS: test_icm45686_parser (all assertions passed)\n");
	return 0;
}
