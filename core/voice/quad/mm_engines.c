/* SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
 * distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/. */
/* MM SOUNDS: the medieval instruments (mm_engines.h). */
#include "mm_engines.h"
#include "quad_voice.h"

#define SR 44100.f
#define DT (1.f / 44100.f)
#define PI 3.14159265f

static const char *const NAME[MM_ENG_END] = {"6581", "8580", "SHAWM", "HURDY", "PSALTERY", "BELLS", "TABOR"};
int mm_eng_is(int chip) { return chip >= MM_ENG_SHAWM && chip < MM_ENG_END; }
const char *mm_eng_name(int chip) { return chip >= 0 && chip < MM_ENG_END ? NAME[chip] : "?"; }

/* ---------------------------------------------------------------- small maths (no libm in the voices) */
static float ex2f(float x)                              /* 2^x */
{
    int i = (int)(x < 0.f ? x - 1.f : x);
    const float f = x - (float)i;                       /* (Taylor to f^6: under 0.0001 % over 0..1) */
    float r = 1.f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + f * (0.0096181f + f * (0.0013333f + f * 0.0001540f)))));
    union { float f; int32_t i; } u;
    if (i < -126) return 0.f;
    if (i > 127) i = 127;
    u.i = (i + 127) << 23;
    return r * u.f;
}
static float hz_of(float semis) { return 440.f * ex2f((semis - 69.f) * (1.f / 12.f)); }
static float cos_half(float x)                          /* cos on [0, pi/2] */
{
    const float x2 = x * x;
    return 1.f - x2 * (0.5f - x2 * (1.f / 24.f - x2 * (1.f / 720.f - x2 * (1.f / 40320.f))));
}
static float cosw(float x)                              /* cos on [0, pi] */
{
    return x <= PI * 0.5f ? cos_half(x) : -cos_half(PI - x);
}
static float sin_turn(float ph)                         /* sin(2 pi ph), ph in 0..1: a parabola, smoothed */
{
    float x = ph < 0.5f ? ph * 4.f - 1.f : 3.f - ph * 4.f;   /* triangle -1..1 */
    x = x * (1.5f - 0.5f * x * x);                      /* .. rounded */
    return -x;
}
static float decay_of(float t60)                        /* a sample's factor: 10^-3 in t60 s */
{
    float a;
    if (t60 <= 0.f)
        return 0.f;
    a = 6.9077553f / (t60 * SR);                        /* e^-a: tiny a, so its series (2^x's would round it) */
    return a < 0.05f ? 1.f - a * (1.f - a * (0.5f - a * (1.f / 6.f))) : ex2f(-a * 1.4426950f);
}
static float noise(mm_eng_t *e)
{
    uint32_t r = e->rng;
    r ^= r << 13, r ^= r >> 17, r ^= r << 5;
    e->rng = r;
    return (float)(int32_t)r * (1.f / 2147483648.f);
}
static float rnd01(uint32_t *s)
{
    uint32_t r = *s;
    r ^= r << 13, r ^= r >> 17, r ^= r << 5;
    *s = r;
    return (float)(r >> 8) * (1.f / 16777216.f);
}
static float blep(float t, float dt)                    /* the step's correction (PolyBLEP): an alias-poor edge */
{
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.f;
    }
    if (t > 1.f - dt) {
        t = (t - 1.f) / dt;
        return t * t + t + t + 1.f;
    }
    return 0.f;
}
/* a state-variable filter's coefficient for fc (Hz), kept stable */
static float svf_f(float fc)
{
    float f = 2.f * PI * fc * DT;
    return f > 1.2f ? 1.2f : f;
}

/* the envelope's times: the SID's attack table (ms), its decay and release three times as long */
static const float ATK_MS[16] = {2, 8, 16, 24, 38, 56, 68, 80, 100, 250, 500, 800, 1000, 3000, 5000, 8000};
static int val15(const int16_t *p, int id) { int v = p[id]; return v < 0 ? 0 : v > 15 ? 15 : v; }
static float val1(const int16_t *p, int id) { int v = p[id]; return (float)(v < 0 ? 0 : v > 127 ? 127 : v) * (1.f / 127.f); }

