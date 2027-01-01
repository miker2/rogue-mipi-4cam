# `rogue-mipi-4cam` Software Package (Rev B — JetPack 7.x / L4T R38–R39)

Device Tree overlays, MB1 pinmux template, live pin-verification script, and dual-`ICM-45686` IMU software for the **`rogue-mipi-4cam` Rev B** adapter (`v2.0-revB`, commit `9975d02`) on a **Connect Tech Rogue `AGX202` (Rev D) + NVIDIA Jetson AGX Orin (Tegra234)** running **JetPack 7.x (L4T R38.x/R39.x, Ubuntu 24.04, Linux 6.8+)**.

> [!TIP]
> **Live `jetson-agx` verification result (`L4T R39.2`, `Linux 6.8.12-1021-tegra`, `p3701-0005`):**
> Stock Connect Tech `AGX202` MB1 pinmux **already configures `SPI2` (`spi@c260000`: `spi2_sck_pcc0`, `spi2_miso_pcc1`, `spi2_mosi_pcc2`, `spi2_cs0_pcc3`, `gpiochip1:12..15` / `gpio-688..691`) to `function=spi2`**, unclaimed!
> - **`I2C3` (`TCA9548A` + IMX568), `FSYNC1` (`tsc_sig_gen@c6a0000/generator@380` on `PBB.02`, `/dev/gpiochip1:10` / `gpio-686`), and onboard `U10` `ICM-45686` (native HW `CS0`, e.g., `--odr 3200 --poll-hz 1000 --single --rt`) all work via runtime `.dtbo` overlays alone — zero MB1 reflash needed.**
> - Only external `J8` (`CS1#` on `CAM_INT3` pin 103) and IRQ mode (`CAM_INT1` pin 117, `CAM_INT2` pin 106) still need those 3 `P1` → SoC GPIO mappings confirmed (from Connect Tech or by probing `TP24`/`TP25`/`TP26` on Rev B bring-up).

---

## Layout

| Path | Purpose |
|---|---|
| `dt/rogue-mipi-4cam-pins.dtsi` | Single source of truth for `P1` → Tegra234 controllers, GPIOs, and `VERIFY_ON_TARGET` flags |
| `dt/tegra234-rogue-mipi-4cam-cameras.dts` | `TCA9548APWR` (`0x70`) on `i2c@3180000`, always-on 3.3 V fixed regulators, 4× 4-lane `VC MIPI IMX568` (`CAM1`+`CAM2` enabled by default; `CAM0`+`CAM3` opt-in), `nvcsi@15a00000` & `tegra-capture-vi` media graph |
| `dt/tegra234-rogue-mipi-4cam-imu-spidev.dts` | **Mode A (userspace):** `CAM_SPI` `CS0` (`U10`) + `CS1` (`CAM_INT3` GPIO → `J8`) exposed via `tegra-spidev` (`/dev/spidevX.0`, `/dev/spidevX.1`) |
| `dt/tegra234-rogue-mipi-4cam-imu-iio.dts` | **Mode B (kernel IIO):** `CAM_SPI` `CS0` & `CS1` bound to `invensense,icm45686` (`inv_icm45600` backport) |
| `dt/Makefile` | Compiles all `.dts` → `.dtbo` via `cpp` + `dtc -@` (uses local compile-check stubs unless `L4T_HEADERS=...` is passed) |
| `pinmux/rogue-mipi-4cam-pinmux-snippet.dtsi` | MB1 BCT pinmux & GPIO defaults template for `CAM_SPI`, `CAM_INT1..3`, `FSYNC1` |
| `pinmux/verify-rogue-p1-pins.sh` | Read-only target probe script to capture exact `gpioinfo`, `i2c`, `spi`, `pinmux`, and DT paths |
| `imu/icm45686_regs.h` | TDK `ICM-45686` (`DS-000577`) register map, little-endian defaults, bitfields, scale factors |
| `imu/dual_imu_reader.c` | Zero-dependency C11 dual-IMU `spidev` reader supporting **watermark-IRQ FIFO mode** (default `1600 Hz` ODR, `16`-pkt watermark = `100 IRQs/s` per IMU), **zero-IRQ timer-paced FIFO poll mode** (`--poll-hz 1000`, e.g., `--odr 3200 --poll-hz 1000 --rt` for 1 kHz closed-loop control with `< 0.3125 ms` sensor age), `TMST_FSYNC` hardware frame-tag decoding, `--drdy-mode`, `--probe-only`, and `--mock-test` |
| `imu/fsync_pulse_gen.c` | Optional userspace `FSYNC1` pulse generator / edge timestamp monitor (with note on migrating to Tegra `TSC_EDGE_OUT0` hardware timer) |
| `imu/test_icm45686_parser.c` | Host-runnable unit tests for `icm45686_regs.h` parsing, scaling, and endianness |
| `imu/kernel-iio-backport/` | Backport guide & out-of-tree `Kbuild` template for mainline Linux **6.19** `drivers/iio/imu/inv_icm45600/` onto JetPack 7.x Linux **6.8** |

