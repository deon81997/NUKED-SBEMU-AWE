# opl3latch - Nuked-OPL3 267ec68 (mixer latch L/R) A/B rig

Host side (seconds):
- `build.sh [OLDREF] [UPSTREAM]` builds `render-*` in /tmp/opl3latch/bin: our -fast and win98 opl3.c at OLDREF
  (default origin/main) and in the working tree, upstream cfedb09 (-fast's base), cfedb09 + 267ec68's mix patch,
  765ec96, 267ec68; `*_nq` = -fast without OPL_QUIRK_CHANNELSAMPLEDELAY. Also `capture` (AdPlug, apt libadplug-dev).
- `capture FILE OUT.EV [s]`: real OPL music (AdPlug test/testmus: DRO/RAW/ADL/VGM/CMF/RAD game captures) -> EV.
  `synth.py DIR`: seeded EV files for OPL2, OPL2 rhythm, OPL3 stereo routing, 4-op, 4-op + rhythm.
- `cmp.py DIR`: byte identity vs upstream, old/new diff per side, residual after undoing the 1-sample L/R swap,
  no-quirk build check, SBEMU calls (WriteRegBuffered + GenerateStream) at 22050/44100 with octave-band level change.
  `render.c` = the render loop for every variant. Results: results-2026-12-14.txt.

DOS side: `perf86.sh LABEL SBEMU.EXE EV [opts] [s]` = 86Box P3B-F Pentium II 450 + ES1371 (store-86rig + store-dos71),
`OPLPLAY.EXE` (oplplay.c) plays the EV on 388h/38Ah in real time, SBDIAG CPU before/after; `WAV=1` records 86Box's
sound (OpenAL wave backend) to /tmp/perf86/vm-LABEL/out.wav.
