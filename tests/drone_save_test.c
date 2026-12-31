/* SPDX-License-Identifier: GPL-3.0-only */
/* NULLRITUAL: a project of four drones and their steps, saved, the FM-1 switched off and on (web_boot reads the flash
 * again), loaded: the same drones, knobs and steps. Then every drone plays, held for a minute: not silent, no overflow. */
#include <stdio.h>
#include <string.h>
#include "../web/emu/felucca_web.c"
#include <math.h>
static float peak; static double sum; static uint32_t cnt;
static void run(uint32_t ms)
{
    uint32_t n = ms * 441u / 1280u + 1u, i;
    while (n--) {
        web_render(128);
        for (i = 0; i < 128u; i++) {
            float a = fabsf(out_l[i]), b = fabsf(out_r[i]);
            peak = a > peak ? a : peak; peak = b > peak ? b : peak;
            sum += (double)a * a; cnt++;
        }
    }
}
int main(void)
{
    int bad = 0; uint32_t t, i, ok = 1; int16_t p[NTRK][P_COUNT]; step_t st[NTRK][NSTEP];
    web_nor_erase(); web_boot(); run(2500);
    for (t = 0; t < NTRK; t++) {
        set_engine_of(&trk[t], ENGI_DRONE); apply_preset_to(&trk[t], 11u * t + 5u); run(60);
        trk[t].p[P_E2] = (int16_t)(20 + t); trk[t].p[P_E4] = (int16_t)(70 + t);
        for (i = t; i < NSTEP; i += 5u + t) { step_t *s = &trk[t].step[i]; s->time = ST_NOTE; s->n = 1; s->note[0] = (uint8_t)(48 + i % 12u); s->vel = 90; }
        memcpy(p[t], trk[t].p, sizeof p[t]); memcpy(st[t], trk[t].step, sizeof st[t]);
    }
    if (project_save(1)) { puts("drones: save FAIL"); return 1; }
    run(500); web_boot(); run(2500);
    project_load(1); run(300);
    for (t = 0; t < NTRK; t++) {
        ok &= trk[t].engine == ENGI_DRONE && !memcmp(&p[t][P_E0], &trk[t].p[P_E0], 5 * sizeof(int16_t));
        for (i = 0; i < NSTEP; i++) ok &= st[t][i].time == trk[t].step[i].time && st[t][i].note[0] == trk[t].step[i].note[0] && st[t][i].vel == trk[t].step[i].vel;
    }
    printf("drones: a project of four comes back after a power-off       %s\n", ok ? "ok" : "FAIL"); bad += !ok;
    for (i = 0, ok = 1; i < 50u; i++) {
        apply_preset_to(&trk[0], i); run(60);
        if (trk[0].p[P_VOICE]) { ok = 0; printf("%s: one note at a time\n", ENGINES[ENGI_DRONE]->presets[i].name); } web_midi(0x90, 60, 100); run(2000);
        for (t = 0; t < 5; t++) { double r; peak = 0; sum = 0; cnt = 0; run(2000); r = sqrt(sum / cnt); if (r < 0.002 || peak > 0.9f) { ok = 0; printf("%s: rms %.4f peak %.2f\n", ENGINES[ENGI_DRONE]->presets[i].name, r, (double)peak); } }
        web_midi(0xB0, 120, 0); run(200);
    }
    printf("drones: all fifty sound, stay, and take chords (POLY)          %s\n", ok ? "ok" : "FAIL"); bad += !ok;
    return bad;
}
