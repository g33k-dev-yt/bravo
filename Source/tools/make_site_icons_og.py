"""Generates the site's icons, web-manifest icons and Open Graph preview images
from the pixel-art brand logo (BravoGE/Source/logos/bravo_logo.png) and the
site's own pixel art. Everything is hard-edged pixel art in the project
palette; no external art, nothing to license.

    python Source\\tools\\make_site_icons_og.py
"""

from __future__ import annotations

import pathlib
import sys

from PIL import Image

HERE = pathlib.Path(__file__).resolve().parent
SITE = HERE.parents[1] / "website"
ASSETS = SITE / "assets"
ICONS = SITE / "icons"
OG = ASSETS / "og"
LOGOS = HERE.parents[2] / "BravoGE" / "Source" / "logos"

BG = (23, 26, 33)
PANEL = (30, 34, 43)
PANEL2 = (35, 40, 51)
LINE = (46, 53, 66)
CREAM = (241, 235, 221)
MUTED = (154, 163, 178)
LIME = (183, 243, 76)
PINK = (255, 92, 141)
CYAN = (84, 216, 255)
DARK = (16, 19, 25)

GLYPHS = {
    "A": [".XXX.", "X...X", "X...X", "XXXXX", "X...X", "X...X", "X...X"],
    "B": ["XXXX.", "X...X", "X...X", "XXXX.", "X...X", "X...X", "XXXX."],
    "C": [".XXX.", "X...X", "X....", "X....", "X....", "X...X", ".XXX."],
    "D": ["XXXX.", "X...X", "X...X", "X...X", "X...X", "X...X", "XXXX."],
    "E": ["XXXXX", "X....", "X....", "XXXX.", "X....", "X....", "XXXXX"],
    "F": ["XXXXX", "X....", "X....", "XXXX.", "X....", "X....", "X...."],
    "G": [".XXX.", "X...X", "X....", "X.XXX", "X...X", "X...X", ".XXXX"],
    "H": ["X...X", "X...X", "X...X", "XXXXX", "X...X", "X...X", "X...X"],
    "I": ["XXXXX", "..X..", "..X..", "..X..", "..X..", "..X..", "XXXXX"],
    "J": ["..XXX", "...X.", "...X.", "...X.", "...X.", "X..X.", ".XX.."],
    "K": ["X...X", "X..X.", "X.X..", "XX...", "X.X..", "X..X.", "X...X"],
    "L": ["X....", "X....", "X....", "X....", "X....", "X....", "XXXXX"],
    "M": ["X...X", "XX.XX", "X.X.X", "X.X.X", "X...X", "X...X", "X...X"],
    "N": ["X...X", "XX..X", "X.X.X", "X..XX", "X...X", "X...X", "X...X"],
    "O": [".XXX.", "X...X", "X...X", "X...X", "X...X", "X...X", ".XXX."],
    "P": ["XXXX.", "X...X", "X...X", "XXXX.", "X....", "X....", "X...."],
    "Q": [".XXX.", "X...X", "X...X", "X...X", "X.X.X", "X..X.", ".XX.X"],
    "R": ["XXXX.", "X...X", "X...X", "XXXX.", "X.X..", "X..X.", "X...X"],
    "S": [".XXXX", "X....", "X....", ".XXX.", "....X", "....X", "XXXX."],
    "T": ["XXXXX", "..X..", "..X..", "..X..", "..X..", "..X..", "..X.."],
    "U": ["X...X", "X...X", "X...X", "X...X", "X...X", "X...X", ".XXX."],
    "V": ["X...X", "X...X", "X...X", "X...X", "X...X", ".X.X.", "..X.."],
    "W": ["X...X", "X...X", "X...X", "X.X.X", "X.X.X", "XX.XX", "X...X"],
    "X": ["X...X", "X...X", ".X.X.", "..X..", ".X.X.", "X...X", "X...X"],
    "Y": ["X...X", "X...X", ".X.X.", "..X..", "..X..", "..X..", "..X.."],
    "Z": ["XXXXX", "....X", "...X.", "..X..", ".X...", "X....", "XXXXX"],
    "0": [".XXX.", "X...X", "X..XX", "X.X.X", "XX..X", "X...X", ".XXX."],
    "1": ["..X..", ".XX..", "..X..", "..X..", "..X..", "..X..", "XXXXX"],
    "2": [".XXX.", "X...X", "....X", "...X.", "..X..", ".X...", "XXXXX"],
    "3": ["XXXX.", "....X", "....X", ".XXX.", "....X", "....X", "XXXX."],
    "4": ["X..X.", "X..X.", "X..X.", "XXXXX", "...X.", "...X.", "...X."],
    "5": ["XXXXX", "X....", "XXXX.", "....X", "....X", "X...X", ".XXX."],
    "6": [".XXX.", "X....", "X....", "XXXX.", "X...X", "X...X", ".XXX."],
    "7": ["XXXXX", "....X", "...X.", "..X..", "..X..", "..X..", "..X.."],
    "8": [".XXX.", "X...X", "X...X", ".XXX.", "X...X", "X...X", ".XXX."],
    "9": [".XXX.", "X...X", "X...X", ".XXXX", "....X", "....X", ".XXX."],
    "-": [".....", ".....", ".....", "XXXXX", ".....", ".....", "....."],
    ".": [".....", ".....", ".....", ".....", ".....", "..XX.", "..XX."],
    ":": [".....", "..XX.", "..XX.", ".....", "..XX.", "..XX.", "....."],
    "/": ["....X", "...X.", "...X.", "..X..", ".X...", ".X...", "X...."],
    "!": ["..X..", "..X..", "..X..", "..X..", "..X..", ".....", "..X.."],
    " ": [".....", ".....", ".....", ".....", ".....", ".....", "....."],
}


