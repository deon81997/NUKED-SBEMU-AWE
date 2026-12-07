<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-book.gif" alt="*"> <b><big>~ Troubleshooting ~</big></b>

<i>Something wrong? Find what you're seeing below</i>

</div>


**Before anything else:** run SC55 once, then **MENU > Files > Make a bug report** (`BUGREP`). The file it writes,
`C:\SC55\BUGREP.TXT`, starts with a plain-words guess at what's wrong, and it's often right.

It also gathers the logs, so you don't have to hunt for them:

- `SBLOG.TXT`: what SBEMU printed when it started.
- `SBDETAIL.TXT`: every start-up step. If something hung, the last `[step]` line tells you where.
- `SBTRACE.TXT`: the flight recorder, with the last 64 events and every DSP / MPU command a program sent. NOT
  SUPPORTED marks commands SBEMU doesn't emulate.

Please attach `BUGREP.TXT` to any issue you open (the details are on [[Tools]] > BUGREP).

**Windows 98 DOS boxes and the "NUKED SB-EMU" MIDI device** have their own trouble table on [[Windows 98]]. Their logs
are `C:\SC55\WIN98\SC55W.LOG` and `VERSIONS.TXT` (`SC55W.EXE /VER`), and DOS `BUGREP` copies both into `BUGREP.TXT`.

## No sound, or SBEMU won't start

| What you see | What to do |
|---|---|
| "cannot find sound card" | only PCI chips are supported. `SBEMU /SCL` lists what it can see; compare with [[Sound Cards]] |
| "DPMI host" / HDPMI errors | run `C:\HDPMI\HDPMI32I.EXE -r -x` first (the launchers do this for you) |
| Silent after Windows 98 -> MS-DOS mode (Dell D810) | fixed since beta.51/53: SBEMU reads the IRQ again and switches the chip and its amplifier back on. Update to a newer version |
| MENU says **Not loaded** | the line under the logo shows the first error from SBLOG.TXT. "MPU ?" means SBEMU is loaded but its MPU-401 doesn't answer (is protected mode off?). `SC55MENU /STATUS` prints what MENU found |
| "Out of environment space" | can't happen with SETTINGS any more: options go to SBOPTS.TXT and are passed as `@SBOPTS.TXT` |
| No music, but sound effects work | the game must use General MIDI / MPU-401 at the port MENU shows (330), and the SC-55 needs your ROMs in `C:\SC55\ROMS` (or choose a SoundFont) |
| SC-55 silent on a Pentium / MMX / K6 / Cyrix | the SC-55 and MT-32 need a Pentium Pro / II or newer, and SBEMU says so when it starts. The Sound Blaster, FM and USB still work |
| A real-mode game has no sound | use `SC55JEM.BAT` (with JEMMEX in CONFIG.SYS), not SC55.BAT. For 16-bit games like Jazz Jackrabbit: `SC55J16.BAT` |
| No digital lock on the Audigy's S/PDIF | the white RCA plug goes to the coaxial input. Try `SBEMU /SPDIFINV:1`, then check with `SBDIAG SPDIF` |

## Music too slow, stuttering, or wrong

