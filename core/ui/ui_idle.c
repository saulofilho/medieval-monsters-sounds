/* SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
 * distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/. */
/* MM SOUNDS: screen 1, idle (FIZZ's logo screen, redrawn): the title folio at 120 x 120.
 *   the page      parchment with its grain, ruled in shade, a gold and azurite bar down the left with leaves
 *   the initial   an illuminated M: shell gold on azurite in a gold frame, white dots round it
 *   the title     MM / SOUNDS in the BIG font at 2x, ink and vermilion (the rubric). FIZZ's word phases are kept
 *                 (ui_idle_word): off at first, the letters drop in one by one, the title holds, then the ink runs:
 *                 each column of each letter drips down the page on its own time, fading into the parchment
 *   the margin    the six beasts on the bas-de-page vine, each breathing on its own count; playing, the beast whose
 *                 beat it is strikes (its hit frame), one a beat round the six
 *   the scroller  a line of rubric crawling right to left between two gold rules, once a loop
 *   playing       the frame's corners flash gold on each beat (vermilion on the downbeat)
 * The loop (FZ_LOOP s) is seamless: everything moves whole cycles a loop. Deterministic: a pure function of the time
 * and the beats. */
#include <math.h>
#include "fz_math.h"

#include "ui.h"
#include "px.h"
#include "../seq/qd_div.h"                    /* (qd_ratio_f) */

#define FZ_LOOP 11.f

/* the word's timing (loop seconds), FIZZ's: the tests read the phases through ui_idle_word */
#define WD_GATHER 4.0f                                  /* the first letter drops .. */
#define WD_STAGGER 0.12f
#define WD_TRAVEL 0.42f
#define WD_SOLID0 4.50f
#define WD_SOLID1 4.62f
#define WD_PFADE1 4.70f                                 /* .. all of them landed by here */
#define WD_BREAK0 8.78f                                 /* the letters start to fall away .. */
#define WD_BREAK1 8.90f
#define WD_FIZZ 8.86f
#define WD_FSTAG 0.6f
#define WD_FADE 0.9f                                    /* .. all gone by 10.36 s */

static float clamp01(float x) { return x < 0.f ? 0.f : x > 1.f ? 1.f : x; }
static float seg(float t, float a, float b) { return clamp01((t - a) / (b - a)); }
static uint32_t ih(uint32_t a, uint32_t b)
{
    uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA77u;
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    return h;
}

void ui_idle_word(float t, float *solid, float *parts)
{
    const float u = fmodf(t, FZ_LOOP);
    float s = 0.f, p = 0.f;
    if (u >= WD_GATHER && u < WD_PFADE1) {              /* dropping in, then landed */
        s = ui_ease(seg(u, WD_SOLID0, WD_SOLID1));
        p = 1.f - ui_ease(seg(u, WD_SOLID1 - 0.06f, WD_PFADE1));
    } else if (u >= WD_PFADE1 && u < WD_BREAK0) {       /* the hold */
        s = 1.f;
    } else if (u >= WD_BREAK0 && u < WD_FIZZ + WD_FSTAG + WD_FADE) {   /* falling away */
        s = 1.f - seg(u, WD_BREAK0, WD_BREAK1);
        p = seg(u, WD_BREAK0, WD_BREAK0 + 0.08f) * (1.f - seg(u, WD_FIZZ + WD_FSTAG, WD_FIZZ + WD_FSTAG + WD_FADE));
    }
    if (solid)
        *solid = s;
    if (parts)
        *parts = p;
}

/* ---------------------------------------------------------------- the folio's layout (120-space) */
#define PARCH 0xe9dfc4u                                 /* the page (tools/mm/pigments.py PARCHMENT) */
#define CX 64                                           /* the text block's middle */
#define T1_Y 34                                         /* MM's top */
#define T2_Y 52                                         /* SOUNDS's top */
#define INK_Y 82                                        /* the ink runs no lower than the vine */
#define VINE_Y 100

/* the title's letters: their place, the time each lands (dropping in) */
static const char *const TITLE[2] = {"MM", "SOUNDS"};
#define NLET 8
static void letter(int k, int *row, int *i)
{
    *row = k < 2 ? 0 : 1;
    *i = k < 2 ? k : k - 2;
}
static int letter_x(int row, int i)
{
    const int w = px_text_w(TITLE[row], PX_FB, 2);
    return CX - (w + 1) / 2 + i * 16;
}

/* how far a letter is above its place (dropping in), whole pixels; -1000: not shown */
static int letter_dy(float u, int k)
{
    float t;
    if (u < WD_GATHER)
        return -1000;
    if (u < WD_PFADE1) {                                /* dropping in: a fall from above the page, landing */
        const float t0 = WD_GATHER + (WD_PFADE1 - WD_GATHER - 0.24f) * (float)k / (float)(NLET - 1);
        if (u < t0)
            return -1000;
        t = clamp01((u - t0) / 0.24f);
        return -(int)((1.f - t * t) * 40.f);
    }
    return 0;
}

