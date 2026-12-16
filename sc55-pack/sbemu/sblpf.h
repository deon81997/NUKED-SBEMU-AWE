/* SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU
 * Low-pass for Sound Blaster PCM played at a lower rate than the card's (beta.135-awe.3).
 *
 * A game's 8-11 kHz sound effects (Descent, most HMI / Miles / DOS4GW games) are stretched to the card's 44.1 / 48 kHz
 * by linear interpolation (mixer_speed_lq). That leaves the mirror images of the sound between the game's Nyquist
 * and the card's: 86Box, Descent lasers at 11025 Hz: 8-22 kHz only 21-27 dB under the sound, where a real SB16
 * (its interpolation and output filter; 86Box's sbawe64) is 84 dB under - heard as harsh, "distorted" effects.
 * This filters the resampled frames: 6th-order elliptic, passband to 0.43 x the game's rate (0.5 dB ripple),
 * 60 dB stop (sblpf_tab.h, made by testrig/sblpf/mktab.py). Integer only: Q24 coefficients, 64-bit sums, magnitude
 * truncation (silence decays to exact 0, no limit cycle). State kept across interrupts; rows picked without the FPU.
 * Only the digital SB stream, only while the game's rate is below 0.9 x the card's. SBEMU /VSBLPF:0 = off (as before).
 * Headroom: the filter's ripple overshoots on clipped sound (8-bit effects at full scale, Descent's lasers); clamped
 * at 16 bits that made new junk (images only 36 dB down instead of 68-81). SBEMU's mixer halves the effects anyway
 * (SBEMU_SFX_RATIO 8/16), so SBLPF_Run writes the HALVED result and main.c skips its own halving for that interrupt.
 */
#ifndef SBEMU_SBLPF_H
#define SBEMU_SBLPF_H
#include <stdint.h>
#include "sblpf_tab.h"

typedef struct {
    const int32_t *c;          /* row of SBLPF_Tab, NULL = off */
    int32_t sb_rate, out_rate;
    int32_t s[2][3][4];        /* per channel, per section: x1 x2 y1 y2 */
} SBLPF_State;

/* pick the row for this game rate / card rate; returns 1 if the filter runs */
static inline int SBLPF_Setup(SBLPF_State *f, int32_t sb_rate, int32_t out_rate)
{
    int32_t r;
    if (f->sb_rate == sb_rate && f->out_rate == out_rate) return f->c != 0;
    f->sb_rate = sb_rate; f->out_rate = out_rate;
    for (int i = 0; i < 2; ++i) for (int j = 0; j < 3; ++j) for (int k = 0; k < 4; ++k) f->s[i][j][k] = 0;
    f->c = 0;
    if (sb_rate <= 0 || out_rate <= 0 || sb_rate * 10 >= out_rate * 9) return 0;   /* close to the card's rate: no images */
    r = (int32_t)((int64_t)sb_rate * 430 / out_rate);                                /* cutoff 0.43 x game rate, thousandths */
    if (r < SBLPF_R0) r = SBLPF_R0;
    if (r > SBLPF_R1) r = SBLPF_R1;
    f->c = SBLPF_Tab[(r - SBLPF_R0 + SBLPF_RSTEP / 2) / SBLPF_RSTEP];
    return 1;
}

static inline int32_t SBLPF_Shift(int64_t a)   /* >> Q toward zero */
{
    return a >= 0 ? (int32_t)(a >> SBLPF_Q) : -(int32_t)((-a) >> SBLPF_Q);
}

/* stereo int16 frames in place, written at HALF level (see above); no row (rate close to the card's) = halve only */
static inline void SBLPF_Run(SBLPF_State *f, int16_t *pcm, int frames)
{
    const int32_t *c = f->c;
    if (!c) {
        for (int i = 0; i < 2 * frames; ++i) pcm[i] = (int16_t)(pcm[i] / 2);   /* as l * 8 / 16 in main.c */
        return;
    }
    for (int n = 0; n < frames; ++n) {
        for (int ch = 0; ch < 2; ++ch) {
            int32_t x = pcm[2 * n + ch];
            for (int k = 0; k < 3; ++k) {
                int32_t *s = f->s[ch][k];
                const int32_t *q = c + 5 * k;
                int64_t a = (int64_t)q[0] * x + (int64_t)q[1] * s[0] + (int64_t)q[2] * s[1]
                          - (int64_t)q[3] * s[2] - (int64_t)q[4] * s[3];
                int32_t y = SBLPF_Shift(a);
                s[1] = s[0]; s[0] = x; s[3] = s[2]; s[2] = y;
                x = y;
            }
            x /= 2;                                                     /* toward zero, as l * 8 / 16 */
            pcm[2 * n + ch] = (int16_t)(x > 32767 ? 32767 : x < -32768 ? -32768 : x);
        }
    }
}
#endif
