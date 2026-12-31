/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Engine table (order = PRESETS browsing order and the engine numbers of the editor protocol), the
 * factory patterns (SAVE > PHRASES) and the parts' sounds at power-on. */

/* The parts' engine memory (1.5): a part plays one engine at a time, so the engines with large per-part state
 * (engine_t.mem: PHYS's slots, GRAIN's grains and index, DRUM's lanes, FM6's notes, SLICE's reverse windows)
 * keep it in one region per part instead of an array each. The region holds the state of the engine that
 * last claimed it (eng_mem_owner); a switch to another such engine zeroes its engine_t.mem bytes, which is
 * the state each had at power-on, so a switch sounds as it did with the arrays (tests/union_test.c). State
 * that runs on across notes and switches stays outside (WHEEL's wheels, GRAIN's random numbers).
 * Sized by the largest, PHYS (3 x SYMP's slot); an engine that needs more than ENG_MEM_PART grows it for
 * every part (x NPART of the pool). Zero-initialised pool section: main.c fm1_cstart clears it. */
#define ENG_MEM_PART 12888u
static union {
    uint64_t align;
    uint8_t b[ENG_MEM_PART];
} eng_mem[NPART] __attribute__((section(".pool")));
static uint8_t eng_mem_owner[NPART];       /* engine index + 1 whose state is in the region, 0 = none (zeros) */
#define ENG_MEM(p) ((void *)eng_mem[p].b)  /* part p's region (p < NPART) */
#define ENG_MEM_FITS(name, size) _Static_assert((size) <= ENG_MEM_PART, name " state over ENG_MEM_PART")

#include "dsp.c"
#include "eng_analog.c"
#include "eng_phase.c"
#include "eng_lofi.c"
#include "eng_sample.c"
#include "eng_formant.c"
#include "eng_trio.c"
#include "eng_wheel.c"
#include "eng_grain.c"
#include "eng_phys.c"           /* PHYS: DaisySP physical models (phys_dsp.c, MIT) */
#include "eng_drum.c"           /* DRUM: silent since GRAVEDRIFT 4; the grid's lanes */
#include "eng_noise.c"
#include "eng_gone.c"           /* the silent engine, and what a stored project keeps of FM6 */
#if FELUCCA_SLICE
#include "eng_slice.c"
#endif
#include "eng_gurdy.c"          /* GURDY (GHOULBOX): the hurdy-gurdy */
#include "eng_lung.c"           /* LUNG (GRAVEDRIFT 4): the accordion */
#include "eng_bone.c"           /* BONE (GRAVEDRIFT 4): the bone flute */
#include "eng_glass.c"          /* GLASS (GRAVEDRIFT 4.1): the wine glasses */

#include "eng_drone.c"          /* DRONE (NULLRITUAL) */

/* NULLRITUAL: one engine, DRONE. The others are GRAVEDRIFT's: their files stay in the tree, and none of them is in the firmware (a
 * track of one in a project from there opens, keeps its steps, and is silent). The rest of the code still asks "is it WHEEL?":
 * from here on each of those names is ENG_NEVER, which no track plays, and the compiler leaves out the engines themselves */
static const engine_t ENG_NEVER = {.name = "-"};
#define ENG_ANALOG ENG_NEVER
#define ENG_SAMPLE ENG_NEVER
#define ENG_WHEEL ENG_NEVER
#define ENG_GRAIN ENG_NEVER
#define ENG_PHYS ENG_NEVER
#define ENG_DRUM ENG_NEVER
#define ENG_GURDY ENG_NEVER
/* the editor protocol, user presets and projects store these indices: append, never reorder. DRONE is in NOISE's place */
static const engine_t *const ENGINES[NENGINES] = {
    &ENG_FM4_GONE, &ENG_FM4_GONE, &ENG_FM4_GONE, &ENG_FM4_GONE, &ENG_FM4_GONE, &ENG_FM4_GONE, &ENG_FM4_GONE, &ENG_FM4_GONE,
    &ENG_FM4_GONE, &ENG_FM4_GONE, &ENG_FM4_GONE,
    &ENG_DRONE,                  /* 11 (ENGI_DRONE) */
    &ENG_FM4_GONE, &ENG_FM4_GONE, &ENG_FM4_GONE, &ENG_FM4_GONE, &ENG_FM4_GONE, &ENG_FM4_GONE,
};

/* a track's engine number as an index (the audio paths: a compare, cheaper than % NENGINES; a bad number: 0) */
static inline uint32_t eng_idx(uint32_t e) { return e < NENGINES ? e : 0u; }

