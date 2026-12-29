#!/bin/sh
# Rebuild the STL files after changing panda_case.scad. Needs OpenSCAD
# (https://openscad.org, free). Run from anywhere: sh case/export.sh
cd "$(dirname "$0")" || exit 1
mkdir -p stl
for p in front back plate; do
  echo "panda_case_${p}_13.stl"
  openscad -q -o "stl/panda_case_${p}_13.stl" -D "PART=\"$p\"" panda_case.scad || exit 1
done
