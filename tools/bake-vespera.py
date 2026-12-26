"""Pack the six original ink layers as cropped, premultiplied ARGB for Piece."""
import ctypes as c
from pathlib import Path
import struct, sys

sheet = sys.argv[1] if len(sys.argv) > 1 else "vespera"
assert sheet in ("vespera", "hud", "nacar", "guardian")

# Rasterize at 2x to keep thin antennae covered. Native Cairo ARGB32 is premultiplied.
def bind(lib, name, ret, *args):
    f=getattr(lib,name)
    f.restype=ret
    f.argtypes=args
    return f
rsvg=c.CDLL('librsvg-2.so.2')
cairo=c.CDLL('libcairo.so.2')
ptr,num=c.c_void_p,c.c_int
def raster(name,w,h,scale):
    doc=bind(rsvg,'rsvg_handle_new_from_file',ptr,c.c_char_p,ptr)(f'tools/{name}.svg'.encode(),None)
    assert doc
    surface=bind(cairo,'cairo_image_surface_create',ptr,num,num,num)(0,w,h)
    ctx=bind(cairo,'cairo_create',ptr,ptr)(surface)
    bind(cairo,'cairo_scale',None,ptr,c.c_double,c.c_double)(ctx,scale,scale)
    assert bind(rsvg,'rsvg_handle_render_cairo',num,ptr,ptr)(doc,ctx)
    bind(cairo,'cairo_surface_flush',None,ptr)(surface)
    return c.string_at(bind(cairo,'cairo_image_surface_get_data',ptr,ptr)(surface),w*h*4)

boss=sheet=="guardian"
count=12 if boss else 6
pixels=raster(sheet,1920,1280*(count//6),2)
out=bytearray()
for index in range(count):
    x0=index%3*640
    y0=index//3*640
    rows=[]
    for y in range(320):
        line=bytearray()
        start=((y0+y*2)*1920+x0)*4
        for x in range(start,start+2560,8):
            for i in range(x,x+4):
                line.append((pixels[i]+pixels[i+4]+pixels[i+7680]+pixels[i+7684]+2)//4)
        rows.append(line)
    coords=[(x,y) for y,row in enumerate(rows) for x in range(320) if row[x*4+3]]
    xx,yy=zip(*coords)
    l,t,r,b=min(xx)-1,min(yy)-1,max(xx)+2,max(yy)+2
    assert 0<=l<r<=320 and 0<=t<b<=320
    out.extend(struct.pack('<4i',l,t,r-l,b-t))
    for row in rows[t:b]:
        out.extend(row[l*4:r*4])
if boss:
    out.extend(raster("sanctum",1920,1080,1))
    out.extend(raster("regalia",1440,220,1))
Path('assets').mkdir(exist_ok=True)
dest=Path(f'assets/{sheet}.bin')
if not dest.exists() or dest.read_bytes()!=out:
    dest.write_bytes(out)
print(sheet,len(out),'bytes')
