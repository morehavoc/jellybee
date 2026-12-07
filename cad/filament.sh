#!/bin/sh
# Filament per part, from real slices: sh filament.sh <stl_dir>
# Uses PrusaSlicer's command line (generic profile: 0.2 mm layers, 2 walls, 5 top / 4 bottom layers, 15% gyroid, PLA 1.24 g/cm3).
# The H2C's own slice will differ a little; multi-colour purge waste is not included. The chute is sliced on its side.
V="${1:?stl dir}"; T=/tmp/jb-slice; mkdir -p "$T"
PS=/Applications/PrusaSlicer.app/Contents/MacOS/PrusaSlicer
HERE="$(cd "$(dirname "$0")" && pwd)"
"$HERE/.venv/bin/python" - "$T" <<'PY'
import sys, jellybee as J
from build123d import export_stl, Rot, Pos
s = Rot(90, 0, 0) * Rot(0, 0, -J.p.exit_deg) * J.parts["chute"]
export_stl(Pos(0, 0, -s.bounding_box().min.Z) * s, sys.argv[1] + "/chute_side.stl", tolerance=0.05)
PY
sl() { n=$1; f=$2; shift 2; "$PS" --export-gcode --layer-height 0.2 --first-layer-height 0.2 --nozzle-diameter 0.4 --perimeters 2 --top-solid-layers 5 --bottom-solid-layers 4 --fill-density 15% --fill-pattern gyroid --filament-density 1.24 --filament-diameter 1.75 --bed-shape 0x0,330x0,330x320,0x320 --center 165,160 --skirts 0 "$@" -o "$T/$n.gcode" "$f" >"$T/$n.log" 2>&1; echo "$n $(grep -m1 'filament used \[g\]' "$T/$n.gcode" | sed 's/.*= //') g"; }
for n in trim_plinth shell deck disc cone motor_mount trim_dish diffuser_lemniscate sensor_saddle; do sl $n "$V/$n.stl" & done
sl trim_crown "$V/trim_crown.stl" --support-material --support-material-buildplate-only &
sl chute "$T/chute_side.stl" &
for n in bee_body bee_stripes bee_wings; do sl $n "$V/$n.stl" --support-material & done
wait
