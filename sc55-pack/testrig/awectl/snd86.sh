#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU (testrig/awectl, beta.134-awe.3)
# snd86.sh LABEL ZIP "extra SBEMU options" [secs] - 86Box P3B-F Pentium II 450 + ES1371 (store-dos71 cfg), MS-DOS 7.1
# HIMEM + HDPMI32I, SBEMU /AWE:620 /AWEMPU:GM + extra, SBDIAG START, MIDPLAY avmidi 02.mid for secs (default 20),
# SBDIAG (AWE32 % of real time, CPU) -> /tmp/snd86/LABEL/{SB,DIAG}.TXT + out.wav (OpenAL wave backend, real-time pace).
# AFTER="DOS line" runs after SBEMU (e.g. SBEMU.EXE /AWEBASS:12: the resident one takes it at once).
# (QEMU's AC97 records silence on this host's QEMU: the WAV checks run here.)
L=$1; Z=$2; X=$3; S=${4:-20}; T=$(cd "$(dirname "$0")/.." && pwd)
B86=${B86:-/home/claude/86box/src/build/src/86Box}; ROMS=${ROMS:-/home/claude/86box/roms}
V=/tmp/snd86/$L R=/tmp/snd86/$L/root; rm -rf $V; mkdir -p $R/SC55/ROMS $R/HDPMI
U=/tmp/snd86/zip; [ -f $U/.from ] && [ "$(cat $U/.from)" = "$Z $(stat -c %Y $Z)" ] || { rm -rf $U; mkdir -p $U; unzip -q $Z -d $U; echo "$Z $(stat -c %Y $Z)" > $U/.from; }
F=$U/NUKEDSB/FILES
cp $F/SC55/SBEMU.EXE $F/SC55/SBDIAG.EXE $F/SC55/MIDPLAY.EXE $R/SC55/; cp $F/HDPMI/HDPMI32I.EXE $R/HDPMI/
cp ${AWEROM:-/home/claude/tmp/p52/NUKEDSB/FILES/ROMS/AWE32.RAW} $R/SC55/ROMS/AWE32.RAW
cp $T/../upstream/Nuked-SC55/test/integration/avmidi/02.mid $R/T.MID
cp -r /home/claude/vms/dos71/86box/nvr $V/
sed -e 's/^sndcard = .*/sndcard = es1371/' -e 's|^hdd_01_fn = .*|hdd_01_fn = hd.img|' -e '/^hdd_02/d' /home/claude/vms/dos71/86box/86box.cfg > $V/86box.cfg
{ printf '@ECHO OFF\r\nSET BLASTER=A220 I5 D1 H5 T6 P330\r\nC:\\HDPMI\\HDPMI32I.EXE -r -x\r\nCD \\SC55\r\n'
  printf 'SBEMU.EXE /A220 /I5 /D1 /H5 /T6 /P330 /AWE:620 /AWEMPU:GM %s > C:\\SB.TXT\r\n%s\r\n' "$X" "${AFTER:-REM}"
  printf 'SBDIAG.EXE START > NUL\r\nECHO GO> C:\\GO.TXT\r\n'
  printf 'MIDPLAY.EXE /S /Q:%s C:\\T.MID > C:\\MP.TXT\r\nC:\\DOS\\FIND "no answer" C:\\MP.TXT > NUL\r\n' $S
  printf 'IF NOT ERRORLEVEL 1 MIDPLAY.EXE /S /Q:%s C:\\T.MID > C:\\MP.TXT\r\n' $S
  printf 'SBDIAG.EXE > C:\\DIAG.TXT\r\nECHO DONE> C:\\STAGE.TXT\r\n'; } > $R/AUTOEXEC.BAT
cp --sparse=always ${DOS71:-/home/claude/vms/dos71/msdos71.img} $V/hd.img; mcopy -o -s -i "$V/hd.img@@32256" $R/* ::/ || exit 1
printf '[general]\ndrivers = wave\n[wave]\nfile = %s/out.wav\n' $V > $V/alsoft.conf
( cd $V; QT_QPA_PLATFORM=offscreen ALSOFT_CONF=$V/alsoft.conf SDL_AUDIODRIVER=dummy exec $B86 -R $ROMS -N -L $V/86box.log -P $V > $V/stdout.log 2>&1 ) & P=$!
t0=$(date +%s)
while sleep 5; do
  mtype -i "$V/hd.img@@32256" ::/STAGE.TXT 2>/dev/null | grep -q DONE && break
  [ $(( $(date +%s) - t0 )) -gt ${MAX:-900} ] && { echo "TIMEOUT"; break; }
done
sleep 3; kill -9 $P 2>/dev/null; pkill -9 -f "86Box.*-P $V"; sleep 1
for f in SB.TXT DIAG.TXT MP.TXT; do mtype -i "$V/hd.img@@32256" ::/$f 2>/dev/null | tr -d '\r' > $V/$f; done
echo "== $L ($X) $(( $(date +%s) - t0 ))s"; grep -m2 'AWE' $V/SB.TXT; grep -i -m4 'AWE32\|uses' $V/DIAG.TXT
