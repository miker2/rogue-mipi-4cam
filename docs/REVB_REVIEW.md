# Rev B Design Review (`v2.0-revB`, commit `33b0069`)

Review of schematic, layout, fab outputs, SI report, documentation and software. Nothing here was measured on hardware. The companion document is [BRINGUP_PLAN.md](BRINGUP_PLAN.md).

> **Update, 2027-01-01:** this review describes the old Rev B (`33b0069`). H1, H2, M1 to M6 are addressed in Rev B.1; see [ISSUE_LOG.md](ISSUE_LOG.md) for each fix and how it was checked. The software findings S1 to S8 are still open.

**Recommendation: do not order Rev B as it stands.** The schematic is sound, but the MIPI routing is not differential and the SI report does not describe the routed board. Fix H1 and H2 first. If boards already exist, they are still useful for everything except proving 4-lane MIPI margin.

## What checks out

| Check | Result |
|---|---|
| ERC / DRC (all severities) / unconnected | 0 / 0 / 0 (re-run) |
| Via DFM | 629 vias, minimum pad dam 0.156 mm, 0 via-in-pad, 0 under `U10`/`L1` |
| `J1` pinout against CTIM-00086 pp. 20-22 | All connected pins match, including +12 V on 55-58 |
| `J2`-`J5` pinout against the VC manual "regular host" column | Matches the DESIGN.md table |
| CSI brick, lane and clock assignment | Correct |
| IC pin use (`U1`-`U14`) and level-shifter direction / `OE` | Correct on review |
| Gerbers and drill, compared with a fresh export | Copper, mask, paste, drill and outline identical. Silkscreen differs, probably from export options (not investigated) |
| Schematic-to-PCB connectivity | Equivalent. 3 parity warnings at `U14`/`R54` are net naming or an unnamed NC pad |
| IMU register map against the mainline Linux driver and TDK driver | Matches, except S4 and S5 |
| Software | Builds without warnings; unit and mock tests pass |

## High severity: fix before ordering

### H1. MIPI pairs are not routed as differential pairs

P and N are routed as independent single-ended traces. Only **15 %** of total P length has its N partner on the same layer within 0.5 mm centre to centre. The median P-to-N distance is over 1.5 mm on 15 of 20 pairs, and 8.7 mm on `CSI2_D0`.

![CSI2 D0 and D1 routing over the B.Cu ground pour](revB_review_csi2_routing.png)

*`CSI2_D0` and `CSI2_D1` only. P: red F.Cu, orange In2, purple B.Cu. N: dark blue F.Cu, light blue In2, green B.Cu. Grey-green is the B.Cu ground pour. The two P traces run together; their N partners go round opposite sides.*

Reference copper is also broken. Share of MIPI length with no ground copper directly on the adjacent layer:

| Layer | MIPI length | Adjacent layer | No copper there |
|---|---:|---|---:|
| `F.Cu` | 274 mm | `In1.Cu` | 9 % |
| `In2.Cu` | 859 mm | `B.Cu` | **43 %** |
| `B.Cu` | 469 mm | `In2.Cu` | **54 %** |

`In1.Cu` is solid, but it is 1.27 mm from `In2.Cu`, so it is not a useful impedance reference for the lower two layers.

Consequences: no controlled 100 ohm differential impedance, strong differential-to-common-mode conversion, lane-to-lane coupling, and more emissions. It may still pass frames at 1.2 Gbps because the traces are short. Margin is unknown, and a pass on one unit would not show that the design is robust.

**Fix:** reroute all 20 pairs with the differential-pair router, coupled from `J1` to the FPC, over continuous ground, with a ground via beside each layer change. Add DRC rules for maximum uncoupled length and skew; today's rules check neither, which is why DRC is clean. If 4 layers cannot carry 20 pairs cleanly, move to 6 layers with ground on L2 and L5.

### H2. The SI report does not describe this board

`sim/si_verification_report.md` should not be used as sign-off:

- It simulates an ideal, symmetric, coupled 0.15/0.15 mm pair over solid ground. That geometry mostly does not exist (H1). Its own "no B.Cu pour" case gives 126.6 ohm and is marked FAIL.
- Its length table is stale. Re-extraction from the current PCB:

| | Report | Current PCB |
|---|---:|---:|
| Worst P/N skew | 11.2 mm / 71 ps (`CSI0_CLK`) | **14.4 mm / 84 ps (`CSI2_D1`)** |
| Via count | 617 | 629 |
| Worst MIPI parallel run | `CSI4_D0`/`CSI4_D1`, 24.8 mm | `CSI2_D1_N`/`CSI4_D0_N`, 25.7 mm (different cameras, not simulated) |

