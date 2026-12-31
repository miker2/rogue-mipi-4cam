# JLCPCB Manufacturing & Assembly Package (`rogue-mipi-4cam` — Rev B)

## 1. Files Included
- **`rogue-mipi-4cam-gerbers.zip`** — Complete 4-layer Gerbers (`F.Cu`, `In1.Cu`, `In2.Cu`, `B.Cu`, Solder Mask, Silkscreen, Paste, `Edge.Cuts`) + Excellon PTH/NPTH drill files.
- **Default Upload Package — Two-Sided PCBA with `U10` + `J6` DNP/DIY *(Recommended Balance)*:**
  - **`rogue-mipi-4cam-jlcpcb-bom.csv`** (**30 lines / 121 SMD parts**: 120 Top + Bottom `J1` `C116054`, 100% matched & in stock on JLCPCB, zero Code 605 warnings; `U10` `ICM-42688-P` and THT `J6` `FTSH-105-01-L-D-RA` omitted for DIY to save `~$46` vs JLC's TDK `U10` price while letting JLC reflow `0.5 mm` 120-pin bottom `J1`).
  - **`rogue-mipi-4cam-jlcpcb-cpl.csv`** (**121 SMD placements**, 100% live-verified in JLCPCB's 3D viewer).
- **Budget Top-Only Variant — Single-Sided Top PCBA with `J1` + `U10` + `J6` DNP/DIY *(Lowest Cost)*:**
  - **`rogue-mipi-4cam-jlcpcb-top-only-bom.csv`** (**29 lines / 120 Top SMD parts**; eliminates double-sided setup + JLC `J1`/`U10` cost; reflow `J1` + `U10` locally and iron-solder `J6`).
  - **`rogue-mipi-4cam-jlcpcb-top-only-cpl.csv`** (**120 Top SMD placements**).
- **Full SMD Variant — Two-Sided PCBA with Only THT `J6` DIY:**
  - **`rogue-mipi-4cam-jlcpcb-full-bom.csv`** & **`rogue-mipi-4cam-jlcpcb-full-cpl.csv`** (**31 lines / 122 SMD parts**, all SMD including `U10` + `J1` populated by JLCPCB).
- **Verified JLCPCB CCW CPL Rotation Offsets (applied to all variants):** `U1`/`U11` (`-90°`), `U2`/`U3`/`U12`/`U13` (`+180°`), `U4`/`U5–U9` (`+270°`), `D19–D24` (`+180°`), `J8` (`+180°`), `U10`/`J1`/`J2–J5`/`J7`/`D1–D18`/`D25–D26`/`L1`/`FB1`/passives (`0°`).
- **DIY / Hand-Populated Parts (Qty 1 per board, Digi-Key / Mouser):**
  - `J6` *(all variants)*: Samtec `FTSH-105-01-L-D-RA` (2×5 `1.27 mm` right-angle THT)
  - `U10` *(default & top-only)*: TDK InvenSense `ICM-42688-P` (LGA-14 `2.5×3.0 mm`)
  - `J1` *(top-only only)*: Samtec `QTH-060-01-L-D-A` (120-pin `0.5 mm` bottom mezzanine, `5.0 mm` stack height)

## 2. Exact JLCPCB PCB Order Settings (Required for 100 Ω MIPI CSI-2)
- **Revision:** **Rev B** (`64.2 × 42.2 mm` main orthogonal rectangle + 45° structural chamfer to SE `MH2` ear, `78.0 × 42.2 mm` overall bounding box; Rev A trapezoid preserved on GitHub tag `v1.0-revA` / branch `revA`).
- **Layers:** 4 Layers
- **PCB Thickness:** `1.6 mm`
- **Impedance Control:** **YES — Select `JLC04161H-3313` Stackup** (FREE standard 4-layer stackup!)
  - Verified via FieldForge full-wave planar MoM: `F.Cu`/`B.Cu` microstrip = `108.4 Ω` (`Sdd11 = -24.1 dB` @ 600 MHz), `In2.Cu` asymmetric stripline (with flooded `B.Cu` GND pour) = `92.8 Ω` (`Sdd11 = -23.8 dB`, `FEXT = -52.6 dB` @ 600 MHz).
- **Outer / Inner Copper Weight:** `1 oz` (`35 µm`) outer / `0.5 oz` (`17.5 µm`) inner
- **Surface Finish:** **ENIG** (recommended for `0.5 mm` pitch `J1`, `J2`–`J5`, `D1`–`D26`, and `U10` LGA-14)
- **Min Trace / Space:** `0.10 mm / 0.11 mm` (standard JLCPCB 4-layer capability: `0.09 mm / 0.09 mm`, zero surcharge)
- **Min Via Size / Drill:** `0.36 mm / 0.20 mm` (**DFM Via Audit verified:** 599/599 tented vias `>= +0.170 mm` clear of every SMD pad, `0` VIPPO/overlapping/thin-dam vias, permanent `No-Via` rule areas under `U10` `ICM-42688-P` and `L1` inductor — standard tented vias require zero VIPPO surcharge!)
- **PCB Assembly:**
  - **Top Side (`F.Cu`):** 121 SMD parts (`Economic` Single-Sided Top PCBA eligible!) + 1 THT right-angle header **`J6`** (`Samtec FTSH-105-01-L-D-RA`, 2×5 `1.27 mm` pitch — hand-soldered or THT add-on).
  - **Bottom Side (`B.Cu`):** ONLY **`J1`** (`Samtec QTH-060-01-L-D-A`, `5.0 mm` stack height confirmed by CTIM-00086 p.23).

## 3. Pre-Order Bench Checklist
1. **Verify M2.5 standoff height** on your Rogue `AGX202` (`5.0 mm` standard per CTIM-00086 → `QTH-060-01-L-D-A`).
2. **Continuity-beep one `EK004418 V1.1` FPC cable** Pin 1↔Pin 1 vs Pin 1↔Pin 22 before powering a camera.
3. **2-Camera Stereo DNP Option:** See `docs/COST_DOWN_ANALYSIS.md` to leave `J4`/`J5` (or `J2`/`J5`) + their ESDs/load switches unpopulated on an initial stereo-only batch (`-21%` BOM savings, same PCB).
