"""Inventário e importação offline dos PNGs das Ruínas. Não escreve no LDtk."""

import argparse
import csv
import hashlib
import io
import itertools
import json
import math
import os
import re
import sys
import tempfile
import zlib
from fractions import Fraction
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DOC = ROOT / "docs/10.6"
MAP = ROOT / "ldtk/Ruinas-do-Silencio.ldtk"
APPROVED = "a289f08ec3604ae0e438c8d414b7e5e4b8e114f16f1a927dae3ef2c91b6a6610"
NAMES = dict(
    zip(
        "ABCDEFGHIJ",
        [
            "Nascente",
            "Átrio",
            "Ponte",
            "Abismo",
            "Arquivo",
            "Canal",
            "Jardim",
            "Coro",
            "Vigília",
            "Santuário",
        ],
    )
)
GROUPS = {
    "plataformas": "Plataformas",
    "paredes": "Paredes",
    "arquitetura": "Arquitetura",
    "parallax": "Fundos parallax",
    "decoracoes": "Decorações",
    "interativos": "Objetos interativos",
}
LAYERS = {
    0: "Distante",
    10: "Intermediário",
    20: "Marco",
    21: "Estrutura",
    24: "Movimento local",
    25: "Passagem",
    30: "Massa",
    32: "Face",
    34: "Detalhe",
    40: "Contato",
    41: "Ponta",
    45: "Luz",
    50: "Interação",
    52: "Evento",
    70: "Primeiro plano",
}
MODES = {"L8": "L", "RGBA8": "RGBA", "RGB8": "RGB"}
HERO = 304
TILE, PAD = 256, 4
SPECIAL = {"Reserva", "Inicio", "Chegada", "Nacar", "Vespera", "Guardiao"}
OFFSET = {"Ressonador": -325, "Vidro": -134}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def json_bytes(value):
    return (json.dumps(value, ensure_ascii=False, sort_keys=True, indent=2) + "\n").encode()


