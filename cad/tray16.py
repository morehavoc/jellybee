from pathlib import Path
exec(Path('jellybee.py').read_text().split('keep("trim_plinth", tray)')[0])
out=Path(sys.argv[1])
assert tray.is_valid and len(tray.solids())==1
pcb=parts['pcb_main']
for b in [tray]+list(import_step(str(out/'jellybee_v0_6.step')).children):
    if b.label in ['pcb_main','trim_plinth']:continue
    for a in ([pcb] if b is tray else [pcb,tray]):
        hit=a&b
        if hit and hit.volume>.001: print('intersection',a is tray,b.label,hit.volume)
export_stl(tray,str(out/'tray16.stl'),tolerance=.025,angular_tolerance=.12)
export_step(Compound(children=[tray,pcb]),str(out/'tray16-fit.step'))
