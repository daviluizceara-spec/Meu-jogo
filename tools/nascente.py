"""Build the room's display textures. PNGs remain the source of truth."""

import struct
from pathlib import Path

from PIL import ImageChops

import arte
import calcario


def pack():
    calcario.pack()
    calcario.pack(calcario.SCHIST, "xisto")
    source = arte.ROOT / "arte/ruinas"
    output = arte.ROOT / "assets/nascente.bin"
    rows = arte.catalog(arte.read_map())
    selected = arte.select(source, rows, False, "A")
    assert len(selected) == 135
    deps = [Path(__file__), Path(arte.__file__), arte.DOC / "catalogo.csv"]
    deps += [source / name for name in selected]
    if output.exists() and all(
        p.stat().st_mtime < output.stat().st_mtime for p in deps
    ):
        return

    families = [r for r in rows if "A" in r["salas"] and r["grupo"] != "plataformas"]
    temp = output.with_suffix(".tmp")
    with temp.open("wb") as out:
        out.write(struct.pack("<4sI", b"NAS1", len(families)))
        for row in families:
            key = row["recurso"]
            w, h = arte.target(row)
            x = round(row["pivo_x"] * w / row["largura"])
            y = round(row["pivo_y"] * h / row["altura"])
            frames = list(arte.names(row))
            tiles = []
            for name, _, _ in frames:
                with arte.inspect_png((source / name).read_bytes(), row, name) as png:
                    tiles.append(arte.display_image(png, row))
            # Use a single storage rectangle across the whole animation, including
            # fully transparent event frames. Subtract its origin from the pivot.
            if row["formato"] == "RGBA8" and row["camada"] not in (10, 32):
                mask = tiles[0].getchannel("A")
                for tile in tiles[1:]:
                    mask = ImageChops.lighter(mask, tile.getchannel("A"))
                bounds = mask.getbbox()
                x -= bounds[0]
                y -= bounds[1]
                tiles = [tile.crop(bounds) for tile in tiles]
                w, h = tiles[0].size
            out.write(
                struct.pack(
                    "<32s6i", key.encode(), w, h, x, y, row["camada"], len(frames)
                )
            )
            for tile in tiles:
                out.write(tile.tobytes())
            del tiles
    temp.replace(output)
    print(f"{len(families)} families + two terrain sets, {output.stat().st_size} bytes")


if __name__ == "__main__":
    pack()
