# MEDIEVAL MONSTERS SOUNDS

[![Available on the FM-1 Firmware Hub](https://img.shields.io/badge/FM--1%20Firmware%20Hub-available-2ea44f)](https://thefirmwarehub.com/firmware/medievalmonsterssounds/)

*[Leia em português](README.pt.md)*

**A medieval bestiary groovebox for the M-VAVE FM-1.** The monsters in the margins of an illuminated book play the
band: a shawm, a hurdy-gurdy, a psaltery, bells, a tabor and a Latin chant, with per-step sound locks and an abbey of
eight effects. Free and open source (MPL-2.0). Your FM-1 keeps its hardware; this replaces what runs on it, and you can
go back to M-VAVE's firmware at any time.

**Site:** <https://saulofilho.github.io/medieval-monsters-sounds/> ·
**[Try it in the browser](https://saulofilho.github.io/medieval-monsters-sounds/try/)** ·
**[Install](https://saulofilho.github.io/medieval-monsters-sounds/install/)** ·
**[Manager](https://saulofilho.github.io/medieval-monsters-sounds/manager/)** ·
**[Guide](PLAYING.md)** · **[Changes](CHANGELOG.md)**

<p>
<img src="site/img/title.png" width="240" alt="The title screen: a folio, an illuminated M, the beasts on the vine">
<img src="site/img/folio.png" width="240" alt="THE FOLIO: notes as leaves, the bird, demons on locked steps">
<img src="site/img/chant.png" width="240" alt="A word sung on the unit: KYRIE">
<img src="site/img/abbey.png" width="240" alt="SENDS: the abbey's front">
<img src="site/img/candle.png" width="240" alt="CANDLE: a flame in a stone niche">
<img src="site/img/gargoyle.png" width="240" alt="CLEAR? The gargoyle takes aim">
</p>

## What it does

### Five instruments

A sound's **CHIP** picks what plays it: **6581** and **8580** are the SID; the others are the medieval instruments,
played in the SID's place with the rest of the sound unchanged (envelope, velocity, LFOs, modulation, CRUSH, LEVEL,
the sends).

| CHIP | The instrument | TONE (PW 1) | AIR (PW 2) | BODY (PW 3) |
| --- | --- | --- | --- | --- |
| **SHAWM** | a double reed: a scoop up into each note, a vibrato that comes in late | the reed's edge | the breath | the vibrato |
| **HURDY** | the hurdy-gurdy: the wheel, a drone an octave down, the "dog" buzzing on the stroke | brightness | rosin and the dog | the drone |
| **PSALTERY** | plucked strings | where it is plucked | the pick's click | how long it rings |
| **BELLS** | bells, their partials out of tune with one another | the upper partials | the strike | how long they ring |
| **TABOR** | the drum and its snare string; higher notes are the nakers | the head | the snare string | the drum's depth |

**Played, not machined:** every note is a little different in tuning, loudness, attack and timbre, and a harder note
is brighter, not only louder. Fourteen factory sounds use the instruments (SHAWM, BOMBARDE, HURDY-GURDY, HURDY DRONE,
PSALTERY, HARP, BELLS, CHIME, CARILLON, TABOR, NAKERS, FRAME DRUM, REED DRONE, SNARE TABOR).

### The chant

VOX sings: a man's chant through formants, long held vowels, a vibrato that comes in late. Fifty-four Latin words in six
banks, read as Latin is read in church: **MASS** (Kyrie, Eleison, Christe, Gloria, Sanctus, Benedictus, Agnus Dei,
Credo, Amen), **HOURS** (Alleluia, Hosanna, Domine, Deus, Pater, Ave, Maria, Laudate, Oremus), **HELL** (Dies irae,
Mors, Infernum, Diabolus, Ignis, Tenebrae, Lacrimosa, Requiem, Miserere), **BEASTS** (Draco, Leo, Basiliscus, Gryphus,
Sirena, Centaurus, Unicornis, Serpens, Phoenix), **SAINTS** and **COUNT** (Unus .. Novem). SAY sings random words the
same way. SPEED, PITCH, THROAT and MOUTH shape the voice; lock a word on each step and a track sings a line. Each word
starts and ends cleanly, with no thump.

### The manuscript on the screen

- **The title**: a folio of parchment where MEDIEVAL, MONSTERS and SOUNDS drop in one word after another, the six
  beasts walk onto the vine one by one, then the ink runs down the page and they walk off, in a loop (playing, the
  whole title stays and each beast strikes on its beat).
- **THE FOLIO**, the edit page at rest: the page's 16 steps as a vine at the foot of a folio. A note is a leaf on its
  stem (as high as its pitch, as long as its gate), the playhead a little red bird, a step with locks has a demon under
  it, chance is faded ink. The tracks are a gold and azurite bar.
- **THE ABBEY**, the effects: eight rooms, a send per track into each: **CHOIR** (chorus), **CRYPT** (echo), **NAVE**
  (reverb), **MOTH** (crush), **BRAZEN** (ring modulator), **WYRM** (warp), **PALIMPSEST** (glitch), **CANDLE** (a
  flame in a niche: tone, hum, drive).
- **A medieval cast** for the confirmations: a monk, red imps, stone gargoyles, a green man.
- The screen's sixteen colours are an illuminator's pigments: iron-gall ink, lead white, vermilion, azurite, shell gold,
  verdigris, ochre and the rest.

### The sequencer and the rest

Six tracks, eight voices across the FM-1's two cores. Per-step sound locks (sound, word, level, pan, effect sends),
chance, conditions, ratchets, micro-timing, slides and step functions; MIDI effects per track (arp, chance, harmonise,
scale); TOOLS for whole pages and patterns. USB and Bluetooth MIDI, USB audio to the computer, USB host for a MIDI
keyboard. Four projects and 128 presets of your own on the unit.

### The demo song

A fresh unit starts with an estampie at 108 BPM in D Dorian: **A01 INTRO** (the hurdy-gurdy's drone, the psaltery, the
bells, the chant: Kyrie .. eleison), **A02 ESTAMPIE** (+ the tabor, the nakers and the shawm's tune), **A03 DUCTIA**
(the second strain), **A04 FULL** (everything: Alleluia .. amen). Hear it, and each instrument, on the
[site](https://saulofilho.github.io/medieval-monsters-sounds/#hear).

## Install and go back

From the [install page](https://saulofilho.github.io/medieval-monsters-sounds/install/), in **Chrome or Edge on a
computer** (Web MIDI), with a USB **data** cable straight into the computer. It works from M-VAVE's stock firmware and
from other community firmwares.

- **Back up first.** The firmware keeps part of itself in the flash at 0x97000..0xAEFFF, where other firmwares keep
  their projects, presets or samples: installing overwrites that.
- Don't unplug while it writes. If it is cut off, plug it back in and press Install again: it carries on.
- **To go back**, install M-VAVE's `FM-1.fwsc` from the same page. Projects and presets saved here stay in the flash but
  M-VAVE's firmware doesn't read them: back them up with the
  [manager](https://saulofilho.github.io/medieval-monsters-sounds/manager/) first.
- The [manager](https://saulofilho.github.io/medieval-monsters-sounds/manager/) edits sounds, patterns and projects
  and backs the unit up; it also runs a virtual FM-1 in the browser.

## Status

**1.0.0 (2026-11-30).** Tested on a real FM-1 before the release (the 0.6.0 beta and the 1.0 code): installed from M-VAVE's V15 and from another community
firmware, back to V15 and in again; the demo song plays with no audio dropouts (the main core about 57 % busy, the
second about 25 %). Known: the spoken remarks over the mix are silent, and many factory sounds are still the SID's. The
plan and the history are in [PLAN.md](PLAN.md) (in Portuguese); the device checklist in
[docs/TEST-1.0.md](docs/TEST-1.0.md).

## Build and test

The core is plain C99 with no OS calls; its tests and the screen renders need only a C compiler:

```sh
make -C tools build/test_app && tools/build/test_app     # the app's checks
make -C tools build/test_mm && tools/build/test_mm OUT     # the instruments and the chant; OUT/mm-*.wav
make -C tools tour && tools/tour tools/mm/tour.txt OUT     # every screen as a PNG in OUT/
node tools/make-film.mjs                                   # the 30 s promo film from the web build: build/film/*.mp4 (needs ffmpeg)
```

The FM-1 package (Docker, JieLi's toolchain, the AC79 SDK, Pillow 11.1.0 with Raqm):

```sh
git submodule update --init --recursive
python3 firmware/build.py                                  # firmware/app/build/mmsounds-ble.fwsc
```

Everything else (the browser builds, the site, the release, signed on GitHub for The Firmware Hub) is in
[BUILDING.md](BUILDING.md) and [docs/RELEASE.md](docs/RELEASE.md).

| Where | What |
| --- | --- |
| `core/` | the firmware's core: the sequencer, the screens, the voices (`core/voice/quad/mm_engines.c`: the instruments; `core/voice/say/say.c`: the chant) |
| `firmware/` | the FM-1 port, the build, the update loader, the release tools |
| `art-mm/` | the pixel art (sprites as text, the fonts); `tools/mm/` makes it into the firmware |
| `site/` | the site on GitHub Pages: home, try, install, manager |
| `PLAYING.md` | the guide, button by button |

## License and credits

MPL-2.0 ([LICENSE](LICENSE)). The firmware is a fork of an MPL-2.0 FM-1 groovebox by Michael P Jones (Quixotic7),
built on his FIZZ, on fm1-base (Charles Vestal) and felucca-bsp (Leo Kuroshita, Hügelton Instruments); the SID model
is from fm1-sid (Joakim Eriksson, BSD-2-Clause). Every part, its authors and its licence: [LICENSING.md](LICENSING.md).

The instruments and the chant are synthesised in the firmware: no samples. The art is original, drawn in the spirit of
medieval manuscript margins (after *Medieval Monsters* by Damien Kempf and Maria L. Gilbert), not taken from any book.
Not affiliated with M-VAVE.
