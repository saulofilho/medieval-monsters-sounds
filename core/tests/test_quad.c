/* SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
 * distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/. */
/* The voice's own checks (core/voice/quad/quad_voice.c: the SID, its driver), the engine's internals included. The
 * medieval instruments and the words have theirs in test_mm.c.
 *
 *   t_bench     the unit's timing bench: the same sum each time, sounding
 *   t_blob      2000 random patches through the blob and back; every value at its min, max and default; version 1; a
 *               wrong mark, version, size or value refused; a MIDI sound's round trip
 *   t_env       the envelopes against the chip's published times (attack 2 ms .. 8 s, decay and release 6 ms .. 24 s),
 *               the sustain's level, ENV 2's LINK, HR on a sounding voice
 *   t_end       a sustained note holds, a release ends it, a kill ends it in a block, ramped; struck again it sounds
 *   t_tune      every tonal wave in tune over the keyboard; COARSE, FINE, the pitch bend
 *   t_glide     PORT OFF / ON, SLOPE TIME (whatever the interval) and RATE (a time an octave), up and down, legato
 *   t_filter    LP, HP, BP and OFF on low and high notes; the cutoff's sweep; F ENV's DEPTH; KEYTRK
 *   t_amp       LEVEL in proportion, VEL's reach, BITS and SRR
 *   t_render    a 6-note chord 1.4 s on every preset: no int32 wrap, a bounded peak, not silent, no DC, every voice ended
 *               after the release; 300 random patches, notes 0..127: no wrap, every voice ended
 *   t_mods      every source moves the sound, DEPTH 0 does not; every destination; an ARP's semitones; the LFO's rate
 *               at the tempo; two runs the same samples
 * Built (tools/Makefile) with -fsanitize=signed-integer-overflow -fno-sanitize-recover=all: an int32 wrap aborts.
 *
 *     test_quad       (VERBOSE=1 prints the figures) */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "quad_voice.c"                 /* (the engine and its internals) */

static int fails, checks;
#define CHECK(c, ...)                                     \
    do {                                                  \
        checks++;                                         \
        if (!(c)) {                                       \
            fails++;                                      \
            printf("  FAIL %s:%d: ", __FILE__, __LINE__); \
            printf(__VA_ARGS__);                          \
            printf("\n");                                 \
        }                                                 \
    } while (0)
#define INFO(...) do { if (getenv("VERBOSE")) printf(__VA_ARGS__); } while (0)

static uint32_t rs = 12345u;
static uint32_t rn(void)
{
    rs = rs * 1664525u + 1013904223u;
    return rs >> 8;
}

#define NV 6
static qd_quad_owner_t own;
static qd_quad_voice_t vv[NV];
static int16_t pt[QD_QUAD_NP];
static int32_t A_[SR * 2], B_[SR * 2];

/* a plain patch: one sawtooth, no filter, the envelope open at once, velocity without reach */
static void plain(void)
{
    qd_quad_preset_patch(0, pt);
    pt[QD_QP_W1] = QD_SW_SAW, pt[QD_QP_W2] = pt[QD_QP_W3] = QD_SW_OFF;
    pt[QD_QP_FTYPE] = QD_QF_OFF;
    pt[QD_QP_EATK] = 0, pt[QD_QP_EDEC] = 0, pt[QD_QP_ESUS] = 15, pt[QD_QP_EREL] = 0;
    pt[QD_QP_VEL] = 0;
}
static void reset(void)
{
    int i;
    qd_quad_owner_init(&own);
    own.quad_patch = pt;
    for (i = 0; i < NV; i++)
        qd_quad_voice_init(&vv[i], (uint32_t)i);
}
static void on(int i, int note, int vel) { qd_quad_voice_start(&vv[i], pt, &own, note, vel); }
/* a block of every voice; the number still active */
static int tick(int32_t *out)
{
    int i, n = 0;
    memset(out, 0, BLK * sizeof *out);
    qd_quad_owner_block(&own);
    for (i = 0; i < NV; i++) {
        qd_quad_voice_render(&vv[i], out);
        n += vv[i].active;
    }
    return n;
}
static void rend(int note, int vel, int nblk, int32_t *out)   /* a fresh voice's first blocks */
{
    int b;
    reset();
    on(0, note, vel);
    for (b = 0; b < nblk; b++)
        tick(out + b * BLK);
}
static double rms(const int32_t *x, int a, int e)
{
    double s = 0.;
    int i;
    for (i = a; i < e; i++)
        s += (double)x[i] * x[i];
    return sqrt(s / (e - a));
}
static double mean(const int32_t *x, int a, int e)
{
    double s = 0.;
    int i;
    for (i = a; i < e; i++)
        s += x[i];
    return s / (e - a);
}
static double bright(const int32_t *x, int a, int e)    /* the steps' size against the signal's */
{
    double d = 0., s = 1e-9;
    int i;
    for (i = a + 1; i < e; i++)
        d += fabs((double)x[i] - x[i - 1]), s += fabs((double)x[i]);
    return d / s;
}
static double ms(double blocks) { return blocks * BLK * 1000. / SR; }
static double hz(double note) { return 440. * pow(2., (note - 69.) / 12.); }
static int same(int note)                               /* the patch as it is now against A_ (a quarter second) */
{
    rend(note, 100, SR / 4 / BLK, B_);
    return !memcmp(A_, B_, (size_t)(SR / 4 / BLK * BLK) * sizeof *A_);
}

