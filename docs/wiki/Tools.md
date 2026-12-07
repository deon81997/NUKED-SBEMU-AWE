<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-bug.gif" alt="*"> <b><big>~ Tools ~</big></b>

<i>The test bench in C:\SC55</i>

</div>


The pack comes with a whole workbench of small tools for checking, measuring and reporting. Every EXE answers
`NAME /VER` with the pack version, and most of them are in MENU > Tests and MENU > Files too.

## SBDIAG: why is the music slow?

SBEMU can measure itself while a game runs. SBDIAG switches that on and reads the results back. It never touches the
timer or the sound card, so it doesn't change what it's measuring.

```text
  SC55                 start SBEMU as usual
  SBDIAG START         start measuring
  (play the game for a minute or two with music, then quit it)
  SBDIAG               the report, on screen and in C:\SC55\SBDIAG.TXT
```

| Command | |
|---|---|
| `SBDIAG START` / `STOP` | start / stop measuring |
| `SBDIAG` | the report: lost timer ticks, how long the sound interrupt holds up the timer, synth load, port traps and dropped MIDI, most important first |
| `SBDIAG USB` | the USB MIDI device: port, state, counters, last error |
| `SBDIAG MIDICAP [file]` | what `/MIDICAP:1` recorded (the game's MPU bytes and the USB MIDI packets) |
| `SBDIAG WC` | video write-combining (`/VWC`): on, off or unavailable, and why |
| `SBDIAG KEYS [CLEAR]` | every key SBEMU typed (USB keyboard, pads, repeats) and why |
| `SBDIAG SOAK [min]` | an idle test (default 30 min): with nothing touched, no key may be typed (KEYSOAK.TXT) |
| `SBDIAG SPDIF [0\|1\|ONLY]` | Audigy S/PDIF: show it or switch it |
| `SBDIAG TONE [s]` | a 1 kHz test tone: left, right, then both |
| `SBDIAG DBG [DUMP\|HANG\|LEVEL n\|LOG text]` | the serial debug link (`/DBG`) |
| `SBDIAG FLUSH` | write the flight recorder to SBTRACE.TXT now |
| `SBDIAG DOCTOR` | the "what's probably going wrong" summary that BUGREP puts at the top |

## GAMETEST: your games, tested for you

GAMETEST runs your games with SBDIAG and collects the music clock for each test: green is 99-100%, yellow 95-99%,
red anything below.

```text
  SC55
  GAMETEST          pick the games, the test length and SBEMU options, then Run
  GAMETEST /RUN     run the ticked tests straight away
```

- Doom-engine and Apogee / Build games (Duke 3D) get their sound setup matched to SBEMU automatically (the original
  is kept as `<name>.GTB`).
- Doom and Doom II play `-playdemo demo1`; Duke 3D plays its demos and SBEMU types the quit keys. Each game can have
  its own start and quit keys, S and Q (`W2` = wait 2 s, ESC, ENTER, F1-F12, A-Z...).
- "Test ALL options" tries every combination of render-ahead, timer give-back, reverb and speed control. The best
  settings per game go into GTBEST.CFG, and MENU's Play uses them.
- The results go to GAMETEST.TXT and GTFULL.TXT. If a game locks up: restart, run SC55 and GAMETEST, and it offers to
  carry on where it stopped.

## JOYTEST

Shows what a DOS game sees on port 201h: four axes in microseconds and four buttons. **G** switches to the GrIP view,
and Esc or Q quits. `JOYTEST /GRIP` starts in it, and `JOYTEST /LOG:n FILE` writes n readings 0.2 s apart. It works
with a real gameport too.

## USBTEST

Finds USB pads, keyboards, mice, sticks and MIDI devices **the same way SBEMU does**, and shows every step. Run it
**without SBEMU** loaded (it won't start otherwise).

| | |
|---|---|
| `USBTEST` | the controllers and ports, then everything live; Esc quits |
| `USBTEST FILE` | the same, also written to FILE (send it to me) |
| `USBTEST FILE /T:n` | stops by itself after n seconds |
| `USBTEST /PAD:GAME.EXE` | the pad layout SBEMU would use for that program, and the key each button types |
| N / M / S | the MIDI test note again / the MIDI descriptors / the disk info again |

## WCSET: fast video

Switches on write-combining for the VESA frame buffer (on Pentium Pro / II / III / M, Athlon and newer), so graphics
reach the card faster.

| | |
|---|---|
| `WCSET [LIST]` | the CPU, the MTRRs, the frame buffer and the current setting |
| `WCSET ON` | on now (until the next reboot), and the setting becomes ON |
| `WCSET OFF` | removes WCSET's MTRR, and the setting becomes OFF |
| `WCSET AUTO` | the default: MENU and MIDPLAY switch it on while they run |
| `WCSET /BENCH` | frame buffer speed in MB/s with WC off and on (WCBENCH.TXT) |
| `WCSET /ASK` | LIST, then asks (Settings > Fast video) |

It works with HIMEM only and with JEMM, and refuses under EMM386 / QEMM and in Windows. `SET WCSET=OFF` overrides it.
For **games**, use `SC55 /VWC:1` (see the [[Switch Reference]]).

## BUGREP: making a bug report

MENU > Files > Make a bug report, or `C:\SC55\BUGREP`. It writes `C:\SC55\BUGREP.TXT`: a plain-words guess at the
likely problem at the top (SBDIAG DOCTOR), then every program's version, CONFIG.SYS, AUTOEXEC.BAT, MSDOS.SYS, the
environment, MEM /C, your settings, SBLOG.TXT, SBDETAIL.TXT, SBTRACE.TXT, test results and file lists (ROMs by name
only). Nothing is changed or sent anywhere. Run SC55 once first.

## P5TEST: hunting a freeze

Run `P5TEST N` instead of SC55.BAT, do whatever froze before, then reboot after a freeze and run the next number. The
last run's logs are saved first, as `P5T<N>.LOG`.

| N | Start-up |
|:---:|---|
| 1 | SC55 as shipped (card watchdog auto, CD music on) |
| 2 | card watchdog forced on (`/CARDWD:1`), CD music on |
| 3 | card watchdog forced on, uCDD and CD music off |
| 4 | card watchdog off, uCDD and CD music off |

## More tools

| Tool | |
|---|---|
| `MPUTEST [/P:330] [/L] [/USB]` | a test tune through SBEMU (`/L` loops it); `/USB` = MENU's USB MIDI test |
| `TEST.BAT [options]` | SC-55 boot and speed test, writes SC55LOG.TXT |
| `SC55WAV rom-folder [out.wav] [/S:set] [/R:rate] [/G:pct] [/B:sec] [/V] [/N]` | renders the SC-55 to a WAV file, no sound card needed; `SC55LOG` does the same and writes SC55LOG.TXT |
| `CPUMHZ [/LOAD]` | the real CPU clock, live (SpeedStep in DOS) |
| `TIMETEST` | timer test |
| `KMTEST` | keyboard / mouse test |
| `PADCONV` | turns keyb2joypad.cpp (`C:\SC55\PADMAP`) into `PADMAP.TXT` by hand (SBEMU does it at its next start anyway) |
| `SBEMU16` | SBEMU for 16-bit protected-mode games, with HDPMI16I (`SC55J16.BAT`) |
| `USBDRV` | the USB drive letters |
| `SC55RUN.BAT` | the part every launcher shares (SC55, SC55JEM, SC55J16, SC55QMM and HYBRID call it); not meant to be run by hand |
| `SC55OLD.BAT` | for comparison tests only: runs `SBEMU25.EXE`, the old SBEMU beta.25, kept on purpose |
| `CDCHK.COM` | a 13-byte helper the batch files use to ask "is MSCDEX / SHSUCDX loaded?" |
| `DBGLOG.PY` | runs on a second PC and shows the serial debug link's log, with DOS and Windows 98 lines marked DOS / W98 (`DBGLOG.TXT` describes the cables) |
