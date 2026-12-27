# Changelog

What each release of MEDIEVAL MONSTERS SOUNDS changed, for the people who play it. `firmware/release.py` moves
the Unreleased section under the new version.

## Unreleased

<!-- The next release's notes, for testers, in plain language. firmware/release.py moves them. -->

- **All eight filter modes light their keys.** In the sound editor, holding B4 shows the filter's modes on B1 to B8, but
  B7 (BP+HP) and B8 (ALL) stayed dark, though they worked. Now they light like the others.

## 1.0.1 (2026-12-27)

- **A repeated note always sounds on SHAWM and HURDY.** When a key was struck again while its last note still sounded,
  the new note was silent. In the demo song the hurdy-gurdy's drone lost every second strike, and the shawm its first
  note each time A03 came round. Now every strike sounds, so the demo's drone is fuller than it was.
- **The chant ends a word cleanly.** A word no longer thumps at its end (in the demo's A04 FULL: after ALLELUIA and
  AMEN), nor at its start. Two causes, both fixed: each word was written a little short, so it stopped mid-sound and
  ran into silence that was never written, and when a word ended the SID's volume register jumped back to full, which
  on the 6581 is a step in the output. Now the word is written to its end and faded out, and the register rests at the
  word's silence. A sound that also plays the SID's oscillators glides back to full volume over about 15 ms.
- The vowels of every word are as long as they were meant to be (the word's length is unchanged).
- **The filter's envelope reaches the whole filter.** F ENV's DEPTH barely moved the cutoff (at full, a sixteenth of its
  range); now full DEPTH goes from one end to the other. BP SWEEP, PWM BASS and BUZZ BASS open much wider than they did,
  and so does any sound of yours that uses DEPTH: turn DEPTH down if one is now too bright.
- **A long glide is long.** With SLOPE on TIME, an octave never took more than 0.14 seconds however high TIME was. Now
  TIME sets the length for any interval, up to about a second and a half: a sound of yours with a high TIME glides
  slower than before.
- **MIDI CC 49 reaches all eight filter modes.** OFF and BANDPASS could not be chosen. The modes now share the CC's
  range evenly, so a CC 49 value recorded in a song may pick another mode than it did.
- **The step screens are whole again.** Turning a knob with a step held cut the top of the CHANCE, CONDITION and TRIG
  screens; and CONDITION's 100% no longer sits on its lights.
- **A medieval sound is saved under its own kind.** A harp is a PLUCK, bells are KEYS, a tabor is DRUMS; they were all
  LEAD. Sounds you saved before keep the kind they have.
- **The manager sends the DRIVE it shows.** A DRIVE changed on the SOUND page did not reach the FM-1, and a sound sent
  from a file arrived with DRIVE at 0. If you sent sounds from files before, send them again.

## 1.0.0 (2026-11-30)

The first full release: the medieval groovebox, tested on an FM-1.

- **Five medieval instruments**, picked by a sound's CHIP: SHAWM, HURDY (the hurdy-gurdy, its drone and its buzzing
  dog), PSALTERY, BELLS and TABOR (and the nakers). On an instrument the PW knobs are TONE, AIR and BODY. Every note is
  a little different, as a player's, and a harder note is brighter.
- **The Latin chant**: VOX sings fifty-four Latin words in six banks (MASS, HOURS, HELL, BEASTS, SAINTS, COUNT), read
  as Latin is read in church; SAY's random words too.
- **The title, in a loop**: MEDIEVAL, MONSTERS and SOUNDS drop in one word after another, the six beasts walk onto
  the vine one by one, then the ink runs down the page and they walk off.
- **A medieval demo song**: an estampie in D Dorian, A01 INTRO, A02 ESTAMPIE, A03 DUCTIA, A04 FULL.
- **The manuscript on the screen**: the pigments of an illuminated book, the title folio, THE FOLIO as the edit page
  (leaves, a red bird, demons on locked steps), a medieval cast, THE ABBEY of effects (CHOIR, CRYPT, NAVE, MOTH, BRAZEN,
  WYRM, PALIMPSEST, CANDLE).
- **Its own identity** (FM-1_941), store and SysEx; the site's TRY, INSTALL and MANAGER pages (TRY and INSTALL dressed as a folio: parchment, black-letter headings, the beasts on the vine; the manager opens on a page being illuminated: the initial in gold and azurite, the pen writing the title, the beasts coming onto the vine), and the guide.
- Tested on a real FM-1: installed from the official V15 and from another firmware, left to V15 and back; the demo
  song plays with no audio overruns (the main core about 57 % busy, the second about 25 %).
