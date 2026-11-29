#!/bin/sh
# Rebuild the four STL files after changing panda_case.scad. Needs OpenSCAD
# (https://openscad.org, free). Run from anywhere: sh case/export.sh
cd "$(dirname "$0")" || exit 1
mkdir -p stl
for d in 0.96 1.3; do
  n=$(echo "$d" | tr -d .)
  for p in front back plate; do
    echo "panda_case_${p}_${n}.stl"
    openscad -q -o "stl/panda_case_${p}_${n}.stl" -D "DISPLAY=\"$d\"" -D "PART=\"$p\"" panda_case.scad || exit 1
  done
done
