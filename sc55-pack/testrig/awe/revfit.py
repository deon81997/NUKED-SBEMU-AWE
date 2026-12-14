#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU (AWE test rig)
"""revfit.py DRY.wav TARGET.wav t0 t1 [-j] [-lag S] - how much reverb a recording has, measured against our DRY render
of the same MIDI (awemid -x). TARGET = a real-card clip (KITR) or our own wet render: the same analysis on both, so the
method's bias cancels in the comparison.
Per octave band (125 Hz - 8 kHz), 10 ms band energies; TARGET span t0-t1 is aligned to DRY (onset cross-correlation,
global lag then 3 s windows -> linear time map: lag + tempo ratio). Fit E_T(t) = a*E_D(t) + b*sum_k E_D(t-d-k)*exp(-k/tau)
in the log domain (noise floor = TARGET's 2nd percentile). Reports per band: RT60 (= 13.8 tau), pre-delay d (ms), wet
level W = reverb energy / direct energy for a steady input (b*tau'/a, dB), fit error, and the tail's L/R correlation
(frames where the reverb term is > 3x the direct one; STFT cross-spectrum, 1 = mono). DRY must have the same sends as TARGET's reverb input (uniform
CC91 in the song, e.g. Duke GRABBAG: every channel 100). Resampling: resample_poly only."""
import sys, json, wave, numpy as np
from math import gcd
from scipy.signal import resample_poly, lfilter
from scipy.optimize import least_squares
R = 44100; HOP = 441; N = 1024
BANDS = [125, 250, 500, 1000, 2000, 4000, 8000]

