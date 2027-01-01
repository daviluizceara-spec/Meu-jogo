"""Import the Travessia 1.8 V2 artwork. Run with the supplied ZIP as argv[1]."""
from collections import Counter
import hashlib
import io
import json
from pathlib import Path, PurePosixPath
import re
import struct
import sys
from zipfile import ZipFile
import zlib

from PIL import Image, ImageFilter, ImageOps


root = Path("assets")
ui = Path("ui/v3/lua")
ui.mkdir(exist_ok=True)
(root / "regions").mkdir(exist_ok=True)


def save(path, data):
    path = Path(path)
    if not path.exists() or path.read_bytes() != data:
        path.write_bytes(data)


def encoded(image, mode, **options):
    with io.BytesIO() as output:
        image.save(output, mode, **options)
        return output.getvalue()


def bgra(image):
    red, green, blue, alpha = image.split()
    return Image.merge("RGBA", (blue, green, red, alpha)).tobytes()


def picture(image, pivot=(0, 0), additive=0):
    packed = zlib.compress(bgra(image), 7)
    return struct.pack("<HHffBI", *image.size, *pivot, additive, len(packed)) + packed


def entries(data, schema, header):
    assert data.startswith(header)
    cursor = len(header)
    while cursor < len(data):
        spec = struct.unpack_from(schema, data, cursor)
        start = cursor + struct.calcsize(schema)
        end = start + spec[-1]
        assert end <= len(data)
        yield spec, data[start:end]
        cursor = end


def resized(image, size):
    return image.resize(size, Image.Resampling.LANCZOS)


def fit(image, size):
    image = image.copy()
    image.thumbnail(size, Image.Resampling.LANCZOS)
    return image


