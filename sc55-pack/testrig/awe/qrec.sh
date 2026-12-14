#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU (AWE test rig)
# qrec.sh GAME SBEMU.EXE [SECS] : rec.sh on QEMU (TCG, AC97, no 86Box automation build needed; awe-reverb 12/14).
# GAME = descent (level 1: pilot "A", New Game, skip briefing = KITR's Descent clip, song game0) | duke (title GRABBAG).
# SBEMU.EXE = an AWEREC build (make AWEREC=1). Keys through the QEMU monitor (HMP sendkey); after SECS the guest's
# RAM is saved (pmemsave) and qmemrec.py cuts the AWEREC buffer out (HDPMI's XMS block is contiguous) ->
# /tmp/qrec-GAME/AWEREC.BIN (Descent does not quit by keys here). Replay: awe/synth/test/harness -s AWEREC.BIN.
# Needs store-dos71 (/home/claude/vms/dos71), a release zip unpacked in /home/claude/rel, /tmp/games/desc (cap.sh
# unpack) or /tmp/duke/D, apt qemu-system-x86 mtools socat.
set -e
H=$(cd $(dirname $0); pwd); TR=$(dirname $H); R=/home/claude/rel/NUKEDSB/FILES
G=$1; EXE=$2; SECS=${3:-90}; V=/tmp/qrec-$G; rm -rf $V; mkdir -p $V/c/SC55 $V/c/GAME
cp --sparse=always /home/claude/vms/dos71/msdos71.img $V/hd.img
cp $R/HDPMI/HDPMI32I.EXE $V/c/SC55/; cp $EXE $V/c/SC55/SBEMU.EXE; cp ${SBDIAG:-$TR/../output/sbdiag.exe} $V/c/SC55/SBDIAG.EXE
case $G in
  descent) for f in /tmp/games/desc/*; do case $(basename $f) in *.SOW|*.ARJ|*.A01|*.exe|INSTALL.EXE) ;; *) cp $f $V/c/GAME/ ;; esac; done
        printf 'MidiDeviceID=0xa008\r\nMidiPort=0x620\r\nMidiVolume=100\r\n' > $V/c/GAME/DESCENT.CFG
        RUN='4GWBIND 4GWPRO.EXE DESCENT.UBN DCNTSHR.EXE -Q > NUL\r\nDCNTSHR' ;;
  duke) cp /tmp/duke/D/* $V/c/GAME/; cp $H/DUKE3D.CFG $V/c/GAME/; RUN=DUKE3D ;;
esac
printf 'DEVICE=C:\\DOS\\HIMEM.SYS\r\nDOS=HIGH\r\nFILES=40\r\n' > $V/c/CONFIG.SYS
printf "@ECHO OFF\r\nPATH C:\\\\DOS\r\nC:\\\\SC55\\\\HDPMI32I -r\r\nCD \\\\SC55\r\nSBEMU ${OPTS:-/A220 /I5 /D1 /H5 /T6 /AWE:620 /AWERAM:1024} > C:\\\\SB.TXT\r\nCD \\\\GAME\r\n$RUN\r\nC:\\\\SC55\\\\SBDIAG FLUSH > C:\\\\FL.TXT\r\nECHO DONE > C:\\\\DONE.TXT\r\n" > $V/c/AUTOEXEC.BAT
mcopy -o -s -i $V/hd.img@@32256 $V/c/* ::/
qemu-system-i386 -machine pc -cpu pentium3 -m 64 -vga std -display none -no-reboot \
  -drive file=$V/hd.img,format=raw,if=ide,index=0,cache=writethrough -boot c \
  -audiodev none,id=snd -device AC97,audiodev=snd -monitor unix:$V/mon.sock,server,nowait > $V/qemu.log 2>&1 &
QP=$!
k() { echo "sendkey $1" | socat - unix-connect:$V/mon.sock > /dev/null; sleep ${2:-1}; }
sleep 2
if [ $G = descent ]; then
  sleep 35; for x in a ret ret ret ret; do k $x 4; done; k esc 3; echo "screendump $V/lvl.ppm" | socat - unix-connect:$V/mon.sock > /dev/null
fi
sleep $SECS
echo "stop" | socat - unix-connect:$V/mon.sock > /dev/null; sleep 1
(echo "pmemsave 0 0x4000000 \"$V/ram.bin\""; sleep 8) | socat - unix-connect:$V/mon.sock > $V/pmem.log
for i in $(seq 30); do sleep 1; [ "$(stat -c %s $V/ram.bin 2>/dev/null)" = 67108864 ] && break; done; sleep 2
kill $QP 2>/dev/null || true; sleep 1
python3 -I $H/qmemrec.py $V/ram.bin $V/AWEREC.BIN && rm -f $V/ram.bin
ls -l $V/AWEREC.BIN 2>/dev/null
