# Cost-Down & Sourcing Analysis (`rogue-mipi-4cam`)

Live BOM pricing extracted via **KiCost v1.1.21** (`docs/rogue-mipi-4cam-kicost.xlsx`) directly from the Digi-Key and Mouser APIs on **2026-12-23**, using embedded `manf` and `manf#` properties in all 6 KiCad schematics (`35/35` BOM lines matched on Digi-Key, `34/35` on Mouser).

---

## 1. Baseline Live BOM Cost Curve (4-Camera Full Pop)

| Build Qty | Best-Distributor BOM / Board | Digi-Key Only / Board | Mouser Only / Board | Total BOM Spend | Est. JLCPCB 4-Layer PCB + PCBA / Board |
|---:|---:|---:|---:|---:|---:|
| **1** | **$48.06** | $40.75 *(partial)* | $51.22 | $48.06 | ~$78–$92 *(incl. setup + extended fees)* |
| **5** | **$39.62** | $34.30 *(partial)* | $41.98 | $198.12 | ~$52–$62 |
| **10** | **$35.66** | $30.79 *(partial)* | $37.24 | $356.59 | ~$43–$50 |
| **25** | **$32.17** | $28.72 *(partial)* | $33.73 | $804.17 | ~$36–$42 |
| **100** | **$29.03** | $24.84 *(partial)* | $29.89 | $2,903.48 | ~$32–$36 |

> **Note on Digi-Key partial total:** `ICM-42688-P` and `GRM21BR61A226ME44L` were temporarily `NonStk` at Digi-Key/Mouser on 2026-12-23 (pricing captured from catalog breaks; both are actively stocked at LCSC for JLCPCB turnkey PCBA, or see sourcing notes in §4).

---

## 2. Pareto Breakdown of BOM Cost Drivers (Qty = 100)

Just **4 line items account for 70.5% ($20.47 of $29.03)** of the entire component BOM:

| Rank | Refs | MPN | Qty | Unit @ 100 | Ext / Board | Share of BOM |
|---:|---|---|---:|---:|---:|---:|
| 1 | `J2`–`J5` | Hirose `FH12-22S-0.5SH(55)` | 4 | $1.742 | **$6.97** | **24.0%** |
| 2 | `D1`–`D18, D25–D26` | TI `TPD4E05U06DQAR` | 20 | $0.253 | **$5.06** | **17.4%** |
| 3 | `J1` | Samtec `QTH-060-01-L-D-A` | 1 | $4.780 | **$4.78** | **16.5%** |
| 4 | `U10` | TDK `ICM-42688-P` | 1 | $3.662 | **$3.66** | **12.6%** |
| 5 | `U1` | TI `TCA9548APWR` | 1 | $1.190 | **$1.19** | 4.1% |
| 6 | `U11` | TI `SN74AVC4T245PWR` | 1 | $1.147 | **$1.15** | 4.0% |
| 7 | `U5`–`U9` | Diodes `AP2171WG-7` | 5 | $0.204 | **$1.02** | 3.5% |
| 8 | `J6`–`J8` | JST `BM09B` / `BM08B` / `SM04B` | 3 | $0.37–$0.63 | **$1.59** | 5.5% |
| 9 | `U2, U4, U12, U13` | TI 1.8V↔3.3V Logic/Buffers | 4 | $0.26–$0.53 | **$1.49** | 5.1% |
| 10 | All Passives + `U3` + `L1` + `FB1` + LEDs | 90 components | 90 | — | **$2.12** | 7.3% |
| **Total** | **127 populated parts** | **32 unique MPNs** | **127** | — | **$29.03** | **100.0%** |

---

## 3. Actionable Cost-Down Levers (Zero Architectural Loss → Aggressive)

### Tier A — Zero-Risk Drop-In / Assembly Savings (Same PCB, Same Performance)

