#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU (AWE line)
# awegmlev.sh AWE32.RAW SYNTHGM.SBK - regenerate testrig/awe/awegm.level + awe/synth/awegm.h: note 60 of all 128 programs
# and drum keys 27-87 (banksweep.py) with NUKED's map (no levels) and with Creative's General MIDI SYNTHGM.SBK, dry; per
# step RMS dB; a step louder than Creative gets (ours - Creative) dB * 24 cB (EMU8000: 1 dB = 24 cB in calc_attenuation).
# Steps quieter than Creative stay (atten cannot go below 0). The SBK is only measured, nothing of it goes into the map.
set -e
H=$(cd "$(dirname "$0")" && pwd); P=$(dirname "$(dirname "$H")"); S=$P/awe/synth; W=$(mktemp -d)
mv -f "$H/awegm.level" "$W/old.level" 2>/dev/null || true
python3 "$H/awegm.py" "$1" > "$S/awegm.h" 2>/dev/null
gcc -std=c99 -O2 -I"$S" "$S/test/awemid.c" "$S/awemidi.c" "$S/emu8k.c" "$S/emu8k_rom.c" -lm -o "$W/awemid"
python3 "$H/banksweep.py" mid "$W/gm.mid"
"$W/awemid" -r "$1" -x -m gm -o "$W/b.wav" "$W/gm.mid" > /dev/null
"$W/awemid" -r "$1" -b "$2" -x -m gm -o "$W/c.wav" "$W/gm.mid" > /dev/null
python3 "$H/banksweep.py" lev "$W/b.wav" > "$W/b.lev"; python3 "$H/banksweep.py" lev "$W/c.wav" > "$W/c.lev"
paste "$W/b.lev" "$W/c.lev" | awk '$2 ~ /^[pd]/ && $3 > -90 && $7 > -90 { d = $3 - $7; if (d > 0.4) printf "%s%d %d\n", substr($2,1,1), substr($2,2)+0, int(d * 24 + 0.5) }' > "$H/awegm.level"
python3 "$H/awegm.py" "$1" > "$S/awegm.h" 2>/dev/null
echo "$(wc -l < "$H/awegm.level") steps quieter"; rm -rf "$W"