---

## Verified Rev B Hardware Facts (from `rogue-mipi-4cam.kicad_pcb` @ `9975d02`)

1. **`TCA9548APWR` (`U1`, `0x70`) channel map on `I2C3` (`i2c@3180000`):**
   - `Ch 0` (`i2c@0`): `CAM0` (`J2`, `CSI0+1`, `serial_a`, `port-index = 0`)
   - `Ch 1` (`i2c@1`): `CAM1` (`J3`, `CSI2+3`, `serial_c`, `port-index = 2`) — *stereo pair A*
   - `Ch 2` (`i2c@2`): `CAM2` (`J4`, `CSI4+5`, `serial_e`, `port-index = 4`) — *stereo pair B*
   - `Ch 3` (`i2c@3`): `CAM3` (`J5`, `CSI6+7`, `serial_g`, `port-index = 6`)
   - `Ch 4, 5, 7`: **NC**
   - `Ch 6` (`i2c@6`): `J7` Qwiic 3.3 V (`AUX_I2C_SDA`/`SCL`, pins 17/18 — *not* Ch 5)
   - `~RESET` (pin 3) is pulled to `+1V8` via `R18` (10 kΩ); no GPIO reset line.
2. **Power rails (`U3`, `U5`–`U9`):**
   - `U3` (`TPS563201DDCR`) `EN` is pulled to `+12V` via `R1` (`R2` `CAM_VDD_SYS_EN` DNP); `R5` selects `3V3_BUCK` (`3.318 V`, `R6` `3V3_CARRIER` DNP).
   - `U5`–`U9` (`AP2171WG-7`) `EN` pins are pulled permanently to `+3V3` via 10 kΩ (`R8/R10/R12/R14/R16`). No GPIO power enables exist in Rev B → modeled as `regulator-fixed` (`regulator-always-on`).
3. **`FSYNC1` (`P1` pin 85) shared between cameras and BOTH IMUs:**
   - `R31` (10 kΩ) pulls `FSYNC1` LOW → **idle-LOW, active-HIGH trigger pulse**.
   - Fans out directly to `U10` pin 9 (`ICM-45686` `INT2/FSYNC/CLKIN`) **and** through `U2` (`SN74LV1T34`) → `U4` (`SN74LVC2G32`) → `CAM_SYNC_3V3` → `R36`–`R39` (`0R`) → `J2..J5` pin 6 (`trigger_to_sensor`) **and** `J8` pin 7 (external `ICM-45686` pin 9).
   - **Critical:** Configure pin 9 on **both** `ICM-45686` units as **`FSYNC` input**, **never** 32.768 kHz `CLKIN` mode! A 32 kHz clock on `FSYNC1` would continuously re-trigger all cameras.
4. **Dual-`ICM-45686` SPI bus (`P1` pins 111–114, 103, 106, 117):**
   - `U10` (onboard, 1.8 V): `CS0#` = `CAM_SPI_CS0` (pin 113, 10 kΩ pull-up `R44`), `INT1` = `CAM_INT1` (pin 117, **no external pull** → push-pull, active-high).
   - `J8` (external, 3.3 V): `CS1#` = `CAM_INT3` (pin 103, 10 kΩ pull-up `R45`; also gates `U11` pin 14 `2OE#` to tri-state external `MISO` when HIGH — zero bus contention!), `INT` = `CAM_INT2` (pin 106, `U13` from `IMU2_INT_3V3` which has **10 kΩ pull-down `R47`** → active-high push-pull).
   - Both IMUs share the same SPI controller with kernel `cs-gpios` serialization — `U10` and `J8` can be polled concurrently or sequentially without `MISO` collisions.
5. **External Sync header `J6` (`FTSH-105-01-L-D-RA`, 2×5 `1.27 mm`):**
   - `1/9/10 = GND`, `2 = +3V3_AUX`, `3 = EXT_CAM_SYNC` (input to `U4` OR gate), `4 = CAM_SYNC_3V3` (output), `5..8 = TRG_CAM0..3_EXT` (isolated from `CAM_SYNC_3V3` by removing `R36`–`R39`). `R34` (`CAM0_FLASH` feedback) is DNP.

---

## IMU Driver Strategy: Userspace `spidev` vs. Linux IIO (`inv_icm45600`)

