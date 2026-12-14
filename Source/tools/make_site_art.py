"""Generates the pixel-art assets for the Bravo website.

Everything is drawn from the project palette and saved as PNG with hard edges
so the page can scale it with `image-rendering: pixelated`. No external art,
nothing to license.
"""

from __future__ import annotations

import pathlib

from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parents[2]
OUT = ROOT / "website" / "assets"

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
BOARD_A = (241, 235, 221)
BOARD_B = (120, 168, 96)


def canvas(w: int, h: int, fill=BG) -> Image.Image:
    return Image.new("RGBA", (w, h), fill + (255,))


def px(im: Image.Image, x: int, y: int, c) -> None:
    if 0 <= x < im.width and 0 <= y < im.height:
        im.putpixel((x, y), c + (255,) if len(c) == 3 else c)


def box(im: Image.Image, x: int, y: int, w: int, h: int, c) -> None:
    for yy in range(y, y + h):
        for xx in range(x, x + w):
            px(im, xx, yy, c)


def frame(im: Image.Image, x: int, y: int, w: int, h: int, c) -> None:
    for xx in range(x, x + w):
        px(im, xx, y, c)
        px(im, xx, y + h - 1, c)
    for yy in range(y, y + h):
        px(im, x, yy, c)
        px(im, x + w - 1, yy, c)


def mask(im: Image.Image, x: int, y: int, rows, unit: int, c) -> None:
    """Stamp a character mask: 'X' paints, '.' skips."""
    for ry, row in enumerate(rows):
        for rx, ch in enumerate(row):
            if ch == "X":
                box(im, x + rx * unit, y + ry * unit, unit, unit, c)


def dither(im: Image.Image, x: int, y: int, w: int, h: int, c, step=3) -> None:
    for yy in range(y, y + h):
        for xx in range(x, x + w):
            if (xx + yy) % step == 0:
                px(im, xx, yy, c)


def write(im: Image.Image, name: str) -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    im.save(OUT / name, optimize=True)
    print("wrote", name, im.size)


# ---------------------------------------------------------------- logo / icon

def logo(size: int = 64) -> Image.Image:
    """Chunky 'B' mark: lime spine, cream bowls."""
    im = canvas(size, size, BG)
    s = size // 8  # 8px module
    frame(im, 0, 0, size, size, LINE)
    # Spine.
    box(im, s, s, s, 6 * s, LIME)
    # Upper bowl.
    box(im, 2 * s, s, 3 * s, s, CREAM)
    box(im, 4 * s, 2 * s, s, s, CREAM)
    box(im, 2 * s, 3 * s, 3 * s, s, CREAM)
    # Lower bowl.
    box(im, 2 * s, 4 * s, 2 * s, s, CREAM)
    box(im, 4 * s, 5 * s, s, s, CREAM)
    box(im, 2 * s, 6 * s, 3 * s, s, CREAM)
    # Counters (holes).
    box(im, 3 * s, 2 * s, s, s, BG)
    box(im, 3 * s, 5 * s, s, s, BG)
    return im


def favicon() -> Image.Image:
    im = canvas(16, 16, BG)
    box(im, 2, 1, 4, 14, LIME)
    box(im, 4, 1, 9, 6, CREAM)
    box(im, 4, 9, 9, 6, CREAM)
    box(im, 6, 3, 4, 2, BG)
    box(im, 6, 11, 4, 2, BG)
    return im


# ---------------------------------------------------------------- console art

