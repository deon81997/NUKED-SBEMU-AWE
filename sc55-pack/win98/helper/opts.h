/* SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU-MUXED */
// opts.h - SBEMU-style options shared with the DOS pack (C:\SC55\SBOPTS.TXT).
// The Windows helper reads and writes the same file, so settings made in
// DOS (SETTINGS.BAT / SBSET) and in Windows stay the same.
#pragma once
#include <string>

enum { AWEMPU_GM = 2, AWEMPU_GS = 3, AWEMPU_MT32 = 4 };   // /AWEMPU:GM|GS|MT32 (same names as DOS SBEMU)
struct Options {
    // Sound Blaster
    int sb_port   = 0x220;   // /A
    int irq       = 7;       // /I
    int dma8      = 1;       // /D
    int dma16     = 5;       // /H
    int sbtype    = 5;       // /T 1-6
    int opl       = 1;       // /OPL
    int fmcore    = 0;       // /FMCORE 0 = DOSBox, 1 = Nuked OPL3
    int fixtc     = 0;       // /FIXTC
    int vol       = 80;      // /VOL master 0-100
    int sbvol     = 100;     // /VSBVOL 0-100
    int oplvol    = 100;     // /VOPLVOL 0-100
    int midivol   = 100;     // /VMIDIVOL 0-400
    int rate      = 22050;   // /K internal rate
    // MPU-401 / MIDI
    int mpu_port  = 0x330;   // /P
    int vmpu      = 1;       // /VMPU
    std::string scrom = "ROMS";   // /VSCROM
    std::string scset = "auto";   // /VSCSET
    int scgain    = 100;     // /VSCGAIN 0-1600
    int scvoices  = 0;       // /VSCVOICES 0 or 4-24
    int scfx      = 1;       // /VSCFX
    int scauto    = 1;       // /VSCAUTO
    int scahead   = 50;      // /VSCAHEAD ms
    int sclpf     = 1;       // /VSCLPF 0|1 anti-alias low-pass when the output rate is below the SC-55's (DOS beta.109)
    int joydz     = 10;      // /JOYDZ: pad stick dead zone % (pad keys threshold), kept for DOS too
    int musb      = 0;       // /MUSB: DOS sends MPU MIDI to USB; in Windows = default MIDI output a Windows MIDI device
    int vtimer    = 1;       // /VTIMER (DOS only, kept for round-trip)
    // AWE32 (AWE line): EMU8000 in DOS boxes, the same switches as DOS SBEMU
    int awe       = 0;       // /AWE: 620/640/660/680, 0 = off (SB type 16, BLASTER E620)
    int aweram    = 512;     // /AWERAM KB 0-28672 (AWE32 = 512)
    int awempu    = 1;       // /AWEMPU: 1 = the MPU-401 keeps its synth (SC-55 ...), GM/GS/MT32 = AWE32 MIDI Synth (AWEMPU_*), 0 = MPU silent
    std::string awerom;      // /AWEROM file or folder, "" = the ROM folder (by content)
    int awefx     = 1;       // /AWEFX: EMU8000 reverb + chorus, 0 = dry
    // beta.134-awe.3: Creative's AWE Control (Effect types, Bass/Treble Level) and AWEUTIL /R:nnn /C:nnn, as DOS SBEMU
    int awerev    = 4;       // /AWEREV: power-on reverb 0-7 (Room 1 .. Panning Delay; 4 = Hall 2)
    int awecho    = 2;       // /AWECHO: power-on chorus 0-7 (Chorus 1 .. Short Delay (FB); 2 = Chorus 3)
    int awer      = 100;     // /AWER: reverb level 0-100
    int awec      = 100;     // /AWEC: chorus level 0-100
    int awebass   = 0;       // /AWEBASS: -12..12 dB
    int awetreb   = 0;       // /AWETREB: -12..12 dB
    std::string sf;          // /VSF SoundFont file
    int sfvoices  = 64;      // /VSFVOICES
    std::string mt32;        // /VMT32 AUTO|MT32|CM32L
    int sfrev     = 0;       // /VSFREV
    int sfroom    = 60;      // /VSFROOM
    int sfdamp    = 50;      // /VSFDAMP
    int sfcho     = 0;       // /VSFCHO
    int sfcrate   = 8;       // /VSFCRATE tenths of Hz
    int sfcdepth  = 50;      // /VSFCDEPTH
    int sfsend    = 1;       // /VSFSEND
    // DOS-only switches we keep so the file round-trips unchanged
    std::string passthru;

    enum Synth { SYN_SC55, SYN_SF2, SYN_MT32 };
    Synth synth() const {
        if (!sf.empty()) return SYN_SF2;
        if (!mt32.empty()) return SYN_MT32;
        return SYN_SC55;
    }

    // Like SBEMU: port, IRQ, DMA, type and MPU port not given in SBOPTS.TXT
    // come from the BLASTER variable. Call before parse().
    void apply_blaster(const char* blaster);
    // parse a whole SBOPTS.TXT / command line; unknown switches go to passthru
    void parse(const std::string& text);
    // the shortest option line that reproduces these settings
    std::string format() const;
};

bool load_text(const std::string& path, std::string& out);
bool save_text(const std::string& path, const std::string& text);
