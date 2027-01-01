# Backporting Linux 6.19 `inv_icm45600` to JetPack 7.x (Linux 6.8)

## Status
- Mainline Linux merged **`drivers/iio/imu/inv_icm45600/`** (by Remi Buisson, TDK InvenSense) in **Linux v6.19** (`CONFIG_INV_ICM45600`, `CONFIG_INV_ICM45600_SPI`, `CONFIG_INV_ICM45600_I2C`, `CONFIG_INV_ICM45600_I3C`), natively supporting `"invensense,icm45686"`.
- JetPack 7.x (`L4T R38.x` / `R39.x`) ships **Linux 6.8**, which **does not** contain `inv_icm45600`.
- Until you run Linux ≥ 6.19, build `inv-icm45600.ko` + `inv-icm45600-spi.ko` out-of-tree against your Connect Tech Rogue `AGX202` kernel headers (or stick with userspace `dual_imu_reader.c`, which works immediately with zero kernel rebuilds).

## Steps to Build Out-of-Tree on the Rogue `AGX202`

1. Copy `drivers/iio/imu/inv_icm45600/` from mainline Linux `v6.19` (or `linux-stable` tag containing it) into this directory as `src/`.
2. Copy `Kbuild.example` to `Kbuild` (adjust object filenames if your `v6.19` snapshot differs slightly).
3. Audit Linux 6.8 vs. 6.19 API deltas when compiling (typical minor items in IIO drivers between 6.8 and 6.19):
   - `spi_driver.remove` signature (`void` vs `int` — already `void` in 6.8)
   - `iio_device_claim_direct_mode` / `iio_device_claim_direct` (renamed around 6.13–6.15 — wrap if needed)
   - `devm_mutex_init` (introduced in 6.8 — verify available in CTI's kernel headers)
   - `pm_runtime` / `guard()` cleanup macros (`cleanup.h` exists in 6.8, double-check `scoped_guard`)
   - `devm_regulator_get_enable` / bulk helpers
4. **Rev B Dual-IMU `FSYNC1` Gotcha (`imu@0` + `imu@1`):**
   - Because `FSYNC1` (`P1` pin 85) is wired physically to **both** `U10` pin 9 and `J8` pin 7, requesting `fsync-gpios` exclusively in both probes causes `-EBUSY` on `imu@1`.
   - Either omit `fsync-gpios` on `imu@1` (as done in `../../dt/tegra234-rogue-mipi-4cam-imu-iio.dts`) or patch the `devm_gpiod_get_optional()` call to pass `GPIOD_FLAGS_BIT_NONEXCLUSIVE`.
   - **Never** set `clkin-gpios` on Rev B — a 32.768 kHz clock on `FSYNC1` continuously triggers all IMX568 cameras!
5. Build & install:
   ```bash
   make -C /lib/modules/$(uname -r)/build M=$PWD modules
   sudo make -C /lib/modules/$(uname -r)/build M=$PWD modules_install
   sudo depmod -a
   ```
6. Load **`tegra234-rogue-mipi-4cam-imu-iio.dtbo`** (and **unload/remove** `tegra234-rogue-mipi-4cam-imu-spidev.dtbo` — the two overlays share `CAM_SPI` and are mutually exclusive!).
