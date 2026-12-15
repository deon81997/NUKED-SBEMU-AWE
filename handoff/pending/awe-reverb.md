# awe-reverb (parallel round features-2026-12-14, topic chat)

Branch `wip/awe-reverb-2026-12-14` (from AWE main 9075bc7). **merge-ready: yes**. Reason: the reverb is measurably
closer to both real cards in both games (between-note reverb, all 4 clips; Duke width, both cards). Dry path unchanged,
CPU under 1 % on PII-450.

## Commits
- 6787b6d AWE reverb: card-fitted rooms (stereo combs + early reflections) and echo presets (+ test rig, 86Box pin)
- 9e80581 AWE reverb: rooms at 22.05 kHz (CPU), damping refit, fxspec checks half-rate vs card model
- (this note)

## What changed (sc55-pack/awe/synth/emu8k.c fx_* only; awefx.h unchanged; emu8k.h / API unchanged)
- **Reverb** was 86Box's old model: mono (tail L/R 1.00), T20 0.34-0.42 s, return falling 11 dB from 125 Hz to 8 kHz.
  Now it follows 86Box master's fit to a real AWE32's line out (86Box "AWE32Emu", d986591 / 616801d3) per Creative
  preset: Room 1-3, Hall 1-2, Plate = 17 early-reflection taps + 8 damped combs + 4 allpasses per channel, right lines
  23 samples longer (a wide, decorrelated tail); Delay / Panning Delay = echo trains (117 / 236 ms). The preset comes from
  the 28 INIT words the driver writes (>= 24 of 28 must match, else keep; none written = AWEUTIL's Hall 2).
- The rooms run at 22.05 kHz to save CPU: pre-emphasis x + 0.75 (x - x[-1]), pair average, halved lines,
  damping 0.4 x 86Box's d (the same loss per pass at 2-8 kHz; d squared kept the time constant but gave HF T20 +20 %),
  [.5 1 .5] back to 44.1 kHz. Echo presets stay at 44.1 kHz.
- Integer only, Q12, products rounded toward zero (a silent input decays to exact 0: no DC limit cycle).
- **Chorus: unchanged** (byte-identical t13 renders). See "Decisions".

## Measurements (ours vs real)
Real = KITR Part 20 (AWE32) and Part 15 (AWE64 Gold) recordings. Duke 3D GRABBAG (Duke's own AWE32 lib, MIDI path,
Creative send rule 28 + 0.9 x CC91) p20 17.5-46 s, p15 18.6-47.1 s. Descent level 1 (game0.hmp; HMI driver captured in
QEMU with an AWEREC SBEMU, replayed through the engine: reverb send 64 on every note, no INIT program written = Hall 2)
p20d 6.5-34.5 s, p15d 12-40 s. testrig/awe/kitrcmp.py (chroma alignment, L/R correlation, side level, rests = level
between notes, i.e. the reverb that remains).

| clip | metric | real | old | new |
|---|---|---|---|---|
| Duke AWE32 (p20) | L/R corr | 0.74 | 0.91 | **0.76** |
| | side dB | -8.05 | -12.06 | **-8.19** |
| | rests dB | -7.66 | -9.11 | **-7.72** |
| | dyn. range dB | 10.33 | 10.10 | 8.95 |
| Duke AWE64 Gold (p15) | L/R corr | 0.74 | 0.93 | **0.78** |
| | side dB | -8.18 | -12.46 | **-8.42** |
| | rests dB | -9.53 | -13.75 | **-10.14** |
| | dyn. range dB | 12.87 | 14.74 | **11.95** |
| Descent AWE32 (p20d) | L/R corr | 0.65 | 0.63 | 0.60 (dry 0.61) |
| | side dB | -6.74 | -6.27 | -5.93 (dry -6.07) |
| | rests dB | -10.49 | -11.51 | **-10.25** |
| | dyn. range dB | 9.06 | 11.61 | **10.99** |
| Descent AWE64 Gold (p15d) | L/R corr | 0.65 | 0.63 | 0.60 (dry 0.61) |
| | side dB | -6.67 | -6.28 | -5.93 (dry -6.08) |
| | rests dB | -10.32 | -10.99 | **-10.06** |
| | dyn. range dB | 9.05 | 11.61 | **10.99** |

Seen on BOTH cards and BOTH drivers: the reverb between notes (rests) was 0.7-4.2 dB too low, now within 0.06-0.6 dB.
Descent rows use the fixed capture replay (below); the first numbers (before the fix) said the same: rests old
-11.64 / -11.19, new -10.55 / -10.37.
Duke width: closer on both cards. Descent width: our DRY mix is already wider than the cards (0.61 vs 0.65, a pan
matter, not the reverb); the new reverb adds 0.01 more (old 0.02 less). Dynamic range disagrees between cards (p20 old
closer, p15 new closer): not used.

Engine impulse response (testrig/awe/irm.py, side-stick click, CC91 100 = send 118, Hall 2; EDT / T20 x6 / x3 = RT60):

| band | old EDT / T20 s | new EDT / T20 s | old return dB | new return dB | old tail L/R | new tail L/R |
|---|---|---|---|---|---|---|
| all | 1.62 / 0.40 | 1.57 / 1.51 | -20.3 | -5.9 | 1.00 | -0.03 |
| 125 | 1.76 / 0.41 | 2.00 / 1.50 | -13.5 | -7.4 | 1.00 | -0.02 |
| 500 | 1.57 / 0.35 | 1.99 / 1.64 | -13.7 | -5.9 | 1.00 | 0.35 |
| 1000 | 1.61 / 0.34 | 1.72 / 1.63 | -14.8 | -5.3 | 1.00 | -0.04 |
| 2000 | 1.60 / 0.35 | 1.75 / 1.60 | -16.9 | -6.3 | 1.00 | 0.00 |
| 4000 | 1.62 / 0.36 | 1.57 / 1.49 | -21.1 | -5.9 | 1.00 | -0.04 |
| 8000 | 1.60 / 0.42 | 1.36 / 1.42 | -24.6 | -6.4 | 1.00 | 0.05 |

Pre-delay: first arrival old 11.6-34 ms (comb only), new 0.2-1.5 ms (early reflections, 86Box fit: first tap 1.3 ms).
KITR music recordings cannot resolve RT60 per octave or pre-delay (no isolated transients; AAC below 12.8 kHz):
revfit.py energy-IR fit of the music gives the direct-frame L/R corr real 0.76-0.83, old 0.95, new 0.75, and tail L/R
real 0.33-0.58, old 0.99, new 0.09-0.31 - the decay and spectrum are therefore the real-card fit of 86Box (a line-out
measurement), not ours. Per preset (test/fxspec.py, t12 note, send FF): T20 1.27 / 1.63 / 1.84 / 1.89 / 1.72 / 1.89 s
(Room 1-3, Hall 1-2, Plate), tail L/R 0.19-0.24, Delay T20 0.90 s, Panning Delay 1.40 s. Only Hall 2 (both games:
AWEUTIL default) is heard in the KITR clips; the other presets follow 86Box's fit untested against a real card.

## Found on the way: Descent "screeching" - not reverb: a CCCA half-write race (fixed in the engine)
The user heard random screeches in the Descent A/B clips, in old, new and dry alike (2.5-9 kHz bursts: 27 in 28 s vs
10-13 on the real cards); 86Box's EMU8000 does the same with the capture. HMI's driver writes CCCA (start address) as
two OUTs, low word first. If a render runs between them, the voice plays (new low | old high) - usually past the new
loop end - wraps down by a loop length per sample, then gets the new high word: the note starts ~1900 words early in
another ROM sample (floor tom from inside "gunshot" = 2.9 kHz squeal). In the QEMU capture 950 of 5763 note starts
(16 %) were wrong. Under SBEMU the same happens whenever the sound interrupt (up to 512 frames per call) lands between
the two trapped OUTs - each trap is slow, so not rare with ~35 notes/s.
Fix (emu8k.c emu8k_io_write, not the fx part): the CCCA low word is held and the address taken with its high word;
any other port access (or a state save) applies a lone low word first, as before. test/harness.c -s also keeps a
dword's halves together (clean A/B renders). Checks: t15_cccasplit.awe (run_tests.sh) CCCA 0x200001 (old engine
0x2012C1); capture replayed WITH a render between every pair of halves: 0 of 5763 wrong starts; all 29 harness
scripts, Duke GRABBAG and the Descent capture byte-identical to before; awemidi_tests, ASan, awehand, DJGPP + mingw
builds OK. Bursts after: 12 dry / 8 new (cards 10-13). No render-path change: no CPU cost.

