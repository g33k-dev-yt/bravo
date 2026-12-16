"""Builds the static Bravo website from real data.

- Pages: index, docs, legal, changelog, 404 (all plain HTML, readable without JS).
- Downloads: SHA-256 of every hosted release file, checked against the digest
  GitHub reports for the matching release asset (drift = non-zero exit).
- changelog.html: rendered from the real GitHub release notes of the bravo,
  bravoge and easy-code repositories (falls back to
  website/releases_cache.json offline).
- sitemap.xml, robots.txt, manifest.webmanifest, releases/sha256.txt.

Run from anywhere:

    python Source\\tools\\build_site.py            # build + drift check
    python Source\\tools\\build_site.py --offline  # use the cached releases only
"""

from __future__ import annotations

import datetime
import hashlib
import html
import json
import pathlib
import re
import subprocess
import sys

sys.stdout.reconfigure(encoding="utf-8")

HERE = pathlib.Path(__file__).resolve().parent
SITE = HERE.parents[1] / "website"
CACHE = SITE / "releases_cache.json"
BASE_URL = "https://bravo-emu.vercel.app"
REPOS = ["bravo", "bravoge", "easy-code"]

# Which GitHub release each hosted folder belongs to.
FOLDER_RELEASE = {
    "0.1.0": ("bravo", "v0.1.0"),
    "0.1.1-beta": ("bravo", "v0.1.1-beta"),
    "0.1.2-beta": ("bravo", "v0.1.2-beta"),
    "beta_1.0.0": ("bravo", "v1.0.0-beta"),
    "0.2.1-beta": ("bravoge", "v0.2.1-beta"),
    "0.3.0-beta": ("bravoge", "v0.3.0-beta"),
    "0.3.1-beta": ("bravoge", "v0.3.1-beta"),
    "0.3.2-beta": ("bravoge", "v0.3.2-beta"),
    "easycode-0.1.0-beta": ("easy-code", "v0.1.0-beta"),
    "easycode-0.1.1-beta": ("easy-code", "v0.1.1-beta"),
}

OFFLINE = "--offline" in sys.argv

problems: list[str] = []


def esc(s: str) -> str:
    return html.escape(s, quote=True)


def ascii_fold(s: str) -> str:
    table = {
        "\u2192": "->", "\u2190": "<-", "\u2013": "-", "\u2014": "-", "\u00d7": "x",
        "\u2018": "'", "\u2019": "'", "\u201c": '"', "\u201d": '"', "\u2022": "-",
        "\u2026": "...", "\u00a0": " ", "\u00a9": "(c)", "\u00a7": "sec.",
        "\u0105": "a", "\u0107": "c", "\u0119": "e", "\u0142": "l", "\u0144": "n",
        "\u00f3": "o", "\u015b": "s", "\u017a": "z", "\u017c": "z",
        "\u0104": "A", "\u0106": "C", "\u0118": "E", "\u0141": "L", "\u0143": "N",
        "\u00d3": "O", "\u015a": "S", "\u0179": "Z", "\u017b": "Z",
        "\u00df": "ss", "\u00b7": "-", "\u00bb": ">>", "\u00ab": "<<",
    }
    for k, v in table.items():
        s = s.replace(k, v)
    return s.encode("ascii", "ignore").decode("ascii")


# ------------------------------------------------------------------ releases

def fetch_releases() -> list[dict]:
    all_rel: list[dict] = []
    ok = True
    if not OFFLINE:
        for repo in REPOS:
            try:
                out = subprocess.run(
                    ["gh", "api", f"repos/g33k-dev-yt/{repo}/releases"],
                    capture_output=True, text=True, encoding="utf-8", check=True, timeout=60,
                ).stdout
                data = json.loads(out)
                for r in data:
                    r["_repo"] = repo
                    assets = []
                    for a in r.get("assets", []):
                        assets.append({
                            "name": a.get("name", ""),
                            "size": a.get("size", 0),
                            "digest": a.get("digest") or "",
                            "url": a.get("browser_download_url", ""),
                        })
                    r["assets"] = assets
                    all_rel.append(r)
            except Exception as e:  # noqa: BLE001
                print("gh api failed for", repo, ":", e)
                ok = False
                break
    if ok and all_rel:
        slim = []
        for r in all_rel:
            slim.append({
                "repo": r["_repo"], "tag": r.get("tag_name", ""), "name": r.get("name", ""),
                "body": r.get("body", "") or "", "prerelease": bool(r.get("prerelease")),
                "published": r.get("published_at", ""), "url": r.get("html_url", ""),
                "assets": r.get("assets", []),
            })
        CACHE.write_text(json.dumps(slim, indent=1), encoding="utf-8")
        return slim
    if CACHE.exists():
        print("using cached release data:", CACHE.name)
        return json.loads(CACHE.read_text(encoding="utf-8"))
    problems.append("no release data (gh failed and no cache)")
    return []


# --------------------------------------------------------------------- hashes

