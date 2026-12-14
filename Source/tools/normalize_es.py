#!/usr/bin/env python3
"""Normalise an EasyScript file: UTF-8 without BOM, LF endings, ASCII comments."""
import pathlib
import sys

for name in sys.argv[1:]:
    p = pathlib.Path(name)
    t = p.read_bytes().decode("utf-8-sig")
    t = t.replace("\r\n", "\n").replace("\r", "\n")
    t = t.replace("\u2014", "-").replace("\u2013", "-").replace("\u2019", "'")
    p.write_bytes(t.encode("utf-8"))
    print(f"{p}: {len(t)} chars, bom={t.count(chr(0xFEFF))}, nonascii={sum(1 for c in t if ord(c) > 127)}")
