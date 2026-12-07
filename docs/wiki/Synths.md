<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/vox-sc55.gif" alt="*"> <b><big>~ Synths ~</big></b>

<i>Who plays your game's MIDI music?</i>

</div>


Most DOS games from the mid-90s can send their music as **General MIDI** to an MPU-401 at port 330. SBEMU emulates
that MPU-401 (`/P`) and hands the music to whichever synth you choose:

| Synth | Needs | CPU | Switch |
|---|---|---|---|
| **Roland SC-55** (Nuked-SC55) | your own ROM dumps in `C:\SC55\ROMS` | heavy (Pentium Pro / II and up) | the default (`/VMPU`, `/VSCSET`) |
| **SoundFont** (.sf2) | any General MIDI .sf2 | light | `/VSF:file.sf2` |
| **Roland MT-32 / CM-32L** (Munt) | your own MT-32 / CM-32L dumps | lighter than the SC-55 | `/VMT32:AUTO\|MT32\|CM32L` |
| **USB MIDI device** | a class-compliant USB MIDI cable or keyboard | none | `/MUSB:1` or `/MOUT:USB` |
| **AWE32 / AWE64** (EMU8000) | a 1 MB AWE ROM dump (or the game's own banks) | about 2-4% of a Pentium II 450 (with reverb and chorus) | `/AWE:620`, see [[AWE32 and AWE64]] |

Choose it in **SETTINGS > MIDI synth** (saved for every launcher), per game in **MENU > Games** (SBEMU options), or
just once with `SC55 /option`.

## SC-55

This is the real thing, more or less: Nuked-SC55 runs the module's own processor and sound chip from your ROM dumps,
so it sounds like the box on the shelf.

- The **SC-55** (mk1 v1.00 - v2.00), **SC-55mkII** (v1.01), **SC-55ST**, **SC-155 / SC-155mkII** and **CM-300** ROM
  sets all work. By default the best one your CPU can handle is used.
- ROMs are recognised **by what's inside**, so file names don't matter. The common sets are SC-55 v1.21 and the
  SC-55mkII (`/VSCSET:mk1-v1.21`, `/VSCSET:mk2-v1.01`; `auto` is the default, and `SBEMU /?` lists every valid name).
- `TEST.BAT` measures it on your PC; you want **1.5x real time**. Since beta.69 it's about 20% faster, with exactly
  the same sound sample for sample.
- The knobs: `/VSCGAIN` (0-1600, 100 = unchanged), `/VSCFX:0` (no reverb or chorus: drier and lighter),
  `/VSCVOICES:n` (a note limit of 4-24; it only saves about 5%), `/VSCLPF` (a low-pass filter before the rate
  conversion, on by default; costs about 4% in DOS), `/VSCAUTO` (drops effects when the CPU can't keep up, on),
  `/VSCAHEAD:ms` (render-ahead, 50) and `/VTIMER` (gives games back timer ticks they missed, on).
- Press **Ctrl+Alt+F12** in a game to see the module's real front panel in the corner (in text and 320x200 screens).

**A rough CPU guide** (Settings > Automatic setup gives you the real answer for your PC):

| SC-55 | Just about plays (~1.0x) | Comfortable (~1.5x) |
|---|---|---|
| **mk1** | Pentium III / Celeron ~1 GHz, Pentium M ~900 MHz, Athlon XP 1200+ | Pentium M ~1.2 GHz, Pentium 4 ~2.0 GHz, Athlon XP 1600+ |
| **mkII** (~1.6-1.9x heavier) | Pentium M ~1.5 GHz, Pentium 4 ~2.4 GHz | Pentium M ~2 GHz, Pentium 4 ~3 GHz, Athlon 64 and up |

Too slow? Use a SoundFont. Lowering the sample rate does **not** help the SC-55 (it does help SoundFonts).

## SoundFonts

A SoundFont is a bank of recorded instruments. It's far lighter than the SC-55 and needs no ROMs, and a good General
MIDI font sounds great in most games.

- In SETTINGS > MIDI synth > SoundFont, press Enter on "SoundFont file" to browse (it starts in `C:\SC55\SF2`). By
  hand: `SBEMU /VMPU /VSF:C:\SC55\SF2\NAME.SF2`.
- Plain **.sf2** files only (no .sf3), with an **8.3 path and no spaces**. It needs about twice the file size in RAM,
  plus 8 MB.
- `/VSFVOICES:n` sets the most notes at once, 8-128 (64). A small GM font (4-30 MB) with `/VSFVOICES:32` is the
  easiest on the CPU.
- Effects (SoundFont only): `/VSFREV`, `/VSFROOM`, `/VSFDAMP`, `/VSFCHO`, `/VSFCRATE`, `/VSFCDEPTH`, `/VSFSEND`; see the
  [[Switch Reference]].

## MT-32 / CM-32L

Older Sierra, LucasArts and Origin games (roughly 1987-1993) were written for the MT-32, and they sound wrong on a
General MIDI synth. Put the MT-32 (or CM-32L / LAPC-I) dumps next to the SC-55 ones in `C:\SC55\ROMS`. Then choose
SETTINGS > MIDI synth > "MT-32 emulation" or "CM-32L emulation", or use `/VMT32:MT32` for just one game. In the game,
pick **Roland MT-32** (or LAPC-I / CM-32L) at port 330.

It runs on **Munt libmt32emu 2.8.6** (since beta.134-awe.1, in DOS and the Windows 98 part), which works out pitch, volume and filter only when they change: on a Pentium II 450 a busy song needs 44% of real time instead of 49%, with the same sound.

`AUTO` uses the MT-32 if its ROMs are there, and the CM-32L if not. `/VSCGAIN` and `/VMIDIVOL` set its volume too. Its
20-character LCD shows up in MIDPLAY and in the Ctrl+Alt+F12 overlay.

The MT-32 / CM-32L mode uses the same files as 86Box's ROM set, [86box/roms](https://github.com/86box/roms) (folders
`sound/mt32`, `sound/mt32_new`, `sound/cm32l`, `sound/cm32ln`). Copy one folder's control and PCM pair into
`C:\SC55\ROMS`; `MT32_CONTROL.ROM`, `MT32_PCM.ROM` and `CM32L_*.ROM` are found by content as they are. `mt32` and
`mt32_new` use the same file names, so rename one to keep both. The SC-55 ROMs are **not** in that set.

## USB MIDI: your real synth

Got a real Sound Canvas or another MIDI module? Plug it into a class-compliant USB MIDI interface or keyboard (M-Audio
Uno, Roland UM-ONE...) and the game's music plays on the real thing.

- Choose SETTINGS > MIDI synth > "USB MIDI device", or `/MUSB:1`. It needs `/JOY:1` (USB on, which is the default).
  Any USB port works, hubs are fine, and you can plug it in while SBEMU runs.
- The MIDI goes out no faster than the 31250-baud cable can carry it, with the MPU-401's busy bit set while the queue
  is nearly full. Intelligent-mode games get their commands answered.
- The old non-class-compliant MidiSport / MidiSport Uno (0763:1010...) isn't supported; the USB Uno 0763:0150 is.
- To check it: MENU > Tests > "USB MIDI test", `USBTEST` (plays middle C) or `SBDIAG USB`.
- For a bug report: `SC55 /MIDICAP:1`, play for a minute, quit, then `SBDIAG MIDICAP C:\SC55\CAP1.BIN`.

## Switching outputs without a restart

Since beta.123 the emulated synth stays loaded even when USB is chosen, and up to **two** USB MIDI devices can be
plugged in. You can move the music between them at any time:

| How | |
|---|---|
| `SBEMU /MOUT:SYNTH` / `USB` / `USB1` / `USB2` / `NEXT` | on a loaded SBEMU it switches straight away |
| **Ctrl+Alt+F11** in a game | the next output: synth > USB 1 > USB 2, with a note in the corner and 1-3 beeps |
| MENU > Sound > "MIDI to: ..." | the one in use says "now" |
| SETTINGS > MIDI synth, then SC55 again | switches the loaded SBEMU instead of asking you to restart |

The new output first gets the song's last GM/GS reset and SysEx, then each channel's bank, instrument, controllers and
pitch bend, so the song carries on with the right instruments. The emulated synth uses no CPU while USB has the
music. The AWE32 always stays on its own ports and keeps playing; /MOUT only moves the MPU-401.

## Volumes

`/VOL` is the master (80), `/VSBVOL` the digital effects, `/VOPLVOL` the FM, `/VMIDIVOL` the General MIDI music
(0-400, on top of `/VSCGAIN`) and `/VCDA` the CD music.
