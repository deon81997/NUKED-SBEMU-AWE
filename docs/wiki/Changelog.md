<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-scroll.gif" alt="*"> <b><big>~ Changelog ~</big></b>

<i>Every release, one line each</i>

</div>

Newest first. Each version links to its GitHub release (zip + notes); the full story is in the README's "What's New" and the release notes.

## AWE32 / AWE64 line (this repo)

Each AWE release is a main-line release (the number before `-awe`) plus the AWE32 / AWE64 work. Main-line releases are listed on the [NUKED-SBEMU changelog](https://github.com/deon81997/NUKED-SBEMU/wiki/Changelog).

| Release | Date | What's new |
|---|---|---|
| [beta.135-awe.3](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.135-awe.3-usb) | 2026-12-16 | Low-rate sound effects (Descent, Duke 3D) low-passed like a real Sound Blaster instead of harsh mirror images (`/VSBLPF`); SB16 signed 8-bit / unsigned 16-bit sound plays right; Intel AC'97 PCM gain 0 dB instead of +12 dB (`/ICHPCM`). |
| [beta.135-awe.2](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.135-awe.2-usb) | 2026-12-16 | AWE32 reverb like a real card (stereo rooms with early reflections, real echoes for the Delay presets; checked against real AWE32 / AWE64 Gold recordings of Duke 3D and Descent), and no more random squeals in Descent and other HMI games. Effects off sounds exactly as before; about 1 % more CPU. |
| [beta.135-awe.1](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.135-awe.1-usb) | 2026-12-14 | Main-line beta.135 + beta.135-w98.1 on the AWE line: two sound cards of the same kind (`/SCL`, `/SC:N`), right error messages (also when SBEMU runs again with the AWE32 on), the Nuked OPL3 latch fix in DOS and Windows 98, uCDD 0.9.5-a4 and SHSUCDX 3.10. AWE32 sound and CPU unchanged. |
| [beta.134-awe.7](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.134-awe.7-usb) | 2026-11-29 | AWE32 music in a Windows 98 DOS box no longer goes mute after a pause: Windows only takes the EMU8000 from an idle DOS box when a Windows program plays MIDI, and gives it back untouched. |
| [beta.134-awe.6](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.134-awe.6-usb) | 2026-11-29 | MIDPLAY with the AWE32 MIDI checked (86Box and QEMU, SBEMU run again up to 10 times); MIDPLAY says "Synth: the AWE32 itself" and prints SBEMU's status line on a failure. |
| [beta.134-awe.5](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.134-awe.5-usb) | 2026-11-29 | The AWE32 page in SETTINGS is quick again: 5 ms per key instead of 0.76 s on a Pentium II 450, 3D as fast as the other pages. |
| [beta.134-awe.4](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.134-awe.4-usb) | 2026-11-29 | AWE32 settings like Creative's own tools: reverb / chorus type and level, bass and treble (`/AWEREV` `/AWECHO` `/AWER` `/AWEC` `/AWEBASS` `/AWETREB`), in DOS and Windows 98; "Clear all user banks". |
| [beta.134-awe.3](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.134-awe.3-usb) | 2026-11-29 | AWE32 MIDI with Creative's instruments and levels: same samples, filters and reverb sends as Creative's driver with SYNTHGM.SBK; NUKED's own GM map evened out. |
| [beta.134-awe.2](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.134-awe.2-usb) | 2026-11-29 | No more loud static in Descent with AWE32 in a Windows 98 DOS box (DMA buffer start reloaded at the right moment, like a real 8237). |
| [beta.134-awe.1](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.134-awe.1-usb) | 2026-11-27 | Everything from NUKED-SBEMU beta.133 and beta.134: upstream SBEMU fixes, Munt 2.8.6, the SB16 mixer's 2 dB steps (AWE32 music about 10 dB quieter at Duke 3D's default, like the real card). |
| [beta.132-awe.1](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.132-awe.1-usb) | 2026-11-21 | S/PDIF out on the Audigy 2 ZS (from NUKED-SBEMU beta.132). |
| [beta.131-awe.8](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.131-awe.8-usb) | 2026-11-21 | No more blue screen (0E in SC55W.VXD) or noise bursts at Descent's menu in a Windows 98 DOS box: the VxD reads a game's sound buffer only through an address it has proven. |
| [beta.131-awe.7](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.131-awe.7-usb) | 2026-11-21 | The AWE32 sounds like the real cards' recordings: clearer top, no grit at 22 kHz. |
| [beta.131-awe.6](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.131-awe.6-usb) | 2026-11-20 | The AWE32 MIDI Synth pans like a real AWE32: centre is centre. |
| [beta.131-awe.5](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.131-awe.5-usb) | 2026-11-20 | The AWE32 MIDI Synth's GM bank is the real General MIDI one, and no SBK loses its last sound. |
| [beta.131-awe.4](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.131-awe.4-usb) | 2026-11-20 | Duke 3D and Descent play all their AWE32 notes in a Windows 98 DOS box too (EMU8000 read-backs as in DOS). |
| [beta.131-awe.3](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.131-awe.3-usb) | 2026-11-20 | Descent no longer freezes Windows 98 when its music changes (MPU-401 with real-card timing in DOS boxes); the driver that has port 388 is named. |
| [beta.131-awe.2](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.131-awe.2-usb) | 2026-11-20 | Duke 3D and Descent play all their AWE32 notes. |
| [beta.131-awe.1](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.131-awe.1-usb) | 2026-11-18 | Speakers and S/PDIF at the same time on the Audigy - AWE line too. |
| [beta.130-awe.10](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.130-awe.10-usb) | 2026-11-17 | The Windows 98 debug link costs nothing, even when it is on - EMU8000 ports too. |
| [beta.130-awe.9](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.130-awe.9-usb) | 2026-11-17 | Watch Windows 98 and the AWE32 live over a serial cable. |
| [beta.130-awe.8](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.130-awe.8-usb) | 2026-11-17 | Every AWE32 setting in SETTINGS. |
| [beta.130-awe.7](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.130-awe.7-usb) | 2026-11-16 | Your own SoundFonts on the AWE32 MIDI Synth. |
| [beta.130-awe.6](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.130-awe.6-usb) | 2026-11-16 | General MIDI on the AWE32 in DOS. |
| [beta.130-awe.5](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.130-awe.5-usb) | 2026-11-16 | The AWE32 MIDI Synth comes to Windows 98. |
| [beta.130-awe.4](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.130-awe.4-usb) | 2026-11-16 | The AWE32 gets its reverb and chorus. |
| [beta.130-awe.3](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.130-awe.3-usb) | 2026-11-16 | The AWE32 comes to Windows 98. |
| [beta.130-awe.2](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.130-awe.2-usb) | 2026-11-16 | Windows 98 catches up in the AWE32 edition too. |
| [beta.130-awe.1](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.130-awe.1-usb) | 2026-11-16 | No stuck keys and no loud blast in the AWE32 edition. |
| [beta.127-awe.1](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.127-awe.1-usb) | 2026-11-15 | The serial debug link comes to the AWE32 edition. |
| [beta.126-awe.1](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.126-awe.1-usb) | 2026-11-15 | The AWE32 line catches up again. |
| [beta.121-awe.2](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.121-awe.2-usb) | 2026-11-14 | AWE32 and SC-55 together. |
| [beta.121-awe.1](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.121-awe.1-usb) | 2026-11-14 | The AWE32 line catches up. |
| [beta.119-awe.2](https://github.com/deon81997/NUKED-SBEMU-AWE/releases/tag/v1.0.0-beta.119-awe.2-usb) | 2026-11-14 | Sound Blaster AWE32 / AWE64 wavetable. |
