#!/usr/bin/env python3
"""Pack a Bravo game folder into a .brv (ZIP) package.

Usage: python tools/pack_brv.py examples/tiny_garden tiny_garden.brv
The folder must contain manifest.json (see docs/04_FORMAT_GRY_BRV.md).
"""
import sys, zipfile
from pathlib import Path

def main() -> int:
    if len(sys.argv) != 3:
        print("usage: pack_brv.py <game_dir> <output.brv>")
        return 2
    src = Path(sys.argv[1]); out = Path(sys.argv[2])
    if not (src / "manifest.json").exists():
        print(f"Blad: brak manifest.json w {src}")
        return 1
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        for p in sorted(src.rglob("*")):
            if p.is_file():
                z.write(p, p.relative_to(src).as_posix())
    print(f"OK: {out} ({out.stat().st_size} B)")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
