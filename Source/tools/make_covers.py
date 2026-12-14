#!/usr/bin/env python3
"""Generate 64x80 indexed cover art for the bundled Bravo demo games.

Covers are 8-bit indexed PNGs (color type 3) using the game's palette.json,
exactly what the runtime's cover loader expects.
"""
import json
from pathlib import Path
from PIL import Image, ImageDraw

HERE = Path(__file__).resolve().parent.parent
GAMES = HERE / "examples"


def palette_for(game_dir: Path):
    colors = json.loads((game_dir / "assets" / "palette.json").read_text())
    pal = []
    for c in colors:
        c = c.lstrip("#")
        pal += [int(c[0:2], 16), int(c[2:4], 16), int(c[4:6], 16)]
    pal += [0] * (768 - len(pal))
    return pal


def save_indexed(img, game_dir: Path, name: str):
    img = img.convert("P")
    img.putpalette(palette_for(game_dir))
    (game_dir / "assets").mkdir(parents=True, exist_ok=True)
    out = game_dir / "assets" / "cover.png"
    img.save(out, optimize=False)
    print(f"{name}: {out.relative_to(HERE)}")


def tiny_garden(d: ImageDraw):
    d.rectangle([0, 0, 63, 79], fill=13)
    d.rectangle([0, 0, 63, 30], fill=0)
    d.ellipse([38, 8, 54, 24], fill=10)             # sun
    d.ellipse([41, 11, 51, 21], fill=10)
    d.rectangle([4, 18, 16, 21], fill=12)            # clouds
    d.rectangle([8, 16, 14, 18], fill=12)
    d.rectangle([46, 30, 63, 34], fill=12)
    d.polygon([(0, 34), (18, 26), (38, 36), (50, 30), (63, 34), (63, 48), (0, 48)], fill=6)
    d.rectangle([0, 46, 63, 79], fill=0)
    d.polygon([(0, 52), (22, 46), (44, 54), (63, 48), (63, 66), (0, 66)], fill=6)
    # flowers
    for fx, fy, petal in ((12, 54, 3), (34, 50, 10), (52, 58, 3), (22, 66, 2), (44, 68, 10)):
        d.rectangle([fx, fy, fx + 1, fy + 9], fill=6)
        d.ellipse([fx - 3, fy - 4, fx + 4, fy + 3], fill=petal)
        d.rectangle([fx - 1, fy - 1, fx + 2, fy + 2], fill=10)
    d.rectangle([0, 0, 63, 79], outline=12)


def star_dodger(d: ImageDraw):
    d.rectangle([0, 0, 63, 79], fill=13)
    d.rectangle([0, 0, 63, 18], fill=0)
    stars = [(6, 8), (19, 4), (33, 12), (47, 6), (58, 15), (12, 28), (26, 22),
             (50, 30), (4, 40), (60, 46), (16, 50), (38, 42), (55, 60), (8, 66)]
    for i, (x, y) in enumerate(stars):
        d.point((x, y), fill=1 if i % 2 else 12)
    d.ellipse([40, 20, 62, 42], fill=7)               # planet
    d.ellipse([44, 24, 54, 30], fill=12)
    d.ellipse([36, 28, 66, 36], outline=5)            # ring
    # enemies
    for x, y in ((10, 36), (30, 28), (46, 44)):
        d.rectangle([x, y, x + 9, y + 6], fill=3)
        d.point((x + 2, y + 2), fill=1)
        d.point((x + 7, y + 2), fill=1)
        d.rectangle([x + 3, y + 6, x + 6, y + 7], fill=8)
    # player ship + lasers
    d.polygon([(32, 60), (24, 72), (40, 72)], fill=2)
    d.rectangle([30, 56, 33, 63], fill=1)
    d.rectangle([31, 72, 32, 76], fill=5)
    d.rectangle([24, 73, 25, 78], fill=5)
    d.rectangle([38, 73, 39, 78], fill=5)
    d.rectangle([28, 48, 28, 54], fill=1)
    d.rectangle([35, 46, 35, 52], fill=1)
    d.rectangle([0, 0, 63, 79], outline=12)


def brick_buster(d: ImageDraw):
    d.rectangle([0, 0, 63, 79], fill=0)
    d.rectangle([2, 2, 61, 77], outline=12)
    colors = [8, 3, 5, 4]
    for row in range(4):
        for col in range(6):
            x = 5 + col * 9
            y = 9 + row * 7
            d.rectangle([x, y, x + 7, y + 5], fill=colors[row])
            d.point((x + 1, y + 1), fill=1)
    d.rectangle([22, 66, 42, 70], fill=2)
    d.ellipse([29, 58, 34, 63], fill=1)
    d.rectangle([34, 46, 34, 54], fill=12)
    d.rectangle([24, 52, 28, 52], fill=12)
    d.rectangle([0, 0, 63, 79], outline=12)


def main():
    tiny = GAMES / "tiny_garden"
    img = Image.new("P", (64, 80))
    tiny_garden(ImageDraw.Draw(img))
    save_indexed(img, tiny, "Tiny Garden")

    dodger = GAMES / "star_dodger"
    img = Image.new("P", (64, 80))
    star_dodger(ImageDraw.Draw(img))
    save_indexed(img, dodger, "Star Dodger")

    bricks = GAMES / "brick_buster"
    img = Image.new("P", (64, 80))
    brick_buster(ImageDraw.Draw(img))
    save_indexed(img, bricks, "Brick Buster")


if __name__ == "__main__":
    main()
