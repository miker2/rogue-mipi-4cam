# Rev B.1 Bringup Plan

Work through the stages in order. Each has a pass gate; stop if it fails. Expensive parts (Jetson, cameras) connect only after the board has passed without them. Issue numbers refer to [REVB_REVIEW.md](REVB_REVIEW.md); fixes are in [ISSUE_LOG.md](ISSUE_LOG.md). Test points keep their numbers, but several moved on Rev B.1, so find them on the new layout.

| Stage | Proves | Connected |
|---|---|---|
| 0 | Ready to start | Nothing |
| 1 | Assembly is correct, no shorts | Nothing |
| 2 | Power and logic work on the bench | Bench supplies |
| 3 | Power holds under load | Bench supplies, dummy loads |
| 4 | Safe on the Rogue; I2C and sync work | Rogue |
| 5 | Onboard IMU | Rogue |
| 6 | Interrupt pins identified; external IMU | Rogue, `J8` IMU |
| 7 | One camera | Rogue, 1 camera |
| 8 | All cameras, and MIPI margin | Rogue, 4 cameras |
| 9 | Synchronised system and soak | Everything |

**Equipment:** two current-limited bench supplies, multimeter, oscilloscope (200 MHz or more), a 1.8 V-capable I2C/SPI adapter, microscope, 22-pin 0.5 mm FPC breakout, four 18 ohm 2 W resistors, 1k resistors, thermal camera or probe.

**Test points:** TP10 +12V, TP11 +3V3, TP12 +1V8, TP13 +1V8_IMU, TP14/15 GND, TP16/17 I2C3 SCL/SDA, TP18 FSYNC1 (1.8 V), TP19 sync (3.3 V), TP20-23 SCK/MOSI/MISO/CS0, TP24 `CAM_INT1`, TP25 `CAM_INT3`, TP26 `CAM_INT2`, TP1-5 load-switch fault flags, TP6-9 camera flash.

## Rules

- Power off the Rogue fully, and disconnect its supply, before mating the board or touching an FPC.
- **Never connect an FPC live.** A skewed cable can put 3.3 V on a 1.2 V MIPI pin.
- Do not run `verify-rogue-p1-pins.sh --probe-candidates` (S1) or `fsync_pulse_gen` without `--line 10` (S2).
- Do not fit `R2` (M6). Never fit `R5` and `R6` together; that joins the buck to the carrier 3.3 V.
- Use one board as the sacrificial first article. Record serial number, readings and rework for each board.

## Stage 0: Readiness

- [ ] Software fixes S1-S3 applied.
- [ ] P1 pin 103/106/117 mapping requested from Connect Tech.
- [ ] `R54` is 1k on the assembled board (M5).
- [ ] `R3` stays 33.2k; change it only if stage 3 measures low (M1).
- [ ] Baseline saved from the Rogue **without** the board: `dmesg`, and default-mode output of `verify-rogue-p1-pins.sh`.
- [ ] Recovery route confirmed: serial console works, and `extlinux.conf` has a second boot entry without the overlays.

## Stage 1: Unpowered inspection

- [ ] Microscope: `J1`, `J2`-`J5`, `U10`, and all USON-10 parts for bridges and lifted pins. Check pin 1 on every IC.
- [ ] `J1` chamfers face north and pegs are seated. Marking is `-01` (5 mm), not `-03`.
- [ ] `R2`, `R6`, `R19`, `R20`, `R34`, `R55`, `R57`, `J9` are empty.
- [ ] `J6` leads trimmed on the underside; check clearance over the Rogue with the board dry-fitted.
- [ ] Resistance to GND after settling, not a short: TP10, TP11, TP12, TP13, and pin 1 of each of `J2`-`J5`. Compare boards with each other.
- [ ] TP10 to TP11, TP11 to TP12 and TP10 to TP12: no short.
- [ ] `J2`-`J5`: pin 22 beeps to GND, **pin 1 does not**.
- [ ] MIPI: each line from the FPC pin to its `J1` pin has continuity. No P-to-N or line-to-GND short.

