/* awemidlog.c - link with awemid (-Wl,--wrap=emu8k_write,--wrap=emu8k_render): logs every register write our MIDI
   player makes as "frame reg ch value" to $AWEMIDLOG (noteregs.py ours). Host test tool only. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
void __real_emu8k_write(int reg, int channel, uint32_t value);
void __real_emu8k_render(int16_t* s, int frames, int rate);
static FILE* lf; static uint32_t fr;
void __wrap_emu8k_write(int reg, int channel, uint32_t value)
{
    if (!lf) { const char* p = getenv("AWEMIDLOG"); lf = fopen(p ? p : "awemid.log", "w"); }
    fprintf(lf, "%u %d %d %X\n", fr, reg, channel, value);
    __real_emu8k_write(reg, channel, value);
}
void __wrap_emu8k_render(int16_t* s, int frames, int rate) { fr += (uint32_t)frames; __real_emu8k_render(s, frames, rate); }
