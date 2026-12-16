<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-scroll.gif" alt="*"> <b><big>~ Switch Reference ~</big></b>

<i>Every SBEMU option, one table</i>

</div>

`SC55.BAT` runs `SBEMU.EXE /VMPU /VSCROM:ROMS @SBOPTS.TXT` plus up to four options you type after it (`@file` = more options from that file; SETTINGS writes SBOPTS.TXT). By hand: `C:\HDPMI\HDPMI32I.EXE -r -x`, then `SBEMU.EXE ...` in `C:\SC55`. `SBEMU /?` shows the built-in help. Options marked **live** switch an SBEMU that is already loaded; everything else needs a restart.
In batch files use `:` instead of `,` inside a value (`SC55 /DBG:COM1:2`).

| Group | Option | Values | Default | What it does |
|---|---|---|---|---|
| Sound Blaster | `/A` | 220, 240 | 220 | base port |
| Sound Blaster | `/I` | 5, 7, 9 | 7 | IRQ |
| Sound Blaster | `/D` | 0, 1, 3 | 1 | 8-bit DMA |
| Sound Blaster | `/H` | 5, 6, 7 | 5 | 16-bit DMA |
| Sound Blaster | `/T` | 1-6 | 5 | type: 1-3 SB, 4-5 SB Pro, 6 SB16 |
| Sound Blaster | `/OPL` | 0, 1 | 1 | OPL3 (FM) emulation |
| Sound Blaster | `/PCS` | 0, 1 | 1 | PC speaker emulation: beeps and tunes from ports 42h, 43h, 61h played through the sound card; 0 = off (since beta.134-awe.1) |
| Sound Blaster | `/FMCORE` | 0, 1 | 0 | 0 fast DOSBox OPL, 1 accurate Nuked OPL3 (heavier; sleeps after 2 s of silence) |
| Sound Blaster | `/FIXTC` | 0, 1 | 1 | fix the time constant to 11 / 22 / 44 kHz |
| Output | `/K` | rate | 22050 | internal sample rate (SETTINGS: 22050, 32000, 44100, 48000) |
| Output | `/O` | 0, 1 | 1 | 0 headphone, 1 speaker (Intel HDA) or S/PDIF (Xonar DG) |
| Output | `/SPDIF` | 0, 1, ONLY | 1 | Audigy S/PDIF: 0 analog only, 1 analog + S/PDIF, ONLY S/PDIF; always 48 kHz; **live** |
| Output | `/SPDIFINV` | 0, 1 | 0 | Audigy jack's analog/digital switch the other way round |
| Volume | `/VOL` | 0-100 | 80 | master volume |
| Volume | `/VSBVOL` | 0-100 | 100 | digital Sound Blaster effects, on top of the game's mixer |
| Volume | `/VOPLVOL` | 0-100 | 100 | FM music |
| Volume | `/VMIDIVOL` | 0-400 | 100 | General MIDI music (SC-55: multiplies /VSCGAIN; SoundFont: master) |
| DOS modes | `/PM` | 0, 1 | 1 | protected-mode support (HDPMI32I) |
| DOS modes | `/RM` | 0, 1 | 1 | real-mode support (needs QEMM or JEMM + QPIEMU: SC55JEM / SC55QMM) |
| MPU-401 | `/P` | port | 330 | MPU-401 UART port |
| MPU-401 | `/MCOM` | 1-4, address, 9 | 9 | MIDI out to a COM port instead (9 = hardware MPU only) |
| MPU-401 | `/MUSB` | 0, 1 | 0 | MIDI to a class-compliant USB MIDI device (needs `/JOY:1`) |
| MPU-401 | `/MOUT` | SYNTH, USB, USB1, USB2, NEXT | - | MIDI output now or at start; **live** |
| MPU-401 | `/MIDICAP` | 0, 1 | 0 | record the game's MPU bytes + USB MIDI packets for `SBDIAG MIDICAP` |
| MPU-401 | `/MDBG` | 0, 1, 2 | 0 | MPU-401 debugging |
| SC-55 | `/VMPU` | 1, 0 | on with the launchers | virtual MPU-401 played by the SC-55; also switched on by /VSCROM, /VSCSET, /VSF |
| SC-55 | `/VSCROM` | folder | ROMS | ROM folder (found by content) |
| SC-55 | `/VSCSET` | auto or a set name | auto | ROM set (e.g. mk1-v1.21, mk2-v1.01; `SBEMU /?` lists them) |
| SC-55 | `/VSCGAIN` | 0-1600 | 100 | output gain (100 = unity) |
| SC-55 | `/VSCVOICES` | 0, 4-24 | 0 | note limit (0 = off); oldest note released first |
| SC-55 | `/VSCFX` | 0, 1 | 1 | reverb / chorus engine (0 = dry, lighter) |
| SC-55 | `/VSCLPF` | 0, 1 | 1 | low-pass before rate conversion (no whistles; ~4%) |
| SC-55 | `/VSCAUTO` | 0, 1 | 1 | automatic speed control (sheds effects, caps music at 60% on very slow PCs) |
| SC-55 | `/VSCAHEAD` | ms | 50 | render ahead (0 = inside each interrupt); also SoundFont |
| SC-55 | `/VTIMER` | 0, 1 | 1 | give the game back timer ticks missed while SBEMU rendered |
| SoundFont | `/VSF` | file.sf2 | - | play the MPU-401 with this SoundFont (8.3 path) |
| SoundFont | `/VSFVOICES` | 8-128 | 64 | most voices at once |
| SoundFont | `/VSFREV` | 0-100 | 0 | reverb level |
| SoundFont | `/VSFROOM` | 0-100 | 60 | reverb room size |
| SoundFont | `/VSFDAMP` | 0-100 | 50 | reverb damping |
| SoundFont | `/VSFCHO` | 0-100 | 0 | chorus level |
| SoundFont | `/VSFCRATE` | 1-30 | 8 | chorus speed in tenths of Hz |
| SoundFont | `/VSFCDEPTH` | 0-100 | 50 | chorus depth |
| SoundFont | `/VSFSEND` | 0, 1 | 1 | follow the song's CC91 / CC93 sends |
| MT-32 | `/VMT32` | AUTO, MT32, CM32L | - | play the MPU-401 with Munt instead of the SC-55 |
| AWE32 | `/AWE` | 620, 640, 660, 680, 0 | 0 | EMU8000 at this port; SB type 16, E620 in BLASTER |
| AWE32 | `/AWERAM` | 0-28672 | 512 | sample RAM in KB (AWE32 512, AWE64 Gold 4096) |
| AWE32 | `/AWEROM` | file or folder | ROMS, then AWE | 1 MB EMU8000 ROM dump, or a folder searched by content |
| AWE32 | `/AWEMPU` | 0, 1, GM, GS, MT32 | 1 | 1 = the MPU-401 keeps its synth next to the AWE32; GM/GS/MT32 = the MPU-401 plays on the EMU8000 with your SYNTHGM/GS/MT.SBK (beta.130-awe.6, replaces AWEUTIL /EM); 0 = AWE only |
| AWE32 | `/AWEFX` | 0, 1 | 1 | the EMU8000's reverb and chorus (awe.4); 0 = dry |
| AWE32 | `/AWEREV` | 0-7 | 4 | reverb type the chip starts with (Room 1-3, Hall 1-2, Plate, Delay, Panning Delay; 4 = Hall 2); beta.134-awe.4 |
| AWE32 | `/AWECHO` | 0-7 | 2 | chorus type (Chorus 1-4, Feedback, Flanger, Short Delay, Short Delay FB; 2 = Chorus 3) |
| AWE32 | `/AWER`, `/AWEC` | 0-100 | 100 | reverb / chorus level, like AWEUTIL `/R:nnn` `/C:nnn` |
| AWE32 | `/AWEBASS`, `/AWETREB` | -12 to 12 | 0 | bass / treble in dB, like AWE Control; 0 = flat, no CPU |
| Digital | `/VSBLPF` | 0, 1 | 1 | sound effects at a lower rate than the card's (8-22 kHz, e.g. Descent, Duke) get a real low-pass like a Sound Blaster instead of harsh mirror images (beta.135-awe.3); about 2 % CPU on a 450 MHz PII at 11 kHz, none at the card's rate; 0 = as before |
| Card | `/ICHPCM` | 0-12 | 0 | Intel AC'97 (ICH, e.g. Dell D810) codec PCM gain in dB; the master volume makes up the level; 12 = before beta.135-awe.3 (could clip) |
| CD | `/VCDA` | 0-400 | 0 (the launchers pass 100) | CD music from uCDD images, gain in % (0 = off) |
| Card | `/CARDWD` | 0, 1, 2 | 2 | sound card interrupt watchdog (2 = auto: only on the ES1371) |
| Video | `/VWC` | 0, 1 | 0 | write-combining for the VESA frame buffer while SBEMU is loaded (HIMEM or JEMM; not EMM386 / QEMM / Windows); **live** |
| USB | `/USB` | 0, 1 | 1 | 0 = touch no USB controller at all |
| USB | `/USBSKIP` | VID:DID or bus:dev.fn, joined with + | - | leave these USB controllers alone |
| USB | `/JOY` | 0, 1 | 1 | USB pads as the joystick at 201h, plus USB keyboards / mice |
| USB | `/JOYMODE` | 0-4 | 0 | 0 standard, 1 CH Flightstick Pro, 2 Thrustmaster FCS, 3 Gravis GrIP, 4 none (real gameport) |
| USB | `/JOYAX` | 4 of LX LY RX RY LT RT TR - (~ inverts) | LX,LY,RX,RY | pad -> gameport axes |
| USB | `/JOYBT` | 4 of A B X Y LB RB LT RT ST BK LS RS GD DU DD DL DR - | A,B,X,Y | pad -> gameport buttons 1-4 |
| USB | `/JOYKEY` | button:scancode,... | ST:1C,BK:01 | pad buttons typed as keys (set-1 hex, E0xx extended) |
| USB | `/JOYDZ` | 0-90 | 10 | stick dead zone in % |
| USB | `/JOYBIOS` | 0, 1 | 1 | answer INT 15h AH=84h joystick calls from the pad |
| USB | `/PADKEYS` | 0, 1 | 1 | per-game key layouts (PADMAP.TXT / PADUSER.TXT) |
| USB | `/PADLOG` | - | - | with SBEMU loaded: show the layout picked for the last programs |
| USB | `/USBKB` | 0, 1 | 1 | USB keyboard through the keyboard controller |
| USB | `/USBMS` | 0, 1, 2 | 1 | USB mouse: 1 auto, 2 always, 0 off |
| USB | `/USBDISK` | 0, 1 | 0 | USB sticks / card readers as DOS drive letters (experimental) |
| Debug | `/DBG` | COM1 or COM2[,baud][,level]; 0 | 0 | serial debug link: level 1 events + errors + stats/s, 2 + per-frame port/DMA/IRQ, 3 + port capture on Ctrl+Alt+F10 |
| Keyboard | `/KEYTRAP` | 0, 1 | 1 | hotkeys (Ctrl+Alt+F10/F11/F12) seen through a port 60h trap, so SBEMU never takes a key from the game; 0 = old way (SBEMU reads port 60h itself) |
| One-off | `/SCL` | - | - | list sound cards |
| One-off | `/SC` `/SCFM` `/SCMPU` | n | 0 | use card n of /SCL (all, FM only, MPU only) |
| One-off | `/COML` | - | - | list COM ports |
| One-off | `/R` | - | - | reset the sound card driver |
| One-off | `/?` | - | - | help |

**Hotkeys while SBEMU runs:** Ctrl+Alt+F12 SC-55 / MT-32 display, Ctrl+Alt+F11 next MIDI output, Ctrl+Alt+F10 debug capture (`/DBG` level 3).
**Environment:** `SET SBEMUTRACE=OFF|path` (flight recorder), `SET SBEMUDETAIL=OFF` (SBDETAIL.TXT), `SET SC55SAFE=1` (menu safe mode), `SET USBSKIP=...` (USBTEST, MIDPLAY /USB), `SET WCSET=OFF`, `SET SBNOCDA=1` (SC55 without uCDD / CD music).
