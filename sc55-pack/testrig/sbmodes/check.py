#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU
# check.py WAV - SBMODES' tones (440 u8, 660 s8, 880 s16, 1100 u16 Hz) in a recording: every 50 ms frame with sound
# gets its main frequency and THD+N (all but the tone, dB below it). Prints, per expected tone, how many frames carry
# it and their median THD+N. Clean = all four present, median below -30 dB; a wrong sign or width shows as a missing
# tone (wrong pitch / noise) or THD+N around -10..0 dB. (QEMU's WAV clock squeezes the tones, so no gap timing.)
import sys, numpy as np, scipy.io.wavfile as wf
sr, x = wf.read(sys.argv[1]); x = x.astype(float); x = x.mean(axis=1) if x.ndim > 1 else x
n = sr // 20; w = np.hanning(n); f = np.fft.rfftfreq(n, 1 / sr); res = {440: [], 660: [], 880: [], 1100: []}; other = 0
for i in range(0, len(x) - n, n):
    seg = x[i:i + n]
    if np.sqrt(np.mean(seg ** 2)) < 32768 * 10 ** (-40 / 20): continue
    X = np.abs(np.fft.rfft(seg * w)) ** 2; k = int(np.argmax(X)); band = (f > f[k] - 60) & (f < f[k] + 60)
    thd = 10 * np.log10(X[(f > 30) & ~band].sum() / X[band].sum() + 1e-20)
    t = min(res, key=lambda h: abs(h - f[k]))
    if abs(t - f[k]) < 25: res[t].append(thd)
    else: other += 1
bad = 0
for h, v in res.items():
    m = float(np.median(v)) if v else 0.0; b = (len(v) < 4) or m > -30; bad += b
    print('%5d Hz %-16s %3d frames  median THD+N %6.1f dB  %s' % (h, {440: '8-bit unsigned', 660: '8-bit signed', 880: '16-bit signed', 1100: '16-bit unsigned'}[h], len(v), m, 'BAD' if b else 'ok'))
print('frames at another pitch: %d' % other); print('FAIL' if bad else 'PASS')
