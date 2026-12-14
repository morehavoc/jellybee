"""Removable hex edging and alternate bee, in assembled coordinates."""
from build123d import *
from pathlib import Path
o=Path(__file__).resolve().parents[2]/'files/jelly-bean-dispenser/cad/v0.6'
def hexagon(r,z,h):
    return Pos(0,0,z)*extrude(RegularPolygon(r,6,major_radius=False),h)
def disk(r,z,h):
    return Pos(0,0,z+h/2)*Cylinder(r,h)
rim=hexagon(92.1,89,7.6)-hexagon(90.5,88,7)
rim-=hexagon(78,94,4)&disk(79.6,94,4)
rim=fillet(rim.edges().filter_by(Axis.Z).filter_by(lambda e:e.length>7),2)
rim=chamfer(rim.faces().sort_by(Axis.Z)[-1].edges(),.35)
rim.label='Lift-off gold trim'
assert rim.is_valid and len(rim.solids())==1
export_stl(rim,str(o/'gold_rim.stl'))
m=Mesher(unit=Unit.MM)
m.add_shape(Pos(0,0,96.6)*Rot(180,0,0)*rim)
m.write(str(o/'print-15-gold-rim.3mf'))
def ball(x,y,z,a,b=None,c=None):
    return Pos(x,y,z)*scale(Sphere(1),(a,b or a,c or a))
def stick(a,b,r):
    v=Vector(b)-Vector(a)
    return Plane(origin=a,z_dir=v)*Cylinder(r,v.length,align=(Align.CENTER,Align.CENTER,Align.MIN))
abd=ball(3,0,8,12,9,9)&Pos(0,0,12)*Box(60,60,24)
head=ball(-10,0,9,8.7,9.6,9.1)
bands=abd & (Pos(2,0,8)*Box(3,24,24)+Pos(9,0,8)*Box(3.3,24,24))
yellow=(abd-bands)+head
black=bands-head
white=Part()
for s in (-1,1):
    eye=ball(-17.35,s*4.1,10,1.55,1.95,2.55)
    glint=ball(-18.57,s*4.32,10.95,.72)
    black+=eye-glint
    white+=glint
    stem=stick((-11,s*3.6,16),(-12,s*6.4,21),.95)+ball(-12,s*6.4,21,1.65)
    black+=stem
    wing=Pos(4,s*7.6,18)*Rot(s*32,-16,s*30)*scale(Sphere(1),(8.2,4.35,1.7))
    white+=wing
# curved smile along face
pts=[(-18.25+.08*i*i,i,6.45+.16*i*i) for i in range(-2,3)]
smile=ball(*pts[0],.53)
for a,b in zip(pts,pts[1:]):smile+=stick(a,b,.53)+ball(*b,.53)
black+=smile
yellow=yellow-black-white-disk(.975,-1,7.4)
black=black-white-disk(.975,-1,7.4)
parts=[]
for n,shape,col in [('bee_body',yellow,'yellow'),('bee_stripes',black,'black'),('bee_wings',white,'white')]:
    print(n,shape.is_valid,len(shape.solids()),flush=True)
    p=Pos(0,0,289)*shape
    p.color=Color(col);p.label=n
    export_stl(p,str(o/(n+'_v2.stl')),tolerance=.012,angular_tolerance=.14)
    parts.append(p)
export_step(Compound(children=parts),str(o/"bee-v2.step"))
