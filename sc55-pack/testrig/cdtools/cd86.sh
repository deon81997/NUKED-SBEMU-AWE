#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU
# cd86.sh LABEL REL [SECS] - CD-Audio cost + function on 86Box P3B-F Pentium II 450 + ES1371 (store-dos71 86box cfg),
# the user's MS-DOS 7.1 HIMEM-only boot: HDPMI32I, CDSET\CDON.BAT (REL's UCDD.EXE + SHSUCDX.COM), SBEMU /VCDA:100,
# UCDD -mount A.CUE (data + 3 tone tracks of SECS+10 s), then twice: SBDIAG START, CDPQ 2 for SECS s (mailbox flag 40 +
# pos), SBDIAG. Appends "== LABEL" + CDPQ verdicts + SBDIAG CPU lines to /tmp/cd86.txt. One run at a time (timing).
# Needs: mtools, nasm-free, DJGPP (env DJGPP, default /home/claude/djgpp/bin), store-86rig (B86, ROMS86), store-dos71.
L=$1; REL=$2; SECS=${3:-20}; MAX=${MAX:-900}; T=$(cd "$(dirname "$0")" && pwd); TR=$(dirname "$T")
B86=${B86:-/home/claude/86box/src/build/src/86Box}; ROMS86=${ROMS86:-/home/claude/86box/roms}; DJ=${DJGPP:-/home/claude/djgpp/bin}
R=/tmp/cd86/root-$L V=/tmp/cd86/vm-$L; rm -rf $R $V; mkdir -p $R/SC55 $R/HDPMI $R/CDSET $R/CDT $V /tmp/cd86/src-$L
ps aux | grep -c "[b]uild/src/86Box" | grep -qx 0 || { echo "another 86Box runs - stop it first"; exit 2; }
cp $REL/FILES/SC55/SBEMU.EXE $REL/FILES/SC55/SBDIAG.EXE $R/SC55/; cp $REL/FILES/HDPMI/HDPMI32I.EXE $R/HDPMI/
cp $REL/FILES/CDSET/UCDD.EXE $REL/FILES/CDSET/SHSUCDX.COM $REL/FILES/CDSET/CDCHK.COM $REL/FILES/CDSET/CDON.BAT $R/CDSET/
echo "CD86 TEST" > /tmp/cd86/src-$L/README.TXT
python3 $TR/mkcd.py cue /tmp/cd86/src-$L $R/CDT/A.CUE CD86 --audio 3 --secs $((SECS+10)) > /dev/null
"$DJ/i586-pc-msdosdjgpp-gcc" -O2 -o $R/CDT/CDPQ.EXE $T/cdpq.c || exit 2
cp -r /home/claude/vms/dos71/86box/nvr $V/
sed -e 's/^sndcard = .*/sndcard = es1371/' -e 's|^hdd_01_fn = .*|hdd_01_fn = hd.img|' -e '/^hdd_02/d' /home/claude/vms/dos71/86box/86box.cfg > $V/86box.cfg
D='SBDIAG START > NUL\r\nC:\\CDT\\CDPQ.EXE 2 C:\\CDPQ.TXT '$SECS' > NUL\r\nSBDIAG > C:\\DIAG%s.TXT\r\n'
printf "@ECHO OFF\r\nPATH C:\\\\DOS\r\nCALL C:\\\\CDSET\\\\CDON.BAT > C:\\\\CD.TXT\r\nC:\\\\HDPMI\\\\HDPMI32I.EXE -r -x\r\nCD \\\\SC55\r\nSBEMU.EXE /VCDA:100 > C:\\\\SB.TXT\r\nC:\\\\CDSET\\\\UCDD.EXE -mount C:\\\\CDT\\\\A.CUE >> C:\\\\CD.TXT\r\n$D$D""ECHO DONE> C:\\\\STAGE.TXT\r\n" 1 2 > $R/AUTOEXEC.BAT
cp --sparse=always ${DOS71:-/home/claude/vms/dos71/msdos71.img} $V/hd.img; mcopy -o -s -i "$V/hd.img@@32256" $R/* ::/ || exit 1
( cd $V; QT_QPA_PLATFORM=offscreen ALSOFT_DRIVERS=null SDL_AUDIODRIVER=dummy exec $B86 -R $ROMS86 -N -L $V/86box.log -P $V > $V/stdout.log 2>&1 ) & PID=$!
t0=$(date +%s)
while sleep 10; do
  mtype -i "$V/hd.img@@32256" ::/STAGE.TXT 2>/dev/null | grep -q DONE && break
  [ $(( $(date +%s) - t0 )) -gt $MAX ] && { echo "TIMEOUT"; break; }
done
kill -9 $PID 2>/dev/null; pkill -9 -f "86Box.*-P $V"; sleep 1
{ echo "== $L"; for f in CDPQ.TXT DIAG1.TXT DIAG2.TXT; do mtype -i "$V/hd.img@@32256" ::/$f 2>/dev/null | tr -d '\r'; done |
  grep -E "PASS|FAIL|interrupts \(|uses .* of the CPU|DOS clock" | head -30; } | tee -a /tmp/cd86.txt
