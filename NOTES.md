# Exploration Notes & Verification Checklist (`rogue-mipi-4cam`)

This file captures exploratory findings from the Antmicro reference design, primary/secondary spec lookups, and KiCad 9.0.8 checks. **Items marked `[VERIFY]` should be independently verified by a reasoning agent against primary PDF datasheets / schematics before modifying the PCB or ordering boards.**

---

## 1. Repository & KiCad 9.0.8 Baseline

- **Fork location**: `/home/michael/repos/rogue-mipi-4cam` (branch `main`, root commit `ef7fcd8`).
- **Upstream source**: `antmicro/jetson-agx-csi-adapter` (Apache-2.0), cloned read-only at `/home/michael/repos/3rdparty/jetson-agx-csi-adapter`.
- **KiCad version**: `9.0.8`.
- **PCB summary** (from `jetson-agx-csi-adapter.kicad_pcb`):
  - **4 copper layers**: `F.Cu` (signal), `In1.Cu` (power), `In2.Cu` (power), `B.Cu` (signal).
  - **Thickness**: `1.566 mm`.
  - **Approx. outline**: `73.60 mm × 72.75 mm`.
  - **Footprints**: 100 (`78` non-DNP BOM rows exported via `kicad-cli sch export bom`).
- **Baseline ERC** (`kicad-cli sch erc`):
  - **0 errors**, **258 warnings**:
    - `154` `lib_symbol_issues` (Antmicro symbol libs missing from clone)
    - `100` `footprint_link_issues` (`antmicro-footprints` missing from clone)
    - `4` `same_local_global_label`
  - **Finding**: `sym-lib-table` and `fp-lib-table` reference `${KIPRJMOD}/lib/...`, which is **not** included in the Antmicro GitHub repo. Symbols/footprints are cached inside `.kicad_sch`/`.kicad_pcb`, so KiCad can open and edit the design, but a clean ERC/DRC will require either pulling Antmicro's KiCad library repo or migrating parts to KiCad 9 standard / local project libraries.

---

## 2. Agreed Architecture (User Decisions)

- **4× 4-lane MIPI CSI-2** 22-pin 0.5 mm 3.3V FPC ports (`CAM0`–`CAM3`). Marginal BOM cost vs 2 ports is ~$3–$6/board.
- **Keep**:
  - `J1`: Samtec `QTH-060-03-L-D-A` (120-pin, 0.5 mm pitch).
  - `U2`: `NTS0102` (1.8V ↔ 3.3V I²C level shifter on `I2C_GP3_CLK`/`DAT`, `J1` pins 75/77).
  - `U1`: `PCA9547` (8-ch I²C mux, `R8` pull-down on `A0` = address `0x70`; see Section 5).
  - **External Sync (`J6`, JST SH 1×9)**: `Q1`, `D6`, `D7`, `R23`, `R36`–`R39`, `R41`–`R43`. Supports:
    1. Jetson-driven sync (`GPIO10` → `Q1` → `CAM_SYNC_3V3` → `VSYNC_CAM0..3_3V3`)
    2. External 3.3V trigger input (`J6` pin 2 `EXT_CAM_SYNC`, bridged via `R42`)
    3. Camera-to-camera master/slave sync (`J6` pins 4–7)
  - **QWIIC (`J4`, JST SH 1×4)**: 3.3V `AUX_I2C` (`GND`, `3V3_AUX_F`, `AUX_I2C_SDA`, `AUX_I2C_SCL`).
- **Remove**:
  - **5V boost (`U3` `MAX1708EEE+`) & support**: `U3`, `L1`, `D8`, `C9`, `C10`, `C11`, `C12`, `R22`, `R34`, `R35`, `R40`, `TP23`.
  - **5V camera rails & LEDs**: `F2`, `F4`, `C2`, `C4`, `R4`, `R6`, `D2`, `D4`.
  - **Liquid lens (`J5`)**: `J5`, `F6`.
- **Replace**:
  - `J2`, `J3` (50-pin Antmicro FFC sockets) → **4× 22-pin 0.5 mm FPC sockets**.