/* the ink runs: every column of every letter starts down on its own moment (within RUN_SPREAD s of WD_BREAK0),
 * faster as it goes; its ink thins into the parchment on the way */
#define RUN_SPREAD 0.7f
static void run_letter(float u, int k, int x, int y, int row)
{
    static const qd_rgb INK[2][4] = {{PX_BLACK, PX_BROWN, PX_GREY, PX_LGREY}, {PX_LRED, PX_RED, PX_ORANGE, PX_LGREY}};
    const int ch = TITLE[row][k < 2 ? k : k - 2];
    int c, r;
    for (c = 0; c < 8; c++) {
        const float t0 = WD_BREAK0 + RUN_SPREAD * (float)(ih((uint32_t)(k * 8 + c), 11u) & 255u) / 255.f;
        const float t = u > t0 ? u - t0 : 0.f;
        const int dy = (int)(60.f * t * t + 6.f * t), wet = t <= 0.f ? 0 : t < 0.3f ? 1 : t < 0.6f ? 2 : 3;
        int run = 0;
        for (r = 0; r <= 7; r++) {
            const int lit = r < 7 && (px_glyph_row(PX_FB, ch, r) & (0x80 >> c));
            if (lit) {
                run++;
            } else if (run) {
                const int y0 = y + (r - run) * 2 + dy, y1 = y0 + run * 2 + (wet ? dy / 4 : 0);   /* (a drip under it) */
                if (y0 < INK_Y)
                    px_rect(x + c * 2, y0, 2, (y1 > INK_Y ? INK_Y : y1) - y0, INK[row][wet]);
                run = 0;
            }
        }
    }
}

static void draw_title(float u)
{
    int k;
    for (k = 0; k < NLET; k++) {
        int row, i, dy, x, y;
        char ch[2];
        letter(k, &row, &i);
        dy = letter_dy(u, k);
        if (dy == -1000)
            continue;
        x = letter_x(row, i);
        y = (row ? T2_Y : T1_Y) + dy;
        if (u >= WD_BREAK0) {
            run_letter(u, k, x, y, row);
            continue;
        }
        if (y < 6)                                      /* dropping in: from under the top margin */
            continue;
        ch[0] = TITLE[row][i];
        ch[1] = 0;
        if (row == 0)
            px_text_sh(x, y, ch, PX_BLACK, PX_LGREY, PX_FB, 2);
        else
            px_text_sh(x, y, ch, PX_LRED, PX_RED, PX_FB, 2);
    }
}

/* ---------------------------------------------------------------- the page */
static void draw_page(float u)
{
    int y, k;
    px_rect(0, 0, 120, 120, PARCH);
    for (k = 0; k < 70; k++)                            /* the skin's grain: fixed specks */
        px_pset((int)(ih((uint32_t)k, 3u) % 118u) + 1, (int)(ih((uint32_t)k, 5u) % 118u) + 1, PX_LGREY);
    px_box(14, 8, 100, 80, PX_LGREY);                   /* the ruling */
    for (y = 8; y < 88; y++)                            /* the bar border: gold and azurite, with leaves */
        px_hline(9, y, 2, (y / 3) % 2 ? PX_BLUE : PX_YELLOW);
    for (y = 12; y < 86; y += 9) {
        px_hline(7, y, 2, PX_GREEN);
        px_hline(11, y + 4, 2, PX_GREEN);
    }
    px_checker(0, 88, 120, 2, PX_LGREY, 0);             /* where the margin meets the page */
    (void)u;
}

/* the illuminated initial: an M, shell gold on azurite in a gold frame */
static void draw_initial(void)
{
    int i;
    px_rect(18, 12, 14, 14, PX_YELLOW);
    px_rect(19, 13, 12, 12, PX_BLUE);
    for (i = 0; i < 12; i += 3) {
        px_pset(19 + i, 13, PX_WHITE);
        px_pset(19 + i, 24, PX_WHITE);
    }
    px_text(21, 15, "M", PX_YELLOW, PX_FB, 1);
    px_text(36, 14, "MEDIEVAL", PX_BROWN, PX_FS, 1);
    px_text(36, 21, "MONSTERS", PX_BROWN, PX_FS, 1);
}

/* ---------------------------------------------------------------- the beasts on the vine */
static const int BEAST[6] = {PXS_BEAST_CYNO, PXS_BEAST_MONK, PXS_BEAST_WYRM, PXS_BEAST_BLEM, PXS_BEAST_SNAIL,
                             PXS_BEAST_HARE};