static void t_bench(void)
{
    int k;
    for (k = 0; k < QD_QUAD_NPRESET; k += 11) {
        const int32_t s1 = qd_quad_bench(k, 48, 200), s2 = qd_quad_bench(k, 48, 200);
        CHECK(s1 == s2 && s1 != 0, "qd_quad_bench: %s 200 blocks, the same each time (%d, %d)", qd_quad_preset_name(k),
              (int)s1, (int)s2);
    }
}

/* ---------------------------------------------------------------- the blob */
static void rnd_patch(int16_t *p)
{
    int i;
    for (i = 0; i < QD_QUAD_NP; i++) {
        int16_t lo, hi;
        qd_quad_value_range(i, &lo, &hi, 0);
        p[i] = (int16_t)(lo + (int)(rn() % (uint32_t)(hi - lo + 1)));
    }
}
static void t_blob(void)
{
    int16_t p[QD_QUAD_NP], q[QD_QUAD_NP], def[QD_QUAD_NP];
    uint8_t b[QD_QUAD_BLOB], c[QD_QUAD_BLOB];
    int i, k, ok = 1, bytes = 2;
    for (i = 0; i < QD_QUAD_NP; i++) {
        int16_t lo, hi;
        CHECK(qd_quad_value_range(i, &lo, &hi, &def[i]) && lo < hi && def[i] >= lo && def[i] <= hi,
              "value %d (%s): a range, its default in it", i, qd_quad_value_name(i));
        bytes += hi - lo > 255 ? 2 : 1;
    }
    CHECK(bytes <= QD_QUAD_BLOB - 4, "every value fits under the blob's tag (%d bytes)", bytes);
    for (k = 0; k < 2000; k++) {
        rnd_patch(p);
        qd_quad_pack(p, b);
        ok &= qd_quad_unpack(b, sizeof b, q) && !memcmp(p, q, sizeof p);
        qd_quad_pack(q, c);
        ok &= !memcmp(b, c, sizeof b);
    }
    CHECK(ok, "2000 random patches through the blob and back, the same bytes again");
    for (k = 0; k < 3; k++)
        for (i = 0; i < QD_QUAD_NP; i++) {
            int16_t lo, hi;
            memcpy(p, def, sizeof p);
            qd_quad_value_range(i, &lo, &hi, 0);
            p[i] = k == 0 ? lo : k == 1 ? hi : def[i];
            qd_quad_pack(p, b);
            CHECK(qd_quad_unpack(b, sizeof b, q) && !memcmp(p, q, sizeof p), "%s at %d: kept", qd_quad_value_name(i), p[i]);
            p[i] = (int16_t)(k ? hi + 1 : lo - 1);      /* out of its range: packed at its end */
            qd_quad_pack(p, b);
            CHECK(qd_quad_unpack(b, sizeof b, q) && q[i] == (k ? hi : lo), "%s out of range: its end (%d)",
                  qd_quad_value_name(i), q[i]);
        }
    memcpy(p, def, sizeof p);
    p[QD_QP_FREQ] = 777, p[QD_QP_SAY] = 321, p[QD_QP_SMTH] = 99;
    qd_quad_pack(p, b);
    b[1] = 1;
    CHECK(qd_quad_unpack(b, sizeof b, q) && q[QD_QP_FREQ] == 777 && q[QD_QP_SAY] == 0 && q[QD_QP_SMTH] == QD_SAY_MTH0,
          "version 1: no SAY, the rest kept");
    for (k = 0; k < 4; k++) {                           /* refused, the defaults left */
        int n = sizeof b;
        qd_quad_pack(p, b);
        if (k == 0)
            b[0] = 'Q';
        else if (k == 1)
            b[1] = 9;
        else if (k == 2)
            n--;
        else
            b[2] = 200;                                 /* (OSC 1's WAVE) */
        CHECK(!qd_quad_unpack(b, n, q) && !memcmp(q, def, sizeof q), "a %s refused, INIT's values left",
              k == 0 ? "wrong mark" : k == 1 ? "later version" : k == 2 ? "short blob" : "value out of range");
    }
    qd_msnd_init(p);
    p[QD_MSND_ID[3]] = 101, p[QD_MSND_CC(3)] = 74 | QD_MSND_TOUCHED;
    qd_quad_pack(p, b);
    CHECK(qd_quad_unpack(b, sizeof b, q) && qd_msnd_is(q) && !memcmp(p, q, sizeof p), "a MIDI sound: back as it was");
}