---

## 3. VC MIPI 22-Pin FPC Pinout (IMX568 / EK004418)

From search results referencing the Vision Components *VC MIPI Camera Module Hardware Operating Manual* (note: an earlier search summary conflicted on pins 16/17/21/22; the table below matches standard RPi/Jetson 22-pin ordering):

| Pin | Signal (Sensor Module) | Regular Host (22-Pin) | Inverse Host (22-Pin) |
|----:|------------------------|----------------------:|----------------------:|
| 1 | `GND` | 1 | 22 |
| 2 | `CSI_DAT0_N` | 2 | 21 |
| 3 | `CSI_DAT0_P` | 3 | 20 |
| 4 | `GND` | 4 | 19 |
| 5 | `CSI_DAT1_N` | 5 | 18 |
| 6 | `CSI_DAT1_P` | 6 | 17 |
| 7 | `GND` | 7 | 16 |
| 8 | `CSI_CLK_N` | 8 | 15 |
| 9 | `CSI_CLK_P` | 9 | 14 |
| 10 | `GND` | 10 | 13 |
| 11 | `CSI_DAT2_N` | 11 | 12 |
| 12 | `CSI_DAT2_P` | 12 | 11 |
| 13 | `GND` | 13 | 10 |
| 14 | `CSI_DAT3_N` | 14 | 9 |
| 15 | `CSI_DAT3_P` | 15 | 8 |
| 16 | `GND` | 16 | 7 |
| 17 | `trigger_to_sensor` (`TRG`, 3.3V) | 17 | 6 |
| 18 | `flash_from_sensor` (`FLASH`, 3.3V) | 18 | 5 |
| 19 | `GND` | 19 | 4 |
| 20 | `I2C_SCL` | 20 | 3 |
| 21 | `I2C_SDA` | 21 | 2 |
| 22 | `Vcc3V3` (3.3V) | 22 | 1 |

**Open questions `[VERIFY]`**:
- [ ] Download/read the **actual PDF** of the *VC MIPI Camera Module Hardware Operating Manual* and verify every pin (1–22), especially **Pin 17 (`TRG`)**, **Pin 18 (`FLASH`)**, **Pin 20/21 (`SCL`/`SDA`)**, **Pin 22 (`3V3`)**.
- [ ] Confirm with a physical **EK004418 V1.1** cable (and its "MIPI Module Side" / "CPU Side" markings) whether the FPC is **straight-through (same-side contacts)** or **flipped (opposite-side contacts)**, so we pick the right **top-contact vs. bottom-contact** 22-pin FPC socket footprint on the PCB.
- [ ] Confirm whether `VSYNC_CAMx_3V3` should connect straight to **Pin 17 (`TRG`)** on each FPC connector (via a 0 Ω jumper or series resistor), and whether **Pin 18 (`FLASH`)** should be brought to a test point / optional 0 Ω jumper to `CAM_SYNC_3V3` for master/slave mode.

---

## 4. Power Budget & Rogue AGX202 Carrier Rail `[VERIFY]`

- **VC MIPI IMX568 current @ 3.3V** (per search of VC specs):
  - Typical active: **80–90 mA** (color/mono)
  - Max active: **100 mA** (note: some 3rd-party test setups cite up to **180–200 mA** peak/full-load)
  - Standby: **20–35 mA**
  - **4 cameras total**: ~**360–400 mA** nominal/max, up to **~800 mA** worst-case peak (+ ~20–50 mA for `U1`, `U2`, LEDs, QWIIC `J4`).
- **Rogue `AGX202` (`CTIM-00086`)**:
  - `J1` brings in `3V3_CONN` on **4 pins** (`108, 110, 118, 120`), `AVDD_CAM_2V8` on pins `81–83`, and `1V8_CONN` on pin `102`.
  - Connect Tech's docs describe primary camera add-on power on **12V (up to 2A)**, while auxiliary 3.3V rails on similar carriers are often capped at 150–500 mA.
