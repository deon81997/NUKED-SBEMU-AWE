<div align="center">

<img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/vox-part-soundcard.gif" alt="*"> <b><big>~ Sound Cards ~</big></b>

<i>Sound comes out of the PCI chip already in your PC</i>

</div>

You don't need a period sound card: SBEMU drives the PCI or onboard chip your PC already has, and turns it into the
Sound Blaster your games expect. It has a driver for every chip below. <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ok.gif" width="20" alt="*"> = tested and working, <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/lab.gif" width="20" alt="*"> = ported from Linux, works for some people.
Not sure what's in your PC? Boot DOS and run `C:\SC55\SBEMU.EXE /SCL`: it lists the cards it sees.
**PCI only**: ISA cards are not driven (SBEMU *is* the ISA card for your games).

## Onboard audio

| Family | Chips | |
|---|---|:---:|
| **Intel AC'97** | 82801AA/AB/BA (ICH, ICH0, ICH2), ICH3, ICH4, ICH5, **ICH6** (Dell D810), ICH7, ESB, ESB2, 440MX | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ok.gif" width="20" alt="*"> |
| **nVidia AC'97** | nForce, nForce2, nForce3, MCP04, CK8, CK8S, CK804 | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ok.gif" width="20" alt="*"> |
| **SiS / AMD AC'97** | SiS 7012, AMD-768, AMD-8111 | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ok.gif" width="20" alt="*"> |
| **VIA AC'97** | VT82C686, VT8233 / 8233A / 8235 / 8237 | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ok.gif" width="20" alt="*"> |
| **Intel HD Audio** | ICH6 - ICH10, ESB2, 5 Series / 3400 up to Comet Lake, Ice Lake and Jasper Lake (full list in the README) | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ok.gif" width="20" alt="*"> |
| **AMD / ATI HD Audio** | ATI SB450, SB600, AMD Hudson, X370-class, X570-class, Stoney, Raven | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ok.gif" width="20" alt="*"> |
| **nVidia HD Audio** | MCP51 - MCP89 | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ok.gif" width="20" alt="*"> |
| **Other HD Audio** | VIA, SiS 966, ULi M5461, Zhaoxin, C-Media HDA, Vortex86MX, Teradici | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ok.gif" width="20" alt="*"> |
| **HDMI audio** | Intel Haswell / Broadwell HDMI, ATI/AMD Radeon HDMI | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/lab.gif" width="20" alt="*"> |
| **Geode** | National CS5535, AMD CS5536 | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/lab.gif" width="20" alt="*"> |

## Sound cards

| Family | Cards / chips | |
|---|---|:---:|
| **Creative SB Live!** | EMU10K1: Live!, Live! Value, Live! 5.1, Live! Platinum, PCI512 | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ok.gif" width="20" alt="*"> |
| **Creative Audigy** | EMU10K2: Audigy 1 / ES, Audigy 2 / ZS / EX / Platinum / Value, Audigy 4 / 4 Pro | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ok.gif" width="20" alt="*"> |
| **Creative Audigy LS / Live! 24-bit** | CA0106: Audigy LS, Live! 7.1 24-bit, X-Fi Xtreme Audio (SB0790) | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ok.gif" width="20" alt="*"> |
| **Creative / Dell SB0200** | EMU10K1X | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/lab.gif" width="20" alt="*"> |
| **Creative X-Fi** | EMU20K1, EMU20K2 | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/lab.gif" width="20" alt="*"> |
| **Ensoniq / Creative** | **ES1371**, ES1373, CT5880, EV1938 (SB PCI 64/128) | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ok.gif" width="20" alt="*"> |
| **Ensoniq AudioPCI** | ES1370 | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/lab.gif" width="20" alt="*"> |
| **C-Media** | CMI8338A/B, CMI8738, CMI8738B | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/ok.gif" width="20" alt="*"> |
| **C-Media Oxygen** | CMI8786/8787/8788: Asus Xonar DG / DGX, HT-Omega Claro and friends | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/lab.gif" width="20" alt="*"> |
| **Yamaha DS-XG** | YMF724, YMF724F, YMF740, YMF740C, YMF744, YMF754 | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/lab.gif" width="20" alt="*"> |
| **ESS** | Maestro 2 / 2E, Allegro / Allegro-1, Maestro-3i, Canyon3D 2 / LE | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/lab.gif" width="20" alt="*"> |
| **Avance Logic** | ALS4000 | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/lab.gif" width="20" alt="*"> |
| **Trident / SiS** | 4DWave DX / NX, SiS 7018 | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/lab.gif" width="20" alt="*"> |
| **Cirrus Logic** | CS4281 | <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/lab.gif" width="20" alt="*"> |

