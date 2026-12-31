/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* NULLRITUAL: the eclipse. GRAVEDRIFT is the cathedral, ESOTERIC BEATS the crypt under it, this is the dark below both: the rose
 * window with something in front of it. The disc is the drone: the deeper it is, the wider the dark. Its light is how loud the
 * track is, now; its shape, the drone's own strongest notes, turning slowly. The red bead goes once round while the recording
 * does. All drawn, in the palette's own colours. */
static uint16_t nl_m(int32_t p) { return ux_mix(T_BG, T_THEME, ux.light && p > 10 ? clamp(p * 3 / 2 + 10, 0, 100) : p); }

/* c laid over what is there, a of 255 */
static void nl_blend(int32_t x, int32_t y, uint16_t c, int32_t a)
{
    uint16_t *q;
    y += cv_oy;
    if ((uint32_t)x >= cv_w || (uint32_t)y >= cv_h || a <= 0)
        return;
    q = cv_px + (uint32_t)y * cv_w + (uint32_t)x;
    *q = swap16(ux_mix(swap16(*q), c, a >= 255 ? 100 : a * 100 / 255));
}
static void nl_bead(int32_t x, int32_t y)
{
    int32_t i, j;
    for (j = -3; j <= 3; j++)
        for (i = -3; i <= 3; i++) {
            int32_t d = i * i + j * j;
            if (d < 11)
                cv_rect(x + i, y + j, 1, 1, d < 3 ? T_ACCENT : ux_mix(T_BG, T_ACCENT, d < 6 ? 52 : 20));
        }
}
/* the drone track t plays; how loud it is (0 .. 256, about 1 voice = 128); how far round its loop, 2^32 a turn, *on 0: silent */
static uint32_t nl_drone(const track_t *t) { return (uint32_t)(clamp(t->p[P_E0], 1, (int32_t)DRONES) - 1); }
static int32_t nl_loud(const track_t *t, uint32_t *at, int *on)
{
    uint32_t i, best = 0;
    int32_t s = 0;
    *on = 0;
    if (ENGINES[eng_idx(t->engine)] != &ENG_DRONE)
        return 0;
    for (i = 0; i < NVOICE; i++) {
        const voice_t *v = &t->v[i];
        if (!v->active)
            continue;
        s += v->env_out >> 8;
        if (v->age >= best) {
            const drone_v_t *d = drone_v((track_t *)t, (voice_t *)v);
            best = v->age;
            *at = (uint32_t)(((uint64_t)d->pos << 32) / DR[d->k % DRONES].n);
            *on = 1;
        }
    }
    return clamp(s, 0, 256);
}
/* the light round a disc of radius r: rays, each as long as the drone's six notes add up to there. len: the longest; turn: time */
static void nl_light(int32_t cx, int32_t cy, int32_t r, int32_t len, uint32_t k, uint32_t turn)
{
    const uint8_t *L = DR[k % DRONES].light;
    uint32_t n = (uint32_t)r * 8u, i, j;
    for (i = 0; i < n; i++) {
        uint32_t ph = (uint32_t)(((uint64_t)i << 32) / n);
        int32_t e = 0, s = sine_i(ph), c = sine_i(ph + 0x40000000u), m, d;
        for (j = 0; j < 6u; j++) {
            int32_t w = 32767 + sine_i(ph * (j * 2u + 2u + (k + j) % 3u) + k * 0x3A7F1D3u * (j + 1u) + (j & 1u ? turn : 0u - turn));
            e += ((w >> 8) * (w >> 8) >> 8) * L[j];     /* 0 .. 256 x 15 */
        }
        m = 2 + len * clamp(e / 34 + 16, 0, 256) / 256;
        if (i & 1u)
            m = m * 5 / 8;
        for (d = 0; d < m; d++) {
            int32_t f = 256 - d * 256 / m;
            nl_blend(cx + ((s * (r + d) + 16384) >> 15), cy - ((c * (r + d) + 16384) >> 15), T_THEME, 14 + (f * f * 200 >> 16));
        }
    }
}
/* the disc itself, its edge, and the bead at `at` */
static void nl_disc(int32_t cx, int32_t cy, int32_t r, int on, uint32_t at)
{
    uint16_t f = T_BG;
    int32_t i;
    ca_ring(cx, cy, r - 1, on ? T_TEXT : nl_m(52), &f);
    if (!on)
        return;
    for (i = -14; i <= 14; i++) {
        uint32_t p = at + (uint32_t)(i * (0x1000000 / r) * 14);
        nl_blend(cx + (sine_i(p) * (r - 1) + 16384) / 32768, cy - (sine_i(p + 0x40000000u) * (r - 1) + 16384) / 32768, T_ACCENT, 255 - (i < 0 ? -i : i) * 17);
    }
    nl_bead(cx + sine_i(at) * (r - 1) / 32767, cy - sine_i(at + 0x40000000u) * (r - 1) / 32767);
}
/* track t's eclipse, in a space h high: small 1 = a quarter of the width (the MIXER) */
static void nl_eclipse(const track_t *t, int32_t cx, int32_t cy, int32_t h, int small)
{
    uint32_t k = nl_drone(t), at = 0;
    int on;
    int32_t lo = nl_loud(t, &at, &on), r = DR[k].dark * h / 124;
    if (small)
        r = 9 + DR[k].dark / 6;
    if (lo)
        nl_light(cx, cy, r, (small ? 27 - r : h / 2 - r / 2) * (lo + 40) / 200, k, ui.frame * 3000000u);
    nl_disc(cx, cy, r, on, at);
}
/* the menu, behind its words: three faint rings */
static void nl_rings(int32_t cx, int32_t cy)
{
    int32_t k;
    for (k = 1; k < 4; k++)
        ca_ring(cx, cy, 34 + k * 22, ux_mix(T_SURF, T_THEME, 9), 0);
}
/* power-on: GRAVEDRIFT's rose window, its sixteen panes empty, eclipsed. k: how far the light has come, 0 .. 7 */
static void nl_boot(int32_t cx, int32_t cy, uint32_t k)
{
    static const int8_t P[16][2] = {{0, -40}, {15, -37}, {28, -28}, {37, -15}, {40, 0}, {37, 15}, {28, 28}, {15, 37},
                                    {0, 40}, {-15, 37}, {-28, 28}, {-37, 15}, {-40, 0}, {-37, -15}, {-28, -28}, {-15, -37}};
    uint16_t f = T_BG;
    uint32_t i;
    int32_t d;
    ca_ring(cx, cy, 56, nl_m(34), 0);
    ca_ring(cx, cy, 53, nl_m(34), 0);
    for (i = 0; i < 16u; i++)
        ca_ring(cx + P[i][0], cy + P[i][1], 7, nl_m(38), &f);
    ca_ring(cx, cy, 36, T_TEXT, &f);
    for (i = 0; i < 300u; i++) {
        uint32_t ph = i * 14316558u;
        int32_t s = sine_i(ph), c = sine_i(ph + 0x40000000u), w = sine_i(ph * 8u + 0x40000000u) >> 7, m = 9 + (int32_t)(k + 1u) * (w * w >> 8) * 11 / 2048;
        if (!(i & 1u))
            m = m * 3 / 4;
        for (d = 0; d < m; d++) {
            int32_t g = 256 - d * 256 / m;
            nl_blend(cx + ((s * (37 + d) + 16384) >> 15), cy - ((c * (37 + d) + 16384) >> 15), T_THEME, (int32_t)(k + 1u) * (g * g * 210 >> 16) / 8);
        }
    }
}
static void sound_name(const track_t *t, char *b);
/* MENU > HOME > VOICES: the four tracks, each its own eclipse: louder is more light. Its name under it */
static void nl_voices(void)
{
    static uint32_t was;
    static const struct { const char *name; uint8_t at; } CUT[] = {
        {"BELLFOUNDER", 4}, {"CANDLEWAKE", 6}, {"CINDERFALL", 6}, {"EMBERWATCH", 5}, {"GREYFRIARS", 4}, {"VAULTBREATH", 5},
        {"WINTERMERE", 6}, {"WRAITHLIGHT", 6}};
    uint32_t i, j, n;
    char s[2][12];
    if (!ui.force && was == ui.frame / 2u)
        return;
    was = ui.frame / 2u;
    cv_begin(240, H_GRAPH, T_BG);
    cv_oy = 0;
    for (i = 0; i < NTRK; i++) {
        const track_t *t = &trk[i];
        int32_t x = CARD_X(i);
        int sel = i == song.sel;
        char full[16], *q = full;
        cv_text_in(x, 0, CARD_W, &AF_M, (char[2]){(char)('1' + i), 0}, sel ? T_ACCENT : T_MID, T_BG);
        nl_eclipse(t, x + CARD_W / 2, 52, 60, 1);
        sound_name(t, full);
        s[0][0] = s[1][0] = 0;
        for (j = 0; j < NELEM(CUT); j++)                /* (one long word: where it parts) */
            if (str_eq(full, CUT[j].name)) {
                for (n = 15; n > CUT[j].at; n--)
                    full[n] = full[n - 1u];
                full[15] = 0;
                full[CUT[j].at] = ' ';
            }
        for (j = n = 0; *q; q++) {                      /* (its words, one under the other) */
            if (*q == ' ' && !j) {
                j = 1;
                n = 0;
                continue;
            }
            if (n < 9u) {
                s[j][n++] = *q;
                s[j][n] = 0;
            }
        }
        for (j = 0; j < 2u; j++)
            if (s[j][0])
                cv_text_in(x - 1, 86 + 17 * (int32_t)j, CARD_W + 2, &AF_S, s[j], t->p[P_MUTE] ? T_DIM : sel ? T_TEXT : T_MID, T_BG);
    }
    cv_blit(0, Y_GRAPH);
}