with ZipFile(sys.argv[1]) as archive:
    def load(path):
        return json.loads(archive.read(path))

    manifest = load("manifesto_assets.json")
    art = {v["id"]: v for v in manifest["assets"]}
    assert len(art) == len(manifest["assets"]) == 494
    backgrounds = load("manifesto_fundos.json")["backgrounds"]
    assert len(backgrounds) == 8

    def source(row):
        name = PurePosixPath(row["path"])
        assert not name.is_absolute() and ".." not in name.parts
        data = archive.read(str(name))
        assert hashlib.sha256(data).hexdigest() == row["sha256"], name
        with Image.open(io.BytesIO(data)) as file:
            assert list(file.size) == row["size"], name
            image = file.convert("RGBA")
        if "alpha_bounds" in row:
            assert list(image.getbbox()) == row["alpha_bounds"], name
            lo, hi = image.getchannel("A").getextrema()
            assert lo == 0 and hi >= 250, name
            assert all(0 <= a <= b for a, b in zip(row["pivot_px"], image.size)), name
        else:
            assert image.getchannel("A").getextrema() == (255, 255), name
        return image

    used = Counter()

    def crop(key):
        row = art[key]
        image = source(row)
        a, b, c, d = row["alpha_bounds"]
        x, y = row["pivot_px"]
        used[key] += 1
        return image.crop((a, b, c, d)).convert("RGBa"), (x - a, y - b)

    for row in art.values():
        source(row)
    clips = {}
    for file in ("manifesto_animacoes.json", "manifesto_animacoes_personagens.json"):
        clips.update(load(file)["animations"])
    for name, clip in clips.items():
        assert len(clip["frames"]) == len(clip["durations_ms"]) > 0, name
        assert all(f in art for f in clip["frames"]) and min(clip["durations_ms"]) > 0, name

    for bg in backgrounds:
        image = source(bg).convert("RGB")
        # Panoramas retain their content and aspect; the framebuffer samples a
        # 1920 x 1080 window with room for camera parallax.
        if bg["id"].startswith("menu"):
            path = ui / (bg["id"] + ".jpg")
        else:
            path = root / "regions" / ("lua_" + bg["id"] + ".jpg")
            minimum = max(2160 / image.width, 1215 / image.height)
            if minimum > 1:
                image = resized(image, tuple(round(v * minimum) for v in image.size))
        save(path, encoded(image, "JPEG", quality=94, subsampling=0))

    hero = sorted(x for x in art if x.startswith("protagonista."))
    exported = []
    lines = ["#pragma once", "// Generated from the Lua V2 manifests by tools/lua-art.py.",
             "namespace Lua {", "enum Frame {"]
    # One scale derived from idle for the entire body sheet family.
    idle, _ = crop("protagonista.idle_00")
    scale = 296 / idle.height
    for key in hero:
        im, (x, y) = crop(key)
        # Export around the authored anchor. Maintain the packet's relative
        # motion inside poses and use one scale for the full hero family.
        im = resized(im, (round(im.width * scale), round(im.height * scale)))
        exported.append(picture(im, (x * scale, y * scale)))
        lines.append("    " + key.replace("protagonista.", "Hero_") + ",")

    ambient = ("cascata", "onda", "respingo", "folhas", "lume", "poeira", "tecido.vento",
               "casquilho.caminhar", "lagartixa.caminhar", "mariposa.voo",
               "samambaia.vento", "grama.vento", "flor.vento")
    scene = Path("lua_art.h").read_text()
    scene_keys = {key for key in art if re.search(r"\b" + key.replace(".", "_") + r"\b", scene)}
    for clip in ambient:
        scene_keys.update(clips[clip]["frames"])
    for key in sorted(scene_keys):
        im, (x, y) = crop(key)
        cropped = fit(im, (448, 448))
        exported.append(picture(cropped, (x * cropped.width / im.width, y * cropped.height / im.height)))
        lines.append("    " + key.replace(".", "_") + ",")

    # Build repeatable swatches from the inside of hand-painted ground. The
    # reflected edges meet exactly and never reset at LDtk block boundaries.
    materials = (
        ("arquitetura.parede_vertical", "arquitetura", (28,30,43)),
        ("terreno_xisto.parede_vertical", "terreno_xisto", (25,24,39)),
        ("terreno_jardim.tronco", "terreno_jardim", (33,35,27)),
        ("terreno_ruinas.pilar", "terreno_ruinas", (34,28,33)),
        ("terreno_santuario.parede_direita", "terreno_santuario", (41,27,38)),
    )
    for name, family, shadow in materials:
        im, _ = crop(name)
        w, h = im.size
        swatch = im.crop((w * 3 // 10, h // 4, w * 7 // 10, h * 4 // 5))
        base = Image.new("RGB", swatch.size, shadow)
        rgba = swatch.convert("RGBA")
        base.paste(rgba, mask=rgba.getchannel("A"))
        base = resized(base, (180, 134)).filter(ImageFilter.GaussianBlur(1.2))
        base = Image.blend(Image.new("RGB", base.size, shadow), base, .28)
        tile = Image.new("RGB", (360,268))
        tile.paste(base, (0, 0))
        tile.paste(ImageOps.mirror(base), (180, 0))
        tile.paste(ImageOps.flip(base), (0, 134))
        tile.paste(ImageOps.flip(ImageOps.mirror(base)), (180, 134))
        exported.append(picture(tile.convert("RGBa")))
        lines.append("    material_" + family + ",")
    lines.extend(("    Count", "};", "struct Clip { const Frame *frames; const unsigned short *ends; int count, span; };"))
    for key in (*ambient, "player.idle"):
        clip = clips[key]
        label = key.replace(".", "_")
        names = [f.replace("protagonista.", "Hero_").replace(".", "_") for f in clip["frames"]]
        total = 0
        ends = []
        for duration in clip["durations_ms"]:
            total += duration
            ends.append(str(total))
        lines.extend((f"constexpr Frame {label}Frames[] = {{{', '.join(names)}}};",
                      f"constexpr unsigned short {label}Ends[] = {{{', '.join(ends)}}};",
                      f"constexpr Clip {label} = {{{label}Frames,{label}Ends,{len(names)},{total}}};"))
    lines += ["}", ""]
    save("lua_data.h", "\n".join(lines).encode())
    save(root / "lua-art.bin", struct.pack("<4sI", b"LUA2", len(exported)) + b"".join(exported))

    def replacement(spec, key, largest=512, scale=1, ground=False):
        w, h, x, y, additive, _ = spec
        im, (px, py) = crop(key)
        ratio = min(h / im.height * scale, largest / max(im.size))
        # Effects use the old event's normalized pivot. Bodies keep the
        # horizontal anchor and put the sole on the established ground line.
        pivot = ((px * ratio, im.height * ratio + y - h) if ground else
                 (x * im.width * ratio / w, y * im.height * ratio / h))
        im = resized(im, tuple(max(1, round(n * ratio)) for n in im.size))
        return picture(im, pivot, additive)

    # Match the original Fauna slot order; attack timing stays in fauna_data.h.
    fauna_keys = [
        "idle_00 idle_01 idle_02 alert_00 walk_00 walk_01 walk_02 walk_03 windup_00 windup_01 attack_00 recovery_00 hurt_00 hurt_01 defeat_00 defeat_01",
        "idle_00 idle_01 alert_00 ready_00 run_00 run_01 run_02 run_03 windup_00 launch_00 lunge_00 land_00 hurt_00 hurt_01 defeat_00 defeat_01",
        "idle_00 idle_01 idle_02 alert_00 walk_00 walk_01 walk_02 walk_03 windup_00 windup_01 shoot_00 recoil_00 hurt_00 hurt_01 defeat_00 defeat_01",
    ]
    fauna = [species + "." + frame for species, sequence in zip(("casco", "saltador", "esporideo"), fauna_keys)
             for frame in sequence.split()]
    fauna += ["boss_vfx.projectile_seed", "vfx.dash_distortion", "vfx.impact_burst", "vfx.parry_ring"]
    pattern = "<HHffBI"

    def bank(original, name, replacements, maximum, ground=0):
        src = (root / original).read_bytes()
        count, = struct.unpack_from("<I", src, 4)
        rows = list(entries(src, pattern, src[:8]))
        assert len(rows) == len(replacements) == count
        out = bytearray(src[:8])
        for i, ((spec, data), key) in enumerate(zip(rows, replacements)):
            if key:
                out += replacement(spec, key, maximum, ground=i < ground)
            else:
                out += struct.pack(pattern, *spec) + data
        save(root / name, out)

    bank("fauna-art.bin", "lua-fauna.bin", fauna, 512, 48)
    guardian = sorted((int(i), k) for k, i in re.findall(r"img_(fase[12]_\w+)=(\d+)", Path("forgotten_data.h").read_text()))
    assert len(guardian) == 48
    keys = [f"guardiao_{k[:5]}.{k[6:]}" for _, k in guardian]
    keys += [None] * 11 + [
        "boss_vfx.arc_slash", "boss_vfx.gravel_impact", "boss_vfx.shatter",
        "boss_vfx.roots_rise", "boss_vfx.projectile_magic", "vfx.dash_distortion",
        "boss_vfx.roots_sweep", "items.cristal",
    ]
    old = (root / "forgotten-art.bin").read_bytes()
    hdr = old[:8]
    out = bytearray(hdr)
    for i, ((spec, data), key) in enumerate(zip(entries(old, pattern, hdr), keys)):
        if i == 48:  # Distant plane only; collision-aligned arena layers stay registered.
            bg = next(b for b in backgrounds if b["id"] == "guardiao_distante")
            out += picture(resized(source(bg).convert("RGBa"), spec[:2]))
        elif i in range(51, 59):  # Four painted water frames and existing subframe interpolation.
            im, _ = crop(f"agua.cascata_{(i - 51) // 2:02}")
            out += picture(im)
        elif key:
            out += replacement(spec, key, largest=768 if i < 48 else 512, ground=i < 48)
        else:
            out += struct.pack(pattern, *spec) + data
    save(root / "lua-guardian.bin", out)

    effects = {
        "slash_medium": "slash_light", "slash_crescent": "slash_up", "slash_alt": "slash_down",
        "hit_spark_down": "hit_spark", "dust_small": "dust_cloud", "dust_medium": "dust_cloud",
        "dust_wide": "dust_cloud", "perfect_ring_alt": "parry_ring", "charge_aura_alt": "aura_charge",
        "lume_special_alt": "magic_burst", "lume_spark": "hit_spark",
    }
    enum = re.search(r"enum class Sprite[^\{]*\{([^}]+)\}", Path("combat_fx_data.h").read_text())[1]
    sprites = [name.strip() for name in enum.split(",")][:-1]
    bank("combat-vfx.bin", "lua-combat.bin",
         [key if key in art else None for n in sprites for key in ["vfx." + effects.get(n, n)]], 256)

    kinds = ["urna", "caixa", "rocha", "calcario", "xisto", "raizes", "grama", "samambaia", "flor"]
    chips = ["ceramica", "madeira", "rocha", "", "", "", "folha", "folha", "petala"]
    interactive = []
    config = json.loads(Path("arte/interativos/manifesto.json").read_text())
    for name, material, entity in zip(kinds, chips, config["entities"]):
        if name in kinds[-3:]:
            interactive += ["vegetacao." + name + "_" + pose for pose in ("00", "dir", "cortada")]
        else:
            group = "travas" if name in ("xisto", "raizes") else "segredos" if name == "calcario" else "quebraveis"
            endings = ("intactas", "rachadas", "quebradas") if name == "raizes" else (
                ("intacta", "rachada", "quebrada") if name not in ("calcario", "xisto") else ("intacto", "rachado", "quebrado"))
            interactive += [group + "." + name + "_" + e for e in endings]
        interactive += [f"fragmentos.{material}_{i + 1:02}" for i in range(len(entity["fragment_pool"]))]
    interactive += ["fragmentos.calcario_01", "fragmentos.calcario_02", "fragmentos.calcario_03"]
    original = (root / "interativos.bin").read_bytes()
    out = bytearray(b"INT8")
    rows = list(entries(original, "<7i", b"INT8"))
    assert len(rows) == len(interactive)
    for key, (spec, _) in zip(interactive, rows):
        im, _ = crop(key)
        if key.startswith(("vegetacao.", "travas.xisto")):
            im = ImageOps.mirror(im) if key.endswith("_dir") else im
        pixels = bgra(resized(im, spec[:2]))
        packed = zlib.compress(pixels, 7)
        # Original source rectangles and pivots are consumed by simulation.
        out += struct.pack("<7i", *spec[:6], len(packed)) + packed
    save(root / "lua-interactive.bin", out)

    npc = json.loads(Path("npc/manifesto.json").read_text())
    save_path = root / "lua-npc.bin"
    out = bytearray(b"NPC2")
    rows = list(entries((root / "npc.bin").read_bytes(), "<II", b"NPC2"))
    for person, (spec, old) in zip(npc["npcs"], rows):
        total = spec[0]
        size = round(((total // 4 - 218 * 218 * 3) / 6) ** .5)
        raw = zlib.decompress(old)
        frames = []
        bodybox = [crop(f"npc_full.{person['id']}_{j:02}") for j in range(4)]
        ratio = size * .86 / max(im.height for im, _ in bodybox)
        for j in (0, 1, 2, 3, 2, 1):
            im, (px, _) = bodybox[j]
            im = resized(im, [round(x * ratio) for x in im.size])
            canvas = Image.new("RGBa", (size,size))
            canvas.paste(im, (round(size / 2 - px * ratio), round(size * 430 / 448) - im.height))
            frames.append(bgra(canvas))
        for face in ("neutral", "attentive", "solemn"):
            im, _ = crop(f"npc_portraits.{person['id']}_{face}")
            frames.append(bgra(resized(im, (218,218))))
        assert len(raw) == total == sum(map(len,frames))
        packed = zlib.compress(b"".join(frames), 7)
        out += struct.pack("<II", total, len(packed)) + packed
    spec, _ = rows[-1]
    icon_keys = ["items.talisma", "items.livro_registros", "items.reliquia_folha", "items.mapa_correntes",
                 "items.registro_perdido", "items.semente_antiga", "items.marca_corrente", "items.livro_registros"]
    new = []
    for key in icon_keys:
        im, _ = crop(key)
        im = fit(im, (85,85))
        canvas = Image.new("RGBa", (88,88))
        canvas.paste(im, ((88-im.width)//2,(88-im.height)//2))
        new.append(bgra(canvas))
    assert sum(map(len, new)) == spec[0]
    icons = zlib.compress(b"".join(new), 7)
    out += struct.pack("<II", spec[0], len(icons)) + icons
    save(save_path, out)

    style = {
        "pena_cheia":"ui.vida_cheia", "pena_vazia":"ui.vida_vazia",
        "lume_cheio":"ui.lumen_cheio", "lume_vazio":"ui.lumen_vazio",
        "marcador_viajante":"ui.mapa_marcador", "pergaminho":"recompensas.pergaminho",
        "chave":"ui.chave", "banco":"ui.checkpoint_marcador", "porta":"ui.porta_marcador",
        "espada":"items.espada", "anel":"items.anel", "investida":"vfx.dash_distortion",
        "flor":"ui_orn.flor_ornamento", "cristal":"items.cristal", "reliquia_folha":"items.reliquia_folha",
    }
    for name in ("crista", "ponta_foco", "medalhao", "divisor_superior", "canto", "terminal", "linha_foco",
                 "divisor_inferior", "moldura_barra"):
        style[name] = "ui_orn." + name
    for name, key in style.items():
        im, _ = crop(key)
        save(ui / (name + ".png"), encoded(im.convert("RGBA"), "PNG", optimize=True))
    print(f"{len(art)} sprites + {len(backgrounds)} backgrounds validated, {len(clips)} clips; {len(used)} unique sprite sources exported")