**Gate:** no shorts, and every orientation correct.

## Stage 2: Bench power, off the Rogue

1. Set a supply to 12.0 V with a **100 mA limit**. Connect to TP10 and TP14. Ramp up from 0 V while watching current.
2. Measure:

| Point | Expect (`R3` = 33.2k) | Expect (`R3` = 34.0k) |
|---|---|---|
| TP11 +3V3 | 3.23-3.40 V | 3.29-3.47 V |
| `J2`-`J5` pin 1, `J7` pin 2, `J8` pin 8 | Within 20 mV of TP11 | Same |
| TP12, TP13 | About 0 V (1.8 V comes from the Rogue) | Same |
| TP19 | Low | Low |

3. Six green LEDs on (`D19`-`D24`). Input current should be in the low tens of mA at most.
4. Scope TP11: startup without overshoot past 3.6 V; ripple under 50 mV p-p. Scope the switch node for ringing (M4).
5. Apply **1.8 V, 50 mA limit** to TP12. Check TP13 is 1.8 V.
6. Measure the 1.8 V current with TP18 low, then with TP18 at 1.8 V. `R54` (1k) limits this to under 2 mA. A jump near that points to the `U14`/`U10` pin 9 conflict (M5).
7. Sync logic: drive TP18 with a 1.8 V, 30 Hz square wave. TP19 and pin 6 of `J2`-`J5` follow at 3.3 V; `R54` follows at 1.8 V. Repeat with 3.3 V on `J6` pin 3.
8. I2C: fit temporary 2.2k pull-ups to 1.8 V on TP16/17 (`R19`/`R20` are empty). `0x70` must acknowledge. Select each channel and look for 3.3 V pull-up levels downstream.
9. IMU: on TP20-23 at 1 MHz and 1.8 V, mode 0, read register `0x72`. Expect `0xE9`.

**Gate:** all rails in range, `0x70` and `0xE9` both read, sync follows from both inputs.

## Stage 3: Load test

1. Raise the 12 V limit to 1 A. Connect one 18 ohm load (about 180 mA) **at the far end of a real camera cable** on `J2`, then add `J3`, `J4`, `J5`.
2. With all four loaded, record voltage at each cable end, then repeat with 300 mA on `J7`.
3. Run fully loaded for 30 minutes. Measure `U3`, `L1`, `U5`-`U9` and the +3V3 traces.
4. Short one camera output briefly through an ammeter. Its flag must pull low (fit a 10k pull-up to 3.3 V on that TP) and the other rails must stay up.

| Result | Action |
|---|---|
| At least 3.20 V at every cable end | Pass |
| 3.135-3.20 V | Fit `R3` = 34.0k and repeat |
| Below 3.135 V | **Do not connect cameras.** Fit `R3` and parallel the +3V3 trace with wire |

**Gate:** every cable end at least 3.20 V and at most 3.465 V, loaded and unloaded. No part above 80 C.

## Stage 4: First mate with the Rogue

1. Rogue off. Dry-fit, check `J1` alignment, tighten the three M2.5 screws evenly. Confirm clearance to the 10G heatsink, fan connector and microSD.
2. No cameras, no external IMU, no overlays. Power on and watch the serial console.
3. Measure TP10, TP11, TP12. Capture the power-up order of the three rails.
4. Compare `dmesg` with the baseline. No new errors.
5. I2C, with no overlay loaded:

```bash
sudo i2cdetect -y -r 2          # expect 0x70
sudo i2cset -y 2 0x70 0x02      # select channel 1 (CAM1)
sudo i2cget -y 2 0x70           # expect 0x02
sudo i2cset -y 2 0x70 0x00      # all channels off
```

