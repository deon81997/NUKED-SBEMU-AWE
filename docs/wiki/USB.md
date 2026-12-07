<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/vox-part-gamepad.gif" alt="*"> <b><big>~ USB in DOS ~</big></b>

<i>Pads, keyboards, mice and sticks. In DOS. Really</i>

</div>

DOS was finished long before USB took over, so normally a USB pad does nothing in a DOS game. SBEMU fixes that: every
time it starts, it takes over the USB ports and sets up whatever is plugged in. You can plug things in and out
whenever you like (it notices within a second), and with nothing plugged in it costs no time at all.

```text
  Joystick (Port 201): enabled
    USB: 4 UHCI controller(s) (EHCI ports handed to companions),
         found: pad 1 keyboard mouse.
```

While SBEMU owns USB, the BIOS's own USB keyboard and mouse support stops until the next restart, and SBEMU's takes
over. Don't mix it with USBDDOS or another DOS USB driver. It doesn't run under Windows 98 (Windows has its own
driver). To leave USB to the BIOS: MENU > Settings > Joystick: USB pad = Off (or `/USB:0`).

## Pads as the gameport joystick

DOS games know the old analog joystick at **port 201h**. SBEMU answers there with your USB pads.

- **Up to two pads**: pad 1 is joystick A, pad 2 is joystick B (the ring lights up "player 1" / "player 2").
- **Works with** wired **Xbox 360** pads and pads that speak the same protocol (Hori, Mad Catz, Logitech ChillStream,
  Saitek...), wired **Xbox One / Series** pads (tested in the emulator), and ordinary **HID** pads and joysticks
  (generic PC pads, a PS4 pad on its cable, Logitech DirectInput pads, retro USB pads). The 360 wireless receiver may
  work but hasn't been tested. PS3 pads and the Xbox One wireless adapter don't work.
- **Stick type** (`/JOYMODE`): 0 standard, 1 CH Flightstick Pro (D-pad = hat), 2 Thrustmaster FCS (hat on axis 4),
  3 Gravis GamePad Pro digital (GrIP: every button, two pads), 4 none (so a real gameport stays usable).
- **Mapping**: `/JOYAX` for the axes (default `LX,LY,RX,RY`; `TR` = RT minus LT; `~` inverts one), `/JOYBT` for the
  buttons (default `A,B,X,Y`), `/JOYDZ` for the dead zone (10%) and `/JOYBIOS` for the INT 15h joystick calls (on).
- **Testing**: MENU > Tests > Joystick test (`JOYTEST`) should read about 24 for left/up, 575 for centre and 1124 for
  right/down (in microseconds). Then calibrate in each game as usual.

## Pad buttons as keys, with a layout per game

Lots of DOS games only know the keyboard. With `/PADKEYS:1` (the default), SBEMU recognises each program as it starts,
by its name and size (or its data files), and gives the pad **that game's keys**. In Commander Keen 4, for example, A is
Ctrl (jump), B is Space, X is Alt (pogo) and Y is Enter.

- **Layouts for 3500+ games** come from the Keyb2Joypad project (from DOSBox Pure). They're not shipped: download
  `keyb2joypad.cpp` as `DOWNLOADS.TXT` explains, into `C:\SC55\PADMAP`. The next SBEMU start turns it into
  `PADMAP.TXT` and `PADMAP.BIN`.
- **No layout for a game** ("Default"): the joystick works as set, the D-pad is the arrow keys, Start is Enter and Back
  is Esc (`/JOYKEY` default `ST:1C,BK:01`).
- **Your own layouts** go in `C:\SC55\PADUSER.TXT`, in the same format, for example `[Default]` / `Y=F1`.
- **Which layout did it pick?** `SBEMU /PADLOG` (with SBEMU loaded), or `USBTEST /PAD:C:\GAMES\KEEN4\KEEN4E.EXE`
  (without it).
- **No more random key presses** (since beta.125): a stick only types once it's past half its travel and after it was
  seen centred; two polls must agree; triggers press past 160 and let go below 96. `SBDIAG KEYS` shows every key SBEMU
  typed and why, and `SBDIAG SOAK 30` must say PASS.

## USB keyboard and mouse

- **Keyboard** (`/USBKB:1`, on): typed through the PC's 8042 keyboard controller, so DOS and games see a normal PS/2
  keyboard, with key repeat and lock lights. This needs a PC with a real keyboard controller.
- **Mouse** (`/USBMS`: 1 = auto, 2 = always, 0 = off): load a DOS mouse driver (CTMOUSE is in the zip) **after** SBEMU.
  With SC55.BAT it goes through the BIOS mouse services next to the touchpad (both move the pointer, but there's no
  wheel). With SC55JEM / SC55QMM, SBEMU answers the driver's PS/2 commands itself, and the wheel works.
- **Testing**: MENU > Tests > Keyboard / mouse test (`KMTEST`).

## USB sticks as drive letters

Turn this on with `/USBDISK:1` (it's off by default and experimental, and needs `/JOY:1`), or MENU > Settings >
Joystick > USB sticks, then restart.

- Sticks and card readers get the next free drive letters (put `LASTDRIVE=Z` in CONFIG.SYS). **FAT12/16** works
  everywhere and **FAT32** on MS-DOS 7.1 / FreeDOS, for reading and writing. exFAT and NTFS sticks get read-only
  letters.
- Two extra letters wait for sticks you plug in later. An empty one answers like an empty floppy drive: plug the stick
  in, then press R.
- USB 2.0 ports run them at USB 2.0 speed, and so do USB 3 (xHCI) ports. On NEC uPD720101 cards only USB 2.0 sticks
  work.
- MENU > CD-ROM > USB drives (`USBDRV`) lists every letter, and CD images on a USB stick can be mounted from MENU >
  CD-ROM.

## Controllers

| Kind | Chips |
|---|---|
| **UHCI** | Intel ICH to ICH10 (the D810's ICH6), VIA |
| **OHCI** | NEC uPD720100 / uPD720101 USB 2.0 PCI cards, SiS, ALi, nVidia, AMD |
| **EHCI** (USB 2.0) | its ports are handed to the UHCI / OHCI companions; without companions (Intel 5-series and later) it's driven directly |
| **xHCI** (USB 3) | Intel 7-series and later, NEC/Renesas uPD720200/201/202, ASMedia, VIA, Fresco, AMD (their USB 2 ports) |

Hubs up to four levels deep are fine. **Not supported:** CardBus cards, and Renesas uPD720201/202 chips without their
firmware ROM.

If a controller misbehaves, skip it with `/USBSKIP:1033:00E0` (PCI vendor:device) or `/USBSKIP:01:05.2`
(bus:device.function); join several with `+`. The IDs are in `SBDETAIL.TXT` (the "USB live:" lines). A controller
that doesn't answer in time is skipped automatically.

## Pad not found?

Restart without SBEMU and run `USBTEST USBTEST.TXT` (MENU > Tests > USB pad finder). It shows every controller, every
step and the pad live. Send USBTEST.TXT with your bug report. (USBTEST won't start while SBEMU is loaded.)
