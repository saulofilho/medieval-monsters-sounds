# Licensing

MEDIEVAL MONSTERS SOUNDS is **MPL-2.0** (the full text is in `LICENSE`). Every source file carries an
`SPDX-License-Identifier: MPL-2.0` header and MPL's Exhibit A notice, kept as they came.
- If you change one of these files and distribute it, publish your change to that file under MPL-2.0.
- Files of your own that you build with it (a platform, an app, a closed library such as JieLi's Bluetooth stack) may
  use any licence.

## Where the code comes from

The firmware is a fork of an MPL-2.0 FM-1 groovebox by **Michael P Jones (Quixotic7)**, built on his **FIZZ**
(github.com/Quixotic7/FIZZ): the sequencer, the controls, the effects, the pixel kit, the screens' structure, the
voice pool and the port to the FM-1 are his work, and every file of it keeps its MPL-2.0 header. What this project
adds or changes is MPL-2.0 too.

| Code | Author | Licence |
|---|---|---|
| Everything in `core/`, `firmware/`, `tools/` and `art-mm/` not named below | Michael P Jones (Quixotic7), FIZZ and its additions; changes by saulofilho | MPL-2.0 |
| FM TONE and the effects (`core/voice/quad/eng_quad.c`, `quad_tables.h`, `quad_times.h`; `core/voice/fx/cr_fx.c`, `cr_ram.h`, `fz_out.c`), from ChoralRoot FM-1 v0.25.1 | Michael P Jones (ChoralRoot's author) | MPL-2.0 |
| The building blocks, tables and voice parts that replace Felucca's (`core/voice/quad/fz_*.h`, `tools/gen_fz_tables.py`) | FIZZ, written clean-room | MPL-2.0 |
| `core/tests/ref/cr_quad_ref.c`, `cr_fx_ref.c`: test oracles that compile ChoralRoot's own tree (Felucca code included), fetched into `tools/build/` at test time | Michael P Jones; they build GPL code | GPL-3.0-only (`LICENSES/GPL-3.0.txt`): development only, never part of the firmware |
| `firmware/fm1-base` (submodule): the FM-1 port, the installer's library and `felucca-bsp` | fm1-base (Charles Vestal); felucca-bsp and the update protocol and loader (Leo Kuroshita, Hügelton Instruments) | MPL-2.0, each file's header kept |
| `site/` (the manager, the try page's restyle, the site's scripts and styles), from the same author's web tools | Michael P Jones (Quixotic7); changes by saulofilho | MPL-2.0 |
| `site/install/` (`index.html`, `install.js`, `notes.js`, `fm1lib.js`): the install page | fm1-base's web installer (Charles Vestal; Leo Kuroshita, Hügelton Instruments), changes by Michael P Jones and saulofilho | MPL-2.0, each file's header kept |
| `site/index.html` (the home page and mood board), `tools/site/`, `PLAN.md`, `README.md`, `README.pt.md` | saulofilho | MPL-2.0 |
| `site/fonts/`: IM Fell English (Igino Marini) and UnifrakturCook (j. 'mach' wust) | SIL OFL 1.1 | served from the site |

Felucca (Leo Kuroshita, Hügelton Instruments) is where ChoralRoot began; FIZZ rewrote that code clean-room, and no
Felucca code remains in the firmware.

## Third parties in the firmware

| What | Licence | Where |
|---|---|---|
| plutovg v1.3.3 (Samuel Ugochukwu), the 2D drawing | MIT | `third_party/plutovg/` (`LICENSE`) |
| FreeType's rasterizer, stroker, math and types inside plutovg (`plutovg-ft-*`) | FreeType License (FTL) | `third_party/plutovg/source/FTL.TXT`. The binary credit: "Portions of this software are copyright © 2006 The FreeType Project (www.freetype.org). All rights reserved." Changes listed in `third_party/README.md` |
| stb_truetype, stb_image, stb_image_write (Sean Barrett), inside plutovg | MIT OR Unlicense | `third_party/plutovg/source/plutovg-stb-*.h` |
| Inter Tight (The Inter Project Authors), the type | SIL OFL 1.1 (no Reserved Font Name) | `assets/fonts/` (`OFL.txt`); embedded in `core/gfx/fonts_gen.h` |
| The SID model (`core/voice/sid/sid.c`, `sid.h`, `sidsynth.c`, `sidsynth.h`), from FM-1 SID (Joakim Eriksson, github.com/joakimeriksson/fm1-sid); changes are marked in the files | BSD-2-Clause, Copyright (c) 2026 Joakim Eriksson | `LICENSES/BSD-2-Clause.txt` |
| SAM, the Software Automatic Mouth (`core/voice/sam/`: `sam.c`, `render.c`, `reciter.c`, their headers and tables), Sebastian Macke's C port (github.com/s-macke/SAM) of Don't Ask Software's 1982 program | **none**: the port has no licence; the original's rights are SoftVoice, Inc.'s. Inherited from the base and **being removed**: the VOX of this project is its own formant chant (`say.c`, `say.h`, `sam_names.h` are MPL-2.0) | `core/voice/sam/README.md` |
| JieLi AC79 SDK files in the packages (`uboot.boot`, `cfg_tool.bin`, `cfg/eq_cfg_hw.bin`; the Bluetooth package also JieLi's Bluetooth libraries) | Apache-2.0 / JieLi's terms | not in this repository; read from the SDK at build time |

## Credits (designs and facts, no code)

- **SLOOP 2.6** (isod89, github.com/isod89/sloop-fm1): the designs of the Clean chain's one-block look-ahead
  limiter and of the stereo chorus's two taps, both written anew in ChoralRoot.
- **OMX-27** (okyeron/OMX-27, its Form sequencer and MIDI FX; contributors including j__r0d): the MIDI FX groups'
  mechanics, re-implemented from a behaviour description.
- **namesizer** (Michael P Jones, MIT) and its phonic-nonsense adaptation (Euan Goddard, MIT): the name ideas and the
  phonics grapheme lists in `core/seq/names.c`.
- **The TAP ape** (`core/ui/ape_poses.h`): traced from Michael P Jones's own artwork.
- **Elektron's Digitone**: FM TONE's design and measured envelope times.
- **Melodee** (Kerem Kilic): two saturation limits in the voice mix, through ChoralRoot.
- **Medieval Monsters** (Damien Kempf and Maria L. Gilbert, British Library, 2015): the subject and the look. The art
  here is original, drawn in the spirit of the manuscripts, not taken from the book.