def canvas(w: int, h: int, fill=BG) -> Image.Image:
    return Image.new("RGBA", (w, h), fill + (255,))


def box(im: Image.Image, x: int, y: int, w: int, h: int, c) -> None:
    for yy in range(y, y + h):
        for xx in range(x, x + w):
            if 0 <= xx < im.width and 0 <= yy < im.height:
                im.putpixel((xx, yy), c + (255,) if len(c) == 3 else c)


def frame(im: Image.Image, x: int, y: int, w: int, h: int, c) -> None:
    box(im, x, y, w, 1, c)
    box(im, x, y + h - 1, w, 1, c)
    box(im, x, y, 1, h, c)
    box(im, x + w - 1, y, 1, h, c)


def dither(im: Image.Image, x: int, y: int, w: int, h: int, c, step=5) -> None:
    for yy in range(y, y + h):
        for xx in range(x, x + w):
            if (xx + yy) % step == 0:
                im.putpixel((xx, yy), c + (255,))


def text_width(s: str, scale: int) -> int:
    return len(s) * 6 * scale - scale


def draw_text(im: Image.Image, x: int, y: int, s: str, scale: int, c) -> int:
    """Draws uppercase pixel text; returns the x after the last glyph."""
    cx = x
    for ch in s.upper():
        g = GLYPHS.get(ch, GLYPHS[" "])
        for ry, row in enumerate(g):
            for rx, bit in enumerate(row):
                if bit == "X":
                    box(im, cx + rx * scale, y + ry * scale, scale, scale, c)
        cx += 6 * scale
    return cx


def logo_image() -> Image.Image:
    path = LOGOS / "bravo_logo.png"
    if not path.exists():
        sys.exit(f"missing brand logo: {path}")
    return Image.open(path).convert("RGBA")


def nearest(im: Image.Image, size: int) -> Image.Image:
    return im.resize((size, size), Image.Resampling.NEAREST)


# --------------------------------------------------------------------- icons

def make_icons() -> None:
    ICONS.mkdir(parents=True, exist_ok=True)
    logo = logo_image()
    if logo.size != (64, 64):
        logo = nearest(logo, 64)

    for size in (16, 32, 48):
        nearest(logo, size).save(ICONS / f"favicon-{size}.png", optimize=True)
    nearest(logo, 32).save(ASSETS / "favicon.png", optimize=True)
    ico = [nearest(logo, s) for s in (16, 32, 48)]
    ico[0].save(SITE / "favicon.ico", format="ICO", sizes=[(16, 16), (32, 32), (48, 48)],
                append_images=ico[1:])

    # App icons for the web manifest: multiples of the 64px logo keep every
    # pixel square. Maskable gets a safe zone.
    nearest(logo, 192).save(ICONS / "icon-192.png", optimize=True)
    nearest(logo, 512).save(ICONS / "icon-512.png", optimize=True)
    mask = canvas(512, 512, BG)
    box(mask, 0, 0, 512, 512, BG)
    mid = nearest(logo, 384)
    mask.alpha_composite(mid, (64, 64))
    mask.save(ICONS / "maskable-512.png", optimize=True)

    # apple-touch-icon: 180x180, logo at 2x (128) on the panel colour.
    touch = canvas(180, 180, PANEL)
    frame(touch, 0, 0, 180, 180, LINE)
    touch.alpha_composite(nearest(logo, 128), (26, 26))
    touch.save(ICONS / "apple-touch-icon.png", optimize=True)

    # Favicon for the 404 and docs pages plus a small 64px logo copy.
    nearest(logo, 64).save(ASSETS / "logo.png", optimize=True)
    print("wrote icons")


# ----------------------------------------------------------------- OG images