## Decisions
- Chorus not changed. 86Box master's measured chorus differs from ours (LFO rate HWCF5 x 44100 / 2^24 Hz: Chorus 1
  0x17C = 1.00 Hz vs ours 0.38; 0x83 0.35 vs 0.13 Hz; depth +-(INIT4 low byte) vs +-(low byte x central / 256), e.g.
  Chorus 3 +-132 vs +-409 samples; triangle vs sine LFO; one line vs two). KITR cannot tell: Duke's chorus return is
  -18.6 dB of the mix and Descent sends mostly 0; removing the chorus moves the metrics by 0.01 corr / 0.07 dB. Not
  seen on both cards and drivers = left alone (open item).
- Width mix (blending L/R of the reverb) tried and rejected: Duke L/R corr 0.76 -> 0.88 (cards 0.74).
- Wet level per send: unchanged scaling ((voice x send) >> 8, as the pinned 86Box), the send rule 28 + 0.9 x CC91 is
  awemidi's (beta.130-awe.9) and unchanged. The level difference is all in the room (return -20.3 -> -5.9 dB).

## Tests (host, this chat)
- awe/synth/test/run_tests.sh (AWEROM set): PASS. Chorus vs pinned 86Box 82ec4c0 SNR >= 20 dB (identical to old);
  reverb: fxspec.py PASS - integer vs half-rate float model SNR 32.9-40.0 dB, level within 0.05 dB, echoes 42.5 dB;
  half-rate vs 44.1 kHz card model (10 kHz noise burst) within 0.7 dB per octave 125 Hz-8 kHz, T20 x0.97-1.08.
