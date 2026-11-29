#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU (testrig/midawe, MIDPLAY + /AWEMPU, beta.134-awe.5)
# q.sh LABEL ZIP "SBOPTS line" "DOS lines; ..." [secs] - QEMU dos71 (TCG, AC97, HIMEM + HDPMI32I), the zip's SBEMU/MIDPLAY/
# SBDIAG/SBSET in C:\SC55, ROMS = AWE32.RAW (+ SBK=file: copied as ROMS\SYNTHGM.SBK; SBKUP=file: as C:\SC55\SYNTHGM.SBK),
# UDIR=dir: the user's C:\SC55 files (ROMS, SBKs, CFGs); SBOPTS.TXT = the line, songs C:\M\0n.MID (avmidi). DOS lines run in C:\SC55; "SBEMU" = the pack's SC55RUN way:
# SBEMU.EXE /VMPU /VSCROM:ROMS @SBOPTS.TXT. Out: /tmp/midawe/LABEL/*.TXT (every C:\*.TXT), qemu.wav. ENG=86box: 86Box
# P3B-F PII-450 ES1371 + OpenAL wave (real-time sound; out.wav); XV=1: on Xvfb :86 + openbox (xdotool keys: KEYS="bash";
# shots: import -window root). KEYS runs in the background 1 s after start.
L=$1; Z=$2; O=$3; C=$4; S=${5:-120}; T=$(cd "$(dirname "$0")/.." && pwd)
V=/tmp/midawe/$L R=$V/root; rm -rf $V; mkdir -p $R/SC55/ROMS $R/M
U=/tmp/midawe/zip-$(basename $Z .zip); [ -d $U ] || { mkdir -p $U; unzip -q $Z -d $U; }
F=$U/NUKEDSB/FILES
for f in SBEMU SBDIAG MIDPLAY SBSET; do cp $F/SC55/$f.EXE $R/SC55/; done; cp $F/HDPMI/HDPMI32I.EXE $R/SC55/
cp ${AWEROM:-/home/claude/tmp/p52/NUKEDSB/FILES/ROMS/AWE32.RAW} $R/SC55/ROMS/AWE32.RAW
for f in ${EXTRA:-}; do cp $f $R/SC55/; done   # EXTRA="file ...": more files into C:\SC55
[ -n "$SBK" ] && cp $SBK $R/SC55/ROMS/SYNTHGM.SBK; [ -n "$SBKUP" ] && cp $SBKUP $R/SC55/SYNTHGM.SBK
i=0; for m in $T/../upstream/Nuked-SC55/test/integration/avmidi/0[1-4].mid; do i=$((i+1)); cp $m $R/M/0$i.MID; done
printf '%s\r\n' "$O" > $R/SC55/SBOPTS.TXT
if [ -n "$UFULL" ]; then   # UFULL=the user's whole C:\SC55 with the zip's FILES\SC55 over it (an update install); "SC55" = SC55.BAT
  cp -r $UFULL/. $R/SC55/; chmod -R u+w $R/SC55; cp $F/SC55/* $R/SC55/; mkdir -p $R/HDPMI $R/MIDI; cp $F/HDPMI/* $R/HDPMI/; cp $R/M/* $R/MIDI/; [ -n "$O" ] && printf '%s\r\n' "$O" > $R/SC55/SBOPTS.TXT; fi
if [ -n "$UDIR" ]; then   # UDIR=the user's C:\SC55 (store-personal 7z): its ROMS, SYNTH*.SBK, *.CFG; songs also in C:\MIDI
  cp $UDIR/ROMS/* $R/SC55/ROMS/; cp $UDIR/SYNTH*.SBK $UDIR/*.CFG $R/SC55/; mkdir -p $R/MIDI; cp $R/M/* $R/MIDI/; fi
{ printf '@ECHO OFF\r\nPATH C:\\DOS\r\nSET BLASTER=A220 I5 D1 H5 T6 P330\r\nC:\\SC55\\HDPMI32I -r -x\r\nCD \\SC55\r\n'
  echo "$C" | tr ';' '\n' | sed 's/^ *//; s#^SBEMU\b#SBEMU.EXE /VMPU /VSCROM:ROMS @SBOPTS.TXT#; s#^SC55\b#CALL C:\\SC55\\SC55.BAT#; s/$/\r/'
  printf 'SET > C:\\ENV.TXT\r\nECHO DONE> C:\\STAGE.TXT\r\n'; } > $R/AUTOEXEC.BAT
cp --sparse=always /home/claude/vms/dos71/msdos71.img $V/hd.img; mcopy -o -s -i "$V/hd.img@@32256" $R/* ::/ || exit 1
t0=$(date +%s)
if [ "${ENG:-qemu}" = qemu ]; then
  qemu-system-i386 -machine pc -cpu pentium3 -m 64 -vga std -display none -no-reboot ${QX:-} \
    -drive file=$V/hd.img,format=raw,if=ide,index=0,cache=writethrough -boot c -monitor unix:$V/mon,server,nowait \
    -audiodev wav,id=snd,path=$V/qemu.wav,timer-period=2000 -device AC97,audiodev=snd > $V/qemu.log 2>&1 & P=$!
else
  cp -r /home/claude/vms/dos71/86box/nvr $V/
  sed -e 's/^sndcard = .*/sndcard = es1371/' -e 's|^hdd_01_fn = .*|hdd_01_fn = hd.img|' -e '/^hdd_02/d' /home/claude/vms/dos71/86box/86box.cfg > $V/86box.cfg
  printf '[general]\ndrivers = wave\n[wave]\nfile = %s/out.wav\n' $V > $V/alsoft.conf
  ( cd $V; if [ -n "$XV" ]; then export DISPLAY=:86; else export QT_QPA_PLATFORM=offscreen; fi; ALSOFT_CONF=$V/alsoft.conf SDL_AUDIODRIVER=dummy exec ${B86:-/home/claude/86box/src/build/src/86Box} -R ${ROMS:-/tmp/st/roms/roms-6.0} -N -L $V/86box.log -P $V > $V/stdout.log 2>&1 ) & P=$!
fi
[ -n "$KEYS" ] && ( sleep 1; bash -c "$KEYS" ) &
while sleep 3; do
  mtype -i "$V/hd.img@@32256" ::/STAGE.TXT 2>/dev/null | grep -q DONE && break
  [ $(( $(date +%s) - t0 )) -gt $S ] && { echo "TIMEOUT"; [ -n "$SHOT" ] && echo "screendump $V/hang.ppm" | socat - unix:$V/mon >/dev/null 2>&1; sleep 1; break; }
done
sleep 2; kill -9 $P 2>/dev/null; pkill -9 -f "$V/hd.img|86Box.*-P $V"; sleep 1
for f in $(mdir -b -i "$V/hd.img@@32256" ::/ | grep -i '\.TXT$'); do mtype -i "$V/hd.img@@32256" $f | tr -d '\r' > $V/$(basename $f); done
echo "== $L $(( $(date +%s) - t0 ))s"
