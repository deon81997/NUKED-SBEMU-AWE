/* emu8k.c - standalone EMU8000 synth engine (AWE32/AWE64).
 *
 * Behaviour follows 86Box's EMU8000 emulation (register map, envelope,
 * LFO and modulation scaling; see REGS.md), reimplemented from scratch in
 * integer arithmetic. Floating point is used only to build tables in
 * emu8k_init(); the per-sample loop is integer only.
 *
 * Reverb and chorus (fx_*): register meanings and parameter scaling are
 * 86Box's (src/sound/snd_emu8k.c, the 86Box/PCem contributors,
 * GPL-2.0-or-later, as this file); the reverb rooms follow its fit to a
 * real AWE32 (see "reverb and chorus" below), in integer arithmetic,
 * programmed by the INIT1-4 / HWCF4-5 values Creative's drivers write.
 *
 * Engine rate: 44100 Hz, 32 voices. Modulation (envelopes, LFOs, targets)
 * is computed every EMU8K_CTRL samples (default 16, 1 = per sample like
 * 86Box); volume slides, pitch and filter apply per sample.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "emu8k.h"
#include "awefx.h"

#ifndef EMU8K_CTRL
#define EMU8K_CTRL 16
#endif
#define BLOCK     64             /* frames per internal render block */
#define PAD       (BLOCK * 4 + 16) /* zero words after ROM/RAM: reads past the end in one block */
#define ADDR_MASK 0xFFFFFFu
#define ENV_MAX   (1 << 21)
#define ATT_MAX   0x1FFFFF

enum { ENV_STOPPED, ENV_DELAY, ENV_ATTACK, ENV_HOLD, ENV_RAMP_DOWN, ENV_RAMP_UP, ENV_SUSTAIN };

typedef struct {
    int     state;
    int32_t delay, hold;        /* remaining samples */
    int32_t attack_inc;         /* amplitude units (1<<21 full) per sample */
    int32_t amp;                /* linear value during attack */
    int32_t db;                 /* vol: attenuation 0..1<<21; mod: 0..1<<21 */
    int32_t sustain, ramp;
} env_t;

typedef struct {
    /* raw registers */
    uint32_t ptrx, psst, csl, ccca, z1, z2;
    uint16_t envvol, dcysusv, envval, dcysus, atkhldv, lfo1val, atkhld, lfo2val;
    uint16_t ip, ifatn, pefe, fmmod, tremfrq, fm2frq2;
    /* oscillator */
    uint32_t pos, frac;         /* 24-bit word address, 16-bit fraction */
    uint32_t loop_start, loop_end;
    uint32_t cur_pitch, pitch_t;
    int32_t  cur_vol, vol_t;
    uint32_t cur_cut, cut_t;
    int      env_on;
    env_t    venv, menv;
    int32_t  init_att, init_filt;
    int32_t  lfo1_delay, lfo2_delay;
    uint32_t lfo1_cnt, lfo2_cnt, lfo1_speed, lfo2_speed;
    int32_t  m_env_pitch, m_env_filt, m_lfo1_pitch, m_lfo1_filt, m_lfo1_trem, m_lfo2_pitch;
    /* filter: direct-form biquad, x in samples, y in samples << 4 */
    int      q;
    int32_t  x1, x2, y1, y2;
    int32_t  pan_l, pan_r;      /* 0..255 */
    int      ctrl_left;         /* samples until the next modulation update */
} voice_t;

typedef struct {
    voice_t  v[32];
    uint16_t *blk[256];         /* 64K-word blocks: 0-7 ROM, 32+ RAM */
    uint16_t *rom, *ram, *empty;
    uint32_t ram_end, ram_alloc_end;
    uint32_t smalr, smarr, smalw, smarw;
    uint16_t smld_buf, smrd_buf;
    uint32_t hwcf4, hwcf5, hwcf6, hwcf7;
    uint16_t hwcf1, hwcf2, hwcf3, id;
    uint16_t init1[32], init2[32], init3[32], init4[32];
    uint16_t wc;
    int      cur_reg, cur_ch, rnd;
    int      ccca_lo_ch;                 /* CCCA low word written, high word not yet (-1 = none): see emu8k_io_write */
    uint16_t ccca_lo;
    /* output resampler */
    int16_t  ob[BLOCK * 2];
    int      ob_len, ob_pos;
    uint32_t rs_phase;
    int16_t  rs_prev[2];
    /* output stage (beta.131-awe.7): 2:1 half-band for 22050 Hz, real-card presence EQ */
    int      o_rate, eq_k, tone_off;
    int16_t  hb[2 * 2 * 39];    /* stereo frames, each written twice (a window never wraps) */
    int      hb_pos;
    int32_t  eq_x[2][2], eq_y[2][2];
    int      ok;
    int      ext;               /* rom/ram belong to the caller (emu8k_init_mem) */
    struct fx_t *fx;            /* reverb + chorus state (calloc) */
    int      fx_off;            /* emu8k_set_fx(0) */
    int32_t  rev_hold, cho_hold; /* samples reverb / chorus still run (their sends seen recently: the tails) */
} emu8k_t;

static emu8k_t E;

/* Settings that live across emu8k_init (AWE Control / AWEUTIL; beta.134-awe.3): power-on effect types, the
 * reverb / chorus return levels (AWEUTIL /R:nnn /C:nnn, Q8: 256 = 100% = as before) and bass / treble (dB). */
static int s_rev_type = 4, s_cho_type = 2;          /* Hall 2, Chorus 3 */
static int32_t s_rev_q = 256, s_cho_q = 256;
static int s_bass, s_treb;
static int32_t s_eq_k[2][5];                        /* low / high shelf at 44.1 kHz, Q28: b0 b1 b2 -a1 -a2 */
static int32_t s_eq_z[2][2][4];                     /* [shelf][ch] x1 x2 y1 y2 */

/* ---- tables (built once) ---- */
static uint32_t t_exp2[4096];            /* 2^(i/4096) in Q16 (65536..131071) */
static uint32_t t_log2[4097];            /* 65536*log2(1+i/4096) */
static int32_t  t_attack[128];           /* attack samples */
static uint16_t t_att[256];              /* IFATN attenuation -> volume target */
static uint32_t t_lfo[256];              /* LFO speed, 16.16 table steps per sample */
static int32_t  t_filt[16][256][3];      /* biquad LPF: b (incl. Q gain), -a1, -a2; Q28 */
static int16_t  t_cubic[1024][4];        /* Catmull-Rom, Q14 */
/* Output presence EQ, measured (beta.131-awe.7, testrig/awe/kitrcmp.py): next to KITR's real AWE32 (Part 20) and
 * AWE64 Gold (Part 15) recordings of the same Duke 3D and Descent music through the games' own drivers, the engine
 * was 2-3 dB low at 2.5-6.3 kHz on all four (1/3-octave long-term spectra; the bands below and the card models agree
 * within ~1 dB). Fit: peaking +2.75 dB at 3.6 kHz, Q 1.2, RBJ biquad; Q12 b0 b1 b2 -a1 -a2 per output rate
 * (32-bit: |samples| < 65536 x the coefficient sum 6.1 x 4096 < 2^31). Off below 20 kHz output (Nyquist < 10k). */
#define EQ_RATES 7
static const int eq_rate[EQ_RATES] = { 8000, 11025, 16000, 22050, 32000, 44100, 48000 };
static int32_t t_eq[EQ_RATES][5];
static uint16_t t_pitch[65536];          /* IP -> pitch (0x4000 = 1.0), as 86Box */
static const int32_t t_filt_att[16] = {  /* DC gain vs Q (86Box), Q16 */
    65536, 61869, 57079, 53269, 49145, 44820, 40877, 34792, 32845, 30653, 28607,
    26392, 24630, 22463, 20487, 18470 };
/* Decay/release step per sample in 1/21845 dB (or octave) units, index =
 * DCYSUS(V) low 7 bits. Values as in 86Box (derived from the Linux AWE
 * driver's decay_time_tbl). */
static const int16_t t_decay[128] = {
       0,    1,    2,    3,    4,    5,    6,    7,    8,    9,   10,   11,   12,   13,   14,   15,
      16,   17,   18,   19,   20,   20,   21,   22,   23,   24,   25,   27,   28,   29,   30,   32,
      33,   34,   36,   38,   39,   41,   43,   45,   49,   51,   53,   55,   58,   60,   63,   66,
      69,   72,   75,   78,   82,   85,   89,   93,   97,  102,  106,  111,  116,  121,  126,  132,
     138,  144,  150,  157,  164,  171,  179,  186,  195,  203,  212,  222,  232,  243,  253,  264,
     276,  288,  301,  315,  328,  342,  358,  374,  390,  406,  425,  444,  466,  485,  506,  528,
     553,  580,  602,  634,  660,  689,  721,  755,  780,  820,  849,  897,  932,  970, 1012, 1057,
    1106, 1160, 1219, 1285, 1321, 1399, 1441, 1534, 1585, 1640, 1698, 1829, 1902, 1981, 2068, 2162 };
