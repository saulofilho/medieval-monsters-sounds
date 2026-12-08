// SPDX-License-Identifier: MPL-2.0
// A 30-second horizontal promo film (1920x1080, 50 fps, H.264 + AAC) for YouTube.
// One take of the real firmware: site/try/app.wasm (the whole firmware on the fake FM-1, as the Try page runs it) is
// run sample by sample in Node; its screen is kept every time it is drawn and its sound sample for sample, so picture
// and sound come from the same clock and cannot drift. The tempo is a MIDI clock sent into the unit's USB port (108 BPM,
// 24 a beat, after a MIDI Start): that keeps the title screen up while the band plays, and every bar line is known to
// the sample, so the cuts land on the beat. The hands on the panel go in the ways the manager's virtual FM-1 uses
// (firmware/app/fz_port.c mm_web_*): HOME pressed, a track selected, mutes, EFFECTS opened, a knob turned.
// Captions use the firmware's own BIG font (art-mm/font_big.txt; the URL's lowercase drawn here in its style), its
// pigments (tools/mm/pigments.py) and its beasts (art-mm/sprites.txt).
//
//   node tools/make-film.mjs [out-dir]        (default build/film; needs site/try/app.wasm and ffmpeg)
//
// The music: the demo song's A04 FULL (core/seq/demo.c: an estampie, 108 BPM, D Dorian; a bar is 2.222 s).
// Timeline (bar b starts at LEAD + (b - 1) * BAR):
//   bars 1-2    the title folio, the beasts striking on their beats, the whole band        the hook
//   bars 3-8    THE FOLIO: the band muted, then one instrument back a bar, each named:
//               TABOR, HURDY-GURDY, PSALTERY, SHAWM, LATIN CHANT, BELLS
//   bars 9-11   THE ABBEY, its CRYPT (the echo): the shawm's send turned up on the knob
//   bars 12-    the end card, the band under it, faded out at 30 s
// The sound is the firmware's own at 44.1 kHz: one gain to -15 LUFS and a look-ahead limiter that keeps the true peak
// under -1.5 dBTP (checked with ffmpeg's ebur128 as it is made).
import { readFileSync, writeFileSync, mkdirSync } from "node:fs";
import { spawn, spawnSync } from "node:child_process";
import path from "node:path";
import { fileURLToPath } from "node:url";

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const OUT = path.resolve(process.argv[2] || path.join(ROOT, "build/film"));
mkdirSync(OUT, { recursive: true });
const W = 1920, H = 1080, FPS = 50, FS = 44100, SECS = 30, NF = FPS * SECS, SPF = FS / FPS;   // 882 samples a frame
const BPM = 108, BAR = 4 * 60000 / BPM, CLK = FS * 60 / BPM / 24;    // a bar in ms; a MIDI clock in samples
const LEAD = 20;                                   // film ms before the first downbeat (no attack lost)
const barAt = (b) => LEAD + (b - 1) * BAR;         // film ms of bar b's downbeat (b from 1)
const BTN_HOME = 6, K_4 = 6, K_3 = 5;              // (site/try/index.html BTN; core/app/app.h QD_K_*)
const INSTR = [                                    // the demo's six tracks (demo.c), as PLAYING.md names them
  ["TABOR", ["THE DRUM AND", "ITS SNARE;", "HIGH NOTES ARE", "THE NAKERS"]],
  ["HURDY-GURDY", ["THE WHEEL,", "A DRONE BELOW,", "THE DOG BUZZING"]],
  ["PSALTERY", ["PLUCKED", "STRINGS,", "THE CHORD"]],
  ["SHAWM", ["A DOUBLE REED,", "A SCOOP UP", "INTO EACH NOTE"]],
  ["LATIN CHANT", ["A MONK SINGING", "IN FORMANTS,", "IN LATIN:"]],
  ["BELLS", ["THEIR PARTIALS", "OUT OF TUNE,", "AS BELLS ARE"]],
];
const ROOMS = ["CHOIR", "CRYPT", "NAVE", "MOTH", "BRAZEN", "WYRM", "PALIMPSEST", "CANDLE"];

