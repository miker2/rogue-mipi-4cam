# Issue log

Every issue found in the Rev B review, how it was shown to be real, what changed, and how the change was checked.
Written so the next board can reuse the checks. Details of each finding are in [REVB_REVIEW.md](REVB_REVIEW.md).
The general lessons and the scripts live in the `pcb-design-audit` skill (`agent-skills` repository).

**Status: work in progress, do not order.** Two DRC items remain on the new board: a +3V3 track at (13.8, 15.35)
on In2 enters the area reserved for ground under the CSI pairs, and one piece of the GND pour is not joined.
`fab/`, `sim/`, the renders and the other documents still describe the old board.

## Fixed in the re-route

| ID | Issue | Validated by | Fix | Fix checked by |
|---|---|---|---|---|
| H1a | P and N routed as unrelated traces, 15 % coupled | Sampled every P trace, measured distance to N on the same layer. `audit_diff_pairs.py`: 20 of 20 pairs fail, 110 findings | Ripped up all tracks. Routed the 20 pairs first, as 0.13/0.15 mm coupled pairs, and locked them | `audit_diff_pairs.py`: 0 of 20 pairs fail, 0 findings |
| H1b | 43-54 % of In2/B.Cu pair length had no adjacent ground | Sampled traces against the filled zones of the next layer | Pairs on F.Cu (over In1) and B.Cu (over In2) only. Rule area `CSI_REF_IN2` keeps tracks out of In2 under the B.Cu pairs | Same script, `--reference F.Cu=In1.Cu --reference B.Cu=In2.Cu` |
| H1c | Unequal via counts, up to 6 on a line; no ground via near many transitions | Via count per net, distance to the nearest GND via | One layer change per line, GND via beside it | Same script; worst distance 1.8 mm against the 3.8 mm limit |
| H1d | P/N skew to 84 ps, data to clock to 86 ps | Routed length per net times delay per layer | Small bumps on the shorter line; lanes ordered to even out length | P/N at most 0.1 ps (limit 1), data to clock at most 15 ps (limit 26.7 at 1.5 Gbps) |
| H1e | P/N order reversed between connectors and ESD parts | Listed pad order along `J1`, each ESD part and each FPC | ESD parts turned to match the FPC pin order; the remaining swap is made inside the layer change | `tests/test_pairs.py` checks that both ends land on the right net |
| H1f | DRC passed all of the above | Found no rule for coupling, skew or pair layer | `rogue-mipi-4cam.kicad_dru` | On the old board the new rules give 343 errors; on the new board none of these remain |
| H2 | SI report simulated an ideal pair that was not on the board | Compared report geometry and lengths with the PCB file | **Not done yet.** The report in `sim/` still describes the old board | - |
| H2b | Pair width gave 89 ohm, not the 108 ohm reported | 2D finite-difference solve, calibrated on a 50 ohm line | 0.13 mm lines, 0.15 mm gap: about 95 ohm | Same solver. **The fab must still confirm the width** |
| M1 | CAM1-CAM3 supply below 3.135 V at worst case | DC mesh solve of tracks, vias and pours from `U3` to each camera | Load switches moved beside their connectors; supplies poured | `audit_power_drop.py`: CAM2 path 23.1 mV before, 1.6 mV after, measured on an interim layout. **Other supplies not rechecked yet** |
| M2 | Wrong LCSC codes in BOM.md | Looked up each code | Corrected to match the schematic and fab BOM | Codes compared with the schematic fields |
| M3 | `J1` footprint said `-03` (11 mm) | `kicad-cli pcb drc --schematic-parity` | Field changed to `QTH-060-01-L-D-A` | Field set when the board is built; **parity not re-run yet** |
| M4 | Buck switch node on three layers, input capacitor 8 mm away | Layers per net, pad distances | `U3`, `L1`, `C1`, `C3`, `C5`, `C6` placed in a line; switch node on F.Cu only | By layout; **not checked with a script yet** |
| F1 | Placement offsets for the fab lived only in a scratch folder | Searched the repo for the export settings | `fab/jlcpcb_export.json` | Reproduced all six Rev B CSVs byte for byte |

## Open: needs a decision or hardware

| ID | Issue | Next step |
|---|---|---|
| M5 | `U14` may drive against `U10` pin 9 through `R54` (0 ohm) | Read the INT2 reset state in DS-000577. 1k at `R54` is safe either way |
| M6 | Fitting `R2` without removing `R1` puts 12 V on a 1.8 V SoC pin | Add a schematic note |
| M2b | LED `C125093` had no stock; `C5`/`C6` MPN and code name different makers | Choose parts before ordering |
| P1 | P1 pins 103, 106, 117 mapping | Connect Tech has been asked |
| S1-S8 | Software findings in REVB_REVIEW.md. S1 to S3 drive the wrong pins | Fix before the first powered test |

## Problems met while fixing

| Problem | How it showed up | What was done |
|---|---|---|
| Via cell turned by 180 degrees shorted P to N | Independent clearance check after each build | Mirrored instead of rotated; now a test |
| FreeRouting stalled with 102 nets open | Unrouted count per pass | Own grid router for the slow nets, `tools/mipi_router/native/slowroute.cpp` |
| Later tracks cut supply pours into islands | KiCad unconnected items after filling | Supplies get a continuous track inside each pour; each GND pad gets its own route to a via |
| 0.109 mm gaps against a 0.110 mm rule | KiCad DRC | Router clearance taken from the net class |
