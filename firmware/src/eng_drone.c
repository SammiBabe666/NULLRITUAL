/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* DRONE (NULLRITUAL): fifty drones, each a recording that loops whole (assets/drones, tools/gen_drones.py), unpacked as it plays
 * (tools/drone_codec.c says how), and what the knobs do to it:
 *   DEPTH  the light goes out: a low-pass falls, and a low tone under it rises
 *   DRIFT  it wanders: its pitch and its level on slow waves of their own, no two notes alike
 *   ROT    it decays: worn pitch, drop-outs, dust, fewer bits
 *   ROOM   the reverb (the track's REV) */
#define DR_P 24u
typedef struct {
    uint32_t off, n;             /* where in DR_DATA, samples */
    uint32_t rate;               /* its rate / 44100, Q18 */
    int32_t y0;                  /* the last filter's state at the loop's start */
    uint16_t gain;               /* Q12: every drone as loud */
    int16_t root16;              /* the key it plays as it was recorded, 1/16 semitone */
    int16_t pre;                 /* the last filter, Q15 */
    uint8_t bits, idx;
    int16_t a[DR_P], h[DR_P];    /* Q12 what it is predicted with; the samples before its first, the newest first */
    uint8_t dark, light[6];      /* the eclipse (null.c): how wide the dark, how strong its six strongest notes are, 0 .. 15 */
} drone_t;
#include "drones.h"
#define DR_WAVE(s) (uint32_t)(4294967296.0 * CTL / (44100.0 * (s)))   /* a wave of s seconds, a block */

typedef struct {
    int16_t h[2u * DR_P];        /* the last 24 samples, twice, so a run of 24 is always whole */
    int32_t y, o[4];             /* the last filter; the four samples around where it is */
    uint32_t pos, at, frac, t;   /* the next sample, where h begins, Q16 between o[1] and o[2], blocks played */
    uint16_t seed;
    uint8_t k, idx;
    int16_t gate, dust;          /* ROT: how open, a speck dying away */
    int32_t wow;
} drone_v_t;
typedef struct { drone_v_t v[NVOICE]; } drone_mem_t;
ENG_MEM_FITS("DRONE", sizeof(drone_mem_t));
static drone_v_t *drone_v(track_t *t, voice_t *v)
{
    return &((drone_mem_t *)ENG_MEM((uint32_t)(t - trk) % NPART))->v[(uint32_t)(v - t->v) % NVOICE];
}

static void drone_top(drone_v_t *d)                 /* the loop's start: the state it was packed from */
{
    const drone_t *z = &DR[d->k];
    uint32_t i;
    for (i = 0; i < DR_P; i++)
        d->h[i] = d->h[i + DR_P] = z->h[i];
    d->at = 0;
    d->idx = z->idx;
    d->pos = 0;
}
static void drone_next(drone_v_t *d)
{
    static const int8_t I3[4] = {-1, -1, 1, 3}, I2[2] = {-1, 2};
    const drone_t *z = &DR[d->k];
    const int16_t *h = d->h + d->at, *a = z->a;
    uint32_t bit = d->pos * z->bits, at = z->off + (bit >> 3), c = DR_DATA[at], m, i, b = z->bits;
    int64_t s = 2048;
    int32_t p, q;
    if ((bit & 7u) + b > 8u)
        c |= (uint32_t)DR_DATA[at + 1u] << 8;
    c = (c >> (bit & 7u)) & ((1u << b) - 1u);
    for (i = 0; i < DR_P; i++)
        s += (int64_t)((int32_t)a[i] * h[i]);
    p = clamp((int32_t)(s >> 12), -32768, 32767);
    m = c & ((1u << (b - 1u)) - 1u);
    q = (int32_t)(((uint32_t)IMA_STEP[d->idx] * (2u * m + 1u)) >> b);
    p = clamp(c >> (b - 1u) ? p - q : p + q, -32768, 32767);
    d->idx = (uint8_t)clamp((int32_t)d->idx + (b == 4u ? IMA_IDX[m] : b == 3u ? I3[m] : I2[m]), 0, 88);
    d->at = d->at ? d->at - 1u : DR_P - 1u;
    d->h[d->at] = d->h[d->at + DR_P] = (int16_t)p;
    d->y = p + (int32_t)(((int64_t)d->y * z->pre) >> 15);
    d->o[0] = d->o[1];
    d->o[1] = d->o[2];
    d->o[2] = d->o[3];
    d->o[3] = clamp((int32_t)(((int64_t)d->y * z->gain) >> 12), -32000, 32000);
    if (++d->pos >= z->n)
        drone_top(d);
}

static uint16_t drone_seed = 0x4E44;
static void drone_note_on(track_t *t, voice_t *v)
{
    drone_v_t *d = drone_v(t, v);
    uint32_t i;
    memset(d, 0, sizeof *d);
    d->k = (uint8_t)(clamp(t->p[P_E0], 1, (int32_t)DRONES) - 1);
    drone_seed = (uint16_t)(drone_seed * 25173u + 13849u);
    d->seed = drone_seed;
    d->gate = 32767;
    drone_top(d);
    d->y = DR[d->k].y0;
    for (i = 0; i < 3u; i++)
        drone_next(d);
    v->ph[2] = 0;
    for (i = 0; i < 8u; i++)
        v->s[i] = 0;
    v->s[4] = 0x4E44 + d->seed;                      /* (the dust's noise: never 0) */
}

static void drone_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    drone_v_t *d = drone_v(t, v);
    const drone_t *z = &DR[d->k];
    const int16_t *p = t->p;
    int32_t deep = clamp(p[P_E2], 0, 127), drift = clamp(p[P_E3], 0, 127), rot = clamp(p[P_E4], 0, 127), low;
    uint32_t i, st, frac = d->frac, sd = (uint32_t)(v->age * 2654435761u) >> 16, sub;
    int32_t d16 = clamp(m->pitch16 + p[P_E1] * 16 - z->root16, -960, 576), fine = m->fine, lev = 32767, su, sh = rot * 6 / 127, gt;
    tsvf_t c;
    /* DRIFT: two slow waves, some 9 and 23 seconds, each note's a little other: up to 40 cents and a third of the level */
    if (drift) {
        int32_t w1 = sine_i(d->t * (DR_WAVE(9) + sd) + (sd << 16)), w2 = sine_i(d->t * (DR_WAVE(23) + sd / 2u) + (sd * 40503u << 8));
        fine += ((w1 + (w2 >> 1)) * drift) >> 16;
        lev -= ((32767 + w2) >> 1) * drift / 380;
        deep = clamp(deep + ((w1 * drift) >> 19), 0, 127);
    }
    /* ROT: once a block, the tape's wear, and whether it holds */
    if (rot) {
        d->seed = (uint16_t)(d->seed * 25173u + 13849u);
        d->wow += (((int32_t)(d->seed & 1023u) - 512) * rot - d->wow * 6) >> 5;
        fine += d->wow >> 6;
        gt = ((d->t >> 7) + sd) * 2654435761u >> 25 < (uint32_t)rot * 3u / 8u ? 32767 - rot * 200 : 32767;
        d->gate = (int16_t)(d->gate + ((gt - d->gate) >> 5));
    }
    st = (uint32_t)(((uint64_t)pow2_q16(d16) * z->rate) >> 18);
    st += (uint32_t)(((int32_t)(st >> 6) * fine) >> 6);
    /* DEPTH: from open to about 190 Hz, and the low tone: the drone's own note, 41 to 78 Hz where it is as recorded */
    tsvf_coef(&c, clamp((127 << 8) - deep * 172 + m->cutoff, 0, 127 << 8), 10);
    low = (z->root16 + 8) / 16 % 12;
    low += low < 4 ? 36 : 24;
    sub = pitch_inc((uint32_t)clamp(d16 + low * 16, 0, 2047));
    su = deep * deep * 7 / 8;                         /* Q15 */
    for (i = 0; i < n; i++) {
        int32_t f = (int32_t)(frac >> 2), a, b, e, x;    /* a curve through four samples (Catmull-Rom), Q14 */
        b = d->o[2] - d->o[0];
        a = 2 * d->o[0] - 5 * d->o[1] + 4 * d->o[2] - d->o[3];
        e = 3 * (d->o[1] - d->o[2]) + d->o[3] - d->o[0];
        x = d->o[1] + (int32_t)(((((((int64_t)e * f >> 14) + a) * f >> 14) + b) * f) >> 15);
        frac += st;
        while (frac >= 65536u) {
            frac -= 65536u;
            drone_next(d);
        }
        if (rot) {
            uint32_t r = noise32(&v->s[4]);
            x = mulq15(x >> sh << sh, d->gate);
            if ((r >> 8 & 0x7FFFu) < (uint32_t)(rot >> 4))
                d->dust = (int16_t)(((int32_t)(r >> 24 & 127u) - 64) * rot);
            x += d->dust;
            d->dust = (int16_t)(d->dust * 3 / 4);
        }
        x = tsvf_lp(&c, clamp(x, -32000, 32000), &v->s[5], &v->s[6]);
        if (su)
            x += mulq15(sine_i(v->ph[2] += sub), su);
        out[i] += voice_amp(mulq15(clamp(x, -32000, 32000), lev), m, i) << 2;
    }
    d->frac = frac;
    d->t++;
}

static const preset_t DRONE_PRESETS[] = {
    DRONE_PRESET_TABLE
};
static const engine_t ENG_DRONE = {
    .name = "DRONE",
    .page_title = {"DRONE", "ROT"},
    .edit = {
        {"DRONE", F_INT, 1, DRONES, 1, 0, 0},
        {"TUNE", F_SEMI, -24, 24, 0, 0, 0},
        {"DEPTH", F_PCT, 0, 127, 0, 0, 0},
        {"DRIFT", F_PCT, 0, 127, 40, 0, 0},
        {"ROT", F_PCT, 0, 127, 0, 0, 0},
        {"-", F_INT, 0, 0, 0, 0, 0},
        {"-", F_INT, 0, 0, 0, 0, 0},
        {"-", F_INT, 0, 0, 0, 0, 0},
    },
    .presets = DRONE_PRESETS,
    .npresets = NELEM(DRONE_PRESETS),
    .mem = sizeof(drone_mem_t),
    .note_on = drone_note_on,
    .render = drone_render,
    .knob = {P_E2, P_E3, P_E4, P_REV},
    .poly = 4,                   /* a track: four notes at once, the tails of others among them */
    .sampled = 1,
};
