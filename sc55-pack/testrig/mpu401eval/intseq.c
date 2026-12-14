/* INTSEQ - MPU-401 intelligent-mode test for the mpu401-eval (upstream crazii/SBEMU 6e22117 vs ours). Polling, no IRQ.
 *   INTSEQ [/P:330] [/T:100] [/B:C5] [/D:24] [/N:16] [/W:30]
 * 1 direct: ACh/ADh answers, D0h + note on / running-status note off, DFh + GS SysEx (what Sierra/LucasArts drivers do)
 * 2 seq:    timebase /B, tempo /T, track 1 active, clear counters, start play (0Ah), then answer every F0h request
 *           with /D ticks + note on/off, /N events; measures the tempo from the guest clock (1.000 = right)
 * 3 uart:   FFh, 3Fh, one raw note (UART mode after intelligent mode)
 * Every result line starts with "INTSEQ"; with SBEMU /MCOM:1 the MIDI out shows on COM1 (checked by run.sh).
 * GPL-2.0-or-later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pc.h>
#include <time.h>

static int base = 0x330;
#include <stdarg.h>
static void say(const char* f, ...)         /* screen + C:\INTSEQ.LOG, closed after every line (survives a crash) */
{
    va_list v; FILE* l = fopen("C:\\INTSEQ.LOG", "a");
    va_start(v, f); vprintf(f, v); va_end(v);
    if (l) { va_start(v, f); vfprintf(l, f, v); va_end(v); fclose(l); }
}
static double now_s(void) { return (double)uclock() / UCLOCKS_PER_SEC; }
static int wait_rd(double tmo)          /* next byte from the data port, -1 on timeout */
{
    double end = now_s() + tmo;
    while (now_s() < end) if (!(inportb(base + 1) & 0x80)) return inportb(base);
    return -1;
}
static int wait_wr(void) { double end = now_s() + 0.5; while (now_s() < end) if (!(inportb(base + 1) & 0x40)) return 1; return 0; }
static void dat(int b) { wait_wr(); outportb(base, b); }
static int cmd(int c)                   /* command + its ACK; returns the ACK (FEh) or what came instead */
{
    int r;
    wait_wr(); outportb(base + 1, c);
    r = wait_rd(0.2);
    return r;
}
static int cmd(int c);
static void probe(const char* where)        /* AFh = request tempo: intelligent mode answers ACK + tempo, UART mode ignores it */
{
    int a, v;
    wait_wr(); outportb(base + 1, 0xAF); a = wait_rd(0.2); v = wait_rd(0.2);
    say("INTSEQ probe %-8s ack %02X tempo %02X%s\n", where, a & 0xFF, v & 0xFF, a < 0 ? " (UART mode?)" : "");
}
static int cmd1(int c) { int a = cmd(c); int v = wait_rd(0.2); say("INTSEQ cmd %02X ack %02X data %02X\n", c, a & 0xFF, v & 0xFF); return v; }

int main(int argc, char** argv)
{
    int tempo = 100, tbc = 0xC5, delta = 24, n = 16, w = 30, i, sent = 0, req = 0, a;
    static const int tbs[] = { 48, 72, 96, 120, 144, 168, 192 };
    double t1 = 0, tl = 0, end;
    for (i = 1; i < argc; i++)
    {
        char* s = argv[i];
        if (s[0] != '/' || !s[1] || s[2] != ':') continue;
        switch (s[1] | 32)
        {
        case 'p': base = (int)strtol(s + 3, 0, 16); break;
        case 't': tempo = atoi(s + 3); break;
        case 'b': tbc = (int)strtol(s + 3, 0, 16); break;
        case 'd': delta = atoi(s + 3); break;
        case 'n': n = atoi(s + 3); break;
        case 'w': w = atoi(s + 3); break;
        }
    }
    setvbuf(stdout, 0, _IONBF, 0);
    a = cmd(0xFF); say("INTSEQ reset ack %02X\n", a & 0xFF);
    /* 1 direct */
    probe("reset"); cmd1(0xAC); cmd1(0xAD); probe("version");
    a = cmd(0xD0); dat(0x90); dat(0x40); dat(0x64);
    a = cmd(0xD0); dat(0x40); dat(0x00);                       /* running status: note off as note on vel 0 */
    probe("d0"); a = cmd(0xDF); { static const int sx[] = { 0xF0, 0x41, 0x10, 0x42, 0x12, 0x40, 0x00, 0x7F, 0x00, 0x41, 0xF7 }; for (i = 0; i < 11; i++) dat(sx[i]); }
    say("INTSEQ direct done ack %02X\n", a & 0xFF); probe("sysex");
    /* 2 seq */
    cmd(tbc); probe("tb"); cmd(0xE0); dat(tempo); probe("tempo"); cmd(0xEC); dat(0x01); probe("mask"); cmd(0xB8); probe("b8");
    a = cmd(0x0A); say("INTSEQ play ack %02X\n", a & 0xFF);
    end = now_s() + w;
    while (sent < n && now_s() < end)
    {
        int b;
        if (inportb(base + 1) & 0x80) continue;
        b = inportb(base);
        if (b != 0xF0) { if (b != 0xFE) say("INTSEQ got %02X\n", b); continue; }
        req++;
        if (req == 2) t1 = now_s();
        tl = now_s();
        dat(delta); dat((sent & 1) ? 0x80 : 0x90); dat(0x3C); dat((sent & 1) ? 0x00 : 0x64);
        sent++;
    }
    cmd(0x05);                                                 /* stop: FC + all notes off */
    say("INTSEQ seq requests %d sent %d", req, sent);
    if (req > 3)
    {
        double want = (req - 2) * delta * 60.0 / ((double)tempo * tbs[(tbc - 0xC2) & 7]);
        say(" want %.3f s got %.3f s tempo ratio %.3f", want, tl - t1, want / (tl - t1));
    }
    else say(" (no sequencer)");
    say("\n");
    /* 3 uart */
    a = cmd(0xFF); a = cmd(0x3F); say("INTSEQ uart ack %02X\n", a & 0xFF);
    outportb(base, 0x90); outportb(base, 0x41); outportb(base, 0x64);
    outportb(base + 1, 0xFF);
    say("INTSEQ end %s\n", req > 3 ? "SEQ" : "NOSEQ");
    return 0;
}
