# SPDX-License-Identifier: MPL-2.0
"""The home page's beasts (site/index.html SPR) into the pages' pixel library (site/js/pxart.js) as BEAST_<NAME>, in
its 16-colour indices, so the manager and the other pages draw the same beasts.   python3 tools/site/beasts_pxart.py"""
import json, re, pathlib
ROOT = pathlib.Path(__file__).resolve().parents[2]
h = (ROOT / "site/index.html").read_text()
spr = {n: re.findall(r'"([^"]*)"', b) for n, b in re.findall(r'  (\w+): \{ rows: \[(.*?)\]', h, re.S)}
# the pigment letters -> pxart.js's palette indices (tools/site/retheme.py maps those to the same pigments)
IDX = {"k": 0, "W": 1, "M": 2, "b": 14, "r": 4, "G": 5, "B": 6, "Y": 7, "O": 8, "s": 9, "R": 10, "u": 11, "w": 12,
       "g": 13, "q": 15, "p": 15}
js_path = ROOT / "site/js/pxart.js"
js = js_path.read_text()
pre, data = js.split("export const PXART = ", 1)
obj = json.loads(data.rstrip().rstrip(";"))
for n, rows in spr.items():
    w = max(len(r) for r in rows)
    obj["spr"]["BEAST_" + n.upper()] = ["".join("." if c in " ." else format(IDX[c], "x") for c in r.ljust(w)) for r in rows]
js_path.write_text(pre + "export const PXART = " + json.dumps(obj, separators=(",", ":")) + ";\n")
print("beasts:", ", ".join("BEAST_" + n.upper() for n in spr))
