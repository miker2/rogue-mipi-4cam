# Approved Bill of Materials (`rogue-mipi-4cam`)

Locked component selections for the **4× 4-lane MIPI CSI-2 adapter board** for the **Connect Tech Rogue (`AGX202`)** carrier and **Vision Components `VC MIPI IMX568`** cameras (using existing `EK004418 V1.1` 22-to-22-pin shielded FPC cables).

All symbols and footprints below are verified in local **KiCad 9.0.8** standard libraries (`/usr/share/kicad/`), except the Samtec `QTH-060` header which is retained from Antmicro's verified design in a clean local project library.

---

## 1. Active Components & Connectors

| Ref | Subsystem | Part Number | Package | Qty | KiCad 9 Symbol / Footprint | Notes |
|---|---|---|---|---:|---|---|
| `J1` | Carrier B2B | **Samtec `QTH-060-01-L-D-A`** | 2×60, 0.5 mm | 1 | Local `lib/` (from Antmicro `QTH-060`) | 5 mm stack height matching Rogue `QSH-060-01-L-D` & M2.5 5 mm standoffs (`-02` 8 mm / `-03` 11 mm use identical PCB footprint). |
| `J2`–`J5` | Camera FPCs | **Hirose `FH12-22S-0.5SH(55)`** | 22-pin, 0.5 mm | 4 | `Connector_FFC-FPC:Hirose_FH12-22S-0.5SH_1x22-1MP_P0.50mm_Horizontal` | Bottom-contact ZIF flip-lock (`0.3 ± 0.05 mm` FPC), matches existing `EK004418 V1.1` cables & Jetson Orin Nano pinout (`Pin 1 = 3.3V`, `Pin 22 = GND`). |
| `J6` | External Sync | **JST `SM09B-SRSS-TB`** | JST SH 1×9 | 1 | `Connector_JST:JST_SH_SM09B-SRSS-TB_1x09-1MP_P1.00mm_Horizontal` | `GND`, `EXT_CAM_SYNC`, `CAM_SYNC_3V3`, `TRG_CAM0..3`, `3V3_AUX`, `GND`. |
| `J7` | QWIIC | **JST `SM04B-SRSS-TB`** | JST SH 1×4 | 1 | `Connector_JST:JST_SH_SM04B-SRSS-TB_1x04-1MP_P1.00mm_Horizontal` | Standard 3.3V QWIIC (`GND`, `3V3_AUX`, `AUX_I2C_SDA`, `AUX_I2C_SCL`) on `TCA9548A` Ch 6. |
| `U1` | I²C Switch & Level Translator | **TI `TCA9548APWR`** | TSSOP-24 | 1 | `Interface_Expansion:TCA9548APWR` | Powered at **`1.8V`** (`P1` pin 102) on `I2C3` (`P1` pins 75/77), strapped `A0=A1=A2=GND` (`0x70`). Native 1.8V↔3.3V pass-FET translation; all channels off at boot; easier to probe/rework than VQFN. |
| `U2` | Sync Level Shifter | **TI `SN74LV1T34DBVR`** | SOT-23-5 | 1 | `Logic_LevelTranslator:SN74LV1T34DBV` | Powered at `3.3V`; 1.8V-input-compatible non-inverting buffer translating Rogue `FSYNC1` (`P1` pin 85) → `3.3V` with zero back-powering risk. |
| `U3` | Local 12V→3.3V Buck | **TI `TPS563201DDCR`** | SOT-23-6 | 1 | `Regulator_Switching:TPS563201` | Input: Rogue `P1` `+12V` (pins 55–58, rated 2A = 24W). Output: **`3.32V`** (`V_FB = 0.768V`, `R_TOP = 33.2 kΩ` 1%, `R_BOT = 10 kΩ` 1%). Includes 0 Ω fallback selector to Rogue `3.3V` (DNP). |
| `U4` | Sync Combiner | **TI `SN74LVC2G32DCTR`** | SM8 / VSSOP-8 | 1 | `74xGxx:74LVC2G32` | Dual 2-input 3.3V OR gate combining: (1) `FSYNC1_3V3`, (2) `EXT_CAM_SYNC` (`J6` pin 2), and (3) optional `CAM0_FLASH` (0 Ω DNP jumper) onto `CAM_SYNC_3V3` with zero contention. |
| `U5`–`U9` | Per-Port Current-Limited Switches | **Diodes Inc `AP2171W-7`** | SOT-25 | 5 | `Power_Management:AP2171W` | 4× cameras (`CAM0`–`CAM3`) + 1× QWIIC/Aux. Active-HIGH enable, `95 mΩ` typ (~17 mV drop @ 180 mA), 1.0 A continuous / 1.5 A current limit, soft-start, reverse-current blocking. |
| `D1`–`D12` | MIPI CSI-2 ESD | **TI `TPD4E02B04DQAR`** | DFN-10 (`2.5×1.0 mm`) | 12 | `Power_Protection:TPD4E02B04DQA` | `0.25 pF` flow-through 4-ch TVS (3 per camera port: `D0/D1`, `D2/D3`, `CLK`). Zero routing stubs. |
| `D13`–`D18` | Sideband ESD | **TI `TPD4E05U06DQAR`** | DFN-10 (`2.5×1.0 mm`) | 6 | `Power_Protection:TPD4E05U06DQA` | `0.42 pF` flow-through 4-ch TVS: 1 per camera port (`SCL`, `SDA`, `TRG`, `FLASH`) + 2 for `J6` sync & `J7` QWIIC. |

