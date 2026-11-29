#!/usr/bin/env python3
"""hosttest.py HARNESS SCRIPTDIR OUTDIR - checks the AWE Control / AWEUTIL engine settings (beta.134-awe.3):
power-on reverb/chorus types, /R /C return levels, bass/treble shelves. Last line PASS or FAIL."""
import subprocess, sys, wave, hashlib, os
import numpy as np
H, S, O = sys.argv[1:4]
os.makedirs(O, exist_ok=True)
def render(script, *a, rate=44100):
    out = os.path.join(O, "%s_%s.wav" % (script, "_".join(x.replace(",", "") for x in a) or "def"))
    subprocess.run([H, "-q", "-r", str(rate), *a, "-o", out, os.path.join(S, script + ".awe")], check=True, stdout=subprocess.DEVNULL)
    w = wave.open(out); d = np.frombuffer(w.readframes(w.getnframes()), dtype="<i2").astype(float).reshape(-1, 2)
    return d, hashlib.md5(d.tobytes()).hexdigest()
fail = 0
def ok(c, t):
    global fail
    print(("ok   " if c else "FAIL ") + t); fail |= not c
db = lambda x: 10 * np.log10(np.sum(x ** 2) + 1e-9)
base, mb = render("t12_sends")
types = {render("t12_sends", "-fxtype", "%d,2" % r)[1] for r in range(8)}
ok(len(types) == 8, "8 reverb types give 8 different renders (%d)" % len(types))
ok(render("t12_sends", "-fxtype", "4,2")[1] == mb, "Hall 2 / Chorus 3 = the old default, bit for bit")
ctypes = {render("t12_sends", "-fxtype", "4,%d" % c)[1] for c in range(8)}
ok(len(ctypes) == 8, "8 chorus types give 8 different renders (%d)" % len(ctypes))
dry, _ = render("t12_sends", "-fxlv", "0,0")
half, _ = render("t12_sends", "-fxlv", "50,50")
full = base
n = min(len(dry), len(full), len(half))
wf, wh = db(full[:n] - dry[:n]), db(half[:n] - dry[:n])
ok(abs((wf - wh) - 6.0) < 0.6, "level 50 = wet -6 dB (%.2f dB)" % (wf - wh))
ok(render("t12_sends", "-fxlv", "100,100")[1] == mb, "level 100 = default, bit for bit")
r0, _ = render("t12_sends", "-fxlv", "0,100"); c0, _ = render("t12_sends", "-fxlv", "100,0")
ok(db(r0[:n] - dry[:n]) < wf - 0.5 and db(c0[:n] - dry[:n]) < wf - 0.5, "reverb 0 and chorus 0 each remove part of the wet signal")
ok(render("t12_sends", "-eq", "0,0")[1] == mb, "bass 0 / treble 0 = default, bit for bit")
# EQ: the render's band change must match the RBJ shelves' own response (150 Hz / 6 kHz, S = 1) on that spectrum
def shelf_h(f, g, f0, hi, rate=44100):
    A = 10 ** (g / 40); w0 = 2 * np.pi * f0 / rate; cs = np.cos(w0); al = np.sin(w0) / 2 * np.sqrt(2); sq = 2 * np.sqrt(A) * al
    if not hi: b = [A*((A+1)-(A-1)*cs+sq), 2*A*((A-1)-(A+1)*cs), A*((A+1)-(A-1)*cs-sq)]; a = [(A+1)+(A-1)*cs+sq, -2*((A-1)+(A+1)*cs), (A+1)+(A-1)*cs-sq]
    else:  b = [A*((A+1)+(A-1)*cs+sq), -2*A*((A-1)+(A+1)*cs), A*((A+1)+(A-1)*cs-sq)]; a = [(A+1)-(A-1)*cs+sq, 2*((A-1)-(A+1)*cs), (A+1)-(A-1)*cs-sq]
    z = np.exp(-1j * 2 * np.pi * f / rate)
    return np.abs((b[0] + b[1]*z + b[2]*z*z) / (a[0] + a[1]*z + a[2]*z*z)) ** 2
def spec(d, rate=44100):
    m = d.mean(1); return np.fft.rfftfreq(len(m), 1 / rate), np.abs(np.fft.rfft(m)) ** 2
BANDS = ((30, 120), (800, 1500), (8000, 16000))
flat_f, flat_p = spec(render("t07_32voices")[0])
for b, t in ((12, 0), (-12, 0), (0, 12), (0, -12), (6, -6)):
    f, p = spec(render("t07_32voices", "-eq", "%d,%d" % (b, t))[0])
    h = shelf_h(flat_f, b, 150, 0) * shelf_h(flat_f, t, 6000, 1)
    got, want = [], []
    for lo, hi in BANDS:
        k = (f > lo) & (f < hi)
        got.append(10 * np.log10(p[k].sum() / flat_p[k].sum())); want.append(10 * np.log10((flat_p[k] * h[k]).sum() / flat_p[k].sum()))
    ok(all(abs(g - w) < 0.5 for g, w in zip(got, want)),
       "bass %+d treble %+d: low/mid/high %s dB (shelf model %s)" % (b, t, " ".join("%+.1f" % g for g in got), " ".join("%+.1f" % w for w in want)))
for r in (22050, 48000):
    d, _ = render("t07_32voices", "-eq", "12,12", rate=r)
    ok(np.isfinite(d).all() and len(d) > r, "rate %d with +12/+12 renders (peak %d, clips at full scale as the card)" % (r, np.abs(d).max()))
print("FAIL" if fail else "PASS")
