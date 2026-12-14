#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU
# comcmp.py SCRIPT.TXT NAME.com1 - mpu401-eval: what reached COM1 (SBEMU /MCOM:1) vs what a real MPU-401 puts on the
# cable for an MPUPLAY script (testrig/midi/midicap.py's reference model; intelligent mode = D0h/DFh messages, E0h-EFh
# parameters swallowed). Compares MIDI events (running status expanded). Last line PASS/FAIL.
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'midi'))
import midicap
sc = open(sys.argv[1]).read().split()
writes = [(1 if t[0] == 'C' else 0, int(t[1:], 16)) for t in sc if t[0] in 'CD']
slots = {}
cable, ign = midicap.model(writes, slots)
exp = midicap.events(bytes(cable))
got = midicap.events(bytes(int(x, 16) for x in open(sys.argv[2]).read().split()))
midicap.QUEUE_MAX = 0
ok = midicap.compare(os.path.basename(sys.argv[2]), got, exp, False)
print('%s events got %d expected %d %s' % (os.path.basename(sys.argv[2]), len(got), len(exp), 'PASS' if ok else 'FAIL'))
sys.exit(0 if ok else 1)
