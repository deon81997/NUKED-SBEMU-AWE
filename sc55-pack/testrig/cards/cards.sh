#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU
# cards.sh EXE "QEMU -device args" "AUTOEXEC lines (| = new line)" [SECS] - card detection checks (upstream 6a2725c,
# several cards for one driver): boots FreeDOS + JEMMEX + HDPMI32I + EXE as C:\SC55\SBEMU.EXE in QEMU with the given
# sound cards, runs the lines (SBEMULOG=C:\OUT.TXT), prints C:\OUT.TXT and the Card lines of C:\SBDETAIL.TXT.
# e.g. cards.sh output/sbemu.exe "-device ES1370 -device ES1370 -device AC97" "SBEMU /SCL > C:\OUT.TXT"
# Needs /home/claude/rel/NUKEDSB/FILES (unzipped release) and testrig/rufus/res/freedos (pbatard/rufus).
H=$(cd "$(dirname "$0")/.." && pwd); EXE=$(readlink -f "$1"); DEV=$2; AUTO=$3; SECS=${4:-40}
R=/home/claude/rel/NUKEDSB/FILES; W=/tmp/cards-$$; mkdir -p $W/c/SC55
cp $H/rufus/res/freedos/KERNEL.SYS $H/rufus/res/freedos/COMMAND.COM $W/c/
cp $R/JEMM/JEMMEX.EXE $R/JEMM/JLOAD.EXE $R/JEMM/QPIEMU.DLL $R/HDPMI/HDPMI32I.EXE $W/c/SC55/
cp "$EXE" $W/c/SC55/SBEMU.EXE
[ -n "$EXTRA" ] && cp $EXTRA $W/c/SC55/
printf 'DEVICE=C:\\SC55\\JEMMEX.EXE NOEMS\r\nSHELL=C:\\COMMAND.COM C:\\ /E:1024 /P\r\n' > $W/c/CONFIG.SYS
printf '@ECHO OFF\r\nC:\\SC55\\HDPMI32I -r\r\nCD \\SC55\r\nSET SBEMULOG=C:\\OUT.TXT\r\n%s\r\nECHO DONE> C:\\DONE.TXT\r\n' "$(echo "$AUTO" | sed 's/|/\r\n/g')" > $W/c/AUTOEXEC.BAT
python3 $H/mkdisk.py build $W/c $W/c.img 64 > /dev/null
# shellcheck disable=SC2086
timeout $SECS qemu-system-i386 -machine pc -cpu pentium3 -m 64 -drive file=$W/c.img,format=raw,if=ide -display none \
  -audiodev none,id=snd,timer-period=2000 $DEV > $W/qemu.log 2>&1
for f in OUT.TXT SBDETAIL.TXT DONE.TXT; do python3 $H/mkdisk.py get $W/c.img $f $W/$(basename $f) > /dev/null 2>&1; done
tr -d '\r' < $W/OUT.TXT 2>/dev/null | grep -v '^\s*$'
echo "--- SBDETAIL:"; tr -d '\r' < $W/SBDETAIL.TXT 2>/dev/null | grep -iE "^Card|FM card|sound card init" | head
[ -f $W/DONE.TXT ] && echo "--- DONE" || echo "--- NOT DONE"
rm -rf $W
