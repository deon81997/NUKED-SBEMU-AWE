#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU (AWE test rig)
"""hmp2mid.py DESCENT.HOG OUTDIR - every *.HMP in a Descent HOG (DHF: 13-byte name, int32 size, data) as a type-1 MIDI
file (HMI HMIMIDIP: track count at 0x30, ticks per second at 0x38, tracks from 0x308 as [num, size incl. 12-byte
header, track] + events; delta times are little-endian 7-bit groups, the LAST byte has bit 7 set). Ticks are kept:
division = ticks per second at 1,000,000 us per quarter."""
import sys, os, struct
def tracks(d):
    n = struct.unpack_from('<i', d, 0x30)[0]; tps = struct.unpack_from('<i', d, 0x38)[0]
    p = 0x388 if d[:8] == b'HMIMIDIR' else 0x308; out = []
    for _ in range(n):
        _, size, _ = struct.unpack_from('<3i', d, p); out.append(d[p + 12:p + size]); p += size
    return tps, out
def conv(t):
    o = bytearray(); i = 0; run = 0
    def vlq(v):
        b = [v & 0x7F]; v >>= 7
        while v: b.append((v & 0x7F) | 0x80); v >>= 7
        return bytes(reversed(b))
    while i < len(t):
        dt = 0; sh = 0
        while True:
            c = t[i]; i += 1; dt |= (c & 0x7F) << sh; sh += 7
            if c & 0x80: break
        st = t[i]
        if st & 0x80: i += 1; run = st if st < 0xF0 else run
        else: st = run
        if st == 0xFF:
            ty = t[i]; ln = t[i + 1]; o += vlq(dt) + bytes([0xFF, ty, ln]) + t[i + 2:i + 2 + ln]; i += 2 + ln
            if ty == 0x2F: return bytes(o)
            continue
        if st == 0xF0:
            j = t.index(0xF7, i); o += vlq(dt) + bytes([0xF0]) + vlq(j + 1 - i) + t[i:j + 1]; i = j + 1; continue
        k = 1 if (st & 0xF0) in (0xC0, 0xD0) else 2
        o += vlq(dt) + bytes([st]) + t[i:i + k]; i += k
    return bytes(o) + b'\x00\xff\x2f\x00'
h = open(sys.argv[1], 'rb').read(); assert h[:3] == b'DHF'; p = 3
while p < len(h):
    name = h[p:p + 13].split(b'\0')[0].decode(); size = struct.unpack_from('<i', h, p + 13)[0]; d = h[p + 17:p + 17 + size]; p += 17 + size
    if not name.upper().endswith('.HMP'): continue
    tps, tr = tracks(d)
    mid = b'MThd' + struct.pack('>ihhh', 6, 1, len(tr) + 1, tps)
    mid += b'MTrk' + struct.pack('>i', 11) + b'\x00\xff\x51\x03\x0f\x42\x40\x00\xff\x2f\x00'
    for t in tr: c = conv(t); mid += b'MTrk' + struct.pack('>i', len(c)) + c
    open(os.path.join(sys.argv[2], name[:-4] + '.MID'), 'wb').write(mid); print(name, tps, len(tr))
