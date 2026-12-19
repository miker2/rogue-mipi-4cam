# Rogue AGX202 4× 4-Lane MIPI CSI-2 Adapter (`rogue-mipi-4cam`)

Forked from [antmicro/jetson-agx-csi-adapter](https://github.com/antmicro/jetson-agx-csi-adapter) (Apache-2.0) to adapt the Connect Tech Rogue (`AGX202`, Rev D) 120-pin Samtec QSH camera header to **4× 22-pin 0.5 mm 3.3V MIPI CSI-2 FPC ports** (sized for Vision Components `VC MIPI IMX568` modules with `EK004418` 22-to-22-pin shielded cables).

## Scope & Decisions
- **Ports**: 4× 4-lane MIPI CSI-2 (22-pin 0.5 mm FPC, 3.3V) — marginal cost over 2 ports is only ~$3–$6/board.
- **Keep**:
  - `J1`: Samtec `QTH-060-03-L-D-A` (120-pin, 0.5 mm pitch ground-plane plug; check stack height against bracket).
  - `U2`: `NTS0102` 1.8V ↔ 3.3V I²C level shifter (`I2C_GP3_CLK`/`DAT` on `J1` pins 75/77).
  - `U1`: `PCA9547` (or pin-compatible `TCA9548A` switch if matching exact DTS) I²C mux at address `0x70` (`R8` populated, `R7` DNP).
  - **External Sync (`J6` JST SH 1×9)**: `Q1`, `D6`, `D7`, `R23`, `R36`–`R39`, `R41`–`R43` (supports Jetson `GPIO10` sync, external 3.3V trigger input on `J6` pin 2, and camera-to-camera VSYNC/trigger).
  - **QWIIC (`J4` JST SH 1×4)**: 3.3V `AUX_I2C` connector (`GND`, `3V3_AUX_F`, `AUX_I2C_SDA`, `AUX_I2C_SCL`).
- **Remove**:
  - **5V boost converter (`U3` `MAX1708EEE+`) & support**: `U3`, `L1`, `D8`, `C9`, `C10`, `C11`, `C12`, `R22`, `R34`, `R35`, `R40`, `TP23`.
  - **5V camera rails & LEDs**: `F2`, `F4`, `C2`, `C4`, `R4`, `R6`, `D2`, `D4`.
  - **Liquid lens header (`J5`)**: `J5`, `F6`.
- **Replace**:
  - `J2`, `J3` (50-pin Antmicro FFC sockets) → **4× 22-pin 0.5 mm FPC sockets** (`CAM0`–`CAM3`).

## CSI Lane Allocation (from `J1` Samtec QTH-060)
| Port | Jetson CSI Pair | `J1` Pins | I²C Mux Channel (`U1`) | Sync Net |
|------|-----------------|-----------|------------------------|----------|
| `CAM0` | `CSI0` + `CSI1` | 1–16 | Ch 0 (`CAM0_SDA`/`SCL`) | `VSYNC_CAM0_3V3` |
| `CAM1` | `CSI2` + `CSI3` | 19–34 | Ch 1 (`CAM1_SDA`/`SCL`) | `VSYNC_CAM1_3V3` |
| `CAM2` | `CSI4` + `CSI6` | 37–52 | Ch 2 (`CAM2_SDA`/`SCL`) | `VSYNC_CAM2_3V3` |
| `CAM3` | `CSI5` + `CSI7` | 59–74 | Ch 3 (`CAM3_SDA`/`SCL`) | `VSYNC_CAM3_3V3` |

## Pre-Layout Verification Checklist (CRITICAL)
Before modifying the PCB or ordering boards:
- [ ] Verify **primary-source CPU-side pinout** of Vision Components `EK004418 V1.1` + `EK004641 V1.1` (`IMX568`) — specifically `3V3`, `GND`, `SCL`, `SDA`, `TRG`, `FLASH`, and **top vs. bottom contact** orientation.
- [ ] Verify Connect Tech Rogue `AGX202` (`CTIM-00086`) **3.3V current limit** across `J1` pins 108, 110, 118, 120 for 4× IMX568 modules simultaneously.
- [ ] Verify mechanical Z-height / stacking clearance (`QTH-060-01` vs `-02` vs `-03`) against the custom aluminum bracket.
- [ ] Verify `PCA9547` vs `TCA9548A` compatibility with `vc_mipi_nvidia`'s `Forecr_DSADDON_OrinAGX` overlay (`tca9548@70`).
- [ ] Perform full pin-by-pin netlist audit (`D_P`/`D_N`, `3V3`/`GND`, polarity) and DRC/ERC in KiCad 9.0.