/* ---------------------------------------------------------------- the envelopes */
static const double ATK_MS[16] = {2, 8, 16, 24, 38, 56, 68, 80, 100, 250, 500, 800, 1000, 3000, 5000, 8000};
static int until_env(int n, int level, int up, int max)   /* blocks until oscillator n's envelope reaches level */
{
    static int32_t x[BLK];
    int b;
    for (b = 0; b < max && (up ? vv[0].chip.v[n].env < level : vv[0].chip.v[n].env > level); b++)
        tick(x);
    return b;
}
static void t_env(void)
{
    int k;
    for (k = 0; k < 16; k++) {
        double a, r;
        plain();
        pt[QD_QP_EATK] = (int16_t)k, pt[QD_QP_EREL] = (int16_t)k;
        reset();
        on(0, 60, 100);
        a = ms(until_env(0, 255, 1, 20000));
        CHECK(fabs(a - ATK_MS[k]) < ATK_MS[k] * 0.06 + 1.5, "ATK %d: %.1f ms (the chip's %.0f)", k, a, ATK_MS[k]);
        qd_quad_voice_release(&vv[0]);
        r = ms(until_env(0, 0, 0, 60000));
        CHECK(fabs(r - 3. * ATK_MS[k]) < 3. * ATK_MS[k] * 0.06 + 1.5, "REL %d: %.1f ms (the chip's %.0f)", k, r,
              3. * ATK_MS[k]);
        INFO("    %2d: attack %.1f ms, release %.1f ms\n", k, a, r);
    }
    for (k = 0; k < 16; k++) {                          /* DEC to SUS's level: k in both nibbles */
        int32_t x[BLK];
        int b;
        plain();
        pt[QD_QP_EDEC] = 3, pt[QD_QP_ESUS] = (int16_t)k;
        reset();
        on(0, 60, 100);
        for (b = 0; b < 200; b++)
            tick(x);
        CHECK(vv[0].chip.v[0].env == k * 17, "SUS %d: held at %d (%d)", k, k * 17, vv[0].chip.v[0].env);
    }
    for (k = 0; k < 2; k++) {                           /* ENV 2: linked, ENV 1's; else its own */
        int a1, a2;
        plain();
        pt[QD_QP_W2] = QD_SW_SAW, pt[QD_QP_E2LINK] = (int16_t)k, pt[QD_QP_EATK] = 2, pt[QD_QP_E2A] = 9;
        reset(), on(0, 60, 100);
        a1 = until_env(0, 255, 1, 4000);
        reset(), on(0, 60, 100);
        a2 = until_env(1, 255, 1, 4000);
        CHECK(k ? a1 == a2 : a2 > a1 * 8, "ENV 2, LINK %s: %.0f and %.0f ms", k ? "ON" : "OFF", ms(a1), ms(a2));
    }
    {   /* HR: a struck, sounding voice's gate held off that many ms, then the attack */
        int32_t x[BLK];
        int b, off = 0;
        plain();
        pt[QD_QP_HR] = 30;
        reset(), on(0, 60, 100);
        for (b = 0; b < 100; b++)
            tick(x);
        on(0, 64, 100);
        do
            tick(x), off += !vv[0].gated;
        while (off < 1000 && !vv[0].gated);
        CHECK(fabs(ms(off) - 30.) < 2.5, "HR 30: the gate held off %.1f ms", ms(off));
        CHECK(until_env(0, 255, 1, 100) < 100, "HR: then the attack");
    }
}

