#!/usr/bin/env python3
"""Replace the first line of a file (mojibake cleanup helper)."""
import pathlib
import sys

p = pathlib.Path(sys.argv[1])
first = sys.argv[2]
t = p.read_text(encoding="utf-8", errors="replace").split("\n")
t[0] = first
p.write_text("\n".join(t), encoding="utf-8")
print("first line:", t[0], "| nonascii:", sum(1 for c in "\n".join(t) if ord(c) > 127))
