#!/bin/sh
# build.sh [OLDREF] [UPSTREAM_CLONE]: render-<variant> binaries in /tmp/opl3latch/bin
#   fast_old / w98_old = OLDREF (default origin/main), fast_new / w98_new = working tree,
#   ref_cfe = upstream cfedb09 (base of -fast), ref_cfefix = cfedb09 + 267ec68's mix patch,
#   ref_765 = upstream 765ec96, ref_head = upstream 267ec68, fast_*_nq = built without OPL_QUIRK_CHANNELSAMPLEDELAY. capture = AdPlug logger (apt libadplug-dev).
set -e
H=$(cd "$(dirname "$0")" && pwd); P=$(cd "$H/../.." && pwd); OLD=${1:-origin/main}; UP=${2:-/tmp/dl/nopl3}
[ -d "$UP" ] || git clone -q https://github.com/nukeykt/Nuked-OPL3 "$UP"
B=/tmp/opl3latch/bin; S=/tmp/opl3latch/src; rm -rf $S; mkdir -p $B $S
src() { mkdir -p $S/$1; }
src fast_old; for f in opl3.c opl3.h wf_rom.h; do git -C "$P" show $OLD:sc55-pack/third_party/nuked-opl3-fast/$f > $S/fast_old/$f; done
src fast_new; cp "$P"/third_party/nuked-opl3-fast/opl3.[ch] "$P"/third_party/nuked-opl3-fast/wf_rom.h $S/fast_new/
src w98_old; git -C "$P" show $OLD:sc55-pack/win98/third_party/opl3.c > $S/w98_old/opl3.c; git -C "$P" show $OLD:sc55-pack/win98/third_party/opl3.h > $S/w98_old/opl3.h
src w98_new; cp "$P"/win98/third_party/opl3.[ch] $S/w98_new/
for v in ref_cfe:cfedb09 ref_765:765ec96 ref_head:267ec68; do n=${v%%:*}; c=${v#*:}; src $n
  git -C "$UP" show $c:opl3.c > $S/$n/opl3.c; git -C "$UP" show $c:opl3.h > $S/$n/opl3.h; done
src ref_cfefix; cp $S/ref_cfe/* $S/ref_cfefix/; git -C "$UP" diff 267ec68^ 267ec68 -- opl3.c | (cd $S/ref_cfefix && patch -s -p1)
for d in $S/*; do gcc -O2 -I$d -o $B/render-$(basename $d) "$H/render.c" $d/opl3.c; done
for v in fast_old fast_new; do gcc -O2 -DOPL_QUIRK_CHANNELSAMPLEDELAY=0 -I$S/$v -o $B/render-${v}_nq "$H/render.c" $S/$v/opl3.c; done
g++ -O2 -I/usr/include/libbinio -o $B/capture "$H/capture.cpp" -ladplug -lbinio
ls $B