- awemidi_tests.sh: PASS (incl. GS master volume 0 -> rms 0.0). Reverb tails reach exact 0 1.4-1.9 s after the note
  (presets 0-7), while the effect still runs (FX hold 4 s).
- Dry path: /AWEFX:0-equivalent renders md5 old = new: Duke GRABBAG (awemid -x) 69cbe2da..., Descent capture 60 s
  (-fxlv 0,0) eb464c86...; 19 non-fx harness scripts byte-identical; t12_sends / t14_sdk / t12_rev* identical with fx
  level 0; chorus t13 identical with fx on.
- ASan + UBSan: t12 at 11025 / 22050 / 44100 / 48000 Hz, presets 0-7, Descent capture 40 s: clean.
- Win98: win98/test/awehand.sh PASS; i686 mingw build of emu8k.c with -Werror OK; emu8k.h unchanged (no API change).
- CPU (callgrind, gcc -m32 -O2 -march=pentium2 = makefile AWE_CFLAGS): Descent capture 60 s total 8.265G -> 8.436G
  instructions (+2.1 %; +2.9M instr/s); Duke GRABBAG 65 s 7.031G -> 7.279G (+3.5 %; +3.8M instr/s = ~0.85 % of a
  450 MHz CPU). Full-rate first version was +2.2G (fixed: 22.05 kHz rooms, wrap-free loops).
- 86Box PII-450 SBDIAG, Duke AWE music 90 s (testrig/awe/duke.sh MHZ=450, himem): old / new (same VM, one run at a time; scripted 86Box
  0935207 + xpad diff): SBEMU uses 10 % / 11 % of the CPU, "AWE32 needs 9 % / 10 % of real time", ISR average
  0.32 / 0.34 ms at 328 IRQ/s (= 10.5 % / 11.2 %: +0.66 points), longest block 3.04 / 3.42 ms, game ticks lost 0.0 %
  both. Under the 1 % budget: no switch.

## Also touched (not own files, minimal)
- awe/synth/test/fetch_build.sh: 86Box pinned to 82ec4c0 (master moved to snd_worker.h; the sed patch failed).
- awe/synth/test/ref86box/glue.c: no-op emu8k_set_fx_type / fx_level / set_eq stubs (harness_ref link broke before).
- awe/synth/test/run_tests.sh: reverb checked by fxspec.py (dry renders), fxcmp.py informational.
- awe/synth/test/harness.c: -s replay keeps a dword write's two halves together (see above).
- awe/synth/emu8k.c outside fx_*: emu8k_io_write / emu8k_io_read / state save + init: CCCA low word held until its
  high word (the screech fix above); new test/scripts/t15_cccasplit.awe + its check in run_tests.sh.
- New: testrig/awe/revfit.py, irm.py, hmp2mid.py, qrec.sh, qmemrec.py.

## HANDOFF text (paste)
### awe-reverb (features-2026-12-14)
- AWE reverb now follows a real AWE32 (86Box master's line-out fit, "AWE32Emu"): stereo rooms with early reflections
  per Creative preset, Delay / Panning Delay as echoes. Checked against KITR's AWE32 + AWE64 Gold recordings of Duke 3D
  and Descent: the reverb between notes was 0.9-4.2 dB too low, now within 0.6 dB on all four clips; Duke's stereo
  width now matches (L/R corr 0.76-0.78 vs cards 0.74, old 0.91-0.93). Also fixed: random squeals in HMI games
  (Descent) when SBEMU's sound interrupt landed between the two halves of a note's start-address write. Rooms run at 22.05 kHz: +0.85 % CPU of a
  PII-450 with Duke music (callgrind). Dry (/AWEFX:0) byte-identical. Chorus unchanged (open: 86Box's measured chorus
  is faster and shallower, KITR can't tell).

## HWTEST lines
- D810: Duke 3D (AWE32 music, SBEMU /AWE), E1L1 30 s with /AWEFX:1 on the new build, then the previous build: the new
  reverb is wider and longer (less "dry in the middle"); no crackle, no hiss in pauses, silence after quitting.
  SBDIAG AWE % old / new.
- P5PE-VM: Descent level 1 music 60 s, new vs previous build: reverb audible between notes, no clicks, and no
  random squeals / screeches (the previous build can squeal on drum notes: CCCA race); SBDIAG AWE %
  old / new; /AWEFX:0 sounds the same on both builds.
- A/B listening (either PC or headphones): ab-awe-reverb/*.wav from the chat - for Duke and Descent: 1 real AWE32,
  2 real AWE64 Gold, 3 ours old, 4 ours new (same passage, same loudness). Is 4 closer to 1/2 than 3?

## README news line
- AWE32: reverb modelled on a real AWE32 (stereo rooms + early reflections, echo presets); checked against real-card
  recordings of Duke 3D and Descent.

## Open questions
- Chorus: switch to 86Box's measured model? Needs a recording with a clear chorus (e.g. a GM song with CC93 high on a
  pad) from a real card - KITR has none.
- Other presets (Room 1-3, Hall 1, Plate, Delays) are 86Box's fit only; a game that writes them + a real-card
  recording would check them.
