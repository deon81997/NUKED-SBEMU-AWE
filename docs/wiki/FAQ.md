<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-trophy.gif" alt="*"> <b><big>~ FAQ ~</big></b>

<i>The questions that come up most</i>

</div>


**Do I need a real Roland SC-55?**
No. The SC-55 is emulated clock by clock (Nuked-SC55). You do need your own ROM dumps from the module, or you can use a
SoundFont, which needs no ROMs at all. And if you *do* have a real synth, you can plug it into a USB MIDI cable and use
that instead ([[Synths]]).

**Are the ROMs included?**
No, you bring your own dumps. They go in `C:\SC55\ROMS`, and they're found by content, so the file names don't matter.

**Will it run on my PC?**
For the Sound Blaster, FM and USB: any Pentium with a supported PCI sound chip ([[Sound Cards]]). For the SC-55: a
Pentium Pro / II at the very least, and realistically around 1 GHz or more for the mk1. Settings > Automatic setup
gives you the real answer for your PC.

**What about Windows 98?**
SBEMU itself runs in plain DOS, so use "Restart in MS-DOS mode" for it. `SETUP98.BAT` adds the Windows side
(`README98.TXT` has the details):
- a Sound Blaster (1.5 to 16), OPL3 and MPU-401 for DOS boxes (`SC55W.VXD`), plus the AWE32 at 620h, played by
  the same synths
- a **"NUKED SB-EMU" MIDI device** for Windows programs, and a second one, the **AWE32 MIDI Synth** (see [[AWE32 and AWE64]])
- a tray program with a settings window (tabs: Sound and MIDI, Joystick, Pad keys, AWE32 and Debug), with
  its settings shared with DOS, and a MIDI output switch (synth or USB) in the tray menu, in Settings, or with
  `SC55W /MOUT:SYNTH|USB|USB2|NEXT`
- **joysticks**: any pad Windows knows plays DOS games in DOS boxes, and *Set up...* adds a NUKED SB-EMU Game Port and
  Joystick for Windows games too
- **pad keys** per game in DOS boxes, and an unofficial Xbox 360 pad driver for Windows 98 (with English install
  steps)
- the **serial debug link**, as in DOS: `SC55W /DBG:COM1[:level]` or Settings > Debug. `SC55W.VXD` writes to COM1
  itself, so the last lines reach `DBGLOG.PY` even if Windows hangs (they're marked W98). It also shows the EMU8000 ports (`awe=`), which DOS box has the chip, and the AWE32 MIDI Synth's bank loads
- about 0.25% CPU while idle on a Pentium II; `SC55W.EXE` picks its SSE2 build (`SC55WM`) or the Pentium II build
  (`SC55W2`) by itself
- the command line: `C:\SC55\WIN98\SC55W.EXE` (start / status), `/SETTINGS`, `/EXIT`, `/VER`;
  `FILES\WIN98\SC55W.EXE /INSTALL` is the same as SETUP98, and `/UNINSTALL` removes it

**Protected-mode or real-mode game: which launcher?**
For DOS/4GW-style games, `SC55.BAT`. For real-mode games, `SC55JEM.BAT` with JEMMEX loaded by CONFIG.SYS (or QEMM with
`SC55QMM.BAT`). See [[Quick Start]].

**How do I stop SBEMU?**
You can't unload it; restart the PC.

**Does it change my CONFIG.SYS or AUTOEXEC.BAT?**
No. Only the optional `BOOTCFG.BAT` and `JEMMCFG.BAT` do, after making a backup, and `C:\RESET.BAT` puts the originals
back exactly.

**Which settings should my game use?**
Sound Blaster Pro (the default type; Sound Blaster 16 once SETTINGS has Type = SB16), port 220, IRQ 7, DMA 1 (16-bit
DMA 5 with the SB16), and General MIDI / MPU-401 at 330. Or simply whatever MENU shows in its top right
corner. For AWE32 games: AWE32, with the EMU port at 620.

**MT-32 games?**
Use `/VMT32:MT32` for that game (MENU > Games > SBEMU options), with your MT-32 dumps in `C:\SC55\ROMS`.

**Can I switch between the emulated synth and my real synth mid-game?**
Yes: press **Ctrl+Alt+F11**, or use `SBEMU /MOUT:...` ([[Synths]]).

**My laptop has no gameport.**
SBEMU answers on port 201h with a USB pad ([[USB]]).

**CD music?**
Mount a .CUE + BIN in the CD images screen and it plays through your sound card ([[CD Images]]).

**Does it slow my games down?**
Every feature is measured on a Pentium II 450 before release, and anything that costs more than 1% is either off by
default or behind a switch.

**Something broke.**
MENU > Files > Make a bug report, then open an issue with `BUGREP.TXT` attached. See [[Troubleshooting]].

**What's the AWE32 Edition?**
A separate line of NUKED SB-EMU ([NUKED-SBEMU-AWE](https://github.com/deon81997/NUKED-SBEMU-AWE)) with an emulated
EMU8000 (AWE32 / AWE64), kept in step with the main releases. See [[AWE32 and AWE64]].

**Can the AWE32 and the SC-55 play at the same time?**
Yes, that's the default (`/AWEMPU:1`): AWE32 music on 620h, General MIDI on 330h.

**Where do I get the AWE32 ROM?**
From 86Box's ROM set: [86Box/roms](https://github.com/86box/roms), file `sound/creative/awe32.raw`. Copy it into
`C:\SC55\ROMS` as it is; there's no need to rename it. See [[AWE32 and AWE64]].
