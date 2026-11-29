/* SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
 * distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/. */
/* The built-in demo (demo.h): one song in four patterns, the sounds made here on INIT.
 *
 * MM SOUNDS: an estampie at 108 BPM in D Dorian, two bars a pattern, played by the medieval instruments
 * (mm_engines.h) and the chant (say.c): the tabor and the nakers on track 1, the hurdy-gurdy's drone, the psaltery,
 * the shawm's tune, the Monk-Bird's words and the bells. No pool sound is locked (QD_DEMO_DRUMS all 0): the drums are
 * track 1's own TABOR, its nakers higher notes with their own BODY locked. Every part leans a little off the grid
 * (micro-timing), its force moving from note to note: players, not a machine. The mix is qd_demo_model. */
#include <string.h>

#include "demo.h"
#include "sounds.h"

typedef struct { uint8_t id; int16_t v; } kv;
typedef char kv_id_fits[QD_QUAD_NP <= 255 ? 1 : -1];
#define LF(k, f) QD_QP_LFO(k, QD_QL_##f)
#define END {255, 0}
#define FENV(d) {QD_QP_MOD(0, QD_QM_SRC), QD_MS_FENV}, {QD_QP_MOD(0, QD_QM_DST), QD_D_CUT}, {QD_QP_MOD(0, QD_QM_DEPTH), d}

enum { INTRO, ESTAMPIE, DUCTIA, FULL };
enum { L8 = 0, L4 = 1, L2 = 2, L34 = 3, L1 = 4, L15 = 5, LS2 = 6, LS3 = 7, LS4 = 8, LS6 = 9, LS8 = 10 };

#define INSTR(c, t, a, b) {QD_QP_CHIP, MM_ENG_##c}, {QD_QP_PW1, t}, {QD_QP_PW2, a}, {QD_QP_PW3, b}
static const kv TABOR[] = {INSTR(TABOR, 60, 70, 40), {QD_QP_EATK, 0}, {QD_QP_EREL, 4}, {QD_QP_LEVEL, 127}, END};
static const kv HURDY[] = {INSTR(HURDY, 55, 55, 90), {QD_QP_EATK, 2}, {QD_QP_EDEC, 6}, {QD_QP_ESUS, 13},
                           {QD_QP_EREL, 6}, {QD_QP_VMODE, 1}, {QD_QP_LEVEL, 106}, END};
static const kv PSALT[] = {INSTR(PSALTERY, 72, 40, 55), {QD_QP_EATK, 0}, {QD_QP_EREL, 6}, {QD_QP_LEVEL, 118}, END};
static const kv SHAWM[] = {INSTR(SHAWM, 68, 30, 45), {QD_QP_EATK, 3}, {QD_QP_EDEC, 6}, {QD_QP_ESUS, 12},
                           {QD_QP_EREL, 4}, {QD_QP_VMODE, 1}, {QD_QP_LEVEL, 120}, END};
static const kv BELLS[] = {INSTR(BELLS, 58, 30, 80), {QD_QP_EATK, 0}, {QD_QP_EREL, 9}, {QD_QP_LEVEL, 112}, END};
/* the words: the chant (VOX, the SID's oscillators off), KYRIE; the others a lock on WORD */
static const kv CHANT[] = {{QD_QP_W1, QD_SW_OFF}, {QD_QP_WORD, 1}, {QD_QP_ROOT, 62}, {QD_QP_EREL, 0},
                           {QD_QP_LEVEL, 127}, END};
#undef INSTR
#define W_ELEISON 2
#define W_AMEN 9
#define W_ALLELUIA 10

static void patch(qd_tsound_t *s, const char *name, const kv *k)
{
    memset(s, 0, sizeof *s);
    qd_quad_preset_patch(0, s->patch);                  /* INIT */
    for (; k->id != 255; k++)
        s->patch[k->id] = k->v;
    strncpy(s->name, name, sizeof s->name - 1);
}

