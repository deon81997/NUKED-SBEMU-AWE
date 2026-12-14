# mpu401-eval (round upstream-2026-12-14): upstream intelligent-mode MPU-401 vs ours

- `host/build.sh UPSTREAM_DIR` - host tempo test of upstream `sbemu/mpu401.c` (crazii/SBEMU 6e22117): a pretend game
  answers every track request, `MPU401_Update(N)` is called like SBEMU's sound interrupt. Prints achieved/asked tempo per
  N; second table = `host/sched-fix.diff` (keep the overshoot, wait instead of skipping while a request is open) + one
  `MPU401_Update(0)` after the game answers.
- `intseq.c` (DJGPP, `INTSEQ.EXE`): reset, ACh/ADh, D0h messages + running status, DFh SysEx, then the sequencer
  (timebase, tempo, track mask, play, answers F0h requests, tempo measured on the guest clock), then UART mode. AFh probes
  after each step show whether the card still answers in intelligent mode. Logs to C:\INTSEQ.LOG (closed per line).
- `run.sh NAME SBEMU.EXE "TEST" "OPTS" FILES...`: QEMU dos71 (store-dos71), HDPMI32I + `SBEMU /MCOM:1 /RM:0 OPTS` + TEST;
  COM1 = the MIDI cable -> /tmp/mpe/out/NAME.com1 (hex). Same channel for both builds (upstream has no /MIDICAP).
- `comcmp.py SCRIPT.TXT NAME.com1`: COM1 events vs testrig/midi/midicap.py's reference MPU-401 for an MPUPLAY script.
