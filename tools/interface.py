"""Validate V3 source art and build cached SDL framebuffer resources."""
import hashlib
import io
import json
import struct
import sys
from pathlib import Path
from PIL import Image

root = Path.cwd()
src = root / "ui/v3"
console = "--console" in sys.argv
target = root / ("assets/interface-ps4.bin" if console else "assets/interface.bin")
meta = json.loads((src / "manifesto.json").read_text())
layout = json.loads((src / "integracao/layout.json").read_text())
assert meta["schema_version"] == layout["schema_version"] == 3
assert meta["logical_size"] == layout["logical_resolution"] == [1920, 1080]
assets = {item["id"]: item for item in meta["assets"]}
fonts = json.loads((src / "fontes/manifesto_fontes.json").read_text())
for item in [*assets.values(), *fonts]:
    p = src / item.get("file", item.get("arquivo"))
    if hashlib.sha256(p.read_bytes()).hexdigest() != item["sha256"]:
        raise ValueError(f"Hash divergente: {p}")
    if "size_px" in item:
        with Image.open(p) as image:
            if list(image.size) != item["size_px"]:
                raise ValueError(f"Dimensões divergentes: {p}")

s = layout["screens"]
spec = {
    "wordmark": s["title"]["wordmark_rect"], "titleCrest": [600,112,262],
    "titleRule": [*s["title"]["divider_center"],s["title"]["divider_width"]],
    "titleRows": [s["title"]["menu_center_x"],s["title"]["first_item_top"],s["title"]["row_step"]],
    "health": [*s["hud"]["health"]["first_top_left"],*s["hud"]["health"]["size_box"],s["hud"]["health"]["step"]],
    "lume": [*s["hud"]["lume"]["first_top_left"],*s["hud"]["lume"]["size_box"],s["hud"]["lume"]["step"],s["hud"]["lume"]["pair_gap"]],
    "medal": s["hud"]["medallion_box"], "portrait": s["hud"]["portrait_box"],
    "rail": s["boss"]["outer_rail"], "bossFill": s["boss"]["fill_rect"],
    "bossLeft": s["boss"]["terminal_left_box"], "bossRight": s["boss"]["terminal_right_box"],
    "pauseRows": [s["pause"]["menu_center_x"],s["pause"]["first_item_top"],s["pause"]["row_step"]],
    "atlas": s["map"]["map_viewport"],"legend": s["map"]["legend_origin"],
    "inventory": s["inventory"]["outer_corner_bounds"],"items": s["inventory"]["grid_origin"],
    "abilityGraph": s["abilities"]["graph_viewport"], "dialog": s["dialogue"]["panel_rect"],
    "defeat": s["defeat"]["heading_center"], "victory": s["victory"]["heading_center"],
    "notification": s["notification"]["title_center"], "safe": layout["safe_area"],
}
header = "#pragma once\n// Generated from V3 layout.json by tools/interface.py.\nnamespace UiV3 {\n"
for name, values in spec.items():
    header += f"constexpr int {name}[] = {{" + ", ".join(map(str, values)) + "};\n"
header += "}\n"
layout_header = src / "integracao/layout.h"
if not layout_header.exists() or layout_header.read_text() != header:
    layout_header.write_text(header)

# Each drawing is cached at its logical size, including separate empty states.
sprites = [
    ("pena_cheia",45,72), ("lume_cheio",30,40), ("crista",262,71),
    ("ponta_foco",42,27), ("medalhao",78,74), ("marcador_viajante",32,33),
    ("pergaminho",55,64), ("chave",28,51), ("divisor_superior",600,142),
    ("canto",95,71), ("terminal",155,52), ("linha_foco",455,62),
    ("retrato",96,105), ("divisor_inferior",440,67), ("logotipo",820,150),
    ("medalhao",150,150), ("retrato",104,105), ("pena_vazia",45,72), ("lume_vazio",30,40),
    ("moldura_barra",1070,27), ("banco",32,33), ("porta",32,33), ("espada",98,140),
    ("anel",110,110), ("investida",155,108), ("flor",109,107), ("cristal",102,130),
    ("reliquia_folha",116,132),
]
assert set(i[0] for i in sprites) | {"titulo", "menus"} == set(assets)
revised = src / "lua"
def drawing(name):
    extension = ".jpg" if name in ("titulo", "menus") else ".png"
    override = revised / ({"titulo": "menu_titulo", "menus": "menu_secundario"}.get(name,name) + extension)
    return override if override.is_file() else src / assets[name]["file"]

journal_inputs = [Path(__file__), src / "manifesto.json", src / "integracao/layout.json",
                  src / "fontes/manifesto_fontes.json"]
journal_inputs.extend(drawing(name) for name in assets)
journal_inputs.extend(src / item["arquivo"] for item in fonts)
if target.exists() and target.stat().st_mtime > max(p.stat().st_mtime for p in journal_inputs):
    raise SystemExit
tmp = target.resolve().with_suffix(".tmp")
with tmp.open("wb") as out:
    out.write(b"TUI3")
    for name, w, h in sprites:
        with Image.open(drawing(name)) as original:
            image = original.convert("RGBa")
            # The boss rail is rebuilt from the approved painted ends. Its long
            # center repeats only a narrow slice of the horizontal stroke.
            if name == "moldura_barra":
                image = image.resize((495, 27), Image.Resampling.LANCZOS)
                rail = Image.new("RGBa", (w, h))
                rail.paste(image.crop((104, 0, 105, h)).resize((w-180,h)), (90,0))
                rail.paste(image.crop((0,0,90,h)),(0,0))
                rail.paste(image.crop((405,0,495,h)),(w-90,0))
                image = rail
            else:
                image.thumbnail((w,h),Image.Resampling.LANCZOS)
            red, green, blue, alpha = image.split()
            out.write(struct.pack("<II", *image.size))
            out.write(Image.merge("RGBA", (blue, green, red, alpha)).tobytes())
    for name in ("titulo", "menus"):
        jpeg = io.BytesIO()
        with Image.open(drawing(name)) as image:
            bg=image.convert("RGB")
            bg=bg.resize((960,540) if console else (1920,1080),Image.Resampling.LANCZOS)
            bg.save(jpeg, "JPEG", quality=92, subsampling=0)
        out.write(struct.pack("<I",jpeg.tell()) + jpeg.getvalue())
    face = {entry["id"]:entry["arquivo"] for entry in fonts}
    for name in ("titulo","cabecalho","menu","dialogo","pequeno","rotulo"):
        out.write((src / face[name]).read_bytes())
tmp.replace(target.resolve())
print(f"{len(assets)} assets válidos, 6 fontes TRF1, {target.stat().st_size} bytes")
