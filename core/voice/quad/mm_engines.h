/* SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
 * distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/. */
/* MM SOUNDS: the medieval instruments. A patch's CHIP picks its sound: 0 and 1 the SID (6581, 8580), 2.. one of these,
 * rendered in the SID's place (the rest of the voice, its envelope's times, velocity, pitch, LFOs, CRUSH, LEVEL, the
 * sends, stays the same). Float DSP, no delay lines (the pool has no room for them): oscillators, two-pole
 * resonators and state-variable filters. Every note is a little different, as a player's: its tuning, its loudness,
 * its attack and its timbre move by a seeded amount (the same seed, the same note: the tests can hear it), and the
 * velocity changes the timbre, not only the level.
 *
 * What a patch's values mean on an instrument (the SID's own are kept on the SID):
 *   PW 1 (TONE)    the brightness: the reed's edge, the pluck's place, the bells' upper partials, the drum's head
 *   PW 2 (AIR)     the breath and the noise: the reed's air, the wheel's rosin, the strike's click, the snare
 *   PW 3 (BODY)    the hurdy's drone level, the shawm's vibrato, the psaltery's and bells' ring, the drum's depth
 *   ATK DEC SUS REL  the envelope (0..15, the SID's times); a struck instrument rings by itself: REL its damping
 *   COARSE 1, FINE 1  the pitch, as oscillator 1's */
#pragma once
#include <stdint.h>

enum { MM_ENG_SHAWM = 2, MM_ENG_HURDY, MM_ENG_PSALTERY, MM_ENG_BELLS, MM_ENG_TABOR, MM_ENG_END };
#define MM_NP 8                                         /* resonators a voice (the partials) */

typedef struct {
    float r1[MM_NP], r2[MM_NP];                         /* the resonators' last two outputs */
    float rg[MM_NP], rd[MM_NP];                         /* their gains and decays (per sample) */
    float ph, ph2, vph;                                 /* oscillator phases (0..1): the voice, the drone, vibrato */
    float s1, s2, b1, b2;                               /* two state-variable filters' states */
    float env;                                          /* the envelope, 0..1 */
    float t;                                            /* seconds since the note */
    float vdet, vlvl, vtone, vatk;                      /* this note's variation: cents, gain, timbre, attack */
    float vel;                                          /* 0..1 */
    float nz;                                           /* the strike's noise, decaying */
    float sweep;                                        /* the drum's pitch drop, decaying */
    uint32_t rng;
    uint8_t eng, stage;                                 /* the instrument; 0 attack, 1 decay, 2 sustain, 3 release */
} mm_eng_t;

int mm_eng_is(int chip);                                /* 1: CHIP is one of the instruments */
const char *mm_eng_name(int chip);
void mm_eng_start(mm_eng_t *e, int chip, const int16_t *p, int note, int vel, uint32_t seed);
/* a block of n samples added into out (the SID's level: one full voice about a third of full scale); semis: the
 * note's pitch now (MIDI semitones, every modulation in); gate: the key held. Returns 0 once it is silent */
int mm_eng_render(mm_eng_t *e, const int16_t *p, float semis, int gate, int32_t *out, int n);
