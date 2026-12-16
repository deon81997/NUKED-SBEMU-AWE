/* SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU
 * lpftest IN.raw OUT.raw SBRATE OUTRATE CHUNK [0|1] : 8-bit unsigned stereo at SBRATE -> SBEMU's path (8 -> 16 bit,
 * mixer_speed_lq per CHUNK frames, as main.c) -> sblpf.h (1 = on) or main.c's halving (0) -> int16 stereo OUTRATE (half level). Build: testrig/sblpf/run.sh */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "../../sbemu/sblpf.h"
#define PCM_CV_TYPE_S int16_t
#define max(a,b) ((a)>(b)?(a):(b))
#define assert(x) ((void)0)
#define mpxplay_debugf(...) ((void)0)
/* copy of mpxplay/au_cards/au_base.c mixer_speed_lq (the resampler SBEMU uses) */
static unsigned int mixer_speed_lq(int16_t* dest, unsigned int destsample, const int16_t* source, unsigned int sourcesample, unsigned int channels, unsigned int samplerate, unsigned int newrate)
{
 if(!sourcesample) return 0;
 const unsigned int instep=((samplerate/newrate)<<12) | (((4096*(samplerate%newrate)-1)/(newrate-1))&0xFFF);
 const unsigned int total = sourcesample>>(channels-1);
 const unsigned int inend=total << 12;
 int16_t *pcm; int16_t const* intmp; unsigned int inpos = 0; int16_t* buff = dest;
 pcm = buff; intmp = source;
 do{
  int m1,m2; unsigned int ipi,ch; const int16_t *intmp1,*intmp2;
  ipi = inpos >> 12; m2=inpos&0xFFF; m1=4096-m2; ch=channels; ipi <<= (ch-1);
  intmp1=intmp+ipi; intmp2=ipi < total-ch ? intmp1+ch : intmp1;
  do{ *pcm++= ((*intmp1++)*m1+(*intmp2++)*m2)/4096; }while(--ch);
  inpos+=instep;
  if((unsigned)(pcm - buff) >= destsample) return pcm - buff;
 }while(inpos<inend);
 return pcm - buff;
}
int main(int argc, char **argv)
{
    FILE *fi = fopen(argv[1], "rb"), *fo = fopen(argv[2], "wb");
    int sbr = atoi(argv[3]), outr = atoi(argv[4]), chunk = atoi(argv[5]), on = argc > 6 ? atoi(argv[6]) : 1;
    static SBLPF_State f; uint8_t in[4096 * 2]; int16_t s16[4096 * 2], out[65536];
    size_t n;
    while ((n = fread(in, 2, chunk, fi)) > 0) {
        for (size_t i = 0; i < 2 * n; ++i) s16[i] = (int16_t)((in[i] - 128) << 8);
        int frames = mixer_speed_lq(out, 65536, s16, 2 * n, 2, sbr, outr) / 2;
        if (on) { SBLPF_Setup(&f, sbr, outr); SBLPF_Run(&f, out, frames); }   /* filtered, half level */
        else for (int i = 0; i < 2 * frames; ++i) out[i] = (int16_t)(out[i] * 8 / 16);   /* main.c's l * SBEMU_SFX_RATIO */
        fwrite(out, 4, frames, fo);
    }
    /* silence tail: decays to exact 0? */
    memset(s16, 0, sizeof s16);
    for (int k = 0; k < 400; ++k) { int frames = mixer_speed_lq(out, 65536, s16, 2 * chunk, 2, sbr, outr) / 2; if (on) SBLPF_Run(&f, out, frames); fwrite(out, 4, frames, fo); }
    fprintf(stderr, "state after silence: %d %d %d %d\n", f.s[0][2][2], f.s[0][2][3], f.s[1][2][2], f.s[1][2][3]);
    fclose(fo); return 0;
}
