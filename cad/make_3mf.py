"""Plate-ready 3MF files (one file, several objects, already laid out flat on the bed).
  .venv/bin/python make_3mf.py            -> <out>/print-1-fit-test.3mf (the coupon + 2 sensor spacers)
Opens in Bambu Studio / OrcaSlicer as plain geometry: pick the printer, filament and settings there."""
import os
import jellybee as J
from build123d import Mesher, Pos, Unit

def plate(name, items):
    m = Mesher(unit=Unit.MM)
    for label, shape in items:
        s = shape if hasattr(shape, "wrapped") else shape
        s.label = label
        m.add_shape(s, part_number=label, linear_deflection=0.02, angular_deflection=0.2)
    path = os.path.join(J.OUT, name)
    m.write(path)
    print("wrote", path, os.path.getsize(path) // 1024, "KB", [l for l, _ in items])

def bed(shape, x=0.0, y=0.0, rot=None):
    """lay a part on the bed: optional rotation, then centre it on (x, y) with its lowest point at z = 0"""
    s = rot * shape if rot is not None else shape
    b = s.bounding_box()
    return Pos(x - (b.min.X + b.max.X) / 2, y - (b.min.Y + b.max.Y) / 2, -b.min.Z) * s

from build123d import Rot
E, P_ = J.EXTRA, J.parts
plate("print-2-rod-test-and-saddles.3mf", [("rod_bore_test", bed(E["rod_bore_test"], 0, 0)), ("sensor_saddle_1", bed(E["sensor_saddle"], -8, 22)), ("sensor_saddle_2", bed(E["sensor_saddle"], -8, 42))])
# the mechanism plate (all six parts on one bed) is made by pack_plate.py
# v0.5: only the cone and the crown changed after the first bean test
plate("print-5-cone-and-crown.3mf", [("trim_crown", bed(P_["trim_crown"], -45, 0)), ("cone", bed(P_["cone"], 65, -32)), ("cone_smooth", bed(E["cone_smooth"], 65, 32))])
# v0.5b: chute with the beam holes lowered (2026-12-08)
plate("print-6-chute-low-beam.3mf", [("chute", bed(P_["chute"], 0, 0, rot=Rot(90, 0, 0) * Rot(0, 0, -J.p.exit_deg)))])

# v0.5c: USB-C cradle fit coupon (2026-12-12), cut straight out of the model so it matches the real geometry
from build123d import Box
def cut(shape, cx, cy, cz, sx, sy, sz):
    return shape & Pos(cx, cy, cz) * Box(sx, sy, sz)
cradle_piece = cut(P_["trim_plinth"], 0, 74, 9.5, 30, 40, 19)   # tray floor + PD cradle at the back
wall_piece = cut(P_["shell"], 0, 87, 18, 30, 14, 20)             # shell wall with the USB-C opening
plate("print-7-usbc-cradle-coupon.3mf", [
    ("usbc_cradle_coupon", bed(cradle_piece, -40, 0)),
    ("usbc_wall_coupon", bed(wall_piece, 40, 0))])
