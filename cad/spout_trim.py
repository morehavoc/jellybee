"""Gold shell-mounted arch and side cheeks. Local X outwards, Z upwards."""
from build123d import *
from pathlib import Path
out=Path(__file__).resolve().parents[2]/'files/jelly-bean-dispenser/cad/v0.6'
# Opening is 23 wide, spout outer width 26. Leave 0.5 on each side.
def block(x,y,z,l,w,h):
    return Pos(x,y,z)*Box(l,w,h,align=(Align.MIN,Align.MIN,Align.MIN))
arch=block(90,-17,13,2,34,46.5)-block(89,-13.5,12,5,27,44.5)
# taper the side cheeks to echo the slope and stay above the dish
profile=Plane.XZ*Polygon((91,14),(97,14),(104.5,21.5),(104.5,30),(91,39.45),align=None)
cheek=extrude(profile,amount=1.8,both=False)
y=cheek.bounding_box().min.Y
for a in (13.5,-15.3):
    arch+=Pos(0,a-y,0)*cheek
arch=fillet([e for e in arch.edges().filter_by(Axis.X) if e.center().Z>59],2.5)
assert arch.is_valid and len(arch.solids())==1
trim=Rot(0,0,-30)*arch
export_stl(trim,str(out/'gold_spout_trim.stl'))
p=import_step(str(out/'jellybee_v0_6.step'))
for a in p.children:
    if a.label in ('shell','trim_plinth','trim_dish','chute'):
        hit=a&trim
        print(a.label,trim.distance_to(a),hit.volume if hit else 0)
        assert not hit or hit.volume<.0001
bed=Pos(36,0,-90)*Rot(0,-90,0)*arch
print(bed.bounding_box())
bed.label='GOLD spout surround - flat back down'
m=Mesher(unit=Unit.MM)
m.add_shape(bed)
m.write(str(out/'spout-only.3mf'))
# Preserve the print 15 rim exactly, including its face-down transform.
import zipfile,xml.etree.ElementTree as ET
path='3D/3dmodel.model'
ET.register_namespace('','http://schemas.microsoft.com/3dmanufacturing/core/2015/02')
with zipfile.ZipFile(out/'print-15-gold-rim.3mf') as src,zipfile.ZipFile(out/'spout-only.3mf') as add,zipfile.ZipFile(out/'print-15b-gold-set.3mf','w',zipfile.ZIP_DEFLATED) as dst:
    root=ET.fromstring(src.read(path))
    more=ET.fromstring(add.read(path))
    obj=more.find('.//{*}object')
    obj.set('id','99')
    root.find('{*}resources').append(obj)
    item=more.find('.//{*}item')
    item.set('objectid','99')
    root.find('{*}build').append(item)
    for n in src.namelist():
        dst.writestr(n,ET.tostring(root,encoding='utf-8',xml_declaration=True) if n==path else src.read(n))
