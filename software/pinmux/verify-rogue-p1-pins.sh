#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Read-only target probe for Connect Tech Rogue AGX202 (Jetson AGX Orin, JetPack 7.x).
# Collects the exact DT compatible string, L4T/kernel version, I2C3/SPI controllers,
# gpiochip/line maps, claimed GPIOs, and pinctrl state needed to fill in
# software/dt/rogue-mipi-4cam-pins.dtsi before flashing.
#
# Opt-in active bring-up helper:
#   sudo ./verify-rogue-p1-pins.sh --probe-candidates
# Toggles the 12 unclaimed bidirectional main-domain GPIO candidates (LOW 2s / HIGH 2s)
# so you can identify CAM_INT1 (TP24), CAM_INT3 (TP25), and CAM_INT2 (TP26) on Rev B.
# Default invocation (no flags) is 100% read-only.

set -euo pipefail

CANDIDATE_BIDIR_PINS=(
  PA.03 PG.03 PH.01 PL.03 PQ.01 PQ.04 PR.01 PZ.02
  PAC.02 PAC.03 PAC.04 PAC.05
)

if [ "${1:-}" = "--probe-candidates" ]; then
  if ! command -v gpiofind >/dev/null 2>&1 || ! command -v gpioset >/dev/null 2>&1; then
    echo "Error: gpiod tools (gpiofind, gpioset) are required for --probe-candidates." >&2
    echo "Install with: sudo apt-get install -y gpiod" >&2
    exit 1
  fi
  echo "WARNING: Do NOT probe bare P1 connector pins directly (0.5 mm pitch with +12V nearby)!"
  echo "Probe ONLY the Rev B test points with a multimeter:"
  echo "  TP24 = CAM_INT1 (IMU1_INT1)"
  echo "  TP25 = CAM_INT3 (IMU2_CS#)"
  echo "  TP26 = CAM_INT2 (IMU2_INT)"
  echo ""
  echo "Each unclaimed bidirectional candidate will be driven LOW for 2s, then HIGH for 2s."
  echo "Ctrl-C at any time to stop."
  echo ""

  drive_line_for_2s() {
    local chip="$1" line="$2" val="$3"
    # Background gpioset works across both libgpiod v1.x (-m wait) and v2.x (default hold)
    if gpioset -m wait "$chip" "${line}=${val}" >/dev/null 2>&1 & then
      local pid=$!
      sleep 2
      kill "$pid" >/dev/null 2>&1 || true
      wait "$pid" 2>/dev/null || true
    fi
  }

  for name in "${CANDIDATE_BIDIR_PINS[@]}"; do
    if ! resolved=$(gpiofind "$name" 2>/dev/null) || [ -z "$resolved" ]; then
      echo "SKIP $name (not found via gpiofind)"
      continue
    fi
    read -r chip line <<< "$resolved"
    echo ">>> PROBING $name ($chip line $line): LOW (2s)..."
    drive_line_for_2s "$chip" "$line" 0
    echo ">>> PROBING $name ($chip line $line): HIGH (2s)..."
    drive_line_for_2s "$chip" "$line" 1
  done
  echo "Done probing all ${#CANDIDATE_BIDIR_PINS[@]} bidirectional candidates."
  exit 0
fi

echo "=== System & L4T / Kernel ==="
uname -a
[ -f /etc/nv_tegra_release ] && cat /etc/nv_tegra_release || echo "(no /etc/nv_tegra_release)"
[ -f /proc/device-tree/compatible ] && tr '\0' ' ' < /proc/device-tree/compatible && echo
[ -f /proc/device-tree/model ] && tr '\0' ' ' < /proc/device-tree/model && echo

echo ""
echo "=== Extlinux Boot Config ==="
[ -f /boot/extlinux/extlinux.conf ] && cat /boot/extlinux/extlinux.conf || echo "(no extlinux.conf)"

