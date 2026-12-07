<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-menu.gif" alt="*"> <b><big>~ MENU and Settings ~</big></b>

<i>One screen for everything</i>

</div>


You can do everything from the DOS prompt, but you don't have to. MENU puts the whole pack on one screen, and
SETTINGS keeps your choices so every launcher uses them.

## MENU

`C:\SC55\MENU.BAT` shows the menus on the left (**Sound, Settings, Tests, Games, CD-ROM, Files**), their items on the
right, and help for the highlighted item underneath. The top right corner shows whether SBEMU is loaded, the synth's
CPU load (green under 50%, yellow under 80%, red above), the MIDI synth and the Sound Blaster settings your games
should use.

| Key | | Key | |
|---|---|---|---|
| Left/Right, Tab, PgUp/PgDn | choose a menu | F1 | help |
| Up/Down, 1-6, Home/End, A-Z | choose an item | F2 (on a game) | play with your saved settings |
| Enter | run it | F3 | style: Groovy, Classic, Sunset, Ocean, Neon, Candy, Midnight |
| F4 | display mode | F5 | MIDI player |
| F6 | animation on/off | F7 | font: Terminus, Terminus bold, VGA |
| F8 | the 3D menu | Esc | back to DOS |

- **Nothing stays resident**: MENU writes your choice to MENUGO.BAT and exits, MENU.BAT runs it from plain DOS, and
  then shows the menu again. Your game gets all the memory.
- **Safe mode**: hold **Shift** while MENU (or GAMETEST, SETTINGS or the CD images screen) starts, or
  `SET SC55SAFE=1`, for plain 80x25 Classic. Use it if a display mode leaves you with an unreadable screen (or delete
  `C:\SC55\THEME.CFG`).
- **Display modes** (F4): 80x25 up to 80x60, VESA text (132x25 and friends), and 256-colour VESA graphics from 640x400
  up. Press **Y within 10 s** to keep a new mode, otherwise it switches back.
- **The mouse** works with a DOS mouse driver (or a USB mouse through SBEMU).
- **Games**: Games > Add / edit games keeps your list (`GAMES.CFG`): the program, its arguments, **SBEMU options used
  only for that game** (such as `/VMT32:MT32`), and a CD image to mount on M: first. A diamond means GAMETEST found
  the game's best settings; Play uses them, and F2 plays without them.
- **If MENU crashes**, it writes `C:\SC55\CRASH.TXT`. Please send it with your report.
- "Not loaded" comes with the first error from SBLOG.TXT under the logo. "MPU ?" means SBEMU is loaded but its
  MPU-401 doesn't answer MENU. "Unknown" means MENU can't tell (in a Windows DOS box).

## The 3D menu

Press F8 (or Settings > 3D menu) for the same menu drawn in 3D by the CPU; no 3D card needed. Inside it, **F3** picks
Panels, Carousel or Module, **F4** the speed, the refresh rate (on VBE 3.0 cards) and any mode your card offers up to
1600x1200 in 32-bit (keep it with Y within 10 s), **F6** the colours, and **F7** solid, vector or voxel. If a mode
doesn't work it falls back to a smaller one, and then to text, by itself. SETTINGS, the CD images screen and GAMETEST
open in 3D too while it's on. On a plain Pentium, the text menu is the better choice.

**Fast video** (WCSET, beta.121): on Pentium Pro and newer, MENU and MIDPLAY switch on write-combining for the VESA
frame buffer while they run, so the pictures draw faster. See [[Tools]].

## SETTINGS

`C:\SC55\SETTINGS.BAT` (or MENU > Settings) has every option the pack uses. It saves them to `C:\SC55\SBOPTS.TXT`,
which every launcher hands to SBEMU as `@SBOPTS.TXT`. **Restart** SBEMU (that is, the PC) after changing settings. The
exception is the MIDI synth and output: SC55 switches those on an SBEMU that's already loaded.

| Page | What it sets |
|---|---|
| **Main** | the Sound Blaster port 220/240, IRQ 5/7/9, DMA 0/1/3, 16-bit DMA 5/6/7 and type; the MPU-401 port; the **MIDI synth** (SC-55, SoundFont, MT-32, CM-32L, USB MIDI device, AWE32 / AWE64); the sample rate |
| **SC-55 options** | ROM set, volume, reverb and chorus, note limit, speed control |
| **SoundFont options** | the file, voices, reverb level / room / damping, chorus level / speed / depth, the song's sends |
| **Volume** | master, sound effects, FM, MIDI, SC-55 gain, CD audio |
| **Timing & advanced** | render-ahead, timer give-back, OPL on/off and its core, output jack, sample-rate fix, protected / real mode, card choice, MIDI out COM port |
| **Joystick** | USB pad, sticks, buttons, stick type, keys per game, dead zone, USB sticks |
| **AWE32 options** (Enter on the MIDI synth line while it says AWE32, or MENU > Settings > AWE32 options; since beta.130-awe.8) | the AWE32 on/off and its port 620/640/660/680 (`/AWE`); sample RAM 512 KB (AWE32), 4 MB (AWE64 Gold), 8 MB up to 28 MB, or none (`/AWERAM`); the AWE ROM: "auto" finds it by content in ROMS then AWE and shows which file, or you pick a file or folder (`/AWEROM`); reverb and chorus (`/AWEFX`); "Effects and tone" like Creative's AWE Control: reverb and chorus type and level, bass and treble (`/AWEREV` `/AWECHO` `/AWER` `/AWEC` `/AWEBASS` `/AWETREB`, since beta.134-awe.4); "MPU-401 also plays" (`/AWEMPU`). A red line warns about a missing ROM, or more sample RAM than free XMS. Since beta.134-awe.5 the page looks for the ROM once when it opens, so keys and the 3D look are as quick as on the other pages |

The keys: Up/Down to choose, Left/Right to change, Enter to open a list, sub-menu or file browser, **S or F2** to save,
**D** for the defaults, **T** for the automatic setup, and Esc to go back. A red line warns about combinations that are
too heavy for your CPU. The bottom of the screen shows exactly which options will be saved: only what differs from SBEMU's defaults. Options SETTINGS has no field for (typed by hand, or Windows 98 Settings' own) stay as they were.

`SETTINGS /PAGE:SC`, `/PAGE:SF`, `/PAGE:VOL`, `/PAGE:ADV` and `/PAGE:JOY` (and `/PAGE:AWE`) open a sub-menu
directly.

**The defaults:** port 220, IRQ 7, DMA 1, 16-bit DMA 5, type 5 (SB Pro), MPU 330, ROM set auto, 22050 Hz, fast FM,
render-ahead 50 ms, timer give-back on.

## Automatic setup

Press **T** in SETTINGS, run `SETTINGS /TUNE`, or choose MENU > Settings > Automatic setup (SBEMU must not be loaded).
It plays a busy arrangement silently through each SC-55 ROM set, with and without reverb and chorus, and picks the
best-sounding one that stays under **half the CPU**, in this order of preference: SC-55 with effects, mkII with
effects, SC-55 without, mkII without. It chooses 32000 Hz if there's lots of room (under 35%) and 22050 Hz if not, and
sets a note limit of 16 above 40%. You decide with Y or N whether to save. It takes a minute or so.
