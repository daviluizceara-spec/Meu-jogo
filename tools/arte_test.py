"""Testes sem desenho ou build. As amostras são arquivos já versionados no projeto."""

import io
import json
import tempfile
import unittest
import zlib
from pathlib import Path

import arte
from PIL import Image


class Assets(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rooms = arte.read_map()
        cls.rows = arte.catalog(cls.rooms)
        cls.image = (arte.ROOT / "tools/approved.png").read_bytes()
        cls.capture = (arte.ROOT / "docs/10.5/windows.png").read_bytes()

    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        root = Path(self.temp.name)
        self.src, self.dest = root / "entrada", root / "saida"
        self.row = dict(self.rows[0], largura=1254, altura=1254, variacoes=1)
        self.path = self.src / next(arte.names(self.row))[0]
        self.path.parent.mkdir(parents=True)
        self.path.write_bytes(self.image)

    def test_coverage(self):
        self.assertEqual(len(self.rooms), 10)
        self.assertEqual(
            len(arte.files(self.rows)), sum(r["frames"] * r["variacoes"] for r in self.rows)
        )
        points = [p for r in self.rooms.values() for p in r["pontos"]]
        self.assertEqual(sum(p["ponto"].startswith("Passagem.") for p in points), 30)
        self.assertEqual(sum(len(r["plataformas"]) for r in self.rooms.values()), 163)
        self.assertEqual(sum("d_poco" in p["recursos"] for p in points), 1)
        self.assertEqual(sum(p["ponto"] == "Reserva" for p in points), 6)
        self.assertEqual(sum(r["grupo"] == "parallax" for r in self.rows), 20)
        self.assertEqual(json.loads((arte.DOC / "salas.json").read_text(encoding="utf-8")), self.rooms)

    def test_changed_map(self):
        with self.assertRaisesRegex(ValueError, "LDtk"):
            arte.read_map(self.path)

    def test_bench_fade(self):
        row = next(r for r in self.rows if r["recurso"] == "pulso_banco")
        names = list(arte.names(row))
        for i in (0,9):
            path = names[i][0]
            png = (arte.ROOT / "arte/ruinas" / path).read_bytes()
            with arte.inspect_png(png, row, path) as im:
                self.assertIsNone(im.getchannel("A").getbbox())
            with self.assertRaisesRegex(ValueError, "visível"):
                arte.inspect_png(png, row, names[4][0])

    def test_wrong_mode(self):
        with self.assertRaisesRegex(ValueError, "RGBA8"):
            arte.inspect_png(self.capture, self.row)

    def test_dimensions(self):
        with self.assertRaisesRegex(ValueError, "px"):
            arte.inspect_png(self.image, dict(self.row, largura=1255))

    def test_truncation(self):
        with self.assertRaisesRegex(ValueError, "truncado"):
            arte.inspect_png(self.image[:-10], self.row)

    def test_bad_crc(self):
        pos = self.image.index(b"IDAT") + 9
        corrupt = self.image[:pos] + bytes([self.image[pos] ^ 1]) + self.image[pos + 1 :]
        self.path.write_bytes(corrupt)
        with self.assertRaises(ValueError):
            arte.process(self.src, [self.row], self.rooms, self.dest)
        self.assertFalse((self.dest / "indice.json").exists())

    def test_opaque_rgb(self):
        spec = dict(self.row, formato="RGB8", largura=960, altura=640)
        out = io.BytesIO()
        with arte.inspect_png(self.capture, spec) as im:
            blocks = arte.encode(im, spec, out)
        self.assertEqual(len(blocks), 2)
        self.assertEqual(set(zlib.decompress(out.getvalue())[3::4]), {255})

    def test_opaque_alpha_rejected(self):
        with Image.open(io.BytesIO(self.capture)) as capture:
            buf = io.BytesIO()
            capture.convert("RGBA").save(buf, format="PNG")
        with self.assertRaisesRegex(ValueError, "transparência"):
            arte.inspect_png(buf.getvalue(), dict(self.row, largura=960, altura=640))

    def test_crlf_checkout(self):
        windows = self.temp.name + "/map.ldtk"
        Path(windows).write_bytes(arte.MAP.read_bytes().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n"))
        self.assertEqual(len(arte.read_map(Path(windows))), 10)

    def test_light_mask(self):
        # Use the existing character's alpha channel as a one-channel data sample.
        with Image.open(io.BytesIO(self.image)) as im:
            buf = io.BytesIO()
            im.getchannel("A").save(buf, format="PNG")
        out = io.BytesIO()
        r = dict(self.row, formato="L8")
        with arte.inspect_png(buf.getvalue(), r) as mask:
            blocks = arte.encode(mask, r, out)
        self.assertEqual(len(blocks), 4)
        self.assertEqual(len(zlib.decompress(out.getvalue())), 264 * 264)

    def test_strict_and_partial(self):
        other = dict(self.row, recurso="outro")
        with self.assertRaisesRegex(ValueError, "Faltam"):
            arte.select(self.src, [self.row, other], False, None)
        self.assertEqual(len(arte.select(self.src, [self.row, other], True, None)), 1)
        with self.assertRaisesRegex(ValueError, "Faltam"):
            arte.select(self.src, [dict(self.row, variacoes=2)], True, None)
        with self.assertRaisesRegex(ValueError, "Nenhuma"):
            arte.select(self.src, [self.row], True, "J")

    def test_missing_frame(self):
        r = dict(self.row, frames=3, ciclo="loop")
        paths = [self.src / n for n, v, f in arte.names(r)]
        self.path.rename(paths[0])
        paths[2].write_bytes(self.image)
        with self.assertRaisesRegex(ValueError, "f002"):
            arte.process(self.src, [r], self.rooms, self.dest, partial=True)

    def test_wrong_case(self):
        self.path.rename(self.path.with_suffix(".PNG"))
        with self.assertRaisesRegex(ValueError, "inesperado"):
            arte.select(self.src, [self.row], True, None)

    def test_roundtrip_and_rollback(self):
        def run():
            return arte.process(self.src, [self.row], self.rooms, self.dest, room="A")

        self.assertEqual(run(), 1)
        index = self.dest / "indice.json"
        before = index.read_bytes()
        manifest = json.loads(before)
        self.assertEqual(set(manifest["salas"]), {"A"})
        binary = (self.dest / manifest["dados"]).read_bytes()
        self.assertEqual(arte.digest(binary), manifest["sha256"])
        rec = next(iter(manifest["arquivos"].values()))
        with Image.open(io.BytesIO(self.image)) as im:
            expected = im.convert("RGBa").resize(arte.target(self.row), Image.Resampling.BOX)
        for x, y, w, h, off, size in rec["blocos"]:
            raw = zlib.decompress(binary[off : off + size])
            self.assertEqual(len(raw), 4 * (w + 8) * (h + 8))
            for tx, ty in [(0, 0), (w + 7, h + 7), (w // 2 + 4, h // 2 + 4)]:
                i = (ty * (w + 8) + tx) * 4
                r, g, b, a = expected.getpixel(
                    (x + min(w - 1, max(0, tx - 4)), y + min(h - 1, max(0, ty - 4)))
                )
                self.assertEqual(raw[i : i + 4], bytes((b, g, r, a)))
        self.assertEqual(run(), 1)
        self.assertEqual(index.read_bytes(), before)
        self.path.write_bytes(self.image[:-200])
        with self.assertRaises(ValueError):
            run()
        self.assertEqual(index.read_bytes(), before)
        self.assertEqual((self.dest / manifest["dados"]).read_bytes(), binary)


if __name__ == "__main__":
    unittest.main(verbosity=2)
