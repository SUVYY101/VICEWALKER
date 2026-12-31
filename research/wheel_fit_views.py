"""Geometry-only diagnostic for local model_mesh service-check output.

Usage: python wheel_fit_views.py results before_index after_index output_dir
Does not extract textures or write game archives. Images remain local.
"""
import json
import math
import pathlib
import struct
import sys
import zlib

root, before, after, output = sys.argv[1:]
root, output = pathlib.Path(root), pathlib.Path(output)
output.mkdir(parents=True, exist_ok=True)


def load(index):
    meta = json.loads((root / (index + ".json")).read_text(encoding="utf-8-sig"))
    data = (root / (index + ".bin")).read_bytes()
    offset, parts = 0, []
    for p in meta["parts"]:
        n, t = p["vertices"], p["triangles"]
        pos = struct.unpack_from("<" + "f" * (n * 3), data, offset)
        size = p.get("bytes", n * (24 + (8 if p.get("uv") else 0)) + t * 12)
        idx = struct.unpack_from("<" + "I" * (t * 3), data, offset + size - t * 12)
        if idx and max(idx) >= n:
            raise ValueError("Invalid index or unsupported binary layout")
        parts.append((pos, idx, p.get("wheelComponent", "body")))
        offset += size
    if offset != len(data):
        raise ValueError("Unexpected trailing data")
    return parts


def png(path, w, h, pixels):
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xffffffff)
    rows = b"".join(b"\0" + pixels[y*w*3:(y+1)*w*3] for y in range(h))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w,h,8,2,0,0,0))
                     + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b""))


base, fitted = load(before), load(after)
width, height = 480, 300
# Orthographic camera axes in model coordinates, looking toward the origin.
views = {
    "front": ((1,0,0),(0,0,1),(0,1,0)),
    "side": ((0,1,0),(0,0,1),(1,0,0)),
    "rear": ((-1,0,0),(0,0,1),(0,-1,0)),
    "close": ((0,1,0),(0,0,1),(1,0,0)),
}


def dot(v, a):
    return v[0]*a[0]+v[1]*a[1]+v[2]*a[2]


for name, (right, up, forward) in views.items():
    def project(v):
        return dot(v,right), -dot(v,up), dot(v,forward)
    reference = fitted
    if name == "close":
        tires = [p for p in fitted if p[2] == "tire"]
        if not tires:
            continue
        # Select the tire nearest the side camera.
        tire = max(tires, key=lambda p: max(p[0][0::3]))
        points = [project(tire[0][i:i+3]) for i in range(0,len(tire[0]),3)]
        cx=(min(p[0] for p in points)+max(p[0] for p in points))/2
        cy=(min(p[1] for p in points)+max(p[1] for p in points))/2
        span=max(max(p[0] for p in points)-min(p[0] for p in points),
                 max(p[1] for p in points)-min(p[1] for p in points))*1.6
    else:
        pts=[project(p[i:i+3]) for p,_,_ in reference for i in range(0,len(p),3)]
        lx,hx=min(p[0] for p in pts),max(p[0] for p in pts)
        ly,hy=min(p[1] for p in pts),max(p[1] for p in pts)
        cx,cy=(lx+hx)/2,(ly+hy)/2
        span=max((hx-lx)*height/width,hy-ly)*1.12
    scale=height/span
    for label, parts in (("before",base),("estimated",fitted)):
        pixels=bytearray(bytes((30,35,41))*width*height)
        depth=[-1e30]*(width*height)
        for pos,idx,kind in parts:
            pts=[]
            for i in range(0,len(pos),3):
                x,y,z=project(pos[i:i+3])
                pts.append(((x-cx)*scale+width/2,(y-cy)*scale+height/2,z))
            color={"body":(149,169,187),"rim":(230,180,85),"tire":(88,112,132)}[kind]
            for j in range(0,len(idx),3):
                a,b,c=(pts[idx[j+k]] for k in range(3))
                area=(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
                if abs(area)<1e-8: continue
                x0=max(0,math.floor(min(a[0],b[0],c[0]))); x1=min(width-1,math.ceil(max(a[0],b[0],c[0])))
                y0=max(0,math.floor(min(a[1],b[1],c[1]))); y1=min(height-1,math.ceil(max(a[1],b[1],c[1])))
                shade=.65+.3*abs(area)/(abs(area)+4)
                rgb=bytes(int(v*shade) for v in color)
                for y in range(y0,y1+1):
                    for x in range(x0,x1+1):
                        u=((x+.5-a[0])*(c[1]-a[1])-(y+.5-a[1])*(c[0]-a[0]))/area
                        v=((b[0]-a[0])*(y+.5-a[1])-(b[1]-a[1])*(x+.5-a[0]))/area
                        if u<0 or v<0 or u+v>1: continue
                        z=a[2]+u*(b[2]-a[2])+v*(c[2]-a[2]); n=y*width+x
                        if z>depth[n]:
                            depth[n]=z; pixels[n*3:n*3+3]=rgb
        png(output / (name+"-"+label+".png"),width,height,pixels)
