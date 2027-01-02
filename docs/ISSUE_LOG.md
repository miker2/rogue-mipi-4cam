# Issue log

Every issue found in the Rev B review, how it was shown to be real, what changed, and how the change was checked.
Written so the next board can reuse the checks. Details of each finding are in [REVB_REVIEW.md](REVB_REVIEW.md).
The general lessons and the scripts live in the `pcb-design-audit` skill (`agent-skills` repository).

**Status (2027-01-01): Rev B.1 layout finished and `fab/` regenerated from it.** ERC 0, DRC 0, unconnected 0, 20 of 20
CSI pairs pass. The live 3D placement check at JLCPCB is done. Still to do before ordering: the fab's
impedance confirmation, and the open items below.

## Fixed in the re-route

| ID | Issue | Validated by | Fix | Fix checked by |
|---|---|---|---|---|
| H1a | P and N routed as unrelated traces, 15 % coupled | Sampled every P trace, measured distance to N on the same layer. `audit_diff_pairs.py`: 20 of 20 pairs fail, 110 findings | Ripped up all tracks. Routed the 20 pairs first, as 0.13/0.15 mm coupled pairs, and locked them | `audit_diff_pairs.py`: 0 of 20 pairs fail, 0 findings |
| H1b | 43-54 % of In2/B.Cu pair length had no adjacent ground | Sampled traces against the filled zones of the next layer | Pairs on F.Cu (over In1) and B.Cu (over In2) only. Rule area `CSI_REF_IN2` keeps tracks out of In2 under the B.Cu pairs | Same script, `--reference F.Cu=In1.Cu --reference B.Cu=In2.Cu` |
| H1c | Unequal via counts, up to 6 on a line; no ground via near many transitions | Via count per net, distance to the nearest GND via | One layer change per line, GND via beside it | Same script; worst distance 1.8 mm against the 3.8 mm limit |
| H1d | P/N skew to 84 ps, data to clock to 86 ps | Routed length per net times delay per layer | Small bumps on the shorter line; lanes ordered to even out length | P/N at most 0.1 ps (limit 1), data to clock at most 13.5 ps (limit 26.7 at 1.5 Gbps) |
| H1e | P/N order reversed between connectors and ESD parts | Listed pad order along `J1`, each ESD part and each FPC | ESD parts turned to match the FPC pin order; the remaining swap is made inside the layer change | `tests/test_pairs.py` checks that both ends land on the right net |
| H1f | DRC passed all of the above | Found no rule for coupling, skew or pair layer | `rogue-mipi-4cam.kicad_dru` | On the old board the new rules give 343 errors; on the new board none of these remain |
| H2 | SI report simulated an ideal pair that was not on the board | Compared report geometry and lengths with the PCB file | Report rewritten from the routed board. The old S-parameter files are kept but marked as not describing it | Numbers come from `audit_diff_pairs.py` on the final board. **No full-wave simulation of the new routing** |
| H2b | Pair width gave 89 ohm, not the 108 ohm reported | 2D finite-difference solve, calibrated on a 50 ohm line | 0.13 mm lines, 0.15 mm gap: about 95 ohm | Same solver. **The fab must still confirm the width** |
| M1 | CAM1-CAM3 supply below 3.135 V at worst case | DC mesh solve of tracks, vias and pours from `U3` to each camera | Load switches moved beside their connectors; supplies poured | `audit_power_drop.py` on the final board, buck to connector with all loads: worst camera is CAM1 at 20.5 mV of copper. Estimated worst case about 3.19 V before the cable, against 3.135 V. Table in `sim/si_verification_report.md` |
| M2 | Wrong LCSC codes in BOM.md | Looked up each code | Corrected to match the schematic and fab BOM | Codes compared with the schematic fields |
| M3 | `J1` footprint said `-03` (11 mm) | `kicad-cli pcb drc --schematic-parity` | Field changed to `QTH-060-01-L-D-A` | Field set when the board is built, and read back from the board |
| M4 | Buck switch node on three layers, input capacitor 8 mm away | Layers per net, pad distances | `U3`, `L1`, `C1`, `C3`, `C5`, `C6` placed in a line; switch node on F.Cu only | Copper around each ground pad measured. `U3` pin 1 had one 0.2 mm spoke, and `C6` one 0.23 mm link, so the buck ground pads now join the pour solidly and `U3` has three more GND vias |
| M5 | `U14` could drive against `U10` pin 9 through 0 ohm | Schematic review | `R54` is now 1k (`C11702`, already on the BOM) | BOM and board value compared by `audit_pcb_dfm.py` |
| M6 | Fitting `R2` with `R1` fitted puts 12 V on a 1.8 V SoC pin | Schematic review | Warning printed on the power sheet | Read on the exported PDF |
| M2b | `C5`/`C6` MPN and LCSC code named different makers | Looked up every LCSC code in the fab BOM | MPN now `CL21A226MAQNNNE`, which is what `C45783` is | Same lookup |
| D1 | +3V3 track on In2 inside the ground area under the CSI pairs | KiCad DRC | The bridge between two merged vias no longer runs on In2 | DRC; `tests/test_slow.py` |
| D2 | `C15` pin 2 not connected to ground | KiCad DRC, then a search for the isolated piece | The cleanup step treated 0.40 mm vias as 0.38 mm and deleted a good 0.25 mm link | DRC; `tests/test_slow.py` |
| D3 | `CAM2` and `IMU1` labels hidden under fitted parts | 3D render | Labels moved beside the parts | 3D render |
| F2 | All 20 ESD parts were turned 90 degrees in the placement file, and the six LEDs 180. The old Rev B files had the same error and were recorded as checked | JLCPCB 3D viewer, then its footprint pads compared with ours by pad number: 26 of 127 parts failed | Offsets in `fab/jlcpcb_export.json`: ESD parts 270, LEDs 0 | Re-uploaded; the viewer and the pad comparison agree for all 127 parts, and for both other variants |
| F1 | Placement offsets for the fab lived only in a scratch folder | Searched the repo for the export settings | `fab/jlcpcb_export.json` | Reproduced all six Rev B CSVs byte for byte |

