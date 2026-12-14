<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-tower.gif" alt="*"> <b><big>~ How It Works ~</big></b>

<i>What's inside the box, and how the pieces fit together</i>

</div>


Curious what actually happens between your game and your speakers? This page opens the case. It's not needed for
playing games (the [[Quick Start]] is), but it helps a lot when you pick sound settings in a game's setup, read a
log, or just want to know why the SC-55 needs a faster CPU than the Sound Blaster.

## The big picture

<div align="center"><a href="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU-AWE/main/docs/diagrams/how-overview.svg"><img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU-AWE/main/docs/diagrams/how-overview.svg" width="760" alt="The two projects: upstream projects feed NUKED SB-EMU; the AWE32 edition is the whole pack plus an EMU8000"></a></div>

- **NUKED SB-EMU** takes crazii's [SBEMU](https://github.com/crazii/SBEMU) (a pretend Sound Blaster 16 + OPL3 for
  PCI sound chips in plain DOS) and puts real synths behind its MPU-401: the Roland SC-55 (Nuked-SC55, running the
  module's own firmware from your ROMs), the MT-32 (Munt) or a SoundFont. Then come the extras: a CD drive, USB, the
  Windows 98 side and the menus.
- **The AWE32 edition** ([NUKED-SBEMU-AWE](https://github.com/deon81997/NUKED-SBEMU-AWE)) is the whole main line
  plus an emulated **EMU8000**, the wavetable chip of the Sound Blaster AWE32 / AWE64. Everything on the main line's pages works here too.
- **Fixes go both ways.** A bug found on one line is fixed on the other too (for example the Descent static in a
  Windows 98 DOS box was fixed in beta.134-awe.2 and ported as beta.134-w98.1).

## What happens when you type SC55

<div align="center"><a href="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU-AWE/main/docs/diagrams/how-boot.svg"><img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU-AWE/main/docs/diagrams/how-boot.svg" width="760" alt="SC55.BAT loads HDPMI32i, then SBEMU.EXE with your SBOPTS.TXT; SBEMU finds the ROMs, boots the firmware, stays resident; then you start the game"></a></div>

- **Nothing starts by itself.** SETUP only copies files; you start the emulation with `SC55.BAT` (or from MENU, or a
  game profile). SBEMU then stays in memory (a TSR) until you restart the PC.
- **HDPMI32i comes first** because SBEMU catches the game's sound-port writes from protected mode. That's why
  `SC55.BAT` covers protected-mode games (DOS4GW, DOS32A, DJGPP...). Real-mode games need a memory manager that can
  trap ports too: `SC55JEM.BAT` (JEMMEX + QPIEMU) or QEMM.
- **Your settings are one file.** SETTINGS writes `C:\SC55\SBOPTS.TXT`; every launcher passes it to SBEMU as
  `@SBOPTS.TXT`. Typing `SC55 /option` adds an option just for this run.
- **ROMs are found by what's inside them,** never by file name. That goes for the SC-55, MT-32 / CM-32L and AWE32
  ROMs.

## From the game to your speakers

<div align="center"><a href="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU-AWE/main/docs/diagrams/how-dos-path.svg"><img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU-AWE/main/docs/diagrams/how-dos-path.svg" width="760" alt="Game port writes are trapped, land on SBEMU's virtual DSP, OPL3, MPU-401 and EMU8000, go through the synth engines, the mixer and the mpxplay PCI driver"></a></div>

A DOS game thinks it's talking to a real sound card on the ISA bus. SBEMU answers on the same ports, turns what the
game writes into sound, mixes it all and sends it to the PCI chip that's really in your PC. So the **game's own
setup** decides which part of SBEMU plays what:

| In the game's setup, pick... | Played by | Notes |
|---|---|---|
| Sound Blaster / SB Pro / SB16 (digital sound) | the SB DSP + DMA | port 220, IRQ 7, DMA 1, 16-bit DMA 5; `BLASTER` is set for you |
| AdLib / Sound Blaster FM music | OPL3 FM (Nuked-OPL3 or DOSBox's core) | port 388 |
| General MIDI, Roland Sound Canvas, SC-55 | MPU-401 -> the SC-55 (or your SoundFont) | port 330; the best "music" choice in most mid-90s games |
| Roland MT-32 / LAPC-I | MPU-401 -> Munt | start with `/VMT32:AUTO` (or pick it in SETTINGS) |
| AWE32 / AWE64 music | the EMU8000 at port 620 | see [[AWE32 and AWE64]]; Sound Blaster 16 for the effects |

**Why the SC-55 needs a fast CPU:** Nuked-SC55 doesn't play samples like a SoundFont does. It runs the SC-55's own
processor and sound chip, cycle by cycle, at their native 64 kHz (66 kHz on the mkII). That's why it sounds like the
real box, and why it needs a Pentium Pro / Pentium II or newer. To keep games smooth, SBEMU renders the music a bit
ahead of time (50 ms by default, `/VSCAHEAD`), and a low-pass filter keeps it clean at any output rate.
`TEST.BAT` measures your CPU; see [[Synths]] for the lighter options.

## How the outside projects are built in

<div align="center"><a href="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU-AWE/main/docs/diagrams/how-linking.svg"><img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU-AWE/main/docs/diagrams/how-linking.svg" width="760" alt="Each upstream project is vendored, joined by a small glue file to a front end inside SBEMU.EXE"></a></div>

Every outside project is kept in the source tree as a copy of its upstream code. A small glue file joins it to
the part of SBEMU that the game talks to, and everything is compiled into one `SBEMU.EXE` (DJGPP, link-time
optimised):

| Project | Where in the source | Joined by | Talks to the game through |
|---|---|---|---|
| [Nuked-SC55](https://github.com/nukeykt/Nuked-SC55) ([J.C. Moyer's backend fork](https://github.com/jcmoyer/Nuked-SC55)) | `sc55-pack/upstream/Nuked-SC55` | `sc55/sc55synth.cpp` (C API, ROM finder) + `sc55/shim` (what DJGPP lacks) | `sbemu/vmpu_sc55.c` (MPU-401) |
| [Munt](https://github.com/munt/munt) 2.8.6 | `sc55-pack/third_party/mt32emu` | `third_party/mt32emu_exp2f.h` (DJGPP has no `exp2f`) | `sbemu/vmpu_mt32.cpp` (MPU-401) |
| [Nuked-OPL3-fast](https://github.com/tgies/Nuked-OPL3-fast) | `sc55-pack/third_party/nuked-opl3-fast` | `sbemu/opl3emu.cpp` (or DOSBox's `dbopl`) | the OPL3 ports |
| [TinySoundFont](https://github.com/schellingb/TinySoundFont) | `sbemu/tsf.h` (one header) | called directly | `sbemu/vmpu.c` (`/VSF`) |
| MPXPlay drivers (Attila Padar) | `sc55-pack/mpxplay/au_cards` | SBEMU's own card layer | your PCI sound chip |
| EMU8000 (our own, checked against 86Box's) | `sc55-pack/awe/synth` (`emu8k.c`) | `awemidi.c` (banks, `/AWEMPU`) | `sbemu/vawe.c` (port 620) |

Want to build it yourself or send a fix? The source is all in the repo; `sc55-pack/README.md` has the build steps.

## The Windows 98 side

<div align="center"><a href="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU-AWE/main/docs/diagrams/how-win98.svg"><img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU-AWE/main/docs/diagrams/how-win98.svg" width="760" alt="SC55W.VXD traps ports in DOS boxes, SC55MIDI.DRV feeds Windows MIDI to it, SC55W.EXE plays both with the same synths"></a></div>

Windows 98 doesn't let a DOS program own the sound chip, so the work is split. **SC55W.VXD** (a driver that runs
inside Windows itself) catches what DOS-box games write to the sound ports. **SC55MIDI.DRV** is the "NUKED SB-EMU"
MIDI device that Windows programs see. Both hand their data to **SC55W.EXE** through shared memory, and SC55W.EXE
plays it with the very same SC-55, MT-32, SoundFont and OPL3 engines the DOS version uses. That's why SC55W.EXE has
to be running (it can start with Windows) before the MIDI device makes a sound. More on the [[Windows 98]] page.

## Words you'll meet

| Word | What it means here |
|---|---|
| **Port, IRQ, DMA** | the three addresses a DOS game uses to find a Sound Blaster: 220, 7 and 1 by default |
| **DSP** | the Sound Blaster part that plays digital sound (speech, effects) |
| **OPL3** | the Yamaha FM chip on Sound Blaster cards (AdLib music) |
| **MPU-401** | the MIDI port at 330 where games send General MIDI / MT-32 music |
| **ROM dump** | a copy of a real module's chips (SC-55, MT-32, AWE32); not included, bring your own |
| **Port trapping** | catching a game's reads and writes to a port so SBEMU can answer instead of hardware |
| **DOS extender / DPMI host** | HDPMI32i: runs protected-mode programs, and traps ports for SBEMU |
| **TSR** | a program that stays in memory after it starts (SBEMU does) |
| **VxD** | a Windows 98 driver that runs inside Windows itself (SC55W.VXD) |
| **Render-ahead** | synth music made a little early, so a busy game doesn't make it stutter |
| **EMU8000** | the AWE32 / AWE64's wavetable chip, at port 620 |

## Where things live

| Folder / file | What's in it |
|---|---|
| `C:\SC55` | SBEMU.EXE, MENU, SETTINGS, the tools and the launchers (`SC55.BAT`, `SC55JEM.BAT`...) |
| `C:\SC55\ROMS` | your ROM dumps (any names) |
| `C:\SC55\SF2` | your SoundFonts |
| `C:\SC55\SBOPTS.TXT` | your saved settings, one line of SBEMU options |
| `C:\HDPMI` | HDPMI32I.EXE |
| `C:\SC55\CDDRV`, `C:\CDSET`, `C:\CDIMAGES` | CD-ROM drivers, the virtual CD drive and your disc images (see [[CD Images]]) |

The pack's `README.TXT` is the full manual for all of it.