6. Sync: the stock device tree already runs FSYNC1 at 30 Hz, 25 % duty. Confirm on TP18, TP19 and `J2`-`J5` pin 6.

**Gate:** clean boot, `0x70` present, 30 Hz on all four trigger pins.

## Stage 5: Onboard IMU (`U10`)

1. Load the `U10`-only SPI overlay (S3). Find the device with `ls /dev/spidev*`; the bus number may not be 1.
2. Start slow, then raise the clock through 1, 4, 8, 12 and 24 MHz:

```bash
sudo ./dual_imu_reader --spi0 /dev/spidevX.0 --spi0-hz 1000000 --single --probe-only
sudo ./dual_imu_reader --spi0 /dev/spidevX.0 --spi0-hz 1000000 --single \
     --odr 1600 --poll-hz 200 --count 16000 --out imu.csv
```

3. At rest: acceleration magnitude 9.81 +/- 0.3 m/s2, gyro near zero, temperature plausible. Tip the board through all six faces and confirm axis signs.
4. No "dropped FIFO pkt" warnings. Use the fastest clock that stays clean for 10 minutes, less one step. SPI has no series damping (H2), so look at SCK on TP20.
5. FSYNC: `hw_fsync_tag` appears at 30 Hz. Check the delay field tracks a known offset (S4).
6. Confirm the IMU stays clean while the buck is loaded.

**Gate:** 10 minutes with no dropped packets, correct gravity, 30 Hz frame tags.

## Stage 6: Find the interrupt pins, then the external IMU

Do this **passively**: every candidate stays an input. Skip it if Connect Tech supplied the mapping, but still confirm once.

Use `gpiofind` to turn names into chip and line numbers, then watch all 14 candidates with `gpiomon`: `PA.03 PG.03 PH.01 PL.03 PQ.01 PQ.04 PR.01 PZ.02 PAC.02 PAC.03 PAC.04 PAC.05` on the main chip, `PEE.02 PEE.05` on the AON chip.

| Signal | Stimulus | Look for |
|---|---|---|
| `CAM_INT3` (TP25) | Touch TP25 to GND through 1k, `J8` empty | Line that falls each time |
| `CAM_INT2` (TP26) | Touch `J8` pin 6 to `J8` pin 8 (3.3 V) through 1k | Line that rises each time |
| `CAM_INT1` (TP24) | Run `dual_imu_reader --single --drdy-mode --odr 50` without `--int1`. It configures the IMU, then exits with an error, leaving INT1 pulsing | Line toggling at 50 Hz |

- If `CAM_INT3` is on `PEE.02` or `PEE.05`, it is input-only and cannot drive chip select. Move `R56` to `R57` and use `PAC.07`.
- If no candidate responds, the pin may be claimed or wired elsewhere. Ask Connect Tech; do not start driving pins.

Then update `rogue-mipi-4cam-pins.dtsi`, rebuild, and load the dual overlay. Check `J8` wiring (1 GND, 8 +3V3) before connecting. Start the external IMU at 1 MHz and raise to 12 MHz at most. Run both IMUs together and confirm neither corrupts the other.

**Gate:** three pins identified and written down; both IMUs clean for 10 minutes.

## Stage 7: First camera

Start with **CAM0 (`J2`)**. All four cameras are now within 13.5 ps of their clock, so the choice is only convenience. The overlay enables CAM1 and CAM2 by default, so edit `rogue-mipi-4cam-pins.dtsi` to enable only CAM0.

1. Before any cable: confirm the 4-lane IMX568 mode exists in your `vc_mipi_nvidia` branch, and that the overlay properties match it. Build against the real L4T headers, not the stubs.
2. Power off. Fit the cable, check it is square and latched. With the camera attached but unpowered, confirm pin 1 is not shorted to GND.
3. Power on. Measure 3.3 V at the camera; current should be at most 180 mA.
4. Before loading the camera overlay: `sudo i2cset -y 2 0x70 0x01`, then `sudo i2cdetect -y -r 2`. Expect `0x1a` and `0x10`.
5. Load the overlay. Check `dmesg` for a successful probe, and `/dev/video0`.
6. Turn on receiver error tracing, then stream free-running (trigger off):