def console_art() -> Image.Image:
    """A handheld with the launcher on its screen, drawn at 160x120."""
    im = canvas(160, 120, BG)

    # Shadow block, offset like a sprite.
    box(im, 26, 14, 116, 88, DARK)

    # Cream shell + inner bezel.
    box(im, 20, 8, 116, 88, CREAM)
    frame(im, 20, 8, 116, 88, DARK)
    box(im, 26, 14, 104, 76, PANEL2)
    frame(im, 26, 14, 104, 76, DARK)

    # Screen: the launcher itself.
    box(im, 32, 20, 72, 44, DARK)
    frame(im, 31, 19, 74, 46, LINE)

    # Sidebar with a lit first entry.
    box(im, 34, 22, 18, 40, PANEL)
    box(im, 35, 23, 16, 6, LIME)
    for i in range(4):
        y = 32 + i * 7
        box(im, 36, y, 14, 5, PANEL2)
        if i == 0:
            box(im, 36, y, 14, 5, LINE)

    # Cover grid, 3 x 2.
    colours = [PINK, LIME, CYAN, CREAM, PINK, LIME]
    for row in range(2):
        for col in range(3):
            x = 55 + col * 16
            y = 22 + row * 21
            box(im, x, y, 14, 18, PANEL2)
            box(im, x + 2, y + 2, 10, 9, colours[row * 3 + col])
            box(im, x + 2, y + 13, 8, 2, LINE)
            frame(im, x, y, 14, 18, LINE)

    # D-pad, in the shell below the screen.
    box(im, 34, 78, 20, 6, PANEL)
    box(im, 41, 71, 6, 20, PANEL)
    frame(im, 34, 78, 20, 6, DARK)
    frame(im, 41, 71, 6, 20, DARK)

    # Two face buttons.
    for bx, col in ((104, PINK), (120, LIME)):
        box(im, bx, 78, 11, 11, col)
        frame(im, bx, 78, 11, 11, DARK)

    # Speaker slots.
    for i in range(3):
        box(im, 92 + i * 4, 82, 2, 6, LINE)
    return im


# ---------------------------------------------------------------- game covers

# A knight facing left: ears top-right, muzzle at the left, wide base.
KNIGHT = [
    "......XX..",
    ".....XXXX.",
    ".....XXXXX",
    "...XXXXXXX",
    "..XXXXXXXX",
    ".XXXXXXXXX",
    "XXX.XXXXXX",
    "XX..XXXXXX",
    ".....XXXXX",
    ".....XXXXX",
    "....XXXXXX",
    "...XXXXXXX",
    "..XXXXXXXX",
    ".XXXXXXXXX",
]


def dilate(rows):
    """Grow a character mask by one cell in every direction."""
    h = len(rows)
    w = len(rows[0])
    out = []
    for y in range(h + 2):
        line = []
        for x in range(w + 2):
            hit = "."
            for dy in (-1, 0, 1):
                for dx in (-1, 0, 1):
                    sy, sx = y - 1 + dy, x - 1 + dx
                    if 0 <= sy < h and 0 <= sx < w and rows[sy][sx] == "X":
                        hit = "X"
            line.append(hit)
        out.append("".join(line))
    return out


def cover_chess() -> Image.Image:
    im = canvas(64, 48, PANEL)
    # Board fills the left 48px, 6px a square.
    for r in range(8):
        for c in range(8):
            box(im, c * 6, r * 6, 6, 6, BOARD_A if (r + c) % 2 == 0 else BOARD_B)
    # Dark strip on the right with a lime rule, like a score panel.
    box(im, 48, 0, 16, 48, PANEL2)
    box(im, 50, 4, 12, 2, LIME)
    box(im, 50, 10, 12, 2, LINE)
    box(im, 50, 16, 8, 2, LINE)
    box(im, 50, 30, 12, 2, LINE)
    box(im, 50, 36, 9, 2, LINE)
    # Knight: cream halo (dilated mask), then the dark body on top.
    mask(im, 9, 6, dilate(KNIGHT), 2, CREAM)
    mask(im, 11, 8, KNIGHT, 2, DARK)
    box(im, 21, 20, 2, 2, CREAM)
    frame(im, 0, 0, 64, 48, LINE)
    return im