- Known: the spoken remarks over the mix are silent; many factory sounds are still the SID's.

## 0.6.0 (2026-11-29)

- **The abbey of effects.** The eight effects are the abbey's rooms, on the unit, its labels and the manager: CHOIR (the chorus), CRYPT (the echo), NAVE (the reverb), MOTH (the crush), BRAZEN (the ring), WYRM (the warp), PALIMPSEST (the glitch) and CANDLE (the old TV). The sends and the FX MIX follow.
- **CANDLE's room is a candle in a stone niche**: lit while its send is up, TONE its flame's colour, HUM how it gutters, DRIVE how tall it burns.
- SENDS shows the abbey's front clean.

## 0.5.0 (2026-11-29)

- **A medieval demo song.** The four built-in patterns are an estampie at 108 BPM in D Dorian, on the medieval instruments: A01 INTRO (the hurdy-gurdy's drone, the psaltery, the bells, the chant: Kyrie .. eleison), A02 ESTAMPIE (+ the tabor and the nakers and the shawm's tune), A03 DUCTIA (the second strain, a roll of ratchets into the last), A04 FULL (everything, Alleluia .. amen).
- **Players, not a machine**: every part leans a little off the grid (micro-timing), its force moving from note to note, on top of each instrument's own variation.
- Note: a project you saved keeps its own patterns; the new song is what a fresh unit (or a new project) starts with.

## 0.4.0 (2026-11-29)

- **The chant.** VOX sings again, its own voice now: a man's chant through formants, with a vibrato that comes in late and long held vowels, read as Latin is read in church (c before e and i soft, qu as kw, ae as e, the h silent). SPEED, PITCH, THROAT and MOUTH shape the voice; the word follows ROOT.
- **Fifty-four Latin words** in six banks: MASS (Kyrie, eleison, Gloria, Sanctus, Agnus Dei, Amen ..), HOURS (Alleluia, Hosanna, Ave Maria ..), HELL (Dies irae, Requiem, Miserere ..), BEASTS (Draco, Basiliscus, Gryphus, Phoenix ..), SAINTS and COUNT (unus .. novem). SAY's random words are sung the same way.
- The spoken remarks over the mix stay silent.

## 0.3.0 (2026-11-29)

- **The medieval instruments.** A sound's CHIP now picks one of five instruments besides the SID: SHAWM (a double reed with a scoop into the note), HURDY (the wheel, a drone and the dog's buzz), PSALTERY (plucked strings), BELLS and TABOR (with its snare string). On an instrument the PW knobs are TONE, AIR and BODY.
- **Played, not machined**: every note is a little different in tuning, loudness, attack and timbre, and a harder note is brighter, not only louder.
- **Fourteen factory sounds** use them: SHAWM, BOMBARDE, HURDY-GURDY, HURDY DRONE, PSALTERY, HARP, BELLS, CHIME, CARILLON, TABOR, NAKERS, FRAME DRUM, REED DRONE, SNARE TABOR (in place of the spy sounds and the silent words).
- An instrument costs about half a SID voice.

## 0.2.0 (2026-11-29)

- **The screens in the manuscript's pigments**: iron-gall ink for the ground, lead white, vermilion, azurite, shell gold, verdigris and the rest; the 8-bit frame's palette refitted so every pigment shows true.
- **The title is a folio**: an illuminated initial, MM SOUNDS dropping in and its ink running down the page, the six beasts breathing on the vine (playing, each strikes on its beat).
- **THE FOLIO** replaces the room: the page is parchment, the steps' notes are leaves on stems, the playhead a red bird, the locked steps little demons, the tracks a gold and azurite bar.
- **A medieval cast** everywhere else: a little monk, red imps, stone gargoyles, a green man, the abbey's front with a rose window that lights.

## 0.1.0 (2026-11-28)

- **Its own identity.** MEDIEVAL MONSTERS SOUNDS answers as FM-1_941, keeps its projects and presets under its own store magic (MMB2) and speaks its own SysEx (7D 4D 4D): the manager on this site talks to it.
- **The old speech engine is out** (it had no licence). The VOX words and the spoken messages are silent until the formant chant arrives; everything else plays as before.
- **Room for the medieval engines**: 19 KB of flash, 17 KB of RAM code and 16 KB of pool now free.

## 0.0.1 (2026-11-28)

- **The first build.** The sequencer, the controls and the platform, with their own identity (FM-1_941) and store. The medieval engines and art are not in yet: it still sounds like the groovebox it is built on. For trying the install and the manager.
