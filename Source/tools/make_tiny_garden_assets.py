#!/usr/bin/env python3
"""Generate Tiny Garden assets in Aseprite-indexed style:
 - assets/sprites.png : 24x8 indexed PNG (gardener, flower, grass tiles)
 - assets/audio/water.wav : 1s sine 'bloop' water sound
Re-run after editing this file to regenerate. (In Aseprite: draw indexed,
Export Sprite Sheet -> indexed PNG + JSON; our decoder reads that format.)
"""
import struct, zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent.parent / "examples" / "tiny_garden"

def chunk(tag: bytes, data: bytes) -> bytes:
    c = struct.pack(">I", len(data)) + tag + data
    return c + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

def write_indexed_png(path: Path, w: int, h: int, rows):
    raw = b"".join(b"\x00" + bytes(r) for r in rows)
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 3, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b"")
    path.write_bytes(png)

def gardener():
    # lime block, cream face, dark eyes (indices per palette)
    rows = [
        [2,2,2,2,2,2,2,2],
        [2,2,2,2,2,2,2,2],
        [2,1,1,2,2,1,1,2],
        [2,1,15,2,2,15,1,2],
        [2,2,2,1,1,2,2,2],
        [2,6,6,6,6,6,6,2],
        [2,6,6,6,6,6,6,2],
        [2,2,2,2,2,2,2,2],
    ]
    return rows

def flower():
    return [
        [0,0,3,3,0,0,0,0],
        [0,3,3,3,3,0,0,0],
        [3,3,10,10,3,3,0,0],
        [3,3,10,10,3,3,0,0],
        [0,3,3,3,3,0,0,0],
        [0,0,3,3,0,0,0,0],
        [0,0,6,6,0,0,0,0],
        [0,6,6,0,0,0,0,0],
    ]

def grass():
    return [
        [6,6,6,6,6,6,6,6],
        [6,6,22//10,6,6,6,6,6],
        [6,6,6,6,6,6,2,6],
        [6,6,6,6,6,6,6,6],
        [6,6,6,2,6,6,6,6],
        [6,6,6,6,6,6,6,6],
        [6,6,2,6,6,6,6,6],
        [6,6,6,6,6,6,6,6],
    ]

def main():
    g, f, t = gardener(), flower(), grass()
    rows = [[*g[y], *f[y], *t[y]] for y in range(8)]
    out = HERE / "assets" / "sprites.png"
    out.parent.mkdir(parents=True, exist_ok=True)
    write_indexed_png(out, 24, 8, rows)
    # water.wav: descending bloop 22050 Hz mono 16-bit, 0.25s
    import math
    rate = 22050
    frames = rate // 4
    data = b""
    for i in range(frames):
        freq = 600 - 300 * (i / frames)
        v = int(math.sin(2 * math.pi * freq * i / rate) * 9000)
        data += struct.pack("<h", v)
    wav = (b"RIFF" + struct.pack("<I", 36 + len(data)) + b"WAVE" +
           b"fmt " + struct.pack("<IHHIIHH", 16, 1, 1, rate, rate * 2, 2, 16) +
           b"data" + struct.pack("<I", len(data)) + data)
    (HERE / "assets" / "audio").mkdir(parents=True, exist_ok=True)
    (HERE / "assets" / "audio" / "water.wav").write_bytes(wav)
    # bloom.wav: pleasant two-note chime; reset.wav: short low thud
    def tone(freq_fn, secs, vol=9000):
        fr = int(rate * secs); out = b""
        for i in range(fr):
            v = int(math.sin(2 * math.pi * freq_fn(i / fr) * i / rate) * vol)
            out += struct.pack("<h", v)
        return (b"RIFF" + struct.pack("<I", 36 + len(out)) + b"WAVE" +
                b"fmt " + struct.pack("<IHHIIHH", 16, 1, 1, rate, rate * 2, 2, 16) +
                b"data" + struct.pack("<I", len(out)) + out)
    (HERE / "assets" / "audio" / "bloom.wav").write_bytes(
        tone(lambda t: 660 if t < 0.5 else 990, 0.35))
    (HERE / "assets" / "audio" / "reset.wav").write_bytes(
        tone(lambda t: 180, 0.15, vol=7000))
    print("OK sprites.png + water/bloom/reset.wav")

if __name__ == "__main__":
    main()
