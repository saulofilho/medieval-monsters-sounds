/* SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
 * distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/. */
/* MM SOUNDS: screen 1, idle (FIZZ's logo screen, redrawn): the title folio at 120 x 120, an 11 s loop.
 *   the page      parchment with its grain, ruled in shade, a gold and azurite bar down the left with leaves
 *   the words     MEDIEVAL, then MONSTERS (ink, the BIG font), then SOUNDS (vermilion, at 2x), one word after the
 *                 other, each dropping in letter by letter
 *   the beasts    then the six walk in from the right onto the bas-de-page vine, one after another
 *   the hold      the whole title, the beasts breathing
 *   the end       the ink runs: each column of each letter drips down the page on its own time and fades into the
 *                 parchment, and the beasts walk off to the left; a moment of bare page, and it begins again
 *   the scroller  a line of rubric crawling right to left between two gold rules, once a loop
 *   playing       the whole title stays, each beast strikes on its beat (one a beat round the six), and the frame's
 *                 corners flash gold on each beat (vermilion on the downbeat)
 * The loop (FZ_LOOP s) is seamless: it starts and ends on the bare page. Deterministic: a pure function of the time
 * and the beats. ui_idle_word tells the tests the words' phases. */
#include <math.h>
#include <string.h>
#include "fz_math.h"

#include "ui.h"
#include "px.h"
#include "../seq/qd_div.h"                    /* (qd_ratio_f) */

#define FZ_LOOP 11.f

/* the title's timing (loop seconds) */
#define W0 0.6f                                         /* MEDIEVAL drops in from here .. */
#define WGAP 1.1f                                       /* .. MONSTERS 1.1 s later, SOUNDS 1.1 s after that */
#define WDROP 0.7f                                      /* a word's letters, the first to the last landed */
#define WFALL 0.22f                                     /* a letter's fall */
#define WD_SOLID (W0 + 2.f * WGAP + WDROP + WFALL)      /* every word down: 3.72 s */
#define B0 4.0f                                         /* the first beast walks in .. */
#define BGAP 0.42f                                      /* .. the next this much later */
#define BWALK 0.55f                                     /* a beast's walk in or out */
#define WD_BREAK0 9.0f                                  /* the ink starts to run .. */
#define RUN_SPREAD 0.7f                                 /* .. every column within this .. */
#define WD_GONE 10.3f                                   /* .. and it has all run off */
#define BOUT0 9.2f                                      /* the beasts walk off, one after another */
#define BOUTGAP 0.12f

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
    float so = 0.f, pa = 0.f;
    if (u >= W0 && u < WD_SOLID)                        /* the words dropping in, one after another */
        pa = 1.f;
    else if (u >= WD_SOLID && u < WD_BREAK0)            /* the hold */
        so = 1.f;
    else if (u >= WD_BREAK0 && u < WD_GONE)             /* the ink running */
        pa = 1.f - seg(u, WD_BREAK0 + RUN_SPREAD, WD_GONE);
    if (solid)
        *solid = so;
    if (parts)
        *parts = pa;
}

/* ---------------------------------------------------------------- the folio's layout (120-space) */
#define PARCH 0xe9dfc4u                                 /* the page (tools/mm/pigments.py PARCHMENT) */
#define CX 64                                           /* the text block's middle */
#define INK_Y 84                                        /* the ink runs no lower than the vine */
#define VINE_Y 100

/* the three words: their text, scale, top and inks (the letter, its shadow; then the run's, wetter to drier) */
static const struct { const char *s; int scale, y; qd_rgb ink, sh, run[3]; } WORD[3] = {
    {"MEDIEVAL", 1, 24, PX_BLACK, PX_LGREY, {PX_BROWN, PX_GREY, PX_LGREY}},
    {"MONSTERS", 1, 37, PX_BLACK, PX_LGREY, {PX_BROWN, PX_GREY, PX_LGREY}},
    {"SOUNDS", 2, 52, PX_LRED, PX_RED, {PX_RED, PX_ORANGE, PX_LGREY}},
};
static int word_len(int w) { return (int)strlen(WORD[w].s); }
static int letter_x(int w, int i)
{
    const int sc = WORD[w].scale, wd = px_text_w(WORD[w].s, PX_FB, sc);
    return CX - (wd + 1) / 2 + i * 8 * sc;
}
/* how far letter i of word w is above its place (dropping in), whole pixels; -1000: not shown yet */
static int letter_dy(float u, int w, int i)
{
    const int n = word_len(w);
    const float t0 = W0 + WGAP * (float)w + WDROP * (float)i / (float)(n > 1 ? n - 1 : 1);
    float t;
    if (u < t0)
        return -1000;
    t = clamp01((u - t0) / WFALL);
    return -(int)((1.f - t * t) * 24.f);
}