static const int BEAST_HIT[6] = {PXS_BEAST_CYNO_HIT, PXS_BEAST_MONK_HIT, PXS_BEAST_WYRM_HIT, PXS_BEAST_BLEM_HIT,
                                 PXS_BEAST_SNAIL_HIT, PXS_BEAST_HARE_HIT};
static void draw_vine(float u, int playing, long beat)
{
    static const int BX[6] = {1, 21, 37, 58, 78, 100};
    int x, k;
    for (x = 0; x < 120; x++) {                         /* the vine: a gentle wave, leaves every 13 */
        const int y = VINE_Y + 9 + (int)(1.5f * sinf((float)x / 6.f));
        px_pset(x, y, PX_GREEN);
        if (x % 13 == 6)
            px_hline(x, y - 2, 2, PX_LGREEN);
    }
    for (k = 0; k < 6; k++) {
        const int strike = playing && (int)(beat % 6) == k;
        const int breath = ((int)(u * 2.f) + k) % 4 < 2;    /* (whole half-seconds: the loop stays seamless) */
        const int id = strike ? BEAST_HIT[k] : BEAST[k];
        const int y = VINE_Y + 9 - px_sprite_h(id) + (strike ? -1 : breath);
        px_sprite(BX[k], y, id, k == 2);                /* (the wyvern faces the page) */
    }
}

/* ---------------------------------------------------------------- the scroller */
static const char SCROLL[] = "MEDIEVAL MONSTERS SOUNDS FOR THE FM-1 · SIX TRACKS · SIX BEASTS IN THE MARGINS · "
                             "AN ABBEY OF EIGHT EFFECTS · ANY KEY WAKES THEM";
static void draw_scroller(float u, int playing, long beat)
{
    const int w = px_text_w(SCROLL, PX_FS, 1);
    const int x = 120 - (int)((float)(w + 120) * (u / FZ_LOOP));
    px_hline(0, 111, 120, playing && beat % 4 == 0 ? PX_LRED : PX_YELLOW);
    px_hline(0, 119, 120, PX_YELLOW);
    {   /* only the letters on the screen: the whole line is many rectangles, and the unit's frame holds 2816 */
        const char *p = SCROLL;
        int cx = x;
        while (*p && cx < 120) {
            const int n = ((unsigned char)*p & 0xE0u) == 0xC0u ? 2 : 1;   /* (a letter, or the middle dot's two bytes) */
            if (cx > -4) {
                char ch[3] = {0, 0, 0};
                ch[0] = p[0];
                if (n == 2)
                    ch[1] = p[1];
                px_text(cx, 113, ch, PX_RED, PX_FS, 1);
            }
            p += n;
            cx += 4;
        }
    }
}

/* ---------------------------------------------------------------- the mascot elsewhere */
/* The base's villain in its jar, wherever a screen wants a big mascot (the scene of a word, the tracks' screen): here
 * the wyvern, at 2x in the same place (56 x 41 at x, y), striking when it "laughs" */
void ui_villain(int x, int y, int laugh, float t)
{
    const int id = laugh ? PXS_BEAST_WYRM_HIT : PXS_BEAST_WYRM;
    (void)t;
    px_sprite_sc(x + 4, y + 6 + (laugh ? -1 : 0), id, 1, 2, QD_NONE);
}
void ui_villain_bubbles(int ox, int oy, float t) { (void)ox; (void)oy; (void)t; }

void ui_idle_draw(const ui_idle_t *v)
{
    const float t = v->t, u = fmodf(t, FZ_LOOP);
    float solid, parts, frac = 0.f;

    ui_idle_word(t, &solid, &parts);
    if (v->playing)                                     /* the part of the beat gone */
        frac = qd_ratio_f(v->beat_num, v->beat_den > 0 ? v->beat_den : 1);
    draw_page(u);
    draw_initial();
    if (solid > 0.f || parts > 0.f || (u >= WD_GATHER && u < WD_FIZZ + WD_FSTAG + WD_FADE))
        draw_title(u);
    draw_vine(u, v->playing, v->beat);
    draw_scroller(u, v->playing, v->beat);

    if (v->playing && frac < 0.125f) {                  /* the corners: a flash on each beat, the downbeat vermilion */
        const qd_rgb c = v->beat % 4 == 0 ? PX_LRED : PX_YELLOW;
        px_rect(0, 0, 6, 2, c), px_rect(0, 0, 2, 6, c);
        px_rect(114, 0, 6, 2, c), px_rect(118, 0, 2, 6, c);
        px_rect(0, 118, 6, 2, c), px_rect(0, 114, 2, 6, c);
        px_rect(114, 118, 6, 2, c), px_rect(118, 114, 2, 6, c);
    }
}
