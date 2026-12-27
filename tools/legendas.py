"""Rasterize independent alpha masks for SDL (Pillow, DejaVu Serif)."""
from PIL import Image, ImageDraw, ImageFont
from pathlib import Path
import struct

lines = [
    ("Aethor, evar sela.", 42), ("Entidade primordial, permaneça em silêncio.", 52),
    ("Lumea, oren vara.", 42), ("Alma, preserve a memória.", 52),
    ("Ne narei.", 42), ("Não desperte!", 52),
    ("Travessia", 68), ("P   /   Touchpad     ·     Continuar", 38),
    ("Espaço   /   ×     ·     Rever abertura", 38),
    ("L   /   △     ·     Legendas ativadas", 38),
    ("L   /   △     ·     Legendas desativadas", 38),
    ("Segure Espaço ou × para pular", 32),
]
with Path("video/labels.bin").open("wb") as out:
    for text, size in lines:
        face = "DejaVuSerif-Italic.ttf" if size == 42 else "DejaVuSerif.ttf"
        font = ImageFont.truetype(face, size)
        x, y, r, b = font.getbbox(text)
        img = Image.new("L", (r-x, b-y))
        ImageDraw.Draw(img).text((-x, -y), text, 255, font)
        out.write(struct.pack("<HH", *img.size))
        out.write(img.tobytes())
