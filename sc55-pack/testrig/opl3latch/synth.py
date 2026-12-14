#!/usr/bin/env python3
# synth.py OUTDIR: synthetic EV files that hit every mix path (OPL2 mono, OPL3 stereo routing a-d,
# 4-op pairs, rhythm mode, all 18 channels incl. 15-17 / 33-35 slots). Deterministic (seeded).
import struct, random, sys, os
def ev(path, writes, end):
    with open(path, 'wb') as f:
        for t, reg, val in sorted(writes, key=lambda x: x[0]):
            f.write(struct.pack('<II', t, reg | (val << 16)))
        f.write(struct.pack('<II', end, 0xFFFFFFFF))
S = 49716
OPS = [0, 1, 2, 8, 9, 10, 16, 17, 18]          # modulator slot offsets per channel
def patch(w, t, bank, ch, rnd):
    o = OPS[ch]; b = bank << 8
    for op in (o, o + 3):
        w += [(t, b | 0x20 + op, rnd.randrange(256)), (t, b | 0x40 + op, rnd.randrange(0x30)),
              (t, b | 0x60 + op, rnd.randrange(0x40, 256)), (t, b | 0x80 + op, rnd.randrange(256)),
              (t, b | 0xE0 + op, rnd.randrange(8))]
def song(seed, opl3, fourop, rhythm, secs=20):
    rnd = random.Random(seed); w = [(0, 0x105, 1 if opl3 else 0), (0, 0x104, fourop), (0, 0x01, 0x20)]
    banks = (0, 1) if opl3 else (0,)
    for bank in banks:
        for ch in range(9):
            patch(w, 1, bank, ch, rnd)
            route = rnd.choice((0x10, 0x20, 0x30, 0x40, 0x80, 0xF0, 0x50, 0xA0)) if opl3 else 0
            w.append((1, (bank << 8) | 0xC0 + ch, route | rnd.randrange(16)))
    if rhythm: w.append((1, 0xBD, 0x20 | rnd.randrange(0xC0) & 0xC0))
    t = S // 10
    while t < secs * S:
        bank = rnd.choice(banks); ch = rnd.randrange(9); b = bank << 8
        fn = rnd.randrange(0x200, 0x3FF); blk = rnd.randrange(2, 7)
        w += [(t, b | 0xA0 + ch, fn & 0xFF), (t, b | 0xB0 + ch, 0x20 | blk << 2 | fn >> 8)]
        w.append((t + rnd.randrange(S // 20, S // 2), b | 0xB0 + ch, blk << 2 | fn >> 8))
        if rhythm and rnd.random() < 0.3: w.append((t, 0xBD, 0x20 | rnd.randrange(32)))
        if opl3 and rnd.random() < 0.05: w.append((t, b | 0xC0 + ch, rnd.choice((0x10, 0x20, 0x30, 0xF0)) | rnd.randrange(16)))
        t += rnd.randrange(S // 50, S // 8)
    return w, secs * S + S
os.makedirs(sys.argv[1], exist_ok=True)
for name, a in [('syn-opl2', (1, 0, 0, 0)), ('syn-opl2-rhythm', (2, 0, 0, 1)), ('syn-opl3-stereo', (3, 1, 0, 0)),
                ('syn-opl3-4op', (4, 1, 0x3F, 0)), ('syn-opl3-4op-rhythm', (5, 1, 0x15, 1))]:
    w, end = song(*a); ev(os.path.join(sys.argv[1], name + '.ev'), w, end)
