#!/usr/bin/env bash
# Builds the screen preview: the clip's real drawing code (ui.cpp) plus Adafruit-GFX,
# compiled for a PC against the stand-ins in stubs/. See README.md.
set -e
cd "$(dirname "$0")"
GFX="${GFX_DIR:-$HOME/Arduino/libraries/Adafruit_GFX_Library/src}"
if [ ! -f "$GFX/Adafruit_GFX.cpp" ]; then
  echo "Adafruit-GFX not found. Install it with the Arduino IDE / arduino-cli, or set"
  echo "GFX_DIR to the folder that holds Adafruit_GFX.cpp."
  exit 1
fi
g++ -std=c++17 -O1 -w -DUI_PREVIEW -DARDUINO=10819 \
    -Istubs -I"$GFX" -I../../firmware/bag_clip \
    preview.cpp ../../firmware/bag_clip/ui.cpp "$GFX/Adafruit_GFX.cpp" -o preview
echo "built ./preview — now run:  ./preview | python3 to_png.py out/"
