"""Checks the static Bravo website the way CI does (W1-W14).

- HTML: tag balance, local href/src targets exist, no non-ASCII, skip link,
  title/description/canonical/OG/twitter tags, img alt + width + height,
  no inline event handlers (the site works without JavaScript).
- CSS: balanced braces, focus-visible, prefers-reduced-motion, print styles,
  color-scheme, pixelated images, fonts exist.
- Assets: performance budget, favicon + manifest icons, OG images per page,
  sitemap.xml + robots.txt cover every page, 404.html exists.
- Releases: every hosted file has a SHA-256 in releases/sha256.txt that
  matches the file on disk, and nothing is missing or extra.
- Changelog: exists and was generated (more than one release card).

Run: python Source\\tools\\check_site.py
"""

from __future__ import annotations

import hashlib
import pathlib
import re
import sys

sys.stdout.reconfigure(encoding="utf-8")

HERE = pathlib.Path(__file__).resolve().parent
SITE = HERE.parents[1] / "website"

problems: list[str] = []
notes: list[str] = []

PAGES = ["index", "docs", "legal", "changelog", "404"]

# ------------------------------------------------------------------ budgets (W1)
BUDGET = {
    "html": 80_000,      # bytes per page
    "css": 30_000,
    "js": 8_000,
    "image": 120_000,    # any single non-release image
}

# The changelog embeds the full notes of every release, so it grows with each
# release; give it its own ceiling instead of weakening the other pages.
PAGE_BUDGET = {
    "changelog": 160_000,
}

VOID = {"img", "br", "meta", "link", "input", "hr", "source", "area", "base", "col"}


def check_html(path: pathlib.Path) -> str:
    slug = path.stem
    html = path.read_text(encoding="utf-8")
    name = path.name

    limit = PAGE_BUDGET.get(slug, BUDGET["html"])
    if len(html.encode("utf-8")) > limit:
        problems.append(f"{name}: over HTML budget ({len(html.encode('utf-8'))} bytes, limit {limit})")

    for ch in set(html):
        if ord(ch) > 127:
            problems.append(f"{name}: non-ascii char U+{ord(ch):04X} {ch!r}")
            break

    # Tags balanced.
    stack: list[str] = []
    for m in re.finditer(r"<(/?)([a-zA-Z][a-zA-Z0-9]*)([^>]*)>", html):
        closing, tag, rest = m.group(1), m.group(2).lower(), m.group(3)
        if tag in VOID or rest.rstrip().endswith("/"):
            continue
        if closing:
            if not stack or stack[-1] != tag:
                problems.append(f"{name}: unexpected </{tag}> (open: {stack[-3:]})")
                break
            stack.pop()
        else:
            stack.append(tag)
    if stack:
        problems.append(f"{name}: unclosed {stack}")

    # Local references exist.
    for m in re.finditer(r'(?:href|src)="([^"#][^"]*)"', html):
        ref = m.group(1)
        if ref.startswith(("http:", "https:", "mailto:", "data:", "#")):
            continue
        target = ref.split("#", 1)[0].split("?", 1)[0]
        if not target:
            continue
        if not (SITE / target).exists():
            problems.append(f"{name}: missing asset {ref}")

    # Anchor links on the same page point at a real id.
    ids = set(re.findall(r'\bid="([^"]+)"', html))
    for m in re.finditer(r'href="#([^"]+)"', html):
        if m.group(1) not in ids:
            problems.append(f"{name}: dead in-page anchor #{m.group(1)}")

    # Head metadata (W6).
    for tag, pattern in [
        ("<title>", r"<title>[^<]+</title>"),
        ("description", r'<meta name="description" content="[^"]+"'),
        ("canonical", r'<link rel="canonical" href="https://bravo-emu\.vercel\.app[^"]*"'),
        ("og:title", r'<meta property="og:title" content="[^"]+"'),
        ("og:description", r'<meta property="og:description" content="[^"]+"'),
        ("og:url", r'<meta property="og:url" content="https://bravo-emu\.vercel\.app[^"]*"'),
        ("og:image", r'<meta property="og:image" content="https://bravo-emu\.vercel\.app/assets/og/[a-z0-9]+\.png"'),
        ("og:image:width", r'<meta property="og:image:width" content="1200"'),
        ("og:image:height", r'<meta property="og:image:height" content="630"'),
        ("twitter:card", r'<meta name="twitter:card" content="summary_large_image"'),
        ("theme-color", r'<meta name="theme-color" content="#171A21"'),
        ("manifest", r'<link rel="manifest" href="manifest\.webmanifest"'),
        ("favicon.ico", r'<link rel="icon" href="favicon\.ico"'),
        ("apple-touch-icon", r'<link rel="apple-touch-icon" href="icons/apple-touch-icon\.png"'),
    ]:
        if not re.search(pattern, html):
            problems.append(f"{name}: missing {tag}")

    # Skip link (W10) and defer-only script (W14).
    if 'class="skip" href="#main"' not in html or 'id="main"' not in html:
        problems.append(f"{name}: missing skip link / #main")
    if re.search(r"\son[a-z]+\s*=", html):
        problems.append(f"{name}: inline event handler found (breaks no-JS reading)")
    if re.search(r"<script(?![^>]*\bsrc=)", html):
        problems.append(f"{name}: inline script found (CSP/default-src forbids it)")

    # Images: alt present (W9), dimensions for layout stability (W1).
    for m in re.finditer(r"<img\b[^>]*>", html):
        tag = m.group(0)
        alt = re.search(r'\balt="([^"]*)"', tag)
        if alt is None:
            problems.append(f"{name}: img without alt: {tag[:60]}")
        src = re.search(r'\bsrc="([^"]+)"', tag)
        if src and not re.search(r"\bwidth=\"\d+\"", tag) or (src and not re.search(r'\bheight="\d+"', tag)):
            problems.append(f"{name}: img without width/height: {tag[:60]}")

    # Code blocks carry a language label and a copy button (W8).
    for m in re.finditer(r'<div class="codeblock"[^>]*>', html):
        block = html[m.start():m.start() + 600]
        if 'class="lang"' not in block or "data-copy" not in block:
            problems.append(f"{name}: code block without language label / copy button")

    # Changelog page has release cards (W4).
    if slug == "changelog":
        cards = html.count('<article class="release"')
        if cards < 3:
            problems.append(f"{name}: expected real release cards, found {cards}")
        notes.append(f"changelog: {cards} release cards")

    return html


