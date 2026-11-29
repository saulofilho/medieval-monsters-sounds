# MEDIEVAL MONSTERS SOUNDS

*[Leia em português](README.pt.md)*

A groovebox for the M-VAVE FM-1 where the monsters in the margins of a medieval book play the band. The screen is an
illuminated folio: the pattern is the page, and every track is a beast of the margin with its own instrument. A beast
moves only when its track sounds.

| Beast | Instrument | On screen, when it plays |
| --- | --- | --- |
| The Cynocephalus (the dog-headed people) | SHAWM: a double reed with a small scoop into each note | blows the horn, notes rise from the bell |
| The Monk-Bird (a monk's face on a bird) | VOX: chant through formants, Latin read as it is written | opens its beak, the syllable appears in red |
| The Wyvern (the dragon of the saints' lives) | HURDY: a hurdy-gurdy drone and its buzzing "dog" | breathes fire on the accents |
| The Blemmy (a face in the chest) | BELLS: inharmonic bells | rings the bell, rings spread |
| The Snail Knight | TABOR: a tabor with its snare string, and nakers | thrusts the lance |
| The Hare | PSALTERY: a plucked string | plucks the psaltery |

- **THE FOLIO**: the edit page. The illuminated initial shows the track, the red rubric the parameters, the chant the
  current word. The bas-de-page vine holds the 16 steps; a leaf rises with the note, a small red bird is the playhead.
  A step with locks gets a tiny demon, chance is faded ink, a condition is the scribes' pointing hand.
- **THE ABBEY**: eight effects as rooms, a send per track into each: NAVE, CRYPT, CHOIR, MOTH, BRAZEN, WYRM,
  PALIMPSEST, CANDLE.
- **Natural playing**: every note varies a little in time, loudness and pitch, the way players do.
- Per-step locks, chance, conditions, ratchets, micro-timing and MIDI effects per track; USB and Bluetooth MIDI, USB
  audio.

**Site and mood board:** <https://saulofilho.github.io/medieval-monsters-sounds/> (press Play), also in [`site/`](site/index.html).

## Status

**Beta 0.6.0.** The sequencer, the controls, the platform, the installer and the manager work, under the firmware's
own identity (FM-1_941), store and SysEx. The screens are already medieval: the manuscript's pigments, the title folio, THE FOLIO as the edit page and a
medieval cast. The five instruments are in: a sound's CHIP picks SHAWM, HURDY, PSALTERY, BELLS or TABOR (on an
instrument the PW knobs are TONE, AIR and BODY), with fourteen factory sounds. The Latin chant sings VOX's
fifty-four words (Kyrie, Alleluia, Dies irae, Draco ..). The demo song is a medieval estampie on them. The effects are the abbey's rooms. See [PLAN.md](PLAN.md) (in Portuguese) for what is left.

## Build and test

The core is plain C99 with no OS calls. Its tests and the screen renders need only a C compiler:

```sh
make -C tools build/test_app && tools/build/test_app   # the app's checks
make -C tools tour && tools/tour tools/mm/tour.txt OUT  # every screen as a PNG in OUT/
make -C tools build/test_mm && tools/build/test_mm OUT   # the instruments: tuning, variation, cost; OUT/mm-*.wav
```

The FM-1 package (Docker, JieLi's toolchain and the AC79 SDK): see [BUILDING.md](BUILDING.md).

```sh
git submodule update --init --recursive
python3 firmware/build.py          # firmware/app/build/mmsounds-ble.fwsc
```

## License

MPL-2.0 (see [LICENSE](LICENSE)). Where every part comes from, its authors and licences: [LICENSING.md](LICENSING.md).

The art is original, drawn in the spirit of medieval manuscript margins. Not affiliated with M-VAVE.
