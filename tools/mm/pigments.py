# SPDX-License-Identifier: MPL-2.0
"""MM SOUNDS: the screen's sixteen colours, the manuscript's pigments, one for each of the base's sixteen (same index,
about the same lightness, so every screen keeps its contrast). The one place they are listed: applied to the colour
headers (core/ui/px.h, core/ui/ui.h, core/ui/ui_presets.c), the port's messages (firmware/app/app.c) and the art
library (art-mm/mmlib.py).       python3 tools/mm/pigments.py"""
import pathlib, re
ROOT = pathlib.Path(__file__).resolve().parents[2]
PIGMENTS = [   # index: the base's colour -> the pigment
    ("000000", "1E140E", "iron-gall ink (the ground)"), ("FFFFFF", "F7F3E6", "lead white"),
    ("813338", "9E2B3A", "madder lake"), ("75CEC8", "9CC5B8", "pale verdigris"), ("8E3C97", "7A3B5C", "murrey"),
    ("56AC4D", "3E8A5E", "verdigris"), ("2E2C9B", "2F4FA2", "azurite"), ("EDF171", "E2BE4E", "shell gold"),
    ("8E5029", "C99A3A", "ochre"), ("553800", "6B4A2E", "sepia"), ("C46C71", "C8402A", "vermilion"),
    ("4A4A4A", "4A3324", "umber"), ("7B7B7B", "8A7A62", "warm grey wash"), ("A9FF9F", "8DA845", "sap green"),
    ("706DEB", "7E9BD6", "pale azure"), ("B2B2B2", "CDBE98", "parchment shade"),
]
PARCHMENT = "E9DFC4"   # the folio's page (not one of the sixteen: drawn as its own colour)
OLD = {o: n for o, n, _ in PIGMENTS}

def hexfix(s):
    return re.sub(r"0x(" + "|".join(OLD) + r")u", lambda m: "0x" + OLD[m.group(1).upper()].lower() + "u", s, flags=re.I)

def rgbfix(s):
    def one(m):
        h = "".join(f"{int(x, 16):02X}" for x in m.groups())
        if h not in OLD: return m.group(0)
        n = OLD[h]; return f"RGB(0x{n[0:2].lower()}, 0x{n[2:4].lower()}, 0x{n[4:6].lower()})"
    return re.sub(r"RGB\(0x([0-9a-fA-F]{2}), 0x([0-9a-fA-F]{2}), 0x([0-9a-fA-F]{2})\)", one, s)

def main():
    for rel in ("core/ui/px.h", "core/ui/ui.h", "core/ui/ui_presets.c"):
        p = ROOT / rel; p.write_text(hexfix(p.read_text()))
    p = ROOT / "firmware/app/app.c"; p.write_text(rgbfix(p.read_text()))
    p = ROOT / "art-mm/mmlib.py"; s = p.read_text()
    def tup(m):
        h = "".join(f"{int(x, 16):02X}" for x in m.groups())
        if h not in OLD: return m.group(0)
        n = OLD[h]; return f"(0x{n[0:2]}, 0x{n[2:4]}, 0x{n[4:6]})"
    p.write_text(re.sub(r"\(0x([0-9A-Fa-f]{2}), 0x([0-9A-Fa-f]{2}), 0x([0-9A-Fa-f]{2})\)", tup, s))
    print("pigments: applied")

if __name__ == "__main__":
    main()
