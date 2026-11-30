// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.
// The manager opens as a page is illuminated in a scriptorium: a leaf on the desk is ruled, the initial's frame is
// traced in gold and filled with azurite, a vermilion M goes in, the pen writes MEDIEVAL MONSTERS SOUNDS and the
// incipit, a vine grows along the foot and the beasts come onto it one by one. Then the title, PRESS SPACE. All drawn
// with the firmware's own pixel fonts and beasts (js/px.js). Any key or a click skips it; it plays once a session
// (sessionStorage) and not at all with ?sim (the tests); with reduced motion it shows the finished page at once.
//   await runBoot({ $, sim })
let PXART, drawText, drawSprite;             // js/px.js, loaded in runBoot (it defines elements: not in Node)

const W = 160, H = 100;                       // the scene, in art pixels
const C = {
  desk: "#4A3324", grain: "#3B281C", shade: "#1E140E", leaf: "#E9DFC4", edge: "#CDBE98", rule: "#D6C8A4",
  ink: "#2B1D14", verm: "#C8402A", azure: "#2F4FA2", azure2: "#7E9BD6", gold: "#E2BE4E", ochre: "#C99A3A",
  vine: "#3E8A5E", leafg: "#8DA845", quill: "#F7F3E6",
};
const BEASTS = ["BEAST_MONK", "BEAST_HARE", "BEAST_WYRM", "BEAST_SNAIL", "BEAST_CYNO", "BEAST_BLEM"];
const WORDS = [                                 // [text, x, y, colour, start ms]
  ["EDIEVAL", 46, 17, C.ink, 1400], ["MONSTERS", 46, 27, C.ink, 1760], ["SOUNDS", 46, 37, C.verm, 2170],
];
const LINES = [["INCIPIT LIBER MONSTRORUM", 18, 51, C.ink, 2480], ["THE MANAGER", 18, 59, C.verm, 3080]];
const CH_MS = 50, SMALL_MS = 25, VINE0 = 3350, VINE_MS = 520, BEAST0 = 3480, BEAST_GAP = 150, DROP = 220, END = 5100;
const LEAF = { x: 8, y: 6, w: 144, h: 88 }, CAP = { x: 16, y: 14, s: 27 }, VINE_Y = 85;

const wait = (ms) => new Promise((r) => setTimeout(r, ms));
const clamp01 = (v) => Math.max(0, Math.min(1, v));

/* text at scale k (the initial) */
function drawBig(ctx, x, y, s, col, font, k) {
  const off = document.createElement("canvas");
  off.width = font.cw * s.length; off.height = 8;
  drawText(off.getContext("2d"), 0, 0, s, col, font);
  ctx.imageSmoothingEnabled = false;
  ctx.drawImage(off, x, y, off.width * k, off.height * k);
}

/* a wooden desk, its grain fixed */
function desk(ctx) {
  ctx.fillStyle = C.desk; ctx.fillRect(0, 0, W, H);
  ctx.fillStyle = C.grain;
  let r = 7;
  for (let y = 1; y < H; y += 3) {
    r = (r * 73 + 41) % 101;
    for (let x = (r % 9) - 4; x < W; x += 12 + (r % 7)) ctx.fillRect(x, y, 5 + (r % 6), 1);
  }
}