```bash
echo 1 | sudo tee /sys/kernel/debug/tracing/events/tegra_rtcpu/enable
v4l2-ctl -d /dev/video0 --list-formats-ext
v4l2-ctl -d /dev/video0 --set-fmt-video=width=2472,height=2064,pixelformat=RG10 \
         --stream-mmap --stream-count=300 --stream-to=/dev/null
sudo cat /sys/kernel/debug/tracing/trace | grep -iE 'err|crc|ecc|phy'
```

7. Use the format the driver lists; mono and colour modules differ. Record a clip and check it by eye for tearing, sparkle and shifted lines.

| Symptom | Look at first |
|---|---|
| No `0x1a` | Cable seating, mux channel, 3.3 V at the camera |
| Probes, but no frames | Trigger mode, lane count, `tegra_sinterface`, `port-index` |
| Timeouts with no PHY errors | Clock lane, `cil_settletime`, discontinuous clock setting |
| CRC, ECC or PHY errors | MIPI signal quality (H1) |
| Good image, occasional errors | Marginal timing (H1); go to the stage 8 comparison |

**Gate:** 300 frames with no errors, then 10 minutes at full frame rate with none.

## Stage 8: All cameras and MIPI margin

This stage proves the Rev B.1 routing. Frames arriving is not enough; count errors.

1. Test each port alone with the **same camera and cable**, in the order CAM0, CAM1, CAM2, CAM3. On paper the ports are now equal: every pair is matched to 0.1 ps, and data to clock to 13.5 ps.
2. On each port run 1 hour at full rate (RAW10, 79.4 fps, about 286,000 frames). Log every CRC, ECC and PHY error and every dropped frame.
3. For a failing port, swap camera and cable. If the fault stays with the port, it is the board.
4. Sweep `cil_settletime` around the automatic value. A narrow working range means little margin.
5. Repeat the worst port with the board cold and hot, across the range your application needs.
6. Run CAM1 and CAM2 together, then all four, to expose crosstalk and supply droop. Recheck voltage at each camera.
7. If ports fail, try a lower lane rate if the driver offers one. Lower frame rate alone does not normally change the lane rate. If errors vanish at the lower rate, routing margin is the cause.

| Result | Decision |
|---|---|
| Zero errors on all ports, 2 or more boards, across temperature | Routing accepted |
| Errors on some ports | Use clean ports only; reroute |
| Errors on all ports | Recheck driver settings once, then reroute |

**Gate:** 1 hour with zero errors with all four cameras streaming.

## Stage 9: Synchronised system

1. Switch to triggered mode using the hardware generator at 30 Hz. The camera overlay sets 1 % duty (333 us pulse).
2. Compare flash outputs on TP6-TP9 with TP19. Record camera-to-camera spread and trigger-to-exposure delay.
3. Check each camera frame has one matching IMU frame tag. Over 1 hour the counts must match exactly.
4. Repeat with an external 3.3 V trigger on `J6` pin 3, with FSYNC1 disabled. The two inputs are ORed, so both running together gives double triggers.
5. Point all cameras at one fast LED counter and confirm the same value in every image.
6. Soak for 24 hours with four cameras, both IMUs and a busy CPU/GPU. Log errors, drops, temperatures and +3V3.
7. Power-cycle 20 times. Every device must enumerate every time.

**Gate:** no CSI errors, no lost or duplicate triggers, and 20 clean boots.

## Record for each board

Serial number, rework done, rail voltages (unloaded, loaded, at cable end), IMU maximum clean SPI clock, error count per port and hours run, temperatures, L4T and driver versions, and pass or fail for each stage.
