"""Cheap sanity checks for the static site: balanced CSS braces, tag balance,
and that every local asset referenced exists."""
import pathlib
import re
import sys

SITE = pathlib.Path(r"C:\Users\rafal\Desktop\Bravo\website")
html = (SITE / "index.html").read_text(encoding="utf-8")
css = (SITE / "styles.css").read_text(encoding="utf-8")

problems = []

# CSS braces, ignoring those inside strings/comments (none here).
depth = 0
for i, ch in enumerate(css):
    if ch == "{":
        depth += 1
    elif ch == "}":
        depth -= 1
        if depth < 0:
            problems.append(f"css: stray }} at {i}")
            break
if depth != 0:
    problems.append(f"css: brace depth {depth} at EOF")

# Tags we open/close as pairs.
VOID = {"img", "br", "meta", "link", "input", "hr", "source"}
stack = []
for m in re.finditer(r"<(/?)([a-zA-Z][a-zA-Z0-9]*)([^>]*)>", html):
    closing, name, rest = m.group(1), m.group(2).lower(), m.group(3)
    if name in VOID or rest.rstrip().endswith("/"):
        continue
    if closing:
        if not stack or stack[-1] != name:
            problems.append(f"html: unexpected </{name}> (open: {stack[-3:]})")
            break
        stack.pop()
    else:
        stack.append(name)
if stack:
    problems.append(f"html: unclosed {stack}")

# Local references exist.
for m in re.finditer(r'(?:href|src)="([^"#][^"]*)"', html):
    ref = m.group(1)
    if ref.startswith(("http:", "https:", "mailto:")):
        continue
    if not (SITE / ref).exists():
        problems.append(f"missing asset: {ref}")

# Fonts referenced by CSS.
for m in re.finditer(r'url\("([^"]+)"\)', css):
    if not (SITE / m.group(1)).exists():
        problems.append(f"css missing: {m.group(1)}")

# Non-ASCII left in pixel-font contexts is a fallback-glyph risk.
for ch in set(html):
    if ord(ch) > 127:
        problems.append(f"non-ascii char in html: {ch!r} U+{ord(ch):04X}")

print("\n".join(problems) if problems else "all checks passed")
sys.exit(1 if problems else 0)
