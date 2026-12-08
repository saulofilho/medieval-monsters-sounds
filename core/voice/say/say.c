/* SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
 * distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/. */
/* MM SOUNDS: SAY (say.h), the chant. Every word the voices sing is rendered here, in the app's free time: a patch's
 * WORD (one of the words, by its name) or its SAY word (a random word), read as Latin is read in church and sung by a
 * male voice through formants, at the patch's ROOT and in its voice (SPEED, PITCH, THROAT, MOUTH). The render is
 * normalised and quantised to 4 bits at QD_VOX_FS (the SID's volume register plays it, as VOX always has), faded in and
 * out, two samples a byte, into the words' cache: one arena (QD_SAY_ARENA bytes) holding up to QD_SAY_WORDS words,
 * each as long as it is; a word not wanted in the app's current look (qd_say_pass) gives way, the oldest first, and
 * the arena closes up over it. A word being written has no key (no voice finds it).
 *
 * The voice: a glottal pulse (a smoothed sawtooth) with a slow vibrato that comes in late and a little unsteadiness,
 * through three formant resonators that glide from sound to sound; consonants are noise bursts and closures; the
 * vowels are held long, as in chant. Deterministic: the same word in the same voice is the same samples. */
#include <string.h>
#include "say.h"
#include "quad_voice.h"
#include "names.h"
#include "../../qd_config.h"           /* (QD_SAY_WORDS, QD_SAY_ARENA, QD_SAY_TENTHS) */

#define FS ((float)QD_VOX_FS)
#define NMAX ((uint32_t)QD_VOX_FS * QD_SAY_TENTHS / 10u)   /* a word's samples at most */

int qd_say_text(int seed, char *out)
{
    uint32_t s;
    out[0] = 0;
    if (seed <= 0)
        return 0;
    s = (uint32_t)seed * 2654435761u + 12345u;         /* (the name generators' seed: one word a value) */
    if (seed % 3 == 0)
        qd_name_rnd(&s, out);                           /* a third: namesizer's pairs ("WARM CAT") */
    else
        qd_name_phonic(&s, out);                        /* the rest: phonic nonsense ("SMAIRSH") */
    return out[0] != 0;
}

int qd_say_default_voice(const int16_t *p)
{
    return p[QD_QP_SSPD] == QD_SAY_SPD0 && p[QD_QP_SPIT] == QD_SAY_PIT0 && p[QD_QP_STHR] == QD_SAY_THR0 &&
           p[QD_QP_SMTH] == QD_SAY_MTH0;
}

uint32_t qd_say_key(const int16_t *p)
{
    const int say = p[QD_QP_SAY], w = p[QD_QP_WORD];
    int32_t v[6];
    uint32_t h = 2166136261u;
    int k;
    if (say > 0)
        v[0] = 1000 + say;
    else if (w >= 1 && w <= qd_vox_nwords())
        v[0] = w;
    else
        return 0;
    v[1] = p[QD_QP_SSPD], v[2] = p[QD_QP_SPIT], v[3] = p[QD_QP_STHR], v[4] = p[QD_QP_SMTH], v[5] = p[QD_QP_ROOT];
    for (k = 0; k < 6; k++)
        h = (h ^ (uint32_t)v[k]) * 16777619u;
    return h ? h : 1u;
}

/* ---------------------------------------------------------------- the reader: Latin letters to sounds */
enum { S_V, S_NAS, S_LIQ, S_FRIC, S_VFRIC, S_STOP, S_VSTOP, S_GLIDE };   /* a sound's kind */
typedef struct {
    uint8_t kind;
    int16_t f1, f2, f3;                                 /* its formants (Hz) */
    int16_t nf;                                         /* a noise's centre (Hz) */
    uint8_t len;                                        /* its weight: a vowel's share, a consonant's ms / 5 */
} snd_t;
#define NSND 40
static snd_t SND[NSND];
static int nsnd;

