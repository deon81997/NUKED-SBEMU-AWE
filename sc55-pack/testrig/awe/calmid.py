#!/usr/bin/env python3
"""calmid.py OUT.MID [STEP_S] - calibration song for a real driver (put it in Duke's folder as GRABBAG.MID: Build loads
files before the GRP). Steps of STEP_S (0.2) s, one note each (key 60 vel 100 unless said):
  A programs 0-127 on ch 0 | B drum keys 27-87 on ch 9 | C ch 1 prog 0: CC7 0..127 step 8, CC11 0..127 step 8,
  velocity 1..127 step 8, CC10 pan 0..127 step 8, CC91 0..127 step 8, CC93 0..127 step 8 (each reset to the GM
  default after its run). Total 128+61+6*16 = 285 steps. Same file for our player (awemid) -> noteregs.py, then
  calcmp.py lines the notes up by order."""
import sys, struct
def vlq(n):
    b = [n & 0x7f]; n >>= 7
    while n: b.insert(0, (n & 0x7f) | 0x80); n >>= 7
    return bytes(b)
def steps():
    s = [('p%d' % p, [(0xC0, p)], 0, 60, 100) for p in range(128)]
    s += [('d%d' % k, [], 9, k, 100) for k in range(27, 88)]
    for cc, dflt, nm in ((7, 100, 'vol'), (11, 127, 'expr'), (None, None, 'vel'), (10, 64, 'pan'), (91, 40, 'rev'), (93, 0, 'cho')):
        for v in range(0, 128, 8):
            vv = max(v, 1) if nm == 'vel' else v
            pre = [(0xB1, cc, vv)] if cc is not None else []
            s.append(('%s%d' % (nm, vv), pre, 1, 60, vv if nm == 'vel' else 100))
        if cc is not None: s.append(('%sreset' % nm, [(0xB1, cc, dflt)], 1, 60, 100))
    return s
def main(path, step=0.2):
    div = 480; tk = lambda t: int(round(t * div * 2))
    ev = [(0, bytes([0xC1, 0]))]
    for i, (lab, pre, ch, key, vel) in enumerate(steps()):
        t = 1.0 + i * step
        for m in pre: ev.append((tk(t), bytes(m)))
        ev.append((tk(t + 0.01), bytes([0x90 | ch, key, vel])))
        ev.append((tk(t + step * 0.7), bytes([0x80 | ch, key, 0])))
    ev.sort(key=lambda e: e[0]); trk = b''; last = 0
    for t, m in ev: trk += vlq(t - last) + m; last = t
    trk += vlq(div * 4) + b'\xff\x2f\x00'
    open(path, 'wb').write(b'MThd' + struct.pack('>IHHH', 6, 0, 1, div) + b'MTrk' + struct.pack('>I', len(trk)) + trk)
if __name__ == '__main__':
    main(sys.argv[1], float(sys.argv[2]) if len(sys.argv) > 2 else 0.2)
    print(len(steps()), 'steps')