| # | Optimization | Current Cost / Bd (@100) | New Cost / Bd (@100) | Savings / Bd | Notes / Trade-offs |
|---:|---|---:|---:|---:|---|
| **A1** | **2-Camera Stereo DNP Variant (`CAM2`/`CAM3` unpopulated)** — omit `J4, J5`, `D7`–`D12, D15, D16`, `U7, U8`, `C12`–`C15`, `R12`–`R15, R25`–`R28, R42, R43, D22, D23` | $29.03 | **$22.91** | **-$6.12 (-21.1%)** | Zero PCB change! User only needs 2 cameras today while retaining 4-cam pads for future expansion. Saves 2× `FH12` ($3.48), 8× `TPD4E05U06` ($2.02), 2× `AP2171` ($0.41), passives ($0.21). |
| **A2** | **Replace Hirose `FH12-22S-0.5SH(55)` with Molex `505110-2292` / GCT `FFC2B07-22-T` / LCSC `C2856800` (22-pin 0.5mm bottom-contact ZIF)** | $6.97 (4×) | **$1.40–$2.20** (4×) | **-$4.77 to -$5.57** | Same 22-pin 0.5 mm bottom-contact ZIF for `0.30 mm` `EK004418 V1.1` FPC cables; Hirose carries a ~4× brand premium over Molex/TE/XKB/Jushuo. Requires footprint pad check in Rev B. |
| **A3** | **Replace TI `TPD4E05U06DQAR` (`$0.253`) with LCSC/Nexperia/Onsemi flow-through `USON-10` ESD (`ESD5V0U4U` / `SRV05-4` / `PESD5V0X1BT` / `USBLC6-4` / `TPD4E05U06` on LCSC at `$0.06–$0.09`)** | $5.06 (20×) | **$1.20–$1.80** (20×) | **-$3.26 to -$3.86** | Ordering `TPD4E05U06DQAR` (`C134793`) or pin-compatible **Prisemi `PESD5V0H4UG` / Techpublic `TPD4E05U06` equivalent** (`0.35 pF`, `USON-10` exact footprint!) via JLCPCB/LCSC cuts ESD cost by ~65% with zero PCB change! |
| **A4** | **Consolidate `U13` (`SN74LVC1T45DBVR`, `$0.432`, low DK stock=52) → `SN74LV1T34DBVR` (`$0.265`, 27.5k stock) or Nexperia `74LVC1T45GW` (`$0.08`)** | $0.43 | **$0.08–$0.26** | **-$0.17 to -$0.35** | Also eliminates 1 JLCPCB extended-part reel-change fee (`$3.00` setup) because `U2` & `U12` already use `SN74LV1T34DBVR` (which supports 3.3V→1.8V down-translation via 5V-tolerant input at `VCC=1.8V`)! |
| **A5** | **Replace TI `TCA9548APWR` (`$1.19`) with TI `PCA9548APWR` or LCSC/NXP/XLSEMI `TCA9548A` (`C130026`, ~$0.38 on LCSC)** | $1.19 | **$0.38** | **-$0.81** | Pin-for-pin drop-in (`TSSOP-24`), identical I²C address `0x70` and Linux kernel `i2c-mux-pca954x` driver! |
| **A6** | **Replace TI `SN74AVC4T245PWR` (`$1.15`) with Nexperia `74AVC4T245PW,118` (`~$0.28`)** | $1.15 | **$0.28** | **-$0.87** | Pin-for-pin drop-in (`TSSOP-16`), identical electrical & tri-state specs, ~4× cheaper! |
| **A7** | **JLCPCB Basic Parts Consolidation (Saves ~$27–$36 in PCBA Extended Feeder Fees per batch)** | ~14 extended parts ($42 fee) | **~5 extended parts ($15 fee)** | **-$27/batch** | Swap `0402` resistors/caps, `0603` green LEDs (`C72043` Basic), `10uF 0603` (`C19702` Basic), `10uF 0805` (`C15850` Basic), `22uF 0805` (`C45783` Basic), `100nF 0402` (`C1525` Basic), `1uF 0402` (`C52923` Basic) to JLCPCB Basic library (already matched in our `LCSC` column!). |

### Tier B — Architectural Cost-Down Options (Rev B / Volume Production)

