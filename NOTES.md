# Exploration Notes & Audit Log (`rogue-mipi-4cam`)

This file records exploratory findings from the Antmicro reference design, KiCad 9.0.8 baseline checks, and the **independent reasoning-agent audit** verified directly against primary documentation in `docs/`:
- [docs/CTIM-00086-AGX202_Manual.pdf](docs/CTIM-00086-AGX202_Manual.pdf) (Connect Tech Rogue AGX202 User's Guide, Rev 0.11, 2026-10-06)
- [docs/VC_MIPI_Camera_Module_Manual.html](docs/VC_MIPI_Camera_Module_Manual.html) (Vision Components VC MIPI Hardware Operating Manual)

---

## 1. Repository & KiCad 9.0.8 Baseline

- **Fork location**: `/home/michael/repos/rogue-mipi-4cam` (branch `main`, forked from `antmicro/jetson-agx-csi-adapter`, Apache-2.0).
- **KiCad version**: `9.0.8`.
- **Antmicro baseline PCB** (`jetson-agx-csi-adapter.kicad_pcb`):
  - **4 copper layers**: `F.Cu` (signal), `In1.Cu` (power), `In2.Cu` (power), `B.Cu` (signal), `1.566 mm` thick.
  - **Outline & mounting holes**: `~73.60 mm × 72.75 mm`, two `3.5 mm` NPTH mounting holes (`MP1` at `(150, 72.76)`, `MP2` at `(183.5, 104.96)` relative to `J1` at `(150, 100.89)`).
  - **Audit finding**: Those mounting holes and outline are for the **NVIDIA AGX DevKit**, **not** the Connect Tech Rogue `AGX202` (`92 × 107 mm` with `M2.5, 5 mm` standoffs around `P1`). The PCB outline, mounting holes, and connector stack height must be redesigned to fit the Rogue and its custom aluminum bracket.
- **Baseline ERC** (`kicad-cli sch erc`):
  - **0 errors**, **258 warnings**: `154` `lib_symbol_issues`, `100` `footprint_link_issues`, `4` `same_local_global_label`.
  - `sym-lib-table` and `fp-lib-table` reference `${KIPRJMOD}/lib/...` which is absent from the Antmicro clone (symbols/footprints are only cached inside `.kicad_sch`/`.kicad_pcb`). Plan to migrate to KiCad 9 standard / local project libraries during schematic capture.

---

## 2. Connect Tech Rogue `AGX202` (`P1`) — Verified from `CTIM-00086` Rev 0.11

Verified directly from [docs/CTIM-00086-AGX202_Manual.pdf](docs/CTIM-00086-AGX202_Manual.pdf) (pages 20–22, 28):

- **Connector on Rogue**: Samtec **`QSH-060-01-L-D`** (120-pin, 0.5 mm pitch) with **`M2.5, 5 mm` mounting standoffs**.
  - **Audit catch**: Antmicro used `QTH-060-03-L-D-A` (**11 mm** stack height for DevKit). Flush mating with the Rogue's 5 mm standoffs requires **`QTH-060-01-L-D-A`** (5 mm), unless taller M2.5 spacer extensions are intentionally used to clear the aluminum bracket or nearby Rogue components.
- **CSI-2 lanes**: Matches Antmicro `J1` pin-for-pin across `CSI0`–`CSI7`. Manual p. 22 confirms: *"Only 6 of the CSI2 interfaces can be used at once in 2 lane configuration. Only 4 interfaces when using 4 lane configuration."*
- **Power rails on `P1`**:
  - **Pins `55, 56, 57, 58`**: **`+12V`** (up to **2A @ 12V = 24W**). Manual explicitly warns: *"CAUTION! – The 12V pins shown above differ from that of the NVIDIA® dev kit pinout."* Antmicro leaves pins 55–58 unconnected (no short), and this gives us a clean 24W `+12V` source if we add a local `12V → 3.3V` buck regulator.
  - **Pins `108, 110, 118, 120`**: All four are **`3.3V`** on the Rogue `AGX202` (verified no conflict with `+12V`; note `CTIM-00086` does not publish an explicit amp rating for `P1`'s `3.3V` rail, whereas `12V` is explicitly rated for `2A`).
  - **Pins `81, 82, 83`**: `+2.8V`. **Pin `102`**: `1.8V`. **Pin `119`**: `CAM_VDD_SYS_EN`.
- **Control / I²C / Sync on `P1`** (*"All non-CSI-2 I/O is 1.8V levels"*, p. 22):
  - **Pins `75 / 77`**: `I2C3_SCL` / `I2C3_SDA` (1.8V; `i2c@3180000` on AGX Orin).
  - **Pins `87 / 89`**: `I2C2_SCL` / `I2C2_SDA` (1.8V); **Pins `105 / 107`**: `I2C5_SCL` / `I2C5_SDA` (1.8V) — two additional unused camera I²C buses are available on `P1`.
  - **Pin `85`**: `FSYNC1` (1.8V; matches Antmicro's `GPIO10` net on pin 85). Also **Pins `98, 97, 96`**: `FRSYNC2`, `FRSYNC3`, `FRSYNC4` (1.8V).
  - **Pins `95 / 92`**: `CAM0_RST#` / `CAM1_RST#`; **Pins `93 / 90`**: `CAM0_PWDN` / `CAM1_PWDN`; **Pins `91 / 88 / 94`**: `CAM_MCLK2/3/4`.

---

## 3. CSI 4-Lane Brick Pairing — Corrected from Initial Exploration

- **Initial bug caught**: The first draft paired `CAM2 = CSI4 + CSI6` and `CAM3 = CSI5 + CSI7` because they sit on adjacent odd/even pins of `J1`. **Jetson AGX Orin forbids cross-brick 4-lane pairing in hardware.**
- **Verified 4-lane bricks** (matches Jetson AGX Orin Camera Design Guide and Antmicro's `J2`/`J3` netlist):
  - **`CAM0`**: `CSI0` + `CSI1` (`J1` pins `1–16`, clock = `CSI0_CLK` pins 7/9)
  - **`CAM1`**: `CSI2` + `CSI3` (`J1` pins `19–34`, clock = `CSI2_CLK` pins 25/27)
  - **`CAM2`**: **`CSI4` + `CSI5`** (`J1` odd pins `37–51` + odd pins `59–73`, clock = `CSI4_CLK` pins 43/45)
  - **`CAM3`**: **`CSI6` + `CSI7`** (`J1` even pins `38–52` + even pins `60–74`, clock = `CSI6_CLK` pins 44/46)
- **Antmicro netlist quirks noted** (do not blindly copy `J2`/`J3`):
  - Antmicro's `J2` had `CSI4_CLK_P`/`N` inverted on pins 28/29 relative to `J3`'s `CSI0_CLK_N`/`P`.
  - Antmicro mapped `CAM0`/`CAM1` I²C & VSYNC to `CSI4–7` (`J2`) and `CAM2`/`CAM3` to `CSI0–3` (`J3`). Wire directly from `J1` nets with consistent `CAM0..3` numbering.

---

## 4. VC MIPI IMX568 & 22-Pin FPC Pinout — Verified from Official VC Manual

Verified directly from [docs/VC_MIPI_Camera_Module_Manual.html](docs/VC_MIPI_Camera_Module_Manual.html) (§1.2 and §1.4.1):

- **Initial critical bug caught**: The first draft **swapped the "Regular Host" and "Inverse Host" columns**, putting `GND` on host pin 1 and `Vcc3V3` on host pin 22. Wiring a bottom-contact FPC connector that way would reverse `3.3V` and `GND` and **destroy the cameras**.
- **Verified pinout (§1.4.1 table)**:
  - Vision Components' shielded `EK004418` cable (100 mm, 22-to-22 pin) has signal contacts on **one side** and a GND shield on the opposite side.
  - Mating two bottom-contact sockets reverses pin order (`1 ↔ 22`):
    - **Sensor Module side**: `Pin 1 = GND`, `Pin 17 = trigger_to_sensor`, `Pin 18 = flash_from_sensor`, `Pin 20 = I2C_SCL`, `Pin 21 = I2C_SDA`, `Pin 22 = Vcc3V3`.
    - **Regular Host (22-Pin, bottom-contact)** *(matches NVIDIA Jetson Orin Nano `J20`/`J21` and Forecr `DSADDON`/`DSBOARD-ORNX`)*: **`Pin 1 = Vcc3V3`**, `Pin 2 = I2C_SDA`, `Pin 3 = I2C_SCL`, `Pin 4 = GND`, `Pin 5 = flash_from_sensor`, `Pin 6 = trigger_to_sensor`, ..., **`Pin 22 = GND`**.
  - All sideband signals (`trigger_to_sensor`, `flash_from_sensor`, `I2C_SCL`, `I2C_SDA`) are **3.3V LVTTL/LVCMOS** (§1.4.1 footnote `[2]`).
  - Full table is recorded in [DESIGN.md](DESIGN.md).
- **Verified IMX568 electrical specs (§1.2)**:
  - **Initial bug caught**: First draft understated max active current as `100 mA` (`360–400 mA` for 4 cameras).
  - **Actual official spec**: **`180 mA @ 3.3V` max when active**, **`45 mA` standby**, max CSI-2 speed `1.2 Gbps/lane` (up to `97.0 fps @ 8-bit` / `79.4 fps @ 10-bit` / `67.2 fps @ 12-bit` in 4-lane mode).
  - **4× IMX568 max load**: **`720 mA`** + board logic/LEDs + QWIIC (`J4`) → design power delivery for **≥ 1.0 A**.
  - **Strict voltage tolerance**: **`3.3V ± 5%` (`3.135V` min) at the camera module input**, *excluding cable voltage drop*. Avoid high-resistance 0603 PPTC polyfuses in series with `3.3V`; prefer low-`R_on` current-limited load switches (e.g., `TPS22918` / `AP22811`) and consider a local `12V → 3.3V` buck from Rogue `P1` pins `55–58`.

---

## 5. Circuit Audit Findings (Antmicro Components to Redesign / Fix)

### A. External Sync Circuit (`Q1`, `R23`, `R42`, `R36–R39`, `J6`) — **Must Redesign**
1. **3.3V-into-1.8V Overvoltage Hazard**: In Antmicro's BOM, **both `R23` (`FSYNC1` 1.8V → `Q1` gate) and `R42` (`EXT_CAM_SYNC` → `Q1` gate) are populated (`dnp=False`)**. Feeding 3.3V into `J6` pin 2 directly drives **3.3V into Jetson's 1.8V-only `FSYNC1` pin (`P1` pin 85)** and causes contention. Must isolate `FSYNC1` from `EXT_CAM_SYNC` cleanly.
2. **Marginal `V_GS(th)` + Inversion on `Q1` (`BSS138AKA`)**: `Q1` is an inverting open-drain common-source stage whose `BSS138` (`V_GS(th,max) = 1.5V`, uncharacterized at `1.8V`) is marginal when driven from a 1.8V Jetson GPIO through a 2kΩ pull-down (`R43`). Replace with a proper 1.8V→3.3V non-inverting buffer (e.g., `SN74LV1T34` / `SN74AXC1T45`) or dedicated sync mux/OR-gate.
3. **Separate `TRG` and `FLASH` Pins on IMX568**: `TRG` (host pin 6) is input-only and `FLASH` (host pin 5) is output-only. Tying all four `TRG` pins together cannot support camera-to-camera master/slave sync unless `FLASH` from at least `CAM0` (or all 4) can be jumpered/routed to the trigger bus or `J6`.

### B. I²C Mux & Translator (`U1` + `U2`) — **Recommended Simplification**
- Antmicro uses `U2` (`NTS0102`, auto-direction pass-gate translator with internal 10kΩ pull-ups & edge accelerators sensitive to parallel 2kΩ pull-ups / cable capacitance) feeding `U1` (`PCA9547`, 1-of-8 mux defaulting to Ch 0 enabled at power-up).
- **Recommended**: Replace both with a single **`TCA9548A` at `0x70` powered at `1.8V`** (`V_CC` range `1.65V–5.5V`). Provides native 1.8V↔3.3V pass-FET translation, boots with all channels disconnected, drops `NTS0102`, and matches `vc_mipi_nvidia`'s `tca9548@70` DTS verbatim.

### C. ESD Protection Gap
- In Antmicro's netlist, `D5` (`PUSB3F96X`) only covers `CAM3_I2C` and `AUX_I2C`. `CAM0`–`CAM2` I²C lines and all 16 MIPI lanes have **no ESD protection**. Add `< 0.5 pF` MIPI TVS arrays and I²C/TRG ESD protection per port.

### D. Software (`vc_mipi_nvidia`) 4-Lane Overlay Gap
- Upstream `Forecr_DSADDON_OrinAGX/tegra234-p3737-camera-vc_mipi-overlay.dts` only defines `#if VC_MIPI_LANES == 1` and `2` (since Forecr's board is 6× 2-lane). For 4-lane IMX568 operation, add a `#if VC_MIPI_LANES == 4` block (`BUS_WIDTH 4`, `NUM_LANES "4"`, updated `PIX_CLK_HZ`) mapped to `serial_a`, `serial_c`, `serial_e`, `serial_g`.

---

## 6. Verification Status & Bring-Up Checklist

- [x] **Calipers on Rogue Rev D M2.5 standoffs**: Confirmed **`4.9–5.15 mm`** (`QTH-060-01-L-D-A`, 5 mm) and all 3 hole spacings within `< 1 mm`; confirmed `P1` North chamfers + `+3.3 V` on Pins `118/120` (NE).
- [x] **Multimeter check on `EK004418 V1.1` cable + `VC MIPI IMX568` (`VK000636`)**: Confirmed same-side (Type A) straight-through cable and end-to-end `GND`/`+3.3 V` polarity (**22-for-22 match** with `FH12-22S-0.5SH(55)`).
- [x] **Fan voltage check**: Confirmed `Delta KFB0612HA` (`12 V, 0.40 A`) — wire to Rogue `P11` (`12V FAN`) via Molex `51021-0400` / `0151340402` PicoBlade pigtail.
- [ ] **Connect Tech Rogue BSP software checks (bring-up — see `software/`):**
  - Run `software/pinmux/verify-rogue-p1-pins.sh` on Rogue `AGX202` to confirm live Tegra234 balls for `I2C3`, `FSYNC1` (`P1` pin 85), `CAM_SPI` (`P1` pins 111–114), and `CAM_INT1..3` (`P1` pins 117/106/103).
  - Configure **TDK `ICM-45686`** (`U10`, DS-000577) + external SPI IMU (`J8`, CS on `CAM_INT3`, INT on `CAM_INT2`) with Pin 9 in `FSYNC` input mode.
  - Deploy 4-lane `#if VC_MIPI_LANES == 4` DTS overlay (`serial_a/c/e/g`) for `VC MIPI IMX568` + `TCA9548A@70` (Ch 0–3 cameras, Ch 6 Qwiic).
