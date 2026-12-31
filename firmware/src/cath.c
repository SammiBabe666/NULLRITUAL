/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* GRAVEDRIFT 4.3.1: the cathedral. Pointed arches, columns and the rose window, drawn (no pictures), in the palette's own
 * colours. The rose is behind HOME's scope and the pages with a curve; its 16 panes are the 16 steps of the selected track:
 * a note's is coloured, an empty step's dark, the one that plays lit. The pages with small notes, names and numbers have
 * none. */

/* how high an arch (half width a, height h) stands over its springing line at x from its middle; 0 outside */
static int32_t ca_top(int32_t x, int32_t a, int32_t h)
{
    int32_t r;
    if (x < 0)
        x = -x;
    if (x >= a)
        return 0;
    if (h < a)                                          /* a wide, low one */
        return h * (int32_t)isqrt32((uint32_t)((a - x) * 1024 / a)) / 32;
    r = (a * a + h * h) / (2 * a);                      /* two arcs */
    x += r - a;
    return x < r ? (int32_t)isqrt32((uint32_t)(r * r - x * x)) : 0;
}
/* the arch's edge at column i of w: rows from the top of its h: *a .. *b (joined with the column before) */
static int32_t ca_edge(int32_t i, int32_t w, int32_t h, int32_t was, int32_t *b)
{
    int32_t t = h - ca_top(2 * i < w ? i - w / 2 : i - (w - 1) / 2, w / 2, h);
    *b = t > was ? t : was;
    return t;
}
/* a window: the arch's head hh of its h rows; filled, its rim */
static void ca_window(int32_t x, int32_t y, int32_t w, int32_t h, int32_t hh, uint16_t fill, uint16_t rim)
{                                                       /* (NULLRITUAL: bare, a line over it and under it) */
    (void)hh;
    cv_rect(x, y, w, h, fill);
    cv_rect(x, y, w, 1, rim);
    cv_rect(x, y + h - 1, w, 1, rim);
}
static void ca_ring(int32_t cx, int32_t cy, int32_t r, uint16_t rim, const uint16_t *fill)
{
    int32_t y;
    for (y = -r; y <= r; y++) {
        int32_t o = (int32_t)isqrt32((uint32_t)(r * r + r - y * y)), n = r * r - r - y * y;
        n = n < 0 ? -1 : (int32_t)isqrt32((uint32_t)n);
        if (fill && n >= 0)
            cv_rect(cx - n, cy + y, 2 * n + 1, 1, *fill);
        cv_rect(cx - o, cy + y, o - n, 1, rim);
        cv_rect(cx + n + 1, cy + y, o - n, 1, rim);
    }
}
static void ca_column(int32_t x, int32_t y0, int32_t y1)  /* 7 wide: three shafts, its capital, its base */
{
    int32_t i;
    cv_rect(x, y0, 7, y1 - y0, T_BG);
    for (i = 1; i < 6; i += 2)
        cv_rect(x + i, y0, 1, y1 - y0, i == 3 ? T_THEME : T_EDGE);
    cv_rect(x, y0, 7, 2, T_THEME);
    cv_rect(x, y0 + 3, 7, 1, T_THEME);
    cv_rect(x, y1 - 5, 7, 1, T_THEME);
    cv_rect(x, y1 - 2, 7, 2, T_THEME);
}

#define CA_SCOPE 0                                      /* on a page, */
#define CA_CALM 1                                       /* .. in the menu, behind words, */
#define CA_BOOT 2                                       /* .. at the start: + how far the light has come, 0 .. 7 */
#include "null.c"                                       /* NULLRITUAL: the eclipse, where GRAVEDRIFT has its rose window */
static void ca_rose(int32_t cx, int32_t cy, int32_t R, uint32_t how)
{
    (void)R;
    if (how >= CA_BOOT)
        nl_boot(cx, cy, how - CA_BOOT);
    else if (how == CA_CALM)
        nl_rings(cx, cy);
    else
        nl_eclipse(TSEL, cx, cy, (int32_t)graph_h(), 0);
}
static int ca_glass(void)                               /* the pages the rose is on */
{
    uint32_t g = cur_page()->graph;
    return graph_h() > 100u && (ui.home || g == GR_NONE || g == GR_ARP);
}
static uint32_t ca_sig(void) { return ui.frame / 2u; }   /* (it moves) */

/* the MIXER's strip: a tall window, the light in it as high as the track's sound (lit rows) */
static void ca_strip(int32_t w, int32_t h, int32_t lit)
{
    (void)w; (void)h; (void)lit;
}
/* a question (draw_confirm): a doorway, w x h */
static void ca_portal(int32_t w, int32_t h)
{
    int32_t i, b, t, p = 40;
    cv_stone(0, 0, w, h, 0, 0);
    for (i = 0; i < w; i++) {
        int32_t a;
        t = ca_edge(i, w, 40, p, &b);
        a = t < p ? t : p;
        cv_rect(i, 0, 1, t, T_BG);
        cv_rect(i, a, 1, b - a + 1, T_THEME);
        cv_rect(i, a + 3, 1, b - a + 1, T_EDGE);
        p = t;
    }
    ca_column(1, 40, h);
    ca_column(w - 8, 40, h);
    GFX_HOOK_CELL(8, cv_oy, w - 8, h + cv_oy);
}
