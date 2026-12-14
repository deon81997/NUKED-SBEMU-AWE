/* SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU (testrig/opl3latch) */
/* OPLPLAY.EXE EVFILE [seconds]: play a capture.cpp EV file on the OPL3 ports (388h/389h, 38Ah/38Bh) in real time,
 * looping, for the given seconds (default 40) - a steady OPL load for SBDIAG CPU runs (perf86.sh). DJGPP. */
#include <pc.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
static void w(unsigned bank, int r, int v)
{
    unsigned p = bank ? 0x38A : 0x388; int i;
    outportb(p, r); for (i = 0; i < 6; i++) inportb(0x388);
    outportb(p + 1, v); for (i = 0; i < 35; i++) inportb(0x388);
}
int main(int argc, char **argv)
{
    FILE *f; long n, i; uint32_t *ev; double secs = argc > 2 ? atof(argv[2]) : 40.0;
    uclock_t t0, loop0; unsigned long writes = 0, loops = 0;
    if (argc < 2 || !(f = fopen(argv[1], "rb"))) { printf("usage: OPLPLAY EVFILE [seconds]\n"); return 1; }
    fseek(f, 0, SEEK_END); n = ftell(f) / 8; fseek(f, 0, SEEK_SET);
    ev = malloc(n * 8); if (!ev || fread(ev, 8, n, f) != (size_t)n) return 1; fclose(f);
    t0 = uclock();
    for (;;) {
        loop0 = uclock();
        for (i = 0; i < n; i++) {
            uclock_t due = loop0 + (uclock_t)((double)ev[2 * i] * UCLOCKS_PER_SEC / 49716.0);
            while (uclock() < due) if ((double)(uclock() - t0) / UCLOCKS_PER_SEC >= secs) goto done;
            if (ev[2 * i + 1] == 0xFFFFFFFFu) break;
            w(ev[2 * i + 1] >> 8 & 1, ev[2 * i + 1] & 0xFF, ev[2 * i + 1] >> 16 & 0xFF); writes++;
        }
        loops++;
    }
done:
    for (i = 0; i < 9; i++) { w(0, 0xB0 + i, 0); w(1, 0xB0 + i, 0); }
    printf("OPLPLAY %lu writes, %lu loops\n", writes, loops);
    return 0;
}
