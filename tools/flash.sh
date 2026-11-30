#!/bin/zsh
# Build and flash the neon firmware, then set its clock over USB serial.
# Usage: tools/flash.sh [sketch dir, default neon]
set -e
cd "${0:A:h}/.."
SKETCH=${1:-neon}
FQBN=esp32:esp32:esp32s3:FlashSize=16M,PSRAM=enabled,PartitionScheme=app3M_fat9M_16MB
PORT=$(ls /dev/cu.usbmodem* 2>/dev/null | head -1)
[[ -z $PORT ]] && { echo "board not found - plug it in"; exit 1; }
arduino-cli compile --fqbn $FQBN $SKETCH | tail -2
arduino-cli upload -p $PORT --fqbn $FQBN $SKETCH | grep -E "Hash of data" | tail -1
"${0:A:h}/settime.py" $PORT