/* part t's engine memory goes to its engine (t->engine; voice.c engine_block, once a block: on a switch, after
 * the old engine's fade, before any note on the new one): zeroed (its engine_t.mem bytes) when another
 * engine's state is in it. An engine without memory leaves it as it is: a switch back finds its state. */
static void eng_mem_claim(const track_t *t)
{
    uint32_t p = (uint32_t)(t - trk), e, k, n;
    uint32_t *w;
    if (p >= NPART)
        return;
    e = eng_idx(t->engine);
    n = ENGINES[e]->mem;
    if (!n || eng_mem_owner[p] == e + 1u)
        return;
    w = (uint32_t *)ENG_MEM(p);
    for (k = 0; k < (n + 3u) / 4u; k++)
        w[k] = 0;
    eng_mem_owner[p] = (uint8_t)(e + 1u);
}

/* the sample source a track's sound plays that has no data (SAMPLE's SET, GRAIN's SRC, SLICE's SRC: an empty or
 * invalid user slot, a set or PIANO this build lacks): its name (it plays a sine: eng_sample.c smp_sine), 0 = none;
 * *code a small number for it (1.., per engine and source) so the UI says it once (ui_input.c sample_notice) */
static uint8_t snd_said[NTRK];   /* per track: the code last said, 0 = none (a project load clears them: said again) */
static const char *snd_missing(const track_t *t, uint32_t *code)
{
    (void)t; (void)code;
    return 0;                    /* (every sound here is in the firmware) */
}

/* the order the engines are shown in (PRESETS browsing and its ENG knob, the EDIT layer's keys, the editor's list):
 * engine indices, never DIGITAL's reserved 1 (with FELUCCA_FM4 it follows FM6). The indices stay as they are (the
 * stores and the protocol hold them); only this table orders them */
static const uint8_t ENGINE_ORDER[NENG_SHOWN] = {ENGI_DRONE};

/* GHOULBOX: factory presets the owner retired. Kept in their engines (a stored preset number - a project, a user
 * preset, an old format - still loads its sound) but not browsed: PRESETS, the knob, favourites, the editor
 * (ui.c preset_hidden). By name; every preset of that name in that engine. ui_test checks each name exists */
static const struct { uint8_t e; const char *name; } GB_HIDDEN[] = {{255, "-"}};

/* the engines one can pick (engine 1 only with FELUCCA_FM4), in ENGINE_ORDER: eng_ok(e), the n-th of them
 * eng_vis(n), e's place among them eng_rank(e), the next / previous one eng_step(e, dir) (wraps) */
static int eng_ok(uint32_t e) { return e == ENGI_DRONE; }
static uint32_t eng_vis(uint32_t n) { return ENGINE_ORDER[n % NENG_SHOWN]; }
static uint32_t eng_rank(uint32_t e)
{
    uint32_t n;
    if (!eng_ok(e))
        e = ENGI_DRONE;
    for (n = 0; n < NENG_SHOWN && ENGINE_ORDER[n] != e; n++)
        ;
    return n < NENG_SHOWN ? n : 0u;
}
static uint32_t eng_step(uint32_t e, int32_t dir)
{
    return eng_vis((eng_rank(e % NENGINES) + (dir > 0 ? 1u : NENG_SHOWN - 1u)) % NENG_SHOWN);
}

/* factory sequence patterns: SAVE > PHRASES loads one into the selected track (ui.c pat_load); a preset
 * only suggests one with PAT(n), loading a sound never touches the steps. Absolute notes, loaded as they
 * are (DRUM plays them as GM drums, SLICE as slices; SCL TRANS and OCT transpose): 0 = rest;
 * flags 1 = accent, 2 = slide, 4 = tie (holds the previous note). Names: at most 8 characters */
/* GRAVEDRIFT 4.5.1: none in the firmware any more. PHRASES lists the user sounds that hold a pattern, and is there only when
 * one does (ui.c page_visible). They stay for the host tests, as the scenes below (GB_TEST_SCENES) */