- It judges P/N skew against 0.15 UI, which is a data-to-clock style budget, and never checks lane-to-clock skew. Worst board-only values are CAM0 37 ps, CAM1 69 ps, CAM2 71 ps, CAM3 **86 ps**. [MIPI DevCon D-PHY slides](https://de.slideshare.net/MIPI-Alliance/mipi-devcon-2016-mipi-dphy-physical-layer-test-measurement-challenges) list +/-0.1 UI for the whole interconnect, which is 83 ps at 1.2 Gbps. Confirm the rate conditions in the D-PHY specification and the limits in NVIDIA's AGX Orin design guide.
- It cites "33 ohm damping `R39`-`R42`" on SPI. The real parts are 22 ohm `R48`-`R51`, only on the 3.3 V side for `J8`. `U10`'s SPI has no series damping.

## Medium severity

### M1. CAM2 and CAM3 can fall below the 3.135 V camera minimum

All +3V3 distribution is 0.28 mm trace with no pour. Calculated DC drop from the buck sense point to the FPC connector, with 4 cameras at 180 mA:

| | AUX 50 mA, nominal | AUX 300 mA, nominal | AUX 300 mA, buck reference at minimum |
|---|---:|---:|---:|
| CAM0 | 3.248 V | 3.237 V | 3.155 V |
| CAM1 | 3.229 V | 3.211 V | **3.128 V** |
| CAM2 | 3.203 V | 3.173 V | **3.090 V** |
| CAM3 | 3.218 V | 3.184 V | **3.102 V** |

This uses 120 mohm for the load switch and 0.749 V for the minimum buck reference; check both against the datasheets. FPC cable and ground-return drop are **not** included and come off these figures.

**Fix:** pour +3V3 and 3V3_BUCK. On existing boards, change `R3` from 33.2k to **34.0k** (3.379 V nominal, about 3.46 V maximum, inside the 3.465 V limit).

### M2. Three LCSC codes in BOM.md are wrong

The fab BOM CSVs use the right codes, so the JLCPCB package is not affected. Anyone ordering from BOM.md would be.

| Part | BOM.md | What that code is | CSV (correct) |
|---|---|---|---|
| `D1`-`D18`, `D25`, `D26` | `C134793` (also in COST_DOWN_ANALYSIS.md) | 22 uF electrolytic capacitor | `C138714` |
| `L1` | `C381082` | microSD connector | `C305171` |
| `J2`-`J5` | `C2906163` | Not found | `C597981` |

LED `C125093` showed zero LCSC stock when checked. The `C5`/`C6` row pairs a Murata MPN with the code for a Samsung part.

### M3. `J1` still carries the wrong MPN inside the PCB file

The `MPN` field on the `J1` footprint is `QTH-060-03-L-D-A`, the 11 mm DevKit part. The schematic and CSVs correctly say `-01` (5 mm). Any BOM exported from the PCB would order the wrong connector. Run *Update PCB from Schematic*, which also clears most of the 306 parity warnings.

### M4. Buck layout is weak

The switch node runs over three layers through vias, and the 10 uF input capacitors sit about 8 mm from `U3` with only 100 nF nearby. Expect extra ringing and noise. Move `L1` and `C1` next to `U3` and keep the switch node on F.Cu.

### M5. `U14` may fight `U10` pin 9 until software configures it

Pin 9 is INT2 until the FSYNC override is written. If INT2 defaults to a push-pull output, it contends with `U14` through `R54` (0 ohm) from power-up. Check the INT2 reset state in DS-000577. Fitting 1k at `R54` removes the risk at no cost.

### M6. Never populate `R2` without removing `R1`

`R2` joins `U3` EN to `CAM_VDD_SYS_EN`, but `R1` pulls EN to +12 V. Fitting `R2` alone feeds a 1.8 V SoC pin from 12 V through 100k. Add a schematic note, or a divider.

## Software: fix before the first powered test

| ID | Severity | Problem | Fix |
|---|---|---|---|
| S1 | **High** | `verify-rogue-p1-pins.sh --probe-candidates` drives candidate pins high and low. When it reaches `CAM_INT2` it fights `U13`, whose output is always enabled and held low by `R47`. `CAM_INT1` can likewise fight `U10` | Use the passive method in the bringup plan, stage 6. Remove the active mode |
| S2 | **High** | `fsync_pulse_gen` defaults to `gpiochip1` line 0. That is `PAA.00` (`can0_dout_paa0`), not FSYNC1, so running it with no arguments toggles the CAN0 transmit pin | Default to line 10 (`PBB.02`), or require the argument. Fix the `PBB.00` comments |
| S3 | **High** | Both IMU overlays claim guessed GPIOs. The SPI overlay drives `PAC.02` as CS1 on a net nobody has identified | Ship a `U10`-only overlay; add `J8` once the pins are known |
| S4 | Medium | FSYNC init does not set `TMST_DELTA_EN` (register `0x23`, bit 6), which TDK's own `inv_imu_adv_enable_fsync()` sets. The frame-delay field may be wrong | Add it, then verify in stage 5 |
| S5 | Low | `--big-endian` writes `SREG_CTRL` at direct address `0x63`. TDK places it at indirect address `0xA267` | Use the indirect write, or drop the option |
| S6 | Medium | The README build command `make ENABLE_CAM0=1 ENABLE_CAM3=1` is silently ignored and builds 2 cameras, not 4 | Use `EXTRA_CPPFLAGS="-DROGUE_ENABLE_CAM0 -DROGUE_ENABLE_CAM3"` |
| S7 | Medium | In IRQ mode the IMU starts before the interrupt line is opened. If the watermark fires once in that gap, capture could stall, because poll timeouts never drain the FIFO | Open the GPIO first, and drain on timeout |
| S8 | Low | `software/README.md` still describes the design before `U14`/`R53` (direct FSYNC1 to `U10`, no INT1 pull-down) | Update |

Still unproven by design: the 4-lane IMX568 mode in `vc_mipi_nvidia` on L4T R39, and the `CAM_INT1/2/3` pin mapping. Ask Connect Tech for the latter now; it is the cheapest item to close.

## Suggested order of work

1. Ask Connect Tech for the P1 pins 103, 106 and 117 mapping.
2. Apply S1-S3, and M2, M3.
3. Reroute MIPI (H1); pour power and tidy the buck (M1, M4); set `R54` to 1k (M5).
4. Re-extract geometry and redo the SI report from the routed board (H2).
5. Re-export fab outputs, tag as a new revision, then order.

## Method and limits

Geometry, reference coverage and DC drop were computed from the `.kicad_pcb` with `pcbnew`. DC drop models tracks and vias at 25 C with 35 um outer and 15.2 um inner copper. Reference coverage samples the trace centreline against filled zones. Not checked: 3D fit against the Rogue model, live JLCPCB placement, EM simulation of the real routing, and the overlays against real L4T headers.
