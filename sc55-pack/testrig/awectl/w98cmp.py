#!/usr/bin/env python3
"""w98cmp.py DEF.WAV CTL.WAV - band levels of SC55W's REC.WAV (AWE32 MIDI Synth playing 02.mid) default vs
/AWEBASS:12 /AWETREB:-6 /AWER:50 /AWEC:0 /AWEREV:5: low band up, high band down. Last line PASS/FAIL."""
import sys, numpy as np, wave
def load(p):
    w = wave.open(p); a = np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(float).reshape(-1, w.getnchannels()).mean(1)
    nz = np.nonzero(np.abs(a) > 300)[0]; return a[nz[0]:nz[-1]], w.getframerate()
def bands(a, r):
    f = np.fft.rfftfreq(len(a), 1 / r); p = np.abs(np.fft.rfft(a * np.hanning(len(a)))) ** 2
    b = lambda lo, hi: 10 * np.log10(p[(f >= lo) & (f < hi)].sum() + 1)
    return b(40, 120) - b(500, 2000), b(6000, 11000) - b(500, 2000)
(d, r), (c, _) = load(sys.argv[1]), load(sys.argv[2])
dl, dh = bands(d, r); cl, ch = bands(c, r)
print('default: low %.1f high %.1f dB (vs mid); settings: low %.1f high %.1f; change low %+.1f high %+.1f' % (dl, dh, cl, ch, cl - dl, ch - dh))
print('PASS' if cl - dl > 4 and ch - dh < -3 else 'FAIL')