static void vow(char c, int len)
{
    static const int16_t F[5][3] = {{700, 1150, 2550}, {450, 1850, 2500}, {300, 2150, 2700}, {450, 800, 2450},
                                    {330, 700, 2350}};
    const int k = c == 'a' ? 0 : c == 'e' ? 1 : c == 'i' ? 2 : c == 'o' ? 3 : 4;
    if (nsnd >= NSND)
        return;
    SND[nsnd++] = (snd_t){S_V, F[k][0], F[k][1], F[k][2], 0, (uint8_t)len};
}
static void con(int kind, int f1, int f2, int f3, int nf, int ms)
{
    if (nsnd >= NSND)
        return;
    SND[nsnd++] = (snd_t){(uint8_t)kind, (int16_t)f1, (int16_t)f2, (int16_t)f3, (int16_t)nf, (uint8_t)(ms / 5)};
}
static int isv(char c) { return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' || c == 'y'; }

/* ecclesiastical Latin, simply: c before e i = "ch", g before e i = soft, qu = kw, ae oe = e, ph = f, th = t, ch = k,
 * x = ks, gn = ny, ti before a vowel = tsi, h silent, j a glide; a doubled consonant is longer. Other letters (a
 * random word's English) are read the same way. */
static void read_latin(const char *in)
{
    char t[24];
    int n = 0, i;
    for (i = 0; in[i] && n < 23; i++) {
        char c = in[i];
        if (c >= 'A' && c <= 'Z')
            c = (char)(c - 'A' + 'a');
        if ((c >= 'a' && c <= 'z') || c == ' ')
            t[n++] = c;
    }
    t[n] = 0;
    nsnd = 0;
    for (i = 0; i < n; i++) {
        const char c = t[i], nx = t[i + 1], dbl = nx == c && !isv(c);
        const int ms = dbl ? 2 : 1;
        if (dbl)
            i++;
        switch (c) {
        case 'a': case 'o': case 'u':
            if (c == 'a' && nx == 'e') { vow('e', 4); i++; break; }
            if (c == 'o' && nx == 'e') { vow('e', 4); i++; break; }
            if (c == 'a' && nx == 'u') { vow('a', 3); vow('u', 2); i++; break; }
            vow(c, 4);
            break;
        case 'e': case 'i': vow(c, 4); break;
        case 'y': vow('i', 4); break;
        case ' ': con(S_STOP, 0, 0, 0, 0, 60); break;   /* (a breath between words) */
        case 'm': con(S_NAS, 280, 1100, 2300, 0, 70 * ms); break;
        case 'n':
            if (nx == 'g' || nx == 'c' || nx == 'k' || nx == 'q') con(S_NAS, 280, 1500, 2300, 0, 60);
            else con(S_NAS, 280, 1700, 2500, 0, 65 * ms);
            break;
        case 'l': con(S_LIQ, 360, 1050, 2500, 0, 60 * ms); break;
        case 'r': con(S_LIQ, 450, 1250, 1700, 0, 45 * ms); break;   /* (a tap: lowered, short) */
        case 'v': con(S_VFRIC, 300, 1100, 2300, 1200, 60); break;
        case 'w': con(S_GLIDE, 320, 700, 2300, 0, 50); break;
        case 'j': con(S_GLIDE, 300, 2100, 2600, 0, 50); break;
        case 'h': if (i > 0 && t[i - 1] == 'c') break; break;       /* (silent) */
        case 'f': con(S_FRIC, 0, 0, 0, 1800, 90 * ms); break;
        case 's': con(S_FRIC, 0, 0, 0, 2700, 100 * ms); break;
        case 'z': con(S_VFRIC, 300, 1600, 2500, 2600, 80); break;
        case 'x': con(S_STOP, 0, 0, 0, 1900, 45); con(S_FRIC, 0, 0, 0, 2700, 90); break;
        case 'p':
            if (nx == 'h') { con(S_FRIC, 0, 0, 0, 1800, 90); i++; break; }
            con(S_STOP, 0, 0, 0, 900, 55 * ms);
            break;
        case 'b': con(S_VSTOP, 300, 900, 2200, 900, 45 * ms); break;
        case 't':
            if (nx == 'h') { con(S_STOP, 0, 0, 0, 2600, 50); i++; break; }
            if (nx == 'i' && isv(t[i + 2])) { con(S_STOP, 0, 0, 0, 2600, 40); con(S_FRIC, 0, 0, 0, 2700, 60); break; }
            con(S_STOP, 0, 0, 0, 2600, 50 * ms);
            break;
        case 'd': con(S_VSTOP, 300, 1600, 2500, 2400, 40 * ms); break;
        case 'c': case 'k': case 'q':
            if (c == 'q' && nx == 'u') { con(S_STOP, 0, 0, 0, 1700, 55); con(S_GLIDE, 320, 700, 2300, 0, 45); i++; break; }
            if (c == 'c' && nx == 'h') { con(S_STOP, 0, 0, 0, 1700, 55); i++; break; }
            if (c == 'c' && (nx == 'e' || nx == 'i' || nx == 'y')) {   /* "ch" */
                con(S_STOP, 0, 0, 0, 2300, 35);
                con(S_FRIC, 0, 0, 0, 2200, 70);
                break;
            }
            con(S_STOP, 0, 0, 0, 1700, 55 * ms);
            break;
        case 'g':
            if (nx == 'n') { con(S_NAS, 280, 1900, 2600, 0, 60); con(S_GLIDE, 300, 2100, 2600, 0, 40); i++; break; }
            if (nx == 'e' || nx == 'i' || nx == 'y') { con(S_VSTOP, 300, 1900, 2500, 2300, 30); con(S_VFRIC, 300, 1900, 2500, 2200, 50); break; }
            con(S_VSTOP, 300, 1500, 2300, 1600, 45 * ms);
            break;
        default: break;
        }
    }
}

/* ---------------------------------------------------------------- the voice */
static uint32_t rs;
static float noise(void)
{
    rs ^= rs << 13, rs ^= rs >> 17, rs ^= rs << 5;
    return (float)(int32_t)rs * (1.f / 2147483648.f);
}
static float ex2f(float x)                              /* 2^x (Taylor to f^6) */
{
    int i = (int)(x < 0.f ? x - 1.f : x);
    const float f = x - (float)i;
    float r = 1.f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + f * (0.0096181f + f * (0.0013333f + f * 0.000154f)))));
    union { float f; int32_t i; } u;
    if (i < -126)
        return 0.f;
    u.i = (i + 127) << 23;
    return r * u.f;
}
static float cosw(float x)                              /* cos on [0, pi] */
{
    const int neg = x > 1.5707963f;
    float y = neg ? 3.1415927f - x : x, y2 = y * y;
    y = 1.f - y2 * (0.5f - y2 * (1.f / 24.f - y2 * (1.f / 720.f - y2 * (1.f / 40320.f))));
    return neg ? -y : y;
}
typedef struct { float a1, a2, g, y1, y2; } res_t;      /* a two-pole resonator */
static void res_set(res_t *r, float f, float bw)
{
    float rr, w;
    if (f > FS * 0.47f)
        f = FS * 0.47f;
    w = 6.2831853f * f / FS;
    rr = ex2f(-3.1415927f * bw / FS * 1.442695f);
    r->a1 = 2.f * rr * cosw(w);
    r->a2 = -rr * rr;
    r->g = 1.f - rr;
}
static float res_run(res_t *r, float x)
{
    const float y = r->g * x + r->a1 * r->y1 + r->a2 * r->y2;
    r->y2 = r->y1, r->y1 = y;
    return y;
}