static int tables_done;
static int16_t t_sin[4096];                /* chorus LFO, Q15 */
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static void build_tables(void)
{
    int i, q;
    if (tables_done)
        return;
    for (i = 0; i < 4096; i++)
        t_sin[i] = (int16_t) floor(sin(i * M_PI / 2048.0) * 32767.0 + 0.5);
    for (i = 0; i < 4096; i++)
        t_exp2[i] = (uint32_t) (pow(2.0, i / 4096.0) * 65536.0 + 0.5);
    for (i = 0; i <= 4096; i++)
        t_log2[i] = (uint32_t) (log(1.0 + i / 4096.0) / log(2.0) * 65536.0);
    for (i = 0; i < 128; i++) {
        double ms = (i == 0) ? 0 : (i < 32) ? 11878.0 / i : 360.0 * exp((i - 32) / (16.0 / log(0.5)));
        t_attack[i] = (int32_t) (44.1 * ms);
    }
    {
        double o = 65535.0;
        for (i = 0; i < 256; i++) {
            t_att[i] = (uint16_t) o;
            o /= sqrt(1.09018);
        }
        t_att[255] = 0;
    }
    for (i = 0; i < 256; i++)
        t_lfo[i] = (uint32_t) ((0.01 + 0.042 * i) * 65536.0 / 44100.0 * 65536.0);
    for (q = 0; q < 16; q++) {
        double fc = 125.0;
        /* 2-pole resonant LPF (EMU8000 docs): Q 0..15 = 0..22.5 dB peak over
         * Butterworth, DC gain lowered with Q as 86Box's filter_atten. */
        double qlin = pow(10.0, q * 1.5 / 20.0) * 0.7071, g = t_filt_att[q] / 65536.0;
        for (i = 0; i < 256; i++) {
            double w = fc / 44100.0, w0, cs, al, a0;
            if (w > 0.45)
                w = 0.45;
            w0 = 2 * 3.14159265358979 * w;
            cs = cos(w0);
            al = sin(w0) / (2 * qlin);
            a0 = 1 + al;
            t_filt[q][i][0] = (int32_t) ((1 - cs) / 2 / a0 * g * 268435456.0);
            t_filt[q][i][1] = (int32_t) (2 * cs / a0 * 268435456.0);
            t_filt[q][i][2] = (int32_t) (-(1 - al) / a0 * 268435456.0);
            fc *= 1.016378315; /* 86Box: 125 Hz, ~42.66 steps per octave */
        }
    }
    for (q = 0; q < EQ_RATES; q++) {
        double A = pow(10.0, 2.75 / 40.0), w0 = 2 * 3.14159265358979 * 3600.0 / eq_rate[q], al = sin(w0) / (2 * 1.2);
        double a0 = 1 + al / A, k = 4096.0 / a0;
        if (eq_rate[q] < 20000) { t_eq[q][0] = 4096; t_eq[q][1] = t_eq[q][2] = t_eq[q][3] = t_eq[q][4] = 0; continue; }
        t_eq[q][0] = (int32_t) floor((1 + al * A) * k + 0.5);
        t_eq[q][1] = (int32_t) floor(-2 * cos(w0) * k + 0.5);
        t_eq[q][2] = (int32_t) floor((1 - al * A) * k + 0.5);
        t_eq[q][3] = (int32_t) floor(2 * cos(w0) * k + 0.5);
        t_eq[q][4] = (int32_t) floor(-(1 - al / A) * k + 0.5);
    }
    for (i = 0; i < 65536; i++) {
        double p = pow(2.0, (i - 0xE000) / 4096.0) * 16384.0;
        t_pitch[i] = (uint16_t) (i == 0 ? 0 : p > 65535.0 ? 65535 : p);
    }
    for (i = 0; i < 1024; i++) {
        double x = i / 1024.0;
        t_cubic[i][0] = (int16_t) floor((-0.5 * x * x * x + x * x - 0.5 * x) * 16384.0 + 0.5);
        t_cubic[i][1] = (int16_t) floor((1.5 * x * x * x - 2.5 * x * x + 1.0) * 16384.0 + 0.5);
        t_cubic[i][2] = (int16_t) floor((-1.5 * x * x * x + 2.0 * x * x + 0.5 * x) * 16384.0 + 0.5);
        t_cubic[i][3] = (int16_t) floor((0.5 * x * x * x - 0.5 * x * x) * 16384.0 + 0.5);
    }
    tables_done = 1;
}

/* 0xE000 = 0x4000 (no shift), +-0x1000 per octave; 0 = stopped */
#define pitch_of(ip) ((uint32_t) t_pitch[(ip) & 0xFFFF])
/* attenuation 0..0xFFFF (65535 = -96 dB) -> volume 0..65535: 65535*2^(-a/4096) */
static int32_t vol_of(uint32_t a)
{
    uint32_t f = a & 4095, base;
    if (a >= 0xFFFF)
        return 0;
    base = f ? t_exp2[4096 - f] >> 1 : 65535;
    if (base > 65535)
        base = 65535;
    return (int32_t) (base >> (a >> 12));
}
/* linear amplitude 0..65536 -> attenuation 0..65535 (-4096*log2(a/65536)) */
static int32_t amp_to_att(uint32_t a)
{
    int e = 15;
    int32_t r;
    if (a == 0)
        return 65535;
    if (a >= 65535)
        return 0;
    while (!(a & (1u << e)))
        e--;
    r = 65536 - (e * 4096 + (int32_t) ((t_log2[((a << (15 - e)) & 0x7FFF) >> 3] + 8) >> 4));
    return r < 0 ? 0 : r > 65535 ? 65535 : r;
}
/* mod env attack: linear 0..65536 -> log2(1+x)*65536 */
static int32_t hz_to_oct(uint32_t x)
{
    uint32_t i = x >> 4, f = x & 15;
    if (i >= 4096)
        return 65536;
    return (int32_t) ((t_log2[i] * (16 - f) + t_log2[i + 1] * f) >> 4);
}

/* ---- memory ---- */
static inline uint16_t rd(uint32_t a)
{
    a &= ADDR_MASK;
    return E.blk[a >> 16][a & 0xFFFF];
}

void emu8k_ram_write(uint32_t addr, uint16_t w)
{
    addr &= ADDR_MASK;
    if (!E.ram || addr < EMU8K_RAM_START || addr >= 0xFFFFE0)
        return;
    while (addr >= E.ram_end) /* wraps like the card (OpenCP sizes RAM this way) */
        addr -= E.ram_end - EMU8K_RAM_START;
    E.ram[addr - EMU8K_RAM_START] = w;
}

uint16_t emu8k_ram_read(uint32_t addr)
{
    return rd(addr);
}

/* ---- envelopes ---- */
static void env_trigger(env_t *e, uint16_t delayreg, uint16_t atkhld)
{
    e->amp   = 0;
    e->delay = (delayreg & 0x8000) ? 0 : (int32_t) ((0x8000 - (delayreg & 0x7FFF)) << 5);
    e->hold  = 4096 * (0x7F - ((atkhld >> 8) & 0x7F));
    if (e->delay)
        e->state = ENV_DELAY;
    else if (e->attack_inc == 0)
        e->state = ENV_STOPPED;
    else
        e->state = ENV_ATTACK;
}

static void set_attack(env_t *e, uint16_t atkhld)
{
    int32_t s = t_attack[atkhld & 0x7F];
    e->attack_inc = s ? ENV_MAX / s : 0;
}

/* advance volume envelope n samples; returns attenuation (0..1<<21) to add,
 * or -1 = fully muted */
static int32_t venv_step(env_t *e, int n)
{
    switch (e->state) {
    case ENV_DELAY:
        e->delay -= n;
        if (e->delay <= 0) {
            e->delay = 0;
            e->state = ENV_ATTACK;
        }
        return -1;
    case ENV_ATTACK:
        e->amp += e->attack_inc * n;
        if (e->amp >= ENV_MAX) {
            e->amp   = ENV_MAX;
            e->db    = 0;
            e->state = e->hold > 0 ? ENV_HOLD : ENV_RAMP_UP;
        }
        return amp_to_att((uint32_t) e->amp >> 5) << 5;
    case ENV_HOLD:
        e->hold -= n;
        if (e->hold <= 0)
            e->state = ENV_RAMP_UP;
        return e->db;
    case ENV_RAMP_DOWN:
        e->db -= e->ramp * n;
        if (e->db <= e->sustain) {
            e->db    = e->sustain;
            e->state = ENV_SUSTAIN;
        }
        return e->db;
    case ENV_RAMP_UP:
        e->db += e->ramp * n;
        if (e->db >= e->sustain) {
            e->db    = e->sustain;
            e->state = ENV_SUSTAIN;
        }
        return e->db;
    case ENV_SUSTAIN:
        return e->db;
    default:
        return -1;
    }
}

/* modulation envelope: value 0..1<<21 */
static int32_t menv_step(env_t *e, int n)
{
    switch (e->state) {
    case ENV_DELAY:
        e->delay -= n;
        if (e->delay <= 0) {
            e->delay = 0;
            e->state = ENV_ATTACK;
        }
        break;
    case ENV_ATTACK:
        e->amp += e->attack_inc * n;
        if (e->amp >= ENV_MAX) {
            e->amp   = ENV_MAX;
            e->db    = ENV_MAX;
            /* 86Box goes hold -> RAMP_UP (jumps to sustain); the docs say decay */
            e->state = e->hold > 0 ? ENV_HOLD : ENV_RAMP_DOWN;
        } else
            e->db = hz_to_oct((uint32_t) e->amp >> 5) << 5;
        break;
    case ENV_HOLD:
        e->hold -= n;
        if (e->hold <= 0)
            e->state = ENV_RAMP_DOWN;
        break;
    case ENV_RAMP_DOWN:
        e->db -= e->ramp * n;
        if (e->db <= e->sustain) {
            e->db    = e->sustain;
            e->state = ENV_SUSTAIN;
        }
        break;
    case ENV_RAMP_UP:
        e->db += e->ramp * n;
        if (e->db >= e->sustain) {
            e->db    = e->sustain;
            e->state = ENV_SUSTAIN;
        }
        break;
    default:
        break;
    }
    return e->db;
}

static inline int32_t tri(uint32_t cnt) /* LFO triangle, starts at 0 rising, +-32768 */
{
    int32_t d = (int32_t) (((cnt >> 16) + 16384) & 0xFFFF);
    return d >= 32768 ? 98304 - 2 * d : 2 * d - 32768;
}

static int32_t s8scale(int v) /* signed 8-bit amount -> +-0x4000 */
{
    return v < 0 ? v * 0x4000 / 0x80 : v * 0x4000 / 0x7F;
}

/* volume / filter / pitch targets from the envelopes' current values (ve = venv_step, me = menv_step) */
static inline __attribute__((always_inline)) void
mod_targets(const voice_t *v, int32_t ve, int32_t me, int32_t *vol_t, uint32_t *cut_t, uint32_t *pitch_t)
{
    int32_t att = v->init_att, cut = v->init_filt, pitch = v->ip, l1;
    att = ve < 0 ? ATT_MAX : att + ve;
    l1 = tri(v->lfo1_cnt);
    if (v->m_env_pitch)
        pitch += ((me >> 9) * v->m_env_pitch) >> 14;
    if (v->m_lfo1_pitch)
        pitch += (l1 * v->m_lfo1_pitch) >> 17;
    if (v->m_lfo2_pitch)
        pitch += (tri(v->lfo2_cnt) * v->m_lfo2_pitch) >> 17;
    if (v->m_env_filt)
        cut += ((me >> 9) * v->m_env_filt) >> 5;
    if (v->m_lfo1_filt)
        cut += (l1 * v->m_lfo1_filt) >> 9;
    if (v->m_lfo1_trem)
        att += (l1 * v->m_lfo1_trem) >> 11;
    pitch = pitch < 0 ? 0 : pitch > 0xFFFF ? 0xFFFF : pitch;
    att   = att < 0 ? 0 : att > ATT_MAX ? ATT_MAX : att;
    cut   = cut < 0 ? 0 : cut > ATT_MAX ? ATT_MAX : cut;
    *vol_t   = vol_of((uint32_t) att >> 5);
    *cut_t   = (uint32_t) cut >> 5;
    *pitch_t = pitch_of((uint32_t) pitch);
}

static void mod_update(voice_t *v, int n)
{
    int32_t ve, me;
    ve = venv_step(&v->venv, n);
    me = menv_step(&v->menv, n);
    if (v->lfo1_delay > 0) {
        v->lfo1_delay -= n;
        if (v->lfo1_delay < 0)
            v->lfo1_delay = 0;
    } else
        v->lfo1_cnt += v->lfo1_speed * (uint32_t) n;
    if (v->lfo2_delay > 0) {
        v->lfo2_delay -= n;
        if (v->lfo2_delay < 0)
            v->lfo2_delay = 0;
    } else
        v->lfo2_cnt += v->lfo2_speed * (uint32_t) n;
    mod_targets(v, ve, me, &v->vol_t, &v->cut_t, &v->pitch_t);
}

/* VTFT as the chip shows it at this moment: its envelope engine writes the targets every sample, so right after a
 * note-on the volume target is the attack's start (near 0), not the initial attenuation. The SDK drivers (HMI SOS,
 * Apogee) read VTFT to pick the voice to take; a stale value made Descent take other voices than on a real card.
 * Changes nothing (copies of the envelopes). */
