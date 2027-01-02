# JLCPCB Manufacturing & Assembly Package (`rogue-mipi-4cam` — Rev B.1)

> Regenerated on 2027-01-01 from the re-routed Rev B.1 board. Placement was checked live in JLCPCB's 3D viewer the same day, both sides, after correcting 26 rotations. Use these CPL files, not older ones. **Before ordering:** have JLCPCB confirm the pair width for 100 Ω.

## 1. Files Included
- **`rogue-mipi-4cam-gerbers.zip`** *(not tracked in git — built from `fab/gerbers/` via `export_pcba_package.py` or `zip -j`, and published in Google Drive / GitHub Releases)* — Complete 4-layer Gerbers (`F.Cu`, `In1.Cu`, `In2.Cu`, `B.Cu`, Solder Mask, Silkscreen, Paste, `Edge.Cuts`) + Excellon PTH/NPTH drill files.
- **Default Upload Package — Full Two-Sided PCBA with TDK `ICM-45686` (`C22459454`, `$8.13`) + `U14`/`C28`/`R53`/`R54`/`R56` Fixes + Bottom `J1` Included *(Recommended — Only THT `J6` DIY!)*:**
  - **`rogue-mipi-4cam-jlcpcb-bom.csv`** (**31 lines / 127 SMD parts**: 126 Top incl. `U10 = ICM-45686`, `U14` `CAM_SYNC_3V3→1V8` buffer, `C28`, `R53`, `R54`, `R56` + Bottom `J1` `C116054`, all codes matched; recheck stock on the day, LED `C125093` was down to 849 on 2027-01-01; `R55`/`R57` `0 Ω` DNP and THT `J6` `FTSH-105-01-L-D-RA` excluded for 60 s manual iron-soldering).
  - **`rogue-mipi-4cam-jlcpcb-cpl.csv`** (**127 SMD placements**, all checked in JLCPCB's 3D viewer and against its footprint data on 2027-01-01).
- **Budget Top-Only Variant — Single-Sided Top PCBA with `ICM-45686` on Top (`J1` + `J6` DIY):**
  - **`rogue-mipi-4cam-jlcpcb-top-only-bom.csv`** (**30 lines / 126 Top SMD parts**; JLCPCB populates `ICM-45686` LGA-14 + all top SMD; reflow bottom `J1` locally and iron-solder `J6`).
  - **`rogue-mipi-4cam-jlcpcb-top-only-cpl.csv`** (**126 Top SMD placements**).
- **No-IMU Variant — Two-Sided PCBA with `U10` + `J6` DNP:**
  - **`rogue-mipi-4cam-jlcpcb-no-imu-bom.csv`** & **`rogue-mipi-4cam-jlcpcb-no-imu-cpl.csv`** (**30 lines / 126 SMD parts**, 125 Top + Bottom `J1`; footprint `U10` also accepts drop-in Bosch `BMI323`/`BMI270` or TDK `ICM-42688-P`/`ICM-45686`).
- **Verified JLCPCB CCW CPL Rotation Offsets (applied to all variants):** `U1`/`U11` (`-90°`), `U2`/`U3`/`U12`/`U13`/`U14` (`+180°`), `U4`/`U5–U9` (`+270°`), `D1–D18`/`D25–D26` (`+270°`), `J1` (`+180°`, chamfers North matching Rogue `P1` & `B.SilkS`, alignment pegs South into NPTH holes), `J8` (`+180°`), `U10` (`ICM-45686` `C22459454`)/`J2–J5`/`J7`/`D19–D24`/`L1`/`FB1`/passives (`0°`).
- **DIY / Hand-Populated Parts (Qty 1 per board, Digi-Key / Mouser):**
  - `J6` *(all variants)*: Samtec `FTSH-105-01-L-D-RA` (2×5 `1.27 mm` right-angle THT)
  - `J1` *(top-only variant only)*: Samtec `QTH-060-01-L-D-A` (120-pin `0.5 mm` bottom mezzanine, `5.0 mm` stack height)

## 2. Exact JLCPCB PCB Order Settings (Required for 100 Ω MIPI CSI-2)
- **Revision:** **Rev B.1** (`64.2 × 42.2 mm` main orthogonal rectangle + 45° structural chamfer to SE `MH2` ear, `78.0 × 42.2 mm` overall bounding box; Rev A trapezoid preserved on GitHub tag `v1.0-revA` / branch `revA`).
- **Layers:** 4 Layers
- **PCB Thickness:** `1.6 mm`
- **Impedance Control:** **YES — Select `JLC04161H-3313` Stackup** (FREE standard 4-layer stackup!)
  - All 20 pairs run as `0.13 mm` lines with a `0.15 mm` gap, on `F.Cu` over `In1.Cu` and `B.Cu` over `In2.Cu` only. Our 2D field solve gives about `95 Ω`. Ask JLCPCB to confirm or adjust the width for `100 Ω` differential.
- **Panel rails:** routed or tab rails on the west edge, **not V-cut**: `R1`–`R4` pads are `0.37 mm` from it.
- **Outer / Inner Copper Weight:** `1 oz` (`35 µm`) outer / `0.5 oz` (`17.5 µm`) inner
- **Surface Finish:** **ENIG** (recommended for `0.5 mm` pitch `J1`, `J2`–`J5`, `D1`–`D26`, and `U10` LGA-14)
- **Min Trace / Space:** `0.108 mm / 0.108 mm` (JLCPCB 4-layer limit `0.09 mm / 0.09 mm`)
- **Min Via Size / Drill:** `0.38 mm / 0.20 mm`. 743 tented vias, each at least `0.12 mm` from every SMD pad, none in a pad, none under `U10` or `L1`.
- **PCB Assembly:**
  - **Top Side (`F.Cu`):** 126 SMD parts (`Economic` Single-Sided Top PCBA eligible!) + 1 THT right-angle header **`J6`** (`Samtec FTSH-105-01-L-D-RA`, 2×5 `1.27 mm` pitch — hand-soldered or THT add-on).
  - **Bottom Side (`B.Cu`):** ONLY **`J1`** (`Samtec QTH-060-01-L-D-A`, `5.0 mm` stack height bench-confirmed at `4.9–5.15 mm`).

## 3. Pre-Order Bench Checklist
- [x] **M2.5 standoff height & spacing** verified on Rogue `AGX202` Rev D (`4.9–5.15 mm` → `QTH-060-01-L-D-A` 5 mm, all 3 hole spacings within `< 1 mm`, `P1` North chamfers + `+3.3 V` NE on pins `118/120`).
- [x] **`EK004418 V1.1` FPC cable + `VC MIPI IMX568` (`VK000636`)** continuity-verified (same-side Type A straight-through, 22-for-22 match with `FH12-22S-0.5SH(55)`).
- [ ] **2-Camera Stereo DNP Option (optional):** See `docs/COST_DOWN_ANALYSIS.md` to leave `J4`/`J5` (or `J2`/`J5`) + their ESDs/load switches unpopulated on an initial stereo-only batch (`-21%` BOM savings, same PCB).
