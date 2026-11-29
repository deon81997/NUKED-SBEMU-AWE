/* SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU-AWE */
// awehand.cpp - native test of the EMU8000 hand-over between a DOS box and the AWE32 MIDI Synth (helper/awe.cpp)
// beta.134-awe.5: a DOS player that paused > 10 s got a reset chip back (awe_midi_poll's idle take-back ran the MIDI
// Synth's chip_start: IFATN/IP/envelopes 0) and played on without re-init = mute. Run: test/awehand.sh
#include "../helper/awe.h"
#include <cstdio>
#include <cmath>
#include <cstring>
extern "C" {
#include "../../awe/synth/emu8k.h"
}
DWORD g_test_tick = 100000;

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static SC55W_AWE* B;
static uint16_t* ram() { return (uint16_t*)((char*)B + B->ram_off); }

// a DOS register write as engine.cpp applies a ring entry: poll first (a DOS box takes the chip), then the write
static void dw(int reg, int ch, uint32_t v)
{
    awe_lock();
    B->writes++;
    awe_midi_poll(true);
    emu8k_write(reg, ch, v);
    awe_unlock();
}
static double level(int ms)                  // RMS of the chip's output (dB full scale), the MIDI engine polled per block
{
    static int16_t buf[2 * 441];
    double s = 0; long n = 0;
    for (int t = 0; t < ms; t += 10) {
        g_test_tick += 10;
        awe_lock(); awe_midi_poll(false); awe_render(buf, 441, 44100); awe_snapshot(); awe_unlock();
        for (int i = 0; i < 2 * 441; i++) { s += (double)buf[i] * buf[i]; n++; }
    }
    double r = sqrt(s / (n ? n : 1));
    return r < 1 ? -120 : 20 * log10(r / 32768.0);
}
static void idle(int ms) { level(ms); }

static const int V = 3;                      // the DOS player's voice
static void voice_init()                     // what a DOS driver writes once per voice (Creative SDK style)
{
    dw(EMU8K_DCYSUSV, V, 0x0080);
    dw(EMU8K_ENVVOL, V, 0x8000); dw(EMU8K_ENVVAL, V, 0x8000); dw(EMU8K_DCYSUS, V, 0x7F7F);
    dw(EMU8K_ATKHLDV, V, 0x7F7F); dw(EMU8K_LFO1VAL, V, 0x8000); dw(EMU8K_ATKHLD, V, 0x7F7F); dw(EMU8K_LFO2VAL, V, 0x8000);
    dw(EMU8K_IP, V, 0xE000); dw(EMU8K_IFATN, V, 0xFF00); dw(EMU8K_PEFE, V, 0); dw(EMU8K_FMMOD, V, 0);
    dw(EMU8K_TREMFRQ, V, 0); dw(EMU8K_FM2FRQ2, V, 0);
}
static void note_on()                        // what it writes per note (the rest stays as voice_init left it)
{
    dw(EMU8K_DCYSUSV, V, 0x0080);
    dw(EMU8K_VTFT, V, 0x0000FFFF); dw(EMU8K_CVCF, V, 0x0000FFFF);
    dw(EMU8K_PTRX, V, 0x40000000); dw(EMU8K_CPF, V, 0x40000000);
    dw(EMU8K_PSST, V, (0x80u << 24) | (EMU8K_RAM_START + 16));
    dw(EMU8K_CSL, V, EMU8K_RAM_START + 16 + 1000);
    dw(EMU8K_CCCA, V, EMU8K_RAM_START + 16);
    dw(EMU8K_VTFT, V, 0xFFFFFFFF); dw(EMU8K_CVCF, V, 0xFFFFFFFF);
    dw(EMU8K_DCYSUSV, V, 0x7F7F);
}
static void note_off() { dw(EMU8K_DCYSUSV, V, 0x807F); }

static void dos_upload()                     // a square wave in sample RAM, as the VxD stores DOS RAM writes
{
    for (int i = 0; i < 2048; i++) ram()[i] = (i / 25) & 1 ? 12000 : (uint16_t)-12000;
    B->ram_writes += 2048;
}

int main()
{
    Options o; o.awe = 0x620; o.aweram = 512; o.awempu = 1;
    AweMidiCfg c; c.on = true;
    static SC55W_SHARED sh;
    awe_midi_config(c, "/nonexistent/ROMS", o.aweram);
    awe_prepare(o, "/nonexistent/ROMS", &sh);
    B = awe_block();
    if (!B || !awe_midi_ready()) { printf("FAIL: AWE block / MIDI Synth not up\n"); return 1; }
    B->vm = 0xEC920074;

    // 1) a DOS player starts: upload, voice init, a note
    dos_upload();
    voice_init();
    note_on();
    double a = level(300);
    CHECK(a > -30, "DOS note before any pause is silent (%.1f dB)", a);
    note_off(); idle(500);

    // 2) the player pauses > 10 s (song list, paused, skipping); Windows plays nothing meanwhile
    idle(11000);
    note_on();
    double b = level(300);
    CHECK(fabs(b - a) < 1.0, "after a 11 s pause (no Windows MIDI) the next note is %.1f dB, was %.1f", b, a);
    note_off(); idle(500);

    // 3) the player pauses > 10 s and a Windows program plays a note on the AWE32 MIDI Synth meanwhile
    idle(11000);
    awe_lock(); awe_midi_byte(0x90); awe_midi_byte(60); awe_midi_byte(100); awe_unlock();
    idle(300);
    awe_lock(); awe_midi_byte(0x80); awe_midi_byte(60); awe_midi_byte(0); awe_unlock();
    idle(200);
    uint32_t to, tb; awe_midi_counts(to, tb);
    CHECK(tb >= 1, "Windows MIDI after a long DOS pause did not get the chip (back %u)", tb);
    note_on();
    double d = level(300);
    CHECK(fabs(d - a) < 1.0, "after Windows used the chip the DOS note is %.1f dB, was %.1f (chip state not given back)", d, a);
    CHECK(ram()[30] == (uint16_t)12000, "the DOS box's sample RAM was overwritten");
    note_off(); idle(500);

    // 4) quick back and forth: notes every 200 ms for 3 s, never mute
    for (int k = 0; k < 15; k++) { note_on(); double l = level(150); CHECK(l > a - 1.0, "quick note %d: %.1f dB", k, l); note_off(); idle(50); }

    // 5) the DOS box closes: the MIDI Synth takes the chip at once, a new box starts clean
    awe_midi_counts(to, tb);
    uint32_t tb0 = tb;
    B->vm = 0; B->vm_gone++;
    idle(100);
    awe_midi_counts(to, tb);
    CHECK(tb == tb0 + 1, "closed DOS box: no take-back (%u -> %u)", tb0, tb);
    awe_midi_counts(to, tb);
    printf("DOS took it %u times, back %u; levels %.1f %.1f %.1f dB\n", to, tb, a, b, d);
    if (fails) { printf("awehand: %d FAILED\n", fails); return 1; }
    printf("awehand: PASS\n");
    return 0;
}