---

## 2. Key Power & Passive Components

| Block | Component | Value / Spec | Package | Qty (Est.) | Notes |
|---|---|---|---|---:|---|
| Buck (`U3`) | Power Inductor (`L1`) | **`2.2 µH`**, shielded, `I_sat ≥ 4.0 A`, `DCR < 40 mΩ` | `4×4 mm` or `5×5 mm` SMD | 1 | Per `TPS563201` datasheet for 3.3V @ 580 kHz. |
| Buck (`U3`) | Input Caps | `2× 10 µF` 25V X5R/X7R + `100 nF` 25V | 0805 / 0402 | 3 | Placed tight across `VIN` & `GND`. |
| Buck (`U3`) | Output Caps | `2× 22 µF` 10V X5R/X7R + `100 nF` | 0805 / 0402 | 3 | Low-ESR ceramic per datasheet. |
| Buck (`U3`) | Bootstrap Cap | `100 nF` 16V X7R | 0402 | 1 | `VBST` to `SW`. |
| Buck (`U3`) | Feedback Divider | `33.2 kΩ` 1% (`R_TOP`), `10.0 kΩ` 1% (`R_BOT`) | 0402 | 2 | `V_OUT = 0.768 × (1 + 33.2/10) = 3.318 V`. |
| Buck (`U3`) | Enable & Fallback | `100 kΩ` (`12V → EN` pull-up/divider), `0 Ω` 0805 (`R_PWR_BUCK` populated, `R_PWR_CARRIER` DNP), `0 Ω` 0402 (`CAM_VDD_SYS_EN` DNP) | 0402 / 0805 | 4 | Default auto-on from Rogue `+12V`; clean bench fallback to Rogue `3.3V`. |
| Load Switches (`U5`–`U9`) | Bypass / Bulk Caps | `10 µF` 10V X5R (output) + `1 µF` (input) per switch | 0603 / 0402 | 10 | Prevents voltage droop during camera hot-plug or trigger surges. |
| I²C (`U1`) | Pull-Up Resistors | `2.2 kΩ`–`4.7 kΩ` to `3.3V` on `CAM0..3` & `AUX_I2C`; `2.2 kΩ` to `1.8V` on `I2C3` (**DNP** default, Rogue has upstream pull-ups) | 0402 | 12 | `RESET#` of `TCA9548A` pulled up to `1.8V` via `10 kΩ`. |
| Sync (`U2`, `U4`, `J6`) | Isolation / Damping | `10 kΩ` pull-downs on `FSYNC1`, `EXT_CAM_SYNC`, `CAM0_FLASH` input; `47 Ω–100 Ω` series damping + `0 Ω` jumpers per `TRG_CAM0..3` | 0402 | ~12 | Clean edges, no floating CMOS inputs, individual port override on `J6`. |
| Status | LEDs & Resistors | Green 0603 LEDs + `1 kΩ` (1× main `3.3V` PG + optional 4× per-port `3.3V` LEDs) | 0603 / 0402 | 2–10 | Quick visual sanity check for each camera power switch. |

---

## 3. Estimated Unit BOM Cost (Low Volume, Excl. PCB/PCBA)
- Samtec `QTH-060-01-L-D-A`: ~$10.00
- 4× Hirose `FH12-22S-0.5SH(55)`: ~$4.80
- Active ICs (`TPS563201`, 5× `AP2171W`, `TCA9548APWR`, `SN74LV1T34`, `SN74LVC2G32`): ~$5.60
- 18× TI flow-through ESD arrays (`TPD4E02B04`, `TPD4E05U06`): ~$4.50
- JST SH headers (`J6`, `J7`) + passives/inductor/LEDs: ~$3.00
- **Total BOM**: **~$28 / board** (+ ~$60–$100 for a 5-board 4-layer controlled-impedance PCBA prototype batch).
