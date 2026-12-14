#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU (AWE test rig)
# qmemrec.py RAM.BIN OUT.BIN [MHZ] : the AWEREC buffer ("AWErec" 01 02 header, recmem.py) from a QEMU pmemsave of the guest's
# physical RAM -> the AWEREC1 file SBDIAG FLUSH would write. Needs the buffer physically contiguous (HDPMI + HIMEM).
# The header's TSC rate is only filled by SBDIAG FLUSH: MHZ = the guest TSC (QEMU TCG = the host's, default: from
# /proc/cpuinfo). A TSC step backwards (once, at SBEMU's start under QEMU) moves the records before it to just before.
import sys, struct
m = open(sys.argv[1], 'rb').read(); magic = b'AWErec\x01\x02'; i = -1
while True:
    i = m.find(magic, i + 1)
    if i < 0: print('no AWErec buffer found'); sys.exit(1)
    if i % 4: continue
    hz, n = struct.unpack_from('<II', m, i + 8)
    if hz < 10**8 and 0 < n <= 2 << 20: break
import numpy as np
a = np.frombuffer(bytearray(m[i + 16:i + 16 + n * 8]), dtype=[('t', '<u4'), ('o', '<u2'), ('v', '<u2')]).copy()
t = a['t'].astype(np.int64)
for k in np.where(np.diff(t) < 0)[0][::-1]: t[:k + 1] -= t[k] - t[k + 1] + 1
t -= t.min(); a['t'] = t.astype(np.uint32)
if not hz:
    mhz = float(sys.argv[3]) if len(sys.argv) > 3 else float(next(l for l in open('/proc/cpuinfo') if l.startswith('cpu MHz')).split(':')[1])
    hz = int(mhz * 1e6 / 256)
body = a.tobytes()
t = [struct.unpack_from('<I', body, k * 8)[0] for k in range(0, n, max(1, n // 1000))]
print('found at %#x: %d records, %d Hz/256, time %.1f s, monotonic %s' % (i, n, hz, (t[-1] - t[0]) / hz if hz else -1,
      all(b >= a for a, b in zip(t, t[1:]))))
open(sys.argv[2], 'wb').write(b'AWEREC1\0' + struct.pack('<II', hz, n) + body)
