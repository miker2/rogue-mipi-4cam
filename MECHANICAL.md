# Mechanical Specification (`rogue-mipi-4cam`)

Extracted and cross-verified from:
- [docs/CTIM-00086-AGX202_Manual.pdf](docs/CTIM-00086-AGX202_Manual.pdf) (Connect Tech Rogue AGX202 User's Guide, Rev 0.11, pp. 11–12, 20, 31–36)
- Connect Tech `JCB005_3D_MODEL(D).step` (official Rogue-compatible MIPI add-on board STEP file, gitignored under `mech/`)
- Antmicro `jetson-agx-csi-adapter.kicad_pcb` Samtec `QTH-060` footprint & routed tracks

---

## 1. Board Outline & Placement Zone on Rogue `AGX202`

The Connect Tech Rogue `AGX202` is **`92.00 mm × 107.00 mm`**. On its top side (`CTIM-00086` p. 11):
- The **`P1` (`QSH-060-01-L-D`)** camera expansion header sits horizontally near the center.
- **Immediately south of `P1`** (toward the 10GbE RJ45 & 12V power edge) is the **tall black 10G PHY heatsink (`CTIA-01285`, ~22–25 mm tall)** — hard keepout! The adapter board **must extend NORTH of `P1`** (toward the USB-C edge), matching Connect Tech's `JCB005` form factor.
- At **`75.00 mm` width** centered on `P1`, the board sits cleanly **between** the Rogue's left-edge (`MISC I/O`, `CAN`) and right-edge (`uSD`, `12V FAN`) connectors (~8.5 mm margin per side).

### Board Outline (`75.00 mm × 40.20 mm`, `1.6 mm` thick)
Using **KiCad Top-View Coordinates** (`origin (0, 0)` at Top-Left corner near the Rogue's USB-C edge; `+X` = Right, `+Y` = Down toward the 10G PHY heatsink):

- **Main rectangle**: `X = [0.000, 75.000] mm`, `Y = [0.000, 40.200] mm`
- **Top corner reliefs** (matching `JCB005` to clear Rogue corner M3 standoffs / USB-C shells):
  - Top-Left notch: `X = [0.000, 10.000]`, `Y = [0.000, 1.500]` (with `R = 1.50 mm` fillet into `X = 11.500, Y = 0.000`)
  - Top-Right notch: `X = [65.000, 75.000]`, `Y = [0.000, 1.500]` (with `R = 1.50 mm` fillet into `X = 63.500, Y = 0.000`)
- **Bottom-side keepout rule**: Keep **`B.Cu` completely free of tall components** (only `J1` Samtec `QTH-060` mounts on `B.Cu`). Place all 4× Hirose FPC sockets (`J2`–`J5`), `J6` (sync), `J7` (QWIIC), buck regulator, ICs, and passives on **`F.Cu` (top side)**.

---

## 2. Exact `J1` (`QTH-060`) & M2.5 Mounting Hole Coordinates (KiCad Top View)

All coordinates verified to `≤ 0.006 mm` between Connect Tech's `JCB005_3D_MODEL(D).step` and Antmicro's `QTH-060` KiCad footprint:

| Feature | KiCad `X` (mm) | KiCad `Y` (mm) | Altium/STEP `(X, Y)` | Drill / Spec |
|---|---:|---:|---|---|
| **Bottom-Left Mounting Hole (`MH1`)** | `4.000` | `36.170` | `(4.000, 4.030)` | M2.5 clearance (`2.8–3.0 mm` drill, `6.0 mm` GND pad/keepout for M2.5 washer) |
| **Bottom-Right Mounting Hole (`MH2`)** | `71.000` | `36.170` | `(71.000, 4.030)` | M2.5 clearance (`67.000 mm` center-to-center from `MH1`) |
| **Top-Center Mounting Hole (`MH3`)** | `37.500` | `3.970` | `(37.500, 36.230)` | M2.5 clearance (`32.200 mm` north of `MH1`/`MH2`) |
| **`J1` (`QTH-060`) Center (on `B.Cu`, `rot = 0°`)** | **`37.500`** | **`32.102`** | `(37.497, 8.098)` | `8.098 mm` up from bottom edge (`Y = 40.200`) |
| `J1` Left Alignment Peg (NPTH) | `18.261` | `34.138` | `(18.257, 6.068)` | `1.02 mm` NPTH (`38.48 mm` spacing, `2.036 mm` south of `J1` center) |
| `J1` Right Alignment Peg (NPTH) | `56.739` | `34.138` | `(56.737, 6.068)` | `1.02 mm` NPTH |
| `J1` **Pin 1 (`CSI0_D0_P`)** | `20.249` | `35.188` | Bottom-Left (Top View) | Odd row (`1, 3, ..., 119`) is on the **south / alignment-peg side** |
| `J1` **Pin 2 (`CSI1_D0_P`)** | `20.249` | `29.016` | Top-Left (Top View) | Even row (`2, 4, ..., 120`) is on the **north side** |
| `J1` **Pin 119 (`CAM_VDD_SYS_EN`)** | `54.752` | `35.188` | Bottom-Right (Top View) | |
| `J1` **Pin 120 (`3.3V`)** | `54.752` | `29.016` | Top-Right (Top View) | |

---

## 3. Planned Connector Placement (`F.Cu`, Top Side)

- **4× Hirose `FH12-22S-0.5SH(55)` 22-pin FPC sockets** (`~16.4 mm` wide each):
  - **Option A (recommended, ultra-clean routing)**: 2 along the **Top (North) edge** flanking `MH3` (`CAM0` left-of-center, `CAM1` right-of-center) + 1 along the **Left (West) edge** (`CAM2`) + 1 along the **Right (East) edge** (`CAM3`) — identical to Connect Tech's `JCB005` exit geometry, keeping all 4× `EK004418` cables clear of the 10G PHY heatsink!
  - **Option B**: 2 along Left edge + 2 along Right edge (if top USB-C cables interfere with top-exiting FPCs).
- **`J6` (External Sync, JST SH 1×9)** & **`J7` (QWIIC, JST SH 1×4)**: Placed along an accessible top/side edge clear of the FPCs and mounting screws.

---

## 4. Physical Measurements to Confirm on Your Bench Before Ordering `J1`

Because Samtec **`QTH-060-01-L-D-A`** (5.00 mm mated height) and **`QTH-060-02-L-D-A`** (8.00 mm mated height) use the **exact same PCB footprint**, schematic & layout can proceed immediately, while you verify two quick measurements on your actual Rogue `AGX202` Rev D hardware:
1. **Standoff height on your Rogue `AGX202`**: `CTIM-00086` p. 20 specifies `M2.5, 5 mm` standoffs (`QTH-060-01-L-D-A`), whereas Connect Tech's `JCB005` STEP model uses `QTH-060-02-C-D-A` (8 mm, likely for bottom-mounted connectors + spacer). Measure your actual standoffs with calipers (5.0 mm vs 8.0 mm) to pick `-01` vs `-02`.
2. **Custom aluminum bracket clearance**: Confirm whether your machined aluminum bracket leaves the `75.0 × 40.2 mm` zone above `P1` clear (both X/Y and Z-height), and which edge(s) are easiest for exiting the `EK004418` FPC cables.
