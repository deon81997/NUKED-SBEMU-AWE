<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-claude.gif" alt="*"> <b><big>~ Credits ~</big></b>

<i>Built with Claude, standing on the shoulders of giants</i>

</div>

<div align="center"><img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/vox-claude.gif" width="120" alt="Claude"> <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/port220-small.gif" width="96" alt="Port 220"></div>

**Credit where it's due.** NUKED SB-EMU stands on the shoulders of giants: **crazii**'s
[SBEMU](https://github.com/crazii/SBEMU), **nukeykt**'s [Nuked-SC55](https://github.com/nukeykt/Nuked-SC55) and
Nuked-OPL3 (with **J.C. Moyer**'s backend fork and **Tony Gies**'s fast OPL3), the **Munt** team, **Attila Padar**'s
MPXPlay drivers, **Japheth**'s HX and Jemm, **vorvek**'s uCDD and everyone below.
Everything new on top of them was written by **Claude**, Anthropic's AI: the code, the bug hunting, the emulated
test PCs, the docs and Port 220. My part was the ideas, the direction and the testing on my own PCs.

## Built into SBEMU.EXE

| Part | Authors | Licence |
|---|---|---|
| [SBEMU](https://github.com/crazii/SBEMU) | **crazii** and SBEMU's contributors | GPL-2.0+ |
| Sound-chip drivers from [MPXPlay](https://mpxplay.sourceforge.net/) | **Attila Padar** (PDSoft) | open source, used with the author's permission |
| More drivers ported from Linux ALSA | **[jiyunomegami](https://github.com/jiyunomegami)**, after the Linux ALSA authors | GPL |
| [Nuked-SC55](https://github.com/nukeykt/Nuked-SC55) | **nukeykt (Nuke.YKT)** | GPL-2.0+ |
| Nuked-SC55 [backend fork](https://github.com/jcmoyer/Nuked-SC55) | **J.C. Moyer (jcmoyer)**: library backend, fast H8/532 VM, ROM detection by hash | GPL-2.0+ |
| Nuked-SC55 research and help | John McMaster, org / ogamespec, Wohlstand, mattw, HardWareMan, giulioz, Cloudschatze, NikitaLita, Karmeck, Falcosoft, Michael Mouton | - |
| [Munt](https://github.com/munt/munt) libmt32emu | **Dean Beeler, Jerome Fisher, Sergey V. Mikayev** and the Munt team | LGPL-2.1+ |
| [Nuked-OPL3](https://github.com/nukeykt/Nuked-OPL3) / [Nuked-OPL3-fast](https://github.com/tgies/Nuked-OPL3-fast) | **nukeykt**; fast fork by **Tony Gies (tgies)** | LGPL-2.1+ |
| DOSBox OPL (DBOPL) and PC speaker | **The DOSBox Team**; PC speaker port by [andersrodrig](https://github.com/andersrodrig) | GPL-2.0+ |
| [TinySoundFont](https://github.com/schellingb/TinySoundFont) | **Bernhard Schelling**, after SFZero by Steve Folta | MIT |
| SoundFont MPU-401 in SBEMU | **[Cacodemon345](https://github.com/Cacodemon345/VSBHDASF)** (VSBHDASF) | - |
| USB host for pads, keyboard and mouse | written for this pack; UHCI / OHCI after [USBDDOS](https://github.com/crazii/USBDDOS) (**crazii**), xHCI bring-up after [xhci98](https://github.com/yeokm1/xhci98) (**Yeo Kheng Meng**), pad layout after Linux `xpad.c` | GPL-2.0 |
| EMU8000 (AWE32) engine | written for this pack by **Claude**; register map and behaviour after [86Box](https://github.com/86Box/86Box)'s EMU8000 emulation (**the 86Box team**); reverb rooms after 86Box's measured fit of a real AWE32 ("AWE32Emu"). The AWE ROM you bring: [86Box/roms](https://github.com/86box/roms) | GPL-2.0+ |
| Terminus font | **Dimitar Zhekov** | OFL-1.1 |

## Shipped in the zip

| Program | Authors | Licence |
|---|---|---|
| HDPMI32i, HDPMI16I | **Japheth (Andreas Grech)** ([HX](https://github.com/Baron-von-Riedesel/HX)); port-trap API and IOPL0 build by **crazii** | free |
| JEMMEX, JEMM386, JLOAD, QPIEMU | **Japheth** ([Jemm](https://github.com/Baron-von-Riedesel/Jemm)) | see JEMMLIC.TXT |
| Write-combining MTRR rules (reference only) | **LordOfMice** ([MSR/MTRR tools](https://github.com/LordOfMice/Tools)) | - |
| uCDD 0.9.5-a4 | **[vorvek](https://github.com/vorvek/uCDD)**, with this pack's CD-audio part and SBEMU link | GPL-3.0 |
| SHSUCDX 3.10 | **Jason Hood** ([shsucd](https://github.com/adoxa/shsucd)), from v1.4b by **John McCoy**; new `/P` option | zlib-style |
| XCDROM | **Jack R. Ellis** | GPL |
| [CuteMouse](https://cutemouse.sourceforge.net/) 2.1b4 | **Nagy Daniel**, **Arkady V. Belousov**, **Eric Auer** and contributors | GPL-2.0 |

## The characters

| Who | Authors | Licence |
|---|---|---|
| Marine, serpentipede, hatchling, zombie, trilobite, worm, soul sphere, potion, keycard | **Contributors to the [Freedoom](https://freedoom.github.io/) project** | BSD-3-Clause |
| Tux the penguin | **Larry Ewing**, made with The GIMP | free to use with credit |
| Port 220, Flopsy, the Canvas Kid, buttons, signs and icons | drawn by Claude with `make90s.py` and `sprites90s.py` | GPL-2.0+ |

Built with [DJGPP](https://www.delorie.com/djgpp/), [MinGW-w64](https://www.mingw-w64.org/), [Open Watcom 2](https://github.com/open-watcom/open-watcom-v2) and [JWasm](https://github.com/Baron-von-Riedesel/JWasm); tested in [QEMU](https://www.qemu.org/) and [86Box](https://86box.net/). The whole thing is **GPL-2.0-or-later**.

<sub>Roland, SC-55, MT-32 and CM-32L are trademarks of Roland Corporation. Sound Blaster, AWE32 and AWE64 are trademarks of Creative Technology. Xbox is a trademark of Microsoft. NUKED SB-EMU is not affiliated with any of them.</sub>