static uint32_t vtft_now(const voice_t *v)
{
    env_t ve = v->venv, me = v->menv;
    int32_t vol;
    uint32_t cut, pitch;
    if (!v->env_on)
        return ((uint32_t) v->vol_t << 16) | v->cut_t;
    mod_targets(v, venv_step(&ve, 0), menv_step(&me, 0), &vol, &cut, &pitch);
    return ((uint32_t) vol << 16) | cut;
}

static void lfo_reset(voice_t *v)
{
    v->lfo1_cnt   = 0;
    v->lfo2_cnt   = 0;
    v->lfo1_delay = (v->lfo1val & 0x8000) ? 0 : (int32_t) ((0x8000 - (v->lfo1val & 0x7FFF)) << 5);
    v->lfo2_delay = (v->lfo2val & 0x8000) ? 0 : (int32_t) ((0x8000 - (v->lfo2val & 0x7FFF)) << 5);
}

/* ---- reverb and chorus ----
 * Measured on a real AWE32 (86Box's snd_emu8k.c "AWE32Emu" fit, 86Box master 2026-12, from the card's line out:
 * ticks, noise bursts, held tones; GPL-2.0-or-later) and checked here against KITR's AWE32 + AWE64 Gold recordings of
 * Duke 3D and Descent (testrig/awe/revfit.py, handoff/pending/awe-reverb.md). Integer only (fx_reg runs in the port
 * trap; fx_run in the render).
 * Reverb: the chip has no preset register - Creative's drivers write one of 8 sets of 28 INIT words (awefx.h); the set
 * is recognised (>= 24 of 28 words) and selects a stereo room: 17 early-reflection taps (the right channel 0.3-1 ms
 * earlier) + 8 low-passed feedback combs and 4 allpasses per channel (right lines 23 samples longer: a decorrelated,
 * wide tail), fitted per preset (decay 1.5-1.9 s, flat 200 Hz - 4 kHz, only the top damped). Delay / Panning Delay are
 * echo trains (117 / 236 ms). The rooms run at 22.05 kHz (cost). Chorus: unchanged (86Box's earlier model: sine LFO,
 * two lines): KITR's recordings cannot tell it from the measured one (pending note: open item). */
#define CHO_SIZE  16384                     /* chorus delay line, samples (power of 2) */
#define ECHO_SIZE 16384
#define ER_SIZE   2048                      /* early-reflection history at 22.05 kHz (taps <= 1136) */
#define FX_HOLD   (44100 * 4)               /* keep running this long after the last send (tails) */
#define RV_CLAMP  131071                    /* reverb input clamp, 4x full scale: Q12 products stay in 32 bits */
typedef struct { int32_t *b; int len, pos; int32_t st; } rvline_t;
/* per preset (Room 1-3, Hall 1-2, Plate): comb feedback (0.7 + 0.28 size) and damping Q12, output gain Q8, early
 * reflections gain (folded into er_w, Q10); 86Box emu8k_rv_room / emu8k_rv_er_gain */
static const int16_t rv_fb[6] = { 3570, 3536, 3609, 3661, 3638, 3663 };
static const int16_t rv_damp[6] = { 74, 131, 49, 147, 98, 164 };   /* 86Box's d x 0.4: the same loss per pass at 2-8 kHz at 22.05 kHz (d^2 keeps the time constant: HF T20 +20 %) */
static const int16_t rv_og[6] = { 89, 150, 159, 217, 253, 233 };
/* combs / allpasses run at 22.05 kHz (half the cost; the card's tail is damped above 8 kHz anyway): 86Box's lengths
 * (1116..1617, 556..225; right +23) halved */
static const int16_t rv_comb[2][8] = { { 558, 594, 638, 678, 711, 746, 778, 808 }, { 570, 606, 650, 690, 722, 757, 790, 820 } };
static const int16_t rv_ap[2][4] = { { 278, 220, 170, 112 }, { 290, 232, 182, 124 } };
/* early reflections: 17 taps (L, R delays in 22.05 kHz samples: 86Box's halved), weights Q10 (86Box emu8k_rv_er_tap / _w), x the preset's gain
 * Q12 (emu8k_rv_er_gain) once per sample; unrolled with constant offsets (a tap loop cost 7 instructions per tap) */
#define ER_W(h, a, b, c, d, e, f_, g, i, j, k, l, m, n, o, p, q, r) ((h)[-(a)] * 464 + (h)[-(b)] * 333 + (h)[-(c)] * 344 \
    + (h)[-(d)] * 197 + (h)[-(e)] * 171 + (h)[-(f_)] * 427 + (h)[-(g)] * 125 + (h)[-(i)] * 220 + (h)[-(j)] * 332 \
    + (h)[-(k)] * 134 + (h)[-(l)] * 171 + (h)[-(m)] * 192 + (h)[-(n)] * 130 + (h)[-(o)] * 194 + (h)[-(p)] * 107 \
    + (h)[-(q)] * 97 + (h)[-(r)] * 86)
#define ER_L(h) ER_W(h, 28, 125, 164, 216, 298, 351, 389, 515, 568, 694, 746, 785, 823, 964, 1002, 1098, 1136)
#define ER_R(h) ER_W(h, 22, 110, 154, 198, 286, 331, 375, 507, 551, 684, 728, 772, 816, 948, 992, 1080, 1124)
static const int16_t rv_er_g[6] = { 2617, 1708, 1675, 1671, 1327, 1782 };
/* echo presets 6 (Delay) / 7 (Panning Delay): period, first echo L/R (samples), feedback Q12, gain L/R Q12 */
static const int32_t rv_echo[2][6] = { { 5149, 5060, 4906, 1769, 3871, 3871 }, { 10408, 5094, 10187, 1282, 3748, 2032 } };

typedef struct fx_t {
    rvline_t comb[2][8], ap[2][4];
    int32_t  er[2 * ER_SIZE], er_pos;            /* early-reflection history, mirrored */
    int32_t  ex[ECHO_SIZE], ez[ECHO_SIZE], e_pos;
    int      preset, dirty;                      /* 0-7, -1 = none yet; INIT words changed */
    int      ph;                                 /* 22.05 kHz room: 1 = one input sample waiting */
    int32_t  px, pe, ylast[2];                   /* that sample, the pre-emphasis' last input, last room outputs */
    int32_t  cfb, central, depth;                /* chorus: feedback 0..255, delay, LFO depth (samples) */
    int32_t  right16;                            /* right channel extra delay, 16.16 samples */
    uint32_t lfo, lfo_inc;                       /* phase, 2^32 = one period */
    int      w;
    int32_t  cl[CHO_SIZE], cr[CHO_SIZE];
    int32_t  mem[];                              /* comb/allpass lines */
} fx_t;

/* x * c >> 12 rounded toward zero: a decaying loop reaches exact 0 (truncation leaves a DC limit cycle on silence) */
static inline int32_t mulz(int32_t x, int32_t c) { int32_t p = x * c; return (p + ((p >> 31) & 4095)) >> 12; }

static void fx_reset(fx_t *f)
{
    int32_t *m = f->mem;
    int c, i;
    for (c = 0; c < 2; c++) {
        for (i = 0; i < 8; i++) { f->comb[c][i].b = m; f->comb[c][i].len = rv_comb[c][i]; m += rv_comb[c][i]; }
        for (i = 0; i < 4; i++) { f->ap[c][i].b = m; f->ap[c][i].len = rv_ap[c][i]; m += rv_ap[c][i]; }
    }
    f->preset = -1; f->dirty = 1;
}
#define FX_MEM 12724                        /* sum of rv_comb + rv_ap */

static fx_t *fx_new(void)
{
    fx_t *f = (fx_t *) calloc(1, sizeof(fx_t) + FX_MEM * sizeof(int32_t));
    if (f) fx_reset(f);
    return f;
}

/* INIT1-4 writes (effect registers per "channel" index): ignored while INIT1[0] is 03FFh (the first two passes of the
 * init sequence). Reverb: only marks the program for fx_decode (render side). */
static void fx_reg(int reg, int ch, uint16_t w)
{
    fx_t *f = E.fx;
    if (!f || E.init1[0] == 0x03FF) return;
    f->dirty = 1;
    if (reg == EMU8K_INIT3) {
        if (ch == 0x09) f->cfb = w & 0xFF;
        else if (ch == 0x0C) f->central = w & 0x1FFF;
    } else if (reg == EMU8K_INIT4 && ch == 0x03) f->depth = ((w & 0xFF) * f->central) >> 8;
}

static void fx_hwcf(void)
{
    fx_t *f = E.fx;
    if (!f || E.init1[0] == 0x03FF) return;
    f->right16 = (int32_t) ((E.hwcf4 & 0x1FFFFF) << 8);                      /* 1/256 sample units */
    f->lfo_inc = (uint32_t) (((uint64_t) E.hwcf5 << 32) / 44100000u);   /* milli-Hz; integer (port trap: no FPU use) */
}

/* which of Creative's 8 programs the INIT words hold (>= 24 of 28 words; else the last one stays) */
static void fx_decode(fx_t *f)
{
    static const uint16_t *arr[5];
    int p, i, best = -1, hits_best = 0;
    arr[1] = E.init1; arr[2] = E.init2; arr[3] = E.init3; arr[4] = E.init4;
    f->dirty = 0;
    for (p = 0; p < 8; p++) {
        int hits = 0;
        for (i = 0; i < 28; i++) hits += arr[reverb_cmd[i][0]][reverb_cmd[i][1]] == reverb_parm[p][i];
        if (hits > hits_best) { hits_best = hits; best = p; }
    }
    if (hits_best < 24) { if (f->preset < 0) best = 4; else return; }   /* Hall 2, the drivers' default */
    if (best != f->preset) {
        if ((best >= 6) != (f->preset >= 6) || best >= 6) { memset(f->ex, 0, sizeof f->ex); memset(f->ez, 0, sizeof f->ez); f->e_pos = 0; }
        f->preset = best;
    }
}

static inline int32_t cho_tap(const int32_t *b, int32_t p16)
{
    int i;
    i = (p16 >> 16) & (CHO_SIZE - 1);   /* two's complement: a negative position wraps by itself */
    return b[i] + (((b[(i + 1) & (CHO_SIZE - 1)] - b[i]) * ((p16 >> 8) & 0xFF)) >> 8);   /* 1/256 sample steps */
}

static int32_t lfo_off(fx_t *f, uint32_t ph)           /* chorus LFO offset, 16.16 samples */
{
    int32_t s0 = t_sin[ph >> 20], s1 = t_sin[((ph >> 20) + 1) & 4095];
    return (s0 + (int32_t) (((int64_t) (s1 - s0) * ((ph >> 4) & 0xFFFF)) >> 16)) * f->depth * 2;
}

/* one channel of a room: 8 damped combs (Q12 feedback, input scaled by 1 - fb: DC gain 1) and 4 allpasses (0.5).
 * Every line is longer than a block: at most two runs without a wrap check (as the old comb_blk). The damping
 * truncates (a stuck -1 there feeds back as 0: mulz), the feedback rounds toward zero. */
