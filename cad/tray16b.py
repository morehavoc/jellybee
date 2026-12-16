"""Split the measured tray at the top of the visible base."""
from pathlib import Path
exec(Path('jellybee.py').read_text().split('keep("trim_plinth", tray)')[0])
out=Path(sys.argv[1])
upper,lower=tray.split(Plane.XY.offset(CR_Z),keep=Keep.BOTH)
upper,lower=[Compound(children=x) if isinstance(x,list) else x for x in (upper,lower)]
print(upper.volume,lower.volume,tray.volume,sp_tip)
assert abs(upper.volume+lower.volume-tray.volume)<.1 and sp_tip>CR_Z
print(sp_tip,upper.volume,lower.volume)
for shape,name in [(upper,'Pure_Apricot'),(lower,'Silk_Gold')]:
    assert shape.is_valid
    export_stl(shape,str(out/(name+'.stl')),tolerance=.025,angular_tolerance=.12)
