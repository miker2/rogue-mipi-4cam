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

### Board Outline — Rev B (Recommended, `main`) vs. Rev A (`revA`)
Using **KiCad Top-View Coordinates** (`origin (0, 0)` at Top-Left reference corner near the Rogue's USB-C edge; `+X` = Right, `+Y` = Down toward the 10G PHY heatsink):

- **Rev B (`main`, Recommended):** **`64.2 × 42.2 mm`** main orthogonal rectangle (`X = [-3.0, 61.2]`, `Y = [-2.0, 40.2]`) + **45° structural chamfer** to the SE `MH2` ear (`78.0 × 42.2 mm` overall bbox, `X = [-3.0, 75.0]`), leaving `P11` `12V FAN`, `P13` `uSD`, low-profile USB-C ports, and heatsink 100% clear with 100% `0°/90°` orthogonal component placement.
- **Rev A (`revA`):** **Shape 2 Chamfered Trapezoid** (`X = [0.000, 75.000]`, `Y = [0.000, 40.200]`, `48.0 mm` North edge tapering to `75.0 mm` M2.5 base).
- **Bottom-side keepout rule (both revisions):** Keep **`B.Cu` completely free of all components except `J1` (Samtec `QTH-060-01-L-D-A`)**. Place all 4× Hirose FPC sockets (`J2`–`J5`), `J6` (sync), `J7` (QWIIC), `J8` (Ext IMU), `J9` (DNP spare header), `U10` (`ICM-45686`), buck regulator, ICs, and passives on **`F.Cu` (top side)**.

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
- **`J6` (External Sync, Samtec 2×5 `1.27 mm`: `FTSH-105-01-L-D-RA` South-facing RA THT on Rev B / `FTSH-105-01-L-DV-K` Vert SMD on Rev A)** & **`J7` (QWIIC, JST SH 1×4 `SM04B-SRSS-TB`, East-facing on Rev B)**: Placed along accessible edges clear of the FPCs, heatsink, and mounting screws.

---

## 4. Physical Bench Measurements (Verified on Rogue `AGX202` Rev D, 2026-12-31)

- [x] **Standoff height & spacing:** Measured **`4.9–5.15 mm`** height (confirms **`QTH-060-01-L-D-A`**, 5.00 mm mated height) and all 3 mounting-hole spacings (`67.00 mm` / `46.47 mm` / `46.47 mm`) confirmed within `< 1 mm`.
- [x] **`P1` (`QSH-060`) orientation:** Confirmed North-edge 45° chamfers and `+3.3 V` continuity on top-right Pins `118/120` (NE, microSD end) — matches `J1` PCB copper & JLCPCB `J1 = 180.0°` CPL rotation.
- [x] **`EK004418 V1.1` FPC cables + `VC MIPI IMX568` (`VK000636`):** Confirmed same-side (Type A) straight-through cables and verified `GND` / `+3.3 V` polarity end-to-end (**22-for-22 match** with `J2`–`J5`).
- [x] **Cooling fan (`Delta KFB0612HA`):** Confirmed **`12 V, 0.40 A`** PWM blower (mates to Rogue `P11` via Molex `51021-0400` / `0151340402` PicoBlade pigtail).
