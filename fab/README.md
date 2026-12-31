# JLCPCB Manufacturing & Assembly Package (`rogue-mipi-4cam` — Rev A)

## 1. Files Included
- **`rogue-mipi-4cam-gerbers.zip`** — Complete 4-layer Gerbers (`F.Cu`, `In1.Cu`, `In2.Cu`, `B.Cu`, Solder Mask, Silkscreen, Paste, `Edge.Cuts`) + Excellon PTH/NPTH drill files.
- **Default Upload Package — 100% SMD Two-Sided Turnkey PCBA (incl. `ICM-45686` `C22459454`, Vertical SMD `J6` `C5155080`, & Bottom `J1` `C116054`):**
  - **`rogue-mipi-4cam-jlcpcb-bom.csv`** (**32 lines / 123 SMD parts**: 122 Top incl. `U10 = ICM-45686` & `J6 = FTSH-105-01-L-DV-K` + Bottom `J1`, 100% expanded designators, all verified in-stock JLCPCB LCSC codes, zero Code 605 warnings).
  - **`rogue-mipi-4cam-jlcpcb-cpl.csv`** (**123 SMD placements** with all verified JLCPCB CCW CPL rotation offsets applied).
- **Budget Top-Only Variant (`J1` DIY):**
  - **`rogue-mipi-4cam-jlcpcb-top-only-bom.csv`** & **`rogue-mipi-4cam-jlcpcb-top-only-cpl.csv`** (**31 lines / 122 Top SMD parts**).
- **No-IMU Variant (`U10` DNP):**
  - **`rogue-mipi-4cam-jlcpcb-no-imu-bom.csv`** & **`rogue-mipi-4cam-jlcpcb-no-imu-cpl.csv`** (**31 lines / 122 SMD parts**).
- **Verified JLCPCB CCW CPL Rotation Offsets:** `U1`/`U11` (`-90°`), `U2`/`U3`/`U12`/`U13` (`+180°`), `U4`/`U5–U9` (`+270°`), `D19–D24` (`+180°`), `J1` (`+180°`, chamfers North matching Rogue `P1` & `B.SilkS`, alignment pegs South into NPTH holes), `J8` (`+180°`), `U10` (`ICM-45686` `C22459454`)/`J2–J5`/`J6`/`J7`/`D1–D18`/`D25–D26`/`L1`/`FB1`/passives (`0°`).

## 2. Exact JLCPCB PCB Order Settings (Required for 100 Ω MIPI CSI-2)
- **Revision:** **Rev A** (`75.0 × 40.2 mm` chamfered trapezoid; recommended Rev B orthogonal layout with `U14`/`R53`/`R54`/`R55` is on branch `main` / tag `v2.0-revB`).
- **Layers / Thickness / Finish:** 4 Layers | `1.6 mm` | **ENIG** | **Stackup: `JLC04161H-3313`** (FREE controlled-impedance stackup)
- **Min Trace / Space:** `0.096 mm / 0.10 mm` (standard JLCPCB 4-layer capability: `0.09 mm / 0.09 mm`, zero surcharge)
- **Min Via Size / Drill:** `0.38 mm / 0.20 mm` (**Strict Via-DFM Audit verified:** `631/631` tented vias `>= +0.232 mm` clear of every SMD pad, `0` VIPPO/overlapping/thin-dam vias, permanent `No-Via` rule areas under `U10` (`ICM-45686`) and `L1` inductor!)
