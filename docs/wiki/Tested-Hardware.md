<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/icon-laptop.gif" alt="*"> <b><big>~ Tested Hardware ~</big></b>

<i>Every release gets tried on real iron</i>

</div>


Emulators catch a lot, but real PCs always find something new. Every release is tested in 86Box and QEMU first, and
then on the machines below.

## Dell Latitude D810 <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/star.gif" width="20" alt="*"> the home machine

| | |
|---|---|
| CPU | Intel Pentium M 2 GHz (SSE2) |
| Video | ATI Mobility Radeon X300 |
| Chipset / sound | Intel ICH6, AC'97 (`sc_ich`), built-in touchpad, PS/2 keyboard controller |
| OS | Windows 98 SE + MS-DOS 7.1 |
| Plays | the SC-55 live; USB through the ICH6's UHCI |

| Status on the D810 | |
|---|---|
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ball-green.gif" width="14" alt="*"> **Confirmed** | the SC-55 plays live in DOS. At 22050 Hz the SC-55 low-pass (`/VSCLPF:1`, the default) stops the whistling high notes, and they come back with `/VSCLPF:0` (11/15) |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ball-gold.gif" width="14" alt="*"> **Waiting for a retest** | the Duke 3D stuck right arrow (fixed in beta.130, `/KEYTRAP`); USB MIDI hitches with an M-Audio Uno (beta.128 counters, `/DBG`); the Windows 98 part up to beta.130-w98.10 (the tray's "MIDI to" with the Uno, pads at rest, `/VER`, and the serial debug link left on); the AWE32 in DOS and in Windows 98 DOS boxes, the AWE32 MIDI Synth and its bank manager (awe.3 to awe.7), the AWE32 options page (awe.8), and the AWE32 on the debug link (awe.9 / awe.10) |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ball-red.gif" width="14" alt="*"> **Open** | 48 kHz output is garbled on the D810's AC'97, while 22 kHz is fine |

## ASUS P5PE-VM tower (Windows 98 / DOS)

| | |
|---|---|
| Board | ASUS P5PE-VM, Intel 865G / ICH5 |
| Sound | Creative Sound Blaster Audigy (for the S/PDIF tests) |
| Video | Leadtek WinFast A400 (GeForce 6800) |
| RAM / drives | 2 GB, 3x DVD-ROM |
| USB | onboard ICH5, plus a Belkin F5U219 USB 2.0 card (NEC uPD720101, no option ROM) |
| Plugged in | a wired Xbox 360 pad, a Logitech receiver, and an M-Audio Uno USB MIDI cable into a real Roland SC-55 |
| Network | Marvell Yukon 88E8001 |

This is the machine that found the SATA Enhanced shared-IRQ freeze (beta.120), the Audigy watchdog freeze (beta.119),
the Uno freeze (beta.114) and the wrong notes on the real SC-55 (beta.122).

| Status on the P5PE-VM | |
|---|---|
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ball-gold.gif" width="14" alt="*"> **Waiting for a retest** | the fixes above, two USB 2.0 hosts at once (beta.110), the Audigy's S/PDIF out (beta.126), switching MIDI outputs without a loud blast (beta.123 / 129), and the Windows 98 part up to beta.130-w98.10, plus the AWE32 items (awe.3 to awe.10) |
| <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ball-red.gif" width="14" alt="*"> **Open** | a wired Xbox 360 pad on the NEC card is detected, but JOYTEST shows no buttons |

The full checklist for each PC ships in the zip as `NUKEDSB\HWTEST.TXT`.

## ASRock AM2NF3-VSTA retro PC

An nForce3 board with a **Yamaha YMF744 / YMF754** PCI card. The goal here is DOS sound without DDMA. The YMF7x4
driver is on the <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/lab.gif" width="16" alt="*"> "ported, works for some" list, so this one is still a work in progress.

## The dev machine

A Ryzen 5 5600 with 32 GB of RAM and a Quadro RTX 5000. It builds everything and runs the emulated test PCs.

## Emulated PCs

- **86Box**: a Celeron 366 (for "how slow can it go?"), a Pentium II 450 (every speed measurement), a Pentium II with
  Windows 98 SE, and ES1371 and Voodoo3 setups.
- **QEMU**: AC'97, ES1371 and HDA PCs with FreeDOS and MS-DOS 7.1, a fake USB Xbox 360 pad, a fake M-Audio Uno that
  captures the MIDI byte for byte, a disk controller sharing the sound card's IRQ, and every type of USB controller
  (UHCI, OHCI, EHCI, xHCI).
- A one-command harness boots ready-made disk images in seconds and reads back PASS or FAIL.

## Your PC?

Tried it on something else? Open an issue with your `BUGREP.TXT` and tell me what worked, and it goes on the list.