| What you see | What to do |
|---|---|
| Music slower in a game, but fine in MIDPLAY | `SBDIAG START`, play, quit, then `SBDIAG`: it ranks the likely reasons. Or let `GAMETEST` find each game's best settings |
| Everything runs at ~90-95% speed | look at the "AC97 clock check" line, and run `CPUMHZ` (SpeedStep: plug in AC power and set the BIOS to maximum performance). Or try 48000 Hz |
| Stuttering, or the PC is too slow | `TEST.BAT` below 1.5x means the CPU is too slow for that ROM set. See whether `TEST.BAT /NOFX` (and so `/VSCFX:0`) helps, or use a SoundFont (`/VSFVOICES:32`) |
| AWE32 music silent, and SBEMU says the AWE ROM was "not found" | put `awe32.raw` from [86Box/roms](https://github.com/86box/roms) (`sound/creative/awe32.raw`) into `C:\SC55\ROMS` and start SC55 again; see [[AWE32 and AWE64]] |
| AWE32 music in a Windows 98 DOS box goes silent after a pause (between songs, paused player) | fixed in beta.134-awe.7: Windows only takes the EMU8000 from an idle DOS box when a Windows program plays MIDI, and gives it back untouched. Update |
| Loud static after about half a minute of Descent (AWE32 music + Sound Blaster effects) in a Windows 98 DOS box | fixed in beta.134-awe.2 (SC55W.VXD reloaded the DMA buffer start one byte too late). Update |
| AWE32 music about 10 dB quieter in Duke 3D than with older builds | that's the real card's level: since beta.134-awe.1 the AWE32 goes through the SB16 mixer like on a real AWE32. Turn Music volume up in the game |
| MIDPLAY hangs on the AWE32 (`/AWEMPU:GM`) after running SC55.BAT a second time | fixed in beta.134-awe.6. Update |
| Faint whistles at 11 or 22 kHz | `/VSCLPF:1` (the default since beta.109) |
| Stuck notes with a note limit | fixed long ago (beta.24): `/VSCVOICES` now releases the oldest note with a proper Note Off |
| Wrong notes on a real SC-55 through a USB cable | fixed in beta.122 (pacing at the cable's 31250 baud, plus the MPU busy bit). Update; if it still happens, `SC55 /MIDICAP:1` and `SBDIAG MIDICAP` make a report |
| One of a game's DSP commands garbles all the sound after it | fixed in beta.106 (unknown commands are skipped with the right length) |

## Freezes and crashes

| What you see | What to do |
|---|---|
| Blue screen "exception 0E ... VxD SC55W" (or noise bursts) at Descent's menu in a Windows 98 DOS box | fixed in beta.131-awe.8: SC55W.VXD checks every sound buffer before it reads it. Update |
| Freezes with SATA **Enhanced** mode (ASUS P5PE-VM, ICH5) | fixed in beta.120 (the Audigy driver was taking the disk's shared IRQ). If you still get the yellow "shares IRQ" warning and a freeze, set SATA/IDE to **Compatible** in the BIOS |
| Freezes after SC55 on beta.115-118 (P5PE-VM with an Audigy) | fixed in beta.119: the card watchdog only runs on the ES1371 now. `/CARDWD:0` turns it off completely. To narrow it down, try `P5TEST 1` to `4` |
| Freezes with a USB MIDI device (M-Audio Uno) | since beta.114, a device that stops taking MIDI is dropped. The last `[midi]` line in USBTEST.TXT, SBDETAIL.TXT or SBTRACE.TXT names the step |
| Freezes while SBEMU starts USB | the last `[usb]` line in SBDETAIL.TXT names the controller: skip it with `/USBSKIP:` (or turn USB off with `/USB:0`) |
| A 3D game glitches only with SBEMU (stray polygons) | fixed in beta.84 (the FPU state is saved now). Update |
| The PC hangs when a CD track starts | set SETTINGS > CD audio volume to Off. (Since beta.58 the BIN is read outside the card's interrupt.) |
| Looking at an empty M: freezes | fixed in beta.92; it answers "not ready" now |
| MENU or MIDPLAY crashes | send `CRASH.TXT` (in C:\SC55, or next to MIDPLAY.EXE) |
| Freezes nobody can explain | watch SBEMU live: connect a null-modem cable to a second PC, run `python DBGLOG.PY COM3` there and `SC55 /DBG:COM1` here (in Windows 98: `SC55W /DBG:COM1`). The last line shown is the last thing that happened (see `DBGLOG.TXT`) |

## USB, keys and mouse

| What you see | What to do |
|---|---|
| The pad isn't found | restart without SBEMU, run `USBTEST USBTEST.TXT` and send the file |
| Random key presses in games | fixed in beta.125. `SBDIAG KEYS` shows every key SBEMU typed and why, and `SBDIAG SOAK 30` must say PASS |
| The USB mouse jumps or clicks by itself (D810) | fixed in beta.78 (packets are sent whole) |
| The USB mouse does nothing | load the mouse driver **after** SC55. With SC55JEM, plug the mouse in before SBEMU starts, or use `/USBMS:2` |
| The BIOS USB keyboard stopped working | that's expected while SBEMU owns USB, and SBEMU types it itself instead (`/USBKB:1`). `/USB:0` leaves USB to the BIOS |
| The wrong pad layout in a game | `SBEMU /PADLOG` shows what was picked; fix it in PADUSER.TXT |

## CD images

| What you see | What to do |
|---|---|
| "Not ready reading drive M" | nothing is mounted: use CDIMG or the CD images screen |
| A CUE with `!` that won't mount | **F** writes a copy with a short name. Several BIN files have to be joined into one first |
| "The drive is locked or in use" | fixed in beta.71; otherwise a program still has files open on M: |
| A game finds the empty real drive | M: has been the first CD drive since beta.82, but games that scan A: to Z: need the real drive's driver unloaded |
| Loading fails | run `C:\CDSET\CDDIAG.BAT` right after a restart, and note which step fails |

## Boot files

| What you see | What to do |
|---|---|
| Windows 98 won't start after BOOTCFG / JEMMCFG | press F8 > Command prompt only, then run `C:\RESET.BAT` |
| "Device driver not found: 'XCDROM'" | the device name is XCD0001 now: run `C:\RESET.BAT`, restart, and run BOOTCFG X again |
| A batch file misbehaves | run it from plain DOS; `COMMAND /Y /C file.bat` steps through it line by line |
| A display mode leaves an unreadable screen | hold Shift while MENU starts (or delete `C:\SC55\THEME.CFG`) |
