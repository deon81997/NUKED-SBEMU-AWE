<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-mt32.gif" alt="*"> <b><big>~ AWE32 and AWE64 ~</big></b>

<i>The big long card with the EMU8000, inside your PC</i>

</div>


In the mid-90s the Sound Blaster AWE32 was the card to have if you wanted wavetable music without buying a separate
MIDI module. Plenty of games have an **"AWE32" music option** that talks to its EMU8000 chip directly: Duke Nukem 3D,
Rise of the Triad, Doom and Heretic with an AWE driver, and many more from 1994 to 1997.

With `/AWE`, SBEMU becomes a **Sound Blaster 16 with an EMU8000 at port 620h**, just like a real AWE32 or AWE64, on
any PCI chip from [[Sound Cards]].

## Turning it on

1. Copy a dump of the AWE32's **1 MB sound ROM** into `C:\SC55\ROMS` (or `C:\SC55\AWE`). It's found by content, so the
   name doesn't matter. It isn't included, just like the SC-55 ROMs. Without it the ROM instruments are silent, but
   games that load their own samples (SBK banks) still play.
2. Go to **SETTINGS > MIDI synth** and choose **"AWE32 / AWE64 wavetable (EMU8000)"**. The line under it, **"MPU-401
   also plays"**, decides what plays General MIDI at port 330: the SC-55 (the default), a SoundFont, the MT-32,
   CM-32L, a USB MIDI device, or nothing (AWE32 only).
   Press **Enter** on the AWE32 line to open **AWE32 options** (also in MENU > Settings > AWE32 options, or
   `SETTINGS /PAGE:AWE`, since beta.130-awe.8). There you can set the port, the sample RAM (512 KB for an AWE32, 4 MB
   for an AWE64 Gold, up to 28 MB), the AWE ROM ("auto" shows the file it found; you can also pick a file or folder),
   reverb and chorus (type, level, and bass / treble like Creative's AWE Control, since beta.134-awe.4), and "MPU-401
   also plays". A red line warns you if the ROM is missing or the sample RAM is more
   than the free memory. Save. (Since beta.134-awe.5 the page opens and moves quickly, in 3D too: it looks for the ROM
   once, not on every key.)
   For just one game: MENU > Games > SBEMU options `/AWE:620`.
3. In the game's setup, choose **AWE32** (and Sound Blaster 16 for the sound effects), EMU port **620**. The BLASTER
   line gets `E620`, and the Sound Blaster type becomes 16.

## Getting the AWE ROM

The 1 MB EMU8000 sample ROM is in **86Box's ROM set**: [86Box/roms](https://github.com/86box/roms), file
`sound/creative/awe32.raw`. Copy it into `C:\SC55\ROMS` (or into `FILES\ROMS` before running SETUP) **as it is**.
SBEMU takes any 1 MB (or 1 MB + 2 bytes) file with the EMU8000 ROM's signature inside, whatever it's called, and
handles that file's AWE-DUMP layout by itself. `AWE32.RAW` is already a valid DOS 8.3 name, so there's nothing to
rename.

SBEMU's start line tells you which file it took (`AWE32 EMU8000 emulation at address 620, 512 KB RAM, ROM:
ROMS\awe32.raw`), or says "not found".

## The AWE switches

| Option | Values | Default | What it does |
|---|---|---|---|
| `/AWE:port` | 620, 640, 660, 680; 0 = off | 0 | the EMU8000 at this port; the SB type becomes 16, and E620 (or similar) goes into BLASTER |
| `/AWERAM:kb` | 0-28672 | 512 | sample RAM: an AWE32 has 512, an AWE64 Gold 4096 |
| `/AWEROM:path` | a 1 MB ROM dump, or a folder | ROMS, then AWE | where the EMU8000 ROM is; a folder is searched by content |
| `/AWEMPU:1\|GM\|GS\|MT32\|0` | 1 / GM / GS / MT32 / 0 | 1 | 1 = the MPU-401 keeps its own synth (SC-55, SoundFont, MT-32, USB MIDI), like an AWE32 with a Sound Canvas on its MIDI port. GM/GS/MT32 = the MPU-401 plays on the EMU8000 (like AWEUTIL /EM). 0 = AWE only, the MPU-401 stays silent |
| `/AWEFX:1\|0` | 1 / 0 | 1 | the EMU8000's reverb and chorus (since awe.4); 0 = dry, and a little less CPU |
| `/AWEREV:0-7` | 0-7 | 4 (Hall 2) | the reverb type the chip starts with: Room 1, Room 2, Room 3, Hall 1, Hall 2, Plate, Delay, Panning Delay (since beta.134-awe.4) |
| `/AWECHO:0-7` | 0-7 | 2 (Chorus 3) | the chorus type: Chorus 1-4, Feedback Chorus, Flanger, Short Delay, Short Delay (FB) |
| `/AWER:n` | 0-100 | 100 | reverb level, like AWEUTIL `/R:nnn`; 0 = none |
| `/AWEC:n` | 0-100 | 100 | chorus level, like AWEUTIL `/C:nnn` |
| `/AWEBASS:n` / `/AWETREB:n` | -12 to +12 dB | 0 | bass and treble, like AWE Control; 0 = flat and costs no CPU |

`/AWEFX` and the AWE Control switches (`/AWEREV` `/AWECHO` `/AWER` `/AWEC` `/AWEBASS` `/AWETREB`) change at once when
you run SBEMU again while it's loaded, like running AWEUTIL again. Everything else (port, sample RAM, ROM, `/AWEMPU`)
takes effect the next time SBEMU loads, so restart after changing those.

## AWE Control and AWEUTIL, the NUKED way

On a real card you set the effects with Creative's **AWE Control** (Windows: Effect tab, Bass / Treble) and
**AWEUTIL** `/R:nnn /C:nnn` (DOS). Since **beta.134-awe.4** the same knobs are in SETTINGS > AWE32 options > "Effects
and tone" (DOS) and tray icon > Settings > AWE32 (Windows 98), with the switches above in both:

- **Reverb type** (Room 1 ... Panning Delay) and **chorus type** (Chorus 1 ... Short Delay). These are what the chip
  starts with, like `AWEUTIL /S`: a game whose own driver programs the effects, or a GS song (SysEx), still changes
  them, as on the card.
- **Reverb and chorus level** 0-100. They scale what you hear of the reverb and chorus; the music's own amounts (CC91 /
  CC93, a game's sends) stay.
- **Bass and treble** -12 to +12 dB.

Not here: QSound (Creative's own code, not documented), AWEUTIL's Ctrl/Alt +/- hot keys (they would take keys from
games; run SBEMU again instead), WaveFx (.WAV as an instrument) and the virtual keyboard page.

## AWE32 and Sound Canvas together

With `/AWEMPU:1` (the default) you get both at once: AWE32 games use the EMU8000 at 620h, while General MIDI games,
MIDPLAY and MENU's tests use the SC-55 (or whatever "MPU-401 also plays" says) at 330h.

`/AWEMPU:0` is the old AWE-only setup. The MPU-401 plays nothing, MENU shows **"AWE32 (no MPU)"**, and MIDPLAY tells
you so instead of playing in silence.

**General MIDI on the AWE32 itself** (since beta.130-awe.6): `/AWEMPU:GM` (or `GS`, `MT32`; in SETTINGS, "MPU-401
also plays" > "AWE32 itself") plays everything sent to the MPU-401 on the EMU8000, like `AWEUTIL /EM:GM` on a real
AWE32. It uses Creative's `SYNTHGM.SBK` / `SYNTHGS.SBK` / `SYNTHMT.SBK` from your drivers in `C:\SC55\ROMS` (found by
content, and since beta.134-awe.3 also in `C:\SC55` itself when `ROMS` only has the Special Effects bank of the same name);
without them, NUKED's own GM map over the AWE ROM plays instead. Creative's `AWEUTIL /EM` itself doesn't
work under SBEMU, because it needs the real card's NMI, so use `/AWEMPU` instead. A game's own AWE32 driver always wins:
the MPU-401 music stops while the game uses the chip, and comes back with the next MIDI notes once the game has left
the AWE32 alone for 3 seconds.

Since **beta.134-awe.3** every note plays the same sample, filter and effect sends as Creative's own driver: we put
our player next to Creative's, register by register, with Duke 3D's AWE32 library playing all 128 programs, 61 drum keys
and the controllers. The reverb send now matches Creative's (28 + CC91; ours was about 2-3 dB too dry), slow sounds
(French horn, pads) no longer get an extra dark filter, and a slot with two zones plays one layer (Bird Tweet had a
second, low sound). NUKED's own GM map (no SBK) plays each sound as loud as Creative's GM bank. Running SBEMU again with
`/AWEMPU:GM` no longer leaves the MPU-401 silent (beta.134-awe.4).

**MIDPLAY** plays on the AWE32 too (checked in beta.134-awe.6 in pure DOS on 86Box and QEMU with Creative's
SYNTHGM/GS/MT.SBK: start, file explorer, skipping songs, 3D view, SBEMU run again up to 10 times). It says "Synth: the
AWE32 itself" when it starts, tells you when a game still holds the AWE32 chip, and on a failure prints SBEMU's own
status line for the bug report. beta.134-awe.3 and older could hang after a second SC55.BAT.

The MIDI output switch (MENU "MIDI to", `/MOUT`, Ctrl+Alt+F11) only moves the MPU-401 at 330h; the AWE32 stays on its
own ports and keeps playing. Both follow the game's SB16 mixer (MIDI and master) and `/VMIDIVOL`.

**Volume like a real AWE32** (since beta.134-awe.1): the AWE32 music goes through the SB16 mixer with the real card's
2 dB steps. With Duke 3D's default Music volume (200) the music is about 10 dB quieter than in older builds, as on the
real card. Turn Music volume up in the game if you liked it louder. On a PC without an FPU the AWE32 is off, along with
the other synths.

## In Windows 98 DOS boxes

Since **beta.130-awe.3** the AWE32 works in Windows 98 too. DOS games in a DOS box, windowed or full screen, get the
EMU8000 at 620h, played by the **same engine** as DOS SBEMU and mixed into the DOS box's sound.

1. Put the AWE ROM (`awe32.raw`) into `C:\SC55\ROMS`, as for DOS.
2. Tray icon > **Settings > AWE32**: tick it, pick the port (620/640/660/680) and the sample RAM (512 KB = AWE32,
   up to 28 MB), and Save. Or run `C:\SC55\WIN98\SC55W.EXE /AWE:620` (also `/AWERAM:kb`, `/AWEMPU:0|1`,
   `/AWEROM:path`: the same switches and the same SBOPTS.TXT as DOS).
3. The Sound Blaster becomes type 16, and the BLASTER line in AUTOEXEC.BAT gets `E620` (DOS boxes see it after a
   restart). The MPU-401 keeps the SC-55 unless you set `/AWEMPU:0`.

How it works: `SC55W.VXD` traps the 12 EMU8000 ports and answers every read **straight away** from its own copy of
the registers. It holds the sample RAM (uploads go straight into it: 512 KB in about 0.3 s on a Pentium II 450) and
counts the chip's sample clock itself. The writes go on to SC55W.EXE, which plays them in time, like the Sound Blaster
and FM. (We also tried pausing the DOS box until SC55W.EXE answered each read. That was 4-32 times slower, so it isn't
used.) Settings > AWE32 shows the ROM it found and the port counters, and SC55W.LOG gets an "AWE32:" line every 10 s
while it plays.

Fixed along the way: no more blue screen (exception 0E in SC55W.VXD) at Descent's menu (beta.131-awe.8), and no more
loud static after about half a minute of Descent with AWE32 music and Sound Blaster effects (beta.134-awe.2: the VxD
reloaded the DMA buffer start one byte too late).

## The AWE32 MIDI Synth in Windows 98

Since **beta.130-awe.5**, Windows programs get a second MIDI device next to "NUKED SB-EMU": the **"AWE32 MIDI
Synth"**, played by the EMU8000 just like Creative's own AWE32 Windows driver. Media Player, MIDI sequencers and Windows
games can pick it like any other MIDI device (Control Panel > Multimedia > MIDI, or the program's own MIDI setting).

- **Creative's banks:** `SYNTHGM.SBK`, `SYNTHGS.SBK` and `SYNTHMT.SBK` from your AWE32 / AWE64 drivers. Put them (or
  the whole unpacked driver folder) **anywhere under `C:\SC55`**: they're found by what's inside, whatever they're
  called, and copied to `ROMS`. Settings > AWE32 > **Search for SBK files** looks again.
- **Bank GM / GS / MT-32**, like `AWEUTIL /EM:GM|GS|MT32`, plus **Reverb** (Room 1-3, Hall 1-2, Plate, Delay,
  Panning Delay) and **Chorus** (Chorus 1-4, Feedback, Flanger, Short Delay, Short Delay FB), like Creative's AWE
  Control: tray icon > Settings > AWE32. Saved in `SC55W.INI [AWE32 MIDI]`.
- **No SBK files?** NUKED's own GM map over the AWE ROM plays instead. It's an approximation, and Settings tells you so.
- **Reverb and chorus level, bass and treble** too (beta.134-awe.4), and **"Clear all user banks"**.
- **Volume** follows Windows (Volume Control and each program's music slider, via `midiOutSetVolume`).
- **DOS boxes come first:** a DOS game that uses the AWE32 gets the chip, just like on a real card. The MIDI device
  plays again as soon as that DOS box closes. Since **beta.134-awe.7** Windows only takes the chip from an idle DOS box
  when a Windows program actually plays MIDI, keeps the DOS box's chip exactly as it was, and gives it back on the next
  DOS write. Before, a DOS player that went quiet for more than 10 s (between songs, paused) lost its voices and every
  note after that was silent.
- **Same instruments as Creative's driver** with SYNTHGM.SBK (beta.134-awe.3, see above).
- It needs the AWE ROM (`awe32.raw`) in `C:\SC55\ROMS`, and shares its sample RAM setting with the DOS boxes' AWE32.
- **Bank manager** (since **beta.130-awe.7**, no Creative tools needed): Settings > AWE32 lists **bank 0** (the GM /
  GS / MT-32 bank) and **your own .SF2 / .SBK files as banks 1-127** ("Add / replace bank..."). Songs pick a bank with
  **bank select** (CC0, or CC32 with CC0 = 0); an empty bank plays bank 0. "Replace one preset..." puts a single
  preset from any SoundFont in place of one bank/program or drum kit. A **sample RAM gauge** shows what the banks use,
  and a bank that doesn't fit is refused with a clear message (`/AWERAM` sets the size). Everything is kept in
  `SC55W.INI [AWE32 MIDI]` (`Bank1=`, `Preset0_0=`) and loaded again at start.
- **The DOS boxes' MPU-401 on the AWE32** (awe.7): Settings > AWE32 > "MPU-401 plays on" chooses the first tab's
  synth (`/AWEMPU:1`), the AWE32 MIDI Synth with its GM / GS / MT-32 bank (`/AWEMPU:GM|GS|MT32`, the same names as in
  DOS), or nothing (`/AWEMPU:0`). A DOS game that drives the EMU8000 itself still gets a clean chip, and the banks
  come back afterwards.

### Where do I get the SBK files?

They come with Creative's AWE32 / AWE64 / Sound Blaster 32 drivers, which we can't include. Try
[Phil's Computer Lab: Creative drivers](https://www.philscomputerlab.com/creative-labs-drivers.html), the
[VOGONS Driver Library](https://www.vogonsdrivers.com/), or the
[Sound Blaster 32 PnP CD](https://archive.org/details/CreativeSoundBlaster32) on archive.org. Unpack the driver set,
copy it under `C:\SC55`, and press **Search for SBK files**.

## How much CPU?

- It needs a **Pentium Pro / Pentium II or newer**, like the SC-55.
- About **10% of a Pentium II 450** while Duke 3D's music plays, with all of its notes (since awe.2) and reverb and
  chorus (awe.4); `/AWEFX:0` saves a little. Bass and treble cost nothing while they're at 0 dB.
- General MIDI on the AWE32 itself (`/AWEMPU:GM`): about 14% of a Pentium II 450 (86Box) for a busy song.
- Windows 98 DOS boxes: nothing while the AWE32 is silent; 16 voices playing take about 5% of a Pentium II 450.
- Windows 98 AWE32 MIDI Synth: a busy song (30 voices, reverb and chorus) takes about 18% of a Pentium II 450 (SC55W's
  Status says about 24%), and nothing when silent. A song from your own SF2 bank (awe.7) costs about the same, 19%.
- With the SC-55 on the MPU-401 as well, the SC-55 is the heavy part: size your CPU for that ([[Synths]]), or let
  "MPU-401 also plays" use a SoundFont.

## How it sounds

Duke 3D and Rise of the Triad were recorded side by side with an emulated AWE64: the same notes, the same balance
between music and effects, and the tone within about 1 dB up to 12 kHz. It was tested with HIMEM only, with JEMM, and
with a USB pad plugged in.

The emulated card starts like a real one after Creative's `AWEUTIL /S` (free voices marked free, reverb Hall 2, chorus
Chorus 3; since beta.131-awe.2). The AWE32 drivers inside Duke 3D, Descent and other games built on Creative's AWE32 kit
rely on that: before, they found only 1-2 free voices and cut their own notes off.

**Reverb and chorus** (since beta.130-awe.4): all 8 reverb types (Room 1-3, Hall 1-2, Plate, Delay, Panning Delay) and
all 8 chorus types (Chorus 1-4, Feedback, Flanger, Short Delay, Short Delay + FB), set up by the game or AWEUTIL the
same way Creative's drivers do, with each voice's own send levels. The chorus follows 86Box's EMU8000 (GPL, credited)
in integer code. Since beta.135-awe.2 the reverb follows 86Box's newer fit to a real AWE32's line out: Room, Hall and
Plate are stereo rooms with early reflections (a wide tail, about 1.3-1.9 s), Delay and Panning Delay are real echoes.
Checked against recordings of a real AWE32 and AWE64 Gold (Duke 3D and Descent, see below): the reverb you hear between
notes was up to 4 dB too quiet and is now within 0.6 dB, and Duke's music is as wide as on the cards. The rooms run at
half rate to save CPU (about 1 % of a Pentium II 450). Turn it off with `/AWEFX:0` (in Windows 98: Settings > AWE32).

**Tone like the real cards** (since beta.131-awe.7): checked against recordings of a real AWE32 and AWE64 Gold
(Karl's Retro Channel, Duke 3D and Descent through their own AWE32 drivers, lined up note for note). The output gets
the cards' presence (+2.75 dB around 3.6 kHz, where the emulation was 2-3 dB low on every clip), and at the default
`/K:22050` the top octave is filtered out before the rate is halved, so cymbals no longer turn to grit. The 12 card
models (CT2760 to CT4330) sound the same within 1 dB, so there is no per-model setting. About 1% more CPU on a
Pentium II 450 while AWE32 music plays.

**Not done yet:** Duke 3D sounds wider on the real cards (Descent matches; maybe their Duke version).
