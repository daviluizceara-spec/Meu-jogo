"""Pack the supplied limestone sheets for Piece::read. Never write to the source tree."""

import struct
from pathlib import Path

import arte

# Contact rows in the 1080p canvas. The moss above the stone is not a foothold.
CONTACT = {
    "calcario_piso": (9, 14, 14, 14),
    "calcario_passo": (9, 11, 12),
    "calcario_ponta_esq": (8, 8),
    "calcario_ponta_dir": (8, 8),
}


SCHIST = {
    "xisto_piso": (8, 8, 8, 8),
    "xisto_passo": (6, 9, 6),
    "xisto_ponta_esq": (5, 4),
    "xisto_ponta_dir": (5, 5),
}


def pack(material=CONTACT, name="calcario"):
    source = arte.ROOT / "arte/ruinas"
    output = arte.ROOT / "assets" / (name + ".bin")
    rows = {r["recurso"]: r for r in arte.catalog(arte.read_map())}
    files = []
    for key, anchors in material.items():
        row = rows[key]
        arte.require(row["variacoes"] == len(anchors) and row["frames"] == 1, key)
        for path, variant, _ in arte.names(row):
            files.append((source / path, row, anchors[variant - 1]))
    dependencies = [Path(__file__), Path(arte.__file__), arte.DOC / "catalogo.csv"]
    dependencies.extend(path for path, _, _ in files)
    if output.exists() and all(
        p.stat().st_mtime < output.stat().st_mtime for p in dependencies
    ):
        return

    data = bytearray()
    for path, row, y in files:
        original = arte.inspect_png(path.read_bytes(), row)
        canvas = arte.display_image(original, row)
        # Retain the vertical silhouette. Register horizontal edges on solid stone.
        alpha = canvas.getchannel("A")
        xs = [x for x in range(canvas.width) if alpha.getpixel((x, y)) >= 200]
        arte.require(
            len(xs) > canvas.width // 2 and len(xs) == xs[-1] + 1 - xs[0], str(path)
        )
        tile = canvas.crop((xs[0], 0, xs[-1] + 1, canvas.height))
        data.extend(struct.pack("<4i", 0, y, tile.width, tile.height))
        data.extend(tile.tobytes())
    output.parent.mkdir(exist_ok=True)
    output.write_bytes(data)
    print(f"{len(files)} PNGs -> {len(data)} bytes")


if __name__ == "__main__":
    pack()
    pack(SCHIST, "xisto")