def check_css() -> None:
    css = (SITE / "styles.css").read_text(encoding="utf-8")
    if len(css.encode("utf-8")) > BUDGET["css"]:
        problems.append(f"styles.css: over budget ({len(css.encode('utf-8'))} bytes)")
    depth = 0
    for i, ch in enumerate(css):
        if ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth < 0:
                problems.append(f"styles.css: stray }} at {i}")
                break
    if depth != 0:
        problems.append(f"styles.css: brace depth {depth} at EOF")

    for needle, what in [
        ("image-rendering: pixelated", "pixelated images (W1)"),
        (":focus-visible", "visible focus (W10)"),
        ("@media (prefers-reduced-motion: reduce)", "reduced motion (W13)"),
        ("@media print", "print stylesheet (W7)"),
        ("color-scheme: dark", "colour-scheme declaration (W13)"),
        ("font-display: swap", "font-display swap"),
    ]:
        if needle not in css:
            problems.append(f"styles.css: missing {what}")
    for m in re.finditer(r'url\("([^"]+)"\)', css):
        if not (SITE / m.group(1)).exists():
            problems.append(f"styles.css: missing {m.group(1)}")


def check_assets() -> None:
    js = SITE / "assets" / "site.js"
    if not js.exists():
        problems.append("missing assets/site.js")
    elif js.stat().st_size > BUDGET["js"]:
        problems.append(f"site.js over budget ({js.stat().st_size} bytes)")
    elif js.read_text(encoding="utf-8").count("fetch(") or "XMLHttpRequest" in js.read_text(encoding="utf-8"):
        problems.append("site.js must not make network calls")

    for rel in ["favicon.ico", "robots.txt", "sitemap.xml", "manifest.webmanifest",
                "icons/favicon-32.png", "icons/favicon-48.png", "icons/apple-touch-icon.png",
                "icons/icon-192.png", "icons/icon-512.png", "icons/maskable-512.png"]:
        if not (SITE / rel).exists():
            problems.append(f"missing {rel}")

    # Every page has its own OG image (W6).
    for slug in PAGES:
        og_name = "home" if slug == "index" else slug
        og = SITE / "assets" / "og" / f"{og_name}.png"
        if not og.exists():
            problems.append(f"missing OG image for {slug}: {og.name}")
        elif og.stat().st_size > BUDGET["image"]:
            problems.append(f"{og.name}: over image budget")

    # Sitemap + robots cover every page (W11).
    sitemap = (SITE / "sitemap.xml").read_text(encoding="utf-8")
    for slug in ["index", "docs", "legal", "changelog"]:
        url = "https://bravo-emu.vercel.app/" + ("" if slug == "index" else slug)
        if f"<loc>{url}</loc>" not in sitemap:
            problems.append(f"sitemap.xml: missing {url}")
    if "<loc>https://bravo-emu.vercel.app/404</loc>" in sitemap:
        problems.append("sitemap.xml: 404 page must not be listed")
    robots = (SITE / "robots.txt").read_text(encoding="utf-8")
    if "Sitemap: https://bravo-emu.vercel.app/sitemap.xml" not in robots:
        problems.append("robots.txt: missing sitemap line")

    # Image budget + pixel art sanity.
    for path in SITE.rglob("*.png"):
        if "releases" in path.parts:
            continue
        if path.stat().st_size > BUDGET["image"]:
            problems.append(f"{path.relative_to(SITE)}: over image budget ({path.stat().st_size})")
    notes.append(f"images checked: {sum(1 for _ in SITE.rglob('*.png'))}")


