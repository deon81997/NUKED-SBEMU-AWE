#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU (testrig/midawe)
# keys.sh V "t:key t:key ..." : waits for C:\GO.TXT in V/hd.img, then at t seconds after it holds key (xdotool name;
# "shot" = screenshot V/s<t>.png) on the 86Box window (Xvfb :86)
V=$1; export DISPLAY=:86
until mtype -i "$V/hd.img@@32256" ::/GO.TXT >/dev/null 2>&1; do sleep 1; done; t0=$(date +%s.%N)
W=$(xdotool search --name "86Box" | head -1)
for e in $2; do t=${e%%:*}; k=${e#*:}
  while [ $(echo "$(date +%s.%N) - $t0 < $t" | bc) = 1 ]; do sleep 0.2; done
  if [ "$k" = shot ]; then import -window root $V/s$t.png 2>/dev/null
  else xdotool windowactivate --sync $W 2>/dev/null; xdotool keydown $k; sleep 0.35; xdotool keyup $k; fi
done