/* ---------------------------------------------------------------- a note's end */
static void t_end(void)
{
    static int32_t x[BLK];
    int b, k, ok = 1;
    double r0, r1;
    plain();
    reset(), on(0, 60, 100);
    for (b = 0; b < SR / BLK; b++)
        tick(A_ + b * BLK);
    r0 = rms(A_, SR / 2, SR - BLK);
    for (b = 0; b < 9 * SR / BLK; b++)
        ok &= tick(x);
    for (b = 0; b < SR / BLK; b++)
        tick(A_ + b * BLK);
    r1 = rms(A_, SR / 2, SR - BLK);
    CHECK(ok && r1 > r0 * 0.98 && r1 < r0 * 1.02, "SUS 15, held 10 s: as loud (%.0f, %.0f)", r0, r1);
    qd_quad_voice_release(&vv[0]);
    for (b = 0; b < 100 && vv[0].active; b++)
        tick(x);
    CHECK(!vv[0].active && ms(b) < 12., "released, REL 0: ended in %.1f ms", ms(b));
    tick(x);
    for (ok = 1, k = 0; k < BLK; k++)
        ok &= x[k] == 0;
    CHECK(ok && qd_quad_voice_level(&vv[0]) == 0, "ended: silent, level 0");
    on(0, 60, 100);
    for (b = 0; b < 100; b++)
        tick(A_ + b * BLK);
    qd_quad_voice_kill(&vv[0]);
    tick(x);
    CHECK(!vv[0].active && abs(x[BLK - 1]) == 0, "killed: ended in a block, its last sample 0 (%d)", (int)x[BLK - 1]);
    for (r0 = 0., k = 1; k < BLK; k++)
        r0 = fmax(r0, abs(x[k] - x[k - 1]));
    for (r1 = 0., k = 1; k < 50 * BLK; k++)
        r1 = fmax(r1, abs(A_[50 * BLK + k] - A_[50 * BLK + k - 1]));
    CHECK(r0 <= r1 + 4., "killed: no step over the wave's own (%.0f, %.0f)", r0, r1);
    on(0, 60, 100);
    for (b = 0; b < 100; b++)
        tick(A_ + b * BLK);
    CHECK(rms(A_, 50 * BLK, 100 * BLK) > 500., "struck after a kill: sounds");
}

/* ---------------------------------------------------------------- the pitch: rising zero crossings, a second */
static double pitch(const int32_t *x, int a, int e)
{
    const double m = mean(x, a, e), th = rms(x, a, e) * 0.3;
    double first = -1., last = 0.;
    int i, n = 0, low = 0;
    for (i = a + 1; i < e; i++) {
        if (x[i] - m < -th)
            low = 1;
        if (low && x[i] - m >= 0. && x[i - 1] - m < 0.) {
            last = i - (x[i] - m) / (double)(x[i] - x[i - 1]);
            if (first < 0.)
                first = last;
            else
                n++;
            low = 0;
        }
    }
    return n ? n * (double)SR / (last - first) : 0.;
}
static double cents(double f, double want) { return f > 0. ? 1200. * log2(f / want) : 9999.; }
static double play_pitch(int note)
{
    rend(note, 100, SR / BLK, A_);
    return pitch(A_, SR / 5, SR / BLK * BLK);
}
static void t_tune(void)
{
    static const int W[4] = {QD_SW_TRI, QD_SW_SAW, QD_SW_PUL, QD_SW_TRI};
    int k, note;
    double f;
    for (k = 0; k < 3; k++)
        for (note = 33; note <= 93; note += 12) {
            plain();
            pt[QD_QP_W1] = (int16_t)W[k];
            f = play_pitch(note);
            CHECK(fabs(cents(f, hz(note))) < 6., "%s, note %d: %.2f Hz (%.1f cents)", L_WAVE[W[k]], note, f, cents(f, hz(note)));
        }
    plain();
    pt[QD_QP_W1] = QD_SW_TRI, pt[QD_QP_C1] = -7;
    CHECK(fabs(cents(f = play_pitch(69), hz(62))) < 6., "COARSE -7: %.2f Hz", f);
    pt[QD_QP_C1] = 0, pt[QD_QP_F1] = 64 + 32;
    CHECK(fabs(cents(f = play_pitch(69), hz(69.5))) < 6., "FINE +32: half a semitone (%.2f Hz)", f);
    pt[QD_QP_F1] = 64;
    {
        int b;
        reset(), on(0, 69, 100);
        own.pb = 8191;
        for (b = 0; b < SR / BLK; b++)
            tick(A_ + b * BLK);
        CHECK(fabs(cents(f = pitch(A_, SR / 5, SR / BLK * BLK), hz(71))) < 6., "the bend, full up: two semitones (%.2f Hz)", f);
    }
}

