#!/usr/bin/env python3
"""noteregs.py rec AWEREC.BIN | ours AWEMID.LOG  -> one line per note start (DCYSUSV write, bit 15 clear):
   t_s ch addr ip atten cutoff q pan rev cho atkhldv dcysusv atkhld dcysus pefe
   (addr = PSST loop start: drivers start CCCA in the gap before a sample (Duke: -46 words), atten = IFATN low byte (0.375 dB steps), cutoff = IFATN high byte).
noteregs.py cmp A.txt B.txt  - per sample start address (same ROM sample = same instrument zone): median atten / cutoff /
   pan / sends / envelopes in A and B, the differences, worst first (A = real driver, B = ours).
Driver writes from games (AWEREC, port level) and awemid's register log (awemidlog.c) give the same table, so Creative's
own conversion of its GM presets (Duke 3D's AWE32 library) can be put next to ours (awemidi.c + SYNTHGM.SBK)."""
import sys, struct, collections, statistics as st

REG = lambda port, r: port << 3 | r
CCCA, IFATN, IP, PSST, PTRX, CSL, DCYSUSV, ATKHLDV, ATKHLD, DCYSUS, PEFE = (REG(1, 0), REG(3, 1), REG(3, 0), REG(0, 6),
    REG(0, 1), REG(0, 7), REG(1, 5), REG(2, 4), REG(2, 6), REG(1, 7), REG(3, 2))

def notes(writes, win=0.003):
    """writes: iterable (t_s, reg, ch, value32). A note = DCYSUSV write with bits 15 and 7 clear; the voice's registers
    are read WIN s later (drivers write CCCA/IFATN before or after the trigger), or at the voice's next trigger."""
    v = collections.defaultdict(int); pend = {}
    def snap(ch, t, d):
        g = lambda r: v[(r, ch)]
        return (t, ch, g(PSST) & 0xFFFFFF, g(IP), g(IFATN) & 0xFF, g(IFATN) >> 8, g(CCCA) >> 28, g(PSST) >> 24,
                g(PTRX) >> 8 & 0xFF, g(CSL) >> 24, g(ATKHLDV), d, g(ATKHLD), g(DCYSUS), g(PEFE))
    for t, reg, ch, val in writes:
        for c in [c for c, (t0, d) in pend.items() if t - t0 > win]:
            yield snap(c, *pend.pop(c))
        trig = reg == DCYSUSV and not val & 0x8080
        if trig and ch in pend: yield snap(ch, *pend.pop(ch))
        v[(reg, ch)] = val
        if trig: pend[ch] = (t, val)
    for c, (t0, d) in pend.items(): yield snap(c, t0, d)

def rec_writes(path):
    d = open(path, 'rb').read(); hz, n = struct.unpack_from('<II', d, 8)
    ptr = 0; lo = {}; cur = collections.defaultdict(int)
    for i in range(n):
        t, off, val = struct.unpack_from('<IHH', d, 16 + 8 * i)
        if not off & 0x8000: continue
        o = off & 0x7FFF; ts = t / hz
        if o == 0x802: ptr = val; continue
        r, ch = ptr >> 5 & 7, ptr & 31
        if o == 0x800: yield ts, REG(3, r), ch, val; continue
        if o in (0x000, 0x002): port = 0
        elif o == 0x400 or (o == 0x402 and r == 0): port = 1
        elif o == 0x402: yield ts, REG(2, r), ch, val; continue
        else: continue
        k = (REG(port, r), ch)
        if o in (0x000, 0x400): cur[k] = cur[k] & 0xFFFF0000 | val
        else: cur[k] = cur[k] & 0xFFFF | val << 16
        yield ts, k[0], ch, cur[k]

def our_writes(path):
    for ln in open(path):
        f, reg, ch, val = ln.split(); yield int(f) / 44100, int(reg), int(ch), int(val, 16)

def cmp(a, b):
    def load(p):
        g = collections.defaultdict(list)
        for ln in open(p):
            x = ln.split()
            if int(x[2], 16) == 0: continue
            g[int(x[2], 16)].append([float(x[0])] + [int(y, 16) for y in x[1:]])
        return g
    A, B = load(a), load(b)
    cols = ['atten', 'cutoff', 'q', 'pan', 'rev', 'cho']; ix = [4, 5, 6, 7, 8, 9]
    rows = []
    for addr in sorted(set(A) & set(B)):
        ma = [st.median(r[i] for r in A[addr]) for i in ix]; mb = [st.median(r[i] for r in B[addr]) for i in ix]
        ea = collections.Counter(tuple(r[10:15]) for r in A[addr]).most_common(1)[0][0]
        eb = collections.Counter(tuple(r[10:15]) for r in B[addr]).most_common(1)[0][0]
        rows.append((addr, len(A[addr]), len(B[addr]), ma, mb, ea, eb))
    print('only A (real driver):', len(set(A) - set(B)), 'addrs', sum(len(A[k]) for k in set(A) - set(B)), 'notes;',
          'only B (ours):', len(set(B) - set(A)), 'addrs', sum(len(B[k]) for k in set(B) - set(A)), 'notes; both', len(rows))
    for k in sorted(set(A) - set(B), key=lambda k: -len(A[k]))[:12]: print('  only A %06X n=%d' % (k, len(A[k])))
    for k in sorted(set(B) - set(A), key=lambda k: -len(B[k]))[:12]: print('  only B %06X n=%d' % (k, len(B[k])))
    da = [r[4][0] - r[3][0] for r in rows]
    if da: print('atten B-A (0.375 dB steps): median %.1f, mean %.1f' % (st.median(da), st.mean(da)))
    rows.sort(key=lambda r: -abs(r[4][0] - r[3][0]))
    for addr, na, nb, ma, mb, ea, eb in rows:
        print('%06X nA=%3d nB=%3d ' % (addr, na, nb) + ' '.join('%s %g/%g' % (c, x, y) for c, x, y in zip(cols, ma, mb))
              + ' env %s' % ('same' if ea == eb else '%s/%s' % ('.'.join('%X' % v for v in ea), '.'.join('%X' % v for v in eb))))

if __name__ == '__main__':
    m = sys.argv[1]
    if m == 'cmp': cmp(sys.argv[2], sys.argv[3]); sys.exit()
    w = rec_writes(sys.argv[2]) if m == 'rec' else our_writes(sys.argv[2])
    for n in notes(w): print('%.4f %d ' % n[:2] + ' '.join('%X' % x for x in n[2:]))