/* one comb / allpass over r samples of a line without wrapping (the callers split a block at the wrap: n <= every len) */
#define COMB_RUN(B, X, A, R) do { int32_t *b_ = (B), *e_ = b_ + (R), *a_ = (A); const int32_t *x_ = (X); \
        do { int32_t o_ = *b_; st = o_ + (((st - o_) * d) >> 12);   /* one-pole low-pass in the loop */ \
             *b_++ = *x_++ + mulz(st, fb); *a_++ += o_; } while (b_ < e_); } while (0)
#define AP_RUN(B, A, R) do { int32_t *b_ = (B), *e_ = b_ + (R), *a_ = (A); \
        do { int32_t bo_ = *b_, v_ = *a_; *b_++ = v_ + bo_ / 2; *a_++ = bo_ - v_; } while (b_ < e_); } while (0)
#define AP_RUN8(B, A, R) do { int32_t *b_ = (B), *e_ = b_ + (R), *a_ = (A); \
        do { int32_t bo_ = *b_, v_ = *a_ / 8; *b_++ = v_ + bo_ / 2; *a_++ = bo_ - v_; } while (b_ < e_); } while (0)

static void room_blk(fx_t *f, int c, const int32_t *in, int32_t *acc, int n)
{
    const int32_t fb = rv_fb[f->preset], d = rv_damp[f->preset];
    int k;
    if (n <= 0) return;
    memset(acc, 0, sizeof(int32_t) * n);
    for (k = 0; k < 8; k++) {                           /* 8 damped combs, summed */
        rvline_t *l = &f->comb[c][k];
        int32_t st = l->st, r = l->len - l->pos;
        if (r > n) { COMB_RUN(l->b + l->pos, in, acc, n); l->pos += n; }
        else { COMB_RUN(l->b + l->pos, in, acc, r); if (n > r) COMB_RUN(l->b, in + r, acc + r, n - r); l->pos = n - r; }
        l->st = st;
    }
    for (k = 0; k < 4; k++) {                           /* 4 allpasses in series; the first also takes the average (/8) */
        rvline_t *l = &f->ap[c][k];
        int32_t r = l->len - l->pos;
        if (r > n) r = n;
        if (k == 0) { AP_RUN8(l->b + l->pos, acc, r); if (n > r) AP_RUN8(l->b, acc + r, n - r); }
        else { AP_RUN(l->b + l->pos, acc, r); if (n > r) AP_RUN(l->b, acc + r, n - r); }
        l->pos += n; if (l->pos >= l->len) l->pos -= l->len;
    }
}

/* rv / cv: mono reverb and chorus sends for n (<= BLOCK) samples; the wet signal is added to mix */
static void fx_run(fx_t *f, const int32_t *rv, const int32_t *cv, int32_t *mix, int n, int do_rev, int do_cho)
{
    int32_t h[BLOCK / 2 + 1], o[2][BLOCK / 2 + 1], o0, o1, step, base0;
    int i, w, c, m;
    if (f->dirty) fx_decode(f);
    if (!do_rev) goto chorus;
    if (f->preset >= 6) {                               /* echo train: z(t) = fb (x(t - per) + z(t - per)) */
        const int32_t *e = rv_echo[f->preset - 6];
        int32_t p = f->e_pos;
        for (i = 0; i < n; i++) {
            int32_t old = (p - e[0]) & (ECHO_SIZE - 1), p0 = (p - e[1]) & (ECHO_SIZE - 1), p1 = (p - e[2]) & (ECHO_SIZE - 1);
            f->ez[p] = mulz(f->ex[old] + f->ez[old], e[3]);
            f->ex[p] = rv[i] > RV_CLAMP ? RV_CLAMP : rv[i] < -RV_CLAMP ? -RV_CLAMP : rv[i];
            o0 = mulz(f->ex[p0] + f->ez[p0], e[4]); o1 = mulz(f->ex[p1] + f->ez[p1], e[5]);
            if (s_rev_q != 256) { o0 = (o0 * s_rev_q) >> 8; o1 = (o1 * s_rev_q) >> 8; }
            mix[2 * i] += o0; mix[2 * i + 1] += o1;
            p = (p + 1) & (ECHO_SIZE - 1);
        }
        f->e_pos = p;
        goto chorus;
    }
    /* the room and the early reflections run at 22.05 kHz: pre-emphasis x + 0.75 (x - x[-1]) (the 2:1 average and the
       [.5 1 .5] interpolation lose 4.5 dB at 8 kHz; with it the octave bands stay within 0.7 dB of the 44.1 kHz room to
       8 kHz: test/fxspec.py), averaged in pairs */
    {
        int32_t pe = f->pe, px = f->px, ph = f->ph, e;
        for (i = m = 0; i < n; i++) {
            int32_t x = rv[i] > RV_CLAMP ? RV_CLAMP : rv[i] < -RV_CLAMP ? -RV_CLAMP : rv[i];
            e = x + ((x - pe) * 3) / 4; pe = x;
            if (ph) h[m++] = (px + e) / 2; else px = e;
            ph ^= 1;
        }
        f->pe = pe; f->px = px;
    }
    for (i = 0; i < m; i++) {                           /* early-reflection history: written twice, read unmasked */
        int32_t p = (f->er_pos + i) & (ER_SIZE - 1);
        f->er[p] = f->er[p + ER_SIZE] = h[i];
        h[i] = mulz(h[i], 4096 - rv_fb[f->preset]);     /* room input: x (1 - fb), comb DC gain 1 */
    }
    for (c = 0; c < 2; c++) {
        const int32_t og = rv_og[f->preset], eg = rv_er_g[f->preset], *hp = f->er + f->er_pos + ER_SIZE;
        int32_t *oc = o[c], k;
        room_blk(f, c, h, oc, m);
        if (c) for (k = 0; k < m; k++) oc[k] = ((oc[k] * og) >> 8) + (((ER_R(hp + k) / 1024) * eg) >> 12);
        else for (k = 0; k < m; k++) oc[k] = ((oc[k] * og) >> 8) + (((ER_L(hp + k) / 1024) * eg) >> 12);
    }   /* ER sum <= 2^19: x Q12 gain fits */
    {   /* back to 44.1 kHz: [.5 1 .5]; L, R apart (mixing them for less width: Duke L/R corr 0.76 -> 0.88, cards 0.74) */
        int32_t yl = f->ylast[0], yr = f->ylast[1], ph = f->ph, k = 0, q = s_rev_q;
        for (i = 0; i < n; i++) {
            int32_t a = yl, b = yr;
            if (ph) { a = (yl + o[0][k]) / 2; b = (yr + o[1][k]) / 2; yl = o[0][k]; yr = o[1][k]; k++; }
            ph ^= 1;
            if (q != 256) { a = (a * q) >> 8; b = (b * q) >> 8; }   /* /R level: the return only */
            mix[2 * i] += a; mix[2 * i + 1] += b;
        }
        f->ylast[0] = yl; f->ylast[1] = yr;
    }
    f->er_pos = (f->er_pos + m) & (ER_SIZE - 1);
    f->ph ^= n & 1;
chorus:
    if (!do_cho) return;
    /* chorus: two taps around the central delay moved by a sine LFO (linear over the block), the right one
       later by HWCF4; feedback into both lines */
    o0 = lfo_off(f, f->lfo);
    f->lfo += f->lfo_inc * (uint32_t) n;
    o1 = lfo_off(f, f->lfo);
    step = (o1 - o0) / n;
    w = f->w;
    base0 = (f->central << 16) + o0;
    for (i = 0; i < n; i++) {
        int32_t p = (w << 16) - base0 - step * i, l = cho_tap(f->cl, p), r = f->right16 ? cho_tap(f->cr, p - f->right16) : cho_tap(f->cr, p);
        f->cl[w] = cv[i] + ((l * f->cfb) >> 8);
        f->cr[w] = cv[i] + ((r * f->cfb) >> 8);
        w = (w + 1) & (CHO_SIZE - 1);
        if (s_cho_q != 256) { l = (l * s_cho_q) >> 8; r = (r * s_cho_q) >> 8; }   /* /C level: the return only */
        mix[2 * i] += l;
        mix[2 * i + 1] += r;
    }
    f->w = w;
}

/* ---- render ---- */
static inline int32_t mul14(int32_t a, int32_t b)
{
    return (int32_t) (((int64_t) a * b) >> 14);
}

#ifndef EMU8K_LINEAR
#define EMU8K_LINEAR 0 /* 1 = linear instead of 4-point interpolation (faster) */
#endif

/* Inner loop for m samples. pitch/cut/vol hold the "current" registers:
 * the first sample uses them, after it pitch/cut jump to their targets and
 * the volume slides 0x400 per sample (as 86Box). FILT is a constant 0/1.
 * mem = sample memory with mem[pos] valid for the whole run (checked by
 * the caller), or NULL for the slow per-word lookup. */
static inline __attribute__((always_inline)) void
voice_run(voice_t *v, int32_t *mix, int32_t *rv, int32_t *cv, const uint16_t *mem, int m, const int FILT, const int FX)
{
    uint32_t pos = v->pos, frac = v->frac, pitch = v->cur_pitch, pt = v->pitch_t;
    uint32_t le = v->loop_end, span = v->loop_end - v->loop_start;
    int32_t vol = v->cur_vol, vt = v->vol_t, gl, gr;
    int32_t x1 = v->x1, x2 = v->x2, y1 = v->y1, y2 = v->y2;
    const int32_t *k = t_filt[v->q][v->cur_cut >> 8], *kt = t_filt[v->q][v->cut_t >> 8];
    /* effect sends (FX): mono, after volume, before pan - PTRX bits 15-8 reverb, CSL bits 31-24 chorus */
    const int32_t rs = (int32_t) ((v->ptrx >> 8) & 0xFF), cs = (int32_t) (v->csl >> 24);
    int32_t grv = 0, gcv = 0;
    gl = (vol * v->pan_l) >> 9;
    gr = (vol * v->pan_r) >> 9;
    if (FX) { grv = (vol * rs) >> 8; gcv = (vol * cs) >> 8; }
    while (m-- > 0) {
        if (vol) {
            int32_t d;
#if EMU8K_LINEAR
            int32_t s1, s2;
            if (mem) { s1 = (int16_t) mem[pos + 1]; s2 = (int16_t) mem[pos + 2]; }
            else { s1 = (int16_t) rd(pos + 1); s2 = (int16_t) rd(pos + 2); }
            d = s1 + (((s2 - s1) * (int32_t) (frac >> 1)) >> 15);
#else
            const int16_t *c = t_cubic[frac >> 6];
            if (mem) {
                const uint16_t *p = mem + pos;
                d = ((int16_t) p[0] * c[0] + (int16_t) p[1] * c[1] + (int16_t) p[2] * c[2] +
                     (int16_t) p[3] * c[3]) >> 14;
            } else
                d = ((int16_t) rd(pos) * c[0] + (int16_t) rd(pos + 1) * c[1] +
                     (int16_t) rd(pos + 2) * c[2] + (int16_t) rd(pos + 3) * c[3]) >> 14;
#endif
            if (FILT) {
                int32_t y = (int32_t) (((int64_t) k[0] * ((d + 2 * x1 + x2) * 16) + (int64_t) k[1] * y1 +
                                        (int64_t) k[2] * y2) >> 28);
                x2 = x1; x1 = d; y2 = y1; y1 = y;
                d = y >> 4;
                if (d > 32767) d = 32767; else if (d < -32768) d = -32768;
            }
            mix[0] += (d * gl) >> 15;
            mix[1] += (d * gr) >> 15;
            if (FX) {
                rv[0] += (d * grv) >> 16;
                cv[0] += (d * gcv) >> 16;
            }
        }
        mix += 2;
        if (FX) { rv++; cv++; }
        frac += pitch << 2;
        pos = (pos + (frac >> 16)) & ADDR_MASK;
        frac &= 0xFFFF;
        if (pos >= le)
            pos = (pos - span) & ADDR_MASK;
        pitch = pt;
        k = kt;
        if (vol != vt) {
            if (vol < vt) { vol += 0x400; if (vol > vt) vol = vt; }
            else { vol -= 0x400; if (vol < vt) vol = vt; }
            gl = (vol * v->pan_l) >> 9;
            gr = (vol * v->pan_r) >> 9;
            if (FX) { grv = (vol * rs) >> 8; gcv = (vol * cs) >> 8; }
        }
    }
    v->pos = pos; v->frac = frac; v->cur_pitch = pitch; v->cur_vol = vol;
    v->cur_cut = v->cut_t; v->x1 = x1; v->x2 = x2; v->y1 = y1; v->y2 = y2;
}