/* ---------------------------------------------------------------- the glide */
static int glide_blocks(int from, int to)
{
    int32_t x[BLK];
    int b, dir = to > from ? 1 : -1, ok = 1;
    reset(), on(0, to, 100);
    qd_quad_voice_glide(&vv[0], from * 16);
    for (b = 0; b < 20000 && vv[0].pitch_cur != vv[0].pitch16; b++) {
        const int32_t was = vv[0].pitch_cur;
        tick(x);
        ok &= (vv[0].pitch_cur - was) * dir >= (b == 0);   /* (at once; then a long TIME has blocks under 1/16 semitone) */
    }
    CHECK(ok && vv[0].pitch_cur == to * 16, "glide %d to %d: one way, arrived", from, to);
    return b;
}
static void t_glide(void)
{
    int a, b, c;
    plain();
    pt[QD_QP_PORT] = QD_PORT_OFF;
    CHECK(glide_blocks(48, 60) == 0, "PORT OFF: at the note at once");
    pt[QD_QP_PORT] = QD_PORT_ON, pt[QD_QP_PTIM] = 40, pt[QD_QP_PSLOPE] = 0;
    a = glide_blocks(36, 84), b = glide_blocks(84, 36), c = glide_blocks(24, 96);
    CHECK(a == b && abs(a - 201) < 60 && abs(a - c) < 60, "TIME 40: about 1 + 40^2 / 8 blocks, whatever the interval, "
          "either way (%d %d %d)", a, b, c);
    a = glide_blocks(60, 72);
    CHECK(abs(a - 201) < 60, "TIME 40, an octave: the same time (%d blocks)", a);
    pt[QD_QP_PTIM] = 80;
    a = glide_blocks(36, 84), b = glide_blocks(60, 72);
    CHECK(abs(a - 801) < 90, "TIME 80, four octaves: 1 + 80^2 / 8 = 801 blocks (%d)", a);
    CHECK(abs(b - 801) < 90, "TIME 80, an octave: 801 blocks too (%d)", b);
    pt[QD_QP_PSLOPE] = 1;
    a = glide_blocks(48, 60), b = glide_blocks(48, 72);
    CHECK(abs(b - 2 * a) <= 2, "RATE: two octaves take twice one (%d, %d)", a, b);
    pt[QD_QP_PSLOPE] = 0, pt[QD_QP_PTIM] = 40;
    {
        int32_t x[BLK];
        int k, env;
        reset(), on(0, 48, 60);
        for (k = 0; k < 200; k++)
            tick(x);
        env = vv[0].chip.v[0].env;
        qd_quad_voice_legato(&vv[0], 60, 100);
        tick(x);
        CHECK(vv[0].note == 60 && vv[0].pitch_cur > 48 * 16 && vv[0].pitch_cur < 60 * 16 && vv[0].chip.v[0].env == env,
              "legato: glides from the note before, no new attack (%d)", (int)vv[0].pitch_cur);
    }
}

/* ---------------------------------------------------------------- the filter */
static double flt(int type, int cut, int note)          /* a triangle's loudness through it, a quarter second in */
{
    pt[QD_QP_FTYPE] = (int16_t)type, pt[QD_QP_FREQ] = (int16_t)cut;
    rend(note, 100, SR / 2 / BLK, A_);
    return rms(A_, SR / 4, SR / 2 / BLK * BLK);
}
static void t_filter(void)
{
    static const int CUT[2][3] = {{900, 1200, 900}, {200, 300, 200}};   /* (LP, HP, BP: the 8580's curve is higher) */
    int m, c, up = 1;
    double lo0, hi0, lo, hi, was = 0.;
    for (m = 0; m < 2; m++) {                           /* the two chips */
        plain();
        pt[QD_QP_CHIP] = (int16_t)m, pt[QD_QP_W1] = QD_SW_TRI;
        lo0 = flt(QD_QF_OFF, 1024, 36), hi0 = flt(QD_QF_OFF, 1024, 108);
        lo = flt(QD_QF_LP, CUT[m][0], 36), hi = flt(QD_QF_LP, CUT[m][0], 108);
        CHECK(lo / lo0 > 4. * hi / hi0, "%s LP: the low note through, the high one down (%.3f, %.3f)", L_CHIP[m], lo / lo0, hi / hi0);
        lo = flt(QD_QF_HP, CUT[m][1], 36), hi = flt(QD_QF_HP, CUT[m][1], 108);
        CHECK(hi / hi0 > 4. * lo / lo0, "%s HP: the high note through, the low one down (%.3f, %.3f)", L_CHIP[m], lo / lo0, hi / hi0);
        {
            const double l = flt(QD_QF_BP, CUT[m][2], 24), h = flt(QD_QF_BP, CUT[m][2], 120);
            double mid = 0.;
            for (c = 48; c <= 108; c += 12)
                mid = fmax(mid, flt(QD_QF_BP, CUT[m][2], c));
            CHECK(mid > 2. * l && mid > 2. * h, "%s BP: a note between louder than the ends (%.0f %.0f %.0f)", L_CHIP[m], l, mid, h);
        }
        plain();
        pt[QD_QP_CHIP] = (int16_t)m;
        for (c = 200, up = 1, was = 0.; c <= 2000; c += 300) {
            double b;
            (void)flt(QD_QF_LP, c, 48);
            b = bright(A_, SR / 4, SR / 2 / BLK * BLK);
            up &= b >= was * 0.999;
            was = b;
        }
        CHECK(up, "%s LP: the higher the CUTOFF the brighter a saw", L_CHIP[m]);
    }
    plain();
    (void)flt(QD_QF_LP, 600, 48);
    lo = bright(A_, 0, SR / 20);
    pt[QD_QP_FDEPTH] = 64 + 50, pt[QD_QP_FDEC] = 60;
    (void)flt(QD_QF_LP, 600, 48);
    hi = bright(A_, 0, SR / 20);
    CHECK(hi > lo * 1.01, "F ENV, DEPTH +50: the note opens brighter (%.4f, %.4f)", lo, hi);
    pt[QD_QP_FDEPTH] = 64 - 50;
    (void)flt(QD_QF_LP, 600, 48);
    hi = bright(A_, 0, SR / 20);
    CHECK(hi < lo * 0.99, "F ENV, DEPTH -50: darker (%.4f, %.4f)", lo, hi);
    {   /* the envelope held open: DEPTH's reach is the cutoff's whole range, 32 a step */
        const int sus = pt[QD_QP_FSUS];
        int up_, half, down;
        pt[QD_QP_FSUS] = 127, pt[QD_QP_FATK] = 0;
        pt[QD_QP_FDEPTH] = 127, (void)flt(QD_QF_LP, 0, 60), up_ = vv[0].chip.fc;
        pt[QD_QP_FDEPTH] = 64 + 20, (void)flt(QD_QF_LP, 300, 60), half = vv[0].chip.fc;
        pt[QD_QP_FDEPTH] = 0, (void)flt(QD_QF_LP, 2047, 60), down = vv[0].chip.fc;
        CHECK(up_ >= 1950 && abs(half - 940) <= 8 && down <= 60, "F ENV: DEPTH in full opens 0 to %d and closes 2047 to "
              "%d; +20 from 300: %d (940)", up_, down, half);
        pt[QD_QP_FSUS] = (int16_t)sus;
    }
    pt[QD_QP_FDEPTH] = 64;
    (void)flt(QD_QF_LP, 600, 84);
    lo = rms(A_, SR / 4, SR / 2 / BLK * BLK);
    pt[QD_QP_FKTRK] = 127;
    (void)flt(QD_QF_LP, 600, 84);
    CHECK(rms(A_, SR / 4, SR / 2 / BLK * BLK) > lo * 1.2, "KEYTRK: a high note opens the filter");
}