def cover_garden() -> Image.Image:
    im = canvas(64, 48, (30, 44, 38))
    # Sky bands.
    box(im, 0, 0, 64, 12, (36, 56, 46))
    dither(im, 0, 0, 64, 12, (48, 72, 56), 4)
    # Sun.
    box(im, 50, 4, 8, 8, (250, 226, 120))
    frame(im, 49, 3, 10, 10, (60, 72, 48))
    # Soil.
    box(im, 0, 30, 64, 18, (78, 54, 38))
    box(im, 0, 30, 64, 2, (98, 68, 46))
    # Beds with sprouts.
    for i in range(4):
        x = 3 + i * 15
        box(im, x, 32, 12, 14, (96, 66, 44))
        box(im, x, 32, 12, 2, (72, 48, 32))
        sx = x + 5
        box(im, sx, 22, 2, 10, (110, 168, 88))
        box(im, sx - 3, 20, 4, 3, LIME)
        box(im, sx + 1, 17, 4, 4, LIME)
    # Water drops from the top right.
    for (dx, dy) in [(44, 14), (48, 19), (40, 21)]:
        box(im, dx, dy, 2, 3, CYAN)
        px(im, dx, dy - 1, CYAN)
    frame(im, 0, 0, 64, 48, LINE)
    return im


def cover_dodger() -> Image.Image:
    im = canvas(64, 48, (17, 21, 33))
    # Distant star field, dim.
    for (x, y) in [(5, 5), (18, 9), (30, 4), (52, 7), (59, 17), (9, 24), (22, 30), (48, 28), (57, 40), (12, 41)]:
        px(im, x, y, (44, 52, 70))
    # Falling stars, two colors, in the top half.
    stars = [(14, 8), (34, 12), (48, 6), (44, 18), (26, 17), (8, 14), (38, 22), (17, 21)]
    for i, (x, y) in enumerate(stars):
        c = PINK if i % 3 == 0 else (LIME if i % 3 == 1 else CREAM)
        box(im, x, y, 2, 2, c)
        px(im, x - 1, y - 1, c)
    # Ship: arrow-shaped fighter, small cockpit, flame below.
    mask(im, 25, 29, ["...X...", "..XXX..", ".XXXXX.", "XXXXXXX", "XXXXXXX", ".XX.XX."], 2, CREAM)
    box(im, 31, 34, 2, 2, CYAN)
    box(im, 31, 43, 2, 3, PINK)
    box(im, 30, 46, 4, 1, (120, 90, 140))
    frame(im, 0, 0, 64, 48, LINE)
    return im


def cover_buster() -> Image.Image:
    im = canvas(64, 48, (24, 23, 33))
    colours = [PINK, CREAM, LIME, CYAN, CREAM]
    # Five columns of 11px brick + 1px gap keeps everything inside the frame.
    for row in range(4):
        for col in range(5):
            x = 2 + col * 12
            y = 3 + row * 6
            box(im, x, y, 11, 5, colours[(row + col) % len(colours)])
            box(im, x, y, 11, 1, CREAM + (90,) if False else CREAM)
            box(im, x, y + 4, 11, 1, DARK)
    # Paddle and ball.
    box(im, 18, 40, 28, 4, LIME)
    box(im, 18, 40, 28, 1, CREAM)
    box(im, 18, 43, 28, 1, (120, 168, 60))
    box(im, 44, 31, 3, 3, CREAM)
    frame(im, 0, 0, 64, 48, LINE)
    return im


# ---------------------------------------------------------------- patterns

def dither_tile() -> Image.Image:
    im = canvas(8, 8, BG)
    for y in range(8):
        for x in range(8):
            if (x + y) % 4 == 0:
                px(im, x, y, PANEL2)
            elif (x * 3 + y) % 9 == 0:
                px(im, x, y, PANEL)
    return im


def scanlines() -> Image.Image:
    im = canvas(4, 4, (0, 0, 0))
    for x in range(4):
        for y in range(4):
            px(im, x, y, (0, 0, 0) if y % 2 == 0 else (255, 255, 255, 0))
    return im


def main() -> None:
    write(logo(64), "logo.png")
    write(favicon(), "favicon.png")
    write(console_art(), "console.png")
    write(cover_chess(), "cover_chess.png")
    write(cover_garden(), "cover_garden.png")
    write(cover_dodger(), "cover_dodger.png")
    write(cover_buster(), "cover_buster.png")
    write(dither_tile(), "dither.png")


if __name__ == "__main__":
    main()
