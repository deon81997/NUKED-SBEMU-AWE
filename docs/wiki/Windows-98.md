<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-win98.gif" alt="*"> <b><big>~ Windows 98 ~</big></b>

<i>Sound in DOS boxes, and an SC-55 for Windows programs</i>

</div>


The DOS pack plays the SC-55 when you boot into plain DOS. The **Windows 98 part** brings the same sound to the
Windows side. It's a small tray program, `SC55W.EXE`, and it gives you:

- **Sound in DOS boxes.** DOS games in a window or full screen get a Sound Blaster (1.5 / 2.0 / Pro / Pro 2 / 16),
  OPL3 FM at 388h and an MPU-401 at 330h. The music goes to the SC-55 (or the MT-32 or a SoundFont), the FM to the
  DOSBox or Nuked OPL3 core, and the digital sound through your normal Windows sound driver.
- **A MIDI device for Windows programs** called **"NUKED SB-EMU"**. Media Player, sequencers and Windows games can
  play on the same synth, and its volume follows Windows.
- **Joysticks.** DOS boxes get a game port (201h, or anything from 200h to 20Fh) and the BIOS joystick call, fed by
  any pad Windows knows. *Set up...* adds a "NUKED SB-EMU Game Port" and "NUKED SB-EMU Joystick" for Windows games
  too. An unofficial **Xbox 360 pad driver** for Windows 98 is in the pack as well.
- **The AWE32** (this edition only): the EMU8000 at 620h in DOS boxes, a second Windows MIDI device called **"AWE32
  MIDI Synth"**, and a bank manager for your own SF2 / SBK banks. See [[AWE32 and AWE64]].

It doesn't replace "Restart in MS-DOS mode" for games that need all the memory or won't run in a DOS box; use the
DOS pack for those ([[Quick Start]]). SBEMU itself can't load inside a DOS box while Windows runs, so this program
takes its place. The full manual is `README98.TXT` in the zip.

## Install it

```text
  1. Install your sound card's Windows 98 driver first (D810: SigmaTel AC'97). Windows must be able to play a .WAV.
  2. Install the DOS pack (SETUP, see Quick Start), then run SETUP98.BAT
     (or FILES\WIN98\SC55W.EXE /INSTALL).
  3. In the setup window: pack folder C:\SC55 (the Windows files go to C:\SC55\WIN98),
     Start with Windows (leave it on), make "NUKED SB-EMU" the default MIDI device,
     turn off Windows' own SB emulation (SBEMUL), and add BLASTER= only if AUTOEXEC.BAT has none.
  4. Restart Windows. A keyboard icon appears next to the clock; the SC-55 is ready a few seconds later.
```

Nothing in CONFIG.SYS is changed. Everything Setup does change is noted in `C:\SC55\WIN98\SC55W.INI` and put back by
the uninstaller (Control Panel > Add/Remove Programs, or `SC55W.EXE /UNINSTALL`). Remove the Windows part **before**
running the DOS pack's `UNINSTAL.BAT`.

It needs a Pentium II or newer. On SSE2 CPUs (Pentium 4 / M, Athlon 64...) the faster `SC55WM.EXE` runs, on older
ones `SC55W2.EXE`. `SC55W.EXE` picks the right one for you.

## The tray icon

Right-click the icon next to the clock:

| Item | What it does |
|---|---|
| **Status...** | what's running, any problems, the CPU load and some counters (MIDI bytes, FM writes, SB interrupts). Double-clicking the icon does the same |
| **Settings...** | the settings window (below) |
| **All notes off** | stops stuck notes |
| **MIDI to** | where the music goes, and you can switch **while a game plays** (since beta.130-w98.8): **Emulated synth**, or any Windows MIDI output, such as a USB MIDI cable (M-Audio Uno) to a real SC-55. The new output first gets the song's current state (reset, instruments, controllers, then volume, with the ~50 ms a real SC-55 needs after a reset), so there are no stuck notes and no loud blast. Remembered as `SC55W.INI MidiOut=` |
| **Exit** | stops it. DOS boxes lose their sound and the MIDI device goes quiet |