/* players lean: a step's micro-timing from a fixed table (-3..+3 of 24ths), never the same twice in a bar */
static const int8_t LEAN[16] = {0, 2, -1, 1, -2, 1, 0, 3, -1, 2, -2, 0, 1, -1, 2, -3};
static void note(qd_pattern_t *p, int t, int s, int n, int vel, int len)
{
    const uint8_t x = (uint8_t)n;
    qd_step_on(p, t, s);
    qd_step_set_notes(p, t, s, &x, 1);
    qd_step_set_vel(p, t, s, vel);
    qd_step_set_len(p, t, s, len);
    if (s % 16)                                         /* (the downbeat stays where it is) */
        qd_step_set_micro(p, t, s, LEAN[(s + t * 5) & 15]);
}

void qd_demo_pattern(qd_pattern_t *p, int kind)
{
    /* the tune: (step, note, length), two bars; the A strain and the B strain */
    static const uint8_t TUNE_A[][3] = {{0, 69, LS2}, {2, 67, LS2}, {4, 69, L1}, {5, 71, L1}, {6, 72, LS2},
                                        {8, 71, LS2}, {10, 69, LS2}, {12, 67, LS2}, {14, 65, LS2}, {16, 64, LS2},
                                        {18, 65, LS2}, {20, 67, LS2}, {22, 69, LS2}, {24, 67, LS3}, {27, 65, L1},
                                        {28, 64, LS2}, {30, 62, LS2}};
    static const uint8_t TUNE_B[][3] = {{0, 62, LS2}, {2, 64, L1}, {3, 65, L1}, {4, 67, LS2}, {6, 69, LS2},
                                        {8, 74, LS2}, {10, 72, LS2}, {12, 71, LS2}, {14, 69, LS2}, {16, 67, LS2},
                                        {18, 69, LS2}, {20, 65, LS2}, {22, 64, LS2}, {24, 62, LS8}};
    /* the tabor's bar: (step, low 0 / nakers 1, force) */
    static const uint8_t TAB[][3] = {{0, 0, 124}, {3, 0, 84}, {6, 0, 104}, {8, 1, 96}, {10, 0, 100}, {12, 1, 90},
                                     {14, 1, 78}};
    static const uint8_t CHORD[2][3] = {{62, 65, 69}, {60, 64, 67}};   /* Dm, C */
    static const uint8_t PS[6] = {2, 5, 7, 10, 13, 15};
    int s, t, k;

    qd_pat_init(p);
    if (kind < 0 || kind >= QD_DEMO_N)
        return;
    p->bpm = 108;
    p->swing = 50;
    p->master = 32;
    for (t = 0; t < 5; t++)
        qd_track_set_length(p, t, 32);
    qd_tset_set_rate(&p->trk[5], QD_RATE_1_4);
    qd_track_set_length(p, 5, 8);

    /* 1 TABOR: the drum and the nakers (a higher note, a shorter BODY), rolls into the full song */
    patch(&p->snd[0], "TABOR", TABOR);
    if (kind != INTRO)
        for (k = 0; k < 2; k++)
            for (s = 0; s < (int)(sizeof TAB / sizeof TAB[0]); s++) {
                const int at = k * 16 + TAB[s][0], nak = TAB[s][1];
                note(p, 0, at, nak ? 69 : 57, TAB[s][2] - (k ? 6 : 0), L2);
                if (nak)
                    qd_lock_set(p, 0, at, QD_QP_PW3, 15);
            }
    if (kind == DUCTIA) {                               /* the roll into the full song: ratchets on the last beat */
        for (s = 28; s < 32; s++) {
            note(p, 0, s, 57 + (s - 28) * 2, 100 + (s - 28) * 6, L2);
            qd_step_set_ratchet(p, 0, s, s >= 30 ? 3 : 2, QD_RAMP_UP);
        }
    }
    p->trk[0].limit = 3;

    /* 2 HURDY: the drone on D, a stroke on each half bar (the dog buzzes on it) */
    patch(&p->snd[1], "HURDY DRONE", HURDY);
    for (s = 0; s < 32; s += 8)
        note(p, 1, s, 50, s % 16 ? 88 : 112, LS8);
    p->trk[1].limit = 1;

    /* 3 PSALTERY: the chord's notes between the beats */
    patch(&p->snd[2], "PSALTERY", PSALT);
    for (k = 0; k < 2; k++)
        for (s = 0; s < 6; s++) {
            const uint8_t *c = CHORD[kind == DUCTIA ? 1 - k : k];
            if (kind == INTRO && s % 2)                 /* (the intro: half of them) */
                continue;
            note(p, 2, k * 16 + PS[s], c[s % 3] + (s > 2 ? 12 : 0), 70 + (s * 13) % 40, L1);
        }
    p->trk[2].limit = 1;

    /* 4 SHAWM: the tune, the A strain; the DUCTIA the B strain; the FULL song the A strain an octave's edge higher */
    patch(&p->snd[3], "SHAWM", SHAWM);
    if (kind != INTRO) {
        const int b = kind == DUCTIA;
        const int n = b ? (int)(sizeof TUNE_B / sizeof TUNE_B[0]) : (int)(sizeof TUNE_A / sizeof TUNE_A[0]);
        for (s = 0; s < n; s++) {
            const uint8_t *e = b ? TUNE_B[s] : TUNE_A[s];
            note(p, 3, e[0], e[1], (e[0] % 8 == 0 ? 112 : 90) + (s * 7) % 14, e[2]);
        }
    }
    p->trk[3].limit = 1;

    /* 5 CHANT: KYRIE .. ELEISON; the FULL song ALLELUIA .. AMEN */
    patch(&p->snd[4], "MONK-BIRD", CHANT);
    note(p, 4, 0, 62, 112, LS8);
    note(p, 4, 16, kind == FULL ? 62 : 60, 108, LS8);
    if (kind == FULL) {
        qd_lock_set(p, 4, 0, QD_QP_WORD, W_ALLELUIA);
        qd_lock_set(p, 4, 16, QD_QP_WORD, W_AMEN);
    } else {
        qd_lock_set(p, 4, 16, QD_QP_WORD, W_ELEISON);
    }
    p->trk[4].limit = 1;

    /* 6 BELLS: a quarter a step, eight steps: the bell on the bars' ones (and the fifth between, in the FULL song) */
    patch(&p->snd[5], "BELLS", BELLS);
    note(p, 5, 0, 74, 108, L1);
    note(p, 5, 4, kind == FULL ? 69 : 74, 92, L1);
    if (kind == FULL || kind == INTRO)
        note(p, 5, 6, 81, 70, L1);
    p->trk[5].limit = 1;
    p->used = 1;
}

