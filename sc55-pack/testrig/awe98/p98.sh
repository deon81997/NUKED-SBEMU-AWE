#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU-AWE
# p98.sh TAG WIN98DIR OPTS [SECS] - beta.134-awe.5 mute repro on 86Box (r98.sh's VM: store-w98qi-86box acpi, PII-450):
# AWEPAUSE (awepause.asm) in a Win98 DOS box with the AWE32 MIDI Synth on: note, 13 s quiet, the same note with only
# per-note writes, 8 quick notes. notelev.py prints each note's level from REC.WAV: all equal = pass (awe.4: note 2+ mute).
# env: PAUSE (ticks, 237 = 13 s), WAIT, CMDARGS, RECSECS, SERIALLOG as r98.sh. Results in /tmp/w86/p-TAG.
T=$1; SRC=$2; OPTS=$3; SECS=${4:-200}
H=$(cd "$(dirname "$0")" && pwd); V=/home/claude/vms; W=/tmp/w86; D=$W/acpi-$T
export B86=${B86:-/home/claude/86box/src/build/src/86Box} ROMS=${ROMS:-/tmp/dl/roms/roms-6.0}
SCR=${SCROMS:-/home/claude/tmp/p52/NUKEDSB/FILES/ROMS}
mkdir -p $W && rm -rf $D && cp -r --sparse=always $V/w98-86box/acpi $D && cp --sparse=always $V/shared/test.img $W/d-$T.img
sed -i "s#^hdd_02_fn = .*#hdd_02_fn = $W/d-$T.img#" $D/86box.cfg
[ -n "${SERIALLOG:-}" ] && printf '\n[Ports (COM & LPT)]\nserial1_enabled = 1\nserial1_device = file\n\n[File (COM) #1]\npath = %s\n' "$SERIALLOG" >> $D/86box.cfg
I="$D/win98.img@@32256"
mmd -i $I ::/SC55 ::/SC55/WIN98 ::/SC55/ROMS 2>/dev/null
for f in SC55W2.EXE SC55W.VXD; do mcopy -o -i $I $SRC/$f ::/SC55/WIN98/$f; done
mcopy -o -i $I $SCR/* ::/SC55/ROMS/
printf '/A:240 /I:7 /D:3 /H:7 /T:6 /P:300 /OPL:0 %s\r\n' "$OPTS" > $W/sbopts.txt; mcopy -o -i $I $W/sbopts.txt ::/SC55/SBOPTS.TXT
printf '[SC55W]\r\nStartDelay=0\r\nRecordWav=C:\\REC.WAV\r\nRecordSecs=%s\r\nJoystick=0\r\nJoyBios=0\r\nPadKeys=0\r\n' "${RECSECS:-90}" > $W/sc55w.ini
mcopy -o -i $I $W/sc55w.ini ::/SC55/WIN98/SC55W.INI
G=$W/g-$T; rm -rf $G; mkdir -p $G/T/R
nasm -f bin ${PAUSE:+-DPAUSE=$PAUSE} -o $G/T/AWEPAUSE.COM $H/awepause.asm
{ echo '@ECHO OFF'; echo "START C:\\SC55\\WIN98\\SC55W2.EXE ${CMDARGS:-}"; echo "CHOICE /T:Y,${WAIT:-100} /C:Y >NUL"
  echo 'D:'; echo 'CD \T'; echo 'AWEPAUSE > D:\T\R\OUT.TXT'; echo 'ECHO DONE > D:\T\R\DONE.TXT'; } | sed 's/$/\r/' > $G/T/T3.BAT
mcopy -s -o -i $W/d-$T.img@@32256 $G/T ::/
mcopy -o -i $I $G/T/T3.BAT "::/WINDOWS/Start Menu/Programs/StartUp/T3.BAT"
sh $V/bin/86run.sh $D
n=0; while [ $n -lt "$SECS" ]; do sleep 20; n=$((n + 20)); done
sh $V/bin/86run.sh $D shot $W/shot-$T.png > /dev/null 2>&1; sh $V/bin/86run.sh $D stop
R=$W/p-$T; rm -rf $R; mkdir -p $R
mcopy -n -i $I ::/SC55/WIN98/SC55W.LOG ::/REC.WAV $R/ 2>/dev/null
mcopy -n -i $W/d-$T.img@@32256 ::/T/R/OUT.TXT ::/T/R/DONE.TXT $R/ 2>/dev/null
tr -d '\r' < $R/OUT.TXT 2>/dev/null; tr -d '\r' < $R/SC55W.LOG | grep -E 'AWE32' | tail -4
python3 $H/notelev.py $R/REC.WAV
rm -rf $D $W/d-$T.img