/* the word's sounds sung, n samples at most; its length and its peak. d: NULL, only measured; else the samples go
 * into d as 4 bits (two a byte, the high nibble first), scaled by sc, faded in and out over 10 ms of the m samples.
 * f0: the voice's pitch; kf1, kf23: the throat's and the mouth's shift of the formants; spd: SPEED's factor */
static uint32_t sing(uint8_t *d8, float sc, uint32_t mm, uint32_t n, float f0, float kf1, float kf23, float spd,
                     uint32_t seed, float *peak)
{
    res_t r1 = {0}, r2 = {0}, r3 = {0}, rn = {0};
    float cons = 0.f, vw = 0.f, budget, ph = 0.f, vph = 0.f, f1 = 500.f, f2 = 1500.f, f3 = 2500.f, pk = 0.f;
    uint32_t j = 0;
    int s;
    rs = seed | 1u;
    for (s = 0; s < nsnd; s++)
        if (SND[s].kind == S_V)
            vw += (float)SND[s].len;
        else
            cons += (float)SND[s].len * 0.005f * spd;
    budget = 0.08f * vw * spd;                          /* a vowel ~0.32 s at SPEED 72: chant holds them .. */
    if (budget > (float)n / FS * 0.96f - cons)          /* .. as long as the word fits */
        budget = (float)n / FS * 0.96f - cons;
    if (budget < 0.08f)
        budget = 0.08f;
    for (s = 0; s < nsnd && j < n; s++) {
        const snd_t *d = &SND[s];
        float dur = d->kind == S_V ? budget * (float)d->len / (vw > 0.f ? vw : 1.f) : (float)d->len * 0.005f * spd;
        uint32_t m = (uint32_t)(dur * FS), k;
        const int voiced = d->kind == S_V || d->kind == S_NAS || d->kind == S_LIQ || d->kind == S_VFRIC ||
                           d->kind == S_VSTOP || d->kind == S_GLIDE;
        const float tf1 = d->f1 ? (float)d->f1 * kf1 : f1, tf2 = d->f2 ? (float)d->f2 * kf23 : f2;
        const float tf3 = d->f3 ? (float)d->f3 * kf23 : f3;
        const float amp = d->kind == S_V ? 1.f : d->kind == S_NAS ? 0.45f : d->kind == S_LIQ ? 0.6f :
                          d->kind == S_GLIDE ? 0.7f : 0.35f;
        if (d->nf)
            res_set(&rn, (float)d->nf, 500.f);
        for (k = 0; k < m && j < n; k++, j++) {
            const float u = (float)k / (float)(m ? m : 1), t = (float)j / FS;
            float g = 0.f, y = 0.f, a = amp;
            /* the formants glide over the first part of each sound (the mouth moving) */
            if ((k & 31u) == 0) {
                const float c = 0.35f;
                f1 += (tf1 - f1) * c, f2 += (tf2 - f2) * c, f3 += (tf3 - f3) * c;
                res_set(&r1, f1, 70.f), res_set(&r2, f2, 90.f), res_set(&r3, f3, 130.f);
            }
            if (voiced && (d->kind != S_VSTOP || u > 0.6f)) {
                const float vib = (t > 0.25f ? 0.012f : 0.012f * t / 0.25f) * (ph > 0.f ? 1.f : 1.f);
                float f;
                vph += 5.1f / FS;
                if (vph >= 1.f) vph -= 1.f;
                f = f0 * (1.f + vib * (vph < 0.5f ? 4.f * vph - 1.f : 3.f - 4.f * vph) + noise() * 0.003f);
                ph += f / FS;
                if (ph >= 1.f) ph -= 1.f;
                g = (ph < 0.6f ? ph / 0.6f : (1.f - ph) / 0.4f) * 2.f - 1.f;   /* the glottal pulse */
            }
            if (d->kind == S_STOP || d->kind == S_VSTOP)    /* a closure, then the burst */
                a *= u < 0.7f ? 0.f : 1.f;
            y = res_run(&r1, g) * 1.0f + res_run(&r2, g) * 0.55f + res_run(&r3, g) * 0.25f;
            if (d->nf) {
                const float nz = res_run(&rn, noise()) * (d->kind == S_FRIC ? 1.2f : 0.7f);
                y = d->kind == S_FRIC || d->kind == S_STOP ? nz : y + nz * 0.3f;
            }
            if (d->kind == S_V)                         /* the vowel's own swell and ease */
                a *= u < 0.1f ? 0.6f + 4.f * u : u > 0.85f ? 1.f - (u - 0.85f) * 2.f : 1.f;
            y *= a;
            if (d8 && j < mm) {                         /* 4 bits, faded at the ends */
                const uint32_t fd = 60u;
                float x = y * sc;
                int q;
                if (j < fd)
                    x = x * (float)j / (float)fd;
                else if (mm - j < fd)
                    x = x * (float)(mm - j) / (float)fd;
                q = 8 + (int)(x + (x < 0.f ? -0.5f : 0.5f));
                q = q < 0 ? 0 : q > 15 ? 15 : q;
                if (j & 1u)
                    d8[j / 2u] = (uint8_t)((d8[j / 2u] & 0xF0u) | (uint32_t)q);
                else
                    d8[j / 2u] = (uint8_t)((uint32_t)q << 4 | 8u);
            }
            if ((y < 0.f ? -y : y) > pk)
                pk = y < 0.f ? -y : y;
        }
    }
    if (peak)
        *peak = pk;
    return j;
}