/* Sample memory such that mem[a] is valid for every word this run can read
 * (positions grow by < 4 words per sample, loops wrap back to loop_start;
 * PAD zero words follow each region), or NULL for the per-word lookup. */
static const uint16_t *mem_for(const voice_t *v, int m)
{
    uint32_t pos = v->pos, lo, hi;
    const uint16_t *base;
    if (pos < 0x80000) {
        lo = 0; hi = 0x80000; base = E.rom;
    } else if (E.ram && pos >= EMU8K_RAM_START && pos < E.ram_alloc_end) {
        lo = EMU8K_RAM_START; hi = E.ram_alloc_end; base = E.ram;
    } else
        return NULL;
    if (v->loop_end < v->loop_start)
        return NULL;
    if (v->loop_start < lo && v->loop_end <= pos + (uint32_t) m * 4 + 4)
        return NULL; /* a wrap could leave the region */
    (void) hi;
    return base - lo;
}

static void advance_only(voice_t *v, int n)
{
    uint32_t f = v->frac + (v->cur_pitch << 2) + (v->pitch_t << 2) * (uint32_t) (n - 1);
    v->pos = (v->pos + (f >> 16)) & ADDR_MASK;
    v->frac = f & 0xFFFF;
    if (v->loop_end > v->loop_start && v->pos >= v->loop_end)
        v->pos = v->loop_start + (v->pos - v->loop_end) % (v->loop_end - v->loop_start);
    v->cur_pitch = v->pitch_t;
    v->cur_cut = v->cut_t;
    if (v->cur_vol != v->vol_t) {
        int32_t d = v->vol_t - v->cur_vol, s = 0x400 * n;
        v->cur_vol = (d > s) ? v->cur_vol + s : (d < -s) ? v->cur_vol - s : v->vol_t;
    }
}

/* fx = 1: this voice adds its own effect sends to rv / cv (more voices with different sends than send groups) */
static void render_voice(voice_t *v, int32_t *mix, int32_t *rv, int32_t *cv, int n, int fx)
{
    int out = (E.hwcf3 & 4) && !(v->ccca & 0x04000000);
    while (n > 0) {
        int m = n;
        if (v->env_on) {
            if (v->ctrl_left <= 0) {
                v->ctrl_left = EMU8K_CTRL;
                mod_update(v, EMU8K_CTRL);
            }
            if (m > v->ctrl_left)
                m = v->ctrl_left;
            v->ctrl_left -= m;
        }
        if (!out || (!v->cur_vol && !v->vol_t))
            advance_only(v, m);
        else {
            const uint16_t *mem = mem_for(v, m);
            int filt = v->q || v->cut_t != 0xFFFF || v->cur_cut != 0xFFFF;
            if (fx) {
                if (filt) voice_run(v, mix, rv, cv, mem, m, 1, 1);
                else voice_run(v, mix, rv, cv, mem, m, 0, 1);
            } else if (filt)
                voice_run(v, mix, NULL, NULL, mem, m, 1, 0);
            else
                voice_run(v, mix, NULL, NULL, mem, m, 0, 0);
        }
        mix += 2 * m;
        if (fx) { rv += m; cv += m; }
        n -= m;
    }
}

/* Reverb + chorus over the block's sends; runs while any voice sends and FX_HOLD samples after (the tails) */
static void fx_process(int32_t *mix, const int32_t *rv, const int32_t *cv, int n)
{
    if (!E.fx || E.fx_off || (E.rev_hold <= 0 && E.cho_hold <= 0))
        return;
    fx_run(E.fx, rv, cv, mix, n, E.rev_hold > 0 && s_rev_q, E.cho_hold > 0 && s_cho_q);   /* level 0 = not run */
    E.rev_hold -= n;
    E.cho_hold -= n;
}

/* Voices with the same (reverb, chorus) send levels share a stereo sub-mix; the mono send is taken from it once per
 * sample (L + R = the voice before pan), not per voice: MIDI drivers set the sends per channel, so a song has a few. */
/* Bass / treble (AWE Control "Bass Level" / "Treble Level", -12..+12 dB): RBJ shelves at 44.1 kHz, low 150 Hz,
 * high 6 kHz (S = 1), Q28 coefficients (Q14 moved the 150 Hz poles: +9 dB for +12), 64-bit products; only runs when one of them is not 0 dB (no cost by default). */
static void shelf_run(int32_t *mix, int n)
{
    int s, ch, i;
    for (s = 0; s < 2; s++) {
        const int32_t *k = s_eq_k[s];
        if (!(s ? s_treb : s_bass)) continue;
        for (ch = 0; ch < 2; ch++) {
            int32_t *z = s_eq_z[s][ch], *p = mix + ch;
            for (i = 0; i < n; i++, p += 2) {   /* state in Q8: integer state + 150 Hz poles = 2 dB off */
                int32_t x = *p * 256, y;
                int64_t a = (int64_t) k[0] * x + (int64_t) k[1] * z[0] + (int64_t) k[2] * z[1] + (int64_t) k[3] * z[2] + (int64_t) k[4] * z[3];
                y = (int32_t) ((a + ((a >> 63) & 0xFFFFFFF)) >> 28);   /* toward zero: silence decays to 0 */
                z[1] = z[0]; z[0] = x; z[3] = z[2]; z[2] = y;
                *p = (y + ((y >> 31) & 255)) >> 8;
            }
        }
    }
}

#define FX_GROUPS 8
static int32_t g_mix[BLOCK * 2], g_rv[BLOCK], g_cv[BLOCK], g_sub[FX_GROUPS][BLOCK * 2];

static void render_block(int16_t *dst, int n)
{
    int32_t *mix = g_mix, *rv = g_rv, *cv = g_cv;
    uint16_t gkey[FX_GROUPS];
    int i, c, g, ng = 0, fx = E.fx && !E.fx_off, solo = 0;
    memset(mix, 0, sizeof(int32_t) * 2 * n);
    for (c = 0; c < 32; c++) {
        voice_t *v = &E.v[c];
        uint16_t key;
        if (!v->cur_vol && !v->vol_t &&
            (!v->env_on || v->venv.state == ENV_STOPPED ||
             (v->venv.state == ENV_SUSTAIN && v->venv.db >= ENV_MAX))) {
            advance_only(v, n); /* silent or fully released: oscillator only */
            continue;
        }
        key = (uint16_t) ((v->ptrx & 0xFF00) | (v->csl >> 24));
        if (!fx || !key) { render_voice(v, mix, NULL, NULL, n, 0); continue; }
        for (g = 0; g < ng && gkey[g] != key; g++) ;
        if (g == ng && ng < FX_GROUPS) { gkey[ng++] = key; memset(g_sub[g], 0, sizeof(int32_t) * 2 * n); }
        if (g < ng) render_voice(v, g_sub[g], NULL, NULL, n, 0);
        else {      /* more distinct sends than groups: this voice sends by itself */
            if (!solo) { memset(rv, 0, sizeof(int32_t) * n); memset(cv, 0, sizeof(int32_t) * n); solo = 1; }
            render_voice(v, mix, rv, cv, n, 1);
        }
    }
    if (ng || solo) {
        if (!solo) { memset(rv, 0, sizeof(int32_t) * n); memset(cv, 0, sizeof(int32_t) * n); }
        for (g = 0; g < ng; g++) {
            const int32_t *b = g_sub[g];
            const int32_t rs = (gkey[g] >> 8) * 257, cs = (gkey[g] & 0xFF) * 257;   /* /255 of (L + R), Q16 */
            for (i = 0; i < n; i++) {
                int32_t l = b[2 * i], r = b[2 * i + 1], m = l + r;
                mix[2 * i] += l;
                mix[2 * i + 1] += r;
                rv[i] += (int32_t) (((int64_t) m * rs) >> 16);
                cv[i] += (int32_t) (((int64_t) m * cs) >> 16);
            }
            if (rs) E.rev_hold = FX_HOLD;
            if (cs) E.cho_hold = FX_HOLD;
        }
        if (solo) E.rev_hold = E.cho_hold = FX_HOLD;
    }
    if ((E.rev_hold > 0 || E.cho_hold > 0) && !ng && !solo) { memset(rv, 0, sizeof(int32_t) * n); memset(cv, 0, sizeof(int32_t) * n); }
    fx_process(mix, rv, cv, n);
    if (s_bass | s_treb) shelf_run(mix, n);
    for (i = 0; i < 2 * n; i++)
        dst[i] = (int16_t) (mix[i] > 32767 ? 32767 : mix[i] < -32768 ? -32768 : mix[i]);
    E.wc = (uint16_t) (E.wc + n);
}

/* Output stage. eq_run: the presence EQ in place, 32-bit (Q12); rounding toward zero, so silence decays to 0. */
static void eq_run(int16_t *p, int n)
{
    const int32_t *k = t_eq[E.eq_k];
    const int32_t k0 = k[0], k2 = k[2], k3 = k[3], k4 = k[4];   /* peaking: b1 = a1, so k1 x1 + k3 y1 = k3 (y1 - x1) */
    int ch, i;
    if (E.tone_off || !k3) return;
    for (ch = 0; ch < 2; ch++) {
        int32_t x1 = E.eq_x[ch][0], x2 = E.eq_x[ch][1], y1 = E.eq_y[ch][0], y2 = E.eq_y[ch][1];
        int16_t *s = p + ch;
        for (i = 0; i < n; i++, s += 2) {
            int32_t x = *s, a = k0 * x + k2 * x2 + k3 * (y1 - x1) + k4 * y2, y;
            y = (a + ((a >> 31) & 4095)) >> 12;   /* |y| < 2 x 32768 (impulse response sum < 2): a fits */
            x2 = x1; x1 = x; y2 = y1; y1 = y;
            *s = (int16_t) (y > 32767 ? 32767 : y < -32768 ? -32768 : y);
        }
        E.eq_x[ch][0] = x1; E.eq_x[ch][1] = x2; E.eq_y[ch][0] = y1; E.eq_y[ch][1] = y2;
    }
}

