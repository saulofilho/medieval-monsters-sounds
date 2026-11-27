# Building MEDIEVAL MONSTERS SOUNDS

## On the computer only: the tests and the screens

The core is plain C99 with no OS calls (simulated time, deterministic). A C compiler is enough:

```sh
make -C tools build/test_app && tools/build/test_app   # the app's checks (ASan + UBSan)
make -C tools tour && tools/tour tools/mm/tour.txt OUT  # every screen as a PNG in OUT/
```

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
