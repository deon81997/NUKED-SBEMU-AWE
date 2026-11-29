#!/usr/bin/env python3
"""banksweep.py mid OUT.MID [gm|gs]  - write a sweep: programs 0-127 (note 60 vel 100, 0.8 s on / 0.4 s gap, ch 0),
then drum keys 27-87 on ch 9 (kit 0; with gs also kits 8/16/24/25/32/40/48/56/127 key 38).
banksweep.py lev IN.WAV  - RMS/peak dBFS per segment, one line each: idx label rms peak
"""
import sys, struct
SEG = 1.2  # s per step
DRUMK = list(range(27, 88))
KITS = [0, 8, 16, 24, 25, 32, 40, 48, 56, 127]

def steps(gs):
    s = [("p%03d" % p, 0, p, 60) for p in range(128)]
    s += [("d%02d" % k, 9, 0, k) for k in DRUMK]
    if gs:
        s += [("k%03d" % k, 9, k, 38) for k in KITS]
    return s

def vlq(n):
    b = [n & 0x7f]; n >>= 7
    while n: b.insert(0, (n & 0x7f) | 0x80); n >>= 7
    return bytes(b)

def mkmid(path, gs):
    div = 480; tick = lambda t: int(round(t * div * 2))  # tempo 500000 us = 2 beats/s
    ev = []
    for i, (lab, ch, prog, key) in enumerate(steps(gs)):
        t = i * SEG
        ev.append((tick(t), bytes([0xC0 | ch, prog])))
        ev.append((tick(t + 0.01), bytes([0x90 | ch, key, 100])))
        ev.append((tick(t + 0.81), bytes([0x80 | ch, key, 0])))
    ev.sort(key=lambda e: e[0])
    trk = b""; last = 0
    if gs:
        trk += vlq(0) + bytes([0xF0, 10, 0x41, 0x10, 0x42, 0x12, 0x40, 0x00, 0x7F, 0x00, 0x41, 0xF7])
    for t, m in ev:
        trk += vlq(t - last) + m; last = t
    trk += vlq(div) + b"\xff\x2f\x00"
    open(path, "wb").write(b"MThd" + struct.pack(">IHHH", 6, 0, 1, div) + b"MTrk" + struct.pack(">I", len(trk)) + trk)

def lev(path):
    import numpy as np
    d = open(path, "rb").read()
    i = d.find(b"data"); a = np.frombuffer(d[i + 8:], dtype="<i2").astype(float).reshape(-1, 2) / 32768
    n = int(SEG * 44100); out = []
    lab = steps(True)
    for k in range(len(a) // n):
        s = a[k * n:(k + 1) * n]
        r = 10 * np.log10(np.mean(s ** 2) + 1e-12); p = 20 * np.log10(np.abs(s).max() + 1e-9)
        out.append((k, lab[k][0] if k < len(lab) else "?", r, p))
    for k, l, r, p in out: print("%d %s %.1f %.1f" % (k, l, r, p))

if __name__ == "__main__":
    if sys.argv[1] == "mid": mkmid(sys.argv[2], len(sys.argv) > 3 and sys.argv[3] == "gs")
    else: lev(sys.argv[2])