/* the page at time t (ms); t >= END is the finished page */
function frame(ctx, t) {
  desk(ctx);
  const { x: lx, y: ly, w: lw, h: lh } = LEAF;
  ctx.fillStyle = C.shade; ctx.fillRect(lx + 2, ly + 2, lw, lh);
  ctx.fillStyle = C.leaf; ctx.fillRect(lx, ly, lw, lh);
  ctx.fillStyle = C.edge;
  ctx.fillRect(lx, ly, lw, 1); ctx.fillRect(lx, ly + lh - 1, lw, 1); ctx.fillRect(lx, ly, 1, lh); ctx.fillRect(lx + lw - 1, ly, 1, lh);

  // the ruling, drawn left to right
  const rp = clamp01(t / 500);
  ctx.fillStyle = C.rule;
  for (let y = 24; y <= 78; y += 8) ctx.fillRect(14, y, Math.round((lw - 12) * rp), 1);
  ctx.fillRect(14, 12, 1, Math.round(72 * rp));

  // the initial: gold traced round, azurite filled top down, the M in vermilion
  const { x: cx, y: cy, s } = CAP;
  const per = 4 * (s - 1), tr = Math.round(per * clamp01((t - 500) / 400));
  ctx.fillStyle = C.gold;
  for (let i = 0; i < tr; i++) {
    const side = Math.floor(i / (s - 1)), k = i % (s - 1);
    const [px, py] = side === 0 ? [cx + k, cy] : side === 1 ? [cx + s - 1, cy + k] : side === 2 ? [cx + s - 1 - k, cy + s - 1] : [cx, cy + s - 1 - k];
    ctx.fillRect(px, py, 1, 1);
    ctx.fillRect(px + (side === 1 ? -1 : side === 3 ? 1 : 0), py + (side === 0 ? 1 : side === 2 ? -1 : 0), 1, 1);
  }
  const fill = Math.round((s - 4) * clamp01((t - 900) / 300));
  ctx.fillStyle = C.azure; ctx.fillRect(cx + 2, cy + 2, s - 4, fill);
  if (fill === s - 4) {                          // little white dots on the azurite, as a diapered ground
    ctx.fillStyle = C.azure2;
    for (let y = cy + 4; y < cy + s - 3; y += 4) for (let x = cx + 4 + ((y >> 2) & 1) * 2; x < cx + s - 3; x += 4) ctx.fillRect(x, y, 1, 1);
  }
  if (t >= 1200) {
    const rows = Math.min(7, Math.floor((t - 1200) / 28) + 1);
    ctx.save(); ctx.beginPath(); ctx.rect(cx, cy + 7, s, rows * 2 + 1); ctx.clip();
    drawBig(ctx, cx + 7, cy + 7, "M", C.gold, PXART.big, 2);          // (the glyph is 7 x 7: 14 x 14, centred)
    drawBig(ctx, cx + 6, cy + 6, "M", C.verm, PXART.big, 2);
    ctx.restore();
  }

  // the pen writes; the quill sits after the last letter written
  let pen = null;
  const write = ([str, x, y, col, t0], ms, font) => {
    const n = Math.max(0, Math.min(str.length, Math.floor((t - t0) / ms)));
    if (n) drawText(ctx, x, y, str.slice(0, n), col, font);
    if (t >= t0 && n < str.length) pen = [x + n * font.cw, y];
  };
  for (const w of WORDS) write(w, CH_MS, PXART.big);
  for (const l of LINES) write(l, SMALL_MS, PXART.small);
  if (pen && t < END) {
    const [qx, qy] = pen;
    ctx.fillStyle = C.ink; ctx.fillRect(qx, qy + 6, 1, 1);
    ctx.fillStyle = C.quill;
    for (let i = 1; i < 7; i++) ctx.fillRect(qx + i, qy + 6 - i, 1, 1);
    ctx.fillRect(qx + 4, qy + 1, 2, 1); ctx.fillRect(qx + 5, qy + 2, 2, 1);
  }

  // the vine grows along the foot; a leaf every seven pixels, alternating
  const vl = Math.round(136 * clamp01((t - VINE0) / VINE_MS));
  for (let x = 0; x < vl; x++) {
    const wy = VINE_Y + Math.round(Math.sin((x / 136) * Math.PI * 4));
    ctx.fillStyle = C.vine; ctx.fillRect(12 + x, wy, 1, 1);
    if (x % 7 === 3) { ctx.fillStyle = C.leafg; ctx.fillRect(12 + x, wy + ((x / 7) & 1 ? 1 : -1), 2, 1); }
  }

  // the beasts drop onto it one by one, in a row
  let bx = 11;
  BEASTS.forEach((name, i) => {
    const rows = PXART.spr[name], bw = rows[0].length, bh = rows.length;
    const p = clamp01((t - BEAST0 - i * BEAST_GAP) / DROP);
    if (p > 0) {
      const lift = Math.round((1 - p) * (1 - p) * 14);
      drawSprite(ctx, bx, VINE_Y - bh - lift, name);
    }
    bx += bw + 2;
  });
}

export async function runBoot({ $, sim = false }) {
  let seen = false;
  try { seen = sessionStorage.getItem("mm-booted") === "1"; } catch (_) { /* (no storage: play it) */ }
  if (seen || sim) return;
  ({ PXART, drawText, drawSprite } = await import("../js/px.js"));
  try { sessionStorage.setItem("mm-booted", "1"); } catch (_) { /* (none) */ }
  const still = window.matchMedia && window.matchMedia("(prefers-reduced-motion: reduce)").matches;
  const boot = $("boot"), title = $("title"), cv = $("boot-page");
  let skip = false;
  const go = () => { skip = true; };
  const keys = (e) => { if (!e.metaKey && !e.ctrlKey) { e.preventDefault(); go(); } };
  document.addEventListener("keydown", keys, true);
  boot.addEventListener("click", go);
  boot.hidden = false;

  cv.width = W; cv.height = H;
  const fit = () => {
    const k = Math.max(1, Math.floor(Math.min((boot.clientWidth - 16) / W, (boot.clientHeight - 16) / H)));
    cv.style.width = W * k + "px"; cv.style.height = H * k + "px";
  };
  fit();
  addEventListener("resize", fit);
  const ctx = cv.getContext("2d");
  if (still) {
    frame(ctx, END);
    for (let i = 0; i < 15 && !skip; i++) await wait(100);
  } else {
    const t0 = performance.now();
    await new Promise((done) => {
      const tick = () => {
        const t = performance.now() - t0;
        frame(ctx, skip ? END : t);
        if (skip || t >= END) done(); else requestAnimationFrame(tick);
      };
      requestAnimationFrame(tick);
    });
    if (!skip) await wait(300);
  }
  removeEventListener("resize", fit);
  boot.hidden = true;
  title.hidden = false;
  const tgo = $("title-go");
  tgo.addEventListener("click", go);
  title.addEventListener("click", go);
  skip = false;
  tgo.focus();
  for (let t = 0; t < (still ? 20 : 60) && !skip; t++) await wait(100);   // (six seconds, or a key)
  title.hidden = true;
  document.removeEventListener("keydown", keys, true);
}
