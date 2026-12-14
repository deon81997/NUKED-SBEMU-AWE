/* hostseq.c - host test of upstream SBEMU's intelligent-mode MPU-401 (crazii/SBEMU 6e22117 sbemu/mpu401.c, DOSBox
 * port). A pretend game drives the sequencer by polling (reset, timebase, tempo, track mask, start play, answer
 * every F0h track request with a timing byte + note on/off); MPU401_Update(N) is called like SBEMU's sound
 * interrupt does (N samples per interrupt). Prints the tempo the notes really come out at vs the one asked for.
 *   build.sh: gcc -O1 -I. hostseq.c -DMPU_SRC='"/tmp/dl/sbemu-up/sbemu/mpu401.c"' -o hostseq
 *   hostseq [RATE N TEMPO TBCMD DELTA]  (no args = the table; TBCMD C2..C8 = timebase 48..192)
 * GPL-2.0-or-later (includes GPL DOSBox-derived code). */
#include <stdio.h>
#include <stdlib.h>
#include MPU_SRC

static long g_now;                       /* sample clock */
static long g_on[4096]; static int g_non;
static int g_last;
static uint32_t fake_uart(uint32_t port, uint32_t val, uint32_t out)
{
    if (!out) return (port & 1) ? 0x80 /* nothing to read, ready */ : 0xFE;
    if (!(port & 1)) { if ((val & 0xF0) == 0x90) g_last = 1; else if (g_last == 1 && g_non < 4096) { g_on[g_non++] = g_now; g_last = 2; } else g_last = 0; }
    return 0;
}
static void cmd(int c) { MPU401_WriteCommand(c); while (!(MPU401_ReadStatus() & 0x80)) MPU401_ReadData(); }
static void cmdd(int c, int d) { cmd(c); MPU401_WriteData(d); }

static double run(int rate, int n, int tempo, int tbcmd, int delta, int notes)
{
    static const int tbs[] = { 48, 72, 96, 120, 144, 168, 192 };
    int sent = 0, i; long end;
    g_now = 0; g_non = 0; g_last = 0;
    MPU401_Init(1, fake_uart); MPU401_SetSampleRate(rate);
    cmd(0xFF); cmd(tbcmd); cmdd(0xE0, tempo); cmdd(0xEC, 0x01); cmd(0xB8); cmd(0x0A);
    end = (long)rate * 600;
    while (g_now < end && g_non < notes)
    {
        while (!(MPU401_ReadStatus() & 0x80))
        {
            int b = (int)MPU401_ReadData();
            if (b == 0xF0)
            {   /* track 1 wants its next event: DELTA ticks, then note on (even) / note off (odd) */
                MPU401_WriteData(delta);
                MPU401_WriteData((sent & 1) ? 0x80 : 0x90); MPU401_WriteData(60); MPU401_WriteData((sent & 1) ? 0 : 100);
                sent++;
            }
        }
        MPU401_Update(n); g_now += n;
#ifdef CATCHUP
        while (!(MPU401_ReadStatus() & 0x80)) { int b = (int)MPU401_ReadData(); if (b == 0xF0) { MPU401_WriteData(delta); MPU401_WriteData((sent & 1) ? 0x80 : 0x90); MPU401_WriteData(60); MPU401_WriteData((sent & 1) ? 0 : 100); sent++; MPU401_Update(0); } }
#endif
    }
    if (g_non < 3) return 0;
    {   /* note-on to note-on = 2*DELTA ticks */
        double want = 2.0 * delta * 60.0 * rate / ((double)tempo * tbs[tbcmd - 0xC2]);
        double got = (double)(g_on[g_non - 1] - g_on[1]) / (g_non - 2);
        (void)i;
        return want / got;      /* 1.00 = right tempo, 0.50 = half speed */
    }
}

int main(int argc, char** argv)
{
    if (argc == 6) { printf("%.3f\n", run(atoi(argv[1]), atoi(argv[2]), atoi(argv[3]), (int)strtol(argv[4], 0, 16), atoi(argv[5]), 40)); return 0; }
    {
        static const int rates[] = { 22050, 44100, 48000 }, ns[] = { 1, 64, 128, 256, 512, 1024 };
        static const int tempos[][2] = { { 100, 0xC5 }, { 120, 0xC8 }, { 150, 0xC8 } };
        int r, t, k;
        printf("tempo achieved / asked (1.000 = right), track delta 24 ticks, rows = samples per sound interrupt\n");
        for (t = 0; t < 3; t++) for (r = 0; r < 3; r++)
        {
            printf("bpm %3d tb %3d rate %5d:", tempos[t][0], tempos[t][1] == 0xC5 ? 120 : 192, rates[r]);
            for (k = 0; k < 6; k++) printf("  N=%-4d %.3f", ns[k], run(rates[r], ns[k], tempos[t][0], tempos[t][1], 24, 40));
            printf("\n");
        }
    }
    return 0;
}
