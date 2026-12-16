/* SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU */
/* sbmodes.c - plays one 1 s tone in each SB16 sample format, the way the SB16 DSP takes them:
 *   C0h mode 00h  8-bit unsigned  440 Hz      C0h mode 10h  8-bit signed    660 Hz
 *   B0h mode 10h 16-bit signed    880 Hz      B0h mode 00h 16-bit unsigned 1100 Hz
 * then the same four as auto-init (C6h/B6h, stopped with DAh/D9h). Record the card and check each tone is a clean sine
 * (a wrong sign or width gives a harsh square-ish wave or noise). SBMODES c000 = print an AC'97 codec's volumes. DJGPP; BLASTER A/D/H are read from the environment. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <pc.h>
#include <dpmi.h>
#include <go32.h>
#include <sys/movedata.h>
#include <unistd.h>

static int SB = 0x220, D8 = 1, D16 = 5;
static unsigned long phys;

static void dsp_w(int v) { int n = 100000; while ((inportb(SB + 0xC) & 0x80) && --n); outportb(SB + 0xC, v); }
static int dsp_r(void) { int n = 100000; while (!(inportb(SB + 0xE) & 0x80) && --n); return n ? inportb(SB + 0xA) : -1; }
static void ack(void) { inportb(SB + 0xE); inportb(SB + 0xF); }

static void dma8(unsigned len, int autoinit)
{
    static const int pg[4] = { 0x87, 0x83, 0x81, 0x82 };
    outportb(0x0A, 4 | D8); outportb(0x0C, 0); outportb(0x0B, (autoinit ? 0x58 : 0x48) | D8);
    outportb(D8 * 2, phys & 0xFF); outportb(D8 * 2, (phys >> 8) & 0xFF); outportb(pg[D8], (phys >> 16) & 0xFF);
    outportb(D8 * 2 + 1, (len - 1) & 0xFF); outportb(D8 * 2 + 1, (len - 1) >> 8); outportb(0x0A, D8);
}
static void dma16(unsigned words, int autoinit)
{
    static const int pg[4] = { 0x8F, 0x8B, 0x89, 0x8A };
    int c = D16 - 4; unsigned long w = (phys >> 1) & 0xFFFF;
    outportb(0xD4, 4 | c); outportb(0xD8, 0); outportb(0xD6, (autoinit ? 0x58 : 0x48) | c);
    outportb(0xC0 + c * 4, w & 0xFF); outportb(0xC0 + c * 4, w >> 8); outportb(pg[c], (phys >> 16) & 0xFE);
    outportb(0xC2 + c * 4, (words - 1) & 0xFF); outportb(0xC2 + c * 4, (words - 1) >> 8); outportb(0xD4, c);
}

int main(int argc, char **argv)
{
    static unsigned char buf[65536];
    const int rate = 22050, n = 22050;
    const char *b = getenv("BLASTER"); int seg, sel, t, a;
    if (b) for (const char *p = b; *p; ++p) {
        if (*p == 'A') SB = (int)strtol(p + 1, 0, 16);
        if (*p == 'D') D8 = p[1] - '0';
        if (*p == 'H') D16 = p[1] - '0';
    }
    if (argc > 1) {   /* SBMODES <AC'97 mixer I/O base, hex>: print the codec's master / headphone / PCM volume registers */
        int nam = (int)strtol(argv[1], 0, 16);
        printf("AC97 master %04x headphone %04x pcm %04x\n", inportw(nam + 2), inportw(nam + 4), inportw(nam + 0x18));
        return 0;
    }
    seg = __dpmi_allocate_dos_memory(8192, &sel);   /* 128 KB: a 64 KB-aligned half fits */
    if (seg < 0) { puts("no DOS memory"); return 1; }
    phys = ((unsigned long)seg << 4); phys = (phys + 0xFFFF) & ~0xFFFFUL;
    outportb(SB + 6, 1); usleep(100); outportb(SB + 6, 0);
    printf("reset %02x\n", dsp_r() & 0xFF);
    dsp_w(0xD1);
    dsp_w(0x41); dsp_w(rate >> 8); dsp_w(rate & 0xFF);
    for (a = 0; a < 2; ++a) for (t = 0; t < 4; ++t) {
        static const int hz[4] = { 440, 660, 880, 1100 };
        int is16 = t >= 2, sgn = t == 1 || t == 2, i;
        for (i = 0; i < n; ++i) {
            double s = sin(2 * M_PI * hz[t] * i / rate) * 0.5;
            if (is16) { int v = (int)(s * 32767); if (!sgn) v += 32768; buf[2 * i] = v & 0xFF; buf[2 * i + 1] = (v >> 8) & 0xFF; }
            else { int v = (int)(s * 127); buf[i] = sgn ? (unsigned char)(signed char)v : (unsigned char)(v + 128); }
        }
        dosmemput(buf, is16 ? 2 * n : n, phys);
        if (is16) dma16(n, a); else dma8(n, a);
        dsp_w(is16 ? (a ? 0xB6 : 0xB0) : (a ? 0xC6 : 0xC0)); dsp_w(sgn ? 0x10 : 0x00);
        dsp_w((n - 1) & 0xFF); dsp_w((n - 1) >> 8);
        usleep(a ? 1500000 : 1200000);
        if (a) dsp_w(is16 ? 0xD9 : 0xDA);
        usleep(300000); ack();
        printf("%s %s %s %d Hz\n", a ? "auto" : "single", is16 ? "16-bit" : "8-bit", sgn ? "signed" : "unsigned", hz[t]);
    }
    __dpmi_free_dos_memory(sel);
    return 0;
}
