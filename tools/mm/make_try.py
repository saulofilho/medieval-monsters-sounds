#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""MM SOUNDS's site: the Try page (site/try/), from the browser emulator.

  python3 firmware/build.py --web      the emulator: firmware/app/build/emu/ (app.wasm, worklet.js, index.html)
  python3 tools/mm/make_try.py         site/try/: those files, the page in the site's look

The emulator's page is fm1-base's (its panel, its keyboard and screen reader support): this keeps all of it and
changes what it looks like: the site's folio (css/folio.css, its own fonts), the site's head with its links. site/try/ is committed
(the Pages workflow compiles nothing); site/try/build.json says which commit's code the wasm is.
"""
import hashlib
import json
import pathlib
import re
import subprocess
import sys

REPO = pathlib.Path(__file__).resolve().parents[2]
EMU = REPO / "firmware" / "app" / "build" / "emu"
OUT = REPO / "site" / "try"

STYLE = """
/* MM SOUNDS's folio look over fm1-base's page (tools/mm/make_try.py; the rest is css/folio.css) */
:root, :root[data-theme="dark"], :root:not([data-theme="light"]) {
  --ground: #E9DFC4; --ink: #2B1D14; --muted: #6B4A2E; --rule: #CDBE98; --accent: #C8402A; --teal: #3E8A5E;
  --card: rgba(247,243,230,.7); --bad: #9E2B3A; --focus: #2F4FA2; color-scheme: light; }
body.folio { padding-inline: 0; }
.folio main { padding: 0 16px; }
header.folio-head { display: block; }
header.folio-head nav { margin-left: 0; }
.folio .help h2, .folio .speak summary h2 { font: 700 24px/1.2 "UnifrakturCook", "IM Fell English", serif; border: 0;
  margin: 0 0 4px; padding: 0; }
.folio .help h2::before { content: "¶ "; color: #2F4FA2; }
.folio .speak summary h2::before { content: none; }
.start button { font: 700 22px "IM Fell English", Georgia, serif; border-radius: 6px; background: #C8402A; color: #F7F3E6;
  border: 2px solid #2B1D14; box-shadow: 3px 3px 0 #2B1D14; }
.start button::first-letter { font-family: "UnifrakturCook", serif; }
.bar button, .speak button { border: 2px solid #2B1D14; border-radius: 6px; background: #F7F3E6; box-shadow: 2px 2px 0 #6B4A2E; }
.bar button[aria-pressed="true"] { background: #2B1D14; color: #F7F3E6; }
.speak { border: 1px solid #CDBE98; border-left: 4px solid #C8402A; border-radius: 6px; }
.device { filter: drop-shadow(0 8px 18px rgba(43,29,20,.3)); }
kbd { background: #F7F3E6; border: 1px solid #6B4A2E; }
"""

HEAD = """<header class="folio-head">
  <nav class="topnav" aria-label="Pages">
    <a class="home" href="../" aria-label="Medieval Monsters Sounds, home"><b>M</b>M <b>S</b>ounds</a>
    <a href="../">Home</a>
    <a href="./" aria-current="page">Try</a>
    <a href="../install/">Install</a>
    <a href="../manager/">Manager</a>
    <a href="https://github.com/saulofilho/medieval-monsters-sounds/blob/main/PLAYING.md">Guide</a>
    <a href="https://github.com/saulofilho/medieval-monsters-sounds">Source</a>
  </nav>
  <img class="vine" src="../img/vine.png" width="240" height="46" alt="">
  <h1><span class="cap">T</span>ry it in the browser</h1>
  <hr class="gilt">
  <p class="lede">The code the FM-1 runs, in this page: press <strong>Switch on</strong>, then PLAY. What you save stays in this browser.</p>
</header>"""

FOOT = """<footer class="folio-foot">
<p>Like it? <a href="../install/">Put it on your FM-1</a>. How to play: <a href="https://github.com/saulofilho/medieval-monsters-sounds/blob/main/PLAYING.md">PLAYING.md</a>.</p>
</footer>
</body>"""


def main():
    src = EMU / "index.html"
    if not src.exists():
        sys.exit(f"{src}: build the emulator first (python3 firmware/build.py --web)")
    html = src.read_text()
    n = 0

    def sub(pat, rep, count=1, flags=0):
        nonlocal html, n
        html, k = re.subn(pat, lambda m: rep, html, count=count, flags=flags)
        if k < 1:
            sys.exit(f"make_try: the emulator's page has changed: no match for {pat!r}")
        n += k

    sub(r'<link rel="preconnect"[^>]*>\n', "", count=0)
    sub(r'<link rel="stylesheet" href="https://fonts\.googleapis\.com[^>]*>\n', "")
    sub(r"</style>", STYLE + "</style>")
    sub(r"<header>\s*<h1>[^<]*</h1>\s*</header>", HEAD, flags=re.S)
    sub(r"</body>", FOOT)
    sub(r"<body>", '<body class="folio">')
    sub(r"<title>[^<]*</title>", '<title>Try · Medieval Monsters Sounds</title>\n<link rel="icon" type="image/png" sizes="32x32" href="../icon.png">\n<link rel="apple-touch-icon" href="../apple-touch-icon.png">\n<link rel="stylesheet" href="../fonts/fonts.css">\n<link rel="stylesheet" href="../css/folio.css">')
    sub(r"'Barlow Semi Condensed', 'Arial Narrow', Arial, sans-serif", "'IM Fell English', Georgia, serif", count=0)
    if "fonts.g" in html:
        sys.exit("make_try: the page still loads a web font")
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "index.html").write_text(html)
    files = {}
    for f in sorted(EMU.iterdir()):
        if f.is_file() and f.name != "index.html":
            b = f.read_bytes()
            (OUT / f.name).write_bytes(b)
            files[f.name] = {"bytes": len(b), "sha256": hashlib.sha256(b).hexdigest()}
    commit = subprocess.run(["git", "rev-parse", "HEAD"], cwd=REPO, capture_output=True, text=True).stdout.strip()
    dirty = bool(subprocess.run(["git", "status", "--porcelain", "--", "core", "firmware/app", "firmware/build.py"],
                                cwd=REPO, capture_output=True, text=True).stdout.strip())
    prev = OUT / "build.json"
    if prev.exists():
        old = json.loads(prev.read_text())
        if old.get("files") == files:   # the same wasm: keep the commit it was built from, not today's
            commit, dirty = old["commit"], old["dirty"]
    (OUT / "build.json").write_text(json.dumps({"commit": commit, "dirty": dirty, "files": files}, indent=2) + "\n")
    print(f"site/try: index.html ({n} changes), {', '.join(files)}; {commit[:7]}{' +changes' if dirty else ''}")


if __name__ == "__main__":
    main()
