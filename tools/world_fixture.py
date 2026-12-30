"""Generate isolated LDtk registry tests. Files belong in a temporary directory."""
import copy
import json
import struct
import sys
from pathlib import Path

COUNT = 36


def point(kind, iid, x, y, width=16, height=16, **fields):
    return {
        "__identifier": kind, "iid": iid, "px": [x, y], "width": width, "height": height,
        "fieldInstances": [{"__identifier": k, "__value": v} for k, v in fields.items()],
    }


def make_level(index):
    key = f"teste.sala{index:02}"
    width, height, floor = (5760 if index % 4 == 0 else 3840), 832, 640
    cols, rows = width // 16, height // 16
    positions = [point("Descanso", key + ".banco", 512, floor)]
    if index == 0:
        positions.append(point("Inicio", key + ".inicio", 288, floor))
    if index == 11:
        positions.append(point("Alavanca", key + ".alavanca", 1024, floor, Estado="teste.comporta"))
    for direction in ("left", "right"):
        left = direction == "left"
        target = (index + (-1 if left else 1)) % COUNT
        other = f"teste.sala{target:02}"
        link = f"teste.p{target if left else index:02}"
        positions += [
            point("Chegada", key + ".in." + direction, 240 if left else width - 240, floor),
            point("Passagem", key + ".out." + direction, 0 if left else width - 128, floor - 448, 128, 448,
                  PassagemId=link, Destino=other, Sentido="Ambos",
                  Regra="Oculta" if link == "teste.p11" else "Livre",
                  Estado="teste.comporta" if link == "teste.p11" else None,
                  Habilidade="dash" if link == "teste.p23" else None,
                  Chegada={"levelIid": "ldtk." + other, "entityIid": other + (".in.right" if left else ".in.left"),
                           "worldIid": f"teste.regiao{target // 12}"}),
        ]
    return {
        "identifier": f"Setor_{index:02}", "iid": "ldtk." + key, "pxWid": width, "pxHei": height,
        "worldX": (index % 12 - 6) * 6000, "worldY": index // 12 * 1200,
        "fieldInstances": [
            {"__identifier": "SalaId", "__value": key},
            {"__identifier": "Perfil", "__value": ("ruinas.jardim", "ruinas.canal", "ruinas.coro")[index // 12]},
        ],
        "layerInstances": [
            {"__identifier": "Pontos", "entityInstances": positions},
            {"__identifier": "Collision", "__type": "IntGrid", "__gridSize": 16,
             "__cWid": cols, "__cHei": rows, "intGridCsv": [0] * (cols * floor // 16)
             + [1] * (cols * (rows - floor // 16))},
        ],
    }


def generate(directory, streaming=False):
    directory.mkdir(parents=True, exist_ok=True)
    project = {
        "jsonVersion": "1.5.3", "levels": [],
        "defs": {"layers": [{"identifier": "Collision", "intGridValues": [
            {"identifier": "Solid", "value": 1}, {"identifier": "Platform", "value": 2},
        ]}]},
        "worlds": [
            {"identifier": name, "iid": f"teste.regiao{region}",
             "levels": [make_level(i) for i in range(12 * region, 12 * (region + 1))]}
            for region, name in enumerate(("Planície", "Encosta", "Bacias"))
        ],
    }

    def write(name, data):
        (directory / (name + ".ldtk")).write_text(json.dumps(data, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")

    write("world", project)
    if streaming:
        (directory / "streaming-saves").mkdir(exist_ok=True)
        assets = Path("assets").resolve()
        bank = directory / "assets"
        rooms = bank / "regions"
        rooms.mkdir(parents=True, exist_ok=True)
        for source in assets.glob("*.bin"):
            link = bank / source.name
            if not link.is_symlink():
                link.symlink_to(source)
        with (assets / "region.bin").open("rb") as source:
            if source.read(4) != b"RUI2":
                raise ValueError("Invalid RUI2")
            *_, size = struct.unpack("<5i", source.read(20))
            (rooms / "fixture.streaming.test.jpg").write_bytes(source.read(size))
        (rooms / "corrupt.streaming.test.jpg").write_bytes(b"This is not a JPEG.")
        authored = copy.deepcopy(project)
        for level in authored["worlds"][0]["levels"][:2]:
            level["fieldInstances"].append({"__identifier": "Panorama", "__value": "fixture.streaming.test"})
        write("streaming", authored)
    reordered = copy.deepcopy(project)
    reordered["worlds"].reverse()
    for world in reordered["worlds"]:
        world["levels"].reverse()
        for level in world["levels"]:
            level["layerInstances"][0]["entityInstances"].reverse()
            level["identifier"] = "Nome_Editado"
    write("reordered", reordered)
    bad = project["worlds"][0]["levels"][0]["layerInstances"][0]["entityInstances"][-1]
    arrival = next(field for field in bad["fieldInstances"] if field["__identifier"] == "Chegada")["__value"]
    original = arrival.copy()
    arrival["levelIid"] = "sala-inexistente"
    write("missing-room", project)
    arrival.update(original)
    arrival["entityIid"] = "chegada-inexistente"
    write("missing-arrival", project)
    arrival.update(original)
    arrival["worldIid"] = "regiao-incorreta"
    write("wrong-region", project)
    arrival.update(original)
    project["worlds"][1]["levels"][0]["iid"] = project["worlds"][0]["levels"][0]["iid"]
    write("duplicate", project)


if __name__ == "__main__":
    generate(Path(sys.argv[1]), "--streaming" in sys.argv[2:])
