# MM SOUNDS SysEx (protocol 1)

What a page or a tool can say to an FM-1 running MEDIEVAL MONSTERS SOUNDS over MIDI System Exclusive: ask who it is,
send it sounds, take them back, edit the library, the pool and the projects, turn a value of a track's sound, and read
and write the open pattern. The web manager (`site/manager/`) does everything it does with these frames.

The protocol comes from FIZZ (Michael P Jones, MPL-2.0; see `LICENSING.md`) and keeps its layout. The signature, the
sound in a STORE and the sequencer's commands are this firmware's own: a FIZZ tool and an MM SOUNDS unit do not answer
each other.

- Firmware: `core/app/fizz_sx.h` / `fizz_sx.c` (the commands), `firmware/app/app.c` (the unit's ports) and
  `core/glue/core_quadrille.c` (the browser build's).
- Host side: `site/manager/mmsysex.js` (the frames) and `site/manager/mmsound.js` (a sound's 128 bytes), pure JS with
  no DOM. In Node, `tools/fizz_sysex.mjs` gives both.
- Tests: `core/tests/test_sysex.c`, and `tools/test_fizz_sysex.mjs`, which feeds the host side's frames to the firmware
  and checks this file's examples and its table of values.

## Frames

```
F0  7D  4D 4D  01  <cmd>  <body ...>  <chk>  F7
    |   |      |
    |   |      protocol version (1)
    |   "MM"
    non-commercial manufacturer ID
```

- Every byte between `F0` and `F7` is 7-bit (0x00..0x7F).
- **Checksum.** `chk` makes the 7-bit sum of `cmd`, the body and `chk` zero: `chk = (0x80 - (sum of cmd and body & 0x7F)) & 0x7F`. The header bytes `7D 4D 4D 01` are not in the sum.
- **The 7-bit packing.** Bytes with 8 bits go in groups of 7, each group as 8 bytes:
  - The first byte of a group holds the top bits: bit k is byte k's bit 7.
  - The next seven bytes are the low 7 bits of each byte, in order.
  - The last group may be shorter. A sound's 128 bytes are 18 groups of 7 and one of 2: **147** bytes.
- **Unknown frames.** A frame that does not start `7D 4D 4D` is not answered. A frame with a different protocol byte gets the error reply `7F 06 <protocol>`.
- **Frame size.** The unit takes frames of up to 640 bytes.

### As USB-MIDI event packets

USB-MIDI, and the browser build's `web_midi_in`, take 32-bit packets on cable 0: `CIN | b0 << 8 | b1 << 16 | b2 << 24`.

| CIN | packet holds |
| --- | --- |
| 4 | three bytes, and the frame goes on |
| 5 | the last 1 byte (the `F7`) |
| 6 | the last 2 bytes (ending at `F7`) |
| 7 | the last 3 bytes (ending at `F7`) |

`usbPackets(frame)` makes them. The identity request, for example, is three packets:

```
0x4D7DF004   0x01014D04   0x00F77F06
```

With Web MIDI none of this matters: send the whole frame, `F0` to `F7`.

## Commands

### `01` IDENTITY

Request: `F0 7D 4D 4D 01 01 7F F7`

Reply: `F0 7D 4D 4D 01 41 01 <ASCII> <chk> F7`

- `01` is the protocol version.
- `<ASCII>` is the firmware's name and version, for example `MM SOUNDS 1.0.1`. It is up to about 40 characters, with no terminator: it runs up to the checksum.

### `11` STORE6: a sound, sent

The body is 169 bytes, or 170 with the optional **tags** byte, then `chk`. The whole frame is 177 or 178 bytes.

| offset | bytes | field |
| --- | --- | --- |
| 0 | 1 | **flags**: `01` POOL (else MY PRESETS), `02` BATCH, `04` LOAD, `08` DUMP (a DUMP's reply: ignored), `10` AUDITION, `20` OWN (these two: "The sound editor's commands") |
| 1 | 2 | **slot**, 14-bit: high 7 bits, then low 7 bits. MY PRESETS 1..128 (the USB package: 1..256), POOL 1..128. **0 = the first free slot.** A slot given is overwritten. |
| 3 | 12 | **name**, ASCII 0x20..0x7E, padded with spaces (or 0). Trailing spaces are dropped, other bytes become `?`, and an empty name becomes `IMPORTED`. |
| 15 | 1 | **drive**, 0..127. **It wins over the DRIVE inside the sound** (value 44): send the same number, or the sound arrives with another drive. |
| 16 | 1 | **track** 0..5, with LOAD (6 or more: BAD TRACK, nothing stored); otherwise 0 |
| 17 | 1 | **pan** + 64 (0..127, 64 = centre), with mixmask `01` |
| 18 | 1 | **chorus** send 0..127, with mixmask `02` |
| 19 | 1 | **delay** send 0..127, with mixmask `04` |
| 20 | 1 | **reverb** send 0..127, with mixmask `08` |
| 21 | 1 | **mixmask**: which of pan, chorus, delay, reverb the frame gives. **The preset keeps them, LOAD or not** (the rest: none, pan centre); with LOAD the track takes them too |
| 22 | 147 | **the sound**: its 128 bytes (below), 7-bit packed |
| 169 | 1 | **tags** (optional): a 7-bit mask, bit 0 BASS, 1 KEYS, 2 PLUCK, 3 PAD, 4 LEAD, 5 DRUMS, 6 FX. Nonzero: the preset's tags. Absent or 0: the unit's classifier decides from the sound. |

Reply: `F0 7D 4D 4D 01 50 <status> <0 MY PRESETS / 1 POOL> <slot hi> <slot lo> <chk> F7`

- `<slot>` is where the sound went (1-based, as the panel numbers it). It is 0 when nothing was asked for by number, or after AUDITION.

| status | name | meaning |
| --- | --- | --- |
| 0 | OK | stored |
| 1 | FULL | slot 0 asked for, and no slot is free |
| 2 | BAD LENGTH | the body is not one of the lengths above |
| 3 | BAD CHECKSUM | the sum is not zero (nothing is read) |
| 4 | BAD PATCH | not one of this firmware's sounds, or a value out of its range |
| 5 | BAD SLOT | past the last place |
| 6 | BAD VERSION | (error reply `7F 06 <protocol>`) |
| 7 | BAD COMMAND | (error reply `7F 07 <cmd>`) |

Statuses 8 to 11 are under "The web manager's commands", 12 and 13 under the sequencer's.

Any other command, or a frame whose checksum fails, gets `F0 7D 4D 4D 01 7F <status> <cmd> <chk> F7`. A STORE whose
checksum fails gets a STORE reply with status 3.

**`10` STORE is not used here.** It is the same frame with a 96-byte sound, FIZZ's older format. This firmware's sounds
are always 128 bytes, so a `10` with any sound answers BAD PATCH. FIZZ's FM sounds (`'Q'`) are refused in `11` too:
the synthesizer here is another one, and there is no conversion.

### The sound: 128 bytes

`core/voice/quad/quad_voice.c` `qd_quad_pack` and `qd_quad_unpack`; `site/manager/mmsound.js` `blobOf` and `valuesOf`.

- Byte 0 is `'S'` (0x53), byte 1 the version, **2**.
- From byte 2, the 119 values in the order of their ids, each as **value − its minimum**. A value takes one byte, or two
  (low byte first) when its range is wider than 255: only CUTOFF and SAY.
- The values end at byte 122; the rest is zeros.
- Version 1 is still read. It stops before SAY (id 114): the last five values take their defaults.
- **A MIDI track's sound** has `MIDI` in bytes 124..127. Then bytes 2..29 are its 28 slots' values (0..127, bit 7: the
  slot was touched) and bytes 30..57 their CC numbers.

| id | byte | value | range (default) | |
| --- | --- | --- | --- | --- |
| 0 | 2 | OSC 1 WAVE | 0..8 (2) | 0 OFF, 1 TRI, 2 SAW, 3 PULSE, 4 NOISE, 5 T+S, 6 P+T, 7 P+S, 8 P+T+S |
| 1 | 3 | OSC 1 COARSE | -24..24 (0) | |
| 2 | 4 | OSC 1 FINE | 0..127 (64) | 64 = zero |
| 3 | 5 | OSC 1 PW | 0..127 (64) | |
| 4 | 6 | OSC 1 MOD | 0..3 (0) | 0 OFF, 1 SYNC, 2 RING, 3 S+R |
| 5 | 7 | OSC 2 WAVE | 0..8 (0) | 0 OFF, 1 TRI, 2 SAW, 3 PULSE, 4 NOISE, 5 T+S, 6 P+T, 7 P+S, 8 P+T+S |
| 6 | 8 | OSC 2 COARSE | -24..24 (0) | |
| 7 | 9 | OSC 2 FINE | 0..127 (64) | 64 = zero |
| 8 | 10 | OSC 2 PW | 0..127 (64) | |
| 9 | 11 | OSC 2 MOD | 0..3 (0) | 0 OFF, 1 SYNC, 2 RING, 3 S+R |
| 10 | 12 | OSC 3 WAVE | 0..8 (0) | 0 OFF, 1 TRI, 2 SAW, 3 PULSE, 4 NOISE, 5 T+S, 6 P+T, 7 P+S, 8 P+T+S |
| 11 | 13 | OSC 3 COARSE | -24..24 (0) | |
| 12 | 14 | OSC 3 FINE | 0..127 (64) | 64 = zero |
| 13 | 15 | OSC 3 PW | 0..127 (64) | |
| 14 | 16 | OSC 3 MOD | 0..3 (0) | 0 OFF, 1 SYNC, 2 RING, 3 S+R |
| 15 | 17 | OSC DETUNE | 0..127 (0) | |
| 16 | 18 | ENV 1 (amp) ATK | 0..15 (0) | |
| 17 | 19 | ENV 1 (amp) DEC | 0..15 (8) | |
| 18 | 20 | ENV 1 (amp) SUS | 0..15 (12) | |
| 19 | 21 | ENV 1 (amp) REL | 0..15 (5) | |
| 20 | 22 | ENV 2 ATK | 0..15 (0) | |
| 21 | 23 | ENV 2 DEC | 0..15 (8) | |
| 22 | 24 | ENV 2 SUS | 0..15 (12) | |
| 23 | 25 | ENV 2 REL | 0..15 (5) | |
| 24 | 26 | ENV 2 LINK | 0..1 (1) | 0 OFF, 1 ON |
| 25 | 27 | ENV 3 ATK | 0..15 (0) | |
| 26 | 28 | ENV 3 DEC | 0..15 (8) | |
| 27 | 29 | ENV 3 SUS | 0..15 (12) | |
| 28 | 30 | ENV 3 REL | 0..15 (5) | |
| 29 | 31 | ENV 3 LINK | 0..1 (1) | 0 OFF, 1 ON |
| 30 | 32 | HARD RESTART (HR) | 0..127 (2) | |
| 31 | 33, 34 | FILTER CUTOFF | 0..2047 (1024) | |
| 32 | 35 | FILTER RESO | 0..15 (0) | |
| 33 | 36 | FILTER MODE | 0..7 (0) | 0 OFF, 1 LP, 2 BP, 3 HP, 4 NOTCH, 5 LP+BP, 6 BP+HP, 7 ALL |
| 34 | 37 | FILTER ROUTE | 0..15 (15) | 0 -, 1 1, 2 2, 3 12, 4 3, 5 13, 6 23, 7 123, 8 V, 9 1V, 10 2V, 11 12V, 12 3V, 13 13V, 14 23V, 15 123V |
| 35 | 38 | FILTER ENV DEPTH | 0..127 (64) | 64 = zero |
| 36 | 39 | FILTER ENV KEYTRK | 0..127 (0) | |
| 37 | 40 | FILTER ENV ATK | 0..127 (0) | |
| 38 | 41 | FILTER ENV DEC | 0..127 (40) | |
| 39 | 42 | FILTER ENV SUS | 0..127 (0) | |
| 40 | 43 | FILTER ENV REL | 0..127 (40) | |
| 41 | 44 | CHIP | 0..6 (0) | 0 6581, 1 8580, 2 SHAWM, 3 HURDY, 4 PSALTERY, 5 BELLS, 6 TABOR |
| 42 | 45 | AMP LEVEL | 0..127 (100) | |
| 43 | 46 | AMP VEL | 0..127 (64) | |
| 44 | 47 | DRIVE | 0..127 (0) | |
| 45 | 48 | DRIVE ROUTE | 0..1 (0) | 0 POST, 1 PRE |
| 46 | 49 | CRUSH BITS | 0..127 (0) | |
| 47 | 50 | CRUSH SRR | 0..127 (0) | |
| 48 | 51 | CRUSH ROUTE | 0..1 (1) | 0 BEFORE, 1 AFTER |
| 49 | 52 | GLIDE PORT | 0..2 (0) | 0 OFF, 1 ON, 2 LEGATO |
| 50 | 53 | GLIDE TIME | 0..127 (40) | |
| 51 | 54 | GLIDE SLOPE | 0..1 (0) | 0 TIME, 1 RATE |
| 52 | 55 | VOX WORD | 0..54 (0) | OFF, then the 54 Latin words (`site/manager/mmvalues.js`) |
| 53 | 56 | VOX ROOT | 24..96 (60) | a MIDI note, 60 = C4 |
| 54 | 57 | VOX START | 0..127 (0) | |
| 55 | 58 | VOX END | 0..127 (127) | |
| 56 | 59 | VOX LOOP | 0..2 (0) | 0 OFF, 1 FWD, 2 BOUNCE |
| 57 | 60 | DIGI BITS | 1..4 (4) | |
| 58 | 61 | DIGI RATE | 0..7 (4) | 0 2K, 1 3K, 2 4K, 3 6K, 4 8K, 5 11K, 6 16K, 7 22K |
| 59 | 62 | DIGI BOOST | 0..1 (0) | 0 OFF, 1 ON |
| 60 | 63 | DIGI LEVEL | 0..127 (127) | |
| 61 | 64 | LFO 1 SPEED | 0..127 (60) | |
| 62 | 65 | LFO 1 MULT | 0..11 (0) | 0 FREE, 1 1/32, 2 1/16, 3 1/8, 4 1/4, 5 1/2, 6 1 BAR, 7 2 BAR, 8 4 BAR, 9 8 BAR, 10 1/64, 11 1/128 |
| 63 | 66 | LFO 1 FADE | 0..127 (64) | 64 = zero |
| 64 | 67 | LFO 1 DEST | 0..36 (0) | the destinations below |
| 65 | 68 | LFO 1 WAVE | 0..15 (0) | 0 TRI, 1 SINE, 2 SAW, 3 SQR, 4 S&H, 5 EXP, 6 RAMP, 7 ARP OCT, 8 ARP 5TH, 9 ARP MAJ, 10 ARP MIN, 11 ARP SUS, 12 ARP 7, 13 ARP MI7, 14 ARP MA7, 15 ARP DIM |
| 66 | 69 | LFO 1 PHASE | 0..127 (0) | |
| 67 | 70 | LFO 1 TRIG | 0..4 (0) | 0 FREE, 1 TRIG, 2 HOLD, 3 ONE, 4 HALF |
| 68 | 71 | LFO 1 DEPTH | 0..127 (64) | 64 = zero |
| 85 | 88 | MOD 1 SOURCE | 0..8 (0) | 0 OFF, 1 VEL, 2 KEY, 3 MW, 4 AT, 5 PB, 6 BR, 7 RAND, 8 F ENV |
| 86 | 89 | MOD 1 DEST | 0..36 (0) | the destinations below |
| 87 | 90 | MOD 1 DEPTH | -127..127 (0) | |
| 109 | 112 | VOICE | 0..1 (0) | 0 POLY, 1 MONO |
| 110 | 113 | VOICE UNISON | 1..8 (1) | |
| 111 | 114 | VOICE DETUNE | 0..127 (20) | |
| 112 | 115 | VOICE SPREAD | 0..127 (64) | |
| 113 | 116 | VOICE PRIO | 0..2 (1) | 0 LOW, 1 MID, 2 HIGH |
| 114 | 117, 118 | SAY | 0..999 (0) | 0 OFF |
| 115 | 119 | SAY SPEED | 20..200 (72) | |
| 116 | 120 | SAY PITCH | 0..255 (64) | |
| 117 | 121 | SAY THROAT | 0..255 (128) | |
| 118 | 122 | SAY MOUTH | 0..255 (128) | |

LFO 2 and LFO 3 repeat LFO 1's eight values at ids 69..76 and 77..84. The eight modulation slots are ids 85..108, three
values each: slot k (0..7) starts at 85 + 3k. Every value past CUTOFF sits one byte later than its id + 2, and every one
past SAY two bytes later.

**The destinations** of the LFOs and the modulation slots: 0 OFF, 1 PITCH, 2 CUTOFF, 3 RESO, 4 PW 1, 5 PW 2, 6 PW 3, 7
PW ALL, 8 PITCH 1, 9 PITCH 2, 10 PITCH 3, 11 LEVEL, 12 PAN, 13 DRIVE, 14 BITS, 15 SRR, 16 F ENV, 17 WORD POS, 18 VOX
PITCH, 19 DETUNE, 20 ATK, 21 DEC, 22 SUS, 23 REL, 24 ENV2 ATK, 25 ENV2 DEC, 26 ENV2 SUS, 27 ENV2 REL, 28 ENV3 ATK, 29
ENV3 DEC, 30 ENV3 SUS, 31 ENV3 REL, 32 F ATK, 33 F DEC, 34 F SUS, 35 F REL, 36 KEY TRK.

### `20` LABELS

What every control does right now, for a page that draws the panel (hold SHIFT and the labels are
its shortcuts). Request: `F0 7D 4D 4D 01 20 <flags> <chk> F7`; flags bit 0 **subscribe**.

Reply: `F0 7D 4D 4D 01 60 <count hi> <count lo> <n = 49> { <len> <len ASCII bytes> } x 49 <chk> F7`

- **count**: the label set's change counter (14 bits, two 7-bit bytes); it goes up by one whenever the set differs
  from the last one sent.
- **The 49 labels, in this order**: the knobs SELECT, ALGORITHM, PRESETS, KNOB 1..4, MASTER (8); the 14 buttons as
  the FM-1's panel prints them: FX, TRACKS, MIX, LATCH, EDIT, SHIFT, HOME, SOUNDS, FILL, PATTERNS, PLAY, REC, F1, F2;
  the white keys W1..W16; the black keys B1..B11. Each is 0..10 characters, upper case, printable ASCII; **empty: the
  control has no job here** (SHIFT held: the white keys and B2, B10; the typewriter: PLAY and most buttons; asleep:
  everything but HOME WAKE, PLAY and MASTER).
- **They follow the unit's own state** (`core/app/view_labels.c`, from the same tables the controls use): the step view
  (STEP 1..16, the hold modes NOTE .. P-LOCK, the knobs' jobs), a step held (the mode's values: 13 .. 127, 1/4 ..
  INF; RESET), SHIFT held (SNAP SAVE, RECALL, COPY PTN, PASTE, TAP, CLICK, FOLLOW, DOUBLE, CLEAR TRK; SELECT TRACK,
  ALGORITHM SCALE, PRESETS ROOT; F1 UNDO, F2 REDO, HOME VIEW, REC REC SET, TRACKS SETTINGS), the sound editor (its
  groups, the page's value names, DICE, NEW SOUND), the browser (ALL, BASS .. FX, the next source, +POOL / -POOL,
  DELETE, LOAD, CANCEL), the typewriter (the letters, or SHIFT's characters; CURSOR, LETTER, NEW NAME, DELETE /
  CLEAR), SEQ held (the patterns, the banks), SEL held (MUTE / SOLO / TRACK), F1 / F2 / F3, the settings menus, the
  mix, the effects (their cells' names), the keyboard (the notes), the MIDI FX screen (the slots' effects on
  B1..B8, BYPASS / PLAY, REMOVE; ALGORITHM GROUP, PRESETS EFFECT, the page's value names; the notes, or LANE 1..16 on
  the arp's lanes; F1 CLOSE, held COPY then PASTE, F2 PICK UP / DROP; REC STEPS / KEYS, on STEPS the
  white keys STEP n and ALGORITHM STEP MFX while steps are held; REC is labelled with what a tap switches to
  everywhere, KEYS in the step view, STEPS in the keyboard; REC OFF while armed or recording, in every view;
  FILL's button reads MIDI FX in the core's descriptor too) and FILL's button (MIDI FX, its
  tap the screen and its hold the arp on / off; SHIFT held FILL; CLOSE in the MIDI FX screen), the record settings' page 2 (KNOB 1 AUTOMATION, SELECT PAGE) and the track settings' page 3 (KNOB 1 KIND, KNOB 2
  NAME).
- **Subscribed**, the unit sends a LABELS reply by itself whenever the set changes, looking at most every 50 ms (20 a
  second); nothing while it stays the same. A request without the flag answers once and ends the subscription.

`site/manager/mmsysex.js`: `labelsRequest({subscribe})`, `parseLabels(bytes)` → `{count, list, knobs, buttons, white,
black}`; `parseReply` gives `{kind: "labels", ..}`.

### `21` LIST, `22` DUMP: presets out

For a page that exports the unit's presets (a backup, a library to load back later).

**LIST**: `F0 7D 4D 4D 01 21 <flags> <chk> F7`; flags bit 0 the factory presets too, bit 1 the project's pool too.
Replies `61`, one part after another (16 entries a part at most): `F0 .. 61 <part> <last: 1 the end> <total hi> <total
lo> <n> { entry } x n <chk> F7`, an entry 20 bytes:

| bytes | |
| --- | --- |
| 1 | source: 0 MY PRESETS, 1 factory, 2 the pool |
| 2 | slot, 7 bits each (1-based: MY PRESETS 1..128, the USB package's 1..256; factory 1..95; pool 1..128) |
| 3 | the preset's id, 7 bits each (a pool slot: the preset it references) |
| 12 | the name, ASCII, spaces after |
| 1 | tags (bit 0 BASS .. 6 FX) |
| 1 | bit 0 imported (not saved on the unit), bit 1 in this project's pool |

**DUMP**: `F0 7D 4D 4D 01 22 <source> <slot hi> <slot lo> <chk> F7`. Slot 0: every one of that source, one after
another. Each reply **is a STORE6 (`11`) frame** with everything to make the preset again: its slot (a factory preset:
0, the first free), name, DRIVE, pan, the three sends (mixmask 0F), its patch, its tags byte; a pool slot's has the
POOL flag (the preset it references, as a pool store makes it). Its flags carry **DUMP (`08`)**: the unit ignores a
STORE with DUMP set (no store, no reply), so an echo is harmless. **To restore, send it back with DUMP cleared and the
checksum redone** (`restoreFrame`; another slot by changing bytes 7..8, 0 the first free): the same name, patch, tags,
pan and sends. An empty place: `7F 05 22` (BAD SLOT).

**Pacing**: a long LIST or a DUMP of everything goes out as there is room: the unit makes the next reply when its
reply ring (4 KiB) has room for it, so an export of every preset never overflows; the page reads the replies in order.

`site/manager/mmsysex.js`: `listRequest({factory, pool})`, `parseList(bytes)` → `{part, last, total, entries}`,
`dumpRequest({source: "mine" | "factory" | "pool", slot})`, `parseDump(bytes)` → `{source, slot, name, drive, pan,
chorus, delay, reverb, tags, blob, six, frame}`, `restoreFrame(bytes, {slot})`; `parseReply` gives `{kind: "list"}`
and `{kind: "dump"}`.

### The web manager's commands

The library, the pool and the projects edited from a page (`site/manager/`). Code: `core/app/fizz_sx.c` (`sx_edit`,
`qd_sx_work`), tests: `core/tests/test_sysex.c` (`phase1_tests`), `firmware/app/tests/web.txt`.

**Their statuses**: `8` BUSY (playing, for the commands that need it stopped, or another job running), `9` NOT FOUND
(nothing there), `10` IN USE (DELETE without CONFIRM of something used), `11` BAD TRACK (STORE's LOAD onto a track
past the 6; nothing stored).

**Slots** are 1-based, two 7-bit bytes (high, low), as in STORE. **Sources**: `0` MY PRESETS (1..128), `1` factory
(1..95), `2` the pool (1..128), `3` a project (1..4, RENAME only). The USB package has 256 and 8 ("The package", below).

**ACK** (most commands' reply): `F0 7D 4D 4D 01 52 <cmd> <status> <a hi> <a lo> <b hi> <b lo> <chk> F7`; a and b are
the command's slots (or, for IN USE, the projects and the steps using it).

**Where they run.** The quick ones in the SysEx handler (on the unit under the port's audio lock: a directory entry, a
sound cache entry, a record queued for the autosave; nothing read in, nothing written to flash: `test_sysex` checks
that no handler pages a pattern or commits a record). The others leave a **job** (`qd_sx_t.wk`, 20 bytes in
`qd_app_t`) that the store's step runs (`qd_persist_step`: on the unit every 15 ms between frames, outside the locks;
on the host and in the wasm from `qd_persist_ms`): a pattern or a project's records a step, never inside the handler.
A job that needs the sequencer stopped waits while PLAY is on. Its reply comes when it is done (a pool swap: ~0.3 s).

| cmd | name | body | reply | runs |
| --- | --- | --- | --- | --- |
| `02` | STATUS | — | `42` (below) | handler |
| `03` | FLUSH | — | `42` STATUS once everything is written | job, stopped only |
| `12` | TAGS | source, slot, tags (7 bits) | ACK (a = slot, b = tags) | handler (a factory preset's tags are the owner's, as on the panel) |
| `13` | RENAME | source (0 or 3), slot, name[12] | ACK | handler; another project's header: a job |
| `14` | DELETE | source (0 or 2), slot, flags (`01` CONFIRM) | ACK; IN USE (a = projects, b = steps) | job, stopped only |
| `15` | SWAP | source (0 or 2), a, b | ACK | MY PRESETS: handler (the ids go with the presets: no reference changes); the pool: job, stopped only |
| `16` | POOL REF | pool slot (0: the first free), preset id (3 x 7 bits) | ACK (a = the pool slot, b = the id) | handler; id 0: the slot cleared (DELETE's job, CONFIRM) |
| `17` | USERS | source (0 or 2), slot | `57` (below) | job, while playing too |
| `23` | PROJECTS | — | `63` (below) | handler |
| `24` | PROJECT | op (`1` LOAD, `2` NEW, `3` COPY p onto q, `4` DELETE), p, q (1..4; the USB package 1..8) | ACK (a = p, b = q) | job, stopped only |

- **STATUS** (`42`): protocol, tracks (6), flags (`01` playing, `02` no store attached: safe mode on the unit, `04`
  something not written yet, `08` a job running, `10` the project worked on started with the demos), the project
  worked on (0-based), its pattern, the projects there, MY PRESETS used (2), the pool's sounds (2), records committed (3
  bytes: it changes when the store does, so a page can tell whether a backup it read is still current), the library
  store's pages used / all (2 + 2), the projects' (2 + 2), the job's command (0: none).
- **USERS** (`57`): source, slot (2), how many projects, each `<project, 0-based> <steps hi> <steps lo>`, then this
  project's tracks playing or locking it (bit t). A MY preset: the projects whose pools reference it (this one's
  from RAM, the others' from their records, a project a step); a pool sound: this project.
- **PROJECTS** (`63`): the one worked on (0-based), how many there can be (4; the USB package 8), then as many entries of `<flags: 01 there, 02 worked on, 04 the demos>
  <name[12]> <store pages hi> <lo>`.
- **DELETE** without CONFIRM of something used answers IN USE and changes nothing; the page asks, then sends CONFIRM.
  With CONFIRM (or unused): a MY preset: every other project's records that load it keep their own copy (a project a
  step), then `qd_preset_delete` (its pool references go, their steps back to their track's sound: the panel's
  fallback); a pool sound: `qd_pool_delete` (the same for its steps, patterns out of RAM swept a frame at a time). One
  undo level.
- **SWAP** of the pool swaps the two slots and every step lock and track source of the two numbers in all 64 patterns
  (those out of RAM through their records: read into the drawing's arena, renumbered, written again if they changed).
  The undo levels before it are forgotten (their bytes would no longer match). Into an empty place: a move. A power cut
  in the middle leaves the store mountable (each record is committed whole) with the patterns not yet renumbered
  still pointing at the old numbers (`test_sysex` checks the mount).
- **Undo**: TAGS, RENAME, SWAP of MY PRESETS, POOL REF and DELETE are undone by SHIFT + F1 (commands less than half a
  second apart join one level, as a gesture's edits do). PROJECT loads forget the levels, as on the panel.

`site/manager/mmsysex.js`: `statusRequest`, `flushRequest`, `tagsRequest`, `renameRequest`, `deleteRequest`,
`swapRequest`, `poolRefRequest`, `usersRequest`, `projectsRequest`, `projectRequest`; `parseStatus`, `parseAck`,
`parseUsers`, `parseProjects`; `parseReply` gives `{kind: "status" | "ack" | "users" | "projects"}`.
`site/manager/mmlink.js` wraps them (`link.status()`, `link.swap(..)` ..).

### The sound editor's commands

The web manager's EDIT edits the sound on a track of the open project live, and LIBRARY loads a preset onto a track
with a CANCEL, as the unit's sound browser does.

| cmd | name | body | reply | runs |
| --- | --- | --- | --- | --- |
| `30` | PARAM | track (0..5; `7F` the selected one), id (0..118: the sound's values, as numbered above; 119..123: the track's mix PAN, DELAY, REVERB, CHORUS, LEVEL; 124..127: its sends CRUSH, ROBOT, WARP, GLITCH. The last send, TV, is 128 and does not fit in the byte), value + 2^20 (3 x 7 bits, high first), flags (`01` ACK) | none; with ACK, or on an error: ACK (a = the track + 1, b = the id): BAD TRACK, NOT FOUND (on a MIDI track, a sound id that is not one of its slots), BAD LENGTH | handler: `qd_player_live_edit`, exactly a knob turned on the unit (the value clamped to its range; the sounding voices follow; the track's sound marked edited, the pattern's copy too). No undo level. While playing too |
| `22` | DUMP, source `4`: a track | slot 1..6 (0: the selected track) | a STORE6 frame with DUMP and LOAD, its track, the track's sound's name, DRIVE, patch, the track's pan and sends (mixmask 0F), the tags of the preset it came from, then 8 bytes of **extras**: the preset id (3 x 7 bits), the pool sound (2 x 7), flags (`01` edited, `02` the selected track, `04` recording or armed, `08` playing), the track's MIDI channel (0..15), the selected track (0..5) | handler |
| `11` | STORE flag `10` **AUDITION** (with LOAD) | as STORE, optionally followed (after the tags byte) by the 8 extras | STORE's reply, slot 0 | handler: the sound onto the track only (and the pattern's copy), its mix by mixmask; nothing stored, no undo level, no cassette. With the extras the track's preset id, pool sound and edited mark are set as given: **a track's DUMP sent back with DUMP cleared and AUDITION set puts the track back exactly** (a page's CANCEL; `trackFrame`). The extras without AUDITION + LOAD: BAD LENGTH |
| `11` | STORE flag `20` **OWN** | as STORE | as STORE | the preset is the owner's: not marked imported (the editor's SAVE) |
| `11` | STORE over a used MY PRESETS place | as STORE (a slot given, used) | STORE's reply **when done**; BUSY while playing or another job runs | a **job**, stopped only (paused if PLAY comes): each project's pattern records that load the preset keep their own copy of the sound it was (`qd_preset_will_change_proj`, a project a step, the open one last), then the preset is stored (its id kept). Nothing is read or written inside the handler |

STATUS (`42`) has two more things for the editor: flag `20` recording (or armed: notes a page sends are recorded), and
a byte after the job's command: the selected track (0..5) (a page's editor follows the unit's selected track with it,
or with a DUMP of track slot 0). Flag `40`: the unit's sound browser open (BROWSE below, or PRESETS on the panel).

**The package.** The released firmware is the Bluetooth package: USB and Bluetooth MIDI, 4 projects and 128 MY PRESETS.
The source also builds a USB package, with 8 projects and 256 places. STATUS goes on after the selected track with a
package byte (`01` the Bluetooth package, `00` the USB one), its projects (1 byte), its MY PRESETS' places (2 bytes,
14-bit: `01 00` is 128) and the open pattern's revision (2 bytes, 14-bit). The whole frame is 37 bytes, `F0` to `F7`. A
slot past the package's places answers BAD SLOT.

`site/manager/mmsysex.js`: `paramRequest({track, id, value, ack})`, `dumpRequest({source:
"track", slot})` (parseDump gives `track` and `extras`), `storeSound({.., audition, own, extras})`, `trackFrame(dump)`;
parseStatus gives `rec` and `sel`. `site/manager/mmlink.js`: `link.dumpTrack(slot)`, `link.param(track, id, value)`,
`link.note(ch, n, vel)`.

### `31` BROWSE: the unit's sound browser opened on a preset

The web manager's LIBRARY **LOAD ON FM-1**: the unit's own sound browser opens on a track at a preset, exactly as if
PRESETS had been turned to it. The track previews it (the model's track sound and the sequencer's preview, never the
pattern's copy: no undo level, nothing saved); stopped, a short note sounds. The owner decides on the unit: **OCT−
cancels** (the track's own sound back, its mix too), **OCT+ loads** it (the pattern's track sound: one undo level), as
with the browser opened from the panel.

Request: `F0 7D 4D 4D 01 31 <track> <id hi> <id mid> <id lo> <chk> F7`

| field | |
| --- | --- |
| track | 0..5; `7F` the selected track. Another track than the selected one is selected first (a browser already open on another track puts that track's own sound back first, as SHIFT + SELECT in the browser does) |
| id | the preset id, 3 x 7 bits: a factory preset 1..95, one of MY presets (LIST's id). A pool sound: its preset's id |

Reply: ACK (`52`) with a = the track + 1, b = the browser's place + 1 (its list ALL, no kind filter). Statuses: OK;
NOT FOUND (no preset with that id: nothing opened); BAD TRACK (6 or more); BUSY (a name is being typed on the unit,
SAVE PRESET or the name editor: the typing is kept); BAD LENGTH. It runs in the handler (the browser's state and the
track's sound, as a knob turn; nothing read in or written), while playing too, and wakes the screen.

The page follows it with STATUS (`42`): its flags byte has `40` while the unit's browser is open. A track's DUMP
(source 4) has extras flag `10` while the browser previews on that track; once the browser closed, the track's preset
id in the DUMP says whether the owner loaded the preset (OCT+) or not.

`site/manager/mmsysex.js`: `browseRequest({track, id})`; parseStatus gives `browse`, a
track's DUMP's extras `browse`. `site/manager/mmlink.js`: `link.browse(track, id)`. Code: `core/app/fizz_sx.c`
`sx_browse`, `core/app/ctl_presets.c` `qd_br_goto`; tests: `core/tests/test_sysex.c` `browse_tests`.

### `32` PATTERN INFO, `33` STEPS: the open pattern, read

The manager's piano roll reads with these. Both read the pattern the unit has open (the one its panel edits, STATUS's
pattern); nothing is written, and both run while playing. Bytes are 7 bits; "packed" is this file's 7-bit packing
(groups of 7 bytes, their top bits first).

**`32` PATTERN INFO** (no body) -> `72`:

| bytes | |
| --- | --- |
| 1 | the pattern, 0..63 (bank A..D x 16) |
| 2 | its revision (14 bits): moves whenever the unit's undo sees the pattern change (a gesture closed with a change, an undo or redo, a pattern's levels forgotten, a project loaded); STATUS carries it too |
| 2, 1 | bpm (30..300), swing (50..80) |
| 3 | master length (21 bits): 0 AUTO, 16..1024, 65535 INF |
| 2, 1 | the pattern's locks (of 1024), used |
| 1, 1, 1 | tracks (6), a step's bytes (20), a track's settings' bytes (44) |
| 6 x (51 + 12) | each track: its `qd_tset_t` packed (44 bytes: the step defaults, channel, voices, rate, swing, transpose, mute, the loop's pages and each page's start and end, scale, root, MIDI FX, MIDI OUT; the pattern record's own layout), then its sound's name (12, spaces) |

**`33` STEPS** `<track> <first> <count> <flags>` -> `73` replies, then `74`:

| field | |
| --- | --- |
| track | 0..5; `7F` the selected one |
| first | 0..127 |
| count | 1..127; 0: to step 128 |
| flags | `01`: the steps' locks too |

`73`: the pattern, the track, the first step, n (at most 32), the revision (2), then each step's 20 bytes
(`qd_step_wire`: the override bits (2), flags (`01` a trig, `80` it has locks), the trig type, the six note slots,
velocity, length index, micro (signed), ratchet (count - 1, ramp << 4), chance, condition, sound lock (0..128), strum,
step function, MIDI FX) packed on their own: 23 bytes a step. `74` (with `01`): the pattern, the track, the part (0..),
last (1 on the final one), n (at most 127), then each lock: its step, its id (2: the sound's values 0..118, then PAN
DELAY REVERB CHORUS LEVEL CRUSH ROBOT WARP GLITCH TV, 119..128), its value + 2^20 (3). A range with no locks still
gets one `74`, empty and last. The replies go out as the reply ring has room, as DUMP's do. Errors: `7F` BAD TRACK,
BAD SLOT (a range past step 128), BAD LENGTH, `33`.

STATUS carries the open pattern's revision too ("The package", above).

`site/manager/mmsysex.js`: `pinfoRequest()`, `stepsRequest({track, first, count, locks})`, `parsePinfo`, `parseSteps`,
`parseLocks`; `site/manager/mmseq.js` decodes the steps and settings; `site/manager/mmlink.js`: `link.patternInfo()`,
`link.steps(track, {first, count, locks})`. Code: `core/app/fizz_sx.c` `sx_pinfo`, `sx_steps`, `sx_steps_part`;
`core/app/undo.c` (the revision). Tests: `core/tests/test_sysex.c` `seq_read_tests` (`--seq-frames FILE` writes the
replies).

### `34` STEP SET, `35` LOCK SET, `36` STEPS PUT, `39` UNDO: the open pattern, written

The manager edits the pattern the unit has open, as its panel does, while playing
too. Every write begins with **the pattern the page believes is open** (0..63) and the track (0..5, `7F` the
selected): another pattern open answers BAD PATTERN (12) with b = the open pattern + 1, and changes nothing. Each write
is an input to the unit's undo: writes within half a second of each other are **one undo level** (a drag, as a knob's
turn); STEPS PUT and a CLEAR are a level of their own. The pattern is saved as the panel's edits are (the store hashes
it). Values are 3 x 7 bits + 2^20, as PARAM's. The **step mask** is 19 bytes: step s is bit s % 7 of byte s / 7. The
reply is ACK (`52`): a = the track + 1, b = the steps (or locks) changed; the status is the first refusal's: BAD
PATTERN, BAD TRACK, BAD VALUE (13: a value the core's setter refuses), FULL (the pattern's 1024 locks), BAD LENGTH.

| command | body |
| --- | --- |
| `34` STEP SET | pattern, track, mask, n, then n fields: field, value (3); NOTES: field, count, the notes (count bytes). Fields: 0 TRIG (0 NONE: the step and its locks cleared; 1 NOTE, 2 LOCK, 3 TIE: a trig of that type; 4 a plain trig, the tap), 1 NOTES (a chord, up to 6; count 0: the track's notes again), 2 VEL, 3 LEN (index), 4 MICRO, 5 RATCHET (count 1..8 \| ramp << 4), 6 COND, 7 CHANCE, 8 SOUND (0..128), 9 STRUM, 10 FUNC, 11 MFX, 12 RESET (a QD_PM_* back to the track's), 13 CLEAR. Setting a value on an empty step makes a trig, as on the panel |
| `35` LOCK SET | pattern, track, mask, n (at most 16), then n entries: op (0 set, 1 clear that id, 2 clear every lock), id (2), value (3). The id's range is `qd_lock_range`'s (site/manager/mmseqnames.js LOCKS). FULL stops it: what went in stays (b says how many) |
| `36` STEPS PUT | pattern, track, first, n (at most 24), each step's 20 bytes packed on its own (23 bytes): the steps replaced, their old locks cleared (a paste; 24 steps make a 564-byte frame, under the unit's 640) |
| `39` UNDO | 0 undo, 1 redo: the unit's own (SHIFT + F1 / F2), one history for the panel and the page; b = the level's kind + 1; NOT FOUND when there is none |

`site/manager/mmsysex.js`: `stepSetRequest`, `lockSetRequest`, `stepsPutRequest`, `undoRequest`, `FIELD`, `maskOf`;
`site/manager/mmlink.js`: `link.stepSet`, `link.lockSet`, `link.stepsPut`, `link.undo`. Code: `core/app/fizz_sx.c`
`sx_stepset`, `sx_lockset`, `sx_stepsput`, `sx_undo`; tests: `core/tests/test_sysex.c` `seq_write_tests`
(`--seq-writes FILE` writes the frames it sends).

### `37` TRACK SET, `38` GO TO PATTERN

**`37` TRACK SET** `<pattern> <track> <n>` then n fields (field, value 3 x 7 bits + 2^20), each a change of
the track's settings in the open pattern (one undo input, as STEP SET's; BAD PATTERN, BAD TRACK, BAD VALUE as above):
0 LOOP (the page mask, 1..255), 1 PSTART / 2 PEND (page << 4 | step: a page's first / last step, never start past
end), 3 RATE (a rate code, base x 3 + type), 4 SWING (0 / 1), 5 TRANSPOSE (-48..48), 6 MUTE (0 / 1), 7 DEF (QD_PM_*
<< 8 | value: a step default, `qd_tdef_set`), 8 DEFNOTE (slot << 8 | pitch). ACK b = the fields taken.

**`38` GO TO PATTERN** `<pattern 0..63>`: as the unit's own pattern keys: stopped, at once (a pattern not in RAM is
chosen once it is read in); playing, with the project's launch (END, BAR, BEAT, NOW). ACK a = the pattern + 1, b = 1
done now, 2 later. PATTERN INFO and STATUS say which pattern is open; the writes refuse the old one (BAD PATTERN).