def og_base(accent=LIME) -> Image.Image:
    im = canvas(1200, 630, BG)
    dither(im, 0, 0, 1200, 630, PANEL, 6)
    frame(im, 0, 0, 1200, 630, LINE)
    frame(im, 8, 8, 1184, 614, DARK)
    # Top accent strip and bottom bars.
    box(im, 8, 8, 1184, 16, accent)
    box(im, 8, 606, 1184, 16, DARK)
    box(im, 8, 598, 1184, 8, PANEL2)
    return im


def og_footer(im: Image.Image, accent=LIME) -> None:
    draw_text(im, 64, 552, "BRAVO.EMU.VERCEL.APP", 3, MUTED)
    draw_text(im, 1200 - 64 - text_width("MORON BYTES GAME STUDIO", 2), 558,
              "MORON BYTES GAME STUDIO", 2, accent)


def make_og() -> None:
    OG.mkdir(parents=True, exist_ok=True)
    logo = nearest(logo_image(), 128)

    # Home: text left, the handheld console art at 3x on the right.
    im = og_base()
    im.alpha_composite(logo, (64, 50))
    draw_text(im, 64, 208, "BRAVO", 9, CREAM)
    draw_text(im, 66, 292, "A TINY FANTASY CONSOLE", 4, LIME)
    draw_text(im, 66, 350, "160X120 - 256 COLORS", 3, MUTED)
    draw_text(im, 66, 392, "EASYSCRIPT - 4 GAMES", 3, MUTED)
    draw_text(im, 66, 452, "BRAVOGE 0.2.1 BETA", 3, PINK)
    console = Image.open(ASSETS / "console.png").convert("RGBA")
    big = console.resize((console.width * 3, console.height * 3), Image.Resampling.NEAREST)
    box(im, 650, 152, 486, 372, DARK)
    frame(im, 640, 142, 486, 372, LINE)
    im.alpha_composite(big, (643, 145))
    og_footer(im)
    im.convert("RGB").save(OG / "home.png", optimize=True)

    # BravoGE section: the real editor screenshot at half size.
    shot = Image.open(ASSETS / "bravoge" / "scene.png").convert("RGBA")
    sw = 500
    sh = round(shot.height * sw / shot.width)
    shot2 = shot.resize((sw, sh), Image.Resampling.NEAREST)
    im = og_base(LIME)
    im.alpha_composite(logo, (48, 60))
    draw_text(im, 200, 84, "BRAVOGE", 8, CREAM)
    draw_text(im, 204, 170, "0.2.1 BETA", 4, PINK)
    draw_text(im, 204, 236, "SCENE VIEW - OBJECTS", 3, MUTED)
    draw_text(im, 204, 270, "SCRIPTS - GENERATED MAIN", 3, MUTED)
    draw_text(im, 204, 304, "4X STAGE - CONSOLE", 3, MUTED)
    sx, sy = 640, 170
    box(im, sx + 4, sy + 4, sw + 8, sh + 8, DARK)
    frame(im, sx - 2, sy - 2, sw + 4, sh + 4, LINE)
    im.alpha_composite(shot2, (sx, sy))
    og_footer(im)
    im.convert("RGB").save(OG / "bravoge.png", optimize=True)

    pages = [
        ("changelog", "CHANGELOG", "REAL RELEASE NOTES FROM GITHUB", LIME),
        ("downloads", "DOWNLOADS", "SHA-256 CHECKED AGAINST RELEASES", CYAN),
        ("docs", "DOCS", "EASYSCRIPT - BRAVOGE - R36S", CYAN),
        ("legal", "LEGAL", "PRIVACY - COOKIES - TERMS - LICENSES", MUTED),
        ("404", "404", "LOST IN THE CARTRIDGE", PINK),
        ("bravo", "BRAVO", "A TINY FANTASY CONSOLE", LIME),
    ]
    for slug, title, sub, accent in pages:
        im = og_base(accent)
        im.alpha_composite(logo, (64, 56))
        draw_text(im, 64, 224, title, 10, CREAM)
        draw_text(im, 68, 362, sub, 3, accent if accent is not MUTED else MUTED)
        # Decorative pixel blocks on the right.
        boxes = [(LIME, 0), (PINK, 1), (CYAN, 2), (CREAM, 3), (PANEL2, 4)]
        for col, i in boxes:
            for row in range(3):
                bx = 820 + i * 62
                by = 210 + row * 86 + (24 if (i + row) % 2 else 0)
                box(im, bx + 4, by + 4, 48, 48, DARK)
                box(im, bx, by, 48, 48, col)
                frame(im, bx, by, 48, 48, DARK)
        og_footer(im, accent)
        im.convert("RGB").save(OG / f"{slug}.png", optimize=True)
    print("wrote OG images")


def main() -> None:
    make_icons()
    make_og()


if __name__ == "__main__":
    main()
