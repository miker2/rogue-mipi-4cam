# JLCPCB Manufacturing & Assembly Package (`rogue-mipi-4cam`)

## 1. Files Included
- **`rogue-mipi-4cam-gerbers.zip`** — Complete 4-layer Gerbers (`F.Cu`, `In1.Cu`, `In2.Cu`, `B.Cu`, Solder Mask, Silkscreen, Paste, `Edge.Cuts`) + Excellon PTH/NPTH drill files.
- **`rogue-mipi-4cam-jlcpcb-bom.csv`** — JLCPCB PCBA BOM with verified `LCSC Part #`, `MPN`, and `Manufacturer` (DNP parts `J9`, `R2`, `R19`, `R20`, `R34` excluded).
- **`rogue-mipi-4cam-jlcpcb-cpl.csv`** — JLCPCB Pick-and-Place Centroid file (Top SMD + Bottom `J1`).

## 2. Exact JLCPCB PCB Order Settings (Required for 100 Ω MIPI CSI-2)
- **Layers:** 4 Layers
- **Dimensions:** `75.0 × 40.2 mm` (chamfered trapezoid outline on `Edge.Cuts`)
- **PCB Thickness:** `1.6 mm`
- **Impedance Control:** **YES — Select `JLC04161H-3313` Stackup** (FREE standard 4-layer stackup!)
  - *Why `3313` (not `7628`):* Verified via FieldForge full-wave planar MoM — `0.0994 mm` 3313 prepreg (`εr = 4.05`) puts our `0.15 mm` MIPI differential pairs squarely in MIPI D-PHY `100 Ω ± 10%` (`~105 Ω` with LPI solder mask, `Sdd11 < -20 dB` @ 1.2 GHz), whereas `7628` (`0.2104 mm` prepreg) runs too high (`134 Ω`).
- **Outer Copper Weight:** `1 oz` (`35 µm`)
- **Inner Copper Weight:** `0.5 oz` (`17.5 µm`)
- **Surface Finish:** **ENIG** (recommended for `0.5 mm` pitch `J1` `QTH-060`, `J2`–`J5` `FH12`, `D1`–`D26` `USON-10`, and `U10` `ICM-42688-P` LGA-14)
- **Min Trace / Space:** `0.105 mm / 0.10 mm` (standard 4-layer capability: `0.09 mm / 0.09 mm`, zero surcharge)
- **Min Via Size / Drill:** `0.38 mm / 0.20 mm` (standard 4-layer capability: `0.20 mm` drill, zero surcharge)
- **Via Covering:** Tenting (or Epoxy Filled & Capped — free on JLCPCB 4-layer!)
- **PCB Assembly:** Economic or Standard PCBA (Top side = 126 SMD parts; Bottom side = `J1` `QTH-060-01-L-D-A` — note `J1` is supplied separately from Samtec/DigiKey or JLCPCB Global Sourcing Parts and can be hand-soldered or double-sided PCBA).

## 3. Pre-Order Bench Verification Checklist
1. **Caliper M2.5 standoff height** on your Rogue `AGX202` carrier (`5.0 mm` → order `QTH-060-01-L-D-A`; `8.0 mm` → order `QTH-060-02-L-D-A` — identical PCB footprint).
2. **Continuity-beep one `EK004418 V1.1` FPC cable** Pin 1↔Pin 1 vs Pin 1↔Pin 22 to confirm straight-through vs reversed bottom-contact orientation before powering a camera.
3. **Check 2-Camera Stereo DNP option** in `docs/COST_DOWN_ANALYSIS.md` if you only want to populate `CAM0` & `CAM1` on your first batch (`-21%` BOM savings, same PCB).
