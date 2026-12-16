"""Continuous Pure trough inside a gold tray. Preserve the measured outlet."""
from pathlib import Path
exec(Path('jellybee.py').read_text().split('keep("trim_plinth", tray)')[0])
out=Path(sys.argv[1])
a,b=SP_IN-.5,SP_OUT+.5
mask=EXIT*side_profile([(a,spout_floor(a)-1.1),(b,spout_floor(b)-1.1),(b,60),(a,60)],p.chute_w/2+1)
liner=tray & mask
gold=tray-mask
assert abs(gold.volume+liner.volume-tray.volume)<.1
assert (gold & liner).volume<.001 if gold & liner else True
for shape,name in [(liner,'Pure_Channel'),(gold,'Gold_Tray')]:
    print(name,shape.volume,shape.bounding_box())
    assert shape.is_valid and len(shape.solids())==1
    export_stl(shape,str(out/(name+'.stl')),tolerance=.025,angular_tolerance=.12)