`site/manager/mmsysex.js`: `trackSetRequest`, `TFIELD`, `gotoRequest`; `mmlink.js`: `link.trackSet`, `link.gotoPattern`;
code: `core/app/fizz_sx.c` `sx_trackset`, `sx_tfield`, `sx_goto`; tests: `core/tests/test_sysex.c` `seq_phase3_tests`.

## What the unit does with a sound

- **Stores it** in the MY PRESETS place or POOL number, with its name. A MY PRESETS import gets its own preset id, its tags as sent or else its first tag read from the sound (BASS, KEYS, PLUCK, PAD, LEAD, DRUMS or FX; the owner can add more in
  the browser, SHIFT + B2..B8), marked imported (the ↓ in the browser).
  - A POOL import (the pool holds references to presets): the sound becomes one of MY presets too (imported,
    in the first free place), and the POOL number references it. The reply keeps its format: the POOL flag and the
    POOL number. With MY presets full, a POOL store replies FULL too.
  - A POOL number stored over: it references the new preset; steps that lock that number play it. Tracks keep their
    own copies.
- **Shows it** for about a second, over any screen including the EDIT view: the cassette drops in with the name and slot number, in MY PRESETS' cream or the POOL's green, with "MY PRESETS" / "POOL" above and **imported** below.
- **Saves it** through the usual autosave. The library and the project are written by themselves a moment later, as for any edit (`core/app/persist.c`).
- **Undo.** SHIFT + F1 undoes **one message**, or **one batch**.
  - A batch is the messages after the first, sent with BATCH (`02`) and arriving less than half a second apart. Each joins the first message's level.
  - A track's pan and sends set with LOAD are the project's track settings, which undo does not cover: undo takes the sound back, not the mix.