/* ---------------------------------------------------------------- LEVEL, VEL, CRUSH */
static void t_amp(void)
{
    double a, b;
    int i, n, ok;
    plain();
    pt[QD_QP_LEVEL] = 100;
    rend(48, 100, 400, A_), a = rms(A_, 6400, 12800);
    pt[QD_QP_LEVEL] = 50;
    rend(48, 100, 400, A_), b = rms(A_, 6400, 12800);
    CHECK(fabs(b / a - 0.5) < 0.01, "LEVEL 50: half of 100 (%.3f)", b / a);
    pt[QD_QP_LEVEL] = 0;
    rend(48, 100, 400, A_);
    CHECK(rms(A_, 0, 12800) == 0., "LEVEL 0: nothing");
    pt[QD_QP_LEVEL] = 100;
    rend(48, 30, 400, A_);
    CHECK(rms(A_, 6400, 12800) == a, "VEL 0: the force changes nothing");
    pt[QD_QP_VEL] = 127;
    rend(48, 30, 400, A_), b = rms(A_, 6400, 12800);
    CHECK(fabs(b / a - 30. / 127.) < 0.01, "VEL 127: velocity 30 is 30/127 as loud (%.3f)", b / a);
    pt[QD_QP_VEL] = 0, pt[QD_QP_BITS] = 127;
    rend(48, 100, 400, A_);
    n = 16 - qd_quad_crush_bits(127);
    for (ok = 1, i = 6400; i < 12800; i++)
        ok &= (((A_[i] >> n) << n) - A_[i]) % (1 << n) == 0 || abs(((A_[i] + (1 << (n - 1))) >> n) * (1 << n) - A_[i]) <= 1;
    CHECK(ok && n == 14, "BITS 127: two bits, every sample on the grid");
    pt[QD_QP_BITS] = 0, pt[QD_QP_SRR] = 60;
    rend(48, 100, 400, A_);
    for (n = 0, i = 6401; i < 12800; i++)
        n += A_[i] != A_[i - 1];
    CHECK(n < 6400 / 10, "SRR 60: held samples (%d changes in 6400)", n);
}

