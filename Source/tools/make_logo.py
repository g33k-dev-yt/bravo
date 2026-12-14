#!/usr/bin/env python3
"""Generate the Bravo wordmark (RGBA PNG) used by the launcher header.

Drawn with the same 3x5 glyph grid as the in-game font, so the logo matches
the runtime exactly. Replace this file with official art if you have it.
"""
from pathlib import Path
from PIL import Image

HERE = Path(__file__).resolve().parent.parent
OUT = HERE / "assets" / "branding" / "bravo_text_logo.png"

GLYPHS = {
    "B": ["111", "101", "110", "101", "111"],
    "R": ["111", "101", "110", "101", "101"],
    "A": ["010", "101", "111", "101", "101"],
    "V": ["101", "101", "101", "101", "010"],
    "O": ["111", "101", "101", "101", "111"],
}
LIME = (0xB7, 0xF3, 0x4C, 255)
PINK = (0xFF, 0x5C, 0x8D, 255)


def main():
    scale = 12
    text = "BRAVO"
    pad = 2
    w = len(text) * 4 * scale + pad * 2
    h = 5 * scale + pad * 2 + 6
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    px = img.load()
    for i, ch in enumerate(text):
        g = GLYPHS[ch]
        ox = pad + i * 4 * scale
        for y, row in enumerate(g):
            for x, cell in enumerate(row):
                if cell == "1":
                    for dy in range(scale):
                        for dx in range(scale):
                            px[ox + x * scale + dx, pad + y * scale + dy] = LIME
    # pink baseline accent
    for x in range(pad, w - pad):
        for dy in range(4):
            px[x, pad + 5 * scale + 2 + dy] = PINK
    OUT.parent.mkdir(parents=True, exist_ok=True)
    img.save(OUT)
    print(f"OK {OUT.relative_to(HERE)} ({w}x{h})")


if __name__ == "__main__":
    main()
