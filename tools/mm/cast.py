#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""MM SOUNDS: the screens' cast, redrawn medieval at the base's sizes (so every screen's layout holds): the agent is a
little monk, the robots red imps, the sentries stone gargoyles, the villain's face a green man, floors and lifts stone
and wood, the terminal a lectern, the villain's machine (VILLAIN_BIG, 100 x 88) an abbey's front whose rose window
lights (VILLAIN_HA, 40 x 31, over it at 33, 27). Writes those blocks of art-mm/sprites.txt; then tools/mm/gen_art.py.
The sprites keep their old names (the screens' code names them).        python3 tools/mm/cast.py"""
import math, pathlib, re
ROOT = pathlib.Path(__file__).resolve().parents[2]

MONK = ["...NNN...", "..NLLLN..", "..LkLkL..", "..LLLLL..", "...LLL...", "..NNNNN..", ".NNNdNNN.", ".NLNdNLN.",
        ".NNNdNNN.", "..NNNNN..", "..NNNNN..", "..NNYNN..", "..NNNNN..", "..NNNNN..", ".NNNNNNN.", ".kk...kk."]
def legs(a, b, c): return MONK[:13] + [a, b, c]
CAST = {
    "AGENT_STAND": MONK,
    "AGENT_RUN1": legs("..NNNNN..", ".NNN.NNN.", "kk.....kk"),
    "AGENT_RUN2": legs("..NNNNN..", "..NNNNN..", "...kkk..."),
    "AGENT_RUN3": legs("..NNNNN..", ".NNN.NNN.", ".kk...kk."),
    "AGENT_FLIP": ["....NNNN....", "..NNNNNNNN..", ".NNLLLNNNNN.", ".NLkLkLNNNN.", "NNLLLLLNNNNN", "NNNLLLNNNYNN",
                   "NNNNNNNNNYNN", "NNNNNdNNNNNN", ".NNNNdNNNNN.", ".NNLNNNNLNN.", "..NNNNNNNN..", "....kkkk...."],
    "AGENT_ZAP": ["..Y.Y.Y..", "..rrrrr..", "..rLLLr..", "..LkLkL..", "..LLLLL..", ".Y.LLL.Y.", "..rrrrr..",
                  ".rrrdrrr.", ".rLrdrLr.", ".rrrdrrr.", "..rrrrr..", "..rrYrr..", "..rrrrr..", "..rrrrr..",
                  ".rrrrrrr.", ".kk...kk."],
    "ROBOT1": [".k.......k.", ".rk.....kr.", "..rrrrrrr..", ".rrWkrWkrr.", ".rrrrrrrrr.", ".rrkWkWkrr.",
               "..rrrrrrr..", ".RRrrrrrRR.", "R.RRrrrRR.R", "..RRRRRRR..", "..RR...RR..", ".kk.....kk."],
    "ROBOT2": [".k.......k.", ".rk.....kr.", "..rrrrrrr..", ".rrWkrWkrr.", ".rrrrrrrrr.", ".rrkYYYkrr.",
               "..rrYYYrr..", ".RRrrYrrRR.", "R.RRrrrRR.R", "..RRRRRRR..", "..RR...RR..", ".kk.....kk."],
    "SENTRY1": ["..g.....g..", "..gg...gg..", "...ggggg...", "..gLkgkLg..", "..ggggggg..", "..gdWdWdg..",
                ".ggggggggg.", "gLggggggggL", ".ggLggggLg.", "..ggggggg..", ".LLLLLLLLL.", ".ddddddddd.",
                ".LLLLLLLLL.", "kkkkkkkkkkk"],
    "SENTRY2": ["..g.....g..", "..gg...gg..", "...ggggg...", "..gYkgkYg..", "..ggggggg..", "..gdYYYdg..",
                ".gggYYYggg.", "gLgggYgggL.", ".ggLggggLg.", "..ggggggg..", ".LLLLLLLLL.", ".ddddddddd.",
                ".LLLLLLLLL.", "kkkkkkkkkkk"],
    "VILLAIN": [".l.GG.lll.GG.l..", "lGlGllGGGllGlGl.", "GllGLLLLLLGllGG.", "lGLLLLLLLLLLGlG.", "GLLkkLLLLkkLLGl.",
                "lLLWkLLLLWkLLLG.", "GLLLLLNNLLLLLLG.", "lLLLLLNNLLLLLLl.", "GLLLLLLLLLLLLLG.", "lGLLRRRRRRLLGl..",
                ".GlLLkkkkLLlG...", "..GlLLLLLLlG....", "...GlGLLGlG.....", "....lGGGGl......", ".....llll.......",
                "................"],
    "VILLAIN_TALK": [".l.GG.lll.GG.l..", "lGlGllGGGllGlGl.", "GllGLLLLLLGllGG.", "lGLLLLLLLLLLGlG.",
                     "GLLkkLLLLkkLLGl.", "lLLWkLLLLWkLLLG.", "GLLLLLNNLLLLLLG.", "lLLLLLNNLLLLLLl.",
                     "GLLLLLLLLLLLLLG.", "lGLLRkkkkRLLGl..", ".GlLRRRRRRlG....", "..GlLLLLLLlG....",
                     "...GlGLLGlG.....", "....lGGGGl......", ".....llll.......", "................"],
    "LIFT": ["OOOOOOOO", "NONONONO", "dddddddd"],
    "RAIL": [".O..", "..O.", ".O..", "..O."],
    "FLOOR": ["LLLLgLLL", "gggggggg", "LLgLLLLL", "dddddddd"],
    "FLOOR_LIT": ["YYYYOYYY", "OOOOOOOO", "YYOYYYYY", "NNNNNNNN"],
    "TERMINAL": ["..WWWWkWWWWW..", ".WLLLLkLLLLLW.", ".WLgLgkgLgLLW.", ".WLLLLkLLLLLW.", "..NNNNNNNNNN..",
                 ".....NNNN.....", "......NN......", "......NN......", "......NN......", "......NN......",
                 "....NNNNNN....", "...dddddddd..."],
}


def abbey():
    """the abbey's front, 100 x 88: two towers with spires, the nave's gable, the rose window, the door"""
    W, H = 100, 88
    g = [["." for _ in range(W)] for _ in range(H)]
    def put(x, y, c):
        if 0 <= x < W and 0 <= y < H: g[y][x] = c
    def stone(x0, y0, x1, y1):
        for y in range(y0, y1):
            for x in range(x0, x1):
                mortar = y % 6 == 5 or (x + (3 if (y // 6) % 2 else 0)) % 9 == 0
                put(x, y, "g" if mortar else "L")
            put(x0, y, "d"); put(x1 - 1, y, "d")
    stone(8, 18, 28, 84); stone(72, 18, 92, 84)                     # the towers
    stone(28, 22, 72, 84)                                           # the nave
    for y in range(0, 18):                                          # the spires
        h = y * 10 // 18
        for x in range(18 - h, 18 + h + 1): put(x, y, "d" if x in (18 - h, 18 + h) else "g")
        for x in range(82 - h, 82 + h + 1): put(x, y, "d" if x in (82 - h, 82 + h) else "g")
    put(18, 0, "Y"); put(82, 0, "Y")
    for y in range(4, 22):                                          # the gable
        h = (y - 4) * 22 // 18
        for x in range(50 - h, 50 + h + 1): put(x, y, "d" if x in (50 - h, 50 + h) else "L")
    for y in range(1, 4): put(50, y, "Y")                           # its cross
    put(49, 2, "Y"); put(51, 2, "Y")
    for tx in (18, 82):                                             # lancet windows
        for wy in (30, 52):
            for y in range(wy, wy + 12):
                for x in range(tx - 2, tx + 2):
                    if y > wy + 1 or abs(x - tx + 0.5) < 1: put(x, y, "B")
            put(tx - 1, wy + 6, "b")
    cx, cy, R = 52, 42, 13                                           # the rose window
    for y in range(cy - R - 1, cy + R + 2):
        for x in range(cx - R - 1, cx + R + 2):
            d = math.hypot(x - cx + 0.5, y - cy + 0.5)
            if d <= R + 1:
                a = math.atan2(y - cy, x - cx)
                spoke = abs(math.sin(a * 4)) < 0.18
                put(x, y, "d" if d > R else "L" if spoke or abs(d - R * 0.45) < 0.8 else "B")
    for y in range(62, 84):                                          # the door
        for x in range(42, 62):
            if y > 66 or math.hypot(x - 51.5, y - 66) < 10:
                put(x, y, "k" if 43 < x < 60 else "O")
    for x in range(0, W): put(x, 84, "d"); put(x, 85, "N"); put(x, 86, "d"); put(x, 87, "k")
    return ["".join(r) for r in g]


def rose_lit():
    """the rose window lit (40 x 31 at 33, 27 over the front): stained glass, gold, vermilion and pale azure"""
    W, H = 40, 31
    cx, cy, R = 52 - 33, 42 - 27, 13
    g = [["." for _ in range(W)] for _ in range(H)]
    for y in range(H):
        for x in range(W):
            d = math.hypot(x - cx + 0.5, y - cy + 0.5)
            if d <= R:
                a = math.atan2(y - cy, x - cx)
                spoke = abs(math.sin(a * 4)) < 0.18
                ring = abs(d - R * 0.45) < 0.8
                pane = int((a + math.pi) / (math.pi / 4)) % 3
                g[y][x] = "L" if spoke or ring else ("Y" if d < R * 0.4 else "rbY"[pane])
    return ["".join(r) for r in g]


def main():
    CAST["VILLAIN_BIG"] = abbey()
    CAST["VILLAIN_HA"] = rose_lit()
    p = ROOT / "art-mm/sprites.txt"
    s = p.read_text()
    for name, rows in CAST.items():
        w = max(len(r) for r in rows)
        block = "\n".join(r.ljust(w, ".") for r in rows)
        pat = re.compile(r"(^= " + re.escape(name) + r"\n)((?:[^=#\n][^\n]*\n)+)", re.M)
        assert pat.search(s), name
        s = pat.sub(lambda m: m.group(1) + block + "\n", s, count=1)
    s = s.replace("# MM SOUNDS sprites, original pixel art in the spirit of 1980s C64 action-puzzle games.",
                  "# MM SOUNDS sprites: the screens' cast (tools/mm/cast.py) and the beasts (tools/mm/beasts.py).")
    p.write_text(s)
    print("cast:", ", ".join(CAST))


if __name__ == "__main__":
    main()
