#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU-AWE
# native test of the DOS box <-> AWE32 MIDI Synth EMU8000 hand-over (helper/awe.cpp, beta.134-awe.5); needs gcc/g++
set -e
cd "$(dirname "$0")/.."
S=../awe/synth
O=/tmp/awehand.o; mkdir -p $O
for f in emu8k emu8k_rom awemidi; do gcc -O1 -w -c $S/$f.c -o $O/$f.o; done
g++ -std=c++17 -O1 -Wall -Wno-unused-function -Wno-unused-variable -Itest/w32shim -include awe98shim.h -D_stricmp=strcasecmp \
    -o /tmp/awehand test/awehand.cpp helper/awe.cpp $O/emu8k.o $O/emu8k_rom.o $O/awemidi.o -lpthread -lm
/tmp/awehand