/* 2:1 half-band low-pass (39 taps, Kaiser 7: flat to 9 kHz within 0.1 dB, -60 dB above 13.5 kHz) for 22050 Hz
 * output: a real EMU8000 runs at 44.1 kHz, and taking every 2nd sample folded everything above 11 kHz back
 * (Descent: the 11-22 kHz band is only 4 dB under 5.5-11 kHz -> hiss/grit at /K 22050). Q15, centre 0.5. */
static void hb_push(const int16_t *f)
{
    int16_t *h = E.hb + 2 * E.hb_pos;
    h[0] = h[78] = f[0];
    h[1] = h[79] = f[1];
    if (++E.hb_pos >= 39) E.hb_pos = 0;
}
static void hb_out(int16_t *o)
{
    const int16_t *w = E.hb + 2 * (E.hb_pos + 19);  /* oldest .. newest = w[-38] .. w[38], centre w[0] (L), w[1] (R) */
    int32_t l = 16384 * (int32_t) w[0] + 16384, r = 16384 * (int32_t) w[1] + 16384;
#define HB(j, c) l += (c) * ((int32_t) w[-2 * (j)] + w[2 * (j)]); r += (c) * ((int32_t) w[1 - 2 * (j)] + w[1 + 2 * (j)]);
    HB(1, 10337) HB(3, -3206) HB(5, 1661) HB(7, -946) HB(9, 537) HB(11, -290) HB(13, 142) HB(15, -60) HB(17, 20) HB(19, -3)
#undef HB
    l >>= 15; r >>= 15;
    o[0] = (int16_t) (l > 32767 ? 32767 : l < -32768 ? -32768 : l);
    o[1] = (int16_t) (r > 32767 ? 32767 : r < -32768 ? -32768 : r);
}
static int16_t *ob_frame(void)
{
    if (E.ob_pos >= E.ob_len) { render_block(E.ob, BLOCK); E.ob_len = BLOCK; E.ob_pos = 0; }
    return E.ob + 2 * E.ob_pos++;
}

static int tone_off_saved;  /* emu8k_set_tone() before/after emu8k_init */
void emu8k_set_tone(int on) { tone_off_saved = !on; E.tone_off = !on; }

void emu8k_render(int16_t *out, int frames, int rate)
{
    int16_t *out0 = out;
    int frames0 = frames;
    if (rate != E.o_rate) {
        int q, b = 0;
        for (q = 1; q < EQ_RATES; q++)
            if (abs(eq_rate[q] - rate) < abs(eq_rate[b] - rate)) b = q;
        E.o_rate = rate; E.eq_k = b;
        memset(E.eq_x, 0, sizeof(E.eq_x)); memset(E.eq_y, 0, sizeof(E.eq_y));
    }
    if (rate == 22050) {
        while (frames-- > 0) {
            hb_push(ob_frame());
            hb_push(ob_frame());
            hb_out(out);
            out += 2;
        }
        eq_run(out0, frames0);
        return;
    }
    if (rate <= 0 || rate == 44100) {
        while (frames > 0) {
            int n = frames > BLOCK ? BLOCK : frames;
            render_block(out, n);
            out += 2 * n;
            frames -= n;
        }
        eq_run(out0, frames0);
        return;
    }
    {
        /* linear resampler, 16.16 phase */
        uint32_t step = (uint32_t) (((uint64_t) 44100 << 16) / (uint32_t) rate);
        while (frames-- > 0) {
            int ch;
            uint32_t f = E.rs_phase & 0xFFFF;
            if (E.ob_pos >= E.ob_len) {
                render_block(E.ob, BLOCK);
                E.ob_len = BLOCK;
                E.ob_pos = 0;
            }
            for (ch = 0; ch < 2; ch++) {
                int32_t a = E.rs_prev[ch], b = E.ob[2 * E.ob_pos + ch];
                *out++ = (int16_t) (a + (((b - a) * (int32_t) f) >> 16));
            }
            E.rs_phase += step;
            while (E.rs_phase >= 0x10000) {
                E.rs_phase -= 0x10000;
                E.rs_prev[0] = E.ob[2 * E.ob_pos];
                E.rs_prev[1] = E.ob[2 * E.ob_pos + 1];
                if (++E.ob_pos >= E.ob_len) {
                    render_block(E.ob, BLOCK);
                    E.ob_len = BLOCK;
                    E.ob_pos = 0;
                }
            }
        }
        eq_run(out0, frames0);
    }
}

void emu8k_clock(int samples)
{
    E.wc = (uint16_t) (E.wc + samples);
}

/* ---- registers ---- */
static void set_pan(voice_t *v)
{
    v->pan_l = (int32_t) (v->psst >> 24);
    v->pan_r = 255 - v->pan_l;
}

static void trigger_all(voice_t *v)
{
    lfo_reset(v);
    if (!(v->atkhldv & 0x8000))
        env_trigger(&v->venv, v->envvol, v->atkhldv);
    if (!(v->atkhld & 0x8000)) {
        env_trigger(&v->menv, v->envval, v->atkhld);
        v->menv.db = 0;
    }
    v->ctrl_left = 0;
}

void emu8k_write(int reg, int ch, uint32_t val)
{
    voice_t *v;
    uint16_t w = (uint16_t) val;
    if (!E.ok)
        return;
    ch &= 31;
    v = &E.v[ch];
    switch (reg) {
    case EMU8K_CPF: v->cur_pitch = val >> 16; return; /* low word (fraction) is read-only */
    case EMU8K_PTRX: v->ptrx = val; v->pitch_t = val >> 16; return;
    case EMU8K_CVCF: v->cur_vol = (int32_t) (val >> 16); v->cur_cut = val & 0xFFFF; return;
    case EMU8K_VTFT: v->vol_t = (int32_t) (val >> 16); v->cut_t = val & 0xFFFF; return;
    case EMU8K_Z2: v->z2 = val; return;
    case EMU8K_Z1: v->z1 = val; return;
    case EMU8K_PSST: v->psst = val; v->loop_start = val & ADDR_MASK; set_pan(v); return;
    case EMU8K_CSL: v->csl = val; v->loop_end = val & ADDR_MASK; return;
    case EMU8K_CCCA:
        v->ccca = val;
        v->pos  = val & ADDR_MASK;
        v->q    = (int) (val >> 28);
        return;
    case EMU8K_CFG1:
        switch (ch) {
        case 9: E.hwcf4 = val; fx_hwcf(); return;
        case 10: E.hwcf5 = val; fx_hwcf(); return;
        case 13: E.hwcf6 = val; return;
        case 14: E.hwcf7 = val; return;
        case 20: E.smalr = val & ADDR_MASK; return;
        case 21: E.smarr = val & ADDR_MASK; return;
        case 22: E.smalw = val & ADDR_MASK; return;
        case 23: E.smarw = val & ADDR_MASK; return;
        case 26: emu8k_ram_write(E.smalw, w); E.smalw = (E.smalw + 1) & ADDR_MASK; return;
        case 29: E.hwcf1 = w; return;
        case 30: E.hwcf2 = w; return;
        case 31: E.hwcf3 = w; return;
        }
        return;
    case EMU8K_CFG2:
        if (ch == 26) {
            emu8k_ram_write(E.smarw, w);
            E.smarw = (E.smarw + 1) & ADDR_MASK;
        }
        return;
    case EMU8K_INIT1: E.init1[ch] = w; fx_reg(reg, ch, w); return;
    case EMU8K_INIT2: E.init2[ch] = w; fx_reg(reg, ch, w); return;
    case EMU8K_INIT3: E.init3[ch] = w; fx_reg(reg, ch, w); return;
    case EMU8K_INIT4: E.init4[ch] = w; fx_reg(reg, ch, w); return;
    case EMU8K_ENVVOL: v->envvol = w; return;
    case EMU8K_DCYSUSV: {
        int was = v->env_on;
        v->dcysusv = w;
        v->env_on  = !(w & 0x80);
        if (v->env_on && !was) {
            if (E.hwcf3 != 4)
                E.hwcf3 = 4; /* Doom / OpenCP never init HWCF3 (86Box does the same) */
            trigger_all(v);
        }
        v->venv.sustain = ((0x7F - ((w >> 8) & 0x7F)) << 21) / 0x7F;
        v->venv.ramp    = t_decay[w & 0x7F];
        if (w & 0x8000) {
            env_t *e = &v->venv;
            if (e->state == ENV_DELAY || e->state == ENV_ATTACK || e->state == ENV_HOLD) {
                if (e->state != ENV_HOLD)
                    e->db = amp_to_att((uint32_t) e->amp >> 5) << 5;
                if (e->db > ENV_MAX)
                    e->db = ENV_MAX;
            }
            e->state = e->db >= e->sustain ? ENV_RAMP_DOWN : ENV_RAMP_UP;
        }
        return;
    }
    case EMU8K_ENVVAL: v->envval = w; return;
    case EMU8K_DCYSUS:
        v->dcysus       = w;
        v->menv.sustain = (((w >> 8) & 0x7F) << 21) / 0x7F;
        v->menv.ramp    = t_decay[w & 0x7F];
        if (w & 0x8000) {
            env_t *e = &v->menv;
            if (e->state == ENV_DELAY || e->state == ENV_ATTACK || e->state == ENV_HOLD) {
                if (e->state != ENV_HOLD)
                    e->db = hz_to_oct((uint32_t) e->amp >> 5) << 5;
                if (e->db >= ENV_MAX)
                    e->db = ENV_MAX - 1;
            }
            e->state = e->db >= e->sustain ? ENV_RAMP_DOWN : ENV_RAMP_UP;
        }
        return;
    case EMU8K_ATKHLDV:
        v->atkhldv = w;
        set_attack(&v->venv, w);
        if (!(w & 0x8000) && v->env_on) {
            lfo_reset(v);
            env_trigger(&v->venv, v->envvol, w);
            v->ctrl_left = 0;
        }
        return;
    case EMU8K_LFO1VAL: v->lfo1val = w; v->lfo1_delay = (w & 0x8000) ? 0 : (int32_t) ((0x8000 - (w & 0x7FFF)) << 5); return;
    case EMU8K_ATKHLD:
        v->atkhld = w;
        set_attack(&v->menv, w);
        if (!(w & 0x8000) && v->env_on) {
            env_trigger(&v->menv, v->envval, w);
            v->menv.db = 0;
            v->ctrl_left = 0;
        }
        return;
    case EMU8K_LFO2VAL: v->lfo2val = w; v->lfo2_delay = (w & 0x8000) ? 0 : (int32_t) ((0x8000 - (w & 0x7FFF)) << 5); return;
    case EMU8K_IP:
        v->ip = w;
        v->pitch_t = pitch_of(w);
        return;
    case EMU8K_IFATN:
        /* 86Box: ignore the all-zero "note off" some trackers write */
        if ((w & 0xFF) == 0 && v->cur_vol == 0 && v->vol_t == 0 && (v->dcysusv == 0x80 || v->dcysusv == 0x807F) && v->ip == 0)
            return;
        v->ifatn     = w;
        v->init_att  = (int32_t) (((w & 0xFF) << 21) / 0xFF);
        v->vol_t     = t_att[w & 0xFF];
        v->init_filt = (int32_t) (((w >> 8) << 21) / 0xFF);
        v->cut_t     = (w >> 8) == 0xFF ? 0xFFFF : (uint32_t) v->init_filt >> 5;
        return;
    case EMU8K_PEFE:
        v->pefe        = w;
        v->m_env_filt  = s8scale((int8_t) (w & 0xFF));
        v->m_env_pitch = s8scale((int8_t) (w >> 8));
        return;
    case EMU8K_FMMOD:
        v->fmmod        = w;
        v->m_lfo1_filt  = s8scale((int8_t) (w & 0xFF));
        v->m_lfo1_pitch = s8scale((int8_t) (w >> 8));
        return;
    case EMU8K_TREMFRQ:
        v->tremfrq     = w;
        v->lfo1_speed  = t_lfo[w & 0xFF];
        v->m_lfo1_trem = s8scale((int8_t) (w >> 8));
        return;
    case EMU8K_FM2FRQ2:
        v->fm2frq2      = w;
        v->lfo2_speed   = t_lfo[w & 0xFF];
        v->m_lfo2_pitch = s8scale((int8_t) (w >> 8));
        return;
    case EMU8K_ID: E.id = w; return;
    default: return;
    }
}

