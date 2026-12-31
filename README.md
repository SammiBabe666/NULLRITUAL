# NULLRITUAL

Minimal, unsettling, esoteric. A machine for summoning sound.

A drone machine for the M-VAVE FM-1, by [Nola Drift](https://noladrift.com/). The third of three, after
[GRAVEDRIFT](https://github.com/SammiBabe666/gravedrift) and Esoteric Beats.

**This is a test build. It is not released, and it has not been proven on an FM-1 yet.**

## What it is

- **Fifty drones**, one set. Turn PRESETS to go through them.
- **Four at once**, one on each track. Turn ALGORITHM to move between them.
- **They hold.** Press a key and let go: the drone stays until you press that key again.
- **DEPTH, DRIFT, ROT and ROOM**, on KNOB 1 to KNOB 4. DEPTH pulls it under, DRIFT makes it wander, ROT eats at it, ROOM is the
  space it is in.
- **ARP takes a held drone.** Turn it on, and the notes that are holding start to move.
- **All of GRAVEDRIFT's sequencing**: steps, automation, 64 patterns, SONG, ANSWER, MUTATE, SEANCE, HAUNT, BLOOM.
- **An eclipse** on the screen. Its light is the sound: silent, it is only a ring.

GRAVEDRIFT's other sounds are not in it. A GRAVEDRIFT project opens with its steps kept, and drones in place of its sounds.

## A count-in before you record

Four clicks (or eight) before recording starts, so you can get your hands ready. It is off until you turn it on:

1. Hold **HOME** for the menu, turn ALGORITHM to the **AUDIO** tab, and turn PRESETS to **COUNT-IN**.
2. Turn **KNOB 1** right, for 1 BAR or 2 BARS. Tap HOME to leave.
3. Stopped, tap **REC**. The screen counts 4 3 2 1, and recording starts after the 1. PLAY stops it.

It only counts when the track is set to record: PLAY alone starts at once. On SEQ › STEP, REC lets you write steps, so press PLAY
after it for the count. It counts whatever CLK says; if CLK follows another machine and that one presses its own Start, it begins at
once.

## Chords on a step

On SEQ › STEP, stopped, with REC on, hold up to 4 keys together: they all go on that step. Let go, and it moves to the next. All
fifty drones take chords.

If you set a track to one note at a time (MONO, LEG or UNI on EDIT › VOICE), a step keeps only the last key, and the screen says ONE
NOTE ONLY. To have chords again:

1. Tap **HOME** first. (On STEP, EDIT clears the step.)
2. Tap **EDIT** until VOICE shows at the bottom right.
3. Turn **KNOB 1** left, to **POLY**.
4. Go back to SEQ › STEP and hold your keys again.

## Before you install

It uses the same memory on the FM-1 as GRAVEDRIFT: patterns, projects and sounds saved in one are what the other finds, and saving
writes over them. **Save a backup first.** Unofficial custom firmware, at your own risk.

## Build

See [BUILDING.md](BUILDING.md). Pushing to a `test-*` branch builds the package on GitHub Actions.

## Credits

- NULLRITUAL and GRAVEDRIFT: Nola Drift.
- Made from [GHOULBOX](https://github.com/jasonpersinger/ghoulbox-fm1-dungeon-synth) by Jason Persinger, which is built on
  [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments).
- The fifty drones come from a sound pack that is free to share, made small enough for the FM-1.

GPL-3.0-only ([LICENSE](LICENSE)); bundled parts keep their own licences ([LICENSING.md](LICENSING.md)). Not affiliated with or
endorsed by M-VAVE, Jason Persinger or Leo Kuroshita.
