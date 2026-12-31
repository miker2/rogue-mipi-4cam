# Approved Bill of Materials (`rogue-mipi-4cam`) — Stock Verified

Locked, **stock-verified** component selections for the **4× 4-lane MIPI CSI-2 + Dual-IMU VIO adapter board** for the **Connect Tech Rogue (`AGX202`)** carrier and **Vision Components `VC MIPI IMX568`** cameras (using existing `EK004418 V1.1` cables).

All parts below were stock-checked on **2026-12-22** (DigiKey / Mouser / LCSC). Notably, `TPD4E02B04DQAR` was out of stock at DigiKey and consolidated into **`TPD4E05U06DQAR`** (583,000+ in stock, 5 Gbps rated / `0.42 pF`, 4× faster than IMX568's 1.2 Gbps MIPI), and `AP2171W-7` updated to exact in-stock MPN **`AP2171WG-7`**.

---

## 1. Active Components & Connectors

| Ref | Subsystem | MPN | Package | Qty | Stock (2026-12-22) | KiCad 9 Footprint | Notes |
|---|---|---|---|---:|---|---|---|
| `J1` | Carrier B2B | **Samtec `QTH-060-01-L-D-A`** *(or `-02`)* | 2×60, 0.5 mm | 1 | In stock (DigiKey) | `rogue-mipi-4cam:Samtec_QTH-060-01-L-D-A` | `-01` (5 mm) & `-02` (8 mm) share identical PCB footprint; confirm standoff height with calipers before ordering. |
| `J2`–`J5` | Camera FPCs | **Hirose `FH12-22S-0.5SH(55)`** | 22-pin, 0.5 mm | 4 | In stock (DigiKey) | `Connector_FFC-FPC:Hirose_FH12-22S-0.5SH_1x22-1MP_P0.50mm_Horizontal` | Bottom-contact ZIF (`0.3 ± 0.05 mm` FPC), matches `EK004418 V1.1` cables. |
| `J6` | External Sync | **Samtec `FTSH-105-01-L-D-RA`** *(Rev B)* / **`FTSH-105-01-L-DV-K`** *(Rev A)* | 2×5 `1.27 mm` RA THT *(Rev B)* / Vert SMD *(Rev A)* | 1 | In stock (DK / JLCPCB `C5155080` for Rev A) | `PinHeader_2x05_P1.27mm_Horizontal` *(Rev B)* / `Vertical_SMD` *(Rev A)* | `1/9/10=GND`, `2=+3V3_AUX`, `3=EXT_CAM_SYNC`, `4=CAM_SYNC_3V3`, `5..8=TRG_CAM0..3_EXT`. |
| `J7` | QWIIC | **JST `SM04B-SRSS-TB`** | JST SH 1×4 (Right-Angle) | 1 | In stock (DK/LCSC) | `Connector_JST:JST_SH_SM04B-SRSS-TB_1x04-1MP_P1.00mm_Horizontal` | 3.3V QWIIC on `TCA9548A` Ch 6; exits South past 10G PHY heatsink (`~4 mm` lateral clearance). |
| `J8` | Ext Stereo-Center IMU | **JST `BM08B-SRSS-TB`** | JST SH 1×8 (Vertical) | 1 | In stock (DK/LCSC) | `Connector_JST:JST_SH_BM08B-SRSS-TB_1x08-1MP_P1.00mm_Vertical` | Vertical top-entry; 3.3V SPI (`SCK/MOSI/MISO/CS`) + `INT` + `CAM_SYNC_3V3` (`FSYNC`) + `+3V3_AUX` + `GND`. |
| `J9` | Spare `P1` 1.8V Aux | *Unpopulated (`DNP`)* | `2×12` 1.27 mm SMD | 1 (DNP) | N/A (`DNP`) | `Connector_PinHeader_1.27mm:PinHeader_2x12_P1.27mm_Vertical_SMD` | Exposes all 20 remaining `P1` signals (`I2C2/5`, `FRSYNC2–4`, `PWM1–2`, `MCLK2–4`, `RST/PWDN`, `2.8V`, `1.8V`, `GND`) with $0 cost & 0 mm height. |
| `U1` | I²C Switch/Translator | **TI `TCA9548APWR`** | TSSOP-24 | 1 | In stock (DK/M/LCSC) | `Package_SO:TSSOP-24_4.4x7.8mm_P0.65mm` | Powered at `+1V8` (`0x70`), native 1.8V↔3.3V translation, boots all channels off. |
| `U2`, `U12` | 1.8V→3.3V Buffers | **TI `SN74LV1T34DBVR`** | SOT-23-5 | 2 | 33k+ in stock (DK) | `Package_TO_SOT_SMD:SOT-23-5` | `U2`: `FSYNC1`→3.3V; `U12`: `CAM_INT3` (`IMU2_CS#`)→3.3V. |
| `U3` | 12V→3.32V Buck | **TI `TPS563201DDCR`** | SOT-23-6 | 1 | 100k+ in stock (DK/LCSC) | `Package_TO_SOT_SMD:SOT-23-6` | Powered from Rogue `P1` `+12V` (2A max); `33.2k/10k` 1% → `3.318V`, `0 Ω` fallback to Rogue `3.3V`. |
| `U4` | Sync OR Combiner | **TI `SN74LVC2G32DCTR`** | SSOP-8 (SM8) | 1 | 4.6k+ in stock (DK) | `Package_SO:SSOP-8_2.95x2.8mm_P0.65mm` | Contention-free OR of `FSYNC1_3V3`, `EXT_CAM_SYNC`, and DNP `CAM0_FLASH`. |
| `U5`–`U9` | Current-Limited Switches | **Diodes Inc `AP2171WG-7`** | SOT-23-5 (SOT-25) | 5 | In stock (DK/Mouser) | `Package_TO_SOT_SMD:SOT-23-5` | 4× cameras + 1× Aux/QWIIC/Ext-IMU (`95 mΩ` typ, 1A cont / 1.5A limit). |
| `U10` | Onboard VIO IMU | **TDK `ICM-45686`** | LGA-14 (`3.0×2.5 mm`) | 1 | In stock (JLCPCB `C22459454`) | `Package_LGA:Bosch_LGA-14_3x2.5mm_P0.5mm` | Placed at North-Center beside `MH3`. Native 1.8V SPI (24 MHz), `CAM_INT1`, hardware `FSYNC1` on Pin 9 (BalancedGyro™, ±4000 dps / ±32g, 8 KB FIFO), filtered `+1V8_IMU`. |
| `U11` | SPI Level Translator | **TI `SN74AVC4T245PWR`** | TSSOP-16 | 1 | 19k+ in stock (DK) | `Package_SO:TSSOP-16_4.4x5mm_P0.65mm` | Bank 1: `SCK/MOSI` 1.8V→3.3V; Bank 2: `MISO` 3.3V→1.8V with `2~OE = CAM_INT3` (`IMU2_CS#`) auto-tri-state (zero MISO contention with `U10`). |
| `U13` | `IMU2_INT` Translator | **TI `SN74LVC1T45DBVR`** | SOT-23-6 | 1 | 38k+ in stock (DK) | `Package_TO_SOT_SMD:SOT-23-6` | Always-enabled 3.3V→1.8V translator for external IMU interrupt (`CAM_INT2`). |
| `D1`–`D18`, `D25`–`D26` | Unified MIPI + Sideband + IMU ESD | **TI `TPD4E05U06DQAR`** | USON-10 (`2.5×1.0 mm`) | 20 | 583k+ in stock (DK) | `Package_SON:USON-10_2.5x1.0mm_P0.5mm` | Consolidated single ESD part: 12× MIPI (`0.42 pF`, 5 Gbps rated), 4× camera sideband, 2× `J6`/`J7`, 2× `J8` ext IMU. |
| `L1` | Buck Inductor | **Sunlord `SWPA4020S2R2NT`** | `4.0×4.0×2.0 mm` | 1 | In stock (DK/LCSC) | `Inductor_SMD:L_Sunlord_SWPA4020S` | `2.2 µH`, `I_sat ≥ 4.0 A`, shielded. |
| `FB1` | IMU Supply Filter | Murata `BLM15AG601SN1D` (`600 Ω @ 100 MHz`) | 0402 | 1 | In stock (JLCPCB `C76884`) | `Inductor_SMD:L_0402_1005Metric` | Isolates `U10` (`ICM-45686`) `+1V8_IMU` from digital noise. |

## 2. Exported KiCad BOM
Full component-by-component BOM exported directly from the verified 6-sheet schematic: [docs/rogue-mipi-4cam-bom.csv](docs/rogue-mipi-4cam-bom.csv).
