# Rogue `AGX202` Pinmux Configuration Guide (`P1`)

> [!TIP]
> **Live `jetson-agx` verification result (`L4T R39.2`, `c300000.pinmux`):**
> **`SPI2` (`spi@c260000`: `spi2_sck_pcc0`, `spi2_miso_pcc1`, `spi2_mosi_pcc2`, `spi2_cs0_pcc3`, `gpiochip1:12..15` / `gpio-688..691`) is already muxed to `function=spi2` and unclaimed in stock Connect Tech `AGX202` MB1 pinmux.**
>
> - **`I2C3` (`TCA9548A` + IMX568), `FSYNC1` (`tsc_sig_gen@c6a0000/generator@380` on `PBB.02`, `/dev/gpiochip1:10` / `gpio-686`), and onboard `U10` `ICM-45686` (native HW `CS0`, especially in `--poll-hz 1000 --single` zero-IRQ mode) work with runtime `.dtbo` overlays alone — no MB1 reflash required.**
> - Only external `J8` (`CS1#` on `CAM_INT3` pin 103) and IRQ mode (`CAM_INT1` pin 117, `CAM_INT2` pin 106) still need those 3 `P1` → SoC GPIO mappings confirmed (from Connect Tech or by probing `TP24`/`TP25`/`TP26` on Rev B bring-up), since `agx202.dtb` omits `gpio-line-names` on SoC GPIO chips.

On Jetson AGX Orin (`Tegra234`), runtime Device Tree overlays (`.dtbo`) **cannot** reprogram pad multiplexing (`SFIO` vs `GPIO`, pull-ups/pull-downs, tristate, or `LP` input buffers) configured by **MB1 BCT** at boot. If you need to change `CAM_INT1..3` or `FSYNC1` pad settings, apply pinmux changes via the Connect Tech `AGX202` BSP pinmux `.dtsi` (generated from NVIDIA's *Jetson AGX Orin Series Pinmux Configuration Template* Excel workbook + CTI's Rogue carrier delta) and reflash the QSPI/BCT partition.

## Step 1 — Dump Ground Truth from Your Live Rogue `AGX202`

Run the included read-only diagnostic script **before** editing any ball names:

```bash
sudo ./verify-rogue-p1-pins.sh | tee rogue-p1-probe.txt
```

Confirm specifically:
1. Exact **SPI controller address** wired to `P1` pins `111`–`114` (`CAM_SPI_SCK/MOSI/CS0/MISO`):
   - `spi@c260000` (`SPI2`, AON `PCC.00..03`) vs. `spi@3230000` (`SPI3`, `PY.00..03`) vs. any other controller in CTI's `AGX202` schematic/BSP.
   - Note: `CTIM-00086` p. 19 assigns **`/dev/spidev0.0`** to `P3` (`MISC I/O`), so `P1` `CAM_SPI` is a **different** SPI controller!
2. Exact **`gpiochip` + line name** (e.g., `PCC.03`, `PBB.00`, `PQ.06`, etc.) for:
   - `P1` pin `85` (`FSYNC1` — expected `PBB.00` / `GPIO10` / `TSC_EDGE_OUT0` on Orin module pin `A62`)
   - `P1` pin `103` (`CAM_INT3` — used as `CS1#` + `U11` `2OE#`!)
   - `P1` pin `106` (`CAM_INT2` — external IMU `INT` input)
   - `P1` pin `117` (`CAM_INT1` — onboard `ICM-45686` `INT1` input)
3. Check for any **regulator or driver conflict** claiming `PCC.00..03` or `CAM_INT1..3` in `/sys/kernel/debug/gpio` (a known Tegra234 trap on custom carrier boards).

## Step 2 — Update Pinmux & `rogue-mipi-4cam-pins.dtsi`

1. Update the ball names in [`rogue-mipi-4cam-pinmux-snippet.dtsi`](rogue-mipi-4cam-pinmux-snippet.dtsi) (and in the Pinmux Excel sheet if regenerating MB1 BCT files cleanly from scratch).
2. Mirror the exact same GPIO controllers and line indices into [`../dt/rogue-mipi-4cam-pins.dtsi`](../dt/rogue-mipi-4cam-pins.dtsi).
3. Important electrical pulls matching **Rev B PCB** (avoid fighting external resistors!):
   - `CAM_SPI_SCK`, `CAM_SPI_MOSI`, `CAM_SPI_CS0`: `TEGRA_PIN_PULL_NONE` (`R44` 10 kΩ pull-up is already on `CS0`).
   - `CAM_SPI_MISO`: `input-enable`, `TEGRA_PIN_PULL_NONE` (or weak `PULL_DOWN` to prevent floating when both `U10` and `U11` `2OE#` are deselected!).
   - `CAM_INT3` (`CS1#` + `U11` `2OE#`): `GPIO`, **Output, Drive 1** (`HIGH` at boot so `J8` is deselected and `MISO` stays tri-stated!), `TEGRA_PIN_PULL_NONE` (`R45` 10 kΩ pull-up is already on PCB).
   - `CAM_INT1` (`U10` `INT1`): `GPIO`, **Input**, `TEGRA_PIN_PULL_DOWN` (no external pull on PCB; keeps line deterministically LOW until `ICM-45686` configures push-pull active-high!).
   - `CAM_INT2` (`J8` `INT`): `GPIO`, **Input**, `TEGRA_PIN_PULL_NONE` (`R47` 10 kΩ pull-down is already on the 3.3 V side of `U13`).
   - `FSYNC1`:
     - If software/GPIO-driven (`fsync_pulse_gen.c`): `GPIO`, **Output, Drive 0** (`LOW` at boot; `R31` 10 kΩ pull-down on PCB).
     - If hardware-timer-driven (recommended for lowest jitter): SFIO **`tsc_edge_out0`** (`TSC_EDGE_OUT0` / Tegra System Counter `TSC` PPS/FSYNC output).

## Step 3 — Rebuild / Flash MB1 BCT (Do Not Skip!)

Follow Connect Tech's `AGX202` JetPack 7.x BSP flash notes, replacing the carrier pinmux & gpio `.dtsi` referenced by `cti-agx202*.conf` under `Linux_for_Tegra/bootloader/`, then reflash the board (or BCT/MB1 partitions as documented by CTI).
After reboot, re-run `sudo ./verify-rogue-p1-pins.sh` and verify `pinctrl` debugfs shows `spi2` (or CTI's confirmed controller) and `input`/`output` directions matching the table above.
