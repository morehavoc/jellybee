"""v0.6 USB fit prototype. Inner wall y=0, rim z=0. Board slides nose first."""
from build123d import *
from pathlib import Path
out=Path(__file__).resolve().parents[2]/'files/jelly-bean-dispenser/cad/v0.6'
out.mkdir(parents=True,exist_ok=True)
def box(w,y0,y1,z0,z1):
    return Pos(0,y0,z0)*Box(w,y1-y0,z1-z0,align=(Align.CENTER,Align.MIN,Align.MIN))
# 23.02 long PCB against stops, leading edge at +1.70
tray=box(17,-23.32,0,0,5.4)-box(11.9,-25,1,4,6)-box(8,-25,1,2,6)
tray+=box(17,-23.32,-21.32,0,5.4)-box(8,-25,1,2,6)
wall=box(21,0,3,0,13)-box(12.5,-1,4,3.7,10.7)
wall+=box(12.5,2,3,3.7,4.7)
coupon=tray+wall
pcb=box(11.5,-21.32,1.70,4,5.6)+box(9,-6.1,1.2,5.6,8.25)
assert coupon.is_valid and len(coupon.solids())==1 and (coupon & pcb).volume<1e-6
print(coupon.volume,coupon.bounding_box())
coupon.label='USB-C +2 mm'
m=Mesher(unit=Unit.MM)
m.add_shape(coupon)
m.write(str(out/'print-9-usbc-lip.3mf'))
export_stl(coupon,str(out/'usb-coupon-lip.stl'))
