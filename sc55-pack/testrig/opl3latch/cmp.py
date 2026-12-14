#!/usr/bin/env python3
# cmp.py EVDIR: render every EV with every build.sh variant and report
#  1) identity checks: fast_old == ref_cfe, fast_new == ref_cfefix (native 4 ch, byte-exact),
#     w98_old == ref_765, w98_new == ref_head
#  2) old vs new per side: differing frames, and the residual after undoing the 1-sample swap
#     (new.L[n+1] vs old.L[n], new.R[n] vs old.R[n+1]) = what the CHANNELSAMPLEDELAY slot set changes
#     and with OPL_QUIRK_CHANNELSAMPLEDELAY=0 (fast_*_nq) that swap must be the WHOLE change (nq res% = 0)
#  3) SBEMU calls (WriteRegBuffered + GenerateStream) at 22050/44100: fast old/new differing frames, diff dB
import sys, os, subprocess, glob, numpy as np
B = '/tmp/opl3latch/bin'; R = '/tmp/opl3latch/raw'; os.makedirs(R, exist_ok=True)
def render(v, ev, mode):
    out = f'{R}/{os.path.basename(ev)}.{v}.{mode}.raw'
    if not os.path.exists(out): subprocess.check_call([f'{B}/render-{v}', ev, out, mode])
    return out
def load(p, ch): return np.fromfile(p, '<i2').astype(np.int32).reshape(-1, ch)
def db(x, ref):
    e = np.sqrt(np.mean(x.astype(float) ** 2)) + 1e-9; r = np.sqrt(np.mean(ref.astype(float) ** 2)) + 1e-9
    return 20 * np.log10(e / r)
bad = 0
print(f"{'file':26} {'ident':6} {'L diff%':>7} {'R diff%':>7} {'L res%':>6} {'R res%':>6} {'res dB':>7} | {'22k diff%':>9} {'dB':>6} {'band':>5} | {'44k diff%':>9} {'dB':>6} {'band':>5} | nq res%")
for ev in sorted(glob.glob(os.path.join(sys.argv[1], '*.ev'))):
    same = lambda a, b: open(render(a, ev, 'native'), 'rb').read() == open(render(b, ev, 'native'), 'rb').read()
    ok = same('fast_old', 'ref_cfe') and same('fast_new', 'ref_cfefix') and same('w98_old', 'ref_765') and same('w98_new', 'ref_head')
    bad += not ok
    o = load(render('fast_old', ev, 'native'), 4); n = load(render('fast_new', ev, 'native'), 4)
    ld = np.mean(o[:, 0] != n[:, 0]) * 100; rd = np.mean(o[:, 1] != n[:, 1]) * 100
    lres = n[1:, [0, 2]] - o[:-1, [0, 2]]; rres = n[:-1, [1, 3]] - o[1:, [1, 3]]
    lr = np.mean(np.any(lres != 0, 1)) * 100; rr = np.mean(np.any(rres != 0, 1)) * 100
    on = load(render('fast_old_nq', ev, 'native'), 4); nn = load(render('fast_new_nq', ev, 'native'), 4)
    nq = (np.mean(np.any(nn[1:, [0, 2]] != on[:-1, [0, 2]], 1)) + np.mean(np.any(nn[:-1, [1, 3]] != on[1:, [1, 3]], 1))) * 50
    bad += nq != 0
    rdb = db(np.concatenate([lres.ravel(), rres.ravel()]), o) if (lr or rr) else -999
    cols = []
    for rate in ('22050', '44100'):
        so = load(render('fast_old', ev, rate), 2); sn = load(render('fast_new', ev, rate), 2)
        cols += [np.mean(np.any(so != sn, 1)) * 100, db(sn - so, so)]
        # level per octave band, per side, old vs new: the largest |dB| change (a 20 us shift must not change tone/level)
        fr = int(rate); worst = 0
        for s in (0, 1):
            fo = np.abs(np.fft.rfft(so[:, s].astype(float))) ** 2; fn = np.abs(np.fft.rfft(sn[:, s].astype(float))) ** 2
            f = np.fft.rfftfreq(len(so), 1 / fr); lo = 62.5
            while lo * 2 <= fr / 2:
                m = (f >= lo) & (f < lo * 2); eo = fo[m].sum(); en = fn[m].sum()
                if eo > 1e-6 * fo.sum(): worst = max(worst, abs(10 * np.log10((en + 1e-9) / (eo + 1e-9))))
                lo *= 2
        cols.append(worst)
    print(f"{os.path.basename(ev):26} {'OK' if ok else 'FAIL':6} {ld:7.2f} {rd:7.2f} {lr:6.2f} {rr:6.2f} {rdb:7.1f} | {cols[0]:9.2f} {cols[1]:6.1f} {cols[2]:5.2f} | {cols[3]:9.2f} {cols[4]:6.1f} {cols[5]:5.2f} | {nq:.2f}")
print('FAIL (identity or no-quirk swap)' if bad else 'identity + no-quirk swap: all OK')
sys.exit(1 if bad else 0)
