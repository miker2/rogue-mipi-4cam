# Signal and supply report, Rev B.1

Every number here was taken from the routed `rogue-mipi-4cam.kicad_pcb`. Nothing was measured on hardware.

**Result:** all 20 CSI-2 pairs meet the limits in NVIDIA's AGX Orin design guide (DG-10653-001 v1.7, table 10-6, 1.5 Gbps).

**Not covered:** no full-wave simulation has been run on the new routing. The `.s4p`, `.s2p`, `fieldforge_*` and `antmicro_si/`
files in this folder are from the old Rev B study. They describe an ideal pair, not either board, and must not be used for sign-off.

## CSI-2 pairs

Lines are 0.13 mm wide with a 0.15 mm gap, on `F.Cu` over `In1.Cu` or `B.Cu` over `In2.Cu`, on the `JLC04161H-3313` stackup.
A 2D finite-difference solve gives about 95 ohm differential. The fab must still confirm the width.

| Limit | Allowed | Worst on the board |
|---|---:|---:|
| P to N skew | 1 ps | 0.09 ps |
| Data to clock skew | 26.7 ps | 13.5 ps |
| Ground via near a layer change | 3.8 mm | 1.80 mm |
| Spacing to other signals | 0.2 mm | 0.200 mm |

| Pair | Coupled | No ground below (mm) | Vias P/N | Ground via (mm) | Delay (ps) | P/N skew (ps) | To clock (ps) | Spacing (mm) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `CSI0_CLK` | 99.1 % | 0.00 | 1/1 | 0.60 | 196 | 0.00 | +0.0 | 0.200 |
| `CSI0_D0` | 99.1 % | 0.00 | 1/1 | 0.60 | 187 | 0.00 | -8.6 | 0.200 |
| `CSI0_D1` | 99.1 % | 0.05 | 1/1 | 0.60 | 203 | 0.00 | +6.8 | 0.200 |
| `CSI1_D0` | 99.1 % | 0.00 | 1/1 | 0.65 | 184 | 0.00 | -12.0 | 0.240 |
| `CSI1_D1` | 99.2 % | 0.00 | 1/1 | 0.60 | 187 | 0.00 | -9.3 | 0.237 |
| `CSI2_CLK` | 99.7 % | 0.00 | 1/1 | 0.60 | 242 | 0.00 | +0.0 | 0.200 |
| `CSI2_D0` | 99.7 % | 0.00 | 1/1 | 0.60 | 243 | 0.09 | +1.0 | 0.200 |
| `CSI2_D1` | 99.7 % | 0.00 | 1/1 | 0.60 | 255 | 0.00 | +12.8 | 0.200 |
| `CSI3_D0` | 99.7 % | 0.00 | 1/1 | 1.80 | 237 | 0.09 | -5.1 | 0.220 |
| `CSI3_D1` | 99.7 % | 0.00 | 1/1 | 0.90 | 237 | 0.09 | -5.3 | 0.219 |
| `CSI4_CLK` | 99.7 % | 0.00 | 1/1 | 0.60 | 243 | 0.00 | +0.0 | 0.200 |
| `CSI4_D0` | 99.7 % | 0.00 | 1/1 | 0.60 | 256 | 0.00 | +13.5 | 0.200 |
| `CSI4_D1` | 99.7 % | 0.00 | 1/1 | 0.60 | 240 | 0.09 | -3.4 | 0.200 |
| `CSI5_D0` | 84.4 % | 0.00 | 1/1 | 0.60 | 232 | 0.00 | -11.5 | 0.226 |
| `CSI5_D1` | 99.7 % | 0.00 | 1/1 | 0.65 | 231 | 0.09 | -11.6 | 0.207 |
| `CSI6_CLK` | 99.6 % | 0.00 | 1/1 | 0.60 | 183 | 0.00 | +0.0 | 0.236 |
| `CSI6_D0` | 99.2 % | 0.00 | 1/1 | 0.85 | 195 | 0.00 | +12.0 | 0.232 |
| `CSI6_D1` | 99.1 % | 0.00 | 1/1 | 0.69 | 179 | 0.00 | -4.2 | 0.242 |
| `CSI7_D0` | 85.7 % | 0.00 | 1/1 | 1.27 | 189 | 0.00 | +5.6 | 0.217 |
| `CSI7_D1` | 99.1 % | 0.00 | 1/1 | 0.85 | 176 | 0.00 | -7.6 | 0.232 |

## Supply drop

Resistor-mesh solve of tracks, pours and vias at 25 C. Contact, jumper and cable resistance are not included.

| Path | Load | Drop |
|---|---:|---:|
| `L1` to `R5` (3V3_BUCK) | 1.2 A | 7.2 mV |
| `R5` to `U5` / `U6` / `U7` / `U8` (+3V3) | 0.18 A each, all at once | 9.7 / 19.6 / 12.3 / 13.2 mV |
| `R5` to `U9` (+3V3) | 0.3 A | 13.2 mV |
| Switch to camera connector, CAM0 to CAM3 | 0.18 A | 1.0 / 0.9 / 1.7 / 1.2 mV |
| `U9` to `J7` / `J8` (+3V3_AUX) | 0.15 A each | 6.6 / 26.2 mV |
| `J1` to `U3` (+12V) | 0.45 A | 8.6 mV |
| `J1` to the 1.8 V parts | 70 mA total | 17.1 mV at most |
| `J1` to `J9` (AVDD_2V8) | 0.1 A | 3.6 mV |

CAM1 is the lowest camera supply. With the buck reference at 0.749 V and 120 mohm in the load switch, it is about
3.236 - 0.007 - 0.020 - 0.022 - 0.001 = 3.19 V at the connector, against the camera's 3.135 V minimum. That leaves about
50 mV for the `R5` jumper, the cable and the ground return. Stage 3 of the bring-up plan measures it.

## How to repeat

`audit_diff_pairs.py` and `audit_power_drop.py` from the `pcb-design-audit` skill. Use `--grid 0.05` for nets with tracks near 0.1 mm wide.
