#!/usr/bin/env python3
"""rezipcd.py IN.ZIP OUT.ZIP (repo root, after tools/ucdd/mkcdset.sh): swaps FILES/CDSET UCDD.EXE + SHSUCDX.COM from
sc55-pack/output/cdset, the CDSET TXTs from sc55-pack/pack/FILES/CDSET, and rebuilds CDSET/UCDDSRC.ZIP from
sc55-pack/third_party/ucdd (same member list as the old zip: build-only art/*.py stay out). Round upstream-2026-12-14 (uCDD a4, SHSUCDX 3.10)."""
import io, os, sys, zipfile
src, dst = sys.argv[1:3]; C = 'NUKEDSB/FILES/CDSET/'; O = 'sc55-pack/output/cdset/'; P = 'sc55-pack/pack/FILES/CDSET/'
U = 'sc55-pack/third_party/ucdd/'
m = {C + 'UCDD.EXE': O + 'UCDD.EXE', C + 'SHSUCDX.COM': O + 'SHSUCDX.COM'}
for f in os.listdir(P):
    if f.upper().endswith('.TXT'): m[C + f] = P + f
z = zipfile.ZipFile(src); o = zipfile.ZipFile(dst, 'w', zipfile.ZIP_DEFLATED, compresslevel=9); n = 0; added = []
for i in z.infolist():
    if i.filename == C + 'UCDDSRC.ZIP':
        old = zipfile.ZipFile(io.BytesIO(z.read(i))); b = io.BytesIO(); s = zipfile.ZipFile(b, 'w', zipfile.ZIP_DEFLATED, compresslevel=9)
        names = set()
        for j in old.infolist():
            p = U + j.filename[len('ucdd/'):]; names.add(j.filename)
            s.writestr(j, open(p, 'rb').read() if os.path.isfile(p) else old.read(j))
        s.close(); o.writestr(i, b.getvalue()); n += 1
    elif i.filename in m:
        o.writestr(i, open(m.pop(i.filename), 'rb').read()); n += 1
    else: o.writestr(i, z.read(i))
o.close()
print('swapped', n, 'not in the old zip:', list(m), 'new in UCDDSRC:', added)