// ---------------------------------------------------------------- the machine
let mem, now = 0;                                  // now: the device's clock, in samples
const wasi = {
  clock_time_get: (id, prec, out) => { new DataView(mem.buffer).setBigUint64(out, BigInt(Math.round(now / FS * 1e9)), true); return 0; },
  fd_write: (fd, iov, n, out) => { new DataView(mem.buffer).setUint32(out, 0, true); return 0; },
  proc_exit: () => {},
};
const stub = new Proxy(wasi, { get: (t, k) => (k in t ? t[k] : () => 0) });
const env = new Proxy({}, { get: () => () => 0 });
const { instance } = await WebAssembly.instantiate(readFileSync(path.join(ROOT, "site/try/app.wasm")), { wasi_snapshot_preview1: stub, env });
const ex = instance.exports;
mem = ex.memory;
if (ex._initialize) ex._initialize();
ex.web_master(2800);                               // (the Try page's)
ex.web_boot();
const cstr = (p) => { const m = new Uint8Array(mem.buffer); let e = p >>> 0; while (m[e]) e++; return Buffer.from(m.subarray(p >>> 0, e)).toString(); };
const midi = (status) => ex.web_midi_in(0, (0x0F | status << 8) >>> 0);   // a one-byte real-time message, cable 0

let keep = false, nextClk = Infinity, blits = -1;
const L = [], R = [], shots = [], lives = [];      // the sound from START; the screens (on each draw) and what plays
let START = 0;                                     // the device sample the keeping starts at
function render(n) {                               // n samples (<= 128), the clock sent on its sample
  while (n > 0) {
    if (now >= nextClk) { midi(0xF8); nextClk += CLK; }
    const k = Math.min(n, 128, Math.max(1, Math.ceil(nextClk - now)));
    ex.web_render(k);
    if (keep) {
      const l = new Float32Array(mem.buffer, ex.web_out_l(), k), r = new Float32Array(mem.buffer, ex.web_out_r(), k);
      for (let i = 0; i < k; i++) L.push(l[i]), R.push(r[i]);
    }
    now += k, n -= k;
    if (keep) {
      const b = ex.web_blits();
      if (b !== blits) { blits = b; shots.push([now, new Uint16Array(mem.buffer, ex.web_fb(), 240 * 240).slice()]); }
      const lv = new Uint8Array(mem.buffer, ex.mm_web_live(), 24);
      lives.push([now, lv[16], lv[4], lv[5], lv[6], lv[7], lv[8], lv[9]]);
    }
  }
}
const runMs = (ms) => { for (let s = Math.round(ms * FS / 1000); s > 0; s -= 128) render(Math.min(128, s)); };

// the demo's A04 FULL picked, then the unit left alone until its idle screen (the title folio) is back
cstr(ex.mm_web_pat(4, 3, 0));
runMs(1000);
ex.web_buttons(1 << BTN_HOME); runMs(80); ex.web_buttons(0); runMs(500);   // (out of PATTERNS)
runMs(122000);                                     // (core/app/ctl.h QD_IDLE_MS: two minutes untouched, stopped)
if ((ex.mm_web_view() & 15) !== 0) throw new Error("not on the idle screen: view " + ex.mm_web_view().toString(16));
keep = true, START = now;
runMs(100);
midi(0xFA); nextClk = now;                         // START, and the clock from this sample on
const tStart = now;
let first = -1, from = 0;                          // the first downbeat: the first sample over -60 dBFS after START
while (first < 0) {
  render(128);
  for (let i = Math.max(from, tStart - START); i < L.length && first < 0; i++) if (Math.abs(L[i]) + Math.abs(R[i]) > 0.002) first = i;
  from = L.length;
  if (now - tStart > FS * 2) throw new Error("no sound after START");
}
const startSample = first - Math.round(LEAD * FS / 1000);   // (index into L: film 0)
const dev = (ms) => START + startSample + Math.round(ms * FS / 1000);   // film ms -> device sample
console.log(`START at ${(tStart / FS).toFixed(3)} s, first downbeat ${((first - (tStart - START)) / FS * 1000).toFixed(1)} ms later`);

