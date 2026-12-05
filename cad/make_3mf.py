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
# mechanism, two plates (each inside 300 x 280)
plate("print-3-mechanism-A-crown-cone-hanger-chute.3mf", [
    ("trim_crown", bed(P_["trim_crown"], -70, 0)), ("motor_mount", bed(P_["motor_mount"], 78, 0)),
    ("cone", bed(P_["cone"], -70, 122)), ("chute", bed(P_["chute"], 60, 112, rot=Rot(90, 0, 0) * Rot(0, 0, -J.p.exit_deg)))])
plate("print-4-mechanism-B-deck-disc.3mf", [("deck", bed(P_["deck"], 0, 0)), ("disc", bed(P_["disc"], 0, 140))])
# everything for the mechanism test in ONE file (his ask 2026-12-04). It is still two bed-loads: the deck (200 x 173) and the
# crown (150) do not fit one bed together. The second group sits 340 mm to the right; the slicer's auto-arrange puts it on plate 2.
plate("print-mechanism-all-in-one.3mf", [
    ("trim_crown", bed(P_["trim_crown"], -70, 0)), ("motor_mount", bed(P_["motor_mount"], 78, 0)),
    ("cone", bed(P_["cone"], -70, 122)), ("chute", bed(P_["chute"], 60, 112, rot=Rot(90, 0, 0) * Rot(0, 0, -J.p.exit_deg))),
    ("deck", bed(P_["deck"], 340, 0)), ("disc", bed(P_["disc"], 340, 140))])