In a DOS game's setup, pick the Sound Blaster type you set (**Sound Blaster Pro** by default, like in DOS, or **Sound
Blaster 16** with Type = SB16), **220, IRQ 5 or 7, DMA 1, 16-bit DMA 5 (SB16)**, as Status and the BLASTER line show,
and **General MIDI / Sound Canvas / MPU-401 at 330** (or MT-32 / AdLib).

## Command line

| Command | What it does |
|---|---|
| `C:\SC55\WIN98\SC55W.EXE` | start it (or show the status if it's already running) |
| `SC55W.EXE /SETTINGS` | open the settings |
| `SC55W.EXE /EXIT` | stop it |
| `SC55W.EXE /MOUT:SYNTH` / `USB` / `USB2` / `NEXT` / `2` / `"device name"` | the **MIDI to** switch, also while SC55W runs. `USB` = the first Windows MIDI output with USB in its name (or the first one), `NEXT` = the next one in the menu. `/MUSB:1` in `SBOPTS.TXT` makes USB the starting choice when `MidiOut=` isn't set |
| `SC55W.EXE /VER` | shows the version of every Windows 98 file and writes them to `C:\SC55\WIN98\VERSIONS.TXT` (SC55W*.EXE, SC55W.VXD, SC55MIDI.DRV and its WINDOWS\SYSTEM copy, NUKEDJOY.VXD). Files older than beta.130-w98.8 say "no version tag" |
| `SC55W.EXE /DBG:COM1[:level][:baud]` / `/DBG:0` / `/DBG:DUMP` | the serial debug link, like DOS `SC55 /DBG` (or Settings > Debug). `SC55W.VXD` writes COM1 itself, so the last lines reach `DBGLOG.PY` on a second PC even when Windows hangs. Levels 1-3; `DUMP` sends the level-3 port capture. In this edition it also shows the EMU8000 ports (`awe=` in the S line, captured at level 3), which DOS box has the chip, keys held and sample RAM, and bank loads. Since w98.10 / awe.10 it costs nothing even while it's on |
| `SC55W.EXE /INSTALL` / `/UNINSTALL` | setup / uninstall |
| `SC55W.EXE /AWE:620` | the AWE32 in DOS boxes (or Settings > AWE32), see [[AWE32 and AWE64]] |

## Settings

The settings window has the tabs **Sound and MIDI**, **Joystick**, **Pad keys**, **AWE32** and **Debug**
(the serial debug link, since beta.130-w98.9; stored as `SC55W.INI [Debug] Link=`). The **AWE32** tab also has Creative's AWE Control settings (reverb and chorus type and level, bass and treble) and "Clear all user banks" since beta.134-awe.4. Ctrl+Tab moves to the next
one. "Sound and MIDI" has the same options as DOS SETTINGS and writes the same `SBOPTS.TXT`
([[Switch Reference]]), so DOS and Windows always agree. The line at the bottom shows exactly what will be saved.
Changes apply at once, in DOS boxes too.

| Group | Options (SBEMU switch) |
|---|---|
| Sound Blaster | port 220/240 (`/A`), IRQ 5/7/9/10 (`/I`), DMA (`/D`, `/H`), type (`/T`), FM off / DOSBox / Nuked (`/OPL`, `/FMCORE`) |
| MIDI | MPU-401 at 330 / 300 / off (`/P`, `/VMPU`), synth SC-55 / SoundFont (`/VSF`) / MT-32 (`/VMT32`), ROM set (`/VSCSET`), **MIDI to** (like the tray menu) |
| SC-55 / MT-32 | gain (`/VSCGAIN`), note limit (`/VSCVOICES`), reverb and chorus (`/VSCFX`), automatic speed control (`/VSCAUTO`), **low-pass** (`/VSCLPF`, on by default like in DOS since beta.109). In Windows it filters the SC-55's 32 kHz sound when the output is 22050 Hz, so high notes and cymbals don't whistle; it does nothing at 32000 Hz and up, and its cost is too small to measure |
| SoundFont | reverb, room, damping, chorus, voices, following the song's sends (`/VSFREV` ... `/VSFSEND`) |
| Volume | master `/VOL`, effects `/VSBVOL`, FM `/VOPLVOL`, MIDI `/VMIDIVOL` (0-400) |
| Output | sample rate `/K` (22050-48000), render-ahead `/VSCAHEAD` (20 ms or more in Windows), `/FIXTC` |

**Joystick tab:** the game port on or off, its address (200-20F), the stick type (standard, CH Flightstick Pro,
Thrustmaster FCS or Gravis GrIP, like DOS `/JOYMODE`), the BIOS joystick call, *Set up...* / *Remove* for the NUKED
Game Port and Joystick, the dead zone, and a live test.

**Pad keys tab:** pad buttons press keys in DOS boxes, with a layout per game. There are layouts for 3500+ games from
Keyb2Joypad's `keyb2joypad.cpp` (download it as `DOWNLOADS.TXT` explains, into `C:\SC55\PADMAP`), and your own go in
`C:\SC55\PADUSER.TXT`. Without a layout, the sticks and A B X Y are the DOS joystick, the D-pad is the arrow keys,
Start is Enter and Back is Esc.

**Pad key filters** (since beta.130-w98.8, like DOS beta.125) stop keys from typing themselves when a stick drifts or
a trigger rests half-pressed. A stick types its key once it's past half its travel (`/JOYDZ`, 10% = half) and lets go
below three quarters of that, and only after it was seen at rest once and past the line twice in a row. Buttons
count after two matching reads. Triggers switch on past 63% and off below 38%.

Windows-only options live in `C:\SC55\WIN98\SC55W.INI`. Under `[SC55W]`: `BufferMs=80`, `BlockMs=10`,
`BufferAuto=1`, `OutputSleep=1`, `CpuMax=60`, `StartDelay=15`, `Joystick=1`, `JoyBios=1`, `PadKeys=1`,
`X360Prompt=1`, `TraceFile=0`, `RecordWav=`. Under `[Joystick]` (the Joystick tab writes it): `Port=201`, `Type=0`
(0 standard, 1 CH, 2 FCS, 3 GrIP), `WindowsPort=0`, `NukedJoystick=1`, `NukedMode=0` (0 = the pad, 1 = the game port
as DOS sees it), `DeadZone=10`. Under `[Pad]`: which Windows joystick button is which pad button. The default is the
Xbox 360 driver's order (`A=1 B=2 X=3 Y=4 LB=5 RB=6 Back=7 Start=8 LS=9 RS=10`, D-pad = POV hat, `Triggers=Z`,
`RStickX=U`, `RStickY=R`).

