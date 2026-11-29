#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU (testrig/awectl, beta.134-awe.3)
# w98ctl.sh TAG WIN98DIR "CTL options" [SECS] - Settings > AWE32 (AWE Control / AWEUTIL fields) in Windows 98 on 86Box
# (store-w98qi-86box acpi: P3B-F Pentium II 450, SB16 with its driver; ours 240/7/3/7, MPU 300, EMU8000 620, 8 MB).
# SBOPTS.TXT = /AWE:620 /AWERAM:8192 + CTL (e.g. "/AWEBASS:12 /AWEREV:5"); SC55W.INI records C:\REC.WAV (SC55W's own
# output). StartUp: SC55W2, the "AWE32 MIDI Synth" plays avmidi 02.mid (WSEQ, 30 s), then SC55W2 /SETTINGS: the host
# switches to the AWE32 tab (Ctrl+Tab x3) and takes a screenshot. Out: /tmp/w86/c-TAG/{SC55W.LOG,REC.WAV,awetab.png}.
# INIREV=N: SC55W.INI [AWE32 MIDI] Reverb=N (an older install's MIDI Synth type; SBOPTS without /AWEREV takes it).
T=$1; SRC=$2; CTL=$3; SECS=${4:-700}
H=$(cd "$(dirname "$0")" && pwd); V=/home/claude/vms; W=/tmp/w86; D=$W/acpi-c$T
export B86=${B86:-/home/claude/86box/src/build/src/86Box} ROMS=${ROMS:-/tmp/dl/roms/roms-6.0}
mkdir -p $W && rm -rf $D && cp -r --sparse=always $V/w98-86box/acpi $D && cp --sparse=always $V/shared/test.img $W/d-c$T.img
sed -i "s#^hdd_02_fn = .*#hdd_02_fn = $W/d-c$T.img#" $D/86box.cfg
I="$D/win98.img@@32256"; J=$W/d-c$T.img@@32256
mmd -i $I ::/SC55 ::/SC55/WIN98 ::/SC55/ROMS 2>/dev/null
for f in SC55W2.EXE SC55W.VXD; do mcopy -o -i $I $SRC/$f ::/SC55/WIN98/$f; done
mcopy -o -i $I $SRC/SC55MIDI.DRV ::/WINDOWS/SYSTEM/SC55MIDI.DRV
mtype -i $I ::/WINDOWS/SYSTEM.INI | python3 -c "import sys; s=sys.stdin.read(); sys.stdout.write(s if 'sc55midi' in s.lower() else s.replace('[drivers]\r\n','[drivers]\r\nmidi1=sc55midi.drv\r\n',1))" > $W/system.ini
grep -qi sc55midi $W/system.ini && mcopy -o -i $I $W/system.ini ::/WINDOWS/SYSTEM.INI
mcopy -o -i $I /tmp/awerom/* ::/SC55/ROMS/
printf '/A:240 /I:7 /D:3 /H:7 /T:6 /P:300 /OPL:0 /AWE:620 /AWERAM:8192 %s\r\n' "$CTL" > $W/sbopts.txt; mcopy -o -i $I $W/sbopts.txt ::/SC55/SBOPTS.TXT
printf '[SC55W]\r\nStartDelay=0\r\nRecordWav=C:\\REC.WAV\r\nRecordSecs=40\r\nJoystick=0\r\nJoyBios=0\r\nPadKeys=0\r\n[AWE32 MIDI]\r\nSynth=1\r\nBank=GM\r\nReverb=%s\r\nChorus=2\r\n' "${INIREV:-4}" > $W/sc55w.ini
mcopy -o -i $I $W/sc55w.ini ::/SC55/WIN98/SC55W.INI
G=$W/gc-$T; rm -rf $G; mkdir -p $G/T/R
cp $H/../../upstream/Nuked-SC55/test/integration/avmidi/02.mid $G/T/SONG.MID; cp $SRC/WSEQ.EXE $G/T/
{ echo '@ECHO OFF'; echo 'START C:\SC55\WIN98\SC55W2.EXE'; echo "CHOICE /T:Y,${WAIT:-60} /C:Y >NUL"
  echo 'START /W D:\T\WSEQ.EXE AWE32 D:\T\SONG.MID 100 30'
  echo 'CHOICE /T:Y,15 /C:Y >NUL'
  echo 'COPY C:\SC55\WIN98\SC55W.LOG D:\T\R\LOG1.TXT'
  echo 'ECHO X > D:\T\R\STEP1.TXT'
  echo 'START C:\SC55\WIN98\SC55W2.EXE /SETTINGS'; } | sed 's/$/\r/' > $G/T/T7.BAT
mcopy -s -o -i $J $G/T ::/
mcopy -o -i $I $G/T/T7.BAT "::/WINDOWS/Start Menu/Programs/StartUp/T7.BAT"
R=$W/c-$T; rm -rf $R; mkdir -p $R
k() { DISPLAY=:86 xdotool key --delay 120 "$@"; sleep 1; }
shot() { w=$(DISPLAY=:86 xdotool search --name "86Box" | tail -1); [ -n "$w" ] && DISPLAY=:86 import -window "$w" "$1" 2>/dev/null; }
sh $V/bin/86run.sh $D; n=0
while [ $n -lt "$SECS" ]; do sleep 20; n=$((n + 20))
  if mcopy -n -i $J ::/T/R/STEP1.TXT /tmp/w98c-$T 2>/dev/null; then sleep 40
    shot $R/settings.png; k ctrl+Tab; k ctrl+Tab; k ctrl+Tab; sleep 2; shot $R/awetab.png; break; fi
done
sh $V/bin/86run.sh $D stop; rm -f /tmp/w98c-$T
mcopy -n -i $J ::/T/R/LOG1.TXT $R/SC55W.LOG; mcopy -n -i $I ::/REC.WAV $R/ 2>/dev/null
echo "== $T ($CTL) after $n s"; tr -d '\r' < $R/SC55W.LOG | grep -i 'AWE Control\|AWE32 MIDI' | head -4; ls -l $R
