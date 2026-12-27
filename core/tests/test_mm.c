/* SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
 * distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/. */
/* MM SOUNDS: the medieval instruments (core/voice/quad/mm_engines.c), heard through a real voice:
 *   - each one sounds, at about the SID's level, and stops after its key is let go
 *   - the pitched ones are in tune (the fundamental measured by autocorrelation)
 *   - natural: two notes alike differ a little (tuning, level, timbre), the same seed is the same note
 *   - the force is in the timbre: a hard note is brighter, not only louder
 *   - struck again: a key struck while its last note is held, or still ringing, sounds again (a drone in the sequencer)
 *   - the cost of a voice against the SID's (the same build: the ratio is what counts)
 *   - the chant: every word sung within its cap; a word starts and ends with no step (the 6581's volume register)
 * Writes each instrument to OUT/mm-<name>.wav (a phrase) when OUT is given.
 *   build/test_mm [OUT]                                                        (make -C tools build/test_mm) */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "quad_voice.h"
#include "say.h"
#include "../qd_config.h"

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("  FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

#define SRATE 44100
#define BLKN QD_QUAD_CTL
static qd_quad_owner_t own;
static qd_quad_voice_t vc;
static int16_t patch[QD_QUAD_NP];

static void setup(int chip, int tone, int air, int body)
{
    qd_quad_preset_patch(0, patch);                     /* INIT, then the instrument */
    patch[QD_QP_CHIP] = (int16_t)chip;
    patch[QD_QP_PW1] = (int16_t)tone, patch[QD_QP_PW2] = (int16_t)air, patch[QD_QP_PW3] = (int16_t)body;
    patch[QD_QP_EATK] = chip == MM_ENG_SHAWM ? 3 : 0;
    patch[QD_QP_EDEC] = 6, patch[QD_QP_ESUS] = 12, patch[QD_QP_EREL] = 4;
    qd_quad_owner_init(&own);
    own.quad_patch = patch;
    qd_quad_voice_init(&vc, 0);
}

/* a note: held for hold samples, then let go; up to total samples into buf (float, -1..1 of full scale) */
static int render_note(int note, int vel, int hold, int total, float *buf)
{
    int32_t b[BLKN];
    int n = 0, i, ended = -1;
    qd_quad_voice_start(&vc, patch, &own, note, vel);
    while (n < total) {
        memset(b, 0, sizeof b);
        if (n >= hold && vc.gate)
            qd_quad_voice_release(&vc);
        qd_quad_owner_block(&own);
        qd_quad_voice_render(&vc, b);
        for (i = 0; i < BLKN && n < total; i++, n++)
            buf[n] = (float)b[i] / 32768.f;
        if (!vc.active && ended < 0)
            ended = n;
    }
    return ended;
}

static float rms(const float *b, int a, int e)
{
    double s = 0.;
    int i;
    for (i = a; i < e; i++)
        s += (double)b[i] * b[i];
    return (float)sqrt(s / (double)(e - a > 0 ? e - a : 1));
}
/* the brightness: the mean size of the sample-to-sample steps against the signal's (a spectral centroid's stand-in) */
static float bright(const float *b, int a, int e)
{
    double d = 0., s = 0.;
    int i;
    for (i = a + 1; i < e; i++)
        d += fabs((double)b[i] - b[i - 1]), s += fabs((double)b[i]);
    return (float)(d / (s > 1e-9 ? s : 1e-9));
}
/* the fundamental (Hz) by autocorrelation over a window, between lo and hi Hz */
static float pitch_of(const float *b, int a, int len, float lo, float hi)
{
    int lag, best = 0;
    double bv = -1e30;
    static double S[2048];
    int lag0 = (int)(SRATE / hi), lag1 = (int)(SRATE / lo);
    for (lag = lag0; lag <= lag1; lag++) {
        double s = 0.;
        int i;
        for (i = 0; i < len; i++)
            s += (double)b[a + i] * b[a + i + lag];
        S[lag] = s;
        if (s > bv)
            bv = s;
    }
    for (lag = lag0 + 1; lag < lag1; lag++)             /* the first peak near the highest: the period, not a multiple */
        if (S[lag] >= 0.9 * bv && S[lag] >= S[lag - 1] && S[lag] >= S[lag + 1]) {
            best = lag;
            break;
        }
    if (best > 1) {                                     /* (a parabola through the peak: a fraction of a sample) */
        double s0 = 0., s1 = 0., s2 = 0.;
        int i;
        for (i = 0; i < len; i++)
            s0 += (double)b[a + i] * b[a + i + best - 1], s1 += (double)b[a + i] * b[a + i + best],
            s2 += (double)b[a + i] * b[a + i + best + 1];
        {
            const double den = s0 - 2. * s1 + s2, off = den != 0. ? 0.5 * (s0 - s2) / den : 0.;
            return (float)(SRATE / ((double)best + off));
        }
    }
    return 0.f;
}
static float cents(float f, float ref) { return 1200.f * log2f(f / ref); }
static float hz(int note) { return 440.f * powf(2.f, (float)(note - 69) / 12.f); }

static void wav(const char *dir, const char *name, const float *b, int n)
{
    char path[512];
    FILE *f;
    int i;
    uint32_t sz = (uint32_t)n * 2u;
    snprintf(path, sizeof path, "%s/mm-%s.wav", dir, name);
    if (!(f = fopen(path, "wb")))
        return;
    fwrite("RIFF", 1, 4, f);
    { uint32_t v = 36 + sz; fwrite(&v, 4, 1, f); }
    fwrite("WAVEfmt ", 1, 8, f);
    { uint32_t v = 16; uint16_t a = 1, c = 1, ba = 2, bits = 16; uint32_t r = SRATE, br = SRATE * 2;
      fwrite(&v, 4, 1, f); fwrite(&a, 2, 1, f); fwrite(&c, 2, 1, f); fwrite(&r, 4, 1, f); fwrite(&br, 4, 1, f);
      fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f); }
    fwrite("data", 1, 4, f);
    fwrite(&sz, 4, 1, f);
    for (i = 0; i < n; i++) {
        float x = b[i] * 1.6f;                          /* (a voice's level: a little gain for listening) */
        int16_t s = (int16_t)(x > 1.f ? 32767 : x < -1.f ? -32767 : (int)(x * 32767.f));
        fwrite(&s, 2, 1, f);
    }
    fclose(f);
}

