/* SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU (testrig/opl3latch) */
/* render: EV file -> raw s16. Built once per opl3.c variant (build.sh).
 * usage: render EV OUT.RAW native      -> OPL3_WriteReg + OPL3_Generate4Ch at 49716 Hz, 4 ch
 *        render EV OUT.RAW RATE        -> OPL3_WriteRegBuffered + OPL3_GenerateStream at RATE, 2 ch
 *                                         (the calls sbemu/opl3emu.cpp and win98 synths.cpp make) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "opl3.h"
static opl3_chip chip;
int main(int argc, char **argv)
{
    FILE *f, *o; uint32_t r[2]; int native; uint32_t rate; uint64_t done = 0;
    if (argc < 4) return 1;
    f = fopen(argv[1], "rb"); o = fopen(argv[2], "wb");
    if (!f || !o) return 1;
    native = !strcmp(argv[3], "native");
    rate = native ? 49716 : (uint32_t)atoi(argv[3]);
    memset(&chip, 0, sizeof chip);
    OPL3_Reset(&chip, rate);
    while (fread(r, 4, 2, f) == 2) {
        uint64_t until = native ? r[0] : (uint64_t)r[0] * rate / 49716;
        while (done < until) {
            int16_t b[4 * 256]; uint32_t n = (uint32_t)(until - done), i;
            if (n > 256) n = 256;
            if (native) { for (i = 0; i < n; i++) OPL3_Generate4Ch(&chip, b + 4 * i); fwrite(b, 8, n, o); }
            else { OPL3_GenerateStream(&chip, b, n); fwrite(b, 4, n, o); }
            done += n;
        }
        if (r[1] == 0xFFFFFFFFu) break;
        if (native) OPL3_WriteReg(&chip, (uint16_t)(r[1] & 0x1ff), (uint8_t)(r[1] >> 16));
        else OPL3_WriteRegBuffered(&chip, (uint16_t)(r[1] & 0x1ff), (uint8_t)(r[1] >> 16));
    }
    fclose(o); fclose(f);
    return 0;
}