- **Keeps its mix**: a preset carries its pan and its chorus / delay / reverb sends (the fields mixmask gives). Loading it later from the browser (PRESETS, F2) sets the track's pan and sends to them; a step's sound lock does not.
- **LOAD** (`04`, track 0..5) also puts the sound on that track in the pattern playing, the same as choosing it on the sounds page.
  - A POOL import becomes the track's source (its number); a MY PRESETS import is loaded as a copy.
  - mixmask picks which of pan / chorus / delay / reverb the track also takes. The rest stay as they are.

## From a program

```js
import { storeSound, identity, parseReply, defaults, blobOf, valuesOf, ID } from "./tools/fizz_sysex.mjs";

const values = defaults();              // INIT's 119 values
values[ID.CHIP] = 3;                    // HURDY
values[ID.DRIVE] = 30;
const frame = storeSound({
  name: "MY HURDY", blob: blobOf(values),
  drive: values[ID.DRIVE],              // the frame's DRIVE wins over the sound's: always the same number
  slot: 0,                              // the first free place in MY PRESETS (pool: true, the project's POOL)
  batch: false,                         // true from the second sound of a batch on: one undo for all of them
  pan: -10, reverb: 40,                 // the preset keeps them
  tags: ["PAD"],                        // or none: the unit's classifier decides
  // track: 2,                          // onto track 3 as well (LOAD)
});
midiOutput.send(frame);                 // Web MIDI, opened with { sysex: true }
// and from midiInput: parseReply(bytes) -> { kind: "store", status: 0, statusName: "OK", pool: false, slot }
```

To change a sound already on the unit: `dumpRequest`, `parseDump(bytes).blob`, `valuesOf(blob)`, then as above. To copy
one unchanged: `restoreFrame(bytes, { slot })`.

**Digitone sounds do not go in.** FIZZ takes Digitone `.dnsnd` and `.dn2pst` presets because it is an FM synthesizer.
This one is not, and answers BAD PATCH to them. `tools/dn2pst.mjs` and `tools/test_sysex_dnsnd.mjs` are left from it.

## Limits

- A frame waits for its `F7`. A partial frame followed by another status byte is dropped.
- Replies wait in a 4 KiB ring and leave as the port has room, so a long run of them goes out as the host reads.
- The identity request does not use the universal Identity Request (`F0 7E 7F 06 01 F7`), so that the firmware does not claim a manufacturer ID.