/* ---------------------------------------------------------------- the cache */
typedef struct {
    volatile uint32_t key;              /* (0: empty, or being written) */
    uint32_t off, len, used;            /* its place in the arena (bytes), its samples, the clock it was last wanted at */
} say_word_t;
static say_word_t words[QD_SAY_WORDS];
static uint8_t arena[QD_SAY_ARENA];
static uint32_t arena_end;
static uint32_t say_clock, say_pass, say_npass;

const uint8_t *qd_say_get(uint32_t key, uint32_t *len)
{
    int i;
    if (!key)
        return 0;
    for (i = 0; i < QD_SAY_WORDS; i++)
        if (words[i].key == key) {
            *len = words[i].len;
            return arena + words[i].off;
        }
    return 0;
}

static void say_drop(int i)
{
    const uint32_t off = words[i].off, n = (words[i].len + 1u) / 2u;
    int k;
    words[i].key = 0;
    memmove(arena + off, arena + off + n, arena_end - off - n);
    arena_end -= n;
    for (k = 0; k < QD_SAY_WORDS; k++)
        if (words[k].key && words[k].off > off)
            words[k].off -= n;
    words[i].len = 0;
}

#define SAY_NMISS 4
static uint32_t miss_key[SAY_NMISS], miss_at[SAY_NMISS];
static int say_missed(uint32_t key)
{
    int i;
    for (i = 0; i < SAY_NMISS; i++)
        if (miss_key[i] == key && say_npass - miss_at[i] < 64u)
            return 1;
    return 0;
}
static void say_miss(uint32_t key)
{
    int i, o = 0;
    for (i = 1; i < SAY_NMISS; i++)
        if (miss_at[i] < miss_at[o])
            o = i;
    miss_key[o] = key, miss_at[o] = say_npass;
}

