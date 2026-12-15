#!/usr/bin/env python3
"""fxspec.py WET_DIR DRY_DIR : the integer reverb (emu8k.c fx_run) against float models, per t12_rev* render. The send is
rebuilt from the dry render (fx level 0): L + R = the voice before pan (pan gains sum to 255), x send FF.
Two models: CARD = the card-fitted reverb (86Box snd_emu8k.c "AWE32Emu", fitted on a real AWE32's line out) at 44.1 kHz;
HALF = what emu8k.c runs for the rooms (presets 0-5): the same rooms and early reflections at 22.05 kHz (pre-emphasis
x + 0.75 (x - x[-1]), pair average, halved lines, damping x 0.4, [.5 1 .5] back up). Echoes (6, 7) run at 44.1 kHz.
Checks: (1) the integer wet (render - dry) vs its model (HALF for rooms, CARD for echoes): SNR >= 25 dB, level within
0.5 dB; (2) rooms, HALF vs CARD on a 50 ms noise burst (low-passed at 10 kHz, as music; white noise adds 11-22 kHz aliases):
octave-band (125 Hz..8 kHz) wet levels within 1 dB and T20 within 10 %. Prints T20 / EDT (Schroeder, broadband), tail
L/R correlation and the return vs the dry note. Last line PASS or FAIL."""
import sys, os, wave, numpy as np
from scipy.signal import lfilter, butter, sosfilt
R = 44100
ROOM = [(0.613, 0.045, 0.347), (0.583, 0.08, 0.587), (0.647, 0.03, 0.620), (0.692, 0.09, 0.849),
        (0.672, 0.06, 0.988), (0.694, 0.10, 0.912)]
ER_TAP = [[57, 250, 327, 432, 596, 702, 778, 1030, 1135, 1388, 1493, 1570, 1646, 1927, 2003, 2197, 2273],
          [44, 220, 309, 397, 573, 662, 750, 1014, 1102, 1367, 1455, 1544, 1632, 1896, 1984, 2161, 2249]]
ER_HALF = [[28, 125, 164, 216, 298, 351, 389, 515, 568, 694, 746, 785, 823, 964, 1002, 1098, 1136],   # emu8k.c ER_L / ER_R
           [22, 110, 154, 198, 286, 331, 375, 507, 551, 684, 728, 772, 816, 948, 992, 1080, 1124]]
ER_W = [0.4528, 0.3256, 0.3362, 0.1924, 0.1673, 0.4171, 0.1225, 0.2145, 0.3240, 0.1304, 0.1673, 0.1871, 0.1265,
        0.1897, 0.1049, 0.0949, 0.0837]
ER_G = [0.639, 0.417, 0.409, 0.408, 0.324, 0.435]
ECHO = [(5149, (5060, 4906), 0.432, (0.945, 0.945)), (10408, (5094, 10187), 0.313, (0.915, 0.496))]
COMB = [1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617]; AP = [556, 441, 341, 225]

def delay(x, d): return np.r_[np.zeros(d), x[:len(x) - d]]

def room(x, p):
    size, damp, og = ROOM[p]; fb = 0.7 + size * 0.28; sc = x * (1 - fb); out = []
    for c in range(2):
        acc = np.zeros(len(x))
        for N in COMB:
            N += 23 * c; line = np.zeros(len(x) + N); st = 0.0   # line[n + N] = value written at n, read at n + N
            for b in range(0, len(x), N):
                e = min(len(x), b + N); o = line[b:e]
                s, zf = lfilter([1 - damp], [1, -damp], o, zi=[damp * st]); st = s[-1]
                line[b + N:e + N] = sc[b:e] + s * fb; acc[b:e] += o
        acc *= 0.125
        for N in AP:
            N += 23 * c; line = np.zeros(len(x) + N); y = np.zeros(len(x))
            for b in range(0, len(x), N):
                e = min(len(x), b + N); bo = line[b:e]
                line[b + N:e + N] = acc[b:e] + bo * 0.5; y[b:e] = bo - acc[b:e]
            acc = y
        er = sum(delay(x, t) * w for t, w in zip(ER_TAP[c], ER_W)) * ER_G[p]
        out.append(acc * og + er)
    return np.array(out).T

