#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU
# cdrig.sh TAG MODE [REL] - virtual CD + CD-Audio on the user's MS-DOS 7.1 (store-dos71), QEMU, one boot.
#   MODE hdpmi: HIMEM only, CDSET\HYBRID.BAT (CDON + HDPMI32I + SBEMU /VCDA:100).
#   MODE jemm:  JEMMEX in CONFIG.SYS, CDON.BAT, SC55JEM.BAT (JLOAD QPIEMU = real-mode trap + HDPMI32I + SBEMU /VCDA).
#   Then: mount T.ISO -> CDCHK2 (every file + seeks) + MSCDX vs the image, unmount (M:\ gone), mount A.CUE (data +
#   3 tone tracks) -> MSCDX (PLAY, Q-channel) + CDPQ 2 (PLAY accepted; QEMU AC97 never mixes - not a failure, CD-Audio mixing = cd86.sh on 86Box), unmount,
#   RTEOI.COM (rotating EOI A0h/E7h on the master PIC with SBEMU resident: the PC keeps running, timer ticks).
#   Result: /tmp/cdr-TAG-MODE/RESULT.LOG (+ CD.LOG MX1.TXT MX2.TXT SBLOG.TXT).
# Env: REL (default /home/claude/rel/NUKEDSB), IMG (default /home/claude/vms/dos71/msdos71.img), ROMS, TMO (default 400),
#      DJGPP (default /home/claude/djgpp/bin). Needs mtools, nasm, qemu-system-i386.
set -u
T=$(cd "$(dirname "$0")" && pwd); TR=$(dirname "$T")
TAG=$1 MODE=$2; REL=${3:-${REL:-/home/claude/rel/NUKEDSB}}; IMG=${IMG:-/home/claude/vms/dos71/msdos71.img}
ROMS=${ROMS:-/home/claude/tmp/p52/NUKEDSB/FILES/ROMS}; W=/tmp/cdr-$TAG-$MODE; DJ=${DJGPP:-/home/claude/djgpp/bin}
rm -rf "$W"; mkdir -p "$W/NUKEDSB" "$W/CDT" "$W/src/GAME/DATA"; cp -r "$REL"/. "$W/NUKEDSB/"
cp "$ROMS"/M2_*.BIN "$W/NUKEDSB/FILES/ROMS/" 2>/dev/null
# test discs: a few files incl. a 300 KB BIG.DAT for seeks
echo "CD TOOLS TEST DISC" > "$W/src/README.TXT"; head -c 307200 /dev/urandom > "$W/src/GAME/DATA/BIG.DAT"
head -c 5000 /dev/urandom > "$W/src/GAME/SETUP.EXE"
python3 "$TR/mkcd.py" iso "$W/src" "$W/CDT/T.ISO" CDTOOLS > /dev/null
python3 "$TR/mkcd.py" cue "$W/src" "$W/CDT/A.CUE" CDTAUDIO --audio 3 --secs 8 > /dev/null
for c in cdchk2 mscdx; do "$DJ/i586-pc-msdosdjgpp-gcc" -O2 -o "$W/CDT/${c^^}.EXE" "$TR/cdtest/$c.c" || exit 2; done
"$DJ/i586-pc-msdosdjgpp-gcc" -O2 -o "$W/CDT/CDPQ.EXE" "$T/cdpq.c" || exit 2
nasm -f bin -o "$W/CDT/RTEOI.COM" "$T/rteoi.asm" || exit 2
printf '\xb4\x0d\xcd\x21\xc3' > "$W/CDT/FLUSH.COM"   # INT 21h AH=0Dh: write DOS buffers, else FINAL.LOG stays 0 bytes on disk
cp --sparse=always "$IMG" "$W/c.img"
OFF=$(python3 -c "import sys;b=open(sys.argv[1],'rb').read(512);print(int.from_bytes(b[454:458],'little')*512)" "$W/c.img")
M="$W/c.img@@$OFF"
if [ "$MODE" = jemm ]; then MM='DEVICE=C:\NUKEDSB\FILES\JEMM\JEMMEX.EXE X2MAX=8192 NOEMS'; else MM='DEVICE=C:\DOS\HIMEM.SYS'; fi
printf '%s\r\nDOS=HIGH,UMB\r\nFILES=40\r\nBUFFERS=20\r\nLASTDRIVE=Z\r\n' "$MM" > "$W/CONFIG.SYS"
mcopy -o -i "$M" "$W/CONFIG.SYS" ::CONFIG.SYS; mcopy -s -i "$M" "$W/NUKEDSB" "$W/CDT" ::
if [ "$MODE" = jemm ]; then START='CALL C:\CDSET\CDON.BAT >> C:\CD.LOG
CALL C:\SC55\SC55JEM.BAT > C:\SB.LOG'; else START='CALL C:\CDSET\HYBRID.BAT > C:\SB.LOG'; fi
cat > "$W/CR.BAT" <<EOF
@ECHO OFF
VER > C:\RESULT.LOG
ECHO MODE $MODE >> C:\RESULT.LOG
CD \NUKEDSB
CALL SETUP.BAT C > C:\SETUP.LOG
CD \NUKEDSB
CALL CDINST.BAT C >> C:\SETUP.LOG
C:
CD \\
$START
C:
CD \CDT
C:\CDSET\UCDD.EXE >> C:\CD.LOG
FIND "uCDD link" C:\SC55\SBLOG.TXT >> C:\RESULT.LOG
C:\CDSET\UCDD.EXE -mount C:\CDT\T.ISO >> C:\CD.LOG
VOL M: > C:\VOL.TXT
FIND "CDTOOLS" C:\VOL.TXT > NUL
IF ERRORLEVEL 1 GOTO NOISO
ECHO ISO MOUNT OK >> C:\RESULT.LOG
CDCHK2.EXE M: C:\CDT\T.LST NUL C:\RESULT.LOG > NUL
MSCDX.EXE M C:\CDT\T.ISO C:\MX1.TXT > NUL
C:\CDSET\UCDD.EXE -unmount >> C:\CD.LOG
ECHO -- after unmount 1 >> C:\CD.LOG
C:\CDSET\UCDD.EXE >> C:\CD.LOG
C:\CDSET\UCDD.EXE -mount C:\CDT\A.CUE >> C:\CD.LOG
VOL M: > C:\VOL.TXT
FIND "CDTAUDIO" C:\VOL.TXT > NUL
IF ERRORLEVEL 1 GOTO NOCUE
ECHO CUE MOUNT OK (label CDTAUDIO, ISO gone) >> C:\RESULT.LOG
CDCHK2.EXE M: C:\CDT\A.LST NUL C:\RESULT.LOG > NUL
MSCDX.EXE M C:\CDT\A.BIN C:\MX2.TXT > NUL
CDPQ.EXE 2 C:\RESULT.LOG > NUL
IF ERRORLEVEL 1 ECHO CDPQ 2 no mix in QEMU (AC97 stream idle here; CD-Audio is checked on 86Box: cd86.sh) >> C:\RESULT.LOG
C:\CDSET\UCDD.EXE -unmount >> C:\CD.LOG
ECHO -- after unmount 2 >> C:\CD.LOG
C:\CDSET\UCDD.EXE >> C:\CD.LOG
RTEOI.COM >> C:\RESULT.LOG
IF ERRORLEVEL 1 GOTO FAIL
FIND /C "BAD" C:\MX1.TXT >> C:\RESULT.LOG
FIND /C "BAD" C:\MX2.TXT >> C:\RESULT.LOG
ECHO PASS >> C:\RESULT.LOG
ECHO PASS >> C:\FINAL.LOG
GOTO END
:NOISO
ECHO FAIL ISO not mounted >> C:\RESULT.LOG
GOTO END
:NOCUE
ECHO FAIL CUE not mounted >> C:\RESULT.LOG
GOTO END
:FAIL
ECHO FAIL >> C:\RESULT.LOG
:END
IF NOT EXIST C:\FINAL.LOG ECHO FAIL >> C:\FINAL.LOG
C:\CDT\FLUSH.COM
EOF
sed -i 's/$/\r/' "$W/CR.BAT"
QAUDIO=${QAUDIO:-none,id=snd,timer-period=2000} "$TR/common/run.sh" -l FINAL.LOG -i -t "${TMO:-400}" -s "$W/end.png" -k "$W/c.img" "$W/CR.BAT" > "$W/FINAL.LOG" 2> "$W/run.err"; rc=$?
for f in RESULT.LOG CD.LOG MX1.TXT MX2.TXT SB.LOG SETUP.LOG SC55/SBLOG.TXT; do mtype -i "$M" "::$f" > "$W/$(basename $f)" 2>/dev/null; done
cat "$W/RESULT.LOG"; exit $rc