#define TOTAL (SRATE * 3)
static float A[TOTAL], B[TOTAL];

int main(int argc, char **argv)
{
    static const struct { int chip; const char *name; int pitched, tone, air, body; } I[] = {
        {MM_ENG_SHAWM, "shawm", 1, 70, 30, 50}, {MM_ENG_HURDY, "hurdy", 1, 60, 50, 60},
        {MM_ENG_PSALTERY, "psaltery", 1, 70, 40, 50}, {MM_ENG_BELLS, "bells", 0, 60, 30, 60},
        {MM_ENG_TABOR, "tabor", 0, 60, 70, 40}};
    const char *out = argc > 1 ? argv[1] : 0;
    float sid_rms;
    int k;

    setup(0, 64, 64, 64);                               /* the SID's INIT, the level to match */
    patch[QD_QP_CHIP] = 0;
    render_note(57, 100, SRATE / 2, SRATE, A);
    sid_rms = rms(A, 2000, SRATE / 2);
    printf("  the SID's INIT: rms %.3f\n", sid_rms);

    for (k = 0; k < (int)(sizeof I / sizeof I[0]); k++) {
        const int note = I[k].chip == MM_ENG_BELLS ? 72 : 57;
        float r, r_soft, r_hard, b_soft, b_hard, f, f2, lvl_a, lvl_b;
        int ended, same;
        setup(I[k].chip, I[k].tone, I[k].air, I[k].body);
        ended = render_note(note, 100, SRATE / 2, TOTAL, A);
        r = rms(A, 2000, I[k].chip == MM_ENG_TABOR ? SRATE / 8 : SRATE / 2);   /* (a drum: its stroke) */
        CHECK(r > sid_rms * 0.25f && r < sid_rms * 4.f, "%s sounds at about the SID's level (rms %.3f, the SID %.3f)",
              I[k].name, r, sid_rms);
        CHECK(ended > SRATE / 2 && ended < TOTAL, "%s stops after its key is let go (at %.2f s)", I[k].name,
              (float)ended / SRATE);
        if (I[k].pitched) {
            if (I[k].chip == MM_ENG_HURDY) {            /* (its drone an octave down: tuned with the drone off) */
                setup(I[k].chip, I[k].tone, I[k].air, 0);
                render_note(note, 100, SRATE / 2, TOTAL, A);
            }
            f = pitch_of(A, SRATE / 4, 4096, 80.f, 1000.f);
            CHECK(fabsf(cents(f, hz(note))) < 25.f, "%s is in tune: %.1f Hz for %.1f (%+.0f cents)", I[k].name, f,
                  hz(note), cents(f, hz(note)));
        }
        /* natural: the next note alike is a little different; the same seed again is the same */
        setup(I[k].chip, I[k].tone, I[k].air, I[k].body);
        render_note(note, 100, SRATE / 2, SRATE, A);
        lvl_a = rms(A, 2000, SRATE / 4);
        render_note(note, 100, SRATE / 2, SRATE, B);    /* (the owner's count moved on: another seed) */
        lvl_b = rms(B, 2000, SRATE / 4);
        same = !memcmp(A, B, sizeof(float) * SRATE);
        CHECK(!same && fabsf(lvl_a - lvl_b) > 0.0002f, "%s: two notes alike are not identical (rms %.4f, %.4f)",
              I[k].name, lvl_a, lvl_b);
        if (I[k].pitched) {
            f = pitch_of(A, SRATE / 4, 4096, 80.f, 1000.f), f2 = pitch_of(B, SRATE / 4, 4096, 80.f, 1000.f);
            CHECK(fabsf(cents(f, f2)) > 0.3f && fabsf(cents(f, f2)) < 12.f, "%s: their tuning differs a little "
                  "(%.1f cents)", I[k].name, cents(f, f2));
        }
        setup(I[k].chip, I[k].tone, I[k].air, I[k].body);
        render_note(note, 100, SRATE / 2, SRATE, A);
        setup(I[k].chip, I[k].tone, I[k].air, I[k].body);
        render_note(note, 100, SRATE / 2, SRATE, B);
        CHECK(!memcmp(A, B, sizeof(float) * SRATE), "%s: the same seed is the same note", I[k].name);
        /* the force is in the timbre */
        setup(I[k].chip, I[k].tone, I[k].air, I[k].body);
        render_note(note, 30, SRATE / 2, SRATE, A);
        setup(I[k].chip, I[k].tone, I[k].air, I[k].body);
        render_note(note, 127, SRATE / 2, SRATE, B);
        r_soft = rms(A, 1000, SRATE / 4), r_hard = rms(B, 1000, SRATE / 4);
        b_soft = bright(A, 1000, SRATE / 4), b_hard = bright(B, 1000, SRATE / 4);
        CHECK(b_hard > b_soft * 1.03f, "%s: a hard note is brighter (%.3f against %.3f), and louder (%.3f against %.3f)",
              I[k].name, b_hard, b_soft, r_hard, r_soft);
        /* struck again while it sounds: six strikes on one voice, the key held, then let go and still ringing, with
         * the hard restart (the gate off for a few blocks) and without; each as loud as the first, near enough */
        {
            int hr, held, j, over;
            for (hr = 0; hr <= 2; hr += 2)
                for (held = 0; held < 2; held++) {
                    float first = 0.f, least = 1e9f;
                    over = 0;
                    setup(I[k].chip, I[k].tone, I[k].air, I[k].body);
                    patch[QD_QP_HR] = (int16_t)hr, patch[QD_QP_EREL] = 9;
                    for (j = 0; j < 6; j++) {
                        const int was = vc.active;
                        render_note(note, 100, held ? SRATE : SRATE / 4, SRATE / 4 + SRATE / 50, A);
                        r = rms(A, SRATE / 50, SRATE / 4);
                        if (!j) first = r;
                        else least = r < least ? r : least, over += was != 0;
                    }
                    if (I[k].chip == MM_ENG_SHAWM || I[k].chip == MM_ENG_HURDY)   /* (the struck ones may have rung out) */
                        CHECK(over == 5, "%s: every strike came while the voice still sounded (%d of 5)", I[k].name, over);
                    CHECK(least > first * 0.5f, "%s struck again while %s sounds again (HR %d: the quietest %.4f, the first "
                          "%.4f)", I[k].name, held ? "held" : "ringing", hr, least, first);
                }
        }
        if (out) {                                      /* a phrase: up and down a mode, the force varying */
            static const int PH[8] = {0, 2, 3, 5, 7, 5, 3, 0};
            static float W[SRATE * 6];
            int j, at = 0;
            setup(I[k].chip, I[k].tone, I[k].air, I[k].body);
            memset(W, 0, sizeof W);
            for (j = 0; j < 8; j++) {
                render_note(note + PH[j], 70 + (j * 37) % 57, SRATE / 3, SRATE * 6 / 8, A);
                memcpy(W + at, A, sizeof(float) * (SRATE * 6 / 8));
                at += SRATE * 6 / 8;
            }
            wav(out, I[k].name, W, at);
        }
    }

    {   /* the cost: a voice's blocks against the SID's, in this build */
        static const int CH[6] = {0, MM_ENG_SHAWM, MM_ENG_HURDY, MM_ENG_PSALTERY, MM_ENG_BELLS, MM_ENG_TABOR};
        double t[6];
        int c;
        for (c = 0; c < 6; c++) {
            int32_t b[BLKN];
            clock_t t0;
            int j;
            setup(CH[c], 64, 64, 64);
            qd_quad_voice_start(&vc, patch, &own, 60, 100);
            t0 = clock();
            for (j = 0; j < 20000; j++) {
                memset(b, 0, sizeof b);
                qd_quad_owner_block(&own);
                if (!vc.active)
                    qd_quad_voice_start(&vc, patch, &own, 60, 100);
                qd_quad_voice_render(&vc, b);
            }
            t[c] = (double)(clock() - t0) / CLOCKS_PER_SEC;
        }
        printf("  cost against the SID's voice: shawm %.2f, hurdy %.2f, psaltery %.2f, bells %.2f, tabor %.2f\n",
               t[1] / t[0], t[2] / t[0], t[3] / t[0], t[4] / t[0], t[5] / t[0]);
        for (c = 1; c < 6; c++)
            CHECK(t[c] < t[0] * 1.5, "instrument %d costs no more than half again a SID voice (%.2f)", CH[c], t[c] / t[0]);
    }

    {   /* the chant: every word sung, within a second (the FM-1's longest), and a phrase of them to OUT */
        static const int PHRASE[] = {1, 2, 9, 10, 37, 23};   /* KYRIE ELEISON AMEN ALLELUIA DRACO REQUIEM */
        int16_t pp[QD_QUAD_NP];
        int w, ok = 1, longest = 0;
        uint32_t len = 0;
        qd_quad_preset_patch(0, pp);
        for (w = 1; w <= qd_vox_nwords(); w++) {
            const uint8_t *d;
            pp[QD_QP_SAY] = 0, pp[QD_QP_WORD] = (int16_t)w;
            qd_say_reset();
            qd_say_want(pp);
            d = qd_say_get(qd_say_key(pp), &len);
            if (!d || len < 1200u || len > QD_VOX_FS * QD_SAY_TENTHS / 10u) {
                ok = 0;
                printf("  %s: %u samples\n", qd_vox_word_name(w), (unsigned)len);
            }
            if ((int)len > longest)
                longest = (int)len;
        }
        CHECK(ok, "the chant sings all %d words, each within its cap (%d tenths here; the FM-1 sings them faster to fit 10; the longest %.2f s)", qd_vox_nwords(),
              QD_SAY_TENTHS, (float)longest / QD_VOX_FS);
        if (out) {
            static float W[QD_VOX_FS * 12];
            int k2, at = 0;
            uint32_t j;
            for (k2 = 0; k2 < (int)(sizeof PHRASE / sizeof PHRASE[0]); k2++) {
                const uint8_t *d;
                pp[QD_QP_WORD] = (int16_t)PHRASE[k2];
                pp[QD_QP_ROOT] = 60 + (k2 == 2 ? -2 : k2 == 4 ? 3 : 0);
                qd_say_reset();
                qd_say_want(pp);
                d = qd_say_get(qd_say_key(pp), &len);
                for (j = 0; d && j < len && at < QD_VOX_FS * 12; j++)
                    W[at++] = ((float)((j & 1u) ? d[j / 2u] & 15u : d[j / 2u] >> 4) - 8.f) / 8.f * 0.5f;
                for (j = 0; j < QD_VOX_FS / 4 && at < QD_VOX_FS * 12; j++)
                    W[at++] = 0.f;
            }
            {   /* (at 6 kHz: the WAV says so) */
                char path[512];
                FILE *f;
                uint32_t sz = (uint32_t)at * 2u, v32;
                uint16_t v16;
                snprintf(path, sizeof path, "%s/mm-chant.wav", out);
                if ((f = fopen(path, "wb"))) {
                    fwrite("RIFF", 1, 4, f); v32 = 36 + sz; fwrite(&v32, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
                    v32 = 16; fwrite(&v32, 4, 1, f); v16 = 1; fwrite(&v16, 2, 1, f); fwrite(&v16, 2, 1, f);
                    v32 = QD_VOX_FS; fwrite(&v32, 4, 1, f); v32 = QD_VOX_FS * 2; fwrite(&v32, 4, 1, f);
                    v16 = 2; fwrite(&v16, 2, 1, f); v16 = 16; fwrite(&v16, 2, 1, f);
                    fwrite("data", 1, 4, f); fwrite(&sz, 4, 1, f);
                    for (k2 = 0; k2 < at; k2++) { int16_t x = (int16_t)(W[k2] * 32000.f); fwrite(&x, 2, 1, f); }
                    fclose(f);
                }
            }
        }
    }
    {   /* the chant's word ends (and starts) with no step: the demo's MONK-BIRD (VOX alone on the 6581, whose mixer DC
         * the volume register scales), each word held past its end and let go before it. The largest second difference
         * from the word's last sample on (the silence after it, the voice's end) and the level over its first 2 ms (its
         * rest), against one 4-bit step of the register at the same gain (a thump was 7 or 15 of them: 2026-12-08) */
        static const int WD[] = {1, 2, 9, 10};          /* KYRIE ELEISON AMEN ALLELUIA */
        float step = 0.f;
        int k2, hold;
        for (k2 = 0; k2 < (int)(sizeof WD / sizeof WD[0]); k2++)
            for (hold = 0; hold < 2; hold++) {
                int32_t b[BLKN];
                int n = 0, i, vend = -1, vgone = -1;
                float worst = 0.f, first = 0.f;
                qd_quad_preset_patch(0, patch);
                patch[QD_QP_W1] = QD_SW_OFF, patch[QD_QP_WORD] = (int16_t)WD[k2], patch[QD_QP_ROOT] = 62;
                patch[QD_QP_EREL] = 0, patch[QD_QP_LEVEL] = 127;
                qd_say_reset();
                qd_say_want(patch);
                qd_quad_owner_init(&own);
                own.quad_patch = patch;
                qd_quad_voice_init(&vc, 0);
                qd_quad_voice_start(&vc, patch, &own, 62, 112);
                memset(A, 0, sizeof A);
                while (n < TOTAL) {
                    const int was = vc.vox.on;
                    memset(b, 0, sizeof b);
                    if (vc.gate && (hold ? n >= SRATE * 5 / 2 : n >= SRATE / 4))
                        qd_quad_voice_release(&vc);
                    qd_quad_owner_block(&own);
                    qd_quad_voice_render(&vc, b);
                    if (vend < 0 && was && !vc.vox.on)  /* (the word's last sample is in this block) */
                        vend = n;
                    for (i = 0; i < BLKN && n < TOTAL; i++, n++)
                        A[n] = (float)b[i] / 32768.f;
                    if (vgone < 0 && !vc.active)
                        vgone = n;
                }
                if (!step)                              /* one register step at this gain: the word's first move off
                                                         * its rest (a step passes the AC coupling whole) */
                    for (i = SRATE / 500; i < vend && !step; i++)
                        if (fabsf(A[i] - A[i - 1]) > 0.005f)
                            step = fabsf(A[i] - A[i - 1]);
                for (i = vend > 0 ? vend + BLKN : 1; i + 1 < TOTAL && vend > 0; i++) {
                    const float d = fabsf(A[i + 1] - 2.f * A[i] + A[i - 1]);
                    if (d > worst)
                        worst = d;
                }
                for (i = 0; i < SRATE / 500; i++)       /* (its start: the 6581's DC step ramped in by the voice's
                                                         * fade-in, so the level, not the second difference) */
                    if (fabsf(A[i]) > first)
                        first = fabsf(A[i]);
                if (!hold)
                    printf("  %s: after its end the largest second difference %.4f, the voice gone %.0f ms on; its "
                           "first 2 ms at most %.4f (a register step %.4f)\n", qd_vox_word_name(WD[k2]), worst,
                           (float)(vgone - vend) * 1000.f / SRATE, first, step);
                CHECK(vend > 0 && vgone > vend && worst < step * 0.25f && first < step * 0.5f,
                      "%s (%s): no step at the word's end (%.4f after it, to the voice's end at +%.0f ms) or start "
                      "(its first 2 ms at most %.4f), a register step %.4f", qd_vox_word_name(WD[k2]), hold ? "held" : "let go early", worst,
                      (float)(vgone - vend) * 1000.f / SRATE, first, step);
            }
    }
    printf("test_mm: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