def room_half(x, p):
    size, damp, og = ROOM[p]; fb = 0.7 + size * 0.28; d = round(damp * 0.4 * 4096) / 4096   # emu8k.c rv_damp
    e = x + 0.75 * (x - np.r_[0.0, x[:-1]]); n = len(e) // 2; h = (e[0:2 * n:2] + e[1:2 * n:2]) / 2
    sc = h * (1 - fb); out = []
    for c in range(2):
        acc = np.zeros(n)
        for N in COMB:
            N = round((N + 23 * c) / 2); line = np.zeros(n + N); st = 0.0   # emu8k.c rv_comb
            for b in range(0, n, N):
                e2 = min(n, b + N); o = line[b:e2]
                s, zf = lfilter([1 - d], [1, -d], o, zi=[d * st]); st = s[-1]
                line[b + N:e2 + N] = sc[b:e2] + s * fb; acc[b:e2] += o
        acc *= 0.125
        for N in AP:
            N = round((N + 23 * c) / 2); line = np.zeros(n + N); y = np.zeros(n)   # rv_ap
            for b in range(0, n, N):
                e2 = min(n, b + N); bo = line[b:e2]
                line[b + N:e2 + N] = acc[b:e2] + bo * 0.5; y[b:e2] = bo - acc[b:e2]
            acc = y
        er = sum(delay(h, t) * w for t, w in zip(ER_HALF[c], ER_W)) * ER_G[p]
        o = acc * og + er; y = np.zeros(len(x))
        y[2:2 * n + 1:2] = o[:len(y[2:2 * n + 1:2])]; y[1:2 * n:2] = (np.r_[0.0, o[:-1]] + o)[:len(y[1:2 * n:2])] / 2
        out.append(y)
    return np.array(out).T

def bands(y, f0=125):
    r = []
    for k in range(7):
        fc = f0 * 2 ** k; sos = butter(4, [fc / 2 ** 0.5, min(fc * 2 ** 0.5, R / 2 * 0.95)], 'band', fs=R, output='sos')
        r.append(10 * np.log10((sosfilt(sos, y, axis=0) ** 2).sum() + 1e-30))
    return np.array(r)

def bt20(y):
    r = []
    for k in range(7):
        fc = 125 * 2 ** k; sos = butter(4, [fc / 2 ** 0.5, min(fc * 2 ** 0.5, R / 2 * 0.95)], 'band', fs=R, output='sos')
        r.append(t20of(sosfilt(sos, y, axis=0), 0))
    return np.array(r)

def t20of(y, on):
    c = sch((y ** 2).sum(1)[on:]); return (tx(c, -25) - tx(c, -5)) * 3

def echo(x, p):
    per, d, fb, g = ECHO[p - 6]; z = np.zeros(len(x))
    for b in range(per, len(x), per):           # z(t) = fb (x(t - per) + z(t - per))
        e = min(len(x), b + per); z[b:e] = fb * (x[b - per:e - per] + z[b - per:e - per])
    return np.array([(delay(x, d[c]) + delay(z, d[c])) * g[c] for c in range(2)]).T

def load(p):
    w = wave.open(p); return np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(float).reshape(-1, 2)

def sch(e):
    s = np.cumsum(e[::-1])[::-1]; return 10 * np.log10(s / s[0] + 1e-30)

def tx(c, db): i = np.argmax(c <= db); return i / R if c[i] <= db else float('nan')

wet_d, dry_d = sys.argv[1], sys.argv[2]; fail = 0
print('%-22s %7s %7s %6s %6s %6s %8s' % ('preset', 'SNR dB', 'lvl dB', 'T20 s', 'EDT s', 'L/R', 'ret dB'))
for n in sorted(os.listdir(wet_d)):
    if not (n.startswith('t12_rev') and n.endswith('.wav')): continue
    p = int(n[7]); w, d = load(os.path.join(wet_d, n)), load(os.path.join(dry_d, n))
    x = (d[:, 0] + d[:, 1]) * 255 / 256 * 255 / 256
    m = room_half(x, p) if p < 6 else echo(x, p)
    ours = w - d
    err = ours - m; snr = 10 * np.log10((m ** 2).sum() / (err ** 2).sum()); lvl = 10 * np.log10((ours ** 2).sum() / (m ** 2).sum())
    e = (ours ** 2).sum(1); on = np.argmax(np.abs(d).sum(1) > 0); c = sch(e[on:])
    t20 = (tx(c, -25) - tx(c, -5)) * 3; edt = tx(c, -10) * 6
    t = ours[on + int(0.3 * R):]; corr = np.corrcoef(t[:, 0], t[:, 1])[0, 1]
    ret = 10 * np.log10(e.sum() / (d ** 2).sum())
    ok = snr >= 25 and abs(lvl) <= 0.5; fid = ''
    if p < 6:
        nb = sosfilt(butter(8, 10000, fs=R, output='sos'), np.r_[np.random.default_rng(1).standard_normal(R // 20) * 8000, np.zeros(R * 3)])
        mh, cm = room_half(nb, p), room(nb, p); db = bands(mh) - bands(cm); tr = bt20(mh) / bt20(cm)
        fok = all(abs(db) <= 1) and all(abs(tr - 1) <= 0.10)
        fid = ' half/card dB ' + ' '.join('%+.1f' % v for v in db) + ' T20 x' + ' '.join('%.2f' % v for v in tr) + ('' if fok else ' FAIL')
        ok = ok and fok
    fail |= not ok
    print('%-22s %7.1f %+7.2f %6.2f %6.2f %6.2f %+8.1f%s %s' % (n[:-4], snr, lvl, t20, edt, corr, ret, fid, '' if ok else 'FAIL'))
print('FAIL' if fail else 'PASS')
sys.exit(fail)