#ifndef GB_TEST_SCENES
#define GB_TEST_SCENES 0
#endif
#define T_ 4
static const struct {
    const char *name;
    uint8_t note[16], flags[16];
} PATTERNS[] = {
#if GB_TEST_SCENES
    {"ACID", {45, 45, 57, 45, 0, 48, 45, 55, 45, 0, 57, 52, 45, 48, 0, 50},          /* 1 */
     {1, 0, 2, 0, 0, 0, 1, 2, 0, 0, 1, 0, 0, 2, 0, 1}},
    {"OFFBEAT", {0, 36, 0, 36, 0, 36, 0, 48, 0, 36, 0, 36, 0, 39, 0, 43},          /* 2 bass */
     {0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0}},
    {"MELODY", {60, 0, 67, 0, 72, 67, 0, 64, 62, 0, 69, 0, 74, 69, 0, 67},         /* 3 pluck */
     {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}},
    {"LEAD", {72, 0, 0, 74, 0, 0, 76, 0, 79, 0, 76, 0, 74, 0, 0, 0},               /* 4 */
     {1, T_, 0, 2, T_, 0, 0, 0, 1, 0, 2, 0, 0, T_, T_, 0}},
    {"PAD", {60, 0, 0, 0, 0, 0, 0, 0, 57, 0, 0, 0, 55, 0, 0, 0},                   /* 5 long notes */
     {0, T_, T_, T_, T_, T_, T_, 0, 0, T_, T_, 0, 0, T_, T_, 0}},
    {"KEYS", {0, 0, 60, 0, 0, 63, 0, 0, 0, 0, 60, 0, 0, 65, 0, 63},                /* 6 offbeat stabs */
     {0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0}},
    {"BELL", {72, 0, 0, 79, 0, 0, 84, 0, 0, 0, 76, 0, 0, 0, 0, 0},                 /* 7 sparse */
     {1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"SUB", {36, 0, 0, 0, 0, 0, 0, 36, 0, 0, 34, 0, 0, 0, 0, 0},                   /* 8 low, held */
     {1, T_, T_, T_, 0, 0, 0, 0, 0, 0, 0, T_, T_, T_, 0, 0}},
    /* SLICE (eng_slice.c): note = C4 + slice */
    {"CHOP", {60, 61, 62, 67, 64, 65, 60, 69, 68, 70, 62, 67, 72, 72, 74, 64},     /* 9 16 slices re-ordered */
     {1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0}},
    {"STUTTER", {60, 60, 61, 61, 62, 0, 63, 63, 64, 65, 65, 0, 66, 66, 66, 67},    /* 10 8 slices, repeats */
     {1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0}},
    {"SLICES", {60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75},   /* 11 in order */
     {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}},
    /* DRUM (General MIDI: 36 kick, 38 snare, 42 closed / 46 open hi-hat) */
    {"BEAT", {36, 42, 42, 42, 38, 42, 36, 42, 36, 42, 42, 36, 38, 42, 46, 42},     /* 12 */
     {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}},
    /* 16ths up a C minor arpeggio, twice: the line the ARP presets (RAVE, ARP 8BIT, ARP LEAD) suggest
     * now that the arpeggiator is the track's and a preset no longer switches it on */
    {"ARP", {48, 51, 55, 60, 63, 67, 72, 75, 48, 51, 55, 60, 63, 67, 72, 75},       /* 13 */
     {1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0}},
    /* GHOULBOX: the power-on scene in D minor (TRK_DEF; played in 1/8 steps). Chords D, Bb, C, A, a bar each */
    {"DIRGE", {62, 0, 0, 0, 58, 0, 0, 0, 60, 0, 0, 0, 57, 0, 0, 0},                 /* 14 the pad's roots */
     {0, T_, T_, T_, 0, T_, T_, T_, 0, T_, T_, T_, 0, T_, T_, T_}},
    {"BALLAD", {62, 0, 65, 69, 67, 0, 65, 64, 62, 0, 0, 0, 57, 58, 60, 0},          /* 15 the melody */
     {1, T_, 0, 0, 1, T_, 0, 2, 1, T_, T_, 0, 0, 0, 2, T_}},
    {"CHANT", {50, 0, 0, 0, 0, 0, 53, 0, 48, 0, 0, 0, 45, 0, 0, 0},                 /* 16 low voices */
     {1, T_, T_, 0, 0, 0, 1, T_, 0, T_, T_, 0, 0, T_, T_, T_}},
    {"PEDAL", {38, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},                    /* 17 one D, held */
     {1, T_, T_, T_, T_, T_, T_, T_, T_, T_, T_, T_, T_, T_, T_, T_}},
    /* GHOULBOX 1.2: more in D minor over the scene's chords (Dm Bb C A), appended (18..21) */
    {"MARCH", {38, 0, 45, 0, 34, 0, 41, 0, 36, 0, 43, 0, 33, 0, 40, 0},             /* 18 the bass's march: root, fifth, a chord a bar */
     {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}},
    {"LAMENT", {69, 0, 67, 65, 64, 0, 62, 0, 65, 64, 62, 61, 62, 0, 0, 0},          /* 19 a falling line, A down to D */
     {1, T_, 0, 0, 0, T_, 0, T_, 0, 0, 0, 0, 1, T_, T_, T_}},
    {"ARPEGGIO", {50, 53, 57, 62, 46, 50, 53, 58, 48, 52, 55, 60, 45, 49, 52, 57},  /* 20 each chord broken upward (harp, lute) */
     {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}},
    {"ANTIPHON", {62, 0, 65, 64, 62, 0, 0, 0, 50, 0, 53, 52, 50, 0, 0, 0},          /* 21 a call, answered an octave down */
     {1, T_, 0, 0, 0, T_, T_, 0, 1, T_, 0, 0, 0, T_, T_, 0}},
    /* GHOULBOX 1.2: for the DRUM engine's CRYPT kit (GM notes: its FRAME, SHAKR, TIMP, ROPE, SLAP lanes) */
    {"TOMBBEAT", {36, 42, 0, 42, 45, 42, 36, 42, 36, 42, 45, 45, 38, 42, 39, 42},       /* 22 a procession */
     {1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0}},
#else
    {"", {0}, {0}},
#endif
};
#undef T_
#if GB_TEST_SCENES
#define NPATTERNS (sizeof PATTERNS / sizeof PATTERNS[0])
#else
#define NPATTERNS 0u                  /* (the empty row above is never read: the compiler drops it) */
#endif

/* the parts at power-on (engine, preset, PATTERNS[n - 1] in the sequencer, 0 = empty: all are): bass, pad, lead, drums */
static const uint8_t TRK_DEF[NPART][3] = {{ENGI_DRONE, 0, 0}, {ENGI_DRONE, 0, 0}, {ENGI_DRONE, 0, 0}, {ENGI_DRONE, 0, 0}};
/* GHOULBOX: what felucca_init plays instead (TRK_DEF stays Felucca's: an old project's missing parts are those), in D
 * minor, 1/8 steps, HALL (ui.c gb_scene_load). 1.3 .. GRAVEDRIFT 4.1: MENU > SYSTEM > SCENE picked one. The patterns are the dungeon nine (PATTERNS[n - 1]) */
/* GRAVEDRIFT 4.2: HOME > SCENES and MENU > SYSTEM > SCENE are gone, and the scenes with them: only the first is in the
 * firmware. The others stay for the host tests, as music to test with (GB_TEST_SCENES) */
#define GB_NSCENE (GB_TEST_SCENES ? 6u : 1u)
static const struct { const char *name; uint8_t bpm, tape, part[NPART][3]; } GB_SCENES[GB_NSCENE] = {
    {"NULL", 60, 0, {{ENGI_DRONE, 16, 0}, {ENGI_DRONE, 43, 0}, {ENGI_DRONE, 28, 0}, {ENGI_DRONE, 23, 0}}},   /* NULLRITUAL: DROWNED
                                    * GOD, THE MAW, MATINS, GREYFRIARS, and no notes */
#if GB_TEST_SCENES
    {"CRYPT", 60, 55, {{5, 7, 17}, {5, 5, 14}, {11, 4, 17}, {ENGI_BONE, 1, 0}}},               /* LOW DRONE PEDAL,
                                    * CRYPT CHOIR DIRGE, CAVE WIND PEDAL, BONE BREATH (no notes; the drums went with 4) */
    {"TAVERN", 96, 30, {{ENGI_GURDY, 2, 15}, {ENGI_PHYS, 11, 20}, {ENGI_PHYS, 9, 18}, {ENGI_LUNG, 1, 0}}}, /* DANCE
                                    * GURDY BALLAD, DUNGEON HARP ARPEGGIO, LUTE MARCH, CARNIVAL (no notes) */
    {"CHAPEL", 66, 40, {{7, 6, 14}, {5, 4, 16}, {ENGI_SAMPLE, 7, 19}, {ENGI_GURDY, 4, 21}}},     /* CATHEDRAL DIRGE,
                                    * MONKS CHANT, BOWED PSALT LAMENT, VIELLE ANTIPHON */
    {"BLANK", 72, 40, {{ENGI_GURDY, 0, 0}, {0, 12, 0}, {5, 4, 0}, {ENGI_GURDY, 1, 0}}},         /* DUNGEON's sounds, no
                                    * notes: a clean start */
    {"DUNGEON", 72, 40, {{ENGI_GURDY, 0, 15}, {0, 12, 14}, {5, 4, 16}, {ENGI_GURDY, 1, 17}}},   /* HURDY GURDY BALLAD,
                                    * CRYPT PAD DIRGE, MONKS CHANT, DRONE WHEEL PEDAL: the scene up to 1.2 */
#endif
};
#define GB_SCENE (GB_SCENES[5].part)   /* (the scene up to 1.2: tests/descdump.c, tests/ghoulbox_shots.c) */
static uint32_t trk_def_engine(uint32_t i) { return TRK_DEF[i % NPART][0]; }
#include "levels.c"               /* each sound's trim (4.4.2) */