- **Open questions `[VERIFY]`**:
  - [ ] Check **`CTIM-00086`** (Rogue AGX202 manual) and **NVIDIA AGX Orin Carrier Design Guide** for the **exact current rating** of the `3V3_CONN` rail on `J1` pins 108, 110, 118, 120.
  - [ ] Check if `J1` carries a **12V** rail (Antmicro did **not** connect any 12V pins on `J1`). If `3V3_CONN` is < 1 A, evaluate adding a small local 12V→3.3V buck regulator (if 12V is present on `J1`) or limiting to 2 concurrent cameras / verifying IMX568 peak draw on the bench.
  - [ ] Check `QTH-060-01` vs `-02` vs `-03` mating stack height against the custom aluminum bracket on the AGX202.

---

## 5. I²C Mux & Device Tree Compatibility (`PCA9547` vs `TCA9548A`)

- Antmicro's schematic uses **`PCA9547`** (NXP, 8-ch **1-of-8 binary-encoded mux**, defaults to Ch 0 at power-up), strapped to `0x70` (`R8` populated, `R7` DNP).
- Vision Components' upstream `vc_mipi_nvidia` overlay `Forecr_DSADDON_OrinAGX/tegra234-p3737-camera-vc_mipi-overlay.dts` uses **`tca9548@70`** (8-ch **1-hot bit-mask switch**, all channels disabled at power-up).
- Both are supported by the mainline Linux driver **`i2c-mux-pca954x`**:
  - `compatible = "nxp,pca9547";` for `PCA9547`
  - `compatible = "nxp,pca9548";` for `TCA9548A` / `PCA9548`
- **Decision / `[VERIFY]`**:
  - [ ] Decide whether to keep `PCA9547` (edit one line in the DTS overlay to `compatible = "nxp,pca9547"`) **or** swap to `TCA9548A` / `PCA9548` (pin-compatible? **NO** — check package/pinout carefully before swapping!).
  - [ ] Verify Jetson `I2C_GP3` (bus 9 / `i2c@3180000` on AGX Orin Dev Kit) matches Connect Tech's Rogue `AGX202` BSP device tree.
  - [ ] Verify I²C pull-up resistor values (`R17`–`R21`, `R28`–`R33`, `2k` on Antmicro) on 3.3V camera side + `1.8V` Jetson side (`NTS0102` has internal 10k pull-ups; check rise time & sink current compatibility).

---

## 6. CSI Lane Mapping Verification (`J1` → Jetson AGX Orin)

| Port | Jetson CSI Pair | `J1` Pins | Notes |
|------|-----------------|-----------|-------|
| `CAM0` | `CSI0` + `CSI1` | `1–16` | Full 4-lane D-PHY; verify `D0`/`D1`/`D2`/`D3` P/N polarity vs Orin carrier pinout |
| `CAM1` | `CSI2` + `CSI3` | `19–34` | Full 4-lane D-PHY; verify P/N polarity |
| `CAM2` | `CSI4` + `CSI6` | `37–52` | Paired `CSI4`+`CSI6` (confirm `vc_mipi_nvidia` supports 4-lane mode on `CSI4`/`6`) |
| `CAM3` | `CSI5` + `CSI7` | `59–74` | Paired `CSI5`+`CSI7` (confirm `vc_mipi_nvidia` supports 4-lane mode on `CSI5`/`7`) |

- **Open question `[VERIFY]`**:
  - [ ] Confirm **exact lane-swap / P-N polarity** between `J1` (`CSI0/1`, `CSI2/3`, `CSI4/6`, `CSI5/7`) and `EK004418` 22-pin FPC connectors against the NVIDIA Jetson AGX Orin Camera Module Hardware Design Guide.
  - [ ] Confirm on Jetson AGX Orin whether `CSI0/1` (and `2/3`, `4/6`, `5/7`) can all operate concurrently as **4× 4-lane** or if any lane/port needs `VC_MIPI_LANES = 2` in `vc_mipi_nvidia`.