void qd_say_pass(void)
{
    say_pass = say_clock;
    say_npass++;
}

int qd_say_touch(const int16_t *p)
{
    const uint32_t key = qd_say_key(p);
    int i;
    for (i = 0; key && i < QD_SAY_WORDS; i++)
        if (words[i].key == key) {
            words[i].used = ++say_clock;
            return 1;
        }
    return 0;
}

/* p's word, read and sung: the sounds (read_latin), the voice's settings; its samples (0: none) */
static uint32_t say_prepare(const int16_t *p, float *f0, float *kf1, float *kf23, float *spd)
{
    const int say = p[QD_QP_SAY];
    char t[16];
    int root = p[QD_QP_ROOT];
    if (say > 0) {
        if (!qd_say_text(say, t))
            return 0;
        read_latin(t);
    } else {
        read_latin(qd_vox_word_name(p[QD_QP_WORD]));
    }
    if (!nsnd)
        return 0;
    root = root < 24 ? 24 : root > 96 ? 96 : root;
    /* the voice sings an octave under ROOT (a man's chant at C3 for ROOT C4); PITCH moves it (+-64: an octave) */
    *f0 = 440.f * ex2f(((float)(root - 12 - 69) + (float)(p[QD_QP_SPIT] - QD_SAY_PIT0) * (12.f / 64.f)) / 12.f);
    *kf1 = ex2f((float)(QD_SAY_THR0 - p[QD_QP_STHR]) * (0.5f / 128.f));    /* a bigger throat: lower formants */
    *kf23 = ex2f((float)(p[QD_QP_SMTH] - QD_SAY_MTH0) * (0.4f / 128.f));   /* a wider mouth: higher ones */
    *spd = (float)(p[QD_QP_SSPD] > 10 ? p[QD_QP_SSPD] : 10) / (float)QD_SAY_SPD0;
    return NMAX;
}

