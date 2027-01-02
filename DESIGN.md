# Rogue AGX202 4× 4-Lane MIPI CSI-2 Adapter (`rogue-mipi-4cam`)

Forked from [antmicro/jetson-agx-csi-adapter](https://github.com/antmicro/jetson-agx-csi-adapter) (Apache-2.0) to adapt the Connect Tech Rogue (`AGX202`, Rev D) 120-pin Samtec QSH camera expansion header (`P1`) to **4× 22-pin 0.5 mm 3.3V MIPI CSI-2 FPC ports** (sized for Vision Components `VC MIPI IMX568` modules with `EK004418` 22-to-22-pin shielded cables).

## Reference Documentation (`docs/`)
- [CTIM-00086-AGX202_Manual.pdf](docs/CTIM-00086-AGX202_Manual.pdf) — Connect Tech Rogue Carrier for NVIDIA Jetson AGX Orin User's Guide (Rev 0.11, 2026-10-06).
- [VC_MIPI_Camera_Module_Manual.html](docs/VC_MIPI_Camera_Module_Manual.html) — Vision Components VC MIPI Camera Module Hardware Operating Manual.
- Connect Tech AGX202 3D STEP models (31.5 MB, not committed): `https://connecttech.com/ftp/3d_models/AGX202_3DMODELS.zip`

## Scope & Architecture Decisions
- **Ports**: 4× 4-lane MIPI CSI-2 (22-pin 0.5 mm **bottom-contact** FPC, 3.3V). Marginal BOM cost over 2 ports is ~$3–$6/board.
- **Carrier Interface (`J1`)**:
  - Rogue `P1` is Samtec **`QSH-060-01-L-D`** with **M2.5, 5 mm mounting standoffs** (`CTIM-00086`, p. 20).
  - Mating connector on this board: **`QTH-060-01-L-D-A`** (5 mm stack height) — *changed from Antmicro's `-03` (11 mm DevKit stack height)*, **bench-confirmed** (`4.9–5.15 mm` measured standoffs on Rogue `AGX202` Rev D).
  - Note: Rogue `P1` pins **55, 56, 57, 58** carry **`+12V` (up to 2A)** (differs from NVIDIA DevKit `J509`); pins **108, 110, 118, 120** all carry **`3.3V`** (`CTIM-00086`, pp. 21–22).
- **Power Architecture (3.3V, ≥ 1.0 A budget)**:
  - Each `VC MIPI IMX568` draws up to **`180 mA @ 3.3V`** active (`45 mA` standby) with **`3.3V ± 5%` (`3.135V` min) required at the camera input** (`VC_MIPI_Camera_Module_Manual.html`, §1.2).
  - 4 cameras = **`720 mA` max** + board ICs/LEDs + QWIIC (`J7`) + External IMU (`J8`) → local **`TPS563201DDCR`** 3A synchronous buck (`+12V` pins 55–58 → `3.318V`, selectable via `R5`/`R6` 0805 jumpers) feeding **5× `AP2171WG-7`** (`95 mΩ`, 1.5A current-limited load switches, `U5`–`U9`) for minimal voltage drop and fault isolation.
- **I²C Mux & Level Translation**:
  - Single **`TCA9548APWR`** (`U1`) at address **`0x70`** powered at **`1.8V`** (`J1` pin 102) on `I2C3` (`J1` pins 75/77 = `i2c@3180000`). Native 1.8V↔3.3V pass-FET translation, boots with all channels disconnected, and matches `vc_mipi_nvidia`'s `tca9548@70` DTS verbatim.
- **External Sync (`J6`, Samtec `FTSH-105-01-L-D-RA` 2×5 `1.27 mm` RA THT on Rev B / `FTSH-105-01-L-DV-K` Vert SMD on Rev A) — Contention-Free Redesign**:
  - Pinout: `1/9/10=GND`, `2=+3V3_AUX`, `3=EXT_CAM_SYNC`, `4=CAM_SYNC_3V3`, `5..8=TRG_CAM0..3_EXT`.
  - **`U2` (`SN74LV1T34DBVR`)** translates 1.8V `FSYNC1` (`J1` pin 85) → 3.3V cleanly without overvoltage hazard; **`U4` (`SN74LVC2G32DCTR`)** OR-combines `FSYNC1_3V3`, external 3.3V trigger (`J6` pin 3), and optional master-camera `CAM0_FLASH` onto `CAM_SYNC_3V3` feeding all 4 camera `TRG` pins (host pin 6) and `J8` external IMU `FSYNC`. All 4 `FLASH` pins (host pin 5) are exposed via test points (`TP6`–`TP9`).
- **Dual-IMU VIO Subsystem (Sheet 5: `imu_aux.kicad_sch`)**:
  - **Onboard Primary IMU (`U10`, TDK `ICM-45686`, BalancedGyro™)**: Placed at North-Center beside `MH3` (closest to the stereo camera pair, stiffest mounting, farthest from `U3` buck). Native 1.8V SPI on `CAM_SPI` (`J1` pins 111–114), `INT1` on `CAM_INT1` (`J1` pin 117 — push-pull active-high, with **`R53 = 10 kΩ`** pull-down to `GND` on Rev B matching `R47` on `J8`), filtered `+1V8_IMU` via `FB1`.
    - **Unified Hardware Sync (`U14`, `R54`, `R55` on Rev B):** **`U14` (`SN74LV1T34DBVR`, powered at `+1V8` with `C28 = 100 nF`)** down-translates the combined `CAM_SYNC_3V3` OR-bus to `CAM_SYNC_1V8` and feeds `U10` Pin 9 (`IMU1_FSYNC`) through **`R54 = 1 kΩ`** (populated; limits current if `U10` pin 9 wakes up as the INT2 output), ensuring external triggers on `J6` (`EXT_CAM_SYNC`) and `CAM0_FLASH` tag `U10` identically to all 4 cameras and `J8`! Optional **`R55 = 0 Ω DNP`** from `FRSYNC2` (`P1` pin 98) enables future `32.768 kHz CLKIN` clocking (remove `R54`, populate `R55`) without triggering the cameras. *(Rev A ties `U10` Pin 9 directly to `FSYNC1`.)*
  - **External Stereo-Center IMU Header (`J8`, JST SH 1×8 Vertical `BM08B-SRSS-TB`)**: Supports a remote 3.3V SPI IMU mounted directly at the stereo midpoint. **`U11` (`SN74AVC4T245PWR`)** translates `SCK`/`MOSI` (1.8V→3.3V) and `MISO` (3.3V→1.8V) with **`2~OE` gated by `IMU2_CS_1V8`** so `J8` automatically tri-states `MISO` when deselected (zero bus contention with `U10`). **`U12` (`SN74LV1T34DBVR`)** buffers `IMU2_CS_1V8` → `IMU2_CS_EXT`; on Rev B, **`R56` (`0 Ω` populated)** connects `CAM_INT3` (`P1` pin 103, probed directly on `TP25`) to `IMU2_CS_1V8`, while **`R57` (`0 Ω` DNP)** provides a zero-respin fallback from confirmed bidirectional output **`CAM_VDD_SYS_EN` (`P1` pin 119 = `PAC.07`)** upstream of `R45` (`10 kΩ` pull-up), `U11` `2~OE`, and `U12`. **`U13` (`SN74LVC1T45DBVR`)** translates `IMU2_INT` (`R47` 10 kΩ pull-down → active-high push-pull), and `J8` pin 7 carries `CAM_SYNC_3V3` for synchronized stereo+IMU timestamping.
- **Spare-Pin Expansion Header (`J9`, `2×12` 1.27 mm Vertical SMD, DNP)**:
  - Unpopulated by default (`DNP`), exposing all remaining unused `P1` 1.8V signals (`I2C2`, `I2C5`, `FRSYNC2–4`, `CAM0/1_RST#`, `CAM0/1_PWDN`, `CAM_MCLK2–4`, `CAM_INT4`, `+2.8V`, `+1.8V`, `+3.3V`, `GND`). SMD footprint avoids punching through-hole vias through the `In1.Cu` GND reference plane.
- **Keep QWIIC (`J7`, JST SH 1×4)**: 3.3V `AUX_I2C` (`GND`, `+3V3_AUX`, `AUX_SDA`, `AUX_SCL`) on mux Ch 6.
- **ESD Protection**: 20× **`TPD4E05U06DQAR`** (`USON-10`, flow-through, 0.42 pF, 5 Gbps rated, single consolidated MPN) covering all 40 MIPI CSI-2 lines, all 4 camera `I2C`/`TRG`/`FLASH` buses, `J6` sync, `J7` QWIIC, and `J8` external IMU SPI.
- **Board Outline**: **Rev B (`main`)**: `64.2 × 42.2 mm` orthogonal rectangle + 45° structural chamfer to SE `MH2` ear (`78.0 × 42.2 mm` max bbox). **Rev A (`revA`)**: Shape 2 Chamfered Trapezoid (`48 mm` North edge tapering to `75 mm` M2.5 base, `40.2 mm` height). Both uncover Rogue `P11` (`12V FAN`), `P13` (`uSD`), USB-C, and MISC/CAN while leaving `B.Cu` completely clear except `J1`.

## Corrected 4-Lane CSI Brick Allocation (Jetson AGX Orin / Rogue `P1`)
Jetson AGX Orin requires every 4-lane camera to remain within a **single physical CSI brick** (`CSI0+1`, `CSI2+3`, `CSI4+5`, `CSI6+7` — cross-brick pairing like `CSI4+6` is impossible in hardware):

| Port | Jetson CSI Brick | `J1` (`P1`) Pins | Clock Pair | Data Lanes (`D0..D3`) | I²C Mux Ch (`0x70`) | Trigger Net (`Host Pin 6`) |
|------|------------------|------------------|------------|-----------------------|---------------------|----------------------------|
| `CAM0` | **`CSI0` + `CSI1`** (`serial_a`) | `1–16` | `CSI0_CLK` (7/9) | `CSI0_D0/D1`, `CSI1_D0/D1` | Ch 0 (`CAM0_I2C`) | `TRG_CAM0_3V3` |
| `CAM1` | **`CSI2` + `CSI3`** (`serial_c`) | `19–34` | `CSI2_CLK` (25/27) | `CSI2_D0/D1`, `CSI3_D0/D1` | Ch 1 (`CAM1_I2C`) | `TRG_CAM1_3V3` |
| `CAM2` | **`CSI4` + `CSI5`** (`serial_e`) | Odd `37–51` + Odd `59–73` | `CSI4_CLK` (43/45) | `CSI4_D0/D1`, `CSI5_D0/D1` | Ch 2 (`CAM2_I2C`) | `TRG_CAM2_3V3` |
| `CAM3` | **`CSI6` + `CSI7`** (`serial_g`) | Even `38–52` + Even `60–74` | `CSI6_CLK` (44/46) | `CSI6_D0/D1`, `CSI7_D0/D1` | Ch 3 (`CAM3_I2C`) | `TRG_CAM3_3V3` |

*(Note: Verify `CSI1_CLK`, `CSI3_CLK`, `CSI5_CLK`, `CSI7_CLK` are left unconnected in 4-lane mode—only the even-brick clock `CSI0/2/4/6_CLK` is used per 4-lane camera.)*

## Corrected 22-Pin Host FPC Pinout (Bottom-Contact, Regular Host)
Matches Vision Components' official manual (§1.4.1 "Processor board (22 Pin) regular"), NVIDIA Jetson Orin Nano (`J20`/`J21`), and Forecr `DSADDON`/`DSBOARD-ORNX` bottom-contact sockets when used with Vision Components' shielded `EK004418` cable:

| Host Pin | Sensor Pin | Signal | Notes |
|---------:|-----------:|--------|-------|
| **1** | 22 | **`Vcc3V3`** | 3.3V ± 5% at camera input |
| **2** | 21 | `I2C_SDA` | 3.3V LVCMOS |
| **3** | 20 | `I2C_SCL` | 3.3V LVCMOS |
| **4** | 19 | `GND` | |
| **5** | 18 | `flash_from_sensor` | 3.3V LVCMOS strobe output |
| **6** | 17 | `trigger_to_sensor` | 3.3V LVCMOS trigger input |
| **7** | 16 | `GND` | |
| **8** | 15 | `CSI_DAT3_P` | Odd CSI brick `D1_P` (`CSI1/3/5/7_D1_P`) |
| **9** | 14 | `CSI_DAT3_N` | Odd CSI brick `D1_N` |
| **10** | 13 | `GND` | |
| **11** | 12 | `CSI_DAT2_P` | Odd CSI brick `D0_P` (`CSI1/3/5/7_D0_P`) |
| **12** | 11 | `CSI_DAT2_N` | Odd CSI brick `D0_N` |
| **13** | 10 | `GND` | |
| **14** | 9 | `CSI_CLK_P` | Even CSI brick `CLK_P` (`CSI0/2/4/6_CLK_P`) |
| **15** | 8 | `CSI_CLK_N` | Even CSI brick `CLK_N` |
| **16** | 7 | `GND` | |
| **17** | 6 | `CSI_DAT1_P` | Even CSI brick `D1_P` (`CSI0/2/4/6_D1_P`) |
| **18** | 5 | `CSI_DAT1_N` | Even CSI brick `D1_N` |
| **19** | 4 | `GND` | |
| **20** | 3 | `CSI_DAT0_P` | Even CSI brick `D0_P` (`CSI0/2/4/6_D0_P`) |
| **21** | 2 | `CSI_DAT0_N` | Even CSI brick `D0_N` |
| **22** | 1 | **`GND`** | |

## Verification Checklist
- [x] Visually/multimeter-verified physical `EK004418 V1.1` cable (`Type A` straight-through, same-side contacts) and end-to-end `GND`/`+3.3 V` polarity against `VC MIPI IMX568` (`VK000636`) — **22-for-22 match** with Hirose `FH12-22S-0.5SH(55)`.
- [x] Extracted Rogue `AGX202` `P1` position & M2.5 standoff coordinates from `AGX202_3DMODELS.zip` and bench-confirmed `4.9–5.15 mm` standoffs (`QTH-060-01-L-D-A`, 5.0 mm) + `P1` Pin-1 orientation (`+3.3 V` NE on pins `118/120`, North 45° chamfers).
- [x] Selected local `TPS563201` `12V → 3.318V` buck (from `P1` pins 55–58, with `R5`/`R6` 0805 fallback to Rogue `3.3V`) + 5× `AP2171WG-7` current-limited load switches.
- [x] Migrated all KiCad symbols/footprints to KiCad 10 standard + local project libraries with **0 ERC / 0 DRC errors / 0 DRC warnings / 0 unconnected** and live JLCPCB 3D placement verification.
- [ ] Confirm `vc_mipi_nvidia` 4-lane DTS overlay (`#if VC_MIPI_LANES == 4`, `PIX_CLK_HZ`, `serial_a`/`c`/`e`/`g`) and `ICM-45686` driver bring-up on Connect Tech's Rogue BSP (tracked in `software/`).
