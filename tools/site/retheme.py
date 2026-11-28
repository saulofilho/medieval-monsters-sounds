# SPDX-License-Identifier: MPL-2.0
"""The site's pages in the manuscript's pigments: every colour of the old 16-colour home-computer palette (and the
navy grounds the pages used) mapped to a pigment of the same lightness, so contrast stays where it was.
    python3 tools/site/retheme.py site tools/mm/make_try.py"""
import re, sys, pathlib
MAP = {
    "000000": "1E140E", "FFFFFF": "F7F3E6", "813338": "9E2B3A", "75CEC8": "9CC5B8", "8E3C97": "7A3B5C",
    "56AC4D": "3E8A5E", "2E2C9B": "2F4FA2", "EDF171": "E2BE4E", "8E5029": "B86A2E", "553800": "6B4A2E",
    "C46C71": "C8402A", "4A4A4A": "4A3324", "7B7B7B": "8A7A62", "A9FF9F": "8DA845", "706DEB": "7E9BD6",
    "B2B2B2": "CDBE98",
    # the pages' dark grounds (navy) become ink and umber
    "1A1846": "2B1D14", "0C0B2A": "21160F", "06051A": "160E09", "101030": "241811", "262363": "3A2819",
    "6366E0": "6F86C4", "5558D6": "5E78BC", "4347B8": "4A64A8", "3B3EA8": "3F579A", "B4B2FF": "C9D3EE",
    "79ADFF": "8FB0E0", "F2F2F6": "F2ECDD",
}
pat = re.compile(r"#(" + "|".join(MAP) + r")\b", re.I)
def fix(s):
    return pat.sub(lambda m: "#" + (MAP[m.group(1).upper()] if m.group(1).isupper() or m.group(1).isdigit()
                                   else MAP[m.group(1).upper()].lower()), s)
n = 0
for arg in sys.argv[1:]:
    p = pathlib.Path(arg)
    for f in ([p] if p.is_file() else [x for x in p.rglob("*") if x.suffix in (".html", ".css", ".js", ".mjs", ".py")]):
        s = f.read_text(); t = fix(s)
        if t != s: f.write_text(t); n += 1
print(f"retheme: {n} files")
