# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU-AWE
# notelev.py REC.WAV - levels of the notes in a recording (p98.sh / AWEPAUSE): 50 ms RMS frames, a note = run of frames
# above -60 dBFS; prints each note's start, length and level, then PASS when every note is within 3 dB of the first.
import sys, wave, numpy as np
w = wave.open(sys.argv[1]); fs = w.getframerate(); ch = w.getnchannels(); sw = w.getsampwidth()
x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16 if sw == 2 else np.int32).astype(float)
x = x.reshape(-1, ch).mean(axis=1) / (32768.0 if sw == 2 else 2147483648.0)
n = int(fs * 0.05); fr = len(x) // n
db = 20 * np.log10(np.sqrt((x[:fr * n].reshape(fr, n) ** 2).mean(axis=1)) + 1e-9)
notes, i = [], 0
while i < fr:
    if db[i] > -60:
        j = i
        while j < fr and db[j] > -60: j += 1
        if j - i >= 2: notes.append((i * 0.05, (j - i) * 0.05, float(np.median(db[i:j]))))
        i = j
    else: i += 1
for t, l, v in notes: print("note at %6.2f s  %5.2f s  %6.1f dBFS" % (t, l, v))
ok = len(notes) >= 3 and all(abs(v - notes[0][2]) < 3 for _, _, v in notes)
print("notes=%d %s" % (len(notes), "PASS" if ok else "FAIL"))