echo ""
echo "=== I2C Buses & i2c@3180000 (I2C3) ==="
ls -la /dev/i2c-* 2>/dev/null || true
i2cdetect -l 2>/dev/null || true
for p in /proc/device-tree/bus@0/i2c@3180000/status /proc/device-tree/i2c@3180000/status; do
  [ -f "$p" ] && printf "%s = %s\n" "$p" "$(tr -d '\0' < "$p")"
done

echo ""
echo "=== SPI Controllers & Loaded spidev Alias ==="
ls -la /dev/spidev* 2>/dev/null || echo "(no /dev/spidev* currently present)"
for node in /proc/device-tree/bus@0/spi@* /proc/device-tree/spi@*; do
  [ -d "$node" ] || continue
  if [ -f "$node/status" ]; then
    st=$(tr -d '\0' < "$node/status")
  else
    st="n/a"
  fi
  echo "$node -> status=$st"
done
grep -i spidev "/lib/modules/$(uname -r)/modules.alias" 2>/dev/null | head -n 10 || true

echo ""
echo "=== TSC FSYNC Generator (tsc_sig_gen@c6a0000/generator@380) ==="
tsc_node=/proc/device-tree/tsc_sig_gen@c6a0000/generator@380
if [ -d "$tsc_node" ]; then
  [ -f "$tsc_node/status" ] && printf "status = %s\n" "$(tr -d '\0' < "$tsc_node/status")"
  if command -v od >/dev/null 2>&1; then
    [ -f "$tsc_node/freq_hz" ] && printf "freq_hz = %s\n" "$(od -An -tu4 --endian=big "$tsc_node/freq_hz" | tr -d ' ')"
    [ -f "$tsc_node/duty_cycle" ] && printf "duty_cycle = %s\n" "$(od -An -tu4 --endian=big "$tsc_node/duty_cycle" | tr -d ' ')"
    [ -f "$tsc_node/gpio_pinmux" ] && printf "gpio_pinmux (hex u32 BE) = %s\n" "$(od -An -tx4 --endian=big "$tsc_node/gpio_pinmux" | xargs)"
  fi
else
  echo "(not found: $tsc_node)"
fi

echo ""
echo "=== NVCSI / VI Paths ==="
for p in /proc/device-tree/bus@0/host1x@13e00000/nvcsi@15a00000/status /proc/device-tree/tegra-capture-vi/status; do
  [ -f "$p" ] && printf "%s = %s\n" "$p" "$(tr -d '\0' < "$p")"
done

echo ""
echo "=== GPIO Chips & Lines (check PBB.00-02, PCC.00-03, and CAM_INT* candidates) ==="
if command -v gpiodetect >/dev/null 2>&1; then
  gpiodetect
  gpioinfo | grep -E "gpiochip|PBB\.0[0-2]|PCC\.0[0-3]|PA\.03|PG\.03|PH\.01|PL\.03|PQ\.0[14]|PR\.01|PZ\.02|PAC\.0[2-5]|PEE\.0[25]|PY\.0[0-3]|PZ\.0[3-6]|CAM|FSYNC|SPI|INT" || true
else
  echo "(install gpiod package to run gpiodetect/gpioinfo)"
fi

echo ""
echo "=== DebugFS Claimed GPIOs (requires root) ==="
if [ -r /sys/kernel/debug/gpio ]; then
  cat /sys/kernel/debug/gpio
else
  echo "(run with sudo to read /sys/kernel/debug/gpio)"
fi

echo ""
echo "=== DebugFS Tegra234 Pinmux for pcc / pbb / candidates / spi / cam (requires root) ==="
if [ -d /sys/kernel/debug/pinctrl ]; then
  for f in /sys/kernel/debug/pinctrl/*/pinmux-pins /sys/kernel/debug/pinctrl/*/pinconf-groups; do
    [ -r "$f" ] || continue
    echo "--- $f ---"
    grep -iE "pcc|pbb[0-2]|pa3|pg3|ph1|pl3|pq1|pq4|pr1|pz2|pac[2-5]|pee[25]|spi2|spi3|spi1|cam_int|fsync" "$f" | head -n 80 || true
  done
else
  echo "(no /sys/kernel/debug/pinctrl)"
fi