def check_releases() -> dict[str, str]:
    relroot = SITE / "releases"
    shafile = relroot / "sha256.txt"
    if not shafile.exists():
        problems.append("missing releases/sha256.txt")
        return {}
    listed: dict[str, str] = {}
    for line in shafile.read_text(encoding="utf-8").splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        digest, _, rel = line.partition("  ")
        listed[rel.strip()] = digest.strip()
    actual: dict[str, str] = {}
    for path in sorted(relroot.rglob("*")):
        if not path.is_file() or path.suffix == ".txt":
            continue
        rel = path.relative_to(SITE).as_posix()
        h = hashlib.sha256(path.read_bytes()).hexdigest()
        actual[rel] = h
    for rel, digest in actual.items():
        if rel not in listed:
            problems.append(f"releases/sha256.txt: missing entry for {rel}")
        elif listed[rel] != digest:
            problems.append(f"releases/sha256.txt: HASH DRIFT for {rel}")
    for rel in listed:
        if rel not in actual:
            problems.append(f"releases/sha256.txt: lists a file that is not hosted: {rel}")
    notes.append(f"releases: {len(actual)} files hashed and matched")
    return actual


def check_pages_link_each_other(hashes: dict[str, str]) -> None:
    index = (SITE / "index.html").read_text(encoding="utf-8")
    # Every hosted release file is shown with its hash next to a download link (W2).
    for rel, digest in hashes.items():
        if digest not in index:
            problems.append(f"index.html: SHA-256 of {rel} is not shown next to downloads")
        name = pathlib.Path(rel).name
        if name not in index:
            problems.append(f"index.html: no download link for {name}")

    # Download policy: only the newest Bravo and BravoGE release (installer + source)
    # is hosted on the website; older packages stay on GitHub.
    cache = SITE / "releases_cache.json"
    if cache.exists():
        import json
        releases = json.loads(cache.read_text(encoding="utf-8"))
        by_repo: dict[str, list[dict]] = {}
        for r in releases:
            if r.get("repo") in ("bravo", "bravoge") and r.get("tag"):
                by_repo.setdefault(r["repo"], []).append(r)
        newest = {repo: max(rows, key=lambda r: r.get("published", ""))["tag"]
                  for repo, rows in by_repo.items() if rows}
        folders = {p.name for p in (SITE / "releases").iterdir() if p.is_dir()}
        expected = {t[1:] for t in newest.values()}
        if folders != expected:
            problems.append(f"releases: hosted folders {sorted(folders)} must be only the newest {sorted(expected)}")
        for repo, tag in newest.items():
            ver = tag[1:]
            rows = [p for p in (SITE / "releases" / ver).glob("*") if p.is_file()]
            names = " ".join(p.name for p in rows)
            prefix = "Bravo" if repo == "bravo" else "BravoGE"
            if f"{prefix}_Setup_" not in names:
                problems.append(f"releases/{ver}: missing the {prefix} installer exe")
            if f"{prefix}_Source_" not in names:
                problems.append(f"releases/{ver}: missing the {prefix} source zip")
        notes.append(f"download policy: only newest hosted ({sorted(folders)})")


def main() -> int:
    for slug in PAGES:
        path = SITE / f"{slug}.html"
        if not path.exists():
            problems.append(f"missing page {slug}.html")
            continue
        check_html(path)
    check_css()
    check_assets()
    hashes = check_releases()
    check_pages_link_each_other(hashes)

    for n in notes:
        print("ok:", n)
    if problems:
        print("\nPROBLEMS:")
        for p in problems:
            print(" -", p)
        return 1
    print("all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