## MPU-401 intelligent mode

Some games ask the MPU-401 for its version, or send it "I want to send data" commands (that's intelligent mode).
Since **beta.130-w98.8** (like DOS beta.122), every command gets its proper answer and command bytes are no longer
played as notes, so those games don't get wrong or extra notes any more. Status and `SC55W.LOG` count the sequencer
bytes the MPU-401 ignores (its built-in sequencer isn't emulated).

## CPU load

It's about as heavy as in DOS, and Status shows the load. If the music slows down or breaks up: use 22050 or 32000
Hz, keep automatic speed control on (or turn reverb and chorus off), set the note limit to 16, or use the original
SC-55 ROM set instead of the mkII. While nothing plays it rests, at about **0.25%** of a Pentium II 450.

## Trouble?

| What you see | What to do |
|---|---|
| "Port 220 is taken by another driver" | Windows' SBEMUL is on (run Setup again with that box ticked), or the card's own DOS support is: turn it off, or use port 240 |
| "IRQ n / DMA n could not be taken over" | choose another IRQ (5, 7, 9 or 10) or DMA, and set the game to match |
| "Cannot open the sound output" | the Windows sound driver is missing or busy: check Control Panel > Sounds |
| No MIDI in a Windows program | SC55W.EXE must be running (tray icon), and the program must use "NUKED SB-EMU" (Control Panel > Multimedia > MIDI) |
| Sound breaks up or comes in bursts | raise `BufferMs` or lower the sample rate; `BufferAuto=1` (the default) handles full-screen games |
| Windows froze while it was starting | the next start skips the step that hung and tells you which one it was (`SC55W.INI [State] Step=`). Start SC55W.EXE by hand and send `SC55W.LOG` |
| Which version is this? | `SC55W.EXE /VER` and `VERSIONS.TXT`. DOS `BUGREP` copies both logs into `BUGREP.TXT` (see [[Troubleshooting]]) |
