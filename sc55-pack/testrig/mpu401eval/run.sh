#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU
# mpu401-eval (round upstream-2026-12-14): one QEMU dos71 run of SBEMU.EXE + a DOS test, COM1 = SBEMU /MCOM:1 MIDI out.
#   run.sh NAME SBEMU.EXE "TEST CMDLINE" [SBEMU options] [EXTRA FILES...]
#   -> /tmp/mpe/out/NAME.log (C:\R.LOG = SBEMU + test output) and NAME.com1 (MIDI bytes as hex)
# Both builds get /MCOM:1 /RM:0 (protected-mode traps only; no JEMM in the dos71 image): the same observation channel
# for theirs (intelligent emulation -> UART -> COM1) and ours (raw UART -> COM1). env: IMG, QAUDIO, TMO.
H=$(cd "$(dirname "$0")" && pwd); P=$(cd "$H/../.." && pwd)
NAME=$1 EXE=$2 TEST=$3 OPTS=${4:-}; shift 4 2>/dev/null || shift $#
IMG=${IMG:-/home/claude/vms/dos71/msdos71.img}; O=/tmp/mpe/out; W=/tmp/mpe/w-$NAME; mkdir -p $O; rm -rf $W; mkdir -p $W
cp "$EXE" $W/SBEMU.EXE; cp $P/third_party/hdpmi32fix/HDPMI32I.EXE $W/
for f in "$@"; do cp "$f" $W/; done
cat > $W/T.BAT <<EOF
C:\\HDPMI32I -r > C:\\R.LOG
C:\\SBEMU /MCOM:1 /RM:0 $OPTS >> C:\\R.LOG
$TEST >> C:\\R.LOG
ECHO PASS >> C:\\R.LOG
EOF
PUTS=(); for f in $W/*; do [ "$(basename $f)" = T.BAT ] || PUTS+=(-p "$f"); done
QAUDIO=${QAUDIO:-none,id=snd,timer-period=2000} bash $P/testrig/common/run.sh -k ${SHOT:+-s $SHOT} -t ${TMO:-150} -l R.LOG "${PUTS[@]}" "$IMG" $W/T.BAT \
  -- -serial file:$W/com1.bin > $O/$NAME.log 2>$W/k.txt
K=$(sed -n "s/work dir: //p" $W/k.txt); D=$K/disk.img; OFF=$(( $(od -An -tu4 -j454 -N4 $D | tr -d " ") * 512 ))
for f in R.LOG INTSEQ.LOG; do echo "== $f"; MTOOLS_SKIP_CHECK=1 mtype -i "$D@@$OFF" ::$f 2>/dev/null; done | tr -d "\r" >> $O/$NAME.log; rm -rf $K
echo "exit=$?" >> $O/$NAME.log
od -An -tx1 -v $W/com1.bin | tr -s ' \n' ' ' | sed 's/^ //' > $O/$NAME.com1
grep -a "INTSEQ\|MPU\|rror" $O/$NAME.log | tr -d '\r' | head -n 30
echo "COM1 $(wc -c < $W/com1.bin) bytes: $(cut -c1-200 $O/$NAME.com1)"
