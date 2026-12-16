<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/title.gif" width="420" alt="NUKED SB-EMU AWE32 Edition">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/vox-port220.gif" alt="*"> <b><big>~ Welcome to the Wiki ~</big></b>

<i>A Roland Sound Canvas for your DOS games, no MIDI hardware needed</i>

</div>


<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/port220-hello.gif" width="360" alt="Port 220 says hi"> <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/vox-claude.gif" width="110" alt="Claude">

</div>

Back in the day, the best DOS game music came out of a Roland Sound Canvas: a box that cost as much as the rest of
your sound setup put together. **NUKED SB-EMU AWE32 Edition** puts one inside the PC you already have.

It turns the PCI sound chip in your retro PC into a **Sound Blaster 16 with OPL3 FM and an MPU-401**, so DOS games
find exactly what they expect. The MIDI music then plays through an emulated **Roland SC-55** (Nuked-SC55, running
from your own ROM dumps), a **SoundFont**, an emulated **MT-32 / CM-32L**, or a **real synth** on a USB MIDI
cable. This edition also emulates a **Sound Blaster AWE32 / AWE64**, the EMU8000 wavetable at port 620; see [[AWE32 and AWE64]].

Along the way it picked up a few more tricks: a virtual CD drive with CD music, USB pads, keyboards, mice and sticks
in plain DOS, a menu (in 3D if you like) and a MIDI player.

> <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/new.gif" alt="*"> **This is the AWE32 Edition**, a separate line of the project ([NUKED-SBEMU-AWE](https://github.com/deon81997/NUKED-SBEMU-AWE)). Everything on these pages works the same as in the main NUKED SB-EMU, unless it mentions the AWE32.

## Newest version: beta.135-awe.3

<a href="https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.135-awe.3-usb"><img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/btn-download.gif" alt="Download"></a> **[NUKED-SB-EMU-1.0.0-beta.135-awe.3-usb.zip](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.135-awe.3-usb)** holds the DOS pack and the Windows 98 part. Every change is listed in the [[Changelog]].

`beta.135-awe.3` is main-line **beta.135** (two sound cards of the same kind with `/SC:N`, right error messages, the
Nuked OPL3 latch fix in DOS and Windows 98, uCDD 0.9.5-a4 and SHSUCDX 3.10; before that Munt 2.8.6, the SB16
mixer's real 2 dB steps, S/PDIF on the Audigy 2 ZS) plus all the AWE32 / AWE64 work. New in the beta.134 AWE builds: **AWE Control
and AWEUTIL settings** (reverb and chorus type and level, bass and treble) in DOS and Windows 98, Creative's own
instruments and levels for General MIDI on the AWE32, MIDPLAY checked on the AWE32, a quick AWE32 page in SETTINGS,
no more static in Descent in a Windows 98 DOS box, and AWE32 music in a DOS box that no longer goes mute after a pause. New in beta.135-awe.2: **AWE32 reverb like a
real card** (stereo rooms with early reflections, checked against real AWE32 / AWE64 Gold recordings) and no more
random squeals in Descent. New in beta.135-awe.3: **cleaner sound effects** (low-rate effects filtered like a
real Sound Blaster), SB16 sound in every sample format, and less distortion on Intel AC'97 laptops like the D810.
See [[AWE32 and AWE64]].

**Which one do I want?** [NUKED-SBEMU](https://github.com/deon81997/NUKED-SBEMU) is the main line (SC-55, MT-32 and
General MIDI). [NUKED-SBEMU-AWE](https://github.com/deon81997/NUKED-SBEMU-AWE) is the same pack with an AWE32 /
AWE64 added. If no game in your collection has an "AWE32" music option, the main line is all you need.

## The five-minute version

```text
  1. Unzip, copy NUKEDSB to the hard disk, run SETUP there (in DOS).
  2. Put your own SC-55 ROM dumps in C:\SC55\ROMS (or use a SoundFont).
  3. Restart in MS-DOS mode, run C:\SC55\MENU (Automatic setup), then C:\SC55\SC55.BAT.
  4. In the game's setup: Sound Blaster Pro at 220 / IRQ 7 / DMA 1, General MIDI at 330.
  5. Windows 98 too? Run SETUP98.BAT and restart Windows.
```

The same, step by step and with the why: [[Quick Start]] for DOS, [[Windows 98]] for Windows.

## Find your way around

| | Page | What's on it |
|:---:|---|---|
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-crate.gif" width="32" alt="*"> | [[Quick Start]] | installing, the first boot, which launcher to use |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-win98.gif" width="32" alt="*"> | [[Windows 98]] | sound in DOS boxes, the "NUKED SB-EMU" MIDI device, the tray icon |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-speaker.gif" width="32" alt="*"> | [[Sound Cards]] | every PCI chip SBEMU can drive, and the Audigy's digital out |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-sc55.gif" width="32" alt="*"> | [[Synths]] | SC-55, MT-32, SoundFonts, USB MIDI, switching between them |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-tower.gif" width="32" alt="*"> | [[How It Works]] | what's inside: diagrams of every part and how they fit together |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-mt32.gif" width="32" alt="*"> | [[AWE32 and AWE64]] | the EMU8000: turning it on, the ROM, the switches, Windows 98 |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-gamepad.gif" width="32" alt="*"> | [[USB]] | pads, keyboard, mouse and USB sticks in plain DOS |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-disc.gif" width="32" alt="*"> | [[CD Images]] | the virtual CD drive and CD music |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-menu.gif" width="32" alt="*"> | [[MENU and Settings]] | the menu, the 3D menu and SETTINGS |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-note.gif" width="32" alt="*"> | [[MIDPLAY]] | the MIDI player |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-bug.gif" width="32" alt="*"> | [[Tools]] | SBDIAG, GAMETEST, JOYTEST, USBTEST, WCSET, BUGREP, P5TEST |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-scroll.gif" width="32" alt="*"> | [[Switch Reference]] | every SBEMU option in one table |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-book.gif" width="32" alt="*"> | [[Troubleshooting]] | fixes, sorted by what you're seeing |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-laptop.gif" width="32" alt="*"> | [[Tested Hardware]] | the real PCs every build is tried on |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-trophy.gif" width="32" alt="*"> | [[FAQ]] | quick answers |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-scroll.gif" width="32" alt="*"> | [[Changelog]] | every release, one line each |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-claude.gif" width="32" alt="*"> | [[Credits]] | who made what |

## Get it

The newest AWE zip (`NUKED-SB-EMU-1.0.0-beta.135-awe.3-usb.zip`) is on this repo's [Releases page](https://github.com/deon81997/NUKED-SBEMU-AWE/releases). The pack's
`README.TXT` is the full manual (section 6c covers the AWE32); this wiki is the friendly tour.

<div align="center"><img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/construction.gif" width="220" alt="Under construction"><br><sub>this wiki is always under construction... please come back soon :-)</sub></div>