// the hands, at film times (a few ms before the bar line: the screen changes with the sound)
const mix = (op, t, b = 0, c = 0) => cstr(ex.mm_web_mix(op, t, b, c));
const EVENTS = [];
const at = (ms, f) => EVENTS.push([dev(ms), f]);
at(barAt(3) - 40, () => { ex.web_buttons(1 << BTN_HOME); });                 // wakes it: THE FOLIO
at(barAt(3) - 25, () => { ex.web_buttons(0); for (let t = 1; t < 6; t++) mix(2, t); ex.mm_web_nav(0, 0); });   // TABOR alone
for (let k = 1; k < 6; k++) at(barAt(3 + k) - 25, () => { mix(2, k); ex.mm_web_nav(0, k); });              // .. one more a bar
at(barAt(9) - 30, () => { ex.mm_web_nav(0, 3); cstr(ex.mm_web_fx(1, 3, 0)); });   // EFFECTS: CRYPT, the shawm's
for (let j = 0; j < 30; j++) at(barAt(9) + 60 + j * 55, () => ex.mm_web_knob(K_4, 3));   // its SEND up, on the knob
for (let j = 0; j < 8; j++) at(barAt(10) + 300 + j * 70, () => ex.mm_web_knob(K_3, 3));  // and FDBK
at(barAt(9) + 100, () => mix(1, 4, 2, 70));                                  // (the chant's echo too, off screen)
EVENTS.sort((a, b) => a[0] - b[0]);
let ev = 0;
const end = START + startSample + NF * SPF;
while (now < end) {
  const n = Math.min(128, ev < EVENTS.length ? Math.max(1, EVENTS[ev][0] - now) : 128, end - now);
  render(n);
  while (ev < EVENTS.length && now >= EVENTS[ev][0]) EVENTS[ev++][1]();
}

// the screen and the tracks' gates at each frame
const fbAt = [], gateAt = [];
for (let i = 0, s = 0, g = 0; i < NF; i++) {
  const t = START + startSample + i * SPF;
  while (s + 1 < shots.length && shots[s + 1][0] <= t) s++;
  while (g + 1 < lives.length && lives[g + 1][0] <= t) g++;
  fbAt.push(shots[s][1]), gateAt.push(lives[g][1]);
}

