# SPDX-License-Identifier: MPL-2.0
"""The site's share thumbnail (og.png, 1200x630) and icons (icon.png, apple-touch-icon.png), drawn from the mood
board's own sprites, palette and font:  .venv/bin/python tools/site/gen_share.py docs/moodboard/index.html docs/moodboard"""
import re, sys, json
from PIL import Image
src, out = sys.argv[1], sys.argv[2]
h = open(src).read()
PAL = {k: v for k, v in re.findall(r'(\w):\["(#[0-9A-F]{6})"', h)}
def rgb(c): c = PAL[c]; return tuple(int(c[i:i+2], 16) for i in (1, 3, 5))
spr = {}
for name, body in re.findall(r'  (\w+): \{ rows: \[(.*?)\]', h, re.S):
    spr[name] = re.findall(r'"([^"]*)"', body)
F3 = dict(re.findall(r'"?([A-Z0-9 \-./:])"?:"([01]{15})"', h))
def put(img, name, x, y, flip=False):
    rows = spr[name]; w = max(len(r) for r in rows)
    for j, r in enumerate(rows):
        for i, c in enumerate(r):
            if c in " .": continue
            img.putpixel((x + (w - 1 - i if flip else i), y + j), rgb(c))
def text(img, s, x, y, c, sc=1):
    for ch in s:
        g = F3.get(ch, F3[" "])
        for k in range(15):
            if g[k] == "1":
                for a in range(sc):
                    for b in range(sc): img.putpixel((x + (k % 3) * sc + a, y + (k // 3) * sc + b), rgb(c))
        x += 4 * sc
W, H = 240, 126
img = Image.new("RGB", (W, H), rgb("p"))
import random; random.seed(7)
for _ in range(220): img.putpixel((random.randrange(W), random.randrange(H)), rgb("q"))
# title
t1, t2 = "MEDIEVAL MONSTERS", "SOUNDS"
text(img, t1, (W - (len(t1) * 12 - 3)) // 2, 10, "k", 3)
text(img, t2, (W - (len(t2) * 12 - 3)) // 2, 30, "R", 3)
sub = "A BESTIARY GROOVEBOX FOR THE FM-1"
text(img, sub, (W - (len(sub) * 4 - 1)) // 2, 52, "s")
# the vine and the six beasts
import math
for x in range(4, W - 4): img.putpixel((x, 112 + round(math.sin(x / 6) * 1.5)), rgb("G"))
for x in range(10, W - 10, 13): img.putpixel((x, 109 + round(math.sin(x / 6) * 1.5)), rgb("g")); img.putpixel((x+1, 109 + round(math.sin(x / 6) * 1.5)), rgb("g"))
L = [("cyno", 6, 93), ("monk", 44, 92), ("wyrm", 76, 92), ("blem", 118, 96), ("snail", 150, 95), ("hare", 196, 94)]
for n, x, y in L: put(img, n, x, y, n == "wyrm")
img.resize((W * 5, H * 5), Image.NEAREST).save(out + "/og.png")
# the icon: an illuminated M
ic = Image.new("RGBA", (16, 16), (0, 0, 0, 0))
for x in range(16):
    for y in range(16):
        ic.putpixel((x, y), rgb("Y") + (255,) if x in (0, 15) or y in (0, 15) else rgb("B") + (255,))
for x in range(1, 15, 3): ic.putpixel((x, 1), rgb("W") + (255,)); ic.putpixel((x, 14), rgb("W") + (255,))
M = ["10001", "11011", "10101", "10001", "10001"]
for j, row in enumerate(M):
    for i, c in enumerate(row):
        if c == "1":
            for a in range(2):
                for b in range(2): ic.putpixel((3 + i * 2 + a, 3 + j * 2 + b), rgb("Y") + (255,))
ic.resize((32, 32), Image.NEAREST).save(out + "/icon.png")
ic.resize((180, 180), Image.NEAREST).save(out + "/apple-touch-icon.png")
print("ok", list(spr))
