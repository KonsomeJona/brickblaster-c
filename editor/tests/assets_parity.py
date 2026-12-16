"""Compare shipped PNGs and an editor screenshot to original GIFs/palettes.

Usage: python3 tests/assets_parity.py /path/to/work400/Blaster [smoke-editor.png]
Requires Pillow. The screenshot must be produced with --smoke.
No reference image is taken from the converted renderer.
"""
import pathlib
import re
import sys
from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parents[1]
original = pathlib.Path(sys.argv[1])


def check(a, b, name):
    assert a.size == b.size, (name, a.size, b.size)
    differences = sum(x != y for x, y in zip(a.convert("RGBA").getdata(), b.convert("RGBA").getdata()))
    assert differences == 0, (name, differences, "different pixels")


def sprite(world):
    im = Image.open(original / "resource/SPRITE.GIF")
    indices = im.tobytes()
    im.putpalette(bytes(v * 4 for v in (original / f"Sprite{world}.pal").read_bytes()))
    im = im.convert("RGBA")
    im.putalpha(Image.frombytes("L", im.size, bytes(255 if v else 0 for v in indices)))
    return im


def background(world, level):
    im = Image.open(original / f"resource/{world:02}_{level:02}.gif")
    # FILE.ASM:load_file_fond replaces only indices 0..15, forcing 0 and
    # 15 to black. Other indices retain the selected sprite palette.
    palette = bytearray(v * 4 for v in (original / f"Sprite{world}.pal").read_bytes())
    palette[:48] = bytes(v // 4 * 4 for v in im.getpalette()[:48])
    palette[:3] = palette[45:48] = bytes(3)
    im.putpalette(palette)
    return im.convert("RGBA")


font = Image.open(original / "resource/FONTE.GIF")
indices = font.tobytes()
font = font.convert("RGBA")
font.putalpha(Image.frombytes("L", font.size, bytes(255 if v else 0 for v in indices)))
check(font, Image.open(ROOT / "assets/sprites/FONTE.png"), "font")
for w, name in enumerate(("SPRITE0.png", "SPRITE.png")):
    check(sprite(w), Image.open(ROOT / "assets/sprites" / name), name)
    for n in range(1, 9):
        name = f"{w:02}_{n:02}.png"
        check(background(w, n), Image.open(ROOT / "assets/sprites" / name), name)

for name in ("Blaster.lv0", "Blaster.lv1", "blaster.lv2"):
    # The original project was distributed on a case-insensitive filesystem.
    source = next(p for p in original.iterdir() if p.name.lower() == name.lower())
    assert source.read_bytes() == (ROOT / "assets/levels" / name).read_bytes(), name
for path in (ROOT / "reference").iterdir():
    if path.is_file():
        source = next(p for p in original.iterdir() if p.name.lower() == path.name.lower())
        assert source.read_bytes() == path.read_bytes(), path.name
print("PASS: 19 graphic assets pixel-identical after original palette rules; 3 banks and ASM references byte-identical.")

if len(sys.argv) > 2:
    canvas = background(0, 1)
    atlas = sprite(0)

    def blit(sheet, x, y, w, h, dx, dy):
        patch = sheet.crop((x, y, x+w, y+h))
        canvas.alpha_composite(patch, (dx, dy))

    for y in range(0, 480, 96):
        blit(atlas, 579, 610, 42, 96, 70, y)
        blit(atlas, 579, 514, 42, 96, 528, y)
    data = (ROOT / "assets/levels/Blaster.lv0").read_bytes()[:390]
    for i, raw in enumerate(data):
        if not raw:
            continue
        kind, color = raw & 0x38, raw >> 6
        # MAIN.ASM:draw_brique, the four recognized original type paths.
        x, y = {0x20: (33 if (raw & 31) > 1 else 66, 95),
                0x08: (585, 29), 0x10: (198, 95), 0x18: (231, 95)}[kind]
        blit(atlas, x, y+17*color, 32, 16, 112+32*(i % 13), 16*(i // 13))
    blit(atlas, 456, 94, 101, 238, 535, 16)
    blit(atlas, 33, 163, 14, 16, 546, 22)
    blit(atlas, 33, 163, 14, 16, 546, 94)
    blit(atlas, 0, 163, 32, 16, 112, 0)
    charset = "abcdefghijklmnopqrstuvwxyz0123456789+-#!?:.& "
    text = (original / "MAIN.ASM").read_text(encoding="latin-1")
    editor_label = re.search(r'option_text_editor\s+db\s+"([^"]+)"', text)[1]
    for string, x, y in (("01", 123, 9), ("000000", 426, 9), (editor_label, 195, 446)):
        for n, char in enumerate(string):
            blit(font, 1+16*charset.index(char), 1, 15, 22, x+15*n, y)
    screenshot = Image.open(sys.argv[2])
    expected = canvas.resize((1280, 960), Image.Resampling.NEAREST)
    check(expected, screenshot, "editor screenshot")
    print("PASS: editor screenshot matches independent original-asset composition, 0 different pixels.")
