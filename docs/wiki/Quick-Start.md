<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-crate.gif" alt="*"> <b><big>~ Quick Start ~</big></b>

<i>Installing in DOS: from zip to music in about five minutes</i>

</div>


This page gets you from the zip to music in your first game. Nothing here changes your boot files; you can try
it all and walk away again.

## What you need

| | Minimum | Nice to have |
|---|---|---|
| **CPU** | any Pentium for the Sound Blaster, FM and USB; a **Pentium Pro / II** for the SC-55 and MT-32 and AWE32 | a Pentium M / III at 1 GHz or more for the SC-55 |
| **Memory** | 32 MB (about 21 MB stay in use while the SC-55 runs) | 64 MB or more |
| **Sound** | a PCI or onboard chip from [[Sound Cards]] | Intel AC'97 or HD Audio |
| **DOS** | MS-DOS 6.22 / 7.x or FreeDOS, in plain DOS | Windows 98's "Restart in MS-DOS mode" |
| **Disk** | about 25 MB, plus room for disc images | |

The SC-55 is the hungry part. The emulator runs the real module's processor clock by clock, so a fast CPU helps.
If yours struggles, a SoundFont plays the same music with a fraction of the work ([[Synths]]).

## Install it

```text
  1. Unzip. Copy the NUKEDSB folder to the hard disk.
  2. In DOS, inside that folder:   SETUP        (SETUP D = install to D:)
  3. Optional, disc images:        CDINST       (CDINST D)
  4. Your SC-55 ROM dumps go in C:\SC55\ROMS. File names don't matter: they're found by
     what's inside. (Or put them in NUKEDSB\FILES\ROMS before step 2.)
     No ROMs? Use a SoundFont instead (see Synths).
     AWE32: awe32.raw from 86Box's ROM set goes there too (see AWE32 and AWE64).
```

SETUP and CDINST **only copy files**. They never touch CONFIG.SYS or AUTOEXEC.BAT, and nothing starts by itself
afterwards. SETUP makes `C:\SC55` (SBEMU, the menu and the tools), `C:\HDPMI`, the CD-ROM drivers and the launchers.
CDINST adds `C:\CDSET`, `C:\CDIMAGES` (with a small test disc) and `C:\MOUNT.BAT`.

On Windows 98, also run `SETUP98.BAT` to get sound in DOS boxes and a Windows MIDI device; see [[Windows 98]].

## First boot

1. Restart in **MS-DOS mode** (Windows 98: Start > Shut Down > Restart in MS-DOS mode).
2. Run `C:\SC55\MENU`. The first time, it offers an **Automatic setup**: it tries every ROM set you have on your
   CPU and picks the best one that stays under half the CPU, so your games keep the other half.
3. Run `C:\SC55\TEST.BAT` if you're curious. It boots the SC-55 from your ROMs and measures the speed; you want
   **1.5x real time** or better.
4. Run `C:\SC55\SC55.BAT` to start SBEMU, then `C:\SC55\MPUTEST.EXE` for a test tune.
5. In each game's setup, pick **Sound Blaster Pro** and **General MIDI / Sound Canvas** (or **MT-32**), or **AWE32** with the EMU port at 620, with the
   values MENU shows in its top right corner. That's usually **220, IRQ 7, DMA 1 and MPU 330**. Want a **Sound
   Blaster 16** instead? Set *Type* to SB16 in SETTINGS, and use 16-bit DMA 5 in the game.

> <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ic-sparkle.gif" alt="*"> Everything above is in MENU too: Sound, Settings, Tests, Games, CD-ROM and Files.

## Which launcher?

DOS games come in a few flavours, and each needs SBEMU set up a little differently. Pick the launcher that matches
the game:

| Launcher | For | Needs |
|---|---|---|
| `C:\SC55\SC55.BAT [options]` | **protected-mode games** (DOS/4GW, DOS32A, DJGPP...), which is most games from 1993 on | nothing extra: HDPMI is loaded for you, no memory manager |
| `C:\SC55\SC55JEM.BAT` | **real-mode games** too | JEMMEX loaded by CONFIG.SYS (JEMM 5.86 and QPIEMU are included; see `JEMMCFG.BAT` or `C:\SC55\DOSMODE\REALMODE.TXT`) |
| `C:\SC55\SC55QMM.BAT` | real-mode games with QEMM | your own QEMM (not included) |
| `C:\SC55\SC55J16.BAT` | 16-bit protected-mode games such as Jazz Jackrabbit | JEMMEX from CONFIG.SYS, like SC55JEM |
| `C:\CDSET\HYBRID.BAT` | CD drive, SC-55 and CD music in one go | CDINST |

Since beta.115, `SC55.BAT` and `SC55JEM.BAT` load the virtual CD driver themselves when CDINST was run, so CD music
plays with them too. HYBRID is the older way and still works.

Every launcher reads your saved settings from `C:\SC55\SBOPTS.TXT` and takes up to four extra options for this one
run:

```text
  SC55 /VSCGAIN:150         a bit louder
  SC55 /VSCSET:mk2-v1.01    the SC-55mkII ROM set
  SC55 /VMT32:MT32          the MT-32 instead of the SC-55, this time only
```

**SBEMU stays loaded until you restart.** Don't run two launchers in one session; restart to switch.
Every start writes `C:\SC55\SBLOG.TXT` (what SBEMU printed) and `SBDETAIL.TXT` (every start-up step), which is the
first place to look if something goes wrong.

## Uninstall

`C:\SC55\UNINSTAL` lists what it found and asks before it removes anything. Press K to keep your ROMs, SoundFonts and
settings in `C:\SC55SAVE`, or D to delete those too. `CLEANUP.BAT` only removes leftovers from older versions.