## Open: needs a decision or hardware

| ID | Issue | Next step |
|---|---|---|
| M2c | LED `C125093`: 0 at LCSC, 849 at JLCPCB on 2027-01-01. The suggested substitute `C72043` had 0 at both | Check stock on the day of ordering |
| M2d | Other passives pair a YAGEO or Murata MPN with the LCSC code of an equivalent Uniroyal or Samsung part | Values agree and JLCPCB orders by code. Only matters when buying by MPN |
| E1 | `R1`-`R4` pads are 0.37 mm from the west edge | Fine for a routed edge (JLCPCB asks 0.2 to 0.3 mm), too close for V-cut (0.4 mm). Ask for routed or tab rails on that side |
| P1 | P1 pins 103, 106, 117 mapping | Connect Tech has been asked |
| S1-S8 | Software findings in REVB_REVIEW.md. S1 to S3 drive the wrong pins | Fix before the first powered test |

## Problems met while fixing

| Problem | How it showed up | What was done |
|---|---|---|
| Via cell turned by 180 degrees shorted P to N | Independent clearance check after each build | Mirrored instead of rotated; now a test |
| FreeRouting stalled with 102 nets open | Unrouted count per pass | Own grid router for the slow nets, `tools/mipi_router/native/slowroute.cpp` |
| Later tracks cut supply pours into islands | KiCad unconnected items after filling | Supplies get a continuous track inside each pour; each GND pad gets its own route to a via |
| 0.109 mm gaps against a 0.110 mm rule | KiCad DRC | Router clearance taken from the net class |

## Findings that were not real

| Report | Why it was wrong |
|---|---|
| 64 vias closer than 0.12 mm to a pad, smallest 0.047 mm | The pads were measured as square-cornered boxes. Most pads here have rounded corners and the test points are round. With the true shapes one via was short, at 0.116 mm beside TP14, and it was moved. All 743 now measure at least 0.120 mm |
| `+1V8_IMU` and `AVDD_2V8` "not connected" in the voltage drop script | The 0.1 mm mesh is too coarse for a 0.11 mm track. At 0.05 mm both solve, and DRC agrees |
