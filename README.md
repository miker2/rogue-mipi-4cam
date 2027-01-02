# `rogue-mipi-4cam` — 4-Camera MIPI CSI-2 + Dual-IMU Adapter for Connect Tech Rogue AGX202

4-layer KiCad 10 PCB adapter board connecting the **Connect Tech Rogue AGX202** carrier (NVIDIA Jetson AGX Orin `P1` 120-pin Samtec `QSH-060`) to **4× 4-lane MIPI CSI-2 cameras** (`22-pin 0.5 mm` Hirose `FH12-22S-0.5SH(55)` FPCs, e.g., Vision Components `VC MIPI IMX568` with `EK004418 V1.1` shielded cables, plus event/ToF/thermal CSI-2 modules), an onboard **`ICM-45686` 6-axis IMU**, an external SPI IMU port (`J8`), hardware frame sync (`J6`), and Qwiic I2C (`J7`).

> **Google Drive Project Folder (Reports, BOM CSV/XLSX, Schematics, SI Analysis & Renders):**
> [rogue-mipi-4cam on Google Drive](https://drive.google.com/drive/folders/1Du-SfwPMhLBqXNftphR3cMeqwflW5jQc)

---

## Hardware Revisions

Both revisions share the same 6-sheet hierarchical architecture, 10-pin `J6` sync pinout, and **TDK `ICM-45686`** IMU (`C22459454`), verified with **0 ERC / 0 DRC errors / 0 DRC warnings / 0 unconnected items** in KiCad 10, **strict via-DFM** (`0` VIPPO, `0` thin solder-mask dams, `0` vias under `U10`/`L1`), and an unbroken **`In1.Cu` solid GND reference plane** on JLCPCB's 4-layer `JLC04161H-3313` controlled-impedance stackup:

| Revision | Branch / Tag | Board Outline | `J6` Sync Connector | Key Differences |
|---|---|---|---|---|
| **Rev B.1 (Recommended)** | Re-routed Rev B, not yet tagged. **Do not order `v2.0-revB`** ([why](docs/REVB_REVIEW.md)) | `64.2 × 42.2 mm` orthogonal rectangle + 45° structural chamfer to SE `MH2` ear (`78.0 mm` max width) | Samtec `FTSH-105-01-L-D-RA` (2×5 `1.27 mm` right-angle THT, South-facing) | 100% `0°/90°` orthogonal placement; `J8` moved North between `J3` & `MH3`; East-facing horizontal Qwiic `J7`; adds zero-extra-BOM-line `U14`/`C28` (`CAM_SYNC_3V3→1V8` to `U10`), `R53` (`10 kΩ` `CAM_INT1` pull-down), `R54`/`R55` (`FRSYNC2` `CLKIN` option), & `R56`/`R57` (`CAM_VDD_SYS_EN` `P1.119`/`PAC.07` `IMU2_CS#` fallback); full clearance around `P13` uSD, `P11` fan, low-profile USB-C ports, and heatsink. |
| **Rev A** | `revA` / `v1.0-revA` | `75.0 × 40.2 mm` chamfered trapezoid | Samtec `FTSH-105-01-L-DV-K` (2×5 `1.27 mm` vertical SMD, shrouded, `C5155080`) | Original compact trapezoid layout; updated with all 15 verified JLCPCB LCSC codes, `ICM-45686`, strict via-DFM, and clean `B.SilkS`. |

---

## Key Features

- **Carrier Interface (`J1`)**: Bottom-side Samtec `QTH-060-01-L-D-A` (5 mm stack height) matching Connect Tech Rogue AGX202 `P1` (`QSH-060-01-L-D`), with 3× M2.5 mounting holes (`MH1`–`MH3`).
- **4× 4-Lane MIPI CSI-2 (`J2`–`J5`)**: Standard 22-pin `0.5 mm` FPC sockets (`FH12-22S-0.5SH(55)`) routed as coupled, length-matched pairs over solid ground (`F.Cu` over `In1.Cu`, `B.Cu` over `In2.Cu`) and TI `TPD4E05U06DQAR` low-capacitance (`0.42 pF`) flow-through ESD arrays.
- **Power Distribution**: Onboard `TPS563201` 12V→3.3V buck regulator + 5× `AP2171WG-7` current-limited load switches (4× per-camera + 1× Aux).
- **I2C & Hardware Frame Sync (`J6`, `J7`)**: `TCA9548APWR` 8-channel I2C mux, contention-free `SN74LV1T34` + `SN74LVC2G32` 1.8V→3.3V frame sync fanout on `J6` (2×5 `1.27 mm`), and Qwiic I2C on `J7` (`SM04B-SRSS-TB`).
- **Dual-IMU VIO (`U10`, `J8`)**: Onboard TDK `ICM-45686` (BalancedGyro™) plus vertical 8-pin JST SH (`BM08B-SRSS-TB`) external SPI + `FSYNC` header (`J8`) for a stereo-center IMU daughterboard, with unused `P1` pins broken out to a DNP `2×12` header (`J9`).

---

## Repository Structure

- `rogue-mipi-4cam.kicad_pro` / `.kicad_sch` / `.kicad_pcb` — KiCad 10 project, 6-sheet hierarchical schematic, and 4-layer routed PCB.
- `DESIGN.md`, `BOM.md`, `MECHANICAL.md`, `NOTES.md` — Architecture, component selection, mechanical clearances, and engineering notes.
- `docs/` — Rendered schematics PDF (`rogue-mipi-4cam-schematics.pdf`), CSV & live KiCost XLSX BOMs, `COST_DOWN_ANALYSIS.md`, 4-layer PCB renders (`pcb_revB_routed.png`, `rect_mockup_v6.png`), and reference manuals.
- `sim/` — Signal and supply report for the routed board (`si_verification_report.md`). The S-parameter files and plots are from the old Rev B study of an ideal pair.
- `fab/` — Ready-to-order JLCPCB 4-layer (`JLC04161H-3313`) Gerbers (`rogue-mipi-4cam-gerbers.zip`), PCBA BOM (`rogue-mipi-4cam-jlcpcb-bom.csv`), Pick-and-Place CPL (`rogue-mipi-4cam-jlcpcb-cpl.csv`), and ordering instructions (`fab/README.md`).

---

## Attribution & License

Derived from the [Antmicro Jetson AGX CSI Adapter](https://github.com/antmicro/jetson-agx-csi-adapter) (Copyright © 2022–2024 Antmicro).
Published under the [Apache-2.0](LICENSE) license.