uint32_t emu8k_read(int reg, int ch)
{
    voice_t *v;
    uint16_t r;
    if (!E.ok)
        return 0xFFFF;
    ch &= 31;
    v = &E.v[ch];
    switch (reg) {
    case EMU8K_CPF: return (v->cur_pitch << 16) | (v->frac & 0xFFFF);
    case EMU8K_PTRX: return (v->ptrx & 0xFFFF) | (v->pitch_t << 16);
    case EMU8K_CVCF: return ((uint32_t) v->cur_vol << 16) | v->cur_cut;
    case EMU8K_VTFT: return vtft_now(v);
    case EMU8K_Z2: return v->z2;
    case EMU8K_Z1: return v->z1;
    case EMU8K_PSST: return v->psst;
    case EMU8K_CSL: return v->csl;
    case EMU8K_CCCA: return (v->ccca & 0xFF000000u) | v->pos;
    case EMU8K_CFG1:
        switch (ch) {
        case 9: return E.hwcf4;
        case 10: return E.hwcf5;
        case 13: return E.hwcf6;
        case 14: return E.hwcf7;
        case 20: return E.smalr;
        case 21: return E.smarr;
        case 22: return E.smalw;
        case 23: return E.smarw;
        case 26: r = E.smld_buf; E.smld_buf = rd(E.smalr); E.smalr = (E.smalr + 1) & ADDR_MASK; return r;
        case 29: return (E.hwcf1 & 0xFE) | (E.hwcf3 & 1);
        case 30:
            return ((E.hwcf2 >> 4) & 0x0E) | (E.hwcf1 & 1) | ((E.hwcf3 & 2) ? 0x10 : 0) |
                   ((E.hwcf3 & 4) ? 0x40 : 0) | ((E.hwcf3 & 8) ? 0x20 : 0) | ((E.hwcf3 & 0x10) ? 0x80 : 0);
        case 31: return E.hwcf2 & 0x1F;
        }
        return 0xFFFF;
    case EMU8K_CFG2:
        if (ch == 26) {
            r = E.smrd_buf;
            E.smrd_buf = rd(E.smarr);
            E.smarr = (E.smarr + 1) & ADDR_MASK;
            return r;
        }
        if (ch == 27)
            return E.wc;
        return 0xFFFF;
    case EMU8K_INIT1: return E.init1[ch];
    case EMU8K_INIT2: return E.init2[ch];
    case EMU8K_INIT3: return E.init3[ch];
    case EMU8K_INIT4: return E.init4[ch];
    case EMU8K_ENVVOL: return v->envvol;
    case EMU8K_DCYSUSV: return v->dcysusv;
    case EMU8K_ENVVAL: return v->envval;
    case EMU8K_DCYSUS: return v->dcysus;
    case EMU8K_ATKHLDV: return v->atkhldv;
    case EMU8K_LFO1VAL: return v->lfo1val;
    case EMU8K_ATKHLD: return v->atkhld;
    case EMU8K_LFO2VAL: return v->lfo2val;
    case EMU8K_IP: return v->ip;
    case EMU8K_IFATN: return v->ifatn;
    case EMU8K_PEFE: return v->pefe;
    case EMU8K_FMMOD: return v->fmmod;
    case EMU8K_TREMFRQ: return v->tremfrq;
    case EMU8K_FM2FRQ2: return v->fm2frq2;
    case EMU8K_REG(3, 6): return 0xFFFF;
    case EMU8K_ID: return 0x1C | ((E.id & 2) ? 0xFF02 : 0);
    }
    return 0xFFFF;
}

/* ---- port-level glue ---- */
static int is_dword1(int r, int ch) /* Data1/Data2 pair forms one dword */
{
    return r == 0 || (r == 1 && (ch == 9 || ch == 10 || ch == 13 || ch == 14 || (ch >= 20 && ch <= 23)));
}

static uint32_t raw1(int r, int ch) /* side-effect-free dword value */
{
    if (r == 0)
        return (E.v[ch].ccca & 0xFF000000u) | E.v[ch].pos;
    switch (ch) {
    case 9: return E.hwcf4;
    case 10: return E.hwcf5;
    case 13: return E.hwcf6;
    case 14: return E.hwcf7;
    case 20: return E.smalr;
    case 21: return E.smarr;
    case 22: return E.smalw;
    default: return E.smarw;
    }
}

/* CCCA (start / current address) is written low word first, then high word. Applied word by word (as 86Box), a
 * render between the two (SBEMU's sound interrupt landing between the two OUTs) runs the voice on (new low | old high):
 * usually past the new loop end, so the voice wraps by a loop length and the note starts ~2000 words early in another
 * ROM sample - a squeal (Descent / HMI: 16 % of notes in a QEMU capture). The low word is therefore held and the
 * address taken when its high word arrives; any other access first applies a lone low word, as before. */
static void ccca_flush(void)
{
    if (E.ccca_lo_ch >= 0) {
        int ch = E.ccca_lo_ch;
        E.ccca_lo_ch = -1;
        emu8k_write(EMU8K_CCCA, ch, (raw1(0, ch) & 0xFFFF0000u) | E.ccca_lo);
    }
}

void emu8k_io_write(int off, uint16_t val)
{
    int r = E.cur_reg, ch = E.cur_ch;
    uint32_t d;
    if (E.ccca_lo_ch >= 0) {
        if ((off & 0xC02) == 0x402 && r == 0 && ch == E.ccca_lo_ch) {   /* its high word: both at once */
            E.ccca_lo_ch = -1;
            emu8k_write(EMU8K_CCCA, ch, ((uint32_t) val << 16) | E.ccca_lo);
            return;
        }
        ccca_flush();
    }
    switch (off & 0xC02) {
    case 0x802: /* pointer: bits 0-4 channel, 5-7 register */
        E.cur_ch  = val & 31;
        E.cur_reg = (val >> 5) & 7;
        return;
    case 0x000:
    case 0x002:
        d = r == 3 ? ((uint32_t) E.v[ch].vol_t << 16) | E.v[ch].cut_t   /* VTFT halves: the stored targets */
                   : emu8k_read(EMU8K_REG(0, r), ch);
        d = (off & 2) ? (d & 0xFFFF) | ((uint32_t) val << 16) : (d & 0xFFFF0000u) | val;
        emu8k_write(EMU8K_REG(0, r), ch, d);
        return;
    case 0x400:
    case 0x402:
        if (r == 0 && !(off & 2)) { E.ccca_lo_ch = ch; E.ccca_lo = val; return; }   /* CCCA low word: held */
        if (is_dword1(r, ch)) {
            d = raw1(r, ch);
            if (off & 2) {
                if (r == 1)
                    val &= 0xFF; /* SMAxx / HWCF: top byte not addressable */
                d = (d & 0xFFFF) | ((uint32_t) val << 16);
            } else
                d = (d & 0xFFFF0000u) | val;
            emu8k_write(EMU8K_REG(1, r), ch, d);
            return;
        }
        emu8k_write(EMU8K_REG((off & 2) ? 2 : 1, r), ch, val);
        return;
    case 0x800:
        emu8k_write(EMU8K_REG(3, r), ch, val);
        return;
    }
}

uint16_t emu8k_io_read(int off)
{
    int r = E.cur_reg, ch = E.cur_ch;
    uint32_t d;
    ccca_flush();
    switch (off & 0xC02) {
    case 0x802: /* high byte varies: Impulse Tracker / OpenCP detection */
        E.rnd = (E.rnd + 1) & 0x1F;
        return (uint16_t) (((0x80 | E.rnd) << 8) | (r << 5) | ch);
    case 0x000:
    case 0x002:
        d = emu8k_read(EMU8K_REG(0, r), ch);
        return (uint16_t) ((off & 2) ? d >> 16 : d);
    case 0x400:
    case 0x402:
        if (is_dword1(r, ch)) {
            d = (r == 0) ? emu8k_read(EMU8K_CCCA, ch) : raw1(r, ch);
            return (uint16_t) ((off & 2) ? d >> 16 : d);
        }
        return (uint16_t) emu8k_read(EMU8K_REG((off & 2) ? 2 : 1, r), ch);
    case 0x800:
        return (uint16_t) emu8k_read(EMU8K_REG(3, r), ch);
    }
    return 0xFFFF;
}

/* ---- init ---- */
static int fx_off_saved;   /* emu8k_set_fx() before/after emu8k_init */

void emu8k_set_fx(int on)
{
    fx_off_saved = !on;
    E.fx_off = !on;
}

/* Power-on state = a card after Creative's AWEUTIL /S (every AWE32/AWE64 install runs it from AUTOEXEC.BAT; the DOS
 * games' own drivers - Apogee Sound System in Duke 3D, HMI SOS in Descent, both from Creative's AWE32 SDK - never set
 * the effects up themselves and only send reverb/chorus amounts per voice). Without it the effects engine has no
 * program: no reverb at all, the chorus a plain copy - dry and thin next to a real card. AWEUTIL's defaults = Creative's
 * AWE Control: reverb Hall 2, chorus Chorus 3 (parameters from Linux emu8000.c, as awemidi.c's apply_fx). */
