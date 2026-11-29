#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""MM SOUNDS: the beasts, from the site's home page (site/index.html, the one place they are drawn) into the firmware's
sprites (art-mm/sprites.txt, between "# BEGIN BEASTS" and "# END BEASTS"): BEAST_<NAME> at rest and BEAST_<NAME>_HIT
(the rest with its hit drawn over), in the art library's letters for the sixteen pigments (tools/mm/pigments.py).
Run it after changing a beast on the page, then tools/mm/gen_art.py.          python3 tools/mm/beasts.py"""
import pathlib, re
ROOT = pathlib.Path(__file__).resolve().parents[2]
# the page's pigment letters -> art-mm's (mmlib.CH: k W R C P G B Y O N r d g l b L, by index 0..15)
LETTER = {"k": "k", "W": "W", "M": "R", "R": "r", "r": "L", "G": "G", "g": "l", "B": "B", "b": "b", "Y": "Y",
          "O": "O", "s": "N", "u": "d", "w": "g", "q": "L", "p": "L"}
PAGE = (ROOT / "site/index.html").read_text()


def sprites():
    out = {}
    for name, body in re.findall(r"  (\w+): \{ rows: \[(.*?)\]", PAGE, re.S):
        rows = re.findall(r'"([^"]*)"', body)
        m = re.search(r"  " + name + r": \{ rows: \[.*?\],\s*hit: \[(.*?)\] \}", PAGE, re.S)
        hit = re.findall(r'"([^"]*)"', m.group(1)) if m else []
        out[name] = (rows, hit)
    return out


def grid(rows, hit, w, h):
    g = [[" "] * w for _ in range(h)]
    for layer in (rows, hit):
        for j, r in enumerate(layer):
            for i, c in enumerate(r):
                if c not in " .":
                    g[j][i] = c
    return ["".join("." if c == " " else LETTER[c] for c in r) for r in g]


def main():
    blocks = ["# BEGIN BEASTS (tools/mm/beasts.py from site/index.html: do not edit here)"]
    for name, (rows, hit) in sprites().items():
        w = max(max(len(r) for r in rows), max((len(r) for r in hit), default=0))
        h = len(rows)
        blocks.append(f"= BEAST_{name.upper()}")
        blocks += grid(rows, [], w, h)
        if hit:
            blocks.append(f"= BEAST_{name.upper()}_HIT")
            blocks += grid(rows, hit, w, h)
    blocks.append("# END BEASTS")
    p = ROOT / "art-mm/sprites.txt"
    s = p.read_text()
    s = re.sub(r"\n?# BEGIN BEASTS.*?# END BEASTS\n?", "\n", s, flags=re.S).rstrip("\n")
    p.write_text(s + "\n" + "\n".join(blocks) + "\n")
    print("beasts:", ", ".join(n.upper() for n in sprites()))


if __name__ == "__main__":
    main()
