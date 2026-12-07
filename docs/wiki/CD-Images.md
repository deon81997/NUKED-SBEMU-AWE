<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/vox-part-cdrom.gif" alt="*"> <b><big>~ CD Images ~</big></b>

<i>A virtual CD drive that behaves like a real disc</i>

</div>


Lots of 90s games want their CD in the drive, and many play their soundtrack straight off the disc as CD audio. The
pack's virtual CD drive lets you keep those discs as image files instead, music included.

Run `CDINST` first ([[Quick Start]]). Then put **.ISO / .CUE / .MDM** files with **8.3 names** in `C:\CDIMAGES` (one
folder per game works too). The virtual drive is always **M:**.

## The CD images screen

Start it with `C:\CDSET\GUI.BAT` (`CDGUI.EXE`), `C:\MOUNT.BAT`, or MENU > CD-ROM > CD images. It lists every .CUE,
.ISO, .MDM and loose .BIN with its size and label. A panel shows the tracks (blue = data, yellow = CD music), the
INSTALL / SETUP program on the disc, and anything that needs fixing.

| Key | | Key | |
|---|---|---|---|
| Enter | mount (or open a folder) | I | mount and run the disc's INSTALL/SETUP |
| C | files on the disc | U | eject |
| F | fix the CUE (long BIN name) | S | sort |
| D | next drive | G / F2 | home folder / set the home folder |
| Backspace | folder above | F1 | all the keys |

The marks: a note = CD music, `!` = needs attention, `I` = has an installer, `M:` = in the drive right now.

A CUE made on Windows often names its BIN with a long name that DOS can't see. **F** writes a fixed copy (for
example `DUKE3D_.CUE`) and never changes the original. A CUE with **several BIN files** can't be mounted: join them
into one first (with binmerge, for example).

## From the prompt

```text
  C:\CDSET\CDIMG               list the images
  C:\CDSET\CDIMG NAME.ISO      mount it (CDIMG NAME tries .ISO, .CUE, .MDM)
  C:\CDSET\CDIMG /U            unmount
  C:\CDSET\CDPLAY M: 2         play track 2      CDPLAY M: STOP   stop
  C:\CDSET\CDDIAG              the five loading steps, one by one
```

An **.MDM** file is a list of discs, for multi-disc games (see `UCDD-DOC.TXT`). Swap discs while the game runs with
**Ctrl+Alt+PgDn** (next) and **Ctrl+Alt+PgUp** (previous); drive M: shows the new disc straight away (since
beta.117).

## Like a real disc

Since beta.82 the virtual drive does its best to be indistinguishable from the real thing:

- **M: is the first CD drive**, so games that ask DOS for "the first CD drive" find the image rather than an empty
  real drive. Your real drive keeps D:.
- The drive plays CD music itself: play, pause, resume, the time and track display, and "busy until the track ends".
- Changing discs tells games the disc was changed. It uses no CPU while nothing is reading from it.
- An empty M: answers "not ready" instead of freezing the PC (since beta.92).
- Files aren't marked read-only, so installers don't stop with "Access denied".

Games that try every letter from A: to Z: will still find a real drive D: first. For those, restart without the real
drive's driver.

## CD music through your sound card

The CD driver (uCDD) tells SBEMU what to play. SBEMU reads the audio from the BIN file, converts it from 44.1 kHz to
your card's rate and mixes it in with the SC-55 and the game. No memory manager needed.

- **It's on by itself since beta.115**: SC55 and SC55JEM load the CD driver before SBEMU when CDINST was run, with CD
  music at 100% (`/VCDA`, or SETTINGS > CD audio volume; Off turns it off). `HYBRID.BAT` is the older way.
- CD music only plays from **.CUE images with one BIN** (PREGAP lines are fine), mounted with CDIMG or the CD images
  screen.
- To test it: `CDIMG TEST.CUE`, then `CDPLAY M: 2` (track 3 is left only, track 4 right only, track 1 is data).
- A 1.5-second buffer keeps a track playing while DOS is busy. If the PC hangs when a track starts, set CD audio volume
  to Off.

## Your real CD-ROM drive

Drivers for real drives are in `C:\SC55\CDDRV` and `C:\GSCDROM`: XCDROM (IDE/ATAPI; `/UX` turns UltraDMA off, and
`/SM`, `/PM`, `/PS` or `/SS` picks the unit if it finds no drive), VIDE-CDD (PIO) and GSCDROM (LG). `C:\SC55\CDROM.BAT`
finds whichever driver is loaded and gives the drive a letter.

The safest setup is a private MS-DOS-mode shortcut (`C:\SC55\DOSMODE\CDROM-D810.TXT`). Or, for every boot, run
`BOOTCFG.BAT X|V|L`: it backs up your boot files first, and `C:\RESET.BAT` puts them back exactly.

A real drive and M: together need `LASTDRIVE=M` or higher; CDON.BAT sorts out MSCDEX and SHSUCDX for you.