## Picking the card and the jack

| Option | What it does |
|---|---|
| `/SCL` | list the sound cards SBEMU sees |
| `/SC:n` `/SCFM:n` `/SCMPU:n` | use card n from that list (all, FM only, MPU only) |
| `/O:0` / `/O:1` | output: 0 headphone, 1 speaker (Intel HDA) or S/PDIF (Xonar DG) |
| `/K:rate` | internal sample rate (22050 default; SETTINGS offers 22050 / 32000 / 44100 / 48000) |
| `/FIXTC:0\|1` | fix the time constant to match 11 / 22 / 44 kHz |
| `/R` | reset the sound card driver |

Games see a Sound Blaster 1.x, 2.0, Pro, Pro 2 or 16 (8- and 16-bit DMA, high-speed modes, Creative ADPCM, which no longer crashes at the start of a sample since beta.134-awe.1) on port 220 / 240, IRQ 5 / 7 / 9. If your sound chip already sits on the IRQ you picked, SBEMU takes a free one instead of giving up.

The SB16 mixer has the real card's **2 dB volume steps** (since beta.134-awe.1, from upstream SBEMU): a game turning the volume down a little no longer goes silent, and SB Pro volume writes move the SB16 sliders too, as on a real CT1745. `/PCS:0` turns the PC speaker emulation off. On **Yamaha YMF7x4** cards the microphone stays muted and the analog inputs no longer leak into the digital out (no more hiss).

The **AC'97 clock check** line at start says whether the codec's real clock was measured and corrected.
Windows 98 switching the chip off on its way to MS-DOS mode (the D810) is handled: SBEMU asks the PCI BIOS for the IRQ again and switches the chip and its amplifier back on.

## S/PDIF (Audigy digital out) <img src="https://raw.githubusercontent.com/deon81997/NUKED-SBEMU/main/docs/90s/new.gif" alt="*">

Audigy 1 / 2 / 2 ZS / 4 PRO share the rear 3.5 mm **"Digital Out / Center-Sub"** jack. Since beta.126 SBEMU can turn it into a coaxial S/PDIF out:

| Option | Means |
|---|---|
| `/SPDIF:1` | analog + S/PDIF **(default)**; the jack goes digital, no Center/Sub then, and the front and rear speakers keep playing (since beta.131) |
| `/SPDIF:0` | analog only; the jack stays Center/Sub |
| `/SPDIF:ONLY` | S/PDIF only |
| `/SPDIFINV:1` | the jack's analog/digital switch the other way round (try it when `/SPDIF:1` gives no lock) |

- The signal is on the jack's **tip**: with a 3.5 mm stereo-to-2x RCA cable the **white (left) RCA plug** goes to the receiver's coaxial input.
- The S/PDIF stream is always **48 kHz**. On a loaded SBEMU, `SBEMU /SPDIF:x` switches at once.
- Audigy 2 Value / Audigy 4 have their own digital out.
- **Audigy 2 ZS** (SB0350 / SB0353 / SB0360, since beta.132-awe.1): the ZS switches its rear **"Line Out 3"** mini-jack to digital, and only with its analog outputs off, like Creative's "Digital Output Only". So `/SPDIF:1` and `/SPDIF:ONLY` put S/PDIF on that mini-jack and the speakers go quiet. `/SPDIF:1 /SPDIFINV:1` keeps the speakers and sends S/PDIF to the Live!Drive / front-panel digital out instead.
- `SBDIAG SPDIF` also shows "analog outputs (front / rear): on" (since beta.131).
- Check with `SBDIAG SPDIF` (card, mode, jack) and `SBDIAG TONE` (1 kHz tone left, right, both).
- Xonar DG: S/PDIF is `/O:1`.
