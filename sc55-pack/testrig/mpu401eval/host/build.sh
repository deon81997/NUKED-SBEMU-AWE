#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU
# build.sh UPSTREAM_SBEMU_DIR - host tempo test of upstream sbemu/mpu401.c (as is, and with sched-fix.diff + catch-up).
#   UPSTREAM_SBEMU_DIR = a crazii/SBEMU checkout at 6e22117 (git clone https://github.com/crazii/SBEMU)
H=$(cd "$(dirname "$0")" && pwd); U=${1:-/tmp/dl/sbemu-up}; O=${O:-/tmp/mpe}; mkdir -p $O
cp $U/sbemu/mpu401.c $O/mpu401fix.c && patch -s $O/mpu401fix.c < $H/sched-fix.diff || exit 1
gcc -O1 -w -I$H -I$U/sbemu -DMPU_SRC="\"$U/sbemu/mpu401.c\"" $H/hostseq.c -o $O/hostseq || exit 1
gcc -O1 -w -I$H -I$U/sbemu -DCATCHUP -DMPU_SRC="\"$O/mpu401fix.c\"" $H/hostseq.c -o $O/hostseq-fix || exit 1
echo "== upstream as is"; $O/hostseq; echo "== sched-fix.diff + catch-up after the game answers"; $O/hostseq-fix
