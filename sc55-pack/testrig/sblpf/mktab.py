#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU
# mktab.py > sbemu/sblpf_tab.h : coefficient table for the low-rate Sound Blaster PCM low-pass (sbemu/sblpf.h).
# 6th-order elliptic (0.5 dB ripple, 60 dB stop) as 3 biquads, Q24, for normalized cutoffs r = fc / card rate
# 0.030 .. 0.400 in steps of 0.002 (index = r * 500 - 15). No FPU at run time: the ISR picks a row.
import numpy as np, scipy.signal as sg
Q = 24; R0, R1, STEP = 30, 400, 2      # r in thousandths
rows = []
for k in range(R0, R1 + 1, STEP):
    sos = sg.ellip(6, 0.5, 60, 2 * k / 1000.0, output='sos')
    q = np.round(sos * (1 << Q)).astype(np.int64)
    rows.append([int(v) for s in q for v in (s[0], s[1], s[2], s[4], s[5])])
print('/* made by testrig/sblpf/mktab.py: 6th-order elliptic low-pass (0.5 dB / 60 dB), 3 biquads b0 b1 b2 a1 a2, Q24 */')
print('#define SBLPF_Q %d' % Q)
print('#define SBLPF_R0 %d /* first row: r = fc / output rate in thousandths */' % R0)
print('#define SBLPF_R1 %d' % R1)
print('#define SBLPF_RSTEP %d' % STEP)
print('static const int32_t SBLPF_Tab[%d][15] = {' % len(rows))
for k, r in zip(range(R0, R1 + 1, STEP), rows):
    print('    {%s}, /* r %.3f */' % (', '.join(str(v) for v in r), k / 1000.0))
print('};')