/* ---------------------------------------------------------------- the resonators (a struck instrument's partials) */
static void ring_set(mm_eng_t *e, int k, float hz, float t60, float amp)
{
    const float w = 2.f * PI * hz * DT;
    if (w >= PI * 0.95f || amp == 0.f) {                /* (over the band: silent) */
        e->rg[k] = 0.f, e->rd[k] = 0.f, e->r1[k] = e->r2[k] = 0.f;
        return;
    }
    e->rd[k] = decay_of(t60);
    e->rg[k] = 2.f * e->rd[k] * cosw(w);                /* y = rg y1 - rd^2 y2 */
    e->r1[k] = amp * sin_turn(w * (0.5f / PI) > 0.25f ? 0.25f : w * (0.5f / PI));   /* struck: a sine from rest */
    e->r2[k] = 0.f;
}
static void ring_tune(mm_eng_t *e, int k, float hz)    /* a new pitch, the ring kept (vibrato, glide) */
{
    const float w = 2.f * PI * hz * DT;
    if (e->rd[k] != 0.f && w < PI * 0.95f)
        e->rg[k] = 2.f * e->rd[k] * cosw(w);
}

static const float BELL_R[MM_NP] = {0.5f, 1.f, 1.183f, 1.506f, 2.f, 2.514f, 2.662f, 3.011f};
static const float BELL_A[MM_NP] = {0.55f, 1.f, 0.7f, 0.5f, 0.45f, 0.35f, 0.3f, 0.25f};

static float psal_ratio(int n) { const float b = 0.0004f * (float)(n * n); return (float)n * (1.f + 0.5f * b); }   /* stiff */

void mm_eng_start(mm_eng_t *e, int chip, const int16_t *p, int note, int vel, uint32_t seed)
{
    const float tone = val1(p, QD_QP_PW1), body = val1(p, QD_QP_PW3);
    float hz, te;
    int k;
    uint32_t s = seed ? seed : 0x1234567u;
    for (k = 0; k < MM_NP; k++)
        e->r1[k] = e->r2[k] = e->rg[k] = e->rd[k] = 0.f;
    e->eng = (uint8_t)chip;
    e->rng = s ^ 0xA5A5A5A5u;
    e->vdet = (rnd01(&s) - 0.5f) * (chip == MM_ENG_SHAWM || chip == MM_ENG_HURDY ? 10.f : 5.f);   /* cents */
    e->vlvl = 1.f + (rnd01(&s) - 0.5f) * 0.2f;
    e->vtone = (rnd01(&s) - 0.5f) * 0.12f;
    e->vatk = 1.f + (rnd01(&s) - 0.5f) * 0.35f;
    e->vel = (float)(vel < 1 ? 1 : vel > 127 ? 127 : vel) * (1.f / 127.f);
    e->ph = rnd01(&s), e->ph2 = rnd01(&s), e->vph = rnd01(&s);
    e->s1 = e->s2 = e->b1 = e->b2 = 0.f;
    e->env = 0.f, e->stage = 0, e->t = 0.f;
    e->sweep = 0.f;
    te = tone * (0.55f + 0.45f * e->vel) + e->vtone;    /* the force is in the timbre */
    te = te < 0.f ? 0.f : te > 1.f ? 1.f : te;
    e->nz = val1(p, QD_QP_PW2) * (0.4f + 0.6f * e->vel);
    hz = hz_of((float)note + (float)(p[QD_QP_C1]) + (float)(p[QD_QP_F1] - 64) * (1.f / 64.f) + e->vdet * 0.01f);
    if (chip == MM_ENG_PSALTERY) {                      /* plucked: the nearer the end, the brighter */
        const float pos = 0.08f + 0.34f * (1.f - te), t1 = 0.5f + body * 3.5f;
        for (k = 0; k < MM_NP; k++) {
            const float n = (float)(k + 1), sn = sin_turn(0.5f * n * pos);   /* sin(pi n pos) */
            const float tilt = ex2f(-(n - 1.f) * (1.1f - 0.9f * e->vel));    /* soft: the upper partials fall away */
            ring_set(e, k, hz * psal_ratio(k + 1), t1 / (1.f + 0.4f * (n - 1.f)), (sn < 0.f ? -sn : sn) * tilt * 0.16f);
        }
        e->env = 1.f;
    } else if (chip == MM_ENG_BELLS) {
        const float t1 = 1.2f + body * 6.f;
        for (k = 0; k < MM_NP; k++)
            ring_set(e, k, hz * BELL_R[k], k == 0 ? t1 * 1.4f : t1 / (1.f + 0.45f * (float)k),
                     BELL_A[k] * 0.09f * (k < 2 ? 1.f : (0.15f + te * 0.9f) * (0.3f + 1.2f * e->vel * e->vel)));
        e->env = 1.f;
    } else if (chip == MM_ENG_TABOR) {
        e->sweep = 0.5f + 0.4f * e->vel;
        e->env = 1.f;
        e->vph = 1.f;                                   /* (the snare string's envelope) */
        e->ph = 0.f;
    }
}

