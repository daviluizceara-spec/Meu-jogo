"""Capture a gameplay frame and an overlapping camera survey of each LDtk room."""
from pathlib import Path
import sys
from PIL import Image

out = Path(sys.argv[1])
out.mkdir(exist_ok=True)
stream = sys.stdin.buffer
while header := stream.readline():
    s, w, h, x, y = map(int, header.split())
    key = chr(65 + s)
    view = Image.frombytes("RGB", (1920,1080),stream.read(1920*1080*4),"raw","BGRX")
    if x == -1:
        view.save(out / (key+"-play.jpg"), quality=91)
        full = Image.new("RGB", (round(w*2/3), round(h*2/3)))
        continue
    # Feather only the overlap to account for moving parallax and light buffers.
    mask = Image.new("L", view.size, 255)
    if x:
        mask.paste(Image.linear_gradient("L").rotate(90).resize((480,1080)))
    if y:
        mask.paste(Image.linear_gradient("L").resize((1920,270)))
    full.paste(view, (x*2//3,y*2//3),mask)
    if x+2880>=w and y+1620>=h:
        full.thumbnail((2400,2200),Image.Resampling.LANCZOS)
        full.save(out / (key+"-full.jpg"),quality=89)