def sha256_file(path: pathlib.Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def collect_hashes(releases: list[dict]) -> dict[str, str]:
    """relpath -> sha256 for every file under website/releases (excluding .txt)."""
    relroot = SITE / "releases"
    hashes: dict[str, str] = {}
    assets_by_release = {(r["repo"], r["tag"]): {a["name"]: a for a in r["assets"]}
                         for r in releases}
    lines = []
    for path in sorted(relroot.rglob("*")):
        if not path.is_file():
            continue
        rel = path.relative_to(SITE).as_posix()
        if path.suffix == ".txt":
            continue
        digest = sha256_file(path)
        hashes[rel] = digest
        lines.append(f"{digest}  {rel}")
        folder = path.relative_to(relroot).parts[0]
        release = FOLDER_RELEASE.get(folder)
        if not release:
            problems.append(f"hash: no release mapped for folder {folder}")
            continue
        assets = assets_by_release.get(release)
        if assets is None:
            problems.append(f"hash: release {release} not found for {rel}")
            continue
        asset = assets.get(path.name)
        if asset is None and "-beta" in path.stem:
            asset = assets.get(path.stem.replace("-beta", "") + path.suffix)
        if asset is None:
            problems.append(f"hash: {rel} has no matching asset in {release[1]}")
            continue
        gh_digest = asset.get("digest", "")
        if gh_digest.startswith("sha256:") and gh_digest[7:] != digest:
            problems.append(f"hash DRIFT: {rel} local {digest[:12]} != GitHub {gh_digest[7:19]}")
        if asset.get("size") and asset["size"] != path.stat().st_size:
            problems.append(f"hash DRIFT: {rel} size differs from GitHub release asset")
    (relroot / "sha256.txt").write_text(
        "# SHA-256 of every file hosted under /releases/ (verified against the GitHub release assets)\n"
        + "\n".join(lines) + "\n", encoding="utf-8")
    print(f"hashes: {len(hashes)} hosted files checked against GitHub release digests")
    return hashes


# ----------------------------------------------------------- markdown -> html

def inline_md(s: str) -> str:
    s = ascii_fold(s)
    parts = re.split(r"(`[^`]+`)", s)
    out = []
    for p in parts:
        if len(p) > 1 and p.startswith("`") and p.endswith("`"):
            out.append("<code>" + esc(p[1:-1]) + "</code>")
            continue
        t = esc(p)
        t = re.sub(r"\*\*(.+?)\*\*", r"<b>\1</b>", t)
        t = re.sub(r"(?<!\*)\*(?!\*)(.+?)(?<!\*)\*(?!\*)", r"<i>\1</i>", t)

        def link(m):
            text, url = m.group(1), m.group(2)
            url = ascii_fold(url)
            if url.startswith("http"):
                return f'<a href="{url}" target="_blank" rel="noopener">{text}</a>'
            return f'<a href="{url}">{text}</a>'

        t = re.sub(r"\[([^\]]+)\]\(([^)]+)\)", link, t)
        out.append(t)
    return "".join(out)


IMAGE_ROOT_MAP = {"docs/screenshots/": "assets/bravoge/"}


def map_image(path: str) -> str | None:
    path = path.strip()
    for prefix, repl in IMAGE_ROOT_MAP.items():
        if path.startswith(prefix):
            cand = repl + path[len(prefix):]
            if (SITE / cand).exists():
                return cand
    if (SITE / path).exists():
        return path
    return None


def md_to_html(body: str) -> str:
    lines = ascii_fold(body).replace("\r\n", "\n").split("\n")
    out: list[str] = []
    i = 0
    n = len(lines)

    def is_block_start(line: str) -> bool:
        s = line.strip()
        return (not s or s.startswith("```") or s.startswith("#") or s == "---"
                or s.startswith("|") or s.startswith("> ")
                or re.match(r"^\s*[-*] ", line) is not None
                or re.match(r"^\s*\d+\. ", line) is not None
                or re.match(r"^!\[[^\]]*\]\([^)]+\)", s) is not None)

    while i < n:
        line = lines[i]
        stripped = line.strip()
        if not stripped:
            i += 1
            continue
        if stripped.startswith("```"):
            i += 1
            code = []
            while i < n and not lines[i].strip().startswith("```"):
                code.append(lines[i])
                i += 1
            i += 1
            out.append("<pre>" + esc("\n".join(code)) + "</pre>")
            continue
        m = re.match(r"^(#{1,4})\s+(.*)$", stripped)
        if m:
            level = {1: 2, 2: 3, 3: 4, 4: 4}[len(m.group(1))]
            out.append(f"<h{level}>{inline_md(m.group(2).strip())}</h{level}>")
            i += 1
            continue
        if stripped == "---":
            out.append("<hr>")
            i += 1
            continue
        m = re.match(r"^!\[([^\]]*)\]\(([^)]+)\)", stripped)
        if m:
            src = map_image(m.group(2))
            if src:
                out.append(f'<img src="{esc(src)}" alt="{esc(m.group(1))}" width="1360" height="830" loading="lazy">')
            i += 1
            continue
        if stripped.startswith("|") and i + 1 < n and re.match(r"^\s*\|[\s:\-|]+\|\s*$", lines[i + 1]):
            def cells(row: str) -> list[str]:
                row = row.strip().strip("|")
                return [c.strip() for c in row.split("|")]
            header = cells(lines[i])
            i += 2
            rows = []
            while i < n and lines[i].strip().startswith("|"):
                rows.append(cells(lines[i]))
                i += 1
            t = ["<table><thead><tr>"]
            t += [f"<th>{inline_md(c)}</th>" for c in header]
            t.append("</tr></thead><tbody>")
            for r in rows:
                t.append("<tr>" + "".join(f"<td>{inline_md(c)}</td>" for c in r) + "</tr>")
            t.append("</tbody></table>")
            out.append("".join(t))
            continue
        if re.match(r"^\s*[-*] ", line):
            items = []
            while i < n and re.match(r"^\s*[-*] ", lines[i]):
                text = re.sub(r"^\s*[-*] ", "", lines[i])
                i += 1
                while i < n and lines[i].startswith("  ") and lines[i].strip() and not re.match(r"^\s*[-*] ", lines[i]):
                    text += " " + lines[i].strip()
                    i += 1
                items.append(f"<li>{inline_md(text)}</li>")
            out.append("<ul>" + "".join(items) + "</ul>")
            continue
        if re.match(r"^\s*\d+\. ", line):
            items = []
            while i < n and re.match(r"^\s*\d+\. ", lines[i]):
                text = re.sub(r"^\s*\d+\. ", "", lines[i])
                i += 1
                while i < n and lines[i].startswith("  ") and lines[i].strip() and not re.match(r"^\s*\d+\. ", lines[i]):
                    text += " " + lines[i].strip()
                    i += 1
                items.append(f"<li>{inline_md(text)}</li>")
            out.append("<ol>" + "".join(items) + "</ol>")
            continue
        if stripped.startswith("> "):
            text = []
            while i < n and lines[i].strip().startswith("> "):
                text.append(lines[i].strip()[2:])
                i += 1
            out.append("<blockquote>" + inline_md(" ".join(text)) + "</blockquote>")
            continue
        para = [stripped]
        i += 1
        while i < n and not is_block_start(lines[i]):
            para.append(lines[i].strip())
            i += 1
        out.append("<p>" + inline_md(" ".join(para)) + "</p>")
    return "\n".join(out)


# ------------------------------------------------------------------ helpers

def fmt_size(n: int) -> str:
    if n >= 1_000_000:
        return f"~ {n / 1_000_000:.1f} MB"
    if n >= 1000:
        return f"~ {n / 1000:.0f} KB"
    return f"{n} B"


def fmt_date(iso: str) -> str:
    return iso[:10] if iso else ""


NAV = """
    <nav class="nav" aria-label="Main">
      <a class="opt" href="index.html#games">Games</a>
      <a class="opt" href="index.html#bravoge">BravoGE</a>
      <a class="opt" href="index.html#easycode">Easy-Code</a>
      <a class="opt" href="index.html#engine">Engine</a>
      <a class="opt" href="docs.html">Docs</a>
      <a class="opt" href="changelog.html">Changelog</a>
      <a href="index.html#download">Download</a>
      <a href="https://github.com/g33k-dev-yt/bravo" target="_blank" rel="noopener">GitHub</a>
    </nav>"""


def layout(slug: str, title: str, desc: str, og: str, body: str) -> str:
    canonical = BASE_URL + "/" if slug == "index" else f"{BASE_URL}/{slug}"
    og_url = f"{BASE_URL}/assets/og/{og}.png"
    return f"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="dark">
<title>{esc(title)}</title>
<meta name="description" content="{esc(desc)}">
<meta name="theme-color" content="#171A21">
<link rel="canonical" href="{canonical}">
<link rel="icon" href="favicon.ico" sizes="any">
<link rel="icon" type="image/png" sizes="32x32" href="icons/favicon-32.png">
<link rel="icon" type="image/png" sizes="48x48" href="icons/favicon-48.png">
<link rel="apple-touch-icon" href="icons/apple-touch-icon.png">
<link rel="manifest" href="manifest.webmanifest">
<meta property="og:site_name" content="BRAVO">
<meta property="og:type" content="website">
<meta property="og:title" content="{esc(title)}">
<meta property="og:description" content="{esc(desc)}">
<meta property="og:url" content="{canonical}">
<meta property="og:image" content="{og_url}">
<meta property="og:image:width" content="1200">
<meta property="og:image:height" content="630">
<meta property="og:image:alt" content="Bravo pixel-art preview: {esc(og)}">
<meta name="twitter:card" content="summary_large_image">
<meta name="twitter:title" content="{esc(title)}">
<meta name="twitter:description" content="{esc(desc)}">
<meta name="twitter:image" content="{og_url}">
<link rel="stylesheet" href="styles.css">
<script src="assets/site.js" defer></script>
</head>
<body>
<a class="skip" href="#main">Skip to content</a>

<header class="site">
  <div class="wrap bar-inner">
    <a class="brand" href="index.html" aria-label="Bravo home">
      <img src="assets/logo.png" alt="" width="34" height="34">
      <span>BRAVO<b>_</b></span>
    </a>{NAV}
  </div>
</header>

<main id="main">
{body}
</main>

<footer class="site">
  <div class="wrap foot">
    <div class="who"><b>BRAVO</b><br>A Moron Bytes Game Studio Product</div>
    <nav class="footer-nav" aria-label="Footer">
      <a href="index.html#games">Games</a>
      <a href="index.html#bravoge">BravoGE</a>
      <a href="index.html#easycode">Easy-Code</a>
      <a href="index.html#download">Download</a>
      <a href="docs.html">Docs</a>
      <a href="changelog.html">Changelog</a>
      <a href="legal.html">Legal</a>
      <a href="https://github.com/g33k-dev-yt/bravo/releases" target="_blank" rel="noopener">Releases</a>
    </nav>
  </div>
  <div class="wrap legal">
    Bravo 0.1.2 Beta  |  BravoGE 0.3.2 Beta  |  Easy-Code 0.1.1 Beta  |  160x120  |  256 colours  |  EN/PL - pixel art generated for this site.
    Fonts: Press Start 2P &amp; VT323 (SIL OFL).
  </div>
</footer>

<div class="consent" id="consent" role="region" aria-label="Storage notice" hidden>
  <p>This site sets no tracking cookies and runs no analytics. Your choice here is stored only in this browser.
    Read the <a href="legal.html#cookies">cookie notice</a>.</p>
  <button type="button" data-consent="ok">OK</button>
  <button type="button" class="ghost" data-consent="essential">Essential only</button>
</div>
</body>
</html>
"""


# --------------------------------------------------------------- index page

def dl_row(name: str, note: str, href: str, rel: str, hashes: dict[str, str], dark: bool) -> str:
    h = hashes.get(rel, "")
    cls = "btn small dark" if dark else "btn small"
    return f"""      <div class="dlrow">
        <div class="nm">{name}<small>{note}</small><span class="hash">SHA-256 <code>{h}</code></span></div>
        <span class="sz">{fmt_size((SITE / rel).stat().st_size)}</span>
        <a class="{cls}" href="{href}" download>download</a>
      </div>"""


def build_index(hashes: dict[str, str]) -> str:
    rel = "releases/0.3.2-beta/"
    ge_exe = rel + "BravoGE_Setup_0.3.2-beta.exe"
    ge_zip = rel + "BravoGE_Windows_0.3.2-beta.zip"
    ecrel = "releases/easycode-0.1.1-beta/"
    ec_exe = ecrel + "EasyCode_Setup_0.1.1.exe"
    ec_zip = ecrel + "EasyCode_Windows_0.1.1.zip"
    ge031 = "releases/0.3.1-beta/"
    ge031_rows = "\n".join([
        dl_row("BravoGE installer (0.3.1 Beta)", "Rooms, UI, 3D and the G1-G14 sidequests; bundles Easy-Code 0.1.0 Beta", ge031 + "BravoGE_Setup_0.3.1-beta.exe", ge031 + "BravoGE_Setup_0.3.1-beta.exe", hashes, True),
        dl_row("BravoGE portable (0.3.1 Beta)", "zip  |  unzip and run BravoGE.exe or EasyCode.exe", ge031 + "BravoGE_Windows_0.3.1-beta.zip", ge031 + "BravoGE_Windows_0.3.1-beta.zip", hashes, True),
    ])
    ec010 = "releases/easycode-0.1.0-beta/"
    ec010_rows = "\n".join([
        dl_row("Easy-Code installer (0.1.0 Beta)", "first standalone release: live lint, Format Document, Check and Run", ec010 + "EasyCode_Setup_0.1.0.exe", ec010 + "EasyCode_Setup_0.1.0.exe", hashes, True),
        dl_row("Easy-Code portable (0.1.0 Beta)", "zip  |  unzip the whole folder, run EasyCode.exe", ec010 + "EasyCode_Windows_0.1.0.zip", ec010 + "EasyCode_Windows_0.1.0.zip", hashes, True),
    ])
    ge030 = "releases/0.3.0-beta/"
    ge030_rows = "\n".join([
        dl_row("BravoGE installer (0.3.0 Beta)", "rooms, UI, 3D and the G1-G14 sidequests", ge030 + "BravoGE_Setup_0.3.0-beta.exe", ge030 + "BravoGE_Setup_0.3.0-beta.exe", hashes, True),
        dl_row("BravoGE portable (0.3.0 Beta)", "zip  |  unzip and run BravoGE.exe", ge030 + "BravoGE_Windows_0.3.0-beta.zip", ge030 + "BravoGE_Windows_0.3.0-beta.zip", hashes, True),
    ])
    ge021 = "releases/0.2.1-beta/"
    ge021_rows = "\n".join([
        dl_row("BravoGE installer (0.2.1 Beta)", "scene view, 4x Scene view, objects, script shelf, Inspector, console", ge021 + "BravoGE_Setup_0.2.1-beta.exe", ge021 + "BravoGE_Setup_0.2.1-beta.exe", hashes, True),
        dl_row("BravoGE portable (0.2.1 Beta)", "zip  |  unzip and run BravoGE.exe", ge021 + "BravoGE_Windows_0.2.1-beta.zip", ge021 + "BravoGE_Windows_0.2.1-beta.zip", hashes, True),
    ])
    b = "releases/0.1.2-beta/"
    b_exe = b + "Bravo_Setup_0.1.2.exe"
    b_zip = b + "Bravo_Windows_portable_0.1.2.zip"
    b_r36s = b + "Bravo_R36S_0.1.2.zip"
    b_src = b + "Bravo_Source_0.1.2.zip"
    b011 = "releases/0.1.1-beta/"
    b011_rows = "\n".join([
        dl_row("Windows installer (0.1.1 Beta)", "F3 overlay, screenshots, input.json, safe saves, R36S installer", b011 + "Bravo_Setup_0.1.1.exe", b011 + "Bravo_Setup_0.1.1.exe", hashes, True),
        dl_row("Windows portable (0.1.1 Beta)", "no install needed", b011 + "Bravo_Windows_portable_0.1.1.zip", b011 + "Bravo_Windows_portable_0.1.1.zip", hashes, True),
        dl_row("R36S handheld (0.1.1 Beta)", "ARM64 build with install_bravo_r36s.sh", b011 + "Bravo_R36S_0.1.1.zip", b011 + "Bravo_R36S_0.1.1.zip", hashes, True),
        dl_row("Source code (0.1.1 Beta)", "source snapshot", b011 + "Bravo_Source_0.1.1.zip", b011 + "Bravo_Source_0.1.1.zip", hashes, True),
    ])
    b010 = "releases/0.1.0/"
    b010_rows = "\n".join([
        dl_row("Windows installer (0.1.0 Beta)", "development mode, --check, --version, live log()", b010 + "Bravo_Setup_0.1.0.exe", b010 + "Bravo_Setup_0.1.0.exe", hashes, True),
        dl_row("Windows portable (0.1.0 Beta)", "no install needed", b010 + "Bravo_Windows_portable_0.1.0.zip", b010 + "Bravo_Windows_portable_0.1.0.zip", hashes, True),
        dl_row("R36S handheld (0.1.0 Beta)", "ARM64 build of 0.1.0", b010 + "Bravo_R36S_0.1.0.zip", b010 + "Bravo_R36S_0.1.0.zip", hashes, True),
        dl_row("Source code (0.1.0 Beta)", "source snapshot", b010 + "Bravo_Source_0.1.0.zip", b010 + "Bravo_Source_0.1.0.zip", hashes, True),
    ])
    old = "releases/beta_1.0.0/"
    beta_rows = "\n".join([
        dl_row("Windows installer (beta 1.0.0)", "previous beta build", old + "Bravo_Setup_beta_1.0.0.exe", old + "Bravo_Setup_beta_1.0.0.exe", hashes, True),
        dl_row("Windows portable (beta 1.0.0)", "previous beta build", old + "Bravo_Windows_portable_beta_1.0.0.zip", old + "Bravo_Windows_portable_beta_1.0.0.zip", hashes, True),
        dl_row("R36S handheld (beta 1.0.0)", "previous beta build", old + "Bravo_R36S_beta_1.0.0.zip", old + "Bravo_R36S_beta_1.0.0.zip", hashes, True),
        dl_row("Source code (beta 1.0.0)", "previous beta build", old + "Bravo_Source_beta_1.0.0.zip", old + "Bravo_Source_beta_1.0.0.zip", hashes, True),
    ])
    body = f"""
  <section class="hero wrap" id="top">
    <div class="hero-grid">
      <div>
        <span class="tag"><i></i>Bravo 0.1.2 Beta  |  out now</span>
        <h1>A tiny console.<br><span class="l">Big</span> <span class="p">ideas.</span></h1>
        <p class="lead">Bravo is a fantasy virtual console: a <b>160X120</b> screen,
          a <b>256-color</b> palette and games written in <b>EasyScript</b>.
          One launcher, four games, two platforms - your PC and the R36S.
          <b>Bravo 0.1.2 Beta</b> sharpens EasyScript: located errors with
          "did you mean" hints, a deterministic formatter, a reference generated
          from the runtime, seeded randomness and save format v2. <b>BravoGE 0.3.2 Beta</b>
          is the editor: Scene, Code, Sprites, Maps, Audio, Rooms, UI and 3D
          tools, the G1-G14 sidequests, a real preview in the same Bravo
          runtime and <b>Easy-Code 0.1.1 Beta</b> bundled as EasyCode.exe - the
          standalone EasyScript editor with live lint, Format Document and the
          same real runtime for Check and Run.</p>
        <div class="cta">
          <a class="btn" href="{b_exe}" download>Bravo 0.1.2 Beta installer</a>
          <a class="btn dark" href="#download">All downloads</a>
        </div>
      </div>
      <div class="stage">
        <img class="console" src="assets/console.png" width="160" height="120"
             alt="A pixel-art Bravo handheld showing the game launcher on its 160x120 screen.">
        <span class="scan" aria-hidden="true"></span>
        <span class="label">160 x 120 - 256 COLORS</span>
      </div>
    </div>
  </section>

  <div class="ticker" aria-hidden="true">
    <div class="ticker-track">
      <span>160x120 screen</span><span>256 colours</span><span>EasyScript games</span><span>.brv packages</span><span>EN / PL</span><span>Windows</span><span>R36S ARM64</span><span>Bravo 0.1.2 Beta</span><span>BravoGE 0.3.2 Beta</span><span>Easy-Code 0.1.1 Beta</span>
      <span>160x120 screen</span><span>256 colours</span><span>EasyScript games</span><span>.brv packages</span><span>EN / PL</span><span>Windows</span><span>R36S ARM64</span><span>Bravo 0.1.2 Beta</span><span>BravoGE 0.3.2 Beta</span><span>Easy-Code 0.1.1 Beta</span>
    </div>
  </div>

  <section class="wrap" aria-label="Console facts">
    <div class="stats">
      <div class="stat"><b>160X120</b><span>native res</span></div>
      <div class="stat"><b>256</b><span>indexed colors</span></div>
      <div class="stat"><b>04</b><span>games inside</span></div>
      <div class="stat"><b>EN/PL</b><span>bilingual</span></div>
      <div class="stat"><b>04X</b><span>on R36S 640x480</span></div>
    </div>
  </section>

  <section class="wrap" id="games">
    <div class="section-head">
      <span class="kicker">01  |  library</span>
      <h2>Four games, ready to play</h2>
    </div>
    <p class="sub">Every title runs in English or Polish. Switch the launcher
      language and the game follows.</p>

    <div class="games">
      <article class="card">
        <div class="cover"><img src="assets/cover_chess.png" width="64" height="48" loading="lazy"
             alt="Pixel-art chess cover: a checkered board with a knight."></div>
        <div class="body">
          <h3>Simple Chess <span class="chip lime">strategy</span></h3>
          <p>Full rules - castling, en passant, promotion - against a bot that
            actually plans: alpha-beta search, quiescence, piece-square tables
            and pawn structure. Three levels, 2-player and bot-vs-bot.</p>
        </div>
      </article>

      <article class="card">
        <div class="cover"><img src="assets/cover_garden.png" width="64" height="48" loading="lazy"
             alt="Pixel-art garden cover: soil beds with green sprouts and water drops."></div>
        <div class="body">
          <h3>Tiny Garden <span class="chip lime">cozy</span></h3>
          <p>Water a little garden bed by bed. Crops, sunshine, no timers
            breathing down your neck.</p>
        </div>
      </article>

      <article class="card">
        <div class="cover"><img src="assets/cover_dodger.png" width="64" height="48" loading="lazy"
             alt="Pixel-art space cover: stars falling past a small ship."></div>
        <div class="body">
          <h3>Star Dodger <span class="chip cyan">arcade</span></h3>
          <p>Weave through falling stars. Easy to pick up, hard to put down.</p>
        </div>
      </article>

      <article class="card">
        <div class="cover"><img src="assets/cover_buster.png" width="64" height="48" loading="lazy"
             alt="Pixel-art brick cover: rows of colored bricks, a paddle and a ball."></div>
        <div class="body">
          <h3>Brick Buster <span class="chip pink">classic</span></h3>
          <p>The timeless brick-breaker, rebuilt for a 160x120 screen.</p>
        </div>
      </article>
    </div>
  </section>

  <section class="wrap" id="bravoge">
    <div class="section-head">
      <span class="kicker">02  |  bravoge</span>
      <h2>BravoGE 0.3.2 Beta: every tool on the rail is live</h2>
    </div>
    <p class="sub">The editor keeps the Unity and Godot dock layout in Bravo pixel art,
      and Rooms, UI and 3D are real tools now: their JSON files feed the generated
      src/main.es and the same real bravo.exe preview. 0.3.2 keeps the bundled
      Easy-Code in step (0.1.1 Beta) and makes its EasyScript diagnostics agree
      with the Bravo 0.1.2 runtime - same wording, same "did you mean" hint, same
      edit-distance threshold - and its preview reads the new error shape.</p>

    <div class="feature">
      <figure class="shot">
        <img src="assets/bravoge/rooms.png" width="1360" height="830"
             alt="BravoGE 0.3.2 Beta Rooms tool: room list, background, spawn and exit fields on the left, the 160x120 room at 3x in the centre, and the Inspector on the right.">
        <figcaption>BravoGE 0.3.2 Beta - Rooms tool (3x canvas)</figcaption>
      </figure>
      <div>
        <h3>Rooms, UI and 3D</h3>
        <ul>
          <li><b>Rooms</b>: up to 64 rooms with a map, background colour, spawn point
            and exits in <b>rooms.json</b>. An exit to a missing room is reported by
            Validate and Export.</li>
          <li><b>UI / HUD</b>: labels, panels and bars with position, size, colour and
            a score variable in <b>ui.json</b>. A bar declares its variable in the
            generated script.</li>
          <li><b>3D wireframe</b>: cubes, pyramids and octahedrons with colour, size,
            camera distance and update spin in <b>world3d.json</b>.</li>
          <li><b>Generated src/main.es</b> draws all of it with real EasyScript
            builtins - no second interpreter, no hidden runtime.</li>
        </ul>
        <h3>G1-G14 sidequests</h3>
        <p>Find and replace (Ctrl+F / Ctrl+H), the F1 Keyboard Shortcuts dialog,
          Settings with runtime path and 100 / 125 / 150% scaling, <b>--validate</b>
          without a window, Save Log, New Game templates (Starter, Dodge, Empty),
          keyboard-only access, unsaved-change prompts on every exit, external file
          change detection, a large-file live check that says it paused, a crash
          report dialog, colour-blind-safe colours with a contrast report, remembered
          window state, a Stop button that always terminates, and keyboard copy in
          Problems and Log.</p>
        <h3>Diagnostics parity (0.3.2)</h3>
        <p>Unknown functions report the same wording as the runtime, with the
          hint on its own line and the same edit-distance threshold. The preview
          still recognises the older wrapper-first error shape, so existing logs
          stay clickable. EasyCode.exe inside the package is Easy-Code 0.1.1 Beta.</p>
        <h3>Same real runtime</h3>
        <p>Play (F5) still starts the real <b>bravo.exe</b> on the generated script.
          Export (Ctrl+E) validates the project and writes a deterministic <b>.brv</b>
          package. Sprites, maps, audio, autosave and recovery keep working as before.</p>
        <div class="cta">
          <a class="btn small" href="{ge_exe}" download>Installer 0.3.2 Beta</a>
          <a class="btn small dark" href="{ge_zip}" download>Portable zip</a>
        </div>
        <p class="dlnote">0.3.2 bundles EasyCode.exe (Easy-Code 0.1.1 Beta). Release notes:
          <a href="https://github.com/g33k-dev-yt/bravoge/releases/tag/v0.3.2-beta" target="_blank" rel="noopener">BravoGE v0.3.2-beta on GitHub</a>
          - or read the <a href="changelog.html">changelog</a>.</p>
      </div>
    </div>

    <div class="feature" style="margin-top:28px">
      <figure class="shot">
        <img src="assets/bravoge/ui.png" width="1360" height="830" loading="lazy"
             alt="BravoGE 0.3.2 Beta UI / HUD tool: three HUD elements in a list, position and colour fields, and the label, panel and bar drawn on the 160x120 screen.">
        <figcaption>BravoGE 0.3.2 Beta - UI / HUD tool</figcaption>
      </figure>
      <figure class="shot">
        <img src="assets/bravoge/three_d.png" width="1360" height="830" loading="lazy"
             alt="BravoGE 0.3.2 Beta 3D wireframe tool: a cube, a pyramid and an octahedron drawn as wireframes with spin on and camera distance 160.">
        <figcaption>BravoGE 0.3.2 Beta - 3D wireframe tool</figcaption>
      </figure>
    </div>
  </section>

  <section class="wrap" id="easycode">
    <div class="section-head">
      <span class="kicker">03  |  easy-code</span>
      <h2>Easy-Code 0.1.1 Beta: EasyScript, edited properly</h2>
    </div>
    <p class="sub">A standalone EasyScript editor in the same Bravo palette and with the
      same lint rules as BravoGE. It has no interpreter of its own: Check and Run
      start the real bravo.exe. 0.1.1 keeps the lint tables and Format Document
      in step with Bravo 0.1.2 and ships as EasyCode.exe inside every BravoGE
      0.3.2 package.</p>

    <div class="feature">
      <figure class="shot">
        <img src="assets/easycode/editor.png" width="1360" height="830" loading="lazy"
             alt="Easy-Code 0.1.1 Beta editing an EasyScript file: toolbar, tabs, line-numbered code with syntax colouring, the EasyScript reference panel on the right and Problems / Output tabs at the bottom.">
        <figcaption>Easy-Code 0.1.1 Beta - editor</figcaption>
      </figure>
      <div>
        <h3>Edit, check, run</h3>
        <ul>
          <li><b>Editor:</b> line numbers, current-line highlight, 4-space
            indentation, bracket-aware Enter, EasyScript syntax colouring and tabs.</li>
          <li><b>Live lint:</b> unclosed strings, brackets and braces, non-ASCII
            characters and unknown function calls with "Did you mean ...?" hints -
            the same rules BravoGE uses.</li>
          <li><b>Format Document</b> (Ctrl+Shift+F): deterministic and idempotent;
            strings and comments are never changed.</li>
          <li><b>Check (F7) / Run (F5):</b> call <code>bravo --check</code> and
            <code>bravo --dev</code>; the Output tab shows the command, the real
            output and the exit code.</li>
          <li><b>Find / Replace</b> (Ctrl+F, Ctrl+H, F3, Shift+F3), Open Recent,
            drag and drop, unsaved-change prompts and atomic saves.</li>
          <li><b>0.1.1 parity:</b> the lint tables follow the Bravo 0.1.2 built-in
            table, and Format Document matches <code>bravo --format</code> (semicolons
            attach to the previous statement with one space).</li>
          <li><b>Windowless CLI:</b> <code>EasyCode --version</code>,
            <code>--help</code> and <code>--lint &lt;file.es&gt;</code> with exit
            codes 0 / 1 / 2.</li>
        </ul>
        <div class="cta">
          <a class="btn small" href="{ec_exe}" download>Installer 0.1.1 Beta</a>
          <a class="btn small dark" href="{ec_zip}" download>Portable zip</a>
        </div>
        <p class="dlnote">Release notes:
          <a href="https://github.com/g33k-dev-yt/easy-code/releases/tag/v0.1.1-beta" target="_blank" rel="noopener">Easy-Code v0.1.1-beta on GitHub</a>
          - or read the <a href="changelog.html">changelog</a>.</p>
      </div>
    </div>
  </section>

  <section class="wrap" id="index">
    <div class="section-head">
      <span class="kicker">04  |  index</span>
      <h2>Everything on this site</h2>
    </div>
    <p class="sub">One list, no mystery boxes. What ships today, and where to find it.</p>

    <div class="index">
      <a class="row" href="#games">
        <span class="num">01</span>
        <span class="name">Simple Chess<small>full rules  |  3 bot levels  |  EN/PL</small></span>
        <span class="go">in pack &gt;&gt;</span>
      </a>
      <a class="row" href="#games">
        <span class="num">02</span>
        <span class="name">Tiny Garden<small>relaxed watering game</small></span>
        <span class="go">in pack &gt;&gt;</span>
      </a>
      <a class="row" href="#games">
        <span class="num">03</span>
        <span class="name">Star Dodger<small>arcade dodger</small></span>
        <span class="go">in pack &gt;&gt;</span>
      </a>
      <a class="row" href="#games">
        <span class="num">04</span>
        <span class="name">Brick Buster<small>brick-breaker</small></span>
        <span class="go">in pack &gt;&gt;</span>
      </a>
      <a class="row" href="#bravoge">
        <span class="num">05</span>
        <span class="name">BravoGE 0.3.2 Beta<small>rooms, UI, 3D, the G1-G14 sidequests, diagnostics matched to Bravo 0.1.2 and bundled EasyCode.exe (Easy-Code 0.1.1 Beta) - 0.3.2 Beta released</small></span>
        <span class="go">released &gt;&gt;</span>
      </a>
      <a class="row" href="#easycode">
        <span class="num">06</span>
        <span class="name">Easy-Code 0.1.1 Beta<small>standalone EasyScript editor: live lint, Format Document matched to bravo --format, Check and Run in the real Bravo runtime - 0.1.1 Beta released</small></span>
        <span class="go">released &gt;&gt;</span>
      </a>
      <a class="row" href="#download">
        <span class="num">07</span>
        <span class="name">Bravo 0.1.2 Beta<small>EasyScript reference from the runtime, located errors with hints, --format, seeded randomness, save format v2</small></span>
        <span class="go">released &gt;&gt;</span>
      </a>
      <a class="row" href="changelog.html">
        <span class="num">08</span>
        <span class="name">Changelog<small>generated from the real GitHub release notes of Bravo, BravoGE and Easy-Code</small></span>
        <span class="go">read &gt;&gt;</span>
      </a>
      <a class="row" href="docs.html">
        <span class="num">09</span>
        <span class="name">Docs<small>EasyScript, Bravo CLI, BravoGE workspace, Easy-Code, R36S setup</small></span>
        <span class="go">read &gt;&gt;</span>
      </a>
      <a class="row" href="https://github.com/g33k-dev-yt/bravo" target="_blank" rel="noopener">
        <span class="num">10</span>
        <span class="name">Source code<small>C++17  |  CMake  |  SDL2  |  test suites on GitHub</small></span>
        <span class="go">GitHub &gt;&gt;</span>
      </a>
    </div>
  </section>

  <section class="wrap" id="engine">
    <div class="section-head">
      <span class="kicker">05  |  engine</span>
      <h2>EasyScript, packages, dev mode</h2>
    </div>
    <p class="sub">Games are plain text scripts inside <span class="px">.brv</span>
      packages. The core has no SDL or ZIP dependencies - the platform layer
      owns windows, input and audio. Bravo also runs a BravoGE project folder
      directly and validates it without opening a window. Bravo 0.1.2 Beta
      sharpens the language: located errors with typo hints, a deterministic
      formatter, a reference generated from the runtime, seeded randomness and
      save format v2, building on the F3 overlay, F12 / L1+R1 screenshots,
      input.json, atomic saves with .bak recovery, crash isolation,
      --check on a folder of .brv and a deterministic --shot.</p>

    <div class="codeblock" data-lang="easyscript">
      <div class="code-head"><span class="lang">EasyScript</span><button class="copy" type="button" data-copy>Copy</button></div>
<pre><span class="c"># hello from EasyScript - a tiny counter that moves a sprite</span>
let x = <span class="k">72</span>

function init() {{
    log(<span class="s">"ready"</span>)
}}

function update(dt) {{
    <span class="k">if</span> button(button_pressed, <span class="s">"right"</span>) {{ x += <span class="k">60</span> * dt }}
}}

function draw() {{
    clear(<span class="k">0</span>)
    sprite(<span class="s">"hero"</span>, x, <span class="k">52</span>)
}}</pre>
    </div>

    <div class="index" style="margin-top:18px">
      <div class="row">
        <span class="num">A</span>
        <span class="name">One core, two builds<small>bravo_core is SDL-free and miniz-free; Windows and R36S share it</small></span>
        <span class="go">C++17</span>
      </div>
      <div class="row">
        <span class="num">B</span>
        <span class="name">Launcher built in<small>covers, shelves, search, playtime, gamepad support</small></span>
        <span class="go">built in</span>
      </div>
      <div class="row">
        <span class="num">C</span>
        <span class="name">Friendly limits<small>a runaway loop reports the exact file, line and column; nesting, argument, call-depth and string limits report a clean error</small></span>
        <span class="go">safe</span>
      </div>
      <div class="row">
        <span class="num">D</span>
        <span class="name">Development mode<small>bravo path\\to\\project runs a BravoGE folder as-is - same palette, sprites, maps and sounds; saves stay in dev.&lt;slug&gt;</small></span>
        <span class="go">dev mode</span>
      </div>
      <div class="row">
        <span class="num">E</span>
        <span class="name">Checks without a window<small>bravo --check validates a .brv, a project, a loose script or every .brv in a folder; exit code 0 or 1, errors with file:line:column</small></span>
        <span class="go">CLI</span>
      </div>
      <div class="row">
        <span class="num">F</span>
        <span class="name">R36S installer<small>install_bravo_r36s.sh: install, upgrade, verify, rollback, status, uninstall; SHA-256 checked, saves and own .brv kept</small></span>
        <span class="go">R36S</span>
      </div>
      <div class="row">
        <span class="num">G</span>
        <span class="name">Same result everywhere<small>seeded xorshift32 RNG: the same seed and input give byte-identical --shot frames on Windows x64 and R36S ARM64</small></span>
        <span class="go">seeded</span>
      </div>
      <div class="row">
        <span class="num">H</span>
        <span class="name">Reference checked against code<small>bravo_reference writes EASYSCRIPT_REFERENCE.md, EASYSCRIPT_GRAMMAR.md and BUILTIN_AUDIT.md from the runtime tables; tests fail on drift</small></span>
        <span class="go">generated</span>
      </div>
    </div>
  </section>

  <section class="wrap" id="download">
    <div class="section-head">
      <span class="kicker">06  |  get it</span>
      <h2>Download</h2>
    </div>
    <p class="sub">Every hosted file has its SHA-256 shown next to it and listed in
      <a class="px" style="color:var(--lime)" href="releases/sha256.txt">releases/sha256.txt</a>;
      hashes are checked against the GitHub release assets on every build.</p>

    <div class="section-head" style="margin-bottom:12px">
      <h2 style="font-size:15px">BravoGE 0.3.2 Beta - game editor (Windows x64)</h2>
    </div>
    <div class="dl">
{dl_row("BravoGE installer", "recommended  |  0.3.2 Beta  |  bundled Qt  |  bundled EasyCode.exe  |  per-user install  |  uninstaller  |  keeps projects and settings", ge_exe, ge_exe, hashes, False)}
{dl_row("BravoGE portable", "zip  |  0.3.2 Beta  |  unzip the whole folder, run BravoGE.exe or EasyCode.exe  |  no Qt install needed", ge_zip, ge_zip, hashes, True)}
    </div>
    <p class="dlnote">0.3.2 bundles <span class="inline-code">EasyCode.exe</span> (Easy-Code 0.1.1 Beta). No <span class="inline-code">bravo.exe</span> is bundled: install Bravo 0.1.2 Beta (below) or set
      <span class="inline-code">BRAVO_RUNTIME</span>. Release page:
      <a href="https://github.com/g33k-dev-yt/bravoge/releases/tag/v0.3.2-beta" target="_blank" rel="noopener">github.com/g33k-dev-yt/bravoge | v0.3.2-beta</a>.</p>

    <div class="section-head" style="margin:34px 0 12px">
      <h2 style="font-size:15px">Easy-Code 0.1.1 Beta - standalone EasyScript editor (Windows x64)</h2>
    </div>
    <div class="dl">
{dl_row("Easy-Code installer", "recommended  |  0.1.1 Beta  |  bundled Qt  |  per-user install  |  uninstaller  |  keeps your scripts and settings", ec_exe, ec_exe, hashes, False)}
{dl_row("Easy-Code portable", "zip  |  0.1.1 Beta  |  unzip the whole folder, run EasyCode.exe  |  no Qt install needed", ec_zip, ec_zip, hashes, True)}
    </div>
    <p class="dlnote">Also included as <span class="inline-code">EasyCode.exe</span> in BravoGE 0.3.2 Beta. Easy-Code needs a Bravo runtime for Check and Run: install Bravo 0.1.2 Beta (below) or set
      <span class="inline-code">BRAVO_RUNTIME</span>. Release page:
      <a href="https://github.com/g33k-dev-yt/easy-code/releases/tag/v0.1.1-beta" target="_blank" rel="noopener">github.com/g33k-dev-yt/easy-code | v0.1.1-beta</a>.</p>

    <div class="section-head" style="margin:34px 0 12px">
      <h2 style="font-size:15px">Older package: Easy-Code 0.1.0 Beta</h2>
    </div>
    <div class="dl">
{ec010_rows}
    </div>

    <div class="section-head" style="margin:34px 0 12px">
      <h2 style="font-size:15px">Older package: BravoGE 0.3.1 Beta</h2>
    </div>
    <div class="dl">
{ge031_rows}
    </div>

    <div class="section-head" style="margin:34px 0 12px">
      <h2 style="font-size:15px">Older package: BravoGE 0.3.0 Beta</h2>
    </div>
    <div class="dl">
{ge030_rows}
    </div>

    <div class="section-head" style="margin:34px 0 12px">
      <h2 style="font-size:15px">Older package: BravoGE 0.2.1 Beta</h2>
    </div>
    <div class="dl">
{ge021_rows}
    </div>

    <div class="section-head" style="margin:34px 0 12px">
      <h2 style="font-size:15px">Bravo 0.1.2 Beta - console runtime and launcher</h2>
    </div>
    <p class="sub" style="margin-bottom:18px">Easy-Script sidequests E1-E14: every lexer, parser and runtime error carries
      file, line and column with a "did you mean" hint when a name is at edit distance 2 or less; limits
      (nesting, arguments, call depth, string size) report a clean error instead of crashing;
      <span class="px">bravo --format</span> and Easy-Code's Format Document agree; the EasyScript reference,
      grammar and built-in audit are generated from the runtime tables and checked for drift; randomness
      is a portable seeded xorshift32, so the same seed gives byte-identical
      <span class="px">--shot</span> frames on Windows x64 and R36S ARM64; saves move to format v2 with
      escaping while v1 files still load. The R36S zip adds <span class="px">install_bravo_r36s.sh</span>
      (install, upgrade, verify, rollback, status, uninstall). Saves and collections live next to the
      executable, so nothing is lost on uninstall.</p>

    <div class="dl">
{dl_row("Windows installer", "recommended  |  0.1.2 Beta  |  shortcuts included  |  keeps your saves on uninstall", b_exe, b_exe, hashes, False)}
{dl_row("Windows portable", "zip  |  0.1.2 Beta  |  no install, run from any folder", b_zip, b_zip, hashes, True)}
{dl_row("R36S handheld", "ARM64  |  0.1.2 Beta  |  EmulationStation Ports  |  640x480 = 4x the 160x120 screen  |  installer + setup guide inside", b_r36s, b_r36s, hashes, True)}
{dl_row("Source code", "C++17  |  CMake  |  SDL2  |  0.1.2 Beta source snapshot", b_src, b_src, hashes, True)}
    </div>

    <div class="section-head" style="margin:34px 0 12px">
      <h2 style="font-size:15px">Older package: Bravo 0.1.1 Beta</h2>
    </div>
    <div class="dl">
{b011_rows}
    </div>

    <div class="section-head" style="margin:34px 0 12px">
      <h2 style="font-size:15px">Older package: Bravo 0.1.0 Beta</h2>
    </div>
    <div class="dl">
{b010_rows}
    </div>

    <div class="section-head" style="margin:34px 0 12px">
      <h2 style="font-size:15px">Older package: Bravo beta 1.0.0</h2>
    </div>
    <div class="dl">
{beta_rows}
    </div>

    <p class="dlnote">Full release pages and notes:
      <a href="https://github.com/g33k-dev-yt/bravo/releases/tag/v0.1.2-beta" target="_blank" rel="noopener">github.com/g33k-dev-yt/bravo | v0.1.2-beta</a>,
      <a href="https://github.com/g33k-dev-yt/bravo/releases/tag/v0.1.1-beta" target="_blank" rel="noopener">v0.1.1-beta</a>,
      <a href="https://github.com/g33k-dev-yt/bravo/releases/tag/v0.1.0" target="_blank" rel="noopener">v0.1.0</a> and
      <a href="https://github.com/g33k-dev-yt/bravo/releases/tag/v1.0.0-beta" target="_blank" rel="noopener">v1.0.0-beta</a>.</p>
  </section>"""
    return layout(
        "index",
        "BRAVO - a tiny fantasy console | Bravo 0.1.2 Beta, BravoGE 0.3.2 Beta and Easy-Code 0.1.1 Beta",
        "Bravo is a 160x120 fantasy console with 256 colors and games written in EasyScript. "
        "Bravo 0.1.2 Beta sharpens EasyScript with located errors and typo hints, a formatter, a generated reference, seeded randomness and save format v2. "
        "BravoGE 0.3.2 Beta matches the editor's diagnostics to the runtime and bundles Easy-Code 0.1.1 Beta, the standalone EasyScript editor. "
        "Windows and the R36S handheld. A Moron Bytes Game Studio product.",
        "home", body)


# --------------------------------------------------------------- docs page

def docs_body() -> str:
    return """
  <section class="wrap page-head">
    <nav class="crumbs" aria-label="Breadcrumb"><a href="index.html">Home</a> / Docs</nav>
    <h1>Docs</h1>
    <p class="sub">Short, real references for Bravo, EasyScript, the command line,
      the BravoGE workspace and the R36S.</p>
    <ul class="doc-index">
      <li><a href="#bravo">Bravo</a></li>
      <li><a href="#easyscript">EasyScript</a></li>
      <li><a href="#cli">Command line</a></li>
      <li><a href="#bravoge">BravoGE 0.3.2 Beta</a></li>
      <li><a href="#easycode">Easy-Code 0.1.1 Beta</a></li>
      <li><a href="#r36s">R36S</a></li>
      <li><a href="#build">Build from source</a></li>
    </ul>
  </section>

  <section class="wrap" id="bravo">
    <div class="doc-section">
      <h2>Bravo in one minute</h2>
      <ul>
        <li><b>Screen:</b> 160x120 pixels, integer-scaled. On the R36S (640x480, 4:3)
          that is exactly 4x with no blur.</li>
        <li><b>Colour:</b> indexed palette, up to 256 colours; the starter palette has 16.</li>
        <li><b>Games:</b> a <code>.brv</code> package is a ZIP with a manifest,
          <code>src/main.es</code>, palette, sprites, maps and WAV sounds. Four games
          ship with the launcher: Simple Chess, Tiny Garden, Star Dodger, Brick Buster.</li>
        <li><b>Launcher:</b> covers, shelves, search, playtime and gamepad support,
          in English and Polish. <code>T</code> cycles sorting (A-Z, Z-A, last played);
          search, sort and the open shelf are remembered between runs; an empty
          library shows the real <code>games/</code> path it looked in.</li>
        <li><b>Saves:</b> stored next to the executable (or in the package's data
          folder) and kept on uninstall. Written atomically with a <code>saves.txt.bak</code>
          copy; a damaged file goes to <code>saves.txt.corrupt</code> and is recovered
          from the backup. Playtime is tracked in milliseconds. A BravoGE project
          opened in development mode uses the save slot <code>dev.&lt;slug&gt;</code>.</li>
        <li><b>In game:</b> <code>F3</code> toggles the debug overlay (FPS, instructions,
          memory; <code>BRAVO_DEBUG=1</code> starts with it on), <code>F12</code> (or
          <code>L1+R1</code> on a pad) saves <code>bravo_data/screenshots/shot_NNNN.ppm</code>.
          <code>bravo_data/input.json</code> remaps keys per button; a malformed file
          is reported and the defaults stay. A crashing game returns to the launcher
          with an error code.</li>
        <li><b>0.1.2:</b> every error uses <code>Bravo: &lt;file&gt;:&lt;line&gt;:&lt;col&gt; - &lt;message&gt;</code>
          with a "Did you mean ...?" hint when a name is at edit distance 2 or less.
          <code>bravo --format</code> prints the canonical script and <code>--write</code>
          saves it atomically. The save format is v2 (<code>!bravo-save v2</code>):
          tabs, newlines, carriage returns and backslashes in values are escaped,
          and v1 files still load. <code>--shot</code> uses seed 77 unless
          <code>BRAVO_SEED</code> sets a decimal u32 seed; the same seed gives the
          same sequence on Windows x64 and ARM64.</li>
      </ul>
    </div>
  </section>

  <section class="wrap" id="easyscript">
    <div class="doc-section">
      <h2>EasyScript</h2>
      <p>EasyScript is the small language Bravo runs. A script is plain text in
        <code>src/main.es</code>. Bravo calls three hooks if you define them:
        <code>init()</code> once, <code>update(dt)</code> every frame with the delta
        time in seconds, and <code>draw()</code> every frame.</p>
      <h3>Values and syntax</h3>
      <ul>
        <li>Numbers, strings, arrays, <code>true</code>, <code>false</code>, <code>nil</code>.</li>
        <li><code>let</code> declares a variable; a top-level <code>let</code> is global.</li>
        <li><code>function name(args) { ... }</code>, <code>if</code> / <code>else</code>,
          <code>while</code>, <code>for x in array</code>, <code>return</code>.</li>
        <li>Operators <code>+ - * / %</code>, comparisons, <code>and</code>, <code>or</code>,
          <code>not</code>, plus <code>+= -= *= /=</code>. No closures or function values.</li>
        <li>Source text must be ASCII; a non-ASCII character is a lexer error.</li>
      </ul>
      <h3>Built-in functions</h3>
      <table>
        <thead><tr><th>Group</th><th>Functions</th></tr></thead>
        <tbody>
          <tr><td>Drawing</td><td><code>clear</code>, <code>pixel</code>, <code>rect</code>, <code>outline</code>, <code>line</code>, <code>text</code>, <code>camera</code>, <code>sprite</code>, <code>map_draw</code></td></tr>
          <tr><td>Input</td><td><code>button</code>, <code>button_pressed</code>, <code>button_released</code></td></tr>
          <tr><td>Audio</td><td><code>play</code>, <code>stop_audio</code></td></tr>
          <tr><td>Helpers</td><td><code>random</code>, <code>random_seed</code>, <code>save_get</code>, <code>save_set</code>, <code>log</code>, <code>language</code></td></tr>
        </tbody>
      </table>
      <div class="codeblock" data-lang="easyscript">
        <div class="code-head"><span class="lang">EasyScript</span><button class="copy" type="button" data-copy>Copy</button></div>
<pre><span class="c"># a bouncing square - update(dt) moves it, draw() paints it</span>
let x = <span class="k">60</span>
let dir = <span class="k">1</span>

function update(dt) {
    x += <span class="k">40</span> * dir * dt
    <span class="k">if</span> x &gt; <span class="k">140</span> { dir = -<span class="k">1</span> }
    <span class="k">if</span> x &lt; <span class="k">4</span> { dir = <span class="k">1</span> }
}

function draw() {
    clear(<span class="k">0</span>)
    rect(x, <span class="k">56</span>, <span class="k">12</span>, <span class="k">12</span>, <span class="k">3</span>)
}</pre>
      </div>
      <h3>Errors</h3>
      <p>The runtime reports errors as
        <code>Bravo: &lt;file&gt;:&lt;line&gt;:&lt;col&gt; - &lt;message&gt;</code>.
        A per-frame instruction budget is set by <code>instr_limit</code> in the
        package manifest, so a runaway loop stops with an error instead of hanging.</p>
    </div>
  </section>

  <section class="wrap" id="cli">
    <div class="doc-section">
      <h2>Bravo command line</h2>
      <table>
        <thead><tr><th>Command</th><th>What it does</th></tr></thead>
        <tbody>
          <tr><td><code>bravo --version</code></td><td>Prints the runtime version and exits.</td></tr>
          <tr><td><code>bravo --check &lt;path&gt;</code></td><td>Validates a <code>.brv</code> package, a BravoGE project folder or a loose script without opening a window. Exit code 0 when valid, 1 on errors; errors carry file, line and column. Modifies nothing.</td></tr>
          <tr><td><code>bravo --check &lt;folder&gt;</code></td><td>Validates every <code>.brv</code> in a folder, prints one verdict per file and a summary (<code>N games: X ok, Y with errors</code>). Empty folder exits 1.</td></tr>
          <tr><td><code>bravo path\\to\\project</code></td><td>Runs a BravoGE project folder directly in development mode: same palette, sprites, maps and sounds as the editor preview, save slot <code>dev.&lt;slug&gt;</code>.</td></tr>
          <tr><td><code>bravo --format &lt;file&gt; [--write]</code></td><td>Prints the canonical form of a script: 4-space indent from braces, spaces around binary operators, attached semicolons, comments and strings untouched. <code>--write</code> replaces the file atomically.</td></tr>
          <tr><td><code>bravo --shot out.ppm &lt;game&gt; --steps=N</code></td><td>Runs the game headless for N steps and writes the frame as a PPM image. The RNG is seeded (seed 77, or <code>BRAVO_SEED=N</code>), so the same input produces a byte-identical file on Windows x64 and ARM64.</td></tr>
        </tbody>
      </table>
      <h3>Environment variables</h3>
      <table>
        <thead><tr><th>Variable</th><th>Effect</th></tr></thead>
        <tbody>
          <tr><td><code>BRAVO_TIMING=1</code></td><td>Prints startup timings (<code>Bravo: start launcher: ...</code>).</td></tr>
          <tr><td><code>BRAVO_MEMORY=1</code></td><td>Prints cover cache and process memory numbers (<code>Bravo: pamiec: ...</code>).</td></tr>
          <tr><td><code>BRAVO_DEBUG=1</code></td><td>Starts a game with the F3 debug overlay on.</td></tr>
          <tr><td><code>BRAVO_LANG=pl|en</code></td><td>Language of command line messages.</td></tr>
          <tr><td><code>BRAVO_INSTR_LIMIT=N</code></td><td>Overrides the per-frame instruction budget.</td></tr>
          <tr><td><code>BRAVO_SEED=N</code></td><td>Seed for <code>--shot</code> (decimal u32; default 77). A broken value is ignored.</td></tr>
          <tr><td><code>BRAVO_PROFILE=1</code></td><td>Prints one VM counter line after a <code>--shot</code> run (<code>Bravo: profile: instr=... evals=... ...</code>).</td></tr>
        </tbody>
      </table>
    </div>
  </section>

  <section class="wrap" id="bravoge">
    <div class="doc-section">
      <h2>BravoGE 0.3.2 Beta</h2>
      <p>BravoGE is the desktop editor for Bravo games (Windows, Qt 6 Widgets).
        It is not an interpreter: Play (F5) launches the real <code>bravo.exe</code>.
        Since 0.3.1 every package also ships <code>EasyCode.exe</code> (Easy-Code
        0.1.1 Beta in 0.3.2) next to <code>BravoGE.exe</code>; BravoGE itself does not call
        into it. 0.3.2 matches the EasyScript diagnostics to the Bravo 0.1.2
        runtime: same unknown-function wording, hint and edit-distance threshold,
        and the preview reads the 0.1.2 location-first error shape as well as the
        older wrapper-first one.
        Settings like the runtime path, interface scale (100 / 125 / 150%) and
        colour-blind-safe palette live in <code>QSettings</code> (Settings dialog);
        the editor looks for <code>bravo.exe</code> through
        <code>BRAVO_RUNTIME</code>, <code>BRAVO_EXE</code>, next to
        <code>BravoGE.exe</code>, in the standard install folders, on
        <code>PATH</code> and at the saved runtime path.</p>
      <h3>Workspace</h3>
      <ul>
        <li><b>Tool rail:</b> Scene, Code, Sprites, Maps, Audio, Rooms, UI and 3D -
          every tool is live.</li>
        <li><b>Project / Assets dock:</b> the OBJECTS list, the SCRIPTS shelf
          (presets + custom scripts) and shortcuts to Sprites, Maps and Audio.</li>
        <li><b>Inspector:</b> name, sprite, x/y, <code>draw_sprite</code>, and
          Attach / Detach for scripts.</li>
        <li><b>Problems / Log:</b> clickable problems (Enter opens the line, Ctrl+C
          copies), the session log with Save Log, and a console prompt.</li>
      </ul>
      <h3>Scene mode and templates</h3>
      <p>New Game (Ctrl+N) creates a project from a template: <b>Starter - Hero and
        Gem</b>, <b>Dodge - Arcade</b> or <b>Empty - Plain Screen</b>. Adding an
        object or a script to a plain project switches it to Scene mode: the old
        script is kept as <code>scripts/main_backup.es</code> and BravoGE generates
        <code>src/main.es</code> from the scene.</p>
      <table>
        <thead><tr><th>File</th><th>Meaning</th></tr></thead>
        <tbody>
          <tr><td><code>objects.json</code></td><td>Objects: id, name, sprite, x, y, draw_sprite and attached script ids.</td></tr>
          <tr><td><code>scripts/&lt;id&gt;.es</code></td><td>Your custom scripts. They can read <code>x</code>, <code>y</code> and <code>dt</code>; BravoGE rewrites them per object so each instance keeps its own state.</td></tr>
          <tr><td><code>src/main.es</code></td><td>Generated from the scene; read-only in the Code tool. Use <b>Show src/main.es</b> to view it.</td></tr>
        </tbody>
      </table>
      <p>Presets are read-only: Player, Enemy, Coin, Platform, Bouncer. Attach a
        script by dragging it onto an object or with Attach in the Inspector.</p>
      <h3>Rooms, UI and 3D (0.3.0 Beta)</h3>
      <table>
        <thead><tr><th>File</th><th>Tool</th><th>What it holds</th></tr></thead>
        <tbody>
          <tr><td><code>rooms.json</code></td><td>Rooms</td><td>Up to 64 rooms: name, map, background palette index, spawn point and up to 16 exits per room (target room + rectangle).</td></tr>
          <tr><td><code>ui.json</code></td><td>UI / HUD</td><td>Up to 64 elements: labels, panels and bars with x, y, width, height, colour 0-15; a bar names its variable and maximum.</td></tr>
          <tr><td><code>world3d.json</code></td><td>3D</td><td>Up to 16 wireframe meshes (cube, pyramid, octahedron) with position, size, colour, camera distance 80-400 and update spin.</td></tr>
        </tbody>
      </table>
      <p>These are authoring files: they are not packed into the <code>.brv</code>.
        Save regenerates <code>src/main.es</code> with real EasyScript builtins
        (<code>text</code>, <code>rect</code>, <code>outline</code>, <code>line</code>,
        <code>clear</code>, <code>map_draw</code>) and declares the UI bar variables.
        A broken file, an exit to a missing room or a missing map is reported before
        export.</p>
      <h3>Sidequests G1-G14 (0.3.0 Beta)</h3>
      <ul>
        <li><b>Find / replace</b> (Ctrl+F, Ctrl+H) with match case and Replace All;
          F1 opens the Keyboard Shortcuts dialog.</li>
        <li><b>Settings:</b> runtime path, 100 / 125 / 150% interface scale, restart
          note, colour-blind-safe palette and a contrast report dialog.</li>
        <li><b>New Game</b> templates, <b>Save Log</b> to a file, unsaved-change
          prompt on every exit path, external file change detection (reload when
          clean, one warning when dirty).</li>
        <li><b>Large files:</b> above 200,000 characters live checking pauses and
          says so in Problems; Run and Export still check with the Bravo runtime.</li>
        <li><b>Crash report:</b> an unexpected exit leaves a marker; the next start
          offers Save Report, Copy Report or Close.</li>
        <li><b>Reliability:</b> window state is restored, Stop always terminates the
          preview, and Problems and Log support Ctrl+C / Ctrl+A.</li>
      </ul>
      <h3>BravoGE command line</h3>
      <table>
        <thead><tr><th>Command</th><th>What it does</th></tr></thead>
        <tbody>
          <tr><td><code>BravoGE --validate &lt;path&gt;</code></td><td>Validates a project folder or <code>bravo.project.json</code> without a window. Exit code 0 = no errors, 1 = errors found, 2 = bad arguments.</td></tr>
          <tr><td><code>BravoGE --version</code></td><td>Prints <code>BravoGE 0.3.2</code> and exits.</td></tr>
          <tr><td><code>BravoGE --help</code></td><td>Prints the usage text and exit codes.</td></tr>
          <tr><td><code>BravoGE --scale 125</code></td><td>Interface scale for this run (100, 125 or 150).</td></tr>
        </tbody>
      </table>
      <h3>Console commands</h3>
      <p><code>help</code>, <code>run</code> / <code>play</code>, <code>stop</code>,
        <code>save</code>, <code>export</code>, <code>clear</code>,
        <code>version</code>, <code>scene</code>, <code>scripts</code>,
        <code>ls</code>, <code>cat &lt;file&gt;</code>. <code>cat</code> only reads
        files inside the project folder.</p>
    </div>
  </section>

  <section class="wrap" id="easycode">
    <div class="doc-section">
      <h2>Easy-Code 0.1.1 Beta</h2>
      <p>Easy-Code is a standalone EasyScript editor (Windows, Qt 6 Widgets) from its
        own repository, <code>g33k-dev-yt/easy-code</code>. It has no interpreter of
        its own: Check and Run start the real <code>bravo.exe</code>. Its lint tables
        are the same keyword, built-in and button lists BravoGE uses, and its tests
        fail if they drift from the Bravo runtime sources. 0.1.1 follows the
        Bravo 0.1.2 built-in table and Format Document matches
        <code>bravo --format</code>. Every BravoGE 0.3.2
        package includes it as <code>EasyCode.exe</code>.</p>
      <h3>Editor</h3>
      <ul>
        <li>Line numbers, current-line highlight, 4-space indentation, Tab / Shift+Tab
          block indent, bracket-aware Enter and EasyScript syntax colouring in the
          shared Bravo palette.</li>
        <li><b>Live lint</b> after a short pause: unclosed strings, brackets and braces,
          a closing bracket with nothing to close, non-ASCII characters and calls to
          names that are neither a built-in nor a <code>function</code> declared in
          the file, with "Did you mean ...?" hints. Problems are underlined in the
          editor and listed in the Problems tab; clicking one jumps to the line and
          column.</li>
        <li><b>Format Document</b> (Ctrl+Shift+F): deterministic and idempotent; 4-space
          indentation from real braces, normalised spacing and blank lines, strings and
          comments never changed.</li>
        <li>Tabs, Find (Ctrl+F) and Replace (Ctrl+H), F3 / Shift+F3, Open Recent, drag
          and drop, unsaved-change prompts and atomic saves (QSaveFile).</li>
      </ul>
      <h3>Check and Run</h3>
      <table>
        <thead><tr><th>Action</th><th>Command</th><th>Notes</th></tr></thead>
        <tbody>
          <tr><td>Check (F7)</td><td><code>bravo --check &lt;script&gt;</code></td><td>Dirty or unsaved buffers are written to a temporary file first; the check runs in a temporary working folder so Bravo's save scratch folder stays out of your projects.</td></tr>
          <tr><td>Run (F5)</td><td><code>bravo --dev &lt;script&gt;</code></td><td>Saves the script if needed, then starts the runtime detached.</td></tr>
        </tbody>
      </table>
      <p>The Output tab shows the exact command, Bravo's own output and an
        <code>Exit code N - check passed / check failed</code> line. The runtime is
        looked up in this order: <code>BRAVO_RUNTIME</code>, then
        <code>BRAVO_EXE</code> (authoritative when set), the path saved in Settings,
        next to <code>EasyCode.exe</code>, <code>%ProgramFiles%\\Bravo</code> and
        <code>%LOCALAPPDATA%\\Programs\\Bravo</code>, then <code>PATH</code>. Without
        a runtime, Check and Run list every place that was tried.</p>
      <h3>Command line and settings</h3>
      <table>
        <thead><tr><th>Command</th><th>What it does</th></tr></thead>
        <tbody>
          <tr><td><code>EasyCode [file.es]</code></td><td>Opens the editor, optionally with a script.</td></tr>
          <tr><td><code>EasyCode --lint &lt;file.es&gt;</code></td><td>Checks a script without a window. Diagnostics are <code>&lt;file&gt;:&lt;line&gt;:&lt;column&gt;: &lt;error|warning&gt;: &lt;message&gt;</code>. Exit code 0 clean, 1 issues, 2 bad arguments or unreadable file.</td></tr>
          <tr><td><code>EasyCode --version</code> / <code>--help</code></td><td>Prints <code>Easy-Code 0.1.1</code> or the usage text and exits.</td></tr>
        </tbody>
      </table>
      <p>Settings live in <code>QSettings</code> under organisation <code>Moron Bytes</code>,
        application <code>Easy-Code</code>: <code>runtime/path</code>,
        <code>recentFiles</code>, <code>lastDir</code> and <code>window/geometry</code>.</p>
      <p><img src="assets/easycode/problems.png" width="1360" height="830" loading="lazy"
              alt="Easy-Code 0.1.1 Beta Problems tab listing lint errors and warnings next to the code editor."
              style="max-width:100%;height:auto;border:1px solid var(--line)"></p>
      <p><img src="assets/easycode/find.png" width="361" height="192" loading="lazy"
              alt="Easy-Code 0.1.1 Beta Find and Replace dialog with Find, Replace, Previous, Next and Replace All buttons."
              style="max-width:100%;height:auto;border:1px solid var(--line)"></p>
    </div>
  </section>

  <section class="wrap" id="r36s">
    <div class="doc-section">
      <h2>R36S handheld</h2>
      <ul>
        <li>The R36S screen is <b>640x480</b> (4:3) - exactly <b>4x</b> the Bravo
          160x120 screen. Every pixel becomes a 4x4 block; the image is not blurred.</li>
        <li>Download the <b>R36S</b> zip from the <a href="index.html#download">downloads</a>
          section. It contains <code>bravo</code> (ARM64), <code>Bravo.sh</code>,
          <code>install_bravo_r36s.sh</code>, <code>SHA256SUMS</code> and the setup guide.
          Run <code>sh install_bravo_r36s.sh install</code> to install into
          <code>/roms/ports</code> (or copy the folder to <code>/roms/ports/BRAVO</code>
          and <code>Bravo.sh</code> to <code>/roms/ports/Bravo.sh</code>), then start
          Bravo from the Ports menu.</li>
        <li>The installer also handles <code>upgrade</code>, <code>verify</code>,
          <code>rollback</code>, <code>status</code> and <code>uninstall</code>. Every
          file is checked with SHA-256 before and after copying; the last three
          upgrades keep a backup. Saves (<code>bravo_saves/</code>), settings and
          collections (<code>bravo_data/</code>), <code>conf/</code> and your own
          <code>.brv</code> files are never deleted or overwritten.</li>
        <li>In game on a pad: <code>L1+R1</code> takes a screenshot to
          <code>bravo_data/screenshots/</code>, <code>Select+Start</code> (held about
          half a second) quits to the launcher. <code>F3</code> works with a USB
          keyboard; <code>bravo_data/input.json</code> remaps keyboard keys.</li>
        <li>Bravo is also runnable directly from the shell; saves and collections
          stay next to the installed program and are not part of the archive.</li>
      </ul>
    </div>
  </section>

  <section class="wrap" id="build">
    <div class="doc-section">
      <h2>Build from source</h2>
      <h3>Bravo (Windows and R36S)</h3>
      <p>C++17, CMake 3.21+ and SDL2. The core library has no SDL or ZIP
        dependencies. The source zip in the downloads section contains the full
        project; instructions are in the repository README.</p>
      <h3>BravoGE (Windows)</h3>
      <p>CMake 3.21+, Ninja, Visual Studio 2022 and Qt 6.8.3 <code>msvc2022_64</code>.
        From the folder that contains <code>Source</code>:</p>
      <div class="codeblock" data-lang="batch">
        <div class="code-head"><span class="lang">Batch</span><button class="copy" type="button" data-copy>Copy</button></div>
<pre>Source\\tools\\build_msvc.bat
Source\\tools\\package_windows.bat 0.3.2</pre>
      </div>
      <p>BravoGE 0.3.2 builds the bundled Easy-Code from <code>third_party/easycode</code>
        and ships it as <code>EasyCode.exe</code>. <code>tools\\sync_easycode.bat</code>
        copies a newer checkout from the sibling <code>EasyCode\\Source</code> folder.</p>
      <h3>Easy-Code (Windows)</h3>
      <p>The same toolchain as BravoGE. From the folder that contains <code>Source</code>:</p>
      <div class="codeblock" data-lang="batch">
        <div class="code-head"><span class="lang">Batch</span><button class="copy" type="button" data-copy>Copy</button></div>
<pre>Source\\tools\\build_msvc.bat
Source\\tools\\package_windows.bat 0.1.1</pre>
      </div>
      <p>Set <code>BRAVO_SOURCE_DIR</code> to a Bravo <code>Source</code> folder to run
        Easy-Code's lint drift guard against the runtime sources, and
        <code>BRAVO_REAL_RUNTIME</code> to a real <code>bravo.exe</code> to run its
        end-to-end Check test.</p>
      <p>Repositories:
        <a href="https://github.com/g33k-dev-yt/bravo" target="_blank" rel="noopener">g33k-dev-yt/bravo</a>,
        <a href="https://github.com/g33k-dev-yt/bravoge" target="_blank" rel="noopener">g33k-dev-yt/bravoge</a> and
        <a href="https://github.com/g33k-dev-yt/easy-code" target="_blank" rel="noopener">g33k-dev-yt/easy-code</a>.</p>
    </div>
  </section>"""


# --------------------------------------------------------------- legal page

def legal_body() -> str:
    return """
  <section class="wrap page-head">
    <nav class="crumbs" aria-label="Breadcrumb"><a href="index.html">Home</a> / Legal</nav>
    <h1>Legal</h1>
    <p class="sub">Plain words about privacy, storage, terms and licenses for this
      site and the Bravo software. No lawyers were hidden in the footer.</p>
    <ul class="doc-index">
      <li><a href="#privacy">Privacy</a></li>
      <li><a href="#cookies">Cookies</a></li>
      <li><a href="#terms">Terms</a></li>
      <li><a href="#licenses">Licenses</a></li>
    </ul>
  </section>

  <section class="wrap" id="privacy">
    <div class="doc-section">
      <h2>Privacy</h2>
      <p class="updated">Last updated: 16 December 2026</p>
      <ul>
        <li><b>No accounts, no analytics, no advertising, no third-party scripts.</b>
          This is a static site; every file is served from this domain.</li>
        <li><b>Server logs:</b> the host (Vercel) keeps standard request logs
          (IP address, user agent, requested path, time) to run and secure the
          service. The site owner does not build profiles from them and does not
          share them.</li>
        <li><b>Downloads</b> are plain files. The software does not send telemetry.
          Bravo, BravoGE and Easy-Code store projects, scripts, saves and settings
          on your computer (or SD card) only.</li>
        <li><b>Local storage:</b> one entry (<code>bravo-consent</code>) remembers
          your answer to the storage notice. Nothing else is stored.</li>
        <li><b>Links to GitHub:</b> downloads and release pages link to GitHub;
          GitHub's own privacy policy applies once you are there.</li>
      </ul>
    </div>
  </section>

  <section class="wrap" id="cookies">
    <div class="doc-section">
      <h2>Cookies</h2>
      <p class="updated">Last updated: 16 December 2026</p>
      <p>This site sets <b>no cookies</b> - neither its own nor from third parties.
        No fonts, images or scripts are loaded from other domains. The storage
        notice stores your click in <code>localStorage</code> under
        <code>bravo-consent</code>; it is never sent anywhere and you can clear
        it in your browser at any time.</p>
    </div>
  </section>

  <section class="wrap" id="terms">
    <div class="doc-section">
      <h2>Terms</h2>
      <p class="updated">Last updated: 16 December 2026</p>
      <ul>
        <li>Bravo, BravoGE, Easy-Code and the games in the launcher are provided
          <b>as they are</b>, in beta, without warranty of any kind. Back up your
          projects and saves before trying new builds.</li>
        <li>You may download and use the packages for free, on your own
          computers and handhelds, and share the unmodified packages with a link
          to this site or the GitHub releases.</li>
        <li>Do not repackage the software as your own product or remove the
          Moron Bytes Game Studio notices from the binaries.</li>
        <li>Downloads are checked with SHA-256 (see
          <a href="index.html#download">downloads</a>); if a hash does not match,
          do not run the file.</li>
        <li>The site may change or remove builds without notice; old releases
          stay on GitHub as pre-releases.</li>
      </ul>
    </div>
  </section>

  <section class="wrap" id="licenses">
    <div class="doc-section">
      <h2>Licenses</h2>
      <p class="updated">Last updated: 16 December 2026</p>
      <h3>Site</h3>
      <ul>
        <li>All pixel art on this site (logo, covers, console, Open Graph
          images) is generated for this site by scripts in the Bravo repository.</li>
        <li>Fonts: <b>Press Start 2P</b> by CodeMan38 and <b>VT323</b> by Peter
          Hull, both under the SIL Open Font License 1.1, self-hosted.</li>
      </ul>
      <h3>Bravo, BravoGE and Easy-Code</h3>
      <ul>
        <li>No open-source license file is currently published for the Bravo,
          BravoGE or Easy-Code source code; the source on GitHub is visible for
          reading and building. All other rights belong to Moron Bytes Game Studio.</li>
        <li><b>Qt 6</b> (used by BravoGE and Easy-Code, bundled with the installers)
          is available under the GNU LGPL v3. The Qt libraries sit next to
          <code>BravoGE.exe</code> and <code>EasyCode.exe</code> in the portable
          builds and can be replaced.</li>
        <li><b>SDL2</b> (Bravo platform layer) - zlib license.</li>
        <li><b>miniz</b> (ZIP reading/writing) - MIT license. <b>zlib</b> -
          zlib license.</li>
        <li>The four included games are part of Bravo, made for this project.</li>
      </ul>
    </div>
  </section>"""


# ------------------------------------------------------------------ 404 page

def not_found_body() -> str:
    return """
  <section class="wrap page-head">
    <span class="kicker">Error 404</span>
    <p class="big404">404</p>
    <div class="pixels" aria-hidden="true"><span></span><span></span><span></span><span></span><span></span></div>
    <h1>This cartridge is empty.</h1>
    <p class="sub">The page you asked for is not on this site. Check the address,
      or start again from one of these:</p>
    <div class="cta">
      <a class="btn small" href="index.html">Home</a>
      <a class="btn small dark" href="docs.html">Docs</a>
      <a class="btn small dark" href="changelog.html">Changelog</a>
      <a class="btn small dark" href="index.html#download">Downloads</a>
    </div>
  </section>"""


# ------------------------------------------------------------------ changelog

def build_changelog(releases: list[dict]) -> str:
    ordered = sorted(releases, key=lambda r: r.get("published", ""), reverse=True)
    parts = []
    for r in ordered:
        repo_name = {"bravoge": "BravoGE", "easy-code": "Easy-Code"}.get(r["repo"], "Bravo")
        title = ascii_fold(r["name"] or r["tag"])
        badges = ""
        if r.get("prerelease"):
            badges += '<span class="badge pink">Beta - pre-release</span>'
        badges += f'<span class="badge muted">{repo_name}</span>'
        notes = md_to_html(r.get("body", "")) or "<p>No release notes.</p>"
        assets = "".join(
            f'<a href="{esc(a.get("url", ""))}" target="_blank" rel="noopener">{esc(a["name"])} ({fmt_size(a.get("size", 0))})</a>'
            for a in r.get("assets", []))
        asset_line = f'<p class="release-assets">Downloads: {assets}</p>' if assets else ""
        parts.append(f"""
    <article class="release" id="{esc(r['tag'])}">
      <div class="release-head">
        <h2>{esc(title)}</h2>{badges}
        <span class="release-meta">{fmt_date(r.get('published', ''))} | {esc(r['tag'])}</span>
      </div>
      <div class="release-body">
        {notes}
        {asset_line}
        <p class="release-assets"><a href="{esc(r.get('url', ''))}" target="_blank" rel="noopener">Release page on GitHub &gt;&gt;</a></p>
      </div>
    </article>""")
    body = f"""
  <section class="wrap page-head">
    <nav class="crumbs" aria-label="Breadcrumb"><a href="index.html">Home</a> / Changelog</nav>
    <h1>Changelog</h1>
    <p class="sub">Generated from the real GitHub release notes of Bravo, BravoGE and
      Easy-Code every time the site is built. Newest first; every entry links to its
      release page. Beta builds are pre-releases.</p>
  </section>
  <section class="wrap">
{''.join(parts)}
  </section>"""
    return layout("changelog", "Changelog - Bravo, BravoGE and Easy-Code", 
                  "Every Bravo, BravoGE and Easy-Code release, rendered from the real GitHub release notes.",
                  "changelog", body)


# --------------------------------------------------------------------- main

def main() -> int:
    releases = fetch_releases()
    hashes = collect_hashes(releases)

    pages = {
        "index": build_index(hashes),
        "docs": layout("docs", "Docs - Bravo, EasyScript, BravoGE, Easy-Code and R36S",
                       "Bravo and EasyScript reference, command line tools, the BravoGE 0.3.2 Beta workspace, Easy-Code 0.1.1 Beta and R36S setup.",
                       "docs", docs_body()),
        "legal": layout("legal", "Legal - Bravo",
                        "Privacy, cookies, terms and licenses for the Bravo website and software.",
                        "legal", legal_body()),
        "404": layout("404", "404 - Bravo", "This cartridge is empty. The page was not found.",
                      "404", not_found_body()),
        "changelog": build_changelog(releases),
    }
    for slug, text in pages.items():
        path = SITE / f"{slug}.html"
        # keep everything ASCII for the pixel fonts
        bad = sorted({c for c in text if ord(c) > 127})
        if bad:
            problems.append(f"{slug}.html has non-ASCII characters: {bad[:8]}")
        path.write_text(text, encoding="utf-8", newline="\n")
        print(f"wrote {path.relative_to(SITE)} ({len(text.encode('utf-8'))} bytes)")

    today = datetime.date.today().isoformat()
    sm_urls = [
        (BASE_URL + "/", "1.0"),
        (BASE_URL + "/docs", "0.9"),
        (BASE_URL + "/changelog", "0.9"),
        (BASE_URL + "/legal", "0.5"),
    ]
    sitemap = ['<?xml version="1.0" encoding="UTF-8"?>',
               '<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">']
    for url, prio in sm_urls:
        sitemap.append(f"  <url><loc>{url}</loc><lastmod>{today}</lastmod><priority>{prio}</priority></url>")
    sitemap.append("</urlset>")
    (SITE / "sitemap.xml").write_text("\n".join(sitemap) + "\n", encoding="utf-8")
    (SITE / "robots.txt").write_text(
        "User-agent: *\nAllow: /\n\nSitemap: https://bravo-emu.vercel.app/sitemap.xml\n",
        encoding="utf-8")
    manifest = {
        "name": "BRAVO - a tiny fantasy console", "short_name": "BRAVO",
        "description": "Bravo: 160x120 fantasy console, EasyScript games and the BravoGE editor.",
        "start_url": "/", "scope": "/", "display": "standalone",
        "background_color": "#171A21", "theme_color": "#171A21",
        "icons": [
            {"src": "icons/icon-192.png", "sizes": "192x192", "type": "image/png"},
            {"src": "icons/icon-512.png", "sizes": "512x512", "type": "image/png"},
            {"src": "icons/maskable-512.png", "sizes": "512x512", "type": "image/png", "purpose": "maskable"},
        ],
    }
    (SITE / "manifest.webmanifest").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print("wrote sitemap.xml, robots.txt, manifest.webmanifest")

    if problems:
        print("\nPROBLEMS:")
        for p in problems:
            print(" -", p)
        return 1
    print("site built, no drift")
    return 0


if __name__ == "__main__":
    sys.exit(main())
