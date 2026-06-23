#!/bin/bash
# Retry flash while power-cycling the reader. Run this, then repeat:
#   unplug USB -> hold POWER -> plug USB -> release POWER after 2s
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PORT="${1:-$(ls /dev/tty.usbmodem* 2>/dev/null | head -1)}"
echo "Retrying on $PORT every 5s. Power-cycle the device between attempts."
while true; do
  "$ROOT/scripts/flash_esp32c3_eink.sh" "$PORT" --retry && exit 0
  sleep 5
done
