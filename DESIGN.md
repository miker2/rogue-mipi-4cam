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
  - Mating connector on this board: **`QTH-060-01-L-D-A`** (5 mm stack height) — *changed from Antmicro's `-03` (11 mm DevKit stack height)*, pending mechanical clearance check against the custom aluminum bracket.
  - Note: Rogue `P1` pins **55, 56, 57, 58** carry **`+12V` (up to 2A)** (differs from NVIDIA DevKit `J509`); pins **108, 110, 118, 120** all carry **`3.3V`** (`CTIM-00086`, pp. 21–22).
- **Power Architecture (3.3V, ≥ 1.0 A budget)**:
  - Each `VC MIPI IMX568` draws up to **`180 mA @ 3.3V`** active (`45 mA` standby) with **`3.3V ± 5%` (`3.135V` min) required at the camera input** (`VC_MIPI_Camera_Module_Manual.html`, §1.2).
  - 4 cameras = **`720 mA` max** + board ICs/LEDs + QWIIC (`J4`) → design for **≥ 1.0 A** with minimal voltage drop (prefer low-`R_on` current-limited load switches such as `TPS22918` / `AP22811` over high-resistance 0603 PPTC polyfuses).
  - **Recommended option**: Generate clean local `3.3V` (e.g., 2A synchronous buck) directly from Rogue `P1` **`+12V` (pins 55–58, rated 2A = 24W)** to avoid overloading the Rogue's carrier `3.3V` rail and to hold `3.3V` tightly regulated near the FPC sockets.
- **I²C Mux & Level Translation**:
  - **Recommended simplification**: Replace Antmicro's `U2` (`NTS0102`) + `U1` (`PCA9547`) with a single **`TCA9548A`** at address **`0x70`** powered at **`1.8V`** (`J1` pin 102) on `I2C3` (`J1` pins 75/77 = `i2c@3180000`).
  - `TCA9548A` natively performs 1.8V↔3.3V pass-FET translation (`V_CC` range `1.65V–5.5V`), powers up with all channels disabled, removes `NTS0102` pull-up sensitivity, and matches `vc_mipi_nvidia`'s `Forecr_DSADDON_OrinAGX` (`tca9548@70`) verbatim.
- **External Sync (`J6`, JST SH 1×9) — Redesign Required (Do NOT Copy Antmicro's `Q1`/`R23`/`R42` As-Is)**:
  - Keep `J6` + ESD protection (`D6`, `D7`) and 3 sync modes (Jetson `FSYNC1` on `J1` pin 85, external 3.3V trigger input on `J6` pin 2, and camera-to-camera master/slave).
  - **Fix 1**: Isolate 1.8V Jetson `FSYNC1` (`J1` pin 85) from 3.3V `EXT_CAM_SYNC` (`J6` pin 2) — never populate both `R23` and `R42` onto the same gate node!
  - **Fix 2**: Replace `Q1` (`BSS138AKA`, marginal `V_GS(th,max)=1.5V` at 1.8V drive and inverting) with a proper 1.8V→3.3V non-inverting buffer (e.g., `SN74LV1T34` / `SN74AXC1T45`) or dedicated mux/OR-gate.
  - **Fix 3**: IMX568 separates **`trigger_to_sensor` (host pin 6)** and **`flash_from_sensor` (host pin 5)** — route `VSYNC_CAMx_3V3` to host pin 6 (`TRG`) and expose at least `CAM0` (or all 4) host pin 5 (`FLASH`) via optional 0 Ω jumper / `J6` for master/slave sync.
- **Keep QWIIC (`J4`, JST SH 1×4)**: 3.3V `AUX_I2C` (`GND`, `3V3_AUX_F`, `AUX_I2C_SDA`, `AUX_I2C_SCL`) on mux Ch 6.
- **Remove from Antmicro Baseline**:
  - **5V boost (`U3` `MAX1708EEE+`) & support**: `U3`, `L1`, `D8`, `C9`, `C10`, `C11`, `C12`, `R22`, `R34`, `R35`, `R40`, `TP23`.
  - **5V camera rails & LEDs**: `F2`, `F4`, `C2`, `C4`, `R4`, `R6`, `D2`, `D4`.
  - **Liquid lens (`J5`)**: `J5`, `F6`.
- **ESD Protection**: Add ultra-low-capacitance (`< 0.5 pF`) TVS arrays across MIPI pairs and `I2C`/`TRG` on all 4 camera ports (Antmicro only protected `CAM3_I2C`, `AUX_I2C`, and `VSYNC`).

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

## Remaining Pre-Layout Checklist
- [ ] Visually/multimeter-verify physical `EK004418 V1.1` cable pin 1 ↔ pin 22 continuity and contact side against a bottom-contact 22-pin FPC socket datasheet (e.g., Molex `54548-2271` / TE / Amphenol) before PCB layout.
- [ ] Extract Rogue `AGX202` `P1` position and M2.5 5 mm standoff coordinates from `AGX202_3DMODELS.zip` and measure clearance against your custom aluminum bracket to finalize board outline, mounting holes, and `QTH-060-01` vs `-02`/`-03` stack height.
- [ ] Decide on local `12V → 3.3V` buck (from `P1` pins 55–58) vs. Rogue `3.3V` rail (pins 108/110/118/120), plus per-port load switches.
- [ ] Migrate KiCad symbols/footprints off missing Antmicro external libraries to KiCad 9 standard / local project libraries so ERC & DRC run with 0 warnings/errors.
- [ ] Confirm `vc_mipi_nvidia` 4-lane DTS overlay (`#if VC_MIPI_LANES == 4`, `PIX_CLK_HZ`, `serial_a`/`c`/`e`/`g`) on Connect Tech's Rogue BSP.