/* the sustained instruments' envelope, a sample: attack (linear), decay to sustain, release (exponential) */
static float env_step(mm_eng_t *e, const int16_t *p, int gate, float ka, float kd, float kr, float sus)
{
    if (!gate)
        e->stage = 3;
    else if (e->stage == 3)                             /* the gate back after a hard restart: the attack again (a key
                                                         * struck while its last note sounded was silent, 1.0.0) */
        e->stage = 0;
    switch (e->stage) {
    case 0: e->env += ka; if (e->env >= 1.f) e->env = 1.f, e->stage = 1; break;
    case 1: e->env = sus + (e->env - sus) * kd; if (e->env - sus < 0.001f) e->stage = 2; break;
    case 2: e->env = sus; break;
    default: e->env *= kr; break;
    }
    (void)p;
    return e->env;
}

int mm_eng_render(mm_eng_t *e, const int16_t *p, float semis, int gate, int32_t *out, int n)
{
    const float tone = val1(p, QD_QP_PW1), air = val1(p, QD_QP_PW2), body = val1(p, QD_QP_PW3);
    const float atk = ATK_MS[val15(p, QD_QP_EATK)] * 0.001f * e->vatk, dec = ATK_MS[val15(p, QD_QP_EDEC)] * 0.003f;
    const float rel = ATK_MS[val15(p, QD_QP_EREL)] * 0.003f, sus = (float)val15(p, QD_QP_ESUS) * (1.f / 15.f);
    const float ka = DT / (atk > 0.001f ? atk : 0.001f), kd = decay_of(dec), kr = decay_of(rel > 0.004f ? rel : 0.004f);
    const float gain = 9000.f * e->vlvl;
    float te = tone * (0.55f + 0.45f * e->vel) + e->vtone, hz;
    int i, k, alive = 1;
    te = te < 0.f ? 0.f : te > 1.f ? 1.f : te;
    semis += e->vdet * 0.01f + (float)p[QD_QP_C1] + (float)(p[QD_QP_F1] - 64) * (1.f / 64.f);

    switch (e->eng) {
    case MM_ENG_SHAWM: {                                /* a double reed: a scoop up into the note, a slow vibrato */
        const float scoop = -0.4f * ex2f(-e->t * 36.f), vd = (0.05f + body * 0.3f) * (e->t < 0.45f ? e->t / 0.45f : 1.f);
        const float fl = svf_f(500.f + te * 3000.f + e->vel * e->vel * 4500.f), ff = svf_f(1350.f), q = 0.35f;
        const float edge = 0.3f + 1.1f * e->vel;
        float vib;
        e->vph += 5.3f * DT * (float)n;
        if (e->vph >= 1.f) e->vph -= 1.f;
        vib = sin_turn(e->vph) * vd;
        hz = hz_of(semis + scoop + vib);
        for (i = 0; i < n; i++) {
            const float dtp = hz * DT;
            float saw, sq, x, en;
            e->ph += dtp;
            if (e->ph >= 1.f) e->ph -= 1.f;
            saw = 2.f * e->ph - 1.f - blep(e->ph, dtp);
            sq = (e->ph < 0.5f ? 1.f : -1.f) + blep(e->ph, dtp) - blep(e->ph < 0.5f ? e->ph + 0.5f : e->ph - 0.5f, dtp);
            x = 0.55f * saw + 0.45f * sq + noise(e) * air * 0.25f;
            e->s1 += fl * e->b1;                        /* the reed's edge: a lowpass */
            e->b1 += fl * (x - e->s1 - 0.7f * e->b1);
            e->s2 += ff * e->b2;                        /* the bell of the horn: a formant */
            e->b2 += ff * (e->s1 - e->s2 - q * e->b2);
            en = env_step(e, p, gate, ka, kd, kr, sus);
            out[i] += (int32_t)((e->s1 * 0.6f + e->b2 * 0.6f * edge + (x - e->s1) * 0.25f * e->vel) * en * gain);
        }
        alive = gate || e->env > 0.0005f;
        break;
    }
    case MM_ENG_HURDY: {                                /* the wheel: a bowed melody, a drone, the dog's buzz */
        const float fl = svf_f(900.f + te * 2500.f + e->vel * e->vel * 5000.f), fb = svf_f(2600.f), drone = body * 0.55f;
        const float hz2 = hz_of(semis - 12.f);
        hz = hz_of(semis);
        for (i = 0; i < n; i++) {
            const float dtp = hz * DT, dt2 = hz2 * DT, tt = e->t + (float)i * DT;
            float x, en, dog, rosin;
            e->ph += dtp;
            if (e->ph >= 1.f) e->ph -= 1.f;
            e->ph2 += dt2;
            if (e->ph2 >= 1.f) e->ph2 -= 1.f;
            rosin = 1.f + noise(e) * 0.04f;
            x = (2.f * e->ph - 1.f - blep(e->ph, dtp)) * rosin + drone * (2.f * e->ph2 - 1.f - blep(e->ph2, dt2));
            e->s1 += fl * e->b1;
            e->b1 += fl * (x - e->s1 - 0.9f * e->b1);
            /* the dog: a rattle at the wheel's speed, hard on the stroke, light while held */
            dog = sin_turn(tt * 34.f - (float)(int)(tt * 34.f)) > 0.f ? (tt < 0.14f ? 1.f : air * 0.5f) : 0.f;
            e->s2 += fb * e->b2;
            e->b2 += fb * (noise(e) * 0.6f + (e->ph < 0.5f ? 0.4f : -0.4f) - e->s2 - 0.4f * e->b2);
            en = env_step(e, p, gate, ka, kd, kr, sus);
            out[i] += (int32_t)((e->s1 * 0.75f + e->b2 * dog * (0.3f + air * 0.5f)) * en * gain);
        }
        alive = gate || e->env > 0.0005f;
        break;
    }
    case MM_ENG_PSALTERY:
    case MM_ENG_BELLS: {                                /* struck: the partials ring; a release damps them */
        const float damp = gate ? 1.f : kr;
        float level = 0.f, fh = svf_f(4000.f);
        hz = hz_of(semis);
        for (k = 0; k < MM_NP; k++)
            ring_tune(e, k, hz * (e->eng == MM_ENG_BELLS ? BELL_R[k] : psal_ratio(k + 1)));
        for (i = 0; i < n; i++) {
            float y = 0.f, click;
            for (k = 0; k < MM_NP; k++) {
                const float yk = e->rg[k] * e->r1[k] - e->rd[k] * e->rd[k] * e->r2[k];
                e->r2[k] = e->r1[k] * damp, e->r1[k] = yk * damp;
                y += yk;
            }
            click = noise(e) * e->nz;                   /* the pick or the hammer */
            e->nz *= 0.993f;
            e->s1 += fh * e->b1;
            e->b1 += fh * (click - e->s1 - 1.2f * e->b1);
            y = y * 0.55f + (click - e->s1) * 0.5f;
            out[i] += (int32_t)(y * gain);
            level += y < 0.f ? -y : y;
        }
        alive = e->t < 0.05f || level > 0.0003f * (float)n;
        break;
    }
    case MM_ENG_TABOR: {                                /* the drum: the head's thump falling in pitch, the snare string */
        const float f0 = hz_of(semis - 12.f), kb = decay_of(0.12f + body * 0.5f), ks = decay_of(0.10f + air * 0.12f);
        const float fs = svf_f(2800.f + te * 3000.f), damp = gate ? 1.f : kr;
        float level = 0.f;
        for (i = 0; i < n; i++) {
            const float f = f0 * (1.f + e->sweep);
            float head, sn;
            e->sweep *= 0.9992f;
            e->ph += f * DT;
            if (e->ph >= 1.f) e->ph -= 1.f;
            e->env *= kb * damp;
            head = sin_turn(e->ph) * e->env;
            e->vph *= ks * damp;                        /* (the snare's own decay) */
            e->s2 += fs * e->b2;
            e->b2 += fs * (noise(e) - e->s2 - 0.8f * e->b2);
            sn = e->b2 * e->vph * air * (0.5f + 0.5f * e->vel) * (head > 0.f ? 1.f : 0.55f);   /* it rattles on the head */
            out[i] += (int32_t)((head * (0.8f + 0.2f * te) + sn * 0.9f + noise(e) * e->nz * 0.25f) * gain * 1.3f);
            e->nz *= 0.97f;
            level += (head < 0.f ? -head : head) + (sn < 0.f ? -sn : sn);
        }
        alive = e->t < 0.05f || level > 0.0003f * (float)n;
        break;
    }
    default:
        alive = 0;
        break;
    }
    e->t += (float)n * DT;
    return alive;
}
