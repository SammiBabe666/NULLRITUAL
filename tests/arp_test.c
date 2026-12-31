/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* The ARP plays when it is switched on (GRAVEDRIFT's fix): whatever CLK says and whether or not the other machine runs, with
 * the keys pressed after it or held before it. NULLRITUAL: and with a drone that holds, no key down. Real keys and knobs */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
static uint32_t W[3], arp_n, arp_seen;                 /* three white keys; the ARP's notes so far, which */
static void run(uint32_t ms)
{
    int32_t o[2 * CTL]; uint32_t i, last = TSEL->arp_note, at = TSEL->arp_idx;
    arp_n = arp_seen = 0;
    for (i = 0; i < ms * (FS / 1000u) / CTL; i++) {
        fm1_ms = (uint32_t)(fm1_ms + ((i & 1u) ? 1u : 2u)); mix_block(o, CTL);
        if (TSEL->arp_idx != at) { at = TSEL->arp_idx; arp_n++; }
        if (TSEL->arp_note != last) last = TSEL->arp_note;
        if (last) arp_seen |= 1u << (last % 32u);
    }
}
static uint32_t nseen(void) { return (uint32_t)__builtin_popcount(arp_seen); }
static void down(void) { uint32_t i; for (i = 0; i < 3u; i++) key_down(W[i]); frame(); }
static void up(void) { uint32_t i; for (i = 0; i < 3u; i++) key_up(W[i]); frame(); }
static uint32_t sounding(void) { uint32_t i, n = 0; for (i = 0; i < NVOICE; i++) n += TSEL->v[i].gate != 0; return n; }
static void off(void) { up(); TSEL->p[P_AMODE] = 0; TSEL->p[P_AHOLD] = 0; run(50); }
int main(void)
{
    int bad = 0, ok; uint32_t c, k, i, n, l; char s[80]; track_t *t;
    ui_power_on(); go_home(); frame(); t = TSEL;
    for (k = n = 0; k < 27u && n < 5u; k++) if (!key_black(k)) { if (!(n & 1u)) W[n / 2u] = k; n++; }
    press(B_ARP); frames(320); bad += check("the ARP button: its page, off, and the foot says how to switch it on", cur_page()->graph == GR_ARP && !t->p[P_AMODE] && arp_off_hint());
    turn(EN_K1, 1); bad += check("  KNOB 1 one click: on, and no hint any more", t->p[P_AMODE] == 1 && !arp_off_hint());
    for (l = 0; l < 2u; l++) for (c = 0; c < 3u; c++) {
        static const char *const N[3] = {"own clock", "CLK USB, nothing there", "CLK TRS, nothing there"};
        const char *L = l ? "drones hold, " : "";
        off(); lt[trk_index(t)].on = (uint8_t)l; song.g[G_CLOCK] = (int16_t)c; run(20);
        t->p[P_AMODE] = 1; down(); run(1500); ok = arp_n >= 8u && nseen() == 3u; up(); run(300); ok &= !t->arp_note && !sounding();
        snprintf(s, sizeof s, "%s%s: ARP on, keys pressed: it plays, and ends", L, N[c]); bad += check(s, ok);
        off(); down(); run(200); n = sounding(); turn(EN_K1, 1); run(1500); ok = n == 3u && t->p[P_AMODE] == 1 && arp_n >= 8u && nseen() == 3u && sounding() <= 2u; up(); run(400); ok &= !t->arp_note && !t->arp_phys && !t->nheld && !sounding();
        snprintf(s, sizeof s, "%s%s: keys held, then ARP on: it takes them", L, N[c]); bad += check(s, ok);
        if (l) {
            off(); down(); run(100); up(); run(400); n = sounding(); turn(EN_K1, 1); run(1500);
            ok = n == 3u && arp_n >= 8u && nseen() == 3u && sounding() <= 2u && t->p[P_AHOLD] == 1 && !t->arp_phys && t->nheld == 3u;
            key_down(W[0]); frame(); run(100); key_up(W[0]); frame(); run(900); ok &= arp_n >= 4u && nseen() == 1u && t->nheld == 1u;
            t->p[P_AMODE] = 0; run(400); ok &= !sounding() && !t->nheld; run(10);
            t->p[P_AHOLD] = 0; run(10); down(); run(50); up(); run(300); ok &= sounding() == 3u; key_down(W[0]); key_up(W[0]); frame(); run(400); ok &= !sounding();
            snprintf(s, sizeof s, "%s%s: a held drone, no key down, then ARP on", L, N[c]); bad += check(s, ok);
        }
        off(); t->p[P_AMODE] = 1; run(20); down(); transport_req = 1; run(1500); ok = song.playing && arp_n >= 8u; transport_req = 2; run(800); ok &= !song.playing && arp_n >= 3u; up(); run(300); ok &= !sounding();
        snprintf(s, sizeof s, "%s%s: PLAY, then STOP, keys still down: it goes on", L, N[c]); bad += check(s, ok);
    }
    off(); lt[trk_index(t)].on = 0; song.g[G_CLOCK] = 1; t->p[P_AHOLD] = 1; t->p[P_AMODE] = 1; run(20); down(); up(); transport_req = 1; run(400); transport_req = 2; run(50); run(1000);
    bad += check("another machine's clock: STOP quiets a chord HOLD kept", !arp_n && !t->arp_note && !sounding() && t->nheld == 3u);
    transport_req = 1; run(1000); ok = arp_n >= 5u; transport_req = 2; run(50); down(); up(); run(1000); bad += check("  PLAY brings it back, and so does a new chord", ok && arp_n >= 5u);
    off(); song.g[G_CLOCK] = 0;
    for (ok = 1, i = 1; i <= 14u; i++) { off(); t->p[P_AMODE] = (int16_t)i; run(20); down(); run(1200); if (arp_n < 6u) { printf("  mode %u: %u\n", i, arp_n); ok = 0; } }
    off(); bad += check("in every mode", ok);
    printf(bad ? "ARP TEST FAILED\n" : "arp: all ok\n");
    return bad != 0;
}