int qd_say_want(const int16_t *p)
{
    const uint32_t key = qd_say_key(p);
    float f0, kf1, kf23, spd, peak = 0.f;
    uint32_t n, need, m;
    int i, free_i = -1;
    if (!key)
        return 0;
    for (i = 0; i < QD_SAY_WORDS; i++) {
        if (words[i].key == key) {
            words[i].used = ++say_clock;
            return 0;
        }
        if (!words[i].key && free_i < 0)
            free_i = i;
    }
    if (say_missed(key))
        return 0;
    if (!(n = say_prepare(p, &f0, &kf1, &kf23, &spd)))
        return 0;
    m = sing(0, 0.f, 0, n, f0, kf1, kf23, spd, key, &peak);   /* the first pass: its length and its peak */
    m &= ~1u;
    if (m < 64u || peak <= 0.f) {
        say_miss(key);
        return 1;
    }
    need = m / 2u;
    while (free_i < 0 || arena_end + need > QD_SAY_ARENA) {   /* room: the oldest word not wanted in this look goes */
        int old = -1;
        for (i = 0; i < QD_SAY_WORDS; i++)
            if (words[i].key && words[i].used <= say_pass && (old < 0 || words[i].used < words[old].used))
                old = i;
        if (old < 0) {
            say_miss(key);
            return 1;
        }
        say_drop(old);
        if (free_i < 0)
            free_i = old;
    }
    /* the second: 4 bits into the arena, its m samples of the same run (n as the first pass had it: n caps the vowels'
     * share, and a smaller n sang them shorter, the word stopping short of m, unfaded, its last samples never written:
     * a cut and a step to whatever the arena held, 2026-12-08) */
    sing(arena + arena_end, 7.4f / peak, m, n, f0, kf1, kf23, spd, key, 0);
    words[free_i].off = arena_end;
    words[free_i].len = m;
    arena_end += need;
    words[free_i].used = ++say_clock;
    words[free_i].key = key;                            /* (last: a voice finds it whole) */
    return 1;
}

void qd_say_reset(void)
{
    memset(words, 0, sizeof words);
    arena_end = 0;
    say_clock = say_pass = say_npass = 0;
    memset(miss_key, 0, sizeof miss_key);
    memset(miss_at, 0, sizeof miss_at);
}

/* THE VOICE: silent (the chant sings the tracks' words; the remarks over the mix are not sung) */
uint32_t qd_ann_count;                                  /* (the lines said: the tests, the stats) */
int qd_ann_say(const char *text, int voice, int level) { (void)text; (void)voice; (void)level; return 0; }
void qd_ann_stop(void) {}
int qd_ann_busy(void) { return 0; }
void qd_ann_mix(int32_t *l, int32_t *r, int n) { (void)l; (void)r; (void)n; }