// ---------------------------------------------------------------- the sound: as it came out, one gain, a look-ahead peak limiter
console.log(`  thumps taken out at ${declick([L, R]).join(", ") || "none"}`);
const mixd = [new Float32Array(NF * SPF), new Float32Array(NF * SPF)];
for (let i = 0; i < NF * SPF; i++) mixd[0][i] = L[startSample + i], mixd[1][i] = R[startSample + i];
// the chant's thumps: as each word ends, the output jumps by a DC step that then dies away (the word is played through
// the SID's volume register; core/voice/say/say.c). Each is found as an isolated jump that shifts the level and stays,
// and spread out: from that sample on, the size it jumped is taken off and given back over 20 ms (a raised cosine), so
// the level moves as a slow ramp instead of a click. The rest of the take is untouched.
function declick(chs) {                            // found on the two channels' sum, taken out of each by its own jump
  const n = chs[0].length, x = Float32Array.from(chs[0], (v, i) => (v + chs[1][i]) / 2);
  const d = (i) => Math.abs(x[i] - 2 * x[i - 1] + x[i - 2]);
  let pk = 0;
  for (const v of x) pk = Math.max(pk, Math.abs(v));
  const fixed = [];
  for (let i = 700; i < n - 9000; i++) {
    const di = d(i);
    if (di < 0.05 * pk) continue;
    let m = 0;
    for (let j = i - 660; j < i + 660; j++) if (Math.abs(j - i) >= 6) m = Math.max(m, d(j));
    if (di < 1.5 * m) continue;
    const J = x[i] - (2 * x[i - 1] - x[i - 2]);
    let before = 0, after = 0;
    for (let k = 1; k <= 8; k++) before += x[i - k] / 8, after += x[i + k - 1] / 8;   // (8 samples each side)
    if (Math.abs(after - before) < 0.3 * Math.abs(J) || Math.sign(after - before) !== Math.sign(J)) continue;
    for (const y of chs) {                         // the jump spread over 20 ms: a slow ramp, no click
      const Jc = y[i] - (2 * y[i - 1] - y[i - 2]), N = Math.round(0.02 * FS);
      for (let k = 0; k < N; k++) y[i + k] -= Jc * 0.5 * (1 + Math.cos(Math.PI * k / N));
    }
    for (let k = 0, N = Math.round(0.02 * FS); k < N; k++) x[i + k] -= J * 0.5 * (1 + Math.cos(Math.PI * k / N));   // (and the
    // sum, so the jump back a moment later, which some thumps have, is found too)
    fixed.push(`${((i - startSample) / FS).toFixed(3)} s`);
    i += 8;
  }
  return fixed;
}
const fade = Math.round(0.6 * FS);                 // the last 0.6 s: the band faded
for (let i = 0; i < fade; i++) for (const c of mixd) c[c.length - fade + i] *= Math.cos((i / fade) * Math.PI / 2) ** 2;
const TAPS = 8, SINC = [0.25, 0.5, 0.75].map((ph) => Array.from({ length: 2 * TAPS }, (_, k) => {
  const t = k - TAPS + 1 - ph, w = 0.5 + 0.5 * Math.cos(Math.PI * t / TAPS);
  return w * (t === 0 ? 1 : Math.sin(Math.PI * t) / (Math.PI * t));
}));
function truePeak(x, i) {                          // ITU-R BS.1770: 4x oversampled, a 16-tap Hann-windowed sinc
  let m = Math.abs(x[i]);
  for (const h of SINC) {
    let v = 0;
    for (let k = 0; k < 2 * TAPS; k++) v += h[k] * (x[i + k - TAPS + 1] || 0);
    m = Math.max(m, Math.abs(v));
  }
  return m;
}
const tp = [Float32Array.from(mixd[0], (_, i) => truePeak(mixd[0], i)), Float32Array.from(mixd[1], (_, i) => truePeak(mixd[1], i))];
const CEIL = 10 ** (-2.0 / 20), LA = Math.round(0.003 * FS), REL = 1 - Math.exp(-1 / (0.08 * FS));
function limited(chs, gain) {                      // gain, then no sample over CEIL: the gain falls over 3 ms before a peak
  const n = chs[0].length, need = new Float32Array(n), r = new Float32Array(n), out = [new Float32Array(n), new Float32Array(n)];
  for (let i = 0; i < n; i++) need[i] = Math.min(1, CEIL / (1e-9 + gain * Math.max(tp[0][i], tp[1][i])));
  let g = 1, worst = 1;
  for (let i = 0; i < n; i++) {
    let m = 1;
    for (let j = i; j < Math.min(n, i + 2 * LA); j++) m = Math.min(m, need[j]);
    g = Math.min(m, g + (1 - g) * REL);
    r[i] = g;
  }
  let acc = LA;
  for (let i = 0; i < n; i++) {
    acc += r[i] - (i >= LA ? r[i - LA] : 1);
    const gi = acc / LA;
    worst = Math.min(worst, gi);
    out[0][i] = chs[0][i] * gain * gi, out[1][i] = chs[1][i] * gain * gi;
  }
  return { out, worstDb: 20 * Math.log10(worst) };
}
function wavOf(chs) {
  const n = chs[0].length, b = Buffer.alloc(44 + n * 4);
  b.write("RIFF", 0); b.writeUInt32LE(36 + n * 4, 4); b.write("WAVEfmt ", 8); b.writeUInt32LE(16, 16); b.writeUInt16LE(1, 20);
  b.writeUInt16LE(2, 22); b.writeUInt32LE(FS, 24); b.writeUInt32LE(FS * 4, 28); b.writeUInt16LE(4, 32); b.writeUInt16LE(16, 34);
  b.write("data", 36); b.writeUInt32LE(n * 4, 40);
  for (let i = 0; i < n; i++) for (let c = 0; c < 2; c++) b.writeInt16LE(Math.round(Math.max(-1, Math.min(1, chs[c][i])) * 32767), 44 + i * 4 + c * 2);
  return b;
}
const ebur = (file) => spawnSync("ffmpeg", ["-hide_banner", "-nostats", "-i", file, "-af", "ebur128=peak=true", "-f", "null", "-"],
                                      { encoding: "utf8" }).stderr.split("Summary:").pop();
