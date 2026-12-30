#!/bin/sh
# Host test for the firmware update code (firmware/bag_clip/ota.cpp): it compiles ota.cpp
# with small Arduino stand-ins and drives the phone's protocol through it, including the
# happy path with the real image and the refusals. Needs g++ and python3 only.
# usage: firmware/ota_host_test/run.sh path/to/bag_clip.ino.bin
set -e
here=$(cd "$(dirname "$0")" && pwd)
bin=${1:?usage: run.sh <firmware .bin>}
out=$(mktemp -d)
g++ -std=c++17 -Wall -Wextra -Wno-unused-parameter -I "$here/stubs" -I "$here/../bag_clip" \
  "$here/test_ota.cpp" "$here/../bag_clip/ota.cpp" -o "$out/test_ota"
crc=$(python3 -c 'import sys, zlib; print(zlib.crc32(open(sys.argv[1], "rb").read()))' "$bin")
"$out/test_ota" "$bin" "$crc"
