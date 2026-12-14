#!/bin/bash
# perf86.sh LABEL SBEMU.EXE EVFILE ["SBEMU options"] [seconds] [maxsecs]: OPL CPU load on 86Box P3B-F Pentium II 450 + ES1371
# (smoke86.sh pattern, Qt 86Box from store-86rig, disk + cfg + nvr from store-dos71): HDPMI + SBEMU, SBDIAG START,
# OPLPLAY (this dir) plays EVFILE in real time for 40 s, SBDIAG report. Appends to /tmp/perf86.txt.
# Needs output/sbdiag.exe, OPLPLAY.EXE (i586-pc-msdosdjgpp-gcc -O2 -o OPLPLAY.EXE oplplay.c), HDPMI32I (HDPMI=, default
# the release zip unpacked at /home/claude/rel). Never with another 86Box/QEMU running (2 cores).
L=$1; X=$2; E=$3; OPTS=${4:-/FMCORE:1}; S=${5:-40}; MAX=${6:-600}
H=$(cd "$(dirname "$0")" && pwd); P=$(cd "$H/../.." && pwd)
B86=${B86:-/home/claude/86box/src/build/src/86Box}; ROMS=${ROMS:-/home/claude/86box/roms}
R=/tmp/perf86/root-$L V=/tmp/perf86/vm-$L; rm -rf $R $V; mkdir -p $R/SC55 $R/HDPMI $V
[ $(pgrep -c -f "build/src/86Box|qemu-system") = 0 ] || { echo "another emulator is running"; exit 2; }
cp "$X" $R/SC55/SBEMU.EXE; cp $P/output/sbdiag.exe $R/SC55/SBDIAG.EXE; cp $H/OPLPLAY.EXE $R/; cp "$E" $R/T.EV
cp ${HDPMI:-/home/claude/rel/NUKEDSB/FILES/HDPMI/HDPMI32I.EXE} $R/HDPMI/; cp -r /home/claude/vms/dos71/86box/nvr $V/
sed -e 's/^sndcard = .*/sndcard = es1371/' -e 's|^hdd_01_fn = .*|hdd_01_fn = hd.img|' -e '/^hdd_02/d' /home/claude/vms/dos71/86box/86box.cfg > $V/86box.cfg
printf '@ECHO OFF\r\nSET BLASTER=A220 I5 D1 T6 P330\r\nC:\\HDPMI\\HDPMI32I.EXE -r -x\r\nC:\\SC55\\SBEMU.EXE %s > C:\\SB.TXT\r\nC:\\SC55\\SBDIAG.EXE START > NUL\r\nC:\\OPLPLAY.EXE C:\\T.EV %s > C:\\OP.TXT\r\nC:\\SC55\\SBDIAG.EXE > C:\\DIAG.TXT\r\nECHO DONE> C:\\STAGE.TXT\r\n' "$OPTS" $S > $R/AUTOEXEC.BAT
cp --sparse=always ${DOS71:-/home/claude/vms/dos71/msdos71.img} $V/hd.img; mcopy -o -s -i "$V/hd.img@@32256" $R/* ::/ || exit 1
# WAV=1: 86Box's sound to $V/out.wav through OpenAL Soft's wave backend (paced in real time)
if [ -n "$WAV" ]; then printf '[general]\ndrivers=wave\n[wave]\nfile=%s/out.wav\n' $V > $V/alsoft.conf; AL="ALSOFT_CONF=$V/alsoft.conf ALSOFT_DRIVERS=wave"; else AL="ALSOFT_DRIVERS=null"; fi
( cd $V; env QT_QPA_PLATFORM=offscreen $AL SDL_AUDIODRIVER=dummy $B86 -R $ROMS -N -L $V/86box.log -P $V > $V/stdout.log 2>&1 ) & PID=$!
t0=$(date +%s)
while sleep 10; do
  mtype -i "$V/hd.img@@32256" ::/STAGE.TXT 2>/dev/null | grep -q DONE && break
  [ $(( $(date +%s) - t0 )) -gt $MAX ] && { echo "TIMEOUT"; break; }
done
kill $PID 2>/dev/null; pkill -9 -f "86Box.*-P $V"; sleep 1
for f in SB.TXT OP.TXT DIAG.TXT; do mtype -i "$V/hd.img@@32256" ::/$f 2>/dev/null | tr -d '\r' > $V/$f; done
{ echo "== $L $(( $(date +%s) - t0 ))s"; grep -i -m2 "nuked\|opl" $V/SB.TXT; cat $V/OP.TXT; grep -a -i "uses .*CPU\|needs .*real time\|interrupts (\|opl\|fm " $V/DIAG.TXT; } | tee -a /tmp/perf86.txt
