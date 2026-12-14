#!/usr/bin/env python3
"""Simple Chess assets — 12x12 indexed pieces, 64x80 cover, small WAVs.

Run: python tools/make_chess_assets.py
Everything is indexed color (Aseprite-compatible): the sprites sheet stores
palette indices, so the shipped palette.json is the only source of color.
"""
import json
import math
import struct
import zlib
from pathlib import Path

from PIL import Image, ImageDraw

HERE = Path(__file__).resolve().parent.parent
GAME = HERE / "examples" / "simple_chess"
ASSETS = GAME / "assets"
S = 12

# 48 colors: 16 brand colors, then board/piece/UI tones. The loader pads the
# rest of the 256-entry palette with the built-in color ramp.
PALETTE = [
    "#171A21", "#F1EBDD", "#B7F34C", "#FF5C8D", "#3B82F6", "#F59E0B",
    "#22C55E", "#A855F7", "#EF4444", "#14B8A6", "#E8B41C", "#EC4899",
    "#6B7280", "#0F172A", "#FFFFFF", "#000000",
    "#EEF2D6",  # 16 light square
    "#739552",  # 17 dark square
    "#F7EC9E",  # 18 last move
    "#FF6B6B",  # 19 check
    "#B7F34C",  # 20 cursor
    "#4B6B33",  # 21 legal dot on light
    "#26301C",  # 22 board frame
    "#1F242B",  # 23 panel bg
    "#303740",  # 24 panel line
    "#9AA3B2",  # 25 dim text
    "#E4E9F2",  # 26 bright text
    "#FF9F43",  # 27 thinking
    "#6EE7B7",  # 28 good
    "#FCA5A5",  # 29 bad
    "#FDE68A",  # 30 hint
    "#93C5FD",  # 31 info
    "#FFFFFF",  # 32 white piece
    "#DCE0E8",  # 33 white shade
    "#B4BAC6",  # 34 white deep
    "#4A4F59",  # 35 black piece
    "#343841",  # 36 black shade
    "#20232A",  # 37 black deep
    "#101216",  # 38 piece outline
    "#C9A227",  # 39 gold
    "#8A6A1F",  # 40 gold shade
    "#2E3625",  # 41 menu bar
    "#4B5563",  # 42 menu line
    "#A7F3D0",  # 43 win
    "#FECACA",  # 44 loss
    "#C7D2FE",  # 45 draw
    "#F5D0A9",  # 46 wood light
    "#7A5230",  # 47 wood dark
]

WHITE = (32, 33, 14, 38)   # fill, shade, highlight, outline
# Black pieces get a light rim: on the dark green squares a dark silhouette
# would otherwise vanish, and the rim is the classic chess.com look.
BLACK = (37, 38, 35, 34)

ART = {
    "p": [
        "............",
        "....####....",
        "...######...",
        "...######...",
        "....####....",
        "...######...",
        "..########..",
        "..########..",
        "..########..",
        ".##########.",
        ".##########.",
        "............",
    ],
    "n": [
        "............",
        "....##......",
        "....###.....",
        "...#####....",
        "...####o##..",
        "...########.",
        "....#######.",
        "....#####...",
        "....#####...",
        "...#######..",
        "..#########.",
        "............",
    ],
    "b": [
        "............",
        "......##....",
        ".....####...",
        "......##....",
        ".....####...",
        "....######..",
        "....######..",
        "...########.",
        "..########..",
        "..########..",
        "............",
        "............",
    ],
    "r": [
        "............",
        ".##.##.##...",
        ".########...",
        ".########...",
        "..######....",
        "..######....",
        "..######....",
        "..######....",
        ".########...",
        ".########...",
        "............",
        "............",
    ],
    "q": [
        "............",
        ".#.#.#.#.#..",
        ".#########..",
        ".#########..",
        "..#######...",
        "...#####....",
        "..#######...",
        "..#######...",
        "..#######...",
        ".#########..",
        ".#########..",
        "............",
    ],
    "k": [
        ".....##.....",
        "....####....",
        ".....##.....",
        "...######...",
        "..########..",
        "..########..",
        "..########..",
        "..########..",
        ".##########.",
        ".##########.",
        "............",
        "............",
    ],
}


def mask_of(kind):
    rows = ART[kind]
    assert len(rows) == S, (kind, len(rows))
    grid = [[0] * S for _ in range(S)]
    for y, row in enumerate(rows):
        assert len(row) == S, (kind, y, len(row))
        for x, ch in enumerate(row):
            if ch == "#":
                grid[y][x] = 1
            elif ch == "o":
                grid[y][x] = 2   # eye / detail, painted with the outline color
    return grid


def shade(grid, tones):
    fill, shade_c, highlight, outline = tones
    out = [[0] * S for _ in range(S)]
    for y in range(S):
        for x in range(S):
            if grid[y][x] == 2:
                out[y][x] = outline
                continue
            if not grid[y][x]:
                # outline: transparent pixel touching the piece
                touch = False
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    nx, ny = x + dx, y + dy
                    if 0 <= nx < S and 0 <= ny < S and grid[ny][nx] == 1:
                        touch = True
                if touch:
                    out[y][x] = outline
                continue
            # Lit from above: top edges catch light, bottom edges fall into shade.
            top = y == 0 or grid[y - 1][x] != 1
            bottom = y == S - 1 or grid[y + 1][x] != 1
            if top:
                out[y][x] = highlight
            elif bottom:
                out[y][x] = shade_c
            else:
                out[y][x] = fill
    return out


