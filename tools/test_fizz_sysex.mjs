// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.
// The web manager's own frames (site/manager/mmsysex.js, mmsound.js: the library the page ships) as the unit reads them
// (core/tests/test_sysex --feed): a preset's pan and sends kept LOAD or not, every value of a sound the same on both
// sides, the optional tags byte (a mask or the names; 0 or none: the unit's classifier), the library's 256 places, a
// frame's bytes, LIST, DUMP and a dump stored back.
//
//   node tools/test_fizz_sysex.mjs TEST_SYSEX
import { readFileSync, writeFileSync, mkdtempSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { execFileSync } from "node:child_process";
import { storeSound, parseReply, tagMask, TAGS, labelsRequest, parseLabels, LABELS_N, listRequest, parseList, dumpRequest,
  parseDump, restoreFrame, CMD } from "../site/manager/mmsysex.js";
import { ID, NP, blobOf, valuesOf, defaults, info, storeFrameOf, setValue, driveOf, soundFromPreset, soundFromDump } from "../site/manager/mmsound.js";
import * as X from "./fizz_sysex.mjs";                    // (the same library, as a tool imports it)

const [exe] = process.argv.slice(2);
if (!exe) { console.error("usage: node test_fizz_sysex.mjs TEST_SYSEX"); process.exit(2); }
const tmp = mkdtempSync(join(tmpdir(), "fizz-sx5x-"));
let fails = 0, checks = 0;
const check = (ok, msg) => { checks++; if (!ok) { fails++; console.log(`  FAIL ${msg}`); } };
// INIT as the manager packs it ('S' 2, 128 bytes)
const blob = blobOf(defaults());
const feed = (frame) => {
  const syx = join(tmp, "one.syx");
  writeFileSync(syx, frame);
  const out = execFileSync(exe, ["--feed", syx], { encoding: "utf8" });
  const r = out.match(/^reply(.*)$/m);
  return { reply: r && parseReply(Uint8Array.from(r[1].trim().split(/\s+/).map((h) => parseInt(h, 16)))),
           mix: ((out.match(/^mix (.*)$/m) || [])[1] || "").split(" ").map(Number),
           tags: Number((out.match(/^tags (.*)$/m) || [])[1]),
           values: ((out.match(/^values (.*)$/m) || [])[1] || "").trim().split(/\s+/).map(Number) };
};

{   // the bytes
  const f = storeSound({ name: "MIX", blob, pan: -20, chorus: 11, delay: 22, reverb: 33, tags: ["PAD", "fx"] });
  check(f.length === 178 && f[5] === CMD.STORE6, `with tags: 178 bytes (${f.length})`);
  check(f[6 + 17] === 44 && f[6 + 18] === 11 && f[6 + 19] === 22 && f[6 + 20] === 33 && f[6 + 21] === 0x0f,
        "pan + 64, chorus, delay, reverb, mixmask 0F (no LOAD)");
  check(f[6 + 169] === ((1 << 3) | (1 << 6)), `the tags byte after the patch: PAD | FX (${f[6 + 169]})`);
  check(storeSound({ name: "NONE", blob }).length === 177, "no tags: 177 bytes");
  check(tagMask(["BASS", "drums", "?"]) === 0x21 && tagMask(0x1ff) === 0x7f && TAGS.length === 7, "tagMask");
  let threw = false;
  try { storeSound({ blob, pool: true, slot: 200 }); } catch (_) { threw = true; }
  check(threw && storeSound({ blob, slot: 200 }).length === 177, "LIBRARY slots to 256, POOL to 128");
}
{   // as the unit reads them
  let r = feed(storeSound({ name: "MIX", blob, pan: -20, chorus: 11, delay: 22, reverb: 33, tags: ["PAD", "FX"] }));
  check(r.reply && r.reply.status === 0 && r.mix.join() === "-20,11,22,33" && r.tags === 72,
        `stored: its mix ${r.mix}, its tags ${r.tags} (PAD | FX = 72)`);
  r = feed(storeSound({ name: "PART", blob, reverb: 50 }));
  check(r.reply && r.reply.status === 0 && r.mix.join() === "0,0,0,50", `only the reverb given: ${r.mix}`);
  r = feed(storeSound({ name: "LOADED", blob, track: 2, pan: 10, chorus: 1, delay: 2, reverb: 3, tags: 1 }));
  check(r.reply && r.reply.status === 0 && r.mix.join() === "10,1,2,3" && r.tags === 1, `LOAD too: ${r.mix}, tags ${r.tags}`);
  r = feed(storeSound({ name: "ZERO TAGS", blob, tags: 0 }));
  check(r.reply && r.reply.status === 0 && r.tags > 0, `tags 0: the unit's classifier (${r.tags})`);
  r = feed(storeSound({ name: "POOLED", blob, pool: true, pan: 5, reverb: 9, tags: ["LEAD"] }));
  check(r.reply && r.reply.status === 0 && r.reply.pool && r.mix.join() === "5,0,0,9" && r.tags === 16,
        `POOL: its preset's mix ${r.mix} and tags ${r.tags} (P1.5w: a reference to a new MY preset)`);
}
{   // every value: the page's sound and the unit's the same, at the ends of each range and at 60 random patches
  let seed = 12345;
  const rnd = (n) => { seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0; return (seed >>> 8) % n; };
  const ranges = Array.from({ length: NP }, (_, i) => info(i));
  const sounds = [ranges.map((v) => v.min), ranges.map((v) => v.max),
                  ...Array.from({ length: 60 }, () => ranges.map((v) => v.min + rnd(v.max - v.min + 1)))];
  const syx = join(tmp, "values.syx");
  writeFileSync(syx, Uint8Array.from(sounds.flatMap((v) => Array.from(storeFrameOf({ name: "VALUES", blob: blobOf(v), values: v }, { tags: 1 })))));
  const out = execFileSync(exe, ["--feed", syx], { encoding: "utf8" });
  const got = [...out.matchAll(/^values (.*)$/gm)].map((m) => m[1].trim().split(/\s+/).map(Number));
  check(got.length === sounds.length && sounds.every((v, k) => v.join() === (got[k] || []).join()),
        `the values as the page packs them, as the unit unpacks them (${got.length} of ${sounds.length} sounds)`);
  check(sounds.every((v) => valuesOf(blobOf(v)).join() === v.join()), "the page: packed and read back");
  // what the unit must refuse: a later version, a value out of its range, the older 96-byte STORE
  const later = blob.slice(); later[1] = 3;
  const wrong = blob.slice(); wrong[2 + ID.W1] = 99;
  for (const [what, b] of [["a later version", later], ["a value out of its range", wrong]]) {
    const r = feed(storeSound({ name: "BAD", blob: b }));
    check(r.reply && r.reply.statusName === "BAD PATCH", `${what}: refused (${r.reply && r.reply.statusName})`);
  }
  const f = Array.from(storeSound({ name: "SHORT", blob }));
  const body = [0x10, ...f.slice(6, 6 + 22 + 110)];
  const sum = (0x80 - (body.reduce((a, x) => a + x, 0) & 0x7f)) & 0x7f;
  const r = feed(Uint8Array.from([...f.slice(0, 5), ...body, sum, 0xf7]));
  check(r.reply && r.reply.kind === "store" && r.reply.statusName === "BAD PATCH",
        `a 96-byte sound in a STORE: refused (${r.reply && r.reply.statusName})`);
}
{   // DRIVE: the frame's own byte wins over the blob's on the unit, so it must be the value the page shows
  const v = defaults();
  v[ID.DRIVE] = 70;
  const file = soundFromPreset({ name: "FILE", blob: blobOf(v) });      // (a .mmsnd has no drive of its own)
  let r = feed(storeFrameOf(file));
  check(r.values[ID.DRIVE] === 70, `a file's DRIVE 70, stored: ${r.values[ID.DRIVE]}`);
  setValue(file, ID.DRIVE, 90);
  r = feed(storeFrameOf(file));
  check(r.values[ID.DRIVE] === 90, `turned to 90 on the page, stored: ${r.values[ID.DRIVE]}`);
  const dump = soundFromDump({ name: "DUMP", blob: blobOf(v), drive: 70 });
  setValue(dump, ID.DRIVE, 0);
  r = feed(storeFrameOf(dump));
  check(r.values[ID.DRIVE] === 0, `the unit's 70 turned to 0 on the page, stored: ${r.values[ID.DRIVE]}`);
  // CABINET's import (mmcabinet.js send): the file's blob as it came
  r = feed(storeSound({ name: "IMPORT", blob: blobOf(v), drive: driveOf(soundFromPreset({ name: "IMPORT", blob: blobOf(v) })) }));
  check(r.values[ID.DRIVE] === 70, `CABINET's import, DRIVE 70: ${r.values[ID.DRIVE]}`);
}
{   // P1.6l: LABELS through the unit (--session: awake, the step view): the step view's labels, parsed
  const req = labelsRequest({ subscribe: true });
  check(req.length === 9 && req[5] === 0x20 && req[6] === 1, `labelsRequest: 9 bytes, 20 01 (${Array.from(req)})`);
  writeFileSync(join(tmp, "labels.syx"), req);
  const out = execFileSync(exe, ["--session", join(tmp, "labels.syx")], { encoding: "utf8" });
  const line = (out.match(/^reply(.*)$/m) || [])[1] || "";
  const l = parseLabels(Uint8Array.from(line.trim().split(/\s+/).map((h) => parseInt(h, 16))));
  check(l && l.list.length === LABELS_N && l.white[0] === "STEP 1" && l.black[1] === "VEL" && l.knobs.SELECT === "PAGE" &&
        l.buttons.PLAY === "PLAY" && l.knobs.MASTER === "VOLUME" && l.list.every((x) => x.length <= 10),
        `parseLabels: 49, W1 ${l && l.white[0]}, B2 ${l && l.black[1]}, SELECT ${l && l.knobs.SELECT}`);
  check(parseReply(Uint8Array.from(line.trim().split(/\s+/).map((h) => parseInt(h, 16)))).kind === "labels", "parseReply: labels");
}
{   // P1.6m: two presets stored, LIST, DUMP each, then stored back into a fresh unit: the same
  const v6 = defaults();
  v6[ID.FREQ] = 777, v6[ID.CHIP] = 1, v6[ID.SAY] = 321;
  const b6 = blobOf(v6);
  const a1 = storeSound({ name: "EXPORT ONE", blob, slot: 3, pan: -7, chorus: 5, delay: 6, reverb: 7, tags: ["PAD"] });
  const a2 = storeSound({ name: "EXPORT SIX", blob: b6, slot: 9, drive: 40, reverb: 99, tags: ["LEAD", "FX"] });
  const syx = (frames) => { const p = join(tmp, "s.syx"); writeFileSync(p, Uint8Array.from(frames.flatMap((f) => Array.from(f)))); return p; };
  const replies = (frames) => execFileSync(exe, ["--session", syx(frames)], { encoding: "utf8" }).split("\n")
    .filter((l) => l.startsWith("reply")).map((l) => Uint8Array.from(l.slice(5).trim().split(/\s+/).map((h) => parseInt(h, 16))));
  const r = replies([a1, a2, listRequest(), dumpRequest({ source: "mine", slot: 3 }), dumpRequest({ source: "mine", slot: 9 }),
                     dumpRequest({ source: "factory", slot: 1 }), dumpRequest({ source: "mine", slot: 0 })]);
  const list = r.map((x) => parseList(x)).filter(Boolean);
  const dumps = r.map((x) => parseDump(x)).filter(Boolean);
  check(list.length === 1 && list[0].last && list[0].total === 2 && list[0].entries.map((e) => `${e.slot} ${e.name}`).join() ===
        "3 EXPORT ONE,9 EXPORT SIX" && list[0].entries[0].imported, `LIST: ${JSON.stringify(list[0] && list[0].entries)}`);
  check(dumps.length === 5 && dumps[0].name === "EXPORT ONE" && dumps[0].blob.join() === blob.join() && dumps[0].pan === -7 && dumps[0].reverb === 7 &&
        dumps[0].tags === 8 && dumps[1].drive === 40 && valuesOf(dumps[1].blob).join() === v6.map((x, i) => (i === ID.DRIVE ? 40 : x)).join() && dumps[1].tags === 80 &&
        dumps[2].slot === 0 && dumps[3].name === "EXPORT ONE" && dumps[4].name === "EXPORT SIX",
        `DUMP: the two, the factory's (slot 0: a new one), all (${dumps.map((d) => d.name).join(", ")})`);
  const back = replies([restoreFrame(dumps[0].frame), restoreFrame(dumps[1].frame), dumpRequest({ source: "mine", slot: 3 }),
                        dumpRequest({ source: "mine", slot: 9 }), restoreFrame(dumps[0].frame).slice(0, 0)]);
  const again = back.map((x) => parseDump(x)).filter(Boolean);
  const same = (x, y) => x && y && x.name === y.name && x.pan === y.pan && x.chorus === y.chorus && x.delay === y.delay &&
    x.reverb === y.reverb && x.tags === y.tags && x.drive === y.drive && x.blob.join() === y.blob.join();
  check(back.filter((x) => parseReply(x) && parseReply(x).kind === "store" && parseReply(x).status === 0).length === 2 &&
        again.length === 2 && same(again[0], dumps[0]) && same(again[1], dumps[1]),
        "restoreFrame: stored back into a fresh unit, its dumps the same as the first ones");
}
{   // docs/SYSEX.md: its examples and its table of values are the library's own, and what it says of STORE (10) holds
  const doc = readFileSync(new URL("../docs/SYSEX.md", import.meta.url), "utf8");
  const hex = (f) => Array.from(f, (x) => x.toString(16).toUpperCase().padStart(2, "0")).join(" ");
  check(doc.includes(`Request: \`${hex(X.identity())}\``), `the identity request: ${hex(X.identity())}`);
  const pk = X.usbPackets(X.identity()).map((p) => "0x" + p.toString(16).toUpperCase().padStart(8, "0")).join("   ");
  check(doc.includes(pk), `its USB-MIDI packets: ${pk}`);
  const at = [];                                         // each value's first byte in the 128
  for (let i = 0, o = 2; i < NP; i++) { at.push(o); o += info(i).max - info(i).min > 255 ? 2 : 1; }
  const rows = [...doc.matchAll(/^\| (\d+) \| (\d+)(?:, (\d+))? \| ([^|]+) \| (-?\d+)\.\.(-?\d+) \((-?\d+)\) \|/gm)];
  const wrong = rows.filter(([, id, o, o2, name, min, max, def]) => {
    const v = info(+id), two = v.max - v.min > 255;
    return +o !== at[id] || (o2 !== undefined) !== two || +min !== v.min || +max !== v.max || +def !== v.def ||
      !(name.endsWith(v.name.replace(/^F /, "")) || (v.name === "HR" && name.includes("(HR)")));
  });
  const listed = new Set(rows.map((r) => +r[1]));
  for (let i = 61; i < 69; i++) if (listed.has(i)) listed.add(i + 8), listed.add(i + 16);               // (LFO 2, 3 as LFO 1)
  for (let i = 85; i < 88; i++) if (listed.has(i)) for (let k = 1; k < 8; k++) listed.add(i + 3 * k);   // (the slots)
  check(!wrong.length && listed.size === NP, `the table: ${listed.size} of ${NP} values, wrong: ${wrong.map((r) => r[1] + " " + r[4]).join(", ") || "none"}`);
  const s96 = Uint8Array.from(blob).slice(0, 96), body = [0, 0, 0, ...Array(12).fill(65), 0, 0, 64, 0, 0, 0, 0, ...X.pack7(s96)];
  const sum = [CMD.STORE, ...body].reduce((a, b) => a + b, 0);
  const old = feed(Uint8Array.from([0xf0, 0x7d, 0x4d, 0x4d, 1, CMD.STORE, ...body, (0x80 - (sum & 0x7f)) & 0x7f, 0xf7]));
  check(old.reply && old.reply.kind === "store" && old.reply.statusName === "BAD PATCH", `STORE (10), 96 bytes: ${JSON.stringify(old.reply)}`);
  const values = X.defaults();                           // the program at the end
  values[X.ID.CHIP] = 3, values[X.ID.DRIVE] = 30;
  const r = feed(X.storeSound({ name: "MY HURDY", blob: X.blobOf(values), drive: values[X.ID.DRIVE], pan: -10, reverb: 40, tags: ["PAD"] }));
  check(r.reply && r.reply.status === 0 && r.values.slice(0, NP).join() === values.join() && r.mix.join() === "-10,0,0,40" && r.tags === 8,
        "its program: the sound stored as written");
}
console.log(`test_fizz_sysex: ${checks} checks, ${fails} failed`);
process.exit(fails ? 1 : 0);
