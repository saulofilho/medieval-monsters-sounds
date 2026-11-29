/* SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
 * distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/. */
/* The built-in demo: one song in four patterns (demo.c), made through the editing API so it is what the UI would
 * make. MM SOUNDS: an estampie at 108 BPM in D Dorian, two bars a pattern, on the medieval instruments:
 *
 *   A01  INTRO     the hurdy-gurdy's drone, the psaltery sparse, the bells, the chant: KYRIE .. ELEISON
 *   A02  ESTAMPIE  + the tabor and the nakers, the psaltery full, the shawm's tune (the A strain)
 *   A03  DUCTIA    the B strain, the chords turned round, a roll of ratchets on the last beat
 *   A04  FULL      the A strain again with everything, the chant ALLELUIA .. AMEN, the bells' fifth
 *
 * Played as a song: SEQ held + a pattern's key queues it, and it starts when the playing one ends. */
#pragma once
#include "model.h"
#include "pattern.h"

#ifdef __cplusplus
extern "C" {
#endif

#define QD_DEMO_N 4                     /* A01..A04 */
#define QD_DEMO_NSTEP 32                /* the steps of track 1 that lock a pool sound (two bars) */
void qd_demo_load(qd_project_t *pr);   /* patterns 0..3 written (the rest untouched) */
void qd_demo_pattern(qd_pattern_t *p, int k);   /* demo k (0..3) into p */
void qd_demo_model(qd_model_t *m);     /* the tracks' mix the demo was made in (levels, pans, sends) */
/* (2026-10-24) demo k's pool sound locks without making it: track 1's steps 1..32, each its sound (0 none; every one
 * on, its sound overridden; no other track locks one, no track sound has a source: test_persist checks) */
extern const uint8_t QD_DEMO_DRUMS[QD_DEMO_N][QD_DEMO_NSTEP];

#ifdef __cplusplus
}
#endif
