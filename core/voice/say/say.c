/* SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
 * distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/. */
/* MM SOUNDS: SAY (say.h). The speech engine the base carried (SAM) is out: it had no licence. Until the formant chant
 * (PLAN.md, phase 4) renders words here, SAY keeps its whole interface and its words' names, and renders nothing: a
 * patch's word (its SAY or its WORD) is silence, and THE VOICE's lines are not spoken. The keys and the random words
 * stay as they were, so patches, projects and the screens are unchanged. */
#include <string.h>
#include "say.h"
#include "quad_voice.h"
#include "names.h"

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
    int32_t v[5];
    uint32_t h = 2166136261u;
    int k;
    if (say > 0)
        v[0] = 1000 + say;
    else if (w >= 1 && w <= qd_vox_nwords())
        v[0] = w;
    else
        return 0;
    v[1] = p[QD_QP_SSPD], v[2] = p[QD_QP_SPIT], v[3] = p[QD_QP_STHR], v[4] = p[QD_QP_SMTH];
    for (k = 0; k < 5; k++)
        h = (h ^ (uint32_t)v[k]) * 16777619u;
    return h ? h : 1u;
}

/* nothing is rendered: no word is cached, none is wanted */
const uint8_t *qd_say_get(uint32_t key, uint32_t *len) { (void)key; *len = 0; return 0; }
int qd_say_want(const int16_t *p) { (void)p; return 0; }
int qd_say_touch(const int16_t *p) { (void)p; return 0; }
void qd_say_pass(void) {}
void qd_say_reset(void) {}

/* THE VOICE: silent */
uint32_t qd_ann_count;                                  /* (the lines said: the tests, the stats) */
int qd_ann_say(const char *text, int voice, int level) { (void)text; (void)voice; (void)level; return 0; }
void qd_ann_stop(void) {}
int qd_ann_busy(void) { return 0; }
void qd_ann_mix(int32_t *l, int32_t *r, int n) { (void)l; (void)r; (void)n; }