/* the ink runs: every column of every letter starts down on its own moment (within RUN_SPREAD s of WD_BREAK0),
 * faster as it goes; its ink thins into the parchment on the way */
static void run_letter(float u, int w, int i, int x, int y)
{
    const int ch = WORD[w].s[i], sc = WORD[w].scale;
    int c, r;
    for (c = 0; c < 8; c++) {
        const float t0 = WD_BREAK0 + RUN_SPREAD * (float)(ih((uint32_t)(w * 97 + i * 8 + c), 11u) & 255u) / 255.f;
        const float t = u > t0 ? u - t0 : 0.f;
        const int dy = (int)(60.f * t * t + 6.f * t), wet = t <= 0.f ? -1 : t < 0.3f ? 0 : t < 0.6f ? 1 : 2;
        int run = 0;
        for (r = 0; r <= 7; r++) {
            const int lit = r < 7 && (px_glyph_row(PX_FB, ch, r) & (0x80 >> c));
            if (lit) {
                run++;
            } else if (run) {
                const int y0 = y + (r - run) * sc + dy, y1 = y0 + run * sc + (wet >= 0 ? dy / 4 : 0);   /* (a drip) */
                if (y0 < INK_Y)
                    px_rect(x + c * sc, y0, sc, (y1 > INK_Y ? INK_Y : y1) - y0, wet < 0 ? WORD[w].ink : WORD[w].run[wet]);
                run = 0;
            }
        }
    }
}

static void draw_title(float u, int whole)
{
    int w, i;
    for (w = 0; w < 3; w++)
        for (i = 0; i < word_len(w); i++) {
            const int dy = whole ? 0 : letter_dy(u, w, i), x = letter_x(w, i), y = WORD[w].y + dy;
            char ch[2];
            if (dy == -1000)
                continue;
            if (!whole && u >= WD_BREAK0) {
                run_letter(u, w, i, x, y);
                continue;
            }
            if (y < 6)                                  /* dropping in: from under the top margin */
                continue;
            ch[0] = WORD[w].s[i];
            ch[1] = 0;
            px_text_sh(x, y, ch, WORD[w].ink, WORD[w].sh, PX_FB, WORD[w].scale);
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

/* ---------------------------------------------------------------- the beasts on the vine */
static const int BEAST[6] = {PXS_BEAST_CYNO, PXS_BEAST_MONK, PXS_BEAST_WYRM, PXS_BEAST_BLEM, PXS_BEAST_SNAIL,
                             PXS_BEAST_HARE};
static const int BEAST_HIT[6] = {PXS_BEAST_CYNO_HIT, PXS_BEAST_MONK_HIT, PXS_BEAST_WYRM_HIT, PXS_BEAST_BLEM_HIT,
                                 PXS_BEAST_SNAIL_HIT, PXS_BEAST_HARE_HIT};
/* where beast k stands at u (its x), walking in from the right after the words and off to the left at the end;
 * *walk: 1 while it walks (a hop in its step); -1000: off the page */
static int beast_x(float u, int k, int home, int *walk)
{
    const float tin = B0 + BGAP * (float)k, tout = BOUT0 + BOUTGAP * (float)k;
    *walk = 0;
    if (u < tin)
        return -1000;
    if (u < tin + BWALK) {
        const float e = ui_ease(seg(u, tin, tin + BWALK));
        *walk = 1;
        return home + (int)((1.f - e) * (float)(124 - home));
    }
    if (u < tout)
        return home;
    if (u < tout + BWALK) {
        const float e = ui_ease(seg(u, tout, tout + BWALK));
        *walk = 1;
        return home - (int)(e * (float)(home + 30));
    }
    return -1000;
}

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
        int walk = 0, bx = playing ? BX[k] : beast_x(u, k, BX[k], &walk), id, y;
        const int breath = ((int)(u * 2.f) + k) % 4 < 2;    /* (whole half-seconds: the loop stays seamless) */
        if (bx == -1000)
            continue;
        id = strike ? BEAST_HIT[k] : BEAST[k];
        y = VINE_Y + 9 - px_sprite_h(id) + (strike ? -1 : walk ? -(((int)(u * 10.f) + k) & 1) : breath);
        px_sprite(bx, y, id, k == 2);                   /* (the wyvern faces the page) */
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
    float frac = 0.f;

    if (v->playing)                                     /* the part of the beat gone */
        frac = qd_ratio_f(v->beat_num, v->beat_den > 0 ? v->beat_den : 1);
    draw_page(u);
    if (v->playing || (u >= W0 && u < WD_GONE))
        draw_title(u, v->playing);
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
