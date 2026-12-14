#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU (AWE test rig)
"""irm.py DRY.wav WET.wav [-j] - our engine's effect impulse response: WET - DRY (same click rendered with and without
the effects, awemid -x) = the effect return. Per octave: EDT and T20 (Schroeder, x6 / x3 -> RT60), first arrival after
the dry onset (pre-delay, ms; -40 dB of the return's peak), return energy vs the dry click (dB), tail L/R correlation
(band-passed, after 50 ms). Broadband line first."""
import sys, json, wave, numpy as np
from scipy.signal import butter, sosfiltfilt
R = 44100
def load(fn):
    w = wave.open(fn); assert w.getframerate() == R
    return np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(np.float64).reshape(-1, 2) / 32768
def sch(e):
    s = np.cumsum(e[::-1])[::-1]; return 10 * np.log10(s / s[0] + 1e-30)
def tcross(c, db): i = np.argmax(c <= db); return i / R if c[i] <= db else np.nan
def stats(d, w, lo=None, hi=None):
    if lo:
        sos = butter(4, [lo, min(hi, R / 2 * 0.95)], 'bandpass', fs=R, output='sos'); d = sosfiltfilt(sos, d, axis=0); w = sosfiltfilt(sos, w, axis=0)
    on = np.argmax(np.abs(d).sum(1) > np.abs(d).max() * 0.05)
    x = (w - d)[on:]; e = (x ** 2).sum(1)
    c = sch(e)
    edt = tcross(c, -10) * 6; t20 = (tcross(c, -25) - tcross(c, -5)) * 3
    env = np.sqrt(np.convolve(e, np.ones(44) / 44, 'same')); pre = np.argmax(env > env.max() * 0.01) / R * 1000
    lvl = 10 * np.log10(e.sum() / ((d[on:] ** 2).sum() + 1e-30) + 1e-30)
    t = x[int(0.05 * R):int(0.05 * R) + R]
    corr = float(np.corrcoef(t[:, 0], t[:, 1])[0, 1]) if np.abs(t).sum() > 0 else float('nan')
    return dict(edt=edt, t20=t20, pre=pre, lvl=lvl, corr=corr)
d, w = load(sys.argv[1]), load(sys.argv[2]); n = min(len(d), len(w)); d, w = d[:n], w[:n]
out = {'all': stats(d, w)}
for b in [125, 250, 500, 1000, 2000, 4000, 8000]: out[b] = stats(d, w, b / 2 ** 0.5, b * 2 ** 0.5)
print('band    EDT s   T20 s  pre ms  return dB  tail L/R corr')
for k, r in out.items(): print('%-5s  %6.2f  %6.2f  %6.1f  %+8.1f  %6.2f' % (k, r['edt'], r['t20'], r['pre'], r['lvl'], r['corr']))
if '-j' in sys.argv: print(json.dumps({str(k): v for k, v in out.items()}))
