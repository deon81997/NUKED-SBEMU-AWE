# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU (testrig/midawe)
# lev.py WAV [step_s]: dBFS RMS per step (float or 16-bit WAV), one line "t:dB ..." (-99 = silence)
import sys, wave, numpy as np, struct
p = sys.argv[1]; st = float(sys.argv[2]) if len(sys.argv) > 2 else 2.0
d = open(p, 'rb').read(); i = 12; fmt = None
while i < len(d) - 8:
    cid, sz = d[i:i+4], struct.unpack('<I', d[i+4:i+8])[0]
    if cid == b'fmt ': tag, ch, sr, _, _, bits = struct.unpack('<HHIIHH', d[i+8:i+24])
    if cid == b'data': raw = d[i+8:i+8+sz] if sz and sz < 0xFFFFFFF0 else d[i+8:]; break
    i += 8 + sz + (sz & 1)
x = np.frombuffer(raw[:len(raw)//(bits//8)*(bits//8)], np.float32 if bits == 32 else np.int16).astype(float)
if bits == 16: x /= 32768
x = x[:len(x)//ch*ch].reshape(-1, ch).mean(1); n = int(sr * st)
out = []
for k in range(0, len(x) // n):
    r = np.sqrt(np.mean(x[k*n:(k+1)*n] ** 2)); out.append("%d:%d" % (k * st, 20 * np.log10(r) if r > 1e-5 else -99))
print(" ".join(out))