| # | Optimization | Savings / Bd (@100) | Engineering Trade-Off |
|---:|---|---:|---|
| **B1** | **Drop External IMU SPI Level Translation (`U11`, `U12`, `U13`, `D25`, `D26`, `J8`)** if only the onboard `ICM-42688-P` (`U10`) is used, OR run external IMU at native `1.8V` | **-$2.95/bd** | Only recommended if stereo-center external IMU is not needed; keeping `J8` DNP saves **$2.44/bd** immediately with zero PCB change! |
| **B2** | **Remove 12V→3.3V Buck (`U3, L1, C1–C6, R1, R3, R4`)** and power 2 cameras from Rogue `P1` `3.3V` via `R2 = 0 Ω` (already built into this PCB!) | **-$1.05/bd** | Already supported on Rev 1 via `R2`/`R5` jumper! Only viable for 2 low-power cameras (`≤ 700 mA` total) if Rogue `3.3V` rail budget permits; keep buck populated for 4 cameras. |
| **B3** | **Remove Non-MIPI ESD on Internal/Low-Touch Headers** (keep `D1`–`D12` on MIPI + `D17`/`D18` on external `J6`/`J7`, DNP `D13`–`D16` camera sideband if enclosed) | **-$1.01/bd** | Minor ESD trade-off inside sealed robot chassis; keep populated for bench/prototype builds. |
| **B4** | **Alternative High-Stock VIO IMU (`BMI088` / `ICM-42670-P` / `LSM6DSV16X`)** if `ICM-42688-P` allocation tightens | **-$0.80 to -$1.80/bd** | `LSM6DSV16X` (`~$2.10`, high DK/Mouser stock) or `ICM-42670-P` (`~$1.85`); `ICM-42688-P` remains gold-standard for lowest gyro bias instability & FSYNC VIO timestamping. |
| **B5** | **Non-negotiable Fixed Cost: Samtec `QTH-060-01-L-D-A` (`J1`)** | `$4.78/bd` (fixed) | Mates with Connect Tech Rogue `AGX202` `P1` (`QSH-060`); no drop-in clone exists. Note: buying directly from Samtec at Qty 100 drops price to ~$3.85–$4.10. |

---

## 4. Projected Cost-Down Summary (Qty = 100)

| Configuration | Component BOM / Bd | Delta vs Baseline |
|---|---:|---:|
| **Baseline (4-Cam Full Pop, DigiKey/Mouser)** | **$29.03** | — |
| **Option 1: 4-Cam Full Pop + LCSC/Drop-In Swaps (A3+A4+A5+A6)** *(same PCB!)* | **$23.45** | **-$5.58 (-19.2%)** |
| **Option 2: 2-Cam Stereo DNP + LCSC/Drop-In Swaps (A1+A3–A6)** *(same PCB!)* | **$18.85** | **-$10.18 (-35.1%)** |
| **Option 3: Rev B Cost-Engineered 4-Cam (A2+A3–A6, Molex/GCT FPCs)** | **$18.20** | **-$10.83 (-37.3%)** |
| **Option 4: Rev B Cost-Engineered 2-Cam Stereo + Onboard IMU Only (A1–A6+B1)** | **$13.80** | **-$15.23 (-52.5%)** |

---

## 5. Immediate Sourcing Alerts Flagged by Live KiCost (2026-12-23)

1. **`U10` (`ICM-42688-P`)**: Showed `NonStk` at Digi-Key & Mouser on 2026-12-23 — verify **LCSC `C2655148`** (JLCPCB turnkey assembly stock) or Arrow/Avnet/TDK direct before placing a Digi-Key-only kit order.
2. **`U13` (`SN74LVC1T45DBVR`)**: Only `52` units in stock at Digi-Key (`NonStk` at Mouser) — recommend substituting pin-compatible **Nexperia `74LVC1T45GW,125`** / **TI `SN74AXC1T45DBVR`** (or consolidating onto `SN74LV1T34DBVR` in Rev B).
3. **`C5, C6` (`GRM21BR61A226ME44L`, 22 µF 10V 0805)**: Showed `NonStk` on DK/Mouser (stocked as `C45783` Samsung `CL21A226MAQNNNE` on JLCPCB Basic); for Digi-Key/Mouser hand-assembly kits, use **TDK `C2012X5R1A226M125AB`** or **Murata `GRM21BR61C226ME44L`** (22 µF 16V 0805, 200k+ in stock).