def write_indexed_png(path: Path, w: int, h: int, rows, palette):
    raw = b"".join(b"\x00" + bytes(r) for r in rows)
    plte = b"".join(bytes((int(c[1:3], 16), int(c[3:5], 16), int(c[5:7], 16))) for c in palette)

    def chunk(tag: bytes, data: bytes) -> bytes:
        c = struct.pack(">I", len(data)) + tag + data
        return c + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    ihdr = struct.pack(">IIBBBBB", w, h, 8, 3, 0, 0, 0)
    png = (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"PLTE", plte) +
           chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))
    path.write_bytes(png)


def build_palette():
    ASSETS.mkdir(parents=True, exist_ok=True)
    (ASSETS / "palette.json").write_text(json.dumps(PALETTE, indent=2) + "\n")
    assert len(PALETTE) == 48


def build_sprites():
    names = ["wp", "wn", "wb", "wr", "wq", "wk", "bp", "bn", "bb", "br", "bq", "bk"]
    tiles = []
    for kind in "pnbrqk":
        tiles.append(shade(mask_of(kind), WHITE))
    for kind in "pnbrqk":
        tiles.append(shade(mask_of(kind), BLACK))
    rows = []
    for y in range(S):
        row = []
        for t in tiles:
            row.extend(t[y])
        rows.append(row)
    write_indexed_png(ASSETS / "sprites.png", S * len(tiles), S, rows, PALETTE)
    sprites = {name: {"x": i * S, "y": 0, "w": S, "h": S} for i, name in enumerate(names)}
    (ASSETS / "sprites.json").write_text(
        json.dumps({"sheet": "assets/sprites.png", "transparent_index": 0,
                    "sprites": sprites}, indent=2) + "\n")


def build_cover():
    img = Image.new("P", (64, 80), 0)
    flat = []
    for c in PALETTE:
        flat += [int(c[1:3], 16), int(c[3:5], 16), int(c[5:7], 16)]
    flat += [0] * (768 - len(flat))
    img.putpalette(flat)
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, 63, 79], fill=0)
    # Board with a slight wooden border.
    d.rectangle([3, 3, 60, 76], fill=22)
    d.rectangle([6, 18, 57, 69], fill=16)
    for r in range(8):
        for c in range(8):
            if (r + c) % 2:
                d.rectangle([6 + c * 6, 18 + r * 6, 11 + c * 6, 23 + r * 6], fill=17)
    # Gold title band and a single knight silhouette.
    d.rectangle([6, 7, 57, 9], fill=39)
    d.rectangle([6, 12, 38, 13], fill=39)
    d.rectangle([6, 72, 57, 73], fill=39)
    knight = [
        (30, 34), (34, 33), (38, 35), (40, 39), (39, 44), (43, 48),
        (41, 54), (34, 55), (30, 49), (31, 44), (34, 40), (33, 36),
    ]
    d.polygon(knight, fill=14)
    d.polygon([(32, 52), (42, 52), (43, 56), (31, 56)], fill=14)
    d.rectangle([28, 57, 46, 60], fill=33)
    img.save(ASSETS / "cover.png", optimize=False)


def build_audio():
    rate = 22050

    def wav(parts, vol=7000):
        data = b""
        for freq, secs, shape in parts:
            n = int(rate * secs)
            for i in range(n):
                phase = 2 * math.pi * freq * (i / rate)
                v = math.sin(phase)
                if shape == "square":
                    v = 1.0 if v >= 0 else -1.0
                fade = min(1.0, (n - i) / max(1, n // 4))
                data += struct.pack("<h", int(v * vol * fade))
        return (b"RIFF" + struct.pack("<I", 36 + len(data)) + b"WAVE" +
                b"fmt " + struct.pack("<IHHIIHH", 16, 1, 1, rate, rate * 2, 2, 16) +
                b"data" + struct.pack("<I", len(data)) + data)

    audio = ASSETS / "audio"
    audio.mkdir(parents=True, exist_ok=True)
    (audio / "move.wav").write_bytes(wav([(440, 0.045, "square")], 5000))
    (audio / "capture.wav").write_bytes(
        wav([(320, 0.04, "square"), (180, 0.07, "square")], 9000))
    (audio / "check.wav").write_bytes(wav([(880, 0.07, "sine"), (660, 0.1, "sine")], 8000))
    (audio / "win.wav").write_bytes(
        wav([(523, 0.1, "sine"), (659, 0.1, "sine"), (784, 0.16, "sine")], 8000))


def main():
    build_palette()
    build_sprites()
    build_cover()
    build_audio()
    print("OK simple_chess: palette.json, sprites.png/json, cover.png, audio")


if __name__ == "__main__":
    main()
