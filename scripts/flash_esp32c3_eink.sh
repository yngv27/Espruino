#!/bin/bash
# Flash ESP32C3_EINK firmware to Xteink / ED043WC1 reader.
# Usage: ./scripts/flash_esp32c3_eink.sh [/dev/tty.usbmodemXXXX]
#
# If you see "Invalid head of packet (0x5B)" Espruino is RUNNING (not bootloader).
# Use --before usb_reset (this script) — do NOT use --before no_reset unless already in ROM.
#
# Power-button entry (no GPIO9 access):
#   1. Unplug USB completely (device off)
#   2. Hold POWER, plug USB in, keep holding 2–3 s, release
#   3. Run this script immediately (or use --retry below while repeating step 2)
#
# Optional: ./scripts/flash_esp32c3_eink.sh /dev/tty.usbmodem11301 --retry

set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PORT="${1:-}"
RETRY=0
if [ "${2:-}" = "--retry" ] || [ "${1:-}" = "--retry" ]; then
  RETRY=1
  [ "$1" = "--retry" ] && PORT=""
fi
BAUD=115200

if [ -z "$PORT" ] || [ "$PORT" = "--retry" ]; then
  PORT="$(ls /dev/tty.usbmodem* 2>/dev/null | head -1)"
fi
if [ -z "$PORT" ]; then
  echo "No USB serial port found. Pass port: $0 /dev/tty.usbmodem11301"
  exit 1
fi

if [ -f "$ROOT/esp-idf-4/esp-idf/export.sh" ]; then
  # shellcheck disable=SC1091
  source "$ROOT/esp-idf-4/esp-idf/export.sh"
fi

ESPTOOL="${ESPTOOL:-$IDF_PATH/components/esptool_py/esptool/esptool.py}"
if [ ! -f "$ESPTOOL" ]; then
  ESPTOOL="$(python3 -c "import esptool, os; print(os.path.join(os.path.dirname(esptool.__file__), 'esptool.py'))" 2>/dev/null || true)"
fi
if [ ! -f "$ESPTOOL" ]; then
  echo "esptool.py not found. Source ESP-IDF export.sh first."
  exit 1
fi

BIN="$ROOT/bin/build"
for f in "$BIN/bootloader/bootloader.bin" "$BIN/partition_table/partition-table.bin" "$BIN/espruino.bin"; do
  if [ ! -f "$f" ]; then
    echo "Missing $f — build first: make BOARD=ESP32C3_EINK RELEASE=1"
    exit 1
  fi
done

flash_once() {
  local BEFORE="$1"
  echo "--- Trying --before $BEFORE @ ${BAUD} (--no-stub) on $PORT ---"
  python3 "$ESPTOOL" --chip esp32c3 -p "$PORT" -b "$BAUD" --no-stub \
    --before "$BEFORE" --after hard_reset \
    write_flash --flash_mode dio --flash_freq 80m --flash_size 4MB \
    0x0 "$BIN/bootloader/bootloader.bin" \
    0x8000 "$BIN/partition_table/partition-table.bin" \
    0x10000 "$BIN/espruino.bin"
}

echo "Port: $PORT"
echo "Close Serial Monitor / Espruino IDE first."
if [ "$RETRY" = "0" ]; then
  read -r -p "Unplug USB, hold POWER, plug in, release after 2s, then press Enter... "
fi

# ESP32-C3 native USB: usb_reset asks the ROM to stay in download mode
if flash_once usb_reset; then
  echo "Done."
  exit 0
fi

echo "usb_reset failed; trying default_reset (hold POWER when you see Connecting...)..."
if flash_once default_reset; then
  echo "Done."
  exit 0
fi

if [ "$RETRY" = "1" ]; then
  exit 1
fi

echo ""
echo "Both attempts failed. Retry in a loop while you power-cycle:"
echo "  $0 $PORT --retry"
exit 1