static void aweutil_fx(void)
{
    static const int reg[5] = {0, EMU8K_INIT1, EMU8K_INIT2, EMU8K_INIT3, EMU8K_INIT4};
    int i, r = s_rev_type & 7, c = s_cho_type & 7;
    for (i = 0; i < 28; i++) emu8k_write(reg[reverb_cmd[i][0]], reverb_cmd[i][1], reverb_parm[r][i]);
    emu8k_write(EMU8K_INIT3, 0x09, chorus_parm[c][0]);     /* chorus: feedback, delay offset, LFO depth */
    emu8k_write(EMU8K_INIT3, 0x0C, chorus_parm[c][1]);
    emu8k_write(EMU8K_INIT4, 0x03, chorus_parm[c][2]);
    emu8k_write(EMU8K_CFG1, 9, chorus_parm2[c][0]);        /* HWCF4: right delay, HWCF5: LFO frequency, HWCF6/7 */
    emu8k_write(EMU8K_CFG1, 10, chorus_parm2[c][1]);
    emu8k_write(EMU8K_CFG1, 13, 0x8000);
    emu8k_write(EMU8K_CFG1, 14, 0);
}

/* AWE Control > Effect: the reverb / chorus program the chip starts with (0-7 each). Applied at once when the engine
 * runs (a game that programs its own effects overrides it, as on the card). */
void emu8k_set_fx_type(int reverb, int chorus)
{
    s_rev_type = reverb & 7; s_cho_type = chorus & 7;
    if (E.ok) aweutil_fx();
}
/* AWEUTIL /R:nnn /C:nnn: reverb / chorus return level 0-100 % (100 = full, the default; 0 = that effect off) */
void emu8k_set_fx_level(int reverb, int chorus)
{
    reverb = reverb < 0 ? 0 : reverb > 100 ? 100 : reverb;
    chorus = chorus < 0 ? 0 : chorus > 100 ? 100 : chorus;
    s_rev_q = (reverb * 256 + 50) / 100; s_cho_q = (chorus * 256 + 50) / 100;
}
/* AWE Control Bass / Treble Level: -12..+12 dB (0 = flat, not run). Doubles here only (settings time, not the trap). */
void emu8k_set_eq(int bass_db, int treble_db)
{
    int s;
    bass_db = bass_db < -12 ? -12 : bass_db > 12 ? 12 : bass_db;
    treble_db = treble_db < -12 ? -12 : treble_db > 12 ? 12 : treble_db;
    for (s = 0; s < 2; s++) {
        double g = s ? treble_db : bass_db, A = pow(10.0, g / 40.0), w0 = 2 * 3.14159265358979 * (s ? 6000.0 : 150.0) / 44100.0;
        double cs = cos(w0), al = sin(w0) / 2 * sqrt(2.0), sq = 2 * sqrt(A) * al, b0, b1, b2, a0, a1, a2;
        if (!s) { b0 = A * ((A + 1) - (A - 1) * cs + sq); b1 = 2 * A * ((A - 1) - (A + 1) * cs); b2 = A * ((A + 1) - (A - 1) * cs - sq);
                  a0 = (A + 1) + (A - 1) * cs + sq; a1 = -2 * ((A - 1) + (A + 1) * cs); a2 = (A + 1) + (A - 1) * cs - sq; }
        else    { b0 = A * ((A + 1) + (A - 1) * cs + sq); b1 = -2 * A * ((A - 1) + (A + 1) * cs); b2 = A * ((A + 1) + (A - 1) * cs - sq);
                  a0 = (A + 1) - (A - 1) * cs + sq; a1 = 2 * ((A - 1) - (A + 1) * cs); a2 = (A + 1) - (A - 1) * cs - sq; }
        s_eq_k[s][0] = (int32_t) floor(b0 / a0 * 268435456.0 + 0.5); s_eq_k[s][1] = (int32_t) floor(b1 / a0 * 268435456.0 + 0.5);
        s_eq_k[s][2] = (int32_t) floor(b2 / a0 * 268435456.0 + 0.5); s_eq_k[s][3] = (int32_t) floor(-a1 / a0 * 268435456.0 + 0.5);
        s_eq_k[s][4] = (int32_t) floor(-a2 / a0 * 268435456.0 + 0.5);
    }
    if (s_bass != bass_db || s_treb != treble_db) memset(s_eq_z, 0, sizeof(s_eq_z));
    s_bass = bass_db; s_treb = treble_db;
}

typedef struct {
    voice_t  v[32];
    uint32_t smalr, smarr, smalw, smarw;
    uint16_t smld_buf, smrd_buf;
    uint32_t hwcf4, hwcf5, hwcf6, hwcf7;
    uint16_t hwcf1, hwcf2, hwcf3;
    uint16_t init1[32], init2[32], init3[32], init4[32];
    uint16_t wc;
    int      cur_reg, cur_ch;
} emu8k_state_t;
unsigned emu8k_state_size(void) { return sizeof(emu8k_state_t); }
void emu8k_state_save(void *buf)
{
    emu8k_state_t *s = (emu8k_state_t *) buf;
    ccca_flush();   /* a held CCCA low word goes into the state */
    memcpy(s->v, E.v, sizeof s->v);
    s->smalr = E.smalr; s->smarr = E.smarr; s->smalw = E.smalw; s->smarw = E.smarw;
    s->smld_buf = E.smld_buf; s->smrd_buf = E.smrd_buf;
    s->hwcf4 = E.hwcf4; s->hwcf5 = E.hwcf5; s->hwcf6 = E.hwcf6; s->hwcf7 = E.hwcf7;
    s->hwcf1 = E.hwcf1; s->hwcf2 = E.hwcf2; s->hwcf3 = E.hwcf3;
    memcpy(s->init1, E.init1, 64); memcpy(s->init2, E.init2, 64); memcpy(s->init3, E.init3, 64); memcpy(s->init4, E.init4, 64);
    s->wc = E.wc; s->cur_reg = E.cur_reg; s->cur_ch = E.cur_ch;
}
/* the effect program's parameters follow from the INIT arrays and HWCF4/5 (fx_reg / fx_hwcf, as the writes did) */
void emu8k_state_load(const void *buf)
{
    const emu8k_state_t *s = (const emu8k_state_t *) buf;
    int ch;
    memcpy(E.v, s->v, sizeof E.v);
    E.smalr = s->smalr; E.smarr = s->smarr; E.smalw = s->smalw; E.smarw = s->smarw;
    E.smld_buf = s->smld_buf; E.smrd_buf = s->smrd_buf;
    E.hwcf4 = s->hwcf4; E.hwcf5 = s->hwcf5; E.hwcf6 = s->hwcf6; E.hwcf7 = s->hwcf7;
    E.hwcf1 = s->hwcf1; E.hwcf2 = s->hwcf2; E.hwcf3 = s->hwcf3;
    memcpy(E.init1, s->init1, 64); memcpy(E.init2, s->init2, 64); memcpy(E.init3, s->init3, 64); memcpy(E.init4, s->init4, 64);
    E.wc = s->wc; E.cur_reg = s->cur_reg; E.cur_ch = s->cur_ch; E.ccca_lo_ch = -1;
    for (ch = 0; ch < 32; ch++) fx_reg(EMU8K_INIT1, ch, E.init1[ch]);   /* in this order: INIT2 needs INIT1's link type, */
    for (ch = 0; ch < 32; ch++) fx_reg(EMU8K_INIT2, ch, E.init2[ch]);   /* INIT4 ch 3 (depth) INIT3 ch 12 (delay) */
    for (ch = 0; ch < 32; ch++) fx_reg(EMU8K_INIT3, ch, E.init3[ch]);
    for (ch = 0; ch < 32; ch++) fx_reg(EMU8K_INIT4, ch, E.init4[ch]);
    fx_hwcf();
}

static int init_with(int ram_kb, uint16_t *rom, uint16_t *ram)
{
    int j, i;
    emu8k_close();
    build_tables();
    memset(&E, 0, sizeof(E));
    E.ccca_lo_ch = -1;
    E.fx_off = fx_off_saved;
    E.tone_off = tone_off_saved;
    E.fx = fx_new();           /* no memory: plays dry */
    E.ext   = rom != NULL;
    E.rom   = rom ? rom : (uint16_t *) calloc(0x80000 + PAD, 2);
    E.empty = (uint16_t *) calloc(0x10000, 2);
    if (!E.rom || !E.empty)
        return -1;
    if (ram_kb > 28672)
        ram_kb = 28672;
    if (ram_kb < 0)
        ram_kb = 0;
    for (j = 0; j < 256; j++)
        E.blk[j] = E.empty;
    for (j = 0; j < 8; j++)
        E.blk[j] = E.rom + j * 0x10000;
    E.ram_end = EMU8K_RAM_START;
    if (ram_kb) {
        uint32_t words = (uint32_t) ram_kb * 512u;
        uint32_t nblk  = (words + 0xFFFF) >> 16;
        E.ram = E.ext ? ram : (uint16_t *) calloc(nblk * 0x10000u + PAD, 2);
        if (!E.ram)
            return -1;
        for (i = 0; i < (int) nblk; i++)
            E.blk[32 + i] = E.ram + i * 0x10000;
        E.ram_end = EMU8K_RAM_START + words;
        E.ram_alloc_end = EMU8K_RAM_START + nblk * 0x10000u;
    }
    for (i = 0; i < 32; i++) {
        /* AWEUTIL /S leaves 0-29 released (807Fh, as the end of Creative's init sequence) and 30/31 envelope-off
           (0080h, its DRAM refresh voices). Drivers from Creative's SDK read DCYSUSV to find free voices and skip
           the ones with bit 7 set: with 0080h everywhere Descent's HMI driver found none and took sounding voices
           (notes cut off). Only the read-back value: the envelope stays off until a note starts. */
        E.v[i].dcysusv = i < 30 ? 0x807F : 0x80;
        E.v[i].cur_cut = E.v[i].cut_t = 0xFFFF;
        E.v[i].atkhldv = E.v[i].atkhld = 0x8000;
    }
    E.hwcf1 = 0x59;
    E.hwcf2 = 0x20;
    E.hwcf3 = 0;
    E.ok    = 1;
    aweutil_fx();
    return 0;
}

int emu8k_init(int ram_kb)
{
    return init_with(ram_kb, NULL, NULL);
}

/* rom: emu8k_mem_words(0) zeroed words, ram: emu8k_mem_words(ram_kb) - that zeroed words; both stay the
   caller's (Windows 98: a block shared with SC55W.VXD, which reads and writes the RAM itself) */
int emu8k_init_mem(int ram_kb, uint16_t *rom, uint16_t *ram)
{
    if (!rom || (ram_kb > 0 && !ram))
        return -1;
    return init_with(ram_kb, rom, ram);
}

uint32_t emu8k_rom_words(void) { return 0x80000u + PAD; }
uint32_t emu8k_ram_words(int ram_kb)
{
    uint32_t words;
    if (ram_kb <= 0)
        return 0;
    if (ram_kb > 28672)
        ram_kb = 28672;
    words = (uint32_t) ram_kb * 512u;
    return ((words + 0xFFFF) >> 16) * 0x10000u + PAD;
}

void emu8k_close(void)
{
    if (!E.ext) {
        free(E.rom);
        free(E.ram);
    }
    free(E.fx);
    free(E.empty);
    memset(&E, 0, sizeof(E));
    E.ccca_lo_ch = -1;
}

/* exposed to emu8k_rom.c */
uint16_t *emu8k__rom(void)
{
    return E.rom;
}