def read_map(path=MAP):
    data = path.read_bytes().replace(b"\r\n", b"\n")
    require(digest(data) == APPROVED, "LDtk diferente do aprovado. Revise as medidas antes de importar.")
    project = json.loads(data)
    rooms = {}
    for level in project["levels"]:
        tag = level["identifier"][0]
        layers = {a["__identifier"]: a for a in level["layerInstances"]}
        col = layers["Collision"]
        w, h = col["__cWid"], col["__cHei"]
        grid = col["intGridCsv"]
        runs = []
        for y in range(h):
            start = 0
            for value, cells in itertools.groupby(grid[y * w : (y + 1) * w]):
                length = len(list(cells))
                if value == 2:
                    runs.append([start * 16, y * 16, length * 16])
                start += length
        points = []
        for e in layers["Pontos"]["entityInstances"]:
            fields = {f["__identifier"]: f["__value"] for f in e["fieldInstances"]}
            kind, (x, y) = e["__identifier"], e["px"]
            key = kind
            if kind == "Passagem":
                key += f".{fields['Passagem']:02d}"
                x += e["width"] // 2
                if e["px"][0] == 0 or e["px"][0] + e["width"] == w * 16:
                    y += e["height"]
                elif y == 0:
                    y = next(t * 16 for t in range(e["height"] // 16, h) if grid[t * w + x // 16])
            points.append(
                {
                    "iid": e["iid"],
                    "ponto": key,
                    "nome": fields["Nome"],
                    "origem": e["px"],
                    "ancora": [x, y + OFFSET.get(kind, 0)],
                    "recursos": [],
                }
            )
        rooms[tag] = {
            "sala": NAMES[tag],
            "tamanho": [w * 16, h * 16],
            "plataformas": runs,
            "pontos": points,
            "solidos": grid.count(1),
            "recursos": [],
        }
    require(set(rooms) == set(NAMES), "Salas incompletas")
    return rooms


def speed(r):
    return {0: 12, 10: 38}.get(r["camada"], 100)


def target(r):
    ratio = Fraction(2, 3) / Fraction(r["px_por_u"])
    return tuple(math.ceil(r[d] * ratio) for d in ("largura", "altura"))


def catalog(rooms=None):
    with (DOC / "catalogo.csv").open(encoding="utf-8-sig", newline="") as f:
        rows = list(csv.DictReader(f))
    ids = set()
    for r in rows:
        key = r["recurso"]
        for col in ("largura", "altura", "frames", "variacoes", "camada", "pivo_x", "pivo_y"):
            r[col] = int(r[col])
        require(
            re.fullmatch("[a-z][a-z0-9_]*", key) and key not in ids, f"ID inválido ou repetido: {key}"
        )
        ids.add(key)
        require(r["grupo"] in GROUPS and r["formato"] in MODES and r["camada"] in LAYERS, key)
        require(r["salas"] and set(r["salas"]) <= set(NAMES) and r["px_por_u"] in ("1", "2", "8/9"), key)
        require(
            1 <= r["variacoes"] <= 99
            and 1 <= r["frames"] <= 999
            and r["ciclo"] in (("fixa",) if r["frames"] == 1 else ("evento", "loop")),
            key,
        )
        for d, axis in (("largura", "x"), ("altura", "y")):
            require(0 < r[d] <= 8192 and 0 <= r["pivo_" + axis] <= r[d], "Pivô ou dimensão: " + key)
        # Material banks use the asset metadata independently of room geometry.
        if rooms is None:
            continue
        require(set(r["salas"]) <= set(rooms), key)
        for name in r["salas"]:
            room = rooms[name]
            room["recursos"].append(key)
            if r["grupo"] == "parallax":
                for extent, view, d in zip(room["tamanho"], (2880, 1620), ("largura", "altura")):
                    # 8/9 px/u, 128 px bleed per edge, round outward to eight pixels.
                    need = view * 8 // 9 + 256 + 8 * math.ceil((extent - view) * speed(r) / 900)
                    require(r[d] == need, "Cobertura parallax: " + key)
            for link in r["ponto"].split("|"):
                if link in ("Platform", "Solid", "Fundo", "Borda"):
                    continue
                kind, _, label = link.partition("#")
                matched = [
                    a for a in room["pontos"] if a["ponto"] == kind and (not label or a["nome"] == label)
                ]
                require(matched, f"{key}: falta {link} em {name}")
                for a in matched:
                    a["recursos"].append(key)
    for name, room in (rooms or {}).items():
        for a in room["pontos"]:
            require(a["recursos"] or a["ponto"] in SPECIAL, f"Sem cobertura em {name}: {a['ponto']}")
        for z in [0, 10]:
            require(sum(name in r["salas"] and r["camada"] == z for r in rows) == 1, "Fundos: " + name)
    require(len(files(rows)) == sum(r["frames"] * r["variacoes"] for r in rows), "Caminhos duplicados")
    return rows


def names(row):
    for v in range(1, row["variacoes"] + 1):
        for frame in range(1, row["frames"] + 1):
            suffix = f"_f{frame:03}" if row["frames"] > 1 else ""
            yield f"{row['grupo']}/{row['recurso']}_v{v:02}{suffix}.png", v, frame


def files(rows):
    return {name: (row, v, frame) for row in rows for name, v, frame in names(row)}


def export(rows, rooms):
    with (DOC / "arquivos.csv").open("w", encoding="utf-8-sig", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        writer.writerow(
            [
                "Arquivo",
                "Categoria",
                "Salas",
                "Largura px",
                "Altura px",
                "Formato",
                "Transparência",
                "Variações",
                "Variação",
                "Quadros",
                "Quadro",
                "Animação",
                "FPS",
                "Largura em heróis",
                "Altura em heróis",
                "Camada",
                "Câmera %",
                "Pivô X",
                "Pivô Y",
                "Âncora",
                "Uso",
            ]
        )
        for path, (r, v, f) in files(rows).items():
            hero = HERO * Fraction(r["px_por_u"])
            writer.writerow(
                [
                    path,
                    GROUPS[r["grupo"]],
                    ", ".join(NAMES[x] for x in r["salas"]),
                    r["largura"],
                    r["altura"],
                    "PNG " + r["formato"],
                    "Sim" if r["formato"] == "RGBA8" else "Não",
                    r["variacoes"],
                    v,
                    r["frames"],
                    f,
                    "Não" if r["frames"] == 1 else r["ciclo"],
                    12 if r["frames"] > 1 else 0,
                    round(float(r["largura"] / hero), 3),
                    round(float(r["altura"] / hero), 3),
                    str(r["camada"]) + " " + LAYERS[r["camada"]],
                    speed(r),
                    r["pivo_x"],
                    r["pivo_y"],
                    r["ponto"],
                    r["uso"],
                ]
            )
    (DOC / "salas.json").write_bytes(json_bytes(rooms))


def inspect_png(raw, r, path=None):
    from PIL import Image, ImageCms

    require(raw[:8] == b"\x89PNG\r\n\x1a\n" and len(raw) >= 33 and raw[12:16] == b"IHDR", "PNG inválido")
    require(
        raw[24] == 8 and raw[25] == {"RGB8": 2, "RGBA8": 6, "L8": 0}[r["formato"]],
        "esperado PNG " + r["formato"],
    )
    expected = r["largura"], r["altura"]
    require(
        (int.from_bytes(raw[16:20], "big"), int.from_bytes(raw[20:24], "big")) == expected,
        f"esperado {expected[0]} × {expected[1]} px",
    )
    require(raw.endswith(b"\0\0\0\0IEND\xaeB\x60\x82"), "arquivo truncado ou bytes após IEND")
    with Image.open(io.BytesIO(raw)) as check:
        require(check.format == "PNG" and check.mode == MODES[r["formato"]], "modo incorreto")
        require(not hasattr(check, "custom_mimetype") or check.custom_mimetype != "image/apng", "APNG")
        require(
            not getattr(check, "is_animated", False) and "transparency" not in check.info, "APNG ou tRNS"
        )
        if "gamma" in check.info and check.mode != "L":
            require(abs(check.info["gamma"] - 0.45455) < 0.005, "gama incompatível com sRGB")
        profile = check.info.get("icc_profile")
        if profile and check.mode != "L":
            icc = ImageCms.ImageCmsProfile(io.BytesIO(profile))
            require("srgb" in ImageCms.getProfileName(icc).lower(), "perfil diferente de sRGB")
        check.verify()
    im = Image.open(io.BytesIO(raw))
    im.load()
    require(im.getexif().get(274, 1) == 1, "remova a rotação EXIF antes de exportar")
    if im.mode == "RGBA":
        lo, hi = im.getchannel("A").getextrema()
        # The bench flash intentionally fades to zero at both ends.
        silent = path in ("interativos/pulso_banco_v01_f001.png", "interativos/pulso_banco_v01_f010.png")
        require(lo == 0 and (hi > 0 or silent), "precisa ter transparência e conteúdo visível")
    if im.mode == "L":
        require(im.getextrema()[0] != im.getextrema()[1], "máscara uniforme")
    return im


def display_image(im, row):
    """Resample in premultiplied space, keep the uncropped canvas as pivot reference."""
    from PIL import Image

    size = target(row)
    alpha = im.mode == "RGBA"
    mask = im.mode == "L"
    if alpha:
        im = im.convert("RGBa")
    if size != im.size:
        im = im.resize(size, Image.Resampling.BOX if alpha else Image.Resampling.LANCZOS)
    if not mask:
        b, g, r = im.getchannel(2), im.getchannel(1), im.getchannel(0)
        a = im.getchannel(3) if alpha else Image.new("L", size, 255)
        im = Image.merge("RGBA", (b, g, r, a))
    return im


def encode(im, row, out):
    from PIL import Image

    alpha = im.mode == "RGBA"
    im = display_image(im, row)
    size = im.size
    blocks = []
    for y in range(0, size[1], TILE):
        for x in range(0, size[0], TILE):
            w, h = min(TILE, size[0] - x), min(TILE, size[1] - y)
            tile = im.crop((x, y, x + w, y + h))
            if alpha and not tile.getchannel(3).getbbox():
                continue
            # Extend only the boundary pixels. Geometry remains unchanged.
            ext = Image.new(tile.mode, (w + 2 * PAD, h + 2 * PAD))
            ext.paste(tile, (PAD, PAD))
            for a, b in [(0, 0), (w - 1, w + PAD)]:
                ext.paste(
                    tile.crop((a, 0, a + 1, h)).resize((PAD, h), Image.Resampling.NEAREST), (b, PAD)
                )
            for a, b in [(PAD, 0), (h + PAD - 1, h + PAD)]:
                ext.paste(
                    ext.crop((0, a, ext.width, a + 1)).resize(
                        (ext.width, PAD), Image.Resampling.NEAREST
                    ),
                    (0, b),
                )
            blob = zlib.compress(ext.tobytes(), 6)
            blocks.append([x, y, w, h, out.tell(), len(blob)])
            out.write(blob)
    require(blocks, "o desenho desaparece na escala de exibição")
    return blocks


def select(source, rows, partial, room):
    require(source.is_dir() and not source.is_symlink(), "Pasta de entrada ausente ou simbólica")
    all_files = files(rows)
    actual = set()
    for f in source.rglob("*"):
        name = f.relative_to(source).as_posix()
        require(not f.is_symlink(), "Link simbólico: " + name)
        if not f.is_dir():
            require(f.is_file() and name in all_files, "Arquivo inesperado: " + name)
            actual.add(name)
    result = {}
    for r in rows:
        if room and room not in r["salas"]:
            continue
        batch = list(names(r))
        if partial and not any(n in actual for n, _, _ in batch):
            continue
        for n, v, f in batch:
            result[n] = (r, v, f)
    missing = sorted(set(result) - actual)
    require(not missing, f"Faltam {len(missing)} arquivos. Primeiros: " + ", ".join(missing[:5]))
    require(result, "Nenhuma família recebida")
    return result


def process(source, rows, rooms, destination=None, partial=False, room=None):
    selected = select(source, rows, partial, room)
    staging = Path(destination) if destination else None
    if staging:
        require(not staging.resolve().is_relative_to(source.resolve()), "Saída dentro da entrada")
        staging.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=staging) as tmp:
        tmp = Path(tmp)
        pack = tmp / "arte.bin"
        entries = {}
        included = {}
        with pack.open("wb") as out:
            for path, (r, v, f) in selected.items():
                try:
                    file = source / path
                    require(file.stat().st_size <= 96 * 1024 * 1024, "arquivo acima de 96 MiB")
                    raw = file.read_bytes()
                    key = r["recurso"]
                    with inspect_png(raw, r, path) as im:
                        blank = im.mode == "RGBA" and not im.getchannel("A").getbbox()
                        blocks = encode(im, r, out) if staging and not blank else []
                    entries[path] = {
                        "id": key,
                        "variacao": v,
                        "quadro": f,
                        "sha256": digest(raw),
                        "blocos": blocks,
                    }
                    included[key] = dict(
                        r, tamanho_saida=target(r), camera=speed(r), fps=12 if r["frames"] > 1 else 0
                    )
                except Exception as exc:
                    raise ValueError(f"{path}: {exc}") from exc
        if staging:
            index = {
                "versao": 1,
                "ldtk": APPROVED,
                "parcial": partial,
                "sala": room,
                "recursos": included,
                "arquivos": entries,
                "bloco": TILE,
                "margem": PAD,
                "bytes": pack.stat().st_size,
            }
            room_index = {}
            for k, r in rooms.items():
                if room and k != room:
                    continue
                points = [
                    dict(p, recursos=[i for i in p["recursos"] if i in included]) for p in r["pontos"]
                ]
                room_index[k] = dict(
                    r, pontos=points, recursos=[i for i in r["recursos"] if i in included]
                )
            index["salas"] = room_index
            hasher = hashlib.sha256()
            with pack.open("rb") as stream:
                for chunk in iter(lambda: stream.read(1048576), b""):
                    hasher.update(chunk)
            index["sha256"] = hasher.hexdigest()
            filename = "arte-" + index["sha256"] + ".bin"
            index["dados"] = filename
            manifest = tmp / "indice.json"
            manifest.write_bytes(json_bytes(index))
            os.replace(pack, staging / filename)
            os.replace(manifest, staging / "indice.json")
    return len(selected)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("acao", choices=["conferir", "exportar", "validar", "importar"])
    p.add_argument("entrada", nargs="?", type=Path)
    p.add_argument("--sala", choices=NAMES)
    p.add_argument(
        "--parcial", action="store_true", help="Permite famílias ausentes. Exige completas as recebidas."
    )
    args = p.parse_args()
    rooms = read_map()
    rows = catalog(rooms)
    print(f"{len(rooms)} salas, {len(rows)} famílias, {len(files(rows))} PNGs previstos")
    if args.acao == "exportar":
        export(rows, rooms)
    if args.acao in ("validar", "importar"):
        require(args.entrada, "Informe a pasta de PNGs")
        target_dir = (
            ROOT
            / "build/arte106"
            / (args.sala or "regiao")
            / ("parcial" if args.parcial else "completa")
        )
        dest = target_dir if args.acao == "importar" else None
        n = process(args.entrada, rows, rooms, dest, args.parcial, args.sala)
        print(f"{n} PNGs válidos" + (f" → {dest}" if dest else ""))


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, ImportError, KeyError) as exc:
        sys.exit(f"Erro: {exc}")