/* ---------------------------------------------------------------- every preset, random patches */
static int finish(int max)                              /* the voices released: blocks until all ended (max: not) */
{
    int32_t x[BLK];
    int b, i;
    for (i = 0; i < NV; i++)
        if (vv[i].active)
            qd_quad_voice_release(&vv[i]);
    for (b = 0; b < max && tick(x); b++)
        ;
    return b;
}
static void t_render(void)
{
    static const int CH[NV] = {48, 55, 60, 64, 67, 72};
    const int nb = 14 * SR / 10 / BLK, end = 26 * SR / BLK;
    int k, i, b, ok = 1, bad = -1;
    double loud = 0.;
    for (k = 0; k < QD_QUAD_NPRESET; k++) {
        double pk = 0., r, dc;
        qd_quad_preset_patch(k, pt);
        reset();
        for (i = 0; i < NV; i++)
            on(i, CH[i], 110);
        for (b = 0; b < nb; b++)
            tick(A_ + b * BLK);
        for (i = 0; i < nb * BLK; i++)
            pk = fmax(pk, abs(A_[i]));
        r = rms(A_, 0, nb * BLK), dc = mean(A_, 3 * SR / 10, nb * BLK);
        loud = fmax(loud, pk);
        CHECK(pk < NV * 65536., "%s: six notes' peak %.0f, each within twice full scale", qd_quad_preset_name(k), pk);
        CHECK(r > 100., "%s: sounds (rms %.0f)", qd_quad_preset_name(k), r);
        /* (the chip's AC coupling, in whole steps, leaves up to 511 a voice: quad_voice.c registers()) */
        CHECK(fabs(dc) < 0.02 * r + NV * 512. * pt[QD_QP_LEVEL] / 64., "%s: no DC over the coupling's rest (%.0f, rms %.0f)",
              qd_quad_preset_name(k), dc, r);
        b = finish(end);
        CHECK(b < end, "%s: every voice ended after the release (%.1f s)", qd_quad_preset_name(k), ms(b) / 1000.);
        INFO("    %-14s peak %6.0f rms %6.0f dc %5.0f end %.2f s\n", qd_quad_preset_name(k), pk, r, dc, ms(b) / 1000.);
    }
    INFO("    the loudest chord %.0f\n", loud);
    for (k = 0; k < 300; k++) {                         /* the extremes (the sanitizer: no wrap); REL to 2.4 s */
        rnd_patch(pt);
        for (i = 0; i < 4; i++) {
            const int id = i == 0 ? QD_QP_EREL : i == 1 ? QD_QP_E2R : i == 2 ? QD_QP_E3R : QD_QP_EREL;
            pt[id] = (int16_t)(pt[id] % 12);
        }
        reset();
        for (i = 0; i < 3; i++)
            on(i, (int)(rn() % 128u), 1 + (int)(rn() % 127u));
        own.mw = (uint8_t)(rn() % 128u), own.at = (uint8_t)(rn() % 128u), own.pb = (int16_t)((int)(rn() % 16384u) - 8192);
        for (b = 0; b < 150; b++)
            tick(A_ + b * BLK);
        if (finish(end) >= end) {
            ok = 0;
            if (bad < 0)
                bad = k;
        }
    }
    CHECK(ok, "300 random patches: every voice ended after the release (first not: %d)", bad);
}