| Criterion | Mode A: Userspace `spidev` + GPIO v2 IRQ (`dual_imu_reader.c`) | Mode B: Kernel IIO (`inv_icm45600` backport) |
|---|---|---|
| **Kernel availability on JetPack 7.x (Linux 6.8)** | **Immediate** (no kernel module build; uses `spidev` + `<linux/gpio.h>` v2) | **Requires backport** — `inv_icm45600` merged in **Linux v6.19**, absent in Linux 6.8 |
| **Dual-IMU `FSYNC1` hardware tag synchronization** | **Full control**: directly sets `IOC_PAD_SCENARIO_OVRD` (`0x31`) = `FSYNC`, reads both IMUs on the same `FSYNC1` edge, logs both IMU HW timestamps + kernel IRQ `CLOCK_MONOTONIC` ns | Upstream `inv_icm45600` targets `clkin`/`int1`/`int2` IIO buffered capture; `FSYNC1` frame-tagging for stereo VIO typically needs custom patches |
| **Latency & jitter for 400–3200 Hz stereo VIO/SLAM & 1 kHz control** | **Watermark-IRQ** (`--odr 1600 --watermark 16` → `100 IRQs/s`, `10 ms` batching for VIO) **or zero-IRQ timer-paced FIFO poll** (`--odr 3200 --poll-hz 1000 --rt` → `< 0.3125 ms` sensor age, `0` GPIO IRQs, ideal for 1 kHz closed-loop control) | Lowest IRQ-to-kfifo latency inside kernel, good for standard ROS 2 / IIO consumers, harder to coordinate `U10` + `J8` lock-step |
| **DS-000577 register updates & tuning** | Instant edit + recompile (`icm45686_regs.h`), ideal for PCB bring-up | Requires kernel module rebuild & reload |
| **Ecosystem integration** | Emits clean CSV / easy wrapper into ROS 2 `sensor_msgs/Imu` | Standard `/sys/bus/iio/devices/iio:device*` (`iio_readdev`, `libiio`) |

**Recommendation:** Use **Mode A (`dual_imu_reader.c`)** for initial Rev B board bring-up and low-jitter stereo VIO/SLAM timestamping, and keep **Mode B (`inv_icm45600` backport + `tegra234-rogue-mipi-4cam-imu-iio.dts`)** as the clean upstream path once you want standard Linux IIO integration.

---

## Quick Build & Self-Test (Offline / Host)

```bash
# 1. Host syntax-check DT overlays using compile-check stub headers
make -C software/dt

# 2. Build IMU tools & run offline unit tests + mock capture
make -C software/imu test

# 3. Cross/target build of real .dtbo files against JetPack 7.x L4T headers
make -C software/dt \
  L4T_HEADERS=/path/to/Linux_for_Tegra/source/kernel/kernel-noble/include \
  L4T_SOC_HEADERS=/path/to/Linux_for_Tegra/source/nvidia-oot/include \
  ENABLE_CAM0=1 ENABLE_CAM3=1   # omit to enable only CAM1+CAM2 stereo pair
```

## Deploying DT Overlays on JetPack 7.x (L4T R38/R39)

1. Copy compiled `.dtbo` files to `/boot/`.
2. Register them in `/boot/extlinux/extlinux.conf` under `OVERLAYS` (comma-separated, **confirm** Connect Tech's Rogue `FDT` entry is preserved!), e.g.:
   ```text
   OVERLAYS /boot/tegra234-rogue-mipi-4cam-cameras.dtbo,/boot/tegra234-rogue-mipi-4cam-imu-spidev.dtbo
   ```
   *(Or apply via Connect Tech's BSP `jetson-io` / flash workflow; note MB1 pinmux changes in `pinmux/` require flashing QSPI/bootloader — runtime overlays alone do not reprogram MB1 pinmux pads!)*
3. Verify `vc_mipi_nvidia` driver installation:
   - On JetPack 6/7, `vc_mipi_nvidia` builds under `nvidia-oot/drivers/media/i2c/vc_mipi`.
   - Confirm the exact DT property names (`compatible`, `num_lanes`, `pix_clk_hz`, `tegra_sinterface`, `vc_mipi` helper address `0x10` vs `0x1a`) against your checked-out `vc_mipi_nvidia` branch before loading.
   - Upstream `Forecr_DSADDON_OrinAGX` overlays only cover 1- and 2-lane modes — ensure your `vc_mipi_nvidia` tree has a 4-lane IMX568 mode table (`RAW8`: max `97.0 fps`, `RAW10`: max `79.4 fps`, `RAW12`: max `67.2 fps`, `1.2 Gbps/lane` max).
