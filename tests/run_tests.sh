#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The checks that run on a computer: build/gen must be there (tools/build.py makes it).
set -e
cd "$(dirname "$0")/.."
mkdir -p build/host
CC="${CC:-cc}"
for t in drone_save arp click ambience banks bootguard freeze hand input midi_uart reverb seance sleep song speaker storage swing tape temper text_ref tidy; do
    $CC -O1 -w -Ibuild/gen -Ifirmware/src -Ifirmware/hal -Itests -o "build/host/$t" "tests/${t}_test.c" -lm
    if "build/host/$t" > "build/host/$t.txt" 2>&1; then echo "$t: ok"; else echo "$t: FAILED"; tail -20 "build/host/$t.txt"; exit 1; fi
done
