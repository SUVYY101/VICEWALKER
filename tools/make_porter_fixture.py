"""Generate original, deliberately simple vehicle geometry for Porter tests."""
import argparse
import math
from pathlib import Path


def make_vehicle(path, kind):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    obj = ["mtllib " + path.with_suffix(".mtl").name]
    count = 0

    def mesh(name, material, vertices, faces):
        nonlocal count
        obj.extend(["o " + name, "usemtl " + material])
        obj.extend("v %g %g %g" % v for v in vertices)
        obj.extend("f " + " ".join(str(count + i + 1) for i in face) for face in faces)
        count += len(vertices)

    def box(name, mat, lo, hi):
        x,y,z=lo; X,Y,Z=hi
        mesh(name,mat,[(x,y,z),(X,y,z),(X,Y,z),(x,Y,z),(x,y,Z),(X,y,Z),(X,Y,Z),(x,Y,Z)],
             [(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)])

    length, width, roof = {"sports":(2.1,.91,1.31),"sedan":(2.35,.94,1.55),
                           "suv":(2.45,1.02,1.86),"pickup":(2.8,1.03,1.82),
                           "motorcycle":(1.15,.34,1.12)}[kind]
    w=width; l=length
    # Cross sections create a deliberately original faceted body.
    verts=[]
    for x,scale,top in [(-l,.76,.64),(-l*.76,1,.86),(0,1,.91),(l*.72,1,.81),(l,.78,.58)]:
        y=w*scale
        verts.extend([(x,-y*.82,.35),(x,-y,top-.12),(x,-y*.88,top),
                      (x,y*.88,top),(x,y,top-.12),(x,y*.82,.35)])
    faces=[tuple(range(5,-1,-1)),tuple(range(24,30))]
    for s in range(4):
        for j in range(6):
            faces.append((s*6+j,s*6+(j+1)%6,(s+1)*6+(j+1)%6,(s+1)*6+j))
    mesh("Chassis","Paint",verts,faces)
    if kind!="motorcycle":
        verts=[(-l*.58,-w*.82,.86),(-l*.58,w*.82,.86),(l*.46,w*.82,.86),(l*.46,-w*.82,.86),
               (-l*.32,-w*.68,roof),(-l*.32,w*.68,roof),(l*.14,w*.68,roof),(l*.14,-w*.68,roof)]
        mesh("Cabin","Glass",verts,[(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)])
        mesh("Roof","Paint",verts,[(4,5,6,7)])
    positions=[(-l*.64,-w),(-l*.64,w),(l*.64,-w),(l*.64,w)] if kind!="motorcycle" else [(-l*.72,0),(l*.72,0)]
    for i,(x,y) in enumerate(positions):
        r=.35 if kind!="motorcycle" else .33
        z=.37; half=.13 if kind!="motorcycle" else .07
        v=[(x+r*math.cos(t*math.tau/24),y+d,z+r*math.sin(t*math.tau/24))
           for d in (-half,half) for t in range(24)]
        f=[tuple(range(23,-1,-1)),tuple(range(24,48))]
        f.extend((t,(t+1)%24,(t+1)%24+24,t+24) for t in range(24))
        wheel_names=("Rear left wheel","Rear right wheel","Front left wheel","Front right wheel")
        mesh(wheel_names[i] if kind!="motorcycle" else ("Rear wheel" if i==0 else "Front wheel"),"Rubber",v,f)
        r2=r*.57
        for side in (-1,1):
            yy=y+side*(half+.001)
            v=[(x+r2*math.cos(t*math.tau/24),yy,z+r2*math.sin(t*math.tau/24)) for t in range(24)]
            mesh("Wheel hub","Chrome",v,[tuple(range(24))])
    if kind!="motorcycle":
        for side in (-1,1):
            y=side*(w+.002)
            mesh("Livery stripe","Livery",[(-l*.45,y,.69),(l*.4,y,.69),(l*.4,y,.75),(-l*.45,y,.75)],[(0,1,2,3)])
    for side in (-1,1):
        box("Lamp","Lamp",(l-.04,side*w*.52-.12,.57),(l+.015,side*w*.52+.12,.69))
    path.write_text("\n".join(obj)+"\n",encoding="utf-8")
    path.with_suffix(".mtl").write_text(
        "newmtl Paint\nKd 0.08 0.42 0.65\nnewmtl Glass\nKd 0.12 0.22 0.3\n"
        "newmtl Rubber\nKd 0.055 0.06 0.07\nnewmtl Chrome\nKd 0.55 0.6 0.65\n"
        "newmtl Livery\nKd 0.95 0.58 0.08\n"
        "newmtl Lamp\nKd 0.95 0.85 0.6\n",encoding="utf-8")


if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("output")
    parser.add_argument("--kind",choices=["sports","sedan","suv","pickup","motorcycle"],default="sports")
    args=parser.parse_args()
    make_vehicle(args.output,args.kind)