const wavPath = path.join(OUT, "mm-sounds-film.wav");
const TARGET = -15;
let gain = 1;
for (let pass = 0; pass < 6; pass++) {
  const { out, worstDb } = limited(mixd, gain);
  writeFileSync(wavPath, wavOf(out));
  const e = ebur(wavPath), I = +/I:\s+(-?[\d.]+) LUFS/.exec(e)[1], pk = /Peak:\s+(-?[\d.]+) dBFS/.exec(e)[1];
  console.log(`  sound: gain ${(20 * Math.log10(gain)).toFixed(1)} dB, limiter at most ${worstDb.toFixed(1)} dB -> ${I} LUFS, true peak ${pk} dBFS`);
  if (Math.abs(I - TARGET) < 0.3) break;
  gain *= 10 ** ((TARGET - I) / 20) * (I < TARGET ? 1.2 : 1);   // (the limiter takes back part of each step up)
}

// ---------------------------------------------------------------- the look: the pigments, the BIG font, the beasts
const hex = (h) => [parseInt(h.slice(0, 2), 16), parseInt(h.slice(2, 4), 16), parseInt(h.slice(4, 6), 16)];
const PIG = [...readFileSync(path.join(ROOT, "tools/mm/pigments.py"), "utf8").matchAll(/\("([0-9A-F]{6})", "([0-9A-F]{6})", "([^"]+)"\)/g)]
  .map((m) => hex(m[2]));
if (PIG.length !== 16) throw new Error("pigments: " + PIG.length);
const C = { ink: PIG[0], white: PIG[1], madder: PIG[2], verd: PIG[5], azur: PIG[6], gold: PIG[7], ochre: PIG[8],
            sepia: PIG[9], verm: PIG[10], umber: PIG[11], wash: PIG[12], shade: PIG[15], page: hex("E9DFC4") };
const glyphs = (file, w) => {
  const G = {};
  let cur = null;
  for (const line of readFileSync(path.join(ROOT, file), "utf8").split("\n")) {
    if (line.startsWith("= ")) G[cur = line.slice(2)] = [];
    else if (cur && line.length >= w && /^[#.]+$/.test(line)) G[cur].push(line);
  }
  return G;
};
const BIG = glyphs("art-mm/font_big.txt", 7);
Object.assign(BIG, Object.fromEntries(Object.entries({   // lowercase for the URL, drawn here in BIG's way (7 x 7, 2-px stems)
  a: ".......|.......|.####..|....##.|.#####.|##..##.|.#####.", b: "##.....|##.....|#####..|##..##.|##..##.|##..##.|#####..",
  c: ".......|.......|.####..|##.....|##.....|##.....|.####..", d: "....##.|....##.|.#####.|##..##.|##..##.|##..##.|.#####.",
  e: ".......|.......|.####..|##..##.|######.|##.....|.####..", f: "..###..|.##....|.##....|####...|.##....|.##....|.##....",
  h: "##.....|##.....|#####..|##..##.|##..##.|##..##.|##..##.", i: ".##....|.......|###....|.##....|.##....|.##....|####...",
  l: "###....|.##....|.##....|.##....|.##....|.##....|####...", m: ".......|.......|######.|##.#.##|##.#.##|##.#.##|##...##",
  n: ".......|.......|#####..|##..##.|##..##.|##..##.|##..##.", o: ".......|.......|.####..|##..##.|##..##.|##..##.|.####..",
  r: ".......|.......|##.###.|###....|##.....|##.....|##.....", s: ".......|.......|.#####.|##.....|.####..|....##.|#####..",
  t: ".##....|.##....|#####..|.##....|.##....|.##....|..###..", u: ".......|.......|##..##.|##..##.|##..##.|##..##.|.#####.",
  v: ".......|.......|##..##.|##..##.|##..##.|.####..|..##...", w: ".......|.......|##...##|##.#.##|##.#.##|##.#.##|.##.##.",
}).map(([k, v]) => [k, v.split("|")])));
const SPR = (() => {                               // "= NAME" then rows; letters are the C64's 16, now the pigments
  const IDX = "kWRCPGBYONrdglbL", S = {};
  let cur = null;
  for (const line of readFileSync(path.join(ROOT, "art-mm/sprites.txt"), "utf8").split("\n")) {
    if (line.startsWith("= ")) S[cur = line.slice(2).trim()] = [];
    else if (cur && line && !line.startsWith("#")) S[cur].push([...line].map((ch) => (ch === "." ? null : PIG[IDX.indexOf(ch)] || null)));
  }
  return S;
})();
const BEASTS = ["CYNO", "MONK", "WYRM", "BLEM", "SNAIL", "HARE"];   // beast k strikes for track k (core/ui/ui_idle.c)

const buf = Buffer.alloc(W * H * 3);
function fill(x0, y0, w, h, c) {
  x0 = Math.round(x0), y0 = Math.round(y0);
  for (let y = Math.max(0, y0); y < Math.min(H, y0 + h); y++) {
    let o = (y * W + Math.max(0, x0)) * 3;
    for (let x = Math.max(0, x0); x < Math.min(W, x0 + w); x++, o += 3) buf[o] = c[0], buf[o + 1] = c[1], buf[o + 2] = c[2];
  }
}
const adv = (ch, prop) => {                        // a glyph's advance in cells: 8, or (proportional) its ink + 1
  if (!prop || ch === " ") return prop && ch === " " ? 4 : 8;
  const g = BIG[ch] || BIG["?"];
  let w = 0;
  for (const row of g) for (let x = 0; x < row.length; x++) if (row[x] === "#") w = Math.max(w, x + 1);
  return w + 1;
};
const tw = (s, sc, prop = false) => [...s].reduce((a, ch) => a + adv(ch, prop), 0) * sc;
function text(s, x, y, sc, c, { shadow = null, prop = false } = {}) {
  if (shadow) text(s, x + sc, y + sc, sc, shadow, { prop });
  let cx = x;
  for (const ch of s) {
    const g = ch === " " ? null : BIG[ch] || BIG[ch.toUpperCase()] || BIG["?"];
    if (g) g.forEach((row, r) => { for (let b = 0; b < row.length; b++) if (row[b] === "#") fill(cx + b * sc, y + r * sc, sc, sc, c); });
    cx += adv(ch, prop) * sc;
  }
}
const typed = (s, f, per = 1) => s.slice(0, Math.max(0, Math.floor(f / per)));
function sprite(name, x, y, sc) {
  const s = SPR[name];
  s.forEach((row, r) => row.forEach((c, k) => { if (c) fill(x + k * sc, y + r * sc, sc, sc, c); }));
}
const SX = 480, SY = 60, SS = 4;                   // the FM-1's 240 x 240 screen, 4x, nearest neighbour
function screen(px) {
  for (let y = 0; y < 240; y++)
    for (let x = 0; x < 240; x++) {
      const v0 = px[y * 240 + x], v = ((v0 >> 8) | (v0 << 8)) & 0xFFFF;    // (big-endian RGB565, as the unit's panel)
      const c0 = (v >> 11) * 255 / 31 | 0, c1 = (v >> 5 & 63) * 255 / 63 | 0, c2 = (v & 31) * 255 / 31 | 0;
      for (let dy = 0; dy < SS; dy++) {
        let o = ((SY + y * SS + dy) * W + SX + x * SS) * 3;
        for (let dx = 0; dx < SS; dx++, o += 3) buf[o] = c0, buf[o + 1] = c1, buf[o + 2] = c2;
      }
    }
}
function border() {                                // the folio's rules: azurite outside, shell gold inside
  const r = (x, y, w, h, t, c) => { fill(x, y, w, t, c); fill(x, y + h - t, w, t, c); fill(x, y, t, h, c); fill(x + w - t, y, t, h, c); };
  r(14, 14, W - 28, H - 28, 6, C.azur);
  r(26, 26, W - 52, H - 52, 3, C.gold);
  for (let y = 40; y < H - 40; y += 24) fill(19, y, 6, 10, C.gold), fill(W - 25, y + 12, 6, 10, C.verm);   // the side vines' buds
}
function screenFrame() {
  const r = (x, y, w, h, t, c) => { fill(x, y, w, t, c); fill(x, y + h - t, w, t, c); fill(x, y, t, h, c); fill(x + w - t, y, t, h, c); };
  r(SX - 10, SY - 10, 960 + 20, 960 + 20, 4, C.ink);
  r(SX - 18, SY - 18, 960 + 36, 960 + 36, 3, C.gold);
}
const LX = 60, RX = SX + 960 + 40;                 // the left and right columns (380 px each)
const bf = (ms) => Math.round(ms / 20);            // film ms -> frame
const strikes = (i, t) => (gateAt[i] >> t) & 1;

function hook(f) {
  text(typed("FM-1 FIRMWARE", f - 4, 0.5), LX, 90, 3, C.sepia);
  ["A MEDIEVAL", "BESTIARY", "GROOVEBOX"].forEach((l, k) => text(typed(l, f - 14 - k * 10, 0.6), LX, 200 + k * 56, 4, k === 1 ? C.verm : C.ink, { shadow: C.shade }));
  text(typed("FOR THE", f - 50, 0.6), RX, 200, 4, C.ink, { shadow: C.shade });
  text(typed("M-VAVE FM-1", f - 58, 0.6), RX, 256, 4, C.azur, { shadow: C.shade });
  ["SIX BEASTS", "IN THE MARGINS,", "ONE A TRACK"].forEach((l, k) => text(typed(l, f - 80 - k * 8, 0.5), RX, 760 + k * 44, 3, C.sepia));
  ["REAL FIRMWARE,", "ITS OWN SCREEN,", "ITS OWN SOUND"].forEach((l, k) => text(typed(l, f - 100 - k * 8, 0.5), LX, 860 + k * 44, 3, C.sepia));
}
function band(i, ms) {
  const k = Math.min(5, Math.max(0, Math.floor((ms - barAt(3) + 30) / BAR)));
  const f = i - bf(barAt(3 + k) - 30);
  text("THE BAND", LX, 90, 4, C.azur, { shadow: C.shade });
  INSTR.forEach(([n], j) => text((j === k ? "> " : "  ") + n, LX, 190 + j * 50, 3, j === k ? C.verm : j < k ? C.ink : C.shade));
  ["EVERY NOTE A", "LITTLE DIFFERENT,", "AS A PLAYER'S"].forEach((l, j) => text(l, LX, 860 + j * 44, 3, C.sepia));
  const [name, lines] = INSTR[k];
  const sc = tw(name, 5) > 380 ? 4 : 5;
  text(typed(name, f, 0.4), RX, 120, sc, C.verm, { shadow: C.shade });
  lines.forEach((l, j) => text(typed(l, f - 6 - j * 5, 0.4), RX, 200 + j * 44, 3, C.ink));
  if (k === 4) {                                   // the chant's word: ALLELUIA on the pattern's first bar, AMEN on its second
    const w = ms < barAt(8) - 30 ? "ALLELUIA" : "AMEN";
    text(w, RX, 200 + lines.length * 44 + 16, 4, C.gold, { shadow: C.sepia });
  }
  const hit = strikes(i, k);                       // the track's beast, striking on its notes
  sprite("BEAST_" + BEASTS[k] + (hit ? "_HIT" : ""), RX + 40, 620 - (hit ? 8 : 0), 14);
  fill(RX, 860, 380, 6, C.verd);                   // (its vine)
}
function abbey(i, ms) {
  const f = i - bf(barAt(9) - 30);
  text("THE ABBEY", LX, 90, 4, C.azur, { shadow: C.shade });
  text("EIGHT ROOMS", LX, 150, 3, C.sepia);
  text("OF EFFECTS", LX, 190, 3, C.sepia);
  ROOMS.forEach((r, j) => text((j === 1 ? "> " : "  ") + r, LX, 270 + j * 50, 3, j === 1 ? C.verm : C.ink));
  text(typed("CRYPT", f, 0.4), RX, 120, 5, C.verm, { shadow: C.shade });
  ["THE ECHO:", "A BOUNCE", "A REPEAT"].forEach((l, j) => text(typed(l, f - 6 - j * 5, 0.4), RX, 200 + j * 44, 3, C.ink));
  ["THE SHAWM'S", "SEND TURNED UP", "ON KNOB 4"].forEach((l, j) => text(typed(l, f - 40 - j * 5, 0.4), RX, 420 + j * 44, 3, C.sepia));
  const hit = strikes(i, 3);
  sprite("BEAST_BLEM" + (hit ? "_HIT" : ""), RX + 40, 620 - (hit ? 8 : 0), 14);
  fill(RX, 860, 380, 6, C.verd);
}
function endCard(i) {
  const f = i - bf(barAt(12));
  border();
  const big = (s, y, sc, c) => text(s, (W - tw(s, sc)) / 2, y, sc, c, { shadow: C.shade });
  big("MEDIEVAL", 80, 12, C.ink);
  big("MONSTERS", 196, 12, C.ink);
  big("SOUNDS", 312, 16, C.verm);
  const l1 = "A MEDIEVAL BESTIARY GROOVEBOX FOR THE M-VAVE FM-1";
  text(typed(l1, f - 8, 0.4), (W - tw(l1, 3)) / 2, 470, 3, C.ink);
  fill(300, 700, W - 600, 8, C.verd);              // the vine, the six beasts on it striking with their tracks
  BEASTS.forEach((b, k) => {
    const hit = strikes(i, k), x = 360 + k * 210;
    sprite("BEAST_" + b + (hit ? "_HIT" : ""), x, 700 - 16 * 6 - (hit ? 6 : 0), 6);
  });
  const u0 = "INSTALL IT FROM THE FM-1 FIRMWARE HUB", url = "thefirmwarehub.com/firmware/medievalmonsterssounds/";
  text(typed(u0, f - 50, 0.4), (W - tw(u0, 3)) / 2, 790, 3, C.sepia);
  text(typed(url, f - 70, 0.4), (W - tw(url, 4, true)) / 2, 850, 4, C.azur, { prop: true });
  if (f > 130) text("FREE AND OPEN SOURCE", (W - tw("FREE AND OPEN SOURCE", 3)) / 2, 960, 3, C.sepia);
}

function frame(i) {
  fill(0, 0, W, H, C.page);
  const ms = i * 20;
  if (ms >= barAt(12) - 10) return endCard(i);
  border();
  screenFrame();
  screen(fbAt[i]);
  if (ms < barAt(3) - 40) hook(i);
  else if (ms < barAt(9) - 30) band(i, ms);
  else abbey(i, ms);
}

// ---------------------------------------------------------------- encode
const mp4 = path.join(OUT, "mm-sounds-film.mp4");
const ff = spawn("ffmpeg", ["-hide_banner", "-loglevel", "error", "-y",
  "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", `${W}x${H}`, "-r", String(FPS), "-i", "-", "-i", wavPath,
  "-c:v", "libx264", "-preset", "slow", "-crf", "12", "-tune", "animation", "-pix_fmt", "yuv420p",
  "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709",
  "-c:a", "aac", "-b:a", "320k", "-ar", "44100", "-movflags", "+faststart", "-shortest", mp4], { stdio: ["pipe", "inherit", "inherit"] });
for (let i = 0; i < NF; i++) {
  frame(i);
  if (!ff.stdin.write(buf)) await new Promise((r) => ff.stdin.once("drain", r));
}
ff.stdin.end();
await new Promise((r, j) => ff.on("close", (c) => (c ? j(new Error("ffmpeg " + c)) : r())));
const cuts = [3, 4, 5, 6, 7, 8, 9, 12].map((b) => (barAt(b) / 1000).toFixed(3));
console.log(`${path.relative(ROOT, mp4)}: ${SECS} s, ${W}x${H}, ${FPS} fps; bar lines (cuts) at ${cuts.join(", ")} s`);