def load(fn):
    w = wave.open(fn); r = w.getframerate(); c = w.getnchannels()
    x = np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(np.float64).reshape(-1, c) / 32768
    if c == 1: x = np.repeat(x, 2, 1)
    if r != R: g = gcd(R, r); x = resample_poly(x, R // g, r // g, axis=0)
    return x

def onset(m):
    n = len(m) // 220; e = 10 * np.log10((m[:n * 220].reshape(n, 220) ** 2).mean(1) + 1e-10)   # 5 ms
    o = np.maximum(np.diff(e, prepend=e[0]), 0); return o - o.mean()

def align(dry, tgt, t0, t1, lag0=None):
    """linear map target time (s) -> dry time: global onset cross-correlation, then 3 s windows (+-150 ms)"""
    od, ot = onset(dry.mean(1)), onset(tgt.mean(1))
    s0, s1 = int(t0 * 200), int(t1 * 200); seg = ot[s0:s1]
    if lag0 is None: g = int(np.argmax(np.correlate(od, seg, 'valid')))      # seg[i] ~ od[g + i]
    else: g = int(round(lag0 * 200))
    pts = []
    for w0 in range(0, len(seg) - 600, 200):
        lo = g + w0 - 30
        if lo < 0 or lo + 660 > len(od): continue
        l = int(np.argmax(np.correlate(od[lo:lo + 660], seg[w0:w0 + 600], 'valid')))
        pts.append(((s0 + w0 + 300) / 200, (lo + l + 300) / 200))
    p = np.array(pts); A = np.c_[p[:, 0], np.ones(len(p))]
    for _ in range(3):                                # robust line fit
        c, *_ = np.linalg.lstsq(A, p[:, 1], rcond=None); r = p[:, 1] - A @ c
        k = np.abs(r) <= max(0.015, 2.5 * np.median(np.abs(r))); A, p = A[k], p[k]
    return c, np.median(np.abs(r)) * 1000, len(p)

def bandE(x, times):                 # x stereo, frame centres (s) -> E[band, frame, ch]
    win = np.hanning(N); f = np.fft.rfftfreq(N, 1 / R)
    sel = [(f >= b / np.sqrt(2)) & (f < b * np.sqrt(2)) for b in BANDS]
    E = np.zeros((len(BANDS), len(times), 3))     # L, R energy, Re(L conj R)
    for j, t in enumerate(times):
        i = int(t * R) - N // 2
        if i < 0 or i + N > len(x): continue
        X = np.fft.rfft(x[i:i + N] * win[:, None], axis=0); S = np.abs(X) ** 2; C = (X[:, 0] * np.conj(X[:, 1])).real
        for k, s in enumerate(sel): E[k, j, :2] = S[s].sum(0); E[k, j, 2] = C[s].sum()
    return E

GR = [(-2, 2), (3, 5), (6, 10), (11, 20), (21, 40), (41, 80), (81, 160), (161, 300)]   # tap groups, 10 ms frames
GMS = ['0', '30-50', '60-100', '110-200', '210-400', '410-800', '810-1600', '1610-3000']

def fit(ed, et):
    """energy impulse response in tap groups (non-negative): E_T(t) = sum_g h_g * sum_{k in g} E_D(t-k) + floor,
    relative-error weights. Returns per group the energy density re the direct tap (dB per 10 ms frame)."""
    from scipy.optimize import nnls
    n = len(ed); c = np.r_[0, np.cumsum(ed)]
    def win(k0, k1):                   # sum_{k=k0..k1} ed[t-k]
        t = np.arange(n); hi = np.clip(t - k0 + 1, 0, n); lo = np.clip(t - k1, 0, n); return c[hi] - c[lo]
    A = np.c_[[win(*g) for g in GR]].T; A = np.c_[A, np.ones(n)]
    w = 1 / (et + np.percentile(et, 20) + 1e-14)
    v = slice(GR[-1][1], n - 2)
    h, _ = nnls(A[v] * w[v, None], et[v] * w[v])
    model = A @ h
    err = float(np.sqrt(np.mean(np.log((model[v] + 1e-14) / (et[v] + 1e-14)) ** 2)))
    dens = [10 * np.log10(h[j] / (h[0] / 5 + 1e-30) + 1e-30) for j in range(1, len(GR))]   # per frame, re direct per frame
    tot = sum(h[j] * (GR[j][1] - GR[j][0] + 1) for j in range(1, len(GR)))
    return dict(dens=dens, wet=10 * np.log10(tot / (h[0] + 1e-30) + 1e-30), err=err), (A[:, 0] * h[0], A[:, 1:-1] @ h[1:-1])

def offsets(ed3, et3, ms=(20, 50, 100, 150, 200, 300, 400)):
    """events: the DRY band energy falls >= 20 dB within 50 ms and stays >= 20 dB under the level before for 300 ms
    (every note in that band ended). TARGET level at ms after the fall, relative to its level in the 50 ms before
    (median over events, dB); TARGET L/R correlation (cross-spectrum) over 50-300 ms after."""
    ed = ed3[:, :2].sum(1); ld = 10 * np.log10(ed + 1e-14); lt = 10 * np.log10(et3[:, :2].sum(1) + 1e-14)
    ev, last = [], -99
    for i in range(10, len(ld) - 45):
        pre = ld[i - 5:i].mean()
        if i - last > 30 and ld[i - 1] > ld[i] + 1 and ld[i:i + 5].max() < pre - 3 and ld[i + 5:i + 30].max() < pre - 20 \
                and pre > np.percentile(ld, 30):
            ev.append(i); last = i
    if len(ev) < 4: return None
    cur = np.array([[lt[i + m // 10] - lt[i - 5:i].mean() for m in ms] for i in ev])
    sl = np.concatenate([np.arange(i + 5, i + 30) for i in ev])
    c = float(et3[sl, 2].sum() / np.sqrt(et3[sl, 0].sum() * et3[sl, 1].sum()))
    return dict(n=len(ev), curve=[float(v) for v in np.median(cur, 0)], corr=c)

def main():
    a = sys.argv[1:]; js = '-j' in a; a = [x for x in a if x != '-j']
    lag0 = None
    if '-lag' in a: i = a.index('-lag'); lag0 = float(a[i + 1]); del a[i:i + 2]
    dry, tgt = load(a[0]), load(a[1]); t0, t1 = float(a[2]), float(a[3])
    (ratio, off), jit, npts = align(dry, tgt, t0, t1, lag0)
    tt = np.arange(t0, t1, HOP / R); td = tt * ratio + off
    ok = (td > 0.05) & (td < len(dry) / R - 0.05); tt, td = tt[ok], td[ok]
    ED, ET = bandE(dry, td), bandE(tgt, tt)
    print('align: dry = %.4f * t %+.3f s (tempo %.4f), %d windows, residual %.0f ms' % (ratio, off, ratio, npts, jit))
    out = {}
    print('energy IR per 10 ms re direct (dB) at ms ' + ' '.join('%8s' % g for g in GMS[1:]) + ' | wet dB err | L/R corr tail(fr)/direct')
    for k, b in enumerate(BANDS):
        ed, et = ED[k, :, :2].sum(1), ET[k, :, :2].sum(1)
        r, (dd, rr) = fit(ed, et)
        m = rr > 3 * dd
        # tail correlation from band energies is not possible; use the STFT-free proxy: L/R energy-envelope correlation
        coh = lambda E, m: float(E[k, m, 2].sum() / np.sqrt(E[k, m, 0].sum() * E[k, m, 1].sum()))
        r['tailcorr'] = coh(ET, m) if m.sum() > 20 else float('nan'); r['tailfr'] = int(m.sum())
        r['dircorr'] = coh(ET, dd > 3 * rr) if (dd > 3 * rr).sum() > 20 else float('nan')
        out[b] = r
        print('%5d %s | %+5.1f %.2f | %5.2f (%4d) / %5.2f' % (b, ' '.join('%8.1f' % v for v in r['dens']), r['wet'], r['err'], r['tailcorr'], m.sum(), r['dircorr']))
    print('offset decay (dB re level before, median) at ms 20 50 100 150 200 300 400 | tail L/R corr | events')
    for k, b in enumerate(BANDS):
        o = offsets(ED[k], ET[k])
        if o: out[b]['off'] = o; print('%5d  %s | %5.2f | %d' % (b, ' '.join('%6.1f' % v for v in o['curve']), o['corr'], o['n']))
        else: print('%5d  (too few events)' % b)
    if js: print(json.dumps(out))
main()