/* the mix the song was made in: a stone room on everything, the players spread across it, the chant and the bells
 * furthest back */
void qd_demo_model(qd_model_t *m)
{
    static const struct { uint8_t level, chorus, delay, reverb, crush, robot, tv; int8_t pan; } M[6] = {
        {122, 0, 0, 30, 0, 0, 0, 6},                    /* TABOR */
        {108, 10, 0, 40, 0, 0, 0, -22},                 /* HURDY */
        {116, 0, 30, 45, 0, 0, 0, 20},                  /* PSALTERY */
        {120, 8, 20, 40, 0, 0, 0, -6},                  /* SHAWM */
        {124, 18, 30, 70, 0, 0, 0, 0},                  /* CHANT */
        {104, 0, 20, 75, 0, 0, 0, 12},                  /* BELLS */
    };
    int t;
    for (t = 0; t < 6 && t < QD_NTRACK; t++) {
        qd_mix_track_t *x = &m->t[t].mix;
        x->level = M[t].level, x->pan = M[t].pan;
        x->chorus = M[t].chorus, x->delay = M[t].delay, x->reverb = M[t].reverb;
        x->room[0] = M[t].crush, x->room[1] = M[t].robot, x->room[4] = M[t].tv;
    }
}

const uint8_t QD_DEMO_DRUMS[QD_DEMO_N][QD_DEMO_NSTEP] = {{0}, {0}, {0}, {0}};   /* (no pool sound locked) */

void qd_demo_load(qd_project_t *pr)
{
    int k;
    pr->demo = 1;                                       /* (P2.1: the patterns' defaults are the demos) */
    for (k = 0; k < QD_DEMO_N; k++) {
#if QD_PAT_RAM < QD_NPAT
        if (!qd_proj_resident(pr, k)) {                 /* (out of RAM: its default is the demo now; a record in the
                                                         * store still wins when it is read in) */
            pr->pat_used[k] = 1;
            continue;
        }
#endif
        qd_demo_pattern(qd_proj_pat(pr, k), k);
    }
}