/* ---------------------------------------------------------------- the modulation */
static void slot(int src, int dst, int dep)
{
    pt[QD_QP_MOD(0, QD_QM_SRC)] = (int16_t)src, pt[QD_QP_MOD(0, QD_QM_DST)] = (int16_t)dst;
    pt[QD_QP_MOD(0, QD_QM_DEPTH)] = (int16_t)dep;
}
static void mod_patch(void)                             /* every destination has something to move */
{
    int k;
    plain();
    for (k = 0; k < 3; k++)
        pt[QD_QP_W1 + 5 * k] = QD_SW_PUL;
    pt[QD_QP_DETUNE] = 30, pt[QD_QP_FTYPE] = QD_QF_LP, pt[QD_QP_FREQ] = 900, pt[QD_QP_RESO] = 6;
    pt[QD_QP_FDEPTH] = 64 + 20, pt[QD_QP_FSUS] = 60, pt[QD_QP_FATK] = 5, pt[QD_QP_FDEC] = 20;
    pt[QD_QP_E2LINK] = pt[QD_QP_E3LINK] = 0;
    for (k = 0; k < 3; k++) {
        const int e = k == 0 ? QD_QP_EATK : k == 1 ? QD_QP_E2A : QD_QP_E3A;
        pt[e] = 4, pt[e + 1] = 6, pt[e + 2] = 7, pt[e + 3] = 3;
    }
}
static void t_mods(void)
{
    static const uint8_t SRC[8] = {QD_MS_VEL, QD_MS_KEY, QD_MS_MW, QD_MS_AT, QD_MS_PB, QD_MS_BR, QD_MS_RAND, QD_MS_FENV};
    const int nb = SR / 4 / BLK;
    int k, b, i;
    mod_patch();
    rend(64, 100, nb, A_);
    CHECK(same(64), "two runs: the same samples");
    for (k = 0; k < 8; k++) {
        int still, moved;
        mod_patch();
        slot(SRC[k], QD_D_CUT, 0);
        still = same(64);
        slot(SRC[k], QD_D_CUT, 100);
        reset(), on(0, 64, 100);
        own.mw = own.at = own.br = 100, own.pb = 0;
        if (SRC[k] == QD_MS_PB)
            own.pb = 4000;
        for (b = 0; b < nb; b++)
            tick(B_ + b * BLK);
        moved = memcmp(A_, B_, (size_t)(nb * BLK) * sizeof *A_) != 0;
        CHECK(still && moved, "%s to CUTOFF: DEPTH 0 nothing, 100 moves it (%d %d)", L_MSRC[SRC[k]], still, moved);
    }
    for (k = 1; k < QD_D_N; k++) {
        int32_t x[BLK];
        int off = 0, heard;
        mod_patch();
        slot(QD_MS_VEL, k, 90);
        reset(), on(0, 64, 100);
        for (b = 0; b < nb; b++) {
            if (b == nb / 2)
                qd_quad_voice_release(&vv[0]);
            tick(B_ + b * BLK);
            off |= own.quad_pan_off || own.quad_fx_off[0];
        }
        slot(QD_MS_OFF, 0, 0);
        reset(), on(0, 64, 100);
        for (heard = 0, b = 0; b < nb; b++) {
            if (b == nb / 2)
                qd_quad_voice_release(&vv[0]);
            tick(x);
            heard |= memcmp(x, B_ + b * BLK, sizeof x) != 0;
        }
        if (k == QD_D_PAN || k == QD_D_DRIVE)           /* (the mix's: the owner's offsets) */
            CHECK(off && !heard, "VEL to %s: the track's offset", DEST_NAME[k]);
        else if (k == QD_D_WPOS || k == QD_D_VOXP)      /* (a word's: none here) */
            CHECK(!heard && !off, "VEL to %s: no word, nothing", DEST_NAME[k]);
        else
            CHECK(heard, "VEL to %s: heard", DEST_NAME[k]);
    }
    {   /* RANDOM: its own value each note */
        int16_t a;
        plain(), slot(QD_MS_RAND, QD_D_CUT, 100);
        reset(), on(0, 60, 100), a = vv[0].mrnd, on(0, 60, 100);
        CHECK(vv[0].mrnd != a, "RAND: another value the next note");
    }
    for (i = QD_LW_ARP0; i < QD_LW_N; i++) {            /* the ARP waves on PITCH: the chord's semitones exactly, in order */
        const uint8_t *c = 0;
        const int n = qd_quad_arp_chord(i, &c), inc = 440;
        int32_t x[BLK];
        int seen[4] = {-1, -1, -1, -1}, ns = 0, ok = 1;
        plain();
        pt[QD_QP_LFO(0, QD_QL_WAVE)] = (int16_t)i, pt[QD_QP_LFO(0, QD_QL_DEST)] = QD_D_PITCH;
        pt[QD_QP_LFO(0, QD_QL_TRIG)] = QD_LT_TRIG, pt[QD_QP_LFO(0, QD_QL_DEPTH)] = 64 + 10;
        pt[QD_QP_LFO(0, QD_QL_SPEED)] = 127;
        reset(), on(0, 60, 100);
        for (b = 0; b < 400 && ns < n; b++) {
            const uint32_t fr = (tick(x), vv[0].chip.v[0].freq);
            const double st = 12. * log2(fr * (double)PAL_CLK / 16777216. / hz(60));
            const int r = (int)floor(st + 0.5);
            ok &= fabs(st - r) < 0.02;
            if (!ns || seen[ns - 1] != r)
                seen[ns++] = r;
        }
        for (k = 0; k < n; k++)
            ok &= seen[k] == c[k];
        CHECK(ok && ns == n && inc, "%s: %d notes, exact (%d %d %d %d)", L_LWAVE[i], n, seen[0], seen[1], seen[2], seen[3]);
    }
    for (k = 0; k < 2; k++) {                           /* a square LFO, MULT 1/4: its rate the tempo's */
        const int bpm = k ? 90 : 120;
        int32_t x[BLK];
        int edges = 0, was = 0;
        plain();
        pt[QD_QP_LFO(0, QD_QL_WAVE)] = QD_LW_SQR, pt[QD_QP_LFO(0, QD_QL_DEST)] = QD_D_CUT;
        pt[QD_QP_LFO(0, QD_QL_MULT)] = 4, pt[QD_QP_LFO(0, QD_QL_DEPTH)] = 127, pt[QD_QP_LFO(0, QD_QL_TRIG)] = QD_LT_TRIG;
        reset(), own.bpm = (int16_t)bpm, on(0, 60, 100);
        for (b = 0; b < 10 * SR / BLK; b++) {
            tick(x);
            edges += was < 0 && vv[0].nx_lw[0] > 0;
            was = vv[0].nx_lw[0];
        }
        CHECK(abs(edges - bpm / 6) <= 1, "LFO 1/4 at %d BPM: %d cycles in 10 s", bpm, edges);
    }
}

int main(int argc, char **argv)
{
    (void)argc, (void)argv;
    t_bench();
    t_blob();
    t_env();
    t_end();
    t_tune();
    t_glide();
    t_filter();
    t_amp();
    t_render();
    t_mods();
    printf("test_quad: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
