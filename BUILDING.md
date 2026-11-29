# Building MEDIEVAL MONSTERS SOUNDS

## On the computer only: the tests and the screens

The core is plain C99 with no OS calls (simulated time, deterministic). A C compiler is enough:

```sh
make -C tools build/test_app && tools/build/test_app   # the app's checks (ASan + UBSan)
make -C tools tour && tools/tour tools/mm/tour.txt OUT  # every screen as a PNG in OUT/
```

`make -C tools build/test_mm && tools/build/test_mm OUT` checks the five instruments (level, tuning, natural
variation, velocity in the timbre, cost against a SID voice) and writes a phrase of each to `OUT/mm-*.wav`; the site's
`site/sounds/*.m4a` are those (`afconvert -f m4af -d aac -b 64000`).

`tools/Makefile`'s header lists the other tools (frames, audio, the voice and sequencer tests).

## The FM-1 package

You need:

- JieLi's Linux toolchain in `~/.jieli/toolchain` (`$JIELI_TOOLCHAIN`), from <https://pkgman.jieliapp.com/s/linux-toolchain>;
- the JieLi AC79 SDK at the tag `AC79NN_SDK_V1.2.1_2023-12-13` (`$AC79_SDK`, default `~/fw-AC79_AIoT_SDK`). The
  package reads three files from it and builds on its Bluetooth libraries and sources;
- Python 3 with Pillow 11.1.0 and Raqm (on a Mac, `brew install libraqm`, and `DYLD_LIBRARY_PATH=/opt/homebrew/lib`);
- the submodules: `git submodule update --init --recursive` (fm1-base and its felucca-bsp).

On Linux x86-64 the toolchain runs directly. Anywhere else it runs in Docker (`linux/amd64`, fm1-base's
`tools/build.py`), so start Docker first. On a Mac, with a `.venv` holding Pillow:

```sh
PATH=$PWD/.venv/bin:$PATH AC79_SDK=<the SDK> DYLD_LIBRARY_PATH=/opt/homebrew/lib python firmware/build.py
```

It writes `firmware/app/build/mmsounds-ble.fwsc` (the package: USB and Bluetooth MIDI, USB audio, both cores) and
`fizz-ble-size.txt`, the size report. `firmware/build.py`'s docstring lists the other builds (the host simulator, the
browser emulator). Install a package with `python3 firmware/fm1-base/tools/fm1_install.py PACKAGE.fwsc --yes`.

To test the update loader on this computer, with no FM-1: `bash firmware/app/tests/ldr_test.sh`.

## The data blobs

The firmware reads two data blobs in place in the flash, at 0xE7000 and 0x97000..0xAEFFF, each followed by a trailer
(`FZXT`, its length, its CRC-32). The `.fwsc` carries them: `firmware/build.py` extends the package's `flash.bin` to
0xFC000 with each blob at its address. The package's update loader (`firmware/loader/`, from Felucca's) checks the
whole package first, skips equal sectors, verifies each one and resumes after a power cut. It never writes the store,
the Bluetooth bonding store (0xE5000..0xE6FFF), 0xE0000..0xE4FFF or 0xFC000 and up.

**Back up first:** the package writes 0x97000..0xAEFFF, where other firmwares keep their data.

## The site (`site/`, GitHub Pages)

`site/` is static and committed whole; `.github/workflows/pages.yml` checks it (`node site/tools/test_site.mjs`,
`node site/tools/test_install.mjs`) and publishes it on every push to main that touches it.

- `site/index.html`: the home page and the playable mood board (its own WebAudio sketch and pixel beasts).
- `site/try/`: the browser emulator. Build it in Emscripten's container, then restyle it:
  ```sh
  docker run --rm -v "$PWD":/src -w /src emscripten/emsdk:3.1.74 bash -c \
    'apt-get -qq update && apt-get -qq install -y libraqm0 && pip3 install -q Pillow==11.1.0 && python3 firmware/build.py --web'
  python3 tools/mm/make_try.py
  ```
- `site/manager/vfm1/`: the manager's virtual FM-1, the same build with `--web --ble` (copy `app.wasm` and
  `firmware/app/web/emu/worklet.js`, then write its `build.json`).
- `site/manager/mmvalues.js`, `mmseqnames.js`: from the core, `make -C tools values seqnames`.
- `site/firmware/`: the packages the install page offers and `releases.json` (`python firmware/build.py --release
  X.Y.Z`, then the three files and their sha256s).
- `site/js/pxart.js`: the pixel fonts and sprites, the firmware's own (`python3 tools/mm/gen_site_art.py`, after `tools/mm/beasts.py` and `tools/mm/cast.py`).
- `site/og.png`, `icon.png`, `apple-touch-icon.png`: `.venv/bin/python tools/site/gen_share.py site/index.html site`.
- `tools/site/retheme.py`: maps the pages' old colours to the manuscript's pigments.
- `site/fonts/`: IM Fell English and UnifrakturCook (SIL OFL 1.1), served from the site.

## Releases

A tag `vX.Y.Z` makes a signed GitHub release (`.github/workflows/release.yml`: The Firmware Hub's shared workflow
`zvenson/fm1-build@v1` rebuilds with `firmware/hub_build.sh`, checks the bytes against `site/firmware/X.Y.Z/`, signs and
publishes). The files a release commits must come from GitHub's own build, not the Mac's: the steps are in
`docs/RELEASE.md` (in Portuguese). `firmware/release.py X.Y.Z` makes a local, unsigned beta for the site;
`python3 firmware/release.py --notes X.Y.Z` prints a version's notes from `CHANGELOG.md`.
