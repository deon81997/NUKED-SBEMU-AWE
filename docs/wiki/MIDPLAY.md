<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/jukebox.gif" alt="*"> <b><big>~ MIDPLAY ~</big></b>

<i>The full-screen MIDI player, with a 3D jukebox</i>

</div>


MIDPLAY plays your MIDI files through SBEMU's synth, and it's the nicest way to hear what your SC-55 can do. It also
plays music straight out of many game files, and it shows the module's real front panel while it plays.

**On the AWE32** (this edition): with "MPU-401 also plays" set to "AWE32 itself" (`/AWEMPU:GM|GS|MT32`), MIDPLAY plays
on the EMU8000 with Creative's SYNTHGM/GS/MT.SBK. It says "Synth: the AWE32 itself" when it starts, tells you when a
game still holds the AWE32 chip, and on a failure prints SBEMU's own status line for the bug report. Checked in
beta.134-awe.6; older builds could hang after a second SC55.BAT. See [[AWE32 and AWE64]].

`C:\SC55\MIDPLAY.EXE [/B] [/D:dir] [/L] [/R1] [/H] [/S] [/GM | /N] [/P:port] [/USB] [file ...]`, or press F5 in MENU.

| Switch | |
|---|---|
| *(none)* | play the MIDI files next to MIDPLAY.EXE (or carry on where you left off, if set in Options) |
| `file.mid`, `*.MID` | play a file, or a list of them |
| `/D:C:\MIDI` | every MIDI file in that folder |
| `/B` | open the file explorer |
| `/L` | repeat the list |
| `/R1` | repeat one song |
| `/H` | shuffle |
| `/S` | a plain one-line display |
| `/GM` / `/N` | send "GM System On" instead of a GS reset / send no reset |
| `/P:330` | MPU-401 port (hex) |
| `/USB` | play on a USB MIDI device directly, without SBEMU (use a PS/2 keyboard then) |

## What it plays

.MID / .MIDI / .SMF (format 0 and 1), .KAR and .RMI, plus game music straight from the game files: Doom **.MUS** (Doom,
Heretic, Hexen, Strife), HMI **.HMP** (Descent and friends) and Miles **.XMI** (Ultima, Dune II, Lands of Lore; the
first song). Playlists: .M3U, .M3U8 and .LST.

## Five pages

**Player, Playlist and Files** (Tab / Shift+Tab move between them), **F1** for help and **F2** for options. The music
keeps playing on every page.

| Player key | | Player key | |
|---|---|---|---|
| Space | pause | `<` `>` / N, P | previous / next song |
| Left/Right, PgUp/PgDn | seek 10 / 60 s | Home | restart the song |
| Up/Down, M, O, U | channel, mute, solo, all on | `[` `]`, Backspace | speed -5% / +5%, back to 100% |
| `{` `}`, `\` | transpose, back to the written key | A | A-B loop |
| Z | sleep timer | F / Ctrl+F | search the playlist |
| R / L | repeat | H | shuffle (all / this folder) |
| S | view: channel table > SC-55 panel > 3D | V | 3D look: solid > vector > voxel |
| C | 3D colours (11 themes) | J | 3D player: module, boombox, jukebox, turntable |
| B | file explorer | Q / Esc | quit |

With SBEMU loaded, the **SC-55 front panel** is the emulated module's real display (or, with the MT-32, its
20-character LCD).

On the playlist page: Enter plays, Del removes, Ctrl+Up/Down moves a song, F5 sorts, Ctrl+S / Ctrl+O save and open an
.M3U, and Ins adds. On the files page: Ins marks a file, Ctrl+A adds the folder and Ctrl+P plays it.

## Options (F2, saved in MIDPLAY.CFG)

The view, repeat, shuffle, which reset to send before each song (GS, GM or none), speed, a pause between songs, what to
play at start, the screen mode, style and font, the **3D screen mode** (any mode your card offers), the **3D refresh
rate** (VBE 3.0) and the MPU-401 port (Auto finds SBEMU's; pick another port for a real MPU-401).

## Good to know

- Big screen modes that don't fit in memory fall back to a smaller one, and a black screen switches back after 10 s.
- In a Windows 98 DOS box, the 3D view uses VGA 320x200 and MIDPLAY gives idle time back to Windows.
- If MIDPLAY crashes it writes `CRASH.TXT` next to MIDPLAY.EXE. Please send it.
- Shuffle is a real random order (every song once per round), kept in MIDPLAY.SHF.
