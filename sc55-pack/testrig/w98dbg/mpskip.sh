#!/bin/sh
# mpskip.sh LOG - for hmi98.sh mpskip: wait until MIDPLAY talks to the MPU (S line mpu>0), play 40 s, press N 8 times
# 4 s apart (skip tracks, the user's 11/28 "silence after skipping"), let it run 120 s, then Esc. Marks go into keys.log.
L=$1; Q="python3 /home/claude/vms/bin/q.py"; export QSOCK=/tmp/w98t/q.sock
for i in $(seq 900); do grep -qE 'VXD S vm=.* mpu=[1-9]' $L 2>/dev/null && break; sleep 1; done
echo "$(date +%T) midplay seen"; sleep 40
for i in 1 2 3 4 5 6 7 8; do $Q key n >/dev/null; echo "$(date +%T) N $i"; sleep 4; done
sleep 120; $Q shot mpskip-end >/dev/null; echo "$(date +%T) esc"; $Q key esc >/dev/null
