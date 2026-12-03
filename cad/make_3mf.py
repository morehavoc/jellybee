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

c, sp = J.EXTRA["test_coupon"], J.EXTRA["sensor_spacer"]
plate("print-1-fit-test.3mf", [("test_coupon", Pos(-37, 0, 0) * c), ("sensor_spacer_1", Pos(-10, 28, 0) * sp), ("sensor_spacer_2", Pos(10, 28, 0) * sp)])
