#!/usr/bin/env python3
"""calcmp.py REAL.txt OURS.txt [STEP_S] - noteregs.py tables of calmid.py's song from a real driver and from ours, notes
grouped by step (time from the first note / STEP_S). Per step: loudest zone's atten (0.375 dB), cutoff, pan, reverb and
chorus send, zone count, start address; prints the rows that differ and a summary per section (A programs, B drums,
C controller runs) with the median atten difference."""
import sys, os, collections, statistics as st
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import calmid
STEP = float(sys.argv[3]) if len(sys.argv) > 3 else 0.2
def load(p):
    rows = [ln.split() for ln in open(p)]
    rows = [[float(r[0]), int(r[1])] + [int(x, 16) for x in r[2:]] for r in rows if int(r[2], 16)]
    t0 = rows[0][0]; g = collections.defaultdict(list)
    for r in rows:
        k = int(round((r[0] - t0) / STEP))
        g[k].append(r)
    return g
A, B = load(sys.argv[1]), load(sys.argv[2])
lab = [s[0] for s in calmid.steps()]
sec = collections.defaultdict(list); out = []
for k, name in enumerate(lab):
    a, b = A.get(k, []), B.get(k, [])
    s = 'A' if name[0] == 'p' else 'B' if name[0] == 'd' else name.rstrip('0123456789')
    if not a or not b:
        out.append('%3d %-9s real %d zones, ours %d zones' % (k, name, len(a), len(b))); sec[s].append(None); continue
    fa, fb = min(a, key=lambda r: r[4]), min(b, key=lambda r: r[4])   # loudest zone
    d = fb[4] - fa[4]; sec[s].append((d, fb[7] - fa[7], fb[8] - fa[8], fb[9] - fa[9], fb[5] - fa[5]))
    diff = abs(d) > 2 or len(a) != len(b) or fa[2] != fb[2] or abs(fb[5] - fa[5]) > 8
    if diff or s not in 'AB':
        out.append('%3d %-9s atten %3d/%3d (%+.1f dB) cut %3d/%3d pan %3d/%3d rev %3d/%3d cho %3d/%3d zones %d/%d loop %06X/%06X%s' % (
            k, name, fa[4], fb[4], d * 0.375, fa[5], fb[5], fa[7], fb[7], fa[8], fb[8], fa[9], fb[9], len(a), len(b), fa[2], fb[2],
            '' if fa[2] == fb[2] else ' SAMPLE'))
for s, v in sec.items():
    v2 = [x for x in v if x]
    if v2: print('%-5s n=%d missing=%d atten med %+.2f dB (|d|>0.75 dB: %d)  pan med %+d  rev med %+d  cho med %+d  cut med %+d' % (
        s, len(v), len(v) - len(v2), st.median(x[0] for x in v2) * 0.375, sum(abs(x[0]) > 2 for x in v2),
        st.median(x[1] for x in v2), st.median(x[2] for x in v2), st.median(x[3] for x in v2), st.median(x[4] for x in v2)))
print('\n'.join(out))
