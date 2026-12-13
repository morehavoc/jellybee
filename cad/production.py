"""Build the first three v0.6 plates. Coordinates in mm, Z up."""
import jellybee as J
from build123d import Mesher, Unit, Pos, Rot
from pathlib import Path
def plate(file,rows):
    m=Mesher(unit=Unit.MM)
    boxes=[]
    for name,x,y,rot in rows:
        shape=rot*J.parts[name]
        b=shape.bounding_box()
        w,h=b.size.X,b.size.Y
        s=Pos(x-b.center().X,y-b.center().Y,-b.min.Z)*shape
        assert abs(x)+w/2<150 and abs(y)+h/2<157
        for X,Y,W,H in boxes:
            assert abs(x-X)>(W+w)/2+5 or abs(y-Y)>(H+h)/2+5
        boxes.append((x,y,w,h))
        s.label=name
        m.add_shape(s,part_number=name,linear_deflection=.025,angular_deflection=.15)
    m.write(str(Path(J.OUT)/(file+'.3mf')))
    print(file,boxes,flush=True)
up=Rot(0,0,0)
plate('print-10-black',[('deck',0,30,up),('chute',-44,-104,Rot(90,0,0)*Rot(0,0,-J.p.exit_deg))]+[(f'deck_cap_{i}',15+i*16,-97,Rot(180,0,0)) for i in range(1,4)])
plate('print-11-apricot',[('disc',-32,0,up),('cone',46,0,up)])
plate('print-12-pure-apricot',[('trim_crown',-42,0,up),('trim_dish',82,0,up)]+[(f'gold_cap_{i}',51+i*16,-53,up) for i in range(1,4)])
