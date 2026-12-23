# Signal Integrity (SI) Verification Report — `rogue-mipi-4cam`

**Board:** `rogue-mipi-4cam` (4-layer `75.0 × 40.2 mm`, Connect Tech Rogue `AGX202` → 4× 4-lane MIPI CSI-2 + Dual-IMU VIO)  
**Target Stackup:** JLCPCB **`JLC04161H-3313`** (`1.6 mm`, `1 oz` outer / `0.5 oz` inner, `0.0994 mm` 3313 prepreg $\varepsilon_r = 4.05$, `1.265 mm` FR-4 core $\varepsilon_r = 4.40$, $\tan\delta = 0.020$, `15 µm` LPI solder mask $\varepsilon_r = 3.80$, ENIG finish)  
**Verification Toolchain:**
1. **FieldForge** (`0xSufi/fieldforge`, shielded layered-Green's-function planar Method-of-Moments full-wave EM solver)
2. **Antmicro `si-wrapper` v0.9.0** (`antmicro/kicad-si-simulation-wrapper`, KiCad 10.0.9 controlled-impedance netclass auditor & `gerber2ems`/openEMS trace slicer)
3. **KiCad 10.0.9 Official DRC & ERC:** **0 Errors, 0 Warnings, 0 Unconnected Items** (PCB & Schematics)

---

## 1. Executive Summary — Issues Caught & Fixed by EM/SI Analysis

| # | Issue Detected by FieldForge / Antmicro | Before Fix | Fix Applied | After Fix (Verified) | Status |
|---|---|---|---|---|---|
| **1** | **Outer-layer MIPI impedance too high on `JLC04161H-7628`** (`h = 0.2104 mm` prepreg) | $Z_{\text{diff}} = 128.7\ \Omega$ (`+28.7%`, FAIL), $S_{dd11} = -14.2\ \text{dB}$ @ 600 MHz | Switched 4-layer stackup to standard FREE **`JLC04161H-3313`** (`h = 0.0994 mm` prepreg) & embedded physical stackup in `.kicad_pcb` | **$Z_{\text{diff}} = 108.4\ \Omega$** (`+8.4%`, PASS), **$S_{dd11} = -24.1\ \text{dB}$**, **$S_{dd21} = -0.083\ \text{dB}$** | **FIXED** |
| **2** | **`In2.Cu` MIPI traces lacked tight ground reference without `B.Cu` GND pour** (referenced to `In1.Cu` across `1.265 mm` core) | $Z_{\text{diff}} = 126.6\ \Omega$ (`+26.6%`, FAIL), $S_{dd11} = -14.3\ \text{dB}$, $\text{NEXT} = -10.8\ \text{dB}$, $\text{FEXT} = -14.9\ \text{dB}$ | Added full-board **`B.Cu` `GND` copper pour** (`0.14 mm` clr, island removal ON) + **13 return-path `GND` stitching vias** (total **210 GND vias**) | **$Z_{\text{diff}} = 92.8\ \Omega$** (`-7.2%`, PASS), **$S_{dd11} = -23.8\ \text{dB}$** (`+9.5 dB`), **$\text{NEXT} = -20.6\ \text{dB}$**, **$\text{FEXT} = -52.6\ \text{dB}$** (`+37.7 dB`!) | **FIXED** |
| **3** | **Redundant `0.11 mm` antenna loop on `CSI7_D0_P`** around `J5-10`/`J5-11` | Extra `~3.0 mm` parallel loop + extra via near `J5-10` | Pruned all 17 redundant loop segments & via cleanly while preserving `0.15 mm` primary route | Clean single-path `CSI7_D0_P` (`35.07 mm`), `J5-10` GND cleanly escaped | **FIXED** |
| **4** | **Non-standard netclass names rejected by Antmicro `si-wrapper`** | `MIPI_100R` failed `^\d+Ohm-` regex | Adopted Antmicro controlled-impedance naming (`100Ohm-DIFF-MIPI`, `50Ohm-SE-SPI`) in `.kicad_pro` | All 40 MIPI nets + 4 SPI nets auto-recognized & sliced cleanly (`0 DRC`) | **FIXED** |

![FieldForge Full-Wave Planar MoM S-Parameters Before vs After Fixes](fieldforge_sparam_plot.png)

---

## 2. FieldForge Full-Wave Planar MoM Results (`sim/fieldforge_em_results.json`)

All solves use FieldForge's exact shielded layered Green's function rooftop MoM on the physical `JLC04161H-3313` stackup (`40 mm` reference channel for MIPI, exact PCB parallel-run lengths for crosstalk, `24 mm` for IMU SPI). Touchstone `.s4p`/`.s2p` files are stored in [`sim/`](./).

### 2.1 MIPI CSI-2 Differential Pairs (`0.15 mm` width / `0.15 mm` gap)

Target spec for Vision Components `VC MIPI IMX568` (4-lane MIPI D-PHY v1.2, `<= 1.2 Gbps/lane`, **Nyquist = `600 MHz`**):
- Differential impedance: **$100\ \Omega \pm 10\%$ (`90–110 Ω`)**
- Return loss $S_{dd11}$: **$< -10\ \text{dB}$** through 1.2 GHz
- Channel insertion loss $S_{dd21}$: **$< 3\ \text{dB}$** (adapter budget $< 0.5\ \text{dB}$)

| Channel / Layer | Freq (MHz) | $Z_{\text{diff}}$ ($\Omega$) | $S_{dd11}$ (dB) | $S_{dd21}$ (dB) | Touchstone File | Verdict |
|---|---:|---:|---:|---:|---|---|
| **Final `F.Cu` / `B.Cu` Microstrip** (`JLC3313` + 15 µm mask) | **600** | **108.42** | **-24.11** | **-0.083** | `rogue_mipi_fcu_3313.s4p` | **PASS** |
| **Final `F.Cu` / `B.Cu` Microstrip** (`JLC3313` + 15 µm mask) | **1200** | **108.60** | **-21.94** | **-0.168** | `rogue_mipi_fcu_3313.s4p` | **PASS** |
| **Final `F.Cu` / `B.Cu` Microstrip** (`JLC3313` + 15 µm mask) | 2400 | 107.07 | -31.95 | -0.280 | `rogue_mipi_fcu_3313.s4p` | **PASS** |
| **Final `In2.Cu` Stripline** (with `B.Cu` GND pour) | **600** | **92.75** | **-23.83** | **-0.110** | `rogue_mipi_in2_3313.s4p` | **PASS** |
| **Final `In2.Cu` Stripline** (with `B.Cu` GND pour) | **1200** | **92.95** | **-24.08** | **-0.194** | `rogue_mipi_in2_3313.s4p` | **PASS** |
| **Final `In2.Cu` Stripline** (with `B.Cu` GND pour) | 2400 | 92.04 | -24.04 | -0.379 | `rogue_mipi_in2_3313.s4p` | **PASS** |
| *Old `F.Cu` on `JLC04161H-7628` (before Fix #1)* | *600* | *128.67* | *-14.24* | *-0.229* | *(replaced)* | *FAIL* |
| *Old `In2.Cu` without `B.Cu` GND (before Fix #2)* | *600* | *126.60* | *-14.28* | *-0.240* | *(replaced)* | *FAIL* |

### 2.2 Worst-Case Routed Parallel Crosstalk Couples (Extracted Directly from `.kicad_pcb`)

Every same-layer parallel segment pair across different high-speed nets was extracted from `rogue-mipi-4cam.kicad_pcb` and simulated at its worst-case minimum edge-to-edge gap and total parallel run length:

| Crosstalk Couple (Actual Routed Geometry) | Parallel Run | Min Gap | Layer | NEXT @ 600 MHz | FEXT @ 600 MHz | NEXT @ 100 MHz | Verdict |
|---|---:|---:|---|---:|---:|---:|---|
| **`CSI4_CLK_P` ↔ `CSI4_D1_P`** (worst MIPI pair-to-pair) | 21.35 mm | 0.102 mm | `In2.Cu` | **-21.78 dB** | **-59.53 dB** | -36.8 dB | **PASS** (`< -20 dB`) |
| **`CSI2_CLK_P` ↔ `CSI2_D1_N`** (2nd worst MIPI) | 19.45 mm | 0.102 mm | `In2.Cu` / `B.Cu` | **-22.54 dB** | **-60.04 dB** | -37.6 dB | **PASS** (`< -20 dB`) |
| **`CAM_SPI_MISO` ↔ `CAM_SPI_SCK`** (24 MHz IMU SPI) | 29.60 mm | 0.102 mm | `F.Cu` / `In2.Cu` | -21.83 dB | -30.90 dB | **-36.55 dB** | **PASS** (`< -35 dB` @ SPI band; `33 Ω` series damping) |

### 2.3 Single-Ended 24 MHz IMU SPI (`0.105 mm` trace on `JLC04161H-3313`)

- Characteristic impedance: **$Z_0 = 70.35\ \Omega$**, $\varepsilon_{\text{eff}} = 3.205$, attenuation $\alpha = 0.0007\ \text{dB/cm}$ @ 24 MHz
- $S_{11} = -42.44\ \text{dB}$ @ 24 MHz (`-30.07 dB` @ 100 MHz) — electrically short ($\lambda/20 \approx 350\ \text{mm}$ vs `< 35 mm` trace length) with `33 Ω` source-series resistors (`R39`–`R42`) preventing overshoot.

---

## 3. Complete MIPI CSI-2 Length & Intra-Pair Skew Audit (All 20 Pairs)

MIPI D-PHY v1.2 intra-pair skew limit at `1.2 Gbps/lane` (`1 UI = 833.3 ps`): **`<= 0.15 UI = 125.0 ps`** (`~19.7 mm`).  
Flight time computed per layer using FieldForge $\varepsilon_{\text{eff}}$ (`5.85 ps/mm` outer microstrip, `6.71 ps/mm` inner stripline, `+2.0 ps` per via):

| Camera | Pair | `P` Length (Vias) | `N` Length (Vias) | Intra-Pair Skew | Delay Skew | % of `1 UI` (@ 1.2 Gbps) | Margin vs `0.15 UI` |
|---|---|---:|---:|---:|---:|---:|---|
| **CAM0 (J2)** | `CSI0_CLK` | 22.66 mm (2v) | 27.00 mm (2v) | 4.34 mm | 25.4 ps | 0.030 UI | **PASS** (5.0×) |
| Stereo Left | `CSI0_D0` | 24.20 mm (4v) | 19.65 mm (2v) | 4.55 mm | 31.0 ps | 0.037 UI | **PASS** (4.0×) |
| | `CSI0_D1` | 29.12 mm (5v) | 27.47 mm (5v) | 1.65 mm | 10.6 ps | 0.013 UI | **PASS** (11.8×) |
| | `CSI1_D0` | 18.08 mm (2v) | 16.34 mm (2v) | 1.74 mm | 11.4 ps | 0.014 UI | **PASS** (11.0×) |
| | `CSI1_D1` | 33.78 mm (4v) | 22.35 mm (4v) | 11.43 mm | 66.7 ps | 0.080 UI | **PASS** (1.9×) |
| **CAM1 (J3)** | `CSI2_CLK` | 31.75 mm (2v) | 36.05 mm (3v) | 4.30 mm | 28.9 ps | 0.035 UI | **PASS** (4.3×) |
| Stereo Right | `CSI2_D0` | 34.34 mm (2v) | 40.56 mm (2v) | 6.22 mm | 41.7 ps | 0.050 UI | **PASS** (3.0×) |
| | `CSI2_D1` | 37.01 mm (3v) | 36.96 mm (2v) | 0.05 mm | 2.3 ps | 0.003 UI | **PASS** (54×) |
| | `CSI3_D0` | 27.32 mm (3v) | 28.13 mm (2v) | 0.80 mm | 7.1 ps | 0.009 UI | **PASS** (17.6×) |
| | `CSI3_D1` | 29.16 mm (3v) | 27.92 mm (3v) | 1.24 mm | 10.0 ps | 0.012 UI | **PASS** (12.5×) |
| **CAM2 (J4)** | `CSI4_CLK` | 47.91 mm (5v) | 45.15 mm (6v) | 2.77 mm | 17.5 ps | 0.021 UI | **PASS** (7.1×) |
| Aux 3 | `CSI4_D0` | 45.23 mm (2v) | 43.16 mm (2v) | 2.07 mm | 13.8 ps | 0.017 UI | **PASS** (9.1×) |
| | `CSI4_D1` | 44.90 mm (5v) | 43.43 mm (3v) | 1.47 mm | 13.4 ps | 0.016 UI | **PASS** (9.3×) |
| | `CSI5_D0` | 47.61 mm (6v) | 39.80 mm (4v) | 7.81 mm | 44.5 ps | 0.053 UI | **PASS** (2.8×) |
| | `CSI5_D1` | 55.18 mm (5v) | 44.08 mm (2v) | 11.10 mm | 76.8 ps | 0.092 UI | **PASS** (1.6×) |
| **CAM3 (J5)** | `CSI6_CLK` | 48.10 mm (5v) | 39.17 mm (4v) | 8.93 mm | 60.8 ps | 0.073 UI | **PASS** (2.1×) |
| Aux 4 | `CSI6_D0` | 55.35 mm (6v) | 41.54 mm (5v) | 13.81 mm | 92.4 ps | 0.111 UI | **PASS** (1.35×) |
| | `CSI6_D1` | 32.79 mm (1v) | 38.47 mm (4v) | 5.68 mm | 48.7 ps | 0.058 UI | **PASS** (2.6×) |
| | `CSI7_D0` | 35.07 mm (2v) | 39.88 mm (3v) | 4.81 mm | 31.8 ps | 0.038 UI | **PASS** (3.9×) |
| | `CSI7_D1` | 26.72 mm (2v) | 23.84 mm (3v) | 2.88 mm | 19.6 ps | 0.024 UI | **PASS** (6.4×) |

- **All 20/20 MIPI CSI-2 differential pairs pass** the `1.2 Gbps` D-PHY intra-pair skew requirement (`<= 0.15 UI`), with the primary stereo cameras (`CAM0` & `CAM1`) staying `<= 0.080 UI` (`<= 66.7 ps`).
- **Solid Reference Plane Guarantee:** `In1.Cu` carries **0 signal tracks** (100% unbroken `GND` plane), `In2.Cu` and `B.Cu` carry flooded `GND` pours with island removal enabled, and **210 `GND` stitching vias** maintain continuous return paths at every MIPI layer transition.

---

## 4. Antmicro `si-wrapper` Trace Isolation & `gerber2ems` Readiness

Antmicro `si-wrapper` v0.9.0 was run directly against `rogue-mipi-4cam.kicad_pcb` (`100Ohm-DIFF-MIPI` & `50Ohm-SE-SPI` controlled-impedance netclasses) and generated complete, port-terminated `gerber2ems`/openEMS simulation slices under [`sim/antmicro_si/slices/`](antmicro_si/slices/):

| Antmicro Slice | Designated Nets | Measured Length | Width | Port Termination Status | Directory |
|---|---|---:|---:|---|---|
| **`CSI0_CLK_Diff`** | `CSI0_CLK_P`, `CSI0_CLK_N` | 22.66 / 27.00 mm | 0.150 mm | Diff pair + neighbors terminated (`50 Ω`); note flow-through `D3` ESD pad detected as extra port (use `si-wrapper renumerate` before FDTD) | `sim/antmicro_si/slices/CSI0_CLK_Diff/` |
| **`CSI2_CLK_Diff`** | `CSI2_CLK_P`, `CSI2_CLK_N` | 31.75 / 36.05 mm | 0.150 mm | Diff pair + neighbors terminated (`50 Ω`); flow-through `D6` ESD pad noted | `sim/antmicro_si/slices/CSI2_CLK_Diff/` |
| **`CSI4_CLK_Diff`** | `CSI4_CLK_P`, `CSI4_CLK_N` | 47.91 / 45.15 mm | 0.150 mm | Diff pair + neighbors terminated (`50 Ω`); flow-through `D9` ESD pad noted | `sim/antmicro_si/slices/CSI4_CLK_Diff/` |
| **`CSI6_D0_Diff`** | `CSI6_D0_P`, `CSI6_D0_N` | 55.35 / 41.54 mm | 0.150 mm | **Clean 4-port diff pair (`OK / OK`)** + 67 neighbor `50 Ω` ports | `sim/antmicro_si/slices/CSI6_D0_Diff/` |
| **`CAM_SPI_SCK`** | `CAM_SPI_SCK` | 30.1 mm | 0.105 mm | Single-ended + neighbors terminated (`50 Ω`, 4 multi-drop pins: `J1`, `R39`, `U10`, `J8`) | `sim/antmicro_si/slices/CAM_SPI_SCK/` |

*(Note: `openEMS` 3D FDTD is not natively installed on this host; if full 3D FDTD validation of via barrels is ever desired later, run `gerber2ems -a` inside Antmicro's official `gerber2ems` Docker container directly on any folder in `sim/antmicro_si/slices/`.)*
