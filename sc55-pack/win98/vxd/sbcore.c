/*
 * sbcore.c - Sound Blaster 16 / OPL3 / MPU-401 virtualization core of
 * SC55W.VXD (ring 0, Open Watcom C, flat model, no C runtime).
 *
 * The VxD shell (sc55w.asm) traps the I/O ports, owns the IRQ and the DMA
 * channels and calls into this file. This file keeps the virtual hardware
 * state, answers port reads at once, and hands audio to the ring-3 helper
 * (SC55W.EXE) through the shared block:
 *   - OPL and MIDI writes become time-stamped events,
 *   - DMA audio is read out of the DOS program's buffer at real-time pace
 *     (driven by a 1 ms timer) and converted to stereo 16-bit frames,
 *   - the virtual IRQ is raised at the end of each DSP block.
 *
 * DSP behaviour follows SBEMU's sbemu.c (crazii et al., GPL-2) and the
 * Creative "Sound Blaster Series Hardware Programming Guide".
 * ADPCM tables are from DOSBox's sblaster.cpp (GPL-2).
 */
#include "../common/sc55wif.h"

/* ---- services implemented in sc55w.asm (cdecl) ---- */
extern u32  __cdecl vxd_time_us(void);
extern u32  __cdecl vxd_muldiv(u32 a, u32 b, u32 c);
extern void __cdecl vxd_raise_irq(u32 vm);
extern void __cdecl vxd_lower_irq(u32 vm);
extern int  __cdecl vxd_dma_get(int idx, u32 vm, u32 *addr, u32 *count, u32 *mode);
extern void __cdecl vxd_dma_set(int idx, u32 vm, u32 addr, u32 count, u32 mode);
extern void __cdecl vxd_timer_arm(u32 ms);
extern int  __cdecl vxd_install_io(u32 port);
extern void __cdecl vxd_remove_io(u32 port);
extern int  __cdecl vxd_virt_irq(u32 irq);
extern void __cdecl vxd_unvirt_irq(void);
extern int  __cdecl vxd_virt_dma(int idx, u32 chan);
extern void __cdecl vxd_unvirt_dma(int idx);
extern u32  __cdecl vxd_map_block(u32 addr, u32 size);
extern void __cdecl vxd_unmap_block(u32 alias, u32 size);
extern void __cdecl vxd_min_period(int on);
extern u32  __cdecl vxd_sys_vm(void);
extern u32  __cdecl vxd_port_in(u32 port);
extern void __cdecl vxd_port_out(u32 port, u32 val);
extern int  __cdecl vxd_hook_int15(int on);
extern int  __cdecl vxd_hook_int21(int on);
extern u32  __cdecl vxd_kbd_owner(void);
extern int  __cdecl vxd_force_keys(const u8 *codes, u32 n);
extern void __cdecl vxd_nest_begin(u8 *save);
extern void __cdecl vxd_nest_int21(void);
extern void __cdecl vxd_nest_end(u8 *save);
extern u32  __cdecl vxd_vm_high(u32 vm);
extern u32  __cdecl vxd_map_phys(u32 phys, u32 size);
extern u32  __cdecl vxd_lin_lock(u32 page, u32 npages);
extern u32  __cdecl vxd_lin_unlock(u32 page, u32 npages);

#include "../common/nsbver.h"
const char nsb_version_tag[] = NSB_VER_TAG("SC55W.VXD");
#ifndef BUILD_ID
#define BUILD_ID 0
#endif
#define DMA_MASKED    0x01
#define DMA_AUTOINIT  0x10

static SC55W_SHARED *sh;
static u32 sh_size;
static u32 owner_vm;            /* VM that last programmed the DSP */
static SC55W_CONFIG cfg;
static u32 trapped;
static int awe_port(u32 port);
static u8 awe_in8(u32 port);
static void awe_out8(u32 port, u8 v);
static void awe_detach(void);
static void awe_dbg_attach(u32 st);
static void awe_dbg_stats(u32 acc);

static void trace(u32 code, u32 a, u32 b)
{
    u32 h;
    if (!sh) return;
    h = sh->tr_head & (TRACE_SIZE - 1);
    sh->tr[h][0] = vxd_time_us(); sh->tr[h][1] = code; sh->tr[h][2] = a; sh->tr[h][3] = b;
    sh->tr_head++;
}

/* serial debug link (dbg98.c, #included below the DSP code): what the trap code uses before that */
static u32 dbg_level, c_sb, c_mpu, c_opl, c_joy, c_awe, c_virq, c_ack, c_midi, c_dmab;
static void dbg(char kind, const char *f, ...);
static void dbg_frame(int idx);
static void cap_add(u32 port, u32 val, int out);

static void mset(void *d, int v, u32 n) { u8 *p = (u8 *)d; while (n--) *p++ = (u8)v; }
static void mcpy(void *d, const void *s, u32 n) { u8 *a = (u8 *)d; const u8 *b = (const u8 *)s; while (n--) *a++ = *b++; }

/* ====================================================================== */
/* events to the helper                                                   */
/* ====================================================================== */
static void ev_put(u8 type, u8 a, u8 b, u8 c)
{
    u32 h;
    SC55W_EVENT *e;
    if (!sh) return;
    h = sh->ev_head;
    if (h - sh->ev_tail >= EVRING_SIZE) { sh->ev_overflow++; return; }
    e = &sh->ev[h & (EVRING_SIZE - 1)];
    e->time = vxd_time_us();
    e->type = type; e->a = a; e->b = b; e->c = c;
    sh->ev_head = h + 1;
}

#include "mpu98.c"            /* MPU-401 front end (host test: test/mputest.c) */
#include "dma98.c"            /* awe.7: DMA buffer read only through a proven address (test/dmatest.c) */

/* ====================================================================== */
/* OPL: writes go to the helper; timers are emulated here                 */
/* ====================================================================== */
static u8  opl_index[2];
static u8  opl_t1val, opl_t2val, opl_ctrl, opl_status;
static u32 opl_t1start, opl_t2start;

static u8 opl_read_status(void)
{
    u32 now = vxd_time_us();
    if ((opl_ctrl & 0x01) && !(opl_ctrl & 0x40) &&
        now - opl_t1start >= 80UL * (256 - opl_t1val)) opl_status |= 0x40;
    if ((opl_ctrl & 0x02) && !(opl_ctrl & 0x20) &&
        now - opl_t2start >= 320UL * (256 - opl_t2val)) opl_status |= 0x20;
    if (opl_status & 0x60) opl_status |= 0x80;
    return opl_status;                        /* low bits 0: an OPL3 */
}

static void opl_write_data(int bank, u8 v)
{
    u8 r = opl_index[bank];
    if (!bank && r >= 2 && r <= 4) {
        u32 now = vxd_time_us();
        if (r == 2) { opl_t1val = v; return; }
        if (r == 3) { opl_t2val = v; return; }
        if (v & 0x80) { opl_status = 0; return; }
        if ((v & 1) && !(opl_ctrl & 1)) opl_t1start = now;
        if ((v & 2) && !(opl_ctrl & 2)) opl_t2start = now;
        opl_ctrl = v;
        if (v & 0x40) opl_status &= ~0x40;
        if (v & 0x20) opl_status &= ~0x20;
        if (!(opl_status & 0x60)) opl_status = 0;
        return;
    }
    ev_put(EV_OPL, r, v, (u8)bank);
}

/* ====================================================================== */
/* DSP                                                                    */
/* ====================================================================== */
/* index = /T type as in SBEMU: 1-3 SB, 4-5 SB Pro, 6 SB16 */
static const u16 dsp_versions[7] = { 0x0405, 0x0105, 0x0201, 0x0201, 0x0300, 0x0302, 0x0405 };
static const char copyright[] = "COPYRIGHT (C) CREATIVE TECHNOLOGY LTD, 1992.";

static struct {
    u16 version;
    int cmd;            /* command collecting parameters, -1 if idle */
    int need;           /* parameter bytes still needed */
    u8  p[4];
    int np;
    u8  out[64];        /* reply bytes for port 2xAh */
    int outn, outp;
    int reset_state;
    u8  speaker;
    u8  test_reg;
    u8  dmaid_a, dmaid_x;
    u8  time_const;
    int use_tc;
    u32 rate;           /* Hz, per channel */
    u32 blocksize;      /* command 48h, bytes */
    u8  highspeed;
    u8  ws;
    u8  midi_uart;
    u8  adpcm_ref;
    int adpcm_step;
    u8  adpcm_useref;
} dsp;

static struct {
    int active, paused;
    int autoinit;
    int bits;           /* 8, 16, 2/3/4 = ADPCM, 0 = silence (80h) */
    int chans, sign;
    int idx;            /* 0 = 8-bit DMA channel, 1 = 16-bit channel */
    int record;
    u32 block;          /* bytes per DSP block */
    u32 done;           /* bytes done in this block */
    u32 bps;            /* bytes per second */
    u32 start_us;
    u32 consumed;       /* bytes since start_us */
    u8  carry[4];
    int carryn;
} xf;

/* CPU: the 1 ms timer interrupt (VTD minimum period) is only needed while a DOS program plays
   sound through DMA (sc_tick paces it). It goes on when a transfer starts and off 2 s after the
   last one ended, checked from IOCTL_SC55W_TIME (thread time; the helper calls it every block). */
static int min_on;
static u32 xf_idle_since;
static void period_need(void) { if (!min_on) { vxd_min_period(1); min_on = 1; } }
static void period_check(u32 now)
{
    if (min_on && !xf.active && now - xf_idle_since > 2000000UL) { vxd_min_period(0); min_on = 0; }
}

/* our own view of each DMA channel. VDMAD recomputes the count from the
 * (never programmed) physical 8237 whenever the program reads the count or
 * address registers, so we keep the real position here and put it back
 * from the read-notify callback. */
static struct {
    int valid;
    u32 addr, count, mode;          /* current position (high linear, bytes) */
    u32 base_addr, base_count;      /* for 8237 auto-init */
} dmach[2];

/* VDMAD stores count-1; a count of 0 would leave FFFFFFFFh in its 32-bit
 * field and the program's next 16-bit count write would not clear the top.
 * At terminal count a real 8237 reads FFFFh, i.e. 10000h transfers. */
static u32 vdmad_count(int idx, u32 c)
{
    if (c) return c;
    return idx ? 0x20000UL : 0x10000UL;
}

/* clamp a count read back from VDMAD to what the 8237 can hold */
static u32 clamp_count(int idx, u32 c)
{
    if (idx) return ((((c >> 1) - 1) & 0xFFFFUL) + 1) << 1;
    return ((c - 1) & 0xFFFFUL) + 1;
}

/* beta.134-awe.2: what we last put into VDMAD per channel. A "channel changed" callback that reads back exactly
 * this was a mask/mode write (HMI SOS masks/unmasks from its IRQ handler): our own position, not a new buffer. */
static u32 dma_pushed_addr[2], dma_pushed_count[2];
static u32 c_dmakeep;               /* such callbacks (base kept) */
static void dma_set(int idx, u32 vm)
{
    dma_pushed_addr[idx] = dmach[idx].addr; dma_pushed_count[idx] = clamp_count(idx, vdmad_count(idx, dmach[idx].count));
    vxd_dma_set(idx, vm, dmach[idx].addr, vdmad_count(idx, dmach[idx].count), dmach[idx].mode);
}
static void dma_push(int idx) { dma_set(idx, owner_vm); }

static u8  irq_status;      /* mixer 82h bit0 = 8-bit, bit1 = 16-bit */
static u8  irq_line;

static void lower_line(void)
{
    if (irq_line) { irq_line = 0; vxd_lower_irq(owner_vm); }
}

static void raise_irq(int sixteen)
{
    irq_status |= (u8)(sixteen ? 2 : 1);
    if (sh) sh->irq_count++;
    if (!(trapped & ST_OK_IRQ)) return;
    irq_line = 1;
    c_virq++;
    vxd_raise_irq(owner_vm);
    if (dbg_level == 2) dbg_frame(sixteen && cfg.dma16 ? 1 : 0);
}

static void ack_irq(int sixteen)
{
    irq_status &= (u8)(sixteen ? ~2 : ~1);
    if (!irq_status) lower_line();
}

static void dsp_reply(u8 v) { if (dsp.outn < (int)sizeof(dsp.out)) dsp.out[dsp.outn++] = v; }

/* ---- mixer ---- */
static u8 mix_index;
static u8 mixer_shadow[256];
static u8 *mixer(void) { return sh ? (u8 *)sh->mixer : mixer_shadow; }
static int stereo_bit(void) { return (mixer()[0x0E] & 2) != 0; }

static void update_tc_rate(void)
{
    u32 r, ch;
    u8 tc = dsp.time_const;
    if (!dsp.use_tc) return;
    ch = (dsp.version >= 0x300 && dsp.version < 0x400 && stereo_bit()) ? 2 : 1;
    r = 256000000UL / (65536UL - ((u32)tc << 8)) / ch;
    if (cfg.fixtc) {
        if (tc >= 0xA5 - 3 && tc <= 0xA5 + 3) r = 11025 / ch;
        else if (tc >= 0xD2 - 3 && tc <= 0xD2 + 3) r = 22050 / ch;
        else if (tc >= 0xE9 - 3 && tc <= 0xE9 + 3) r = 44100 / ch;
    }
    dsp.rate = r;
}

static void mixer_reset(void)
{
    static const u8 irqmap[4] = { 2, 5, 7, 10 };
    u8 *m = mixer();
    int i;
    mset(m, 0, 256);
    for (i = 0; i < 4; i++) if (irqmap[i] == cfg.irq) m[0x80] = (u8)(1 << i);
    m[0x81] = (u8)((1 << cfg.dma8) | (cfg.dma16 ? (1 << cfg.dma16) : 0));
    m[0x02] = 0x0E; m[0x06] = 0x0E; m[0x08] = 0x0E; m[0x0A] = 0x06;
    m[0x0E] = 0x11;
    if (dsp.version < 0x400) {
        m[0x04] = 0xEE; m[0x22] = 0xEE; m[0x26] = 0xEE; m[0x28] = 0xEE;
    } else {
        m[0x04] = 0xFF; m[0x22] = 0xFF; m[0x26] = 0xFF; m[0x28] = 0xFF;
        for (i = 0x30; i <= 0x37; i++) m[i] = 0xF8;
        m[0x3C] = 0x1F; m[0x3D] = 0x15; m[0x3E] = 0x0B;
        m[0x44] = m[0x45] = m[0x46] = m[0x47] = 0x80;
    }
}

static void mixer_write(u8 v)
{
    u8 *m = mixer();
    u8 i = mix_index, n;
    if (i == 0x00) { mixer_reset(); return; }
    if (i >= 0x80 && i <= 0x82) return;           /* resources are fixed by the config */
    m[i] = v;
    if (dsp.version >= 0x400) {
        n = (u8)((v >> 4) & 0x0F);
        switch (i) {
        case 0x30: m[0x22] = (u8)((m[0x22] & 0x0F) | (n << 4)); break;
        case 0x31: m[0x22] = (u8)((m[0x22] & 0xF0) | n); break;
        case 0x32: m[0x04] = (u8)((m[0x04] & 0x0F) | (n << 4)); break;
        case 0x33: m[0x04] = (u8)((m[0x04] & 0xF0) | n); break;
        case 0x34: m[0x26] = (u8)((m[0x26] & 0x0F) | (n << 4)); break;
        case 0x35: m[0x26] = (u8)((m[0x26] & 0xF0) | n); break;
        case 0x36: m[0x28] = (u8)((m[0x28] & 0x0F) | (n << 4)); break;
        case 0x37: m[0x28] = (u8)((m[0x28] & 0xF0) | n); break;
        case 0x22: m[0x30] = (u8)(v & 0xF0); m[0x31] = (u8)(v << 4); break;
        case 0x04: m[0x32] = (u8)(v & 0xF0); m[0x33] = (u8)(v << 4); break;
        case 0x26: m[0x34] = (u8)(v & 0xF0); m[0x35] = (u8)(v << 4); break;
        case 0x28: m[0x36] = (u8)(v & 0xF0); m[0x37] = (u8)(v << 4); break;
        }
    }
    if (i == 0x0E) update_tc_rate();
}

static u8 mixer_read(void)
{
    if (mix_index == 0x82) return (u8)(irq_status | (dsp.version >= 0x400 ? 0x20 : 0));
    return mixer()[mix_index];
}

/* ---- PCM out ---- */
static u32 pcm_rate_sent;

static void pcm_rate(u32 rate)
{
    u32 h;
    if (!sh || rate == pcm_rate_sent) return;
    h = sh->fmt_head;
    if (h - sh->fmt_tail >= PCMFMT_SIZE) return;
    sh->fmt[h & (PCMFMT_SIZE - 1)].frame = sh->pcm_head;
    sh->fmt[h & (PCMFMT_SIZE - 1)].rate = rate;
    sh->fmt_head = h + 1;
    pcm_rate_sent = rate;
}

static void pcm_frame(s16 l, s16 r)
{
    u32 h, i;
    if (!sh) return;
    h = sh->pcm_head;
    if (h - sh->pcm_tail >= PCMRING_SIZE) { sh->pcm_overflow++; return; }
    i = (h & (PCMRING_SIZE - 1)) * 2;
    sh->pcm[i] = l; sh->pcm[i + 1] = r;
    sh->pcm_head = h + 1;
}

/* ---- Creative ADPCM ---- */
static u8 adpcm_clamp(int r) { return (u8)(r > 255 ? 255 : r < 0 ? 0 : r); }

static u8 adpcm4(u8 s)
{
    static const signed char sm[64] = {
        0,1,2,3,4,5,6,7,0,-1,-2,-3,-4,-5,-6,-7, 1,3,5,7,9,11,13,15,-1,-3,-5,-7,-9,-11,-13,-15,
        2,6,10,14,18,22,26,30,-2,-6,-10,-14,-18,-22,-26,-30, 4,12,20,28,36,44,52,60,-4,-12,-20,-28,-36,-44,-52,-60 };
    static const u8 am[64] = {
        0,0,0,0,0,16,16,16, 0,0,0,0,0,16,16,16, 240,0,0,0,0,16,16,16, 240,0,0,0,0,16,16,16,
        240,0,0,0,0,16,16,16, 240,0,0,0,0,16,16,16, 240,0,0,0,0,0,0,0, 240,0,0,0,0,0,0,0 };
    int i = s + dsp.adpcm_step;
    if (i < 0) i = 0;
    if (i > 63) i = 63;
    dsp.adpcm_ref = adpcm_clamp(dsp.adpcm_ref + sm[i]);
    dsp.adpcm_step = (dsp.adpcm_step + am[i]) & 0xFF;
    return dsp.adpcm_ref;
}
static u8 adpcm3(u8 s)
{
    static const signed char sm[40] = {
        0,1,2,3,0,-1,-2,-3, 1,3,5,7,-1,-3,-5,-7, 2,6,10,14,-2,-6,-10,-14, 4,12,20,28,-4,-12,-20,-28, 5,15,25,35,-5,-15,-25,-35 };
    static const u8 am[40] = {
        0,0,0,8,0,0,0,8, 248,0,0,8,248,0,0,8, 248,0,0,8,248,0,0,8, 248,0,0,8,248,0,0,8, 248,0,0,0,248,0,0,0 };
    int i = s + dsp.adpcm_step;
    if (i < 0) i = 0;
    if (i > 39) i = 39;
    dsp.adpcm_ref = adpcm_clamp(dsp.adpcm_ref + sm[i]);
    dsp.adpcm_step = (dsp.adpcm_step + am[i]) & 0xFF;
    return dsp.adpcm_ref;
}
static u8 adpcm2(u8 s)
{
    static const signed char sm[24] = { 0,1,0,-1, 1,3,-1,-3, 2,6,-2,-6, 4,12,-4,-12, 8,24,-8,-24, 6,48,-16,-48 };
    static const u8 am[24] = { 0,4,0,4, 252,4,252,4, 252,4,252,4, 252,4,252,4, 252,4,252,4, 252,0,252,0 };
    int i = s + dsp.adpcm_step;
    if (i < 0) i = 0;
    if (i > 23) i = 23;
    dsp.adpcm_ref = adpcm_clamp(dsp.adpcm_ref + sm[i]);
    dsp.adpcm_step = (dsp.adpcm_step + am[i]) & 0xFF;
    return dsp.adpcm_ref;
}

static s16 u8s(u8 v) { return (s16)(((int)v - 128) << 8); }
static s16 s8s(u8 v) { return (s16)((signed char)v * 256); }
static void mono(s16 v) { pcm_frame(v, v); }

static void convert(const u8 *p, u32 n)
{
    u32 i;
    int mute = !dsp.speaker && dsp.version < 0x400;   /* speaker off mutes the DAC on SB/SB Pro */
    if (xf.bits == 8 || xf.bits == 16) {
        int fb = (xf.bits == 16 ? 2 : 1) * xf.chans;
        for (i = 0; i < n; i++) {
            xf.carry[xf.carryn++] = p[i];
            if (xf.carryn == fb) {
                s16 l, r;
                xf.carryn = 0;
                if (xf.bits == 8) {
                    l = xf.sign ? s8s(xf.carry[0]) : u8s(xf.carry[0]);
                    r = xf.chans == 2 ? (xf.sign ? s8s(xf.carry[1]) : u8s(xf.carry[1])) : l;
                } else {
                    l = (s16)(xf.carry[0] | (xf.carry[1] << 8));
                    r = xf.chans == 2 ? (s16)(xf.carry[2] | (xf.carry[3] << 8)) : l;
                    if (!xf.sign) { l = (s16)(l ^ 0x8000); r = (s16)(r ^ 0x8000); }
                }
                if (mute) l = r = 0;
                pcm_frame(l, r);
            }
        }
        return;
    }
    i = 0;
    if (dsp.adpcm_useref && n) {
        dsp.adpcm_useref = 0; dsp.adpcm_ref = p[0]; dsp.adpcm_step = 0;
        mono(mute ? 0 : u8s(p[0]));
        i = 1;
    }
    for (; i < n; i++) {
        u8 b = p[i];
        if (xf.bits == 4) {
            s16 a = u8s(adpcm4((u8)(b >> 4))), c = u8s(adpcm4((u8)(b & 15)));
            mono(mute ? 0 : a); mono(mute ? 0 : c);
        } else if (xf.bits == 3) {
            s16 a = u8s(adpcm3((u8)((b >> 5) & 7)));
            s16 c = u8s(adpcm3((u8)((b >> 2) & 7)));
            s16 d = u8s(adpcm3((u8)((b & 3) << 1)));
            mono(mute ? 0 : a); mono(mute ? 0 : c); mono(mute ? 0 : d);
        } else {
            s16 a = u8s(adpcm2((u8)((b >> 6) & 3)));
            s16 c = u8s(adpcm2((u8)((b >> 4) & 3)));
            s16 d = u8s(adpcm2((u8)((b >> 2) & 3)));
            s16 e = u8s(adpcm2((u8)(b & 3)));
            mono(mute ? 0 : a); mono(mute ? 0 : c); mono(mute ? 0 : d); mono(mute ? 0 : e);
        }
    }
}

/* ====================================================================== */
/* transfer engine                                                        */
/* ====================================================================== */
static u32 xf_bytes_per_sec(void)
{
    u32 r = dsp.rate ? dsp.rate : 22050;
    switch (xf.bits) {
    case 16: return r * 2 * xf.chans;
    case 8:  return r * xf.chans;
    case 4:  return (r + 1) / 2;
    case 3:  return (r + 2) / 3;
    case 2:  return (r + 3) / 4;
    default: return r;
    }
}

static void xf_rebase(u32 now)
{
    xf.start_us = now - vxd_muldiv(xf.consumed, 1000000UL, xf.bps);
}

static void xf_start(int bits, int chans, int sign, int autoinit, u32 bytes, int record)
{
    xf.bits = bits; xf.chans = chans; xf.sign = sign; xf.autoinit = autoinit;
    xf.record = record;
    xf.idx = (bits == 16 && cfg.dma16) ? 1 : 0;
    xf.block = bytes ? bytes : 1;
    xf.done = 0;
    xf.consumed = 0;
    xf.carryn = 0;
    xf.paused = 0;
    xf.bps = xf_bytes_per_sec();
    if (!xf.bps) xf.bps = 1;
    xf.start_us = vxd_time_us();
    xf.active = 1;
    period_need();
    trace(1, ((u32)bits << 16) | ((u32)chans << 8) | (u32)autoinit, bytes);
    trace(2, dsp.rate, xf.bps);
    if (bits && !record) pcm_rate(dsp.rate ? dsp.rate : 22050);
    if (dbg_level) {
        static u32 last;
        u32 k = ((u32)bits << 24) ^ ((u32)chans << 20) ^ ((u32)autoinit << 19) ^ ((u32)record << 18) ^ dsp.rate;
        if (k != last || dbg_level >= 2 || vxd_time_us() - xf_idle_since > 2000000UL)
            dbg('I', "DMA %s %u-bit %s %u Hz%s, %u bytes per IRQ, vm=%08X", record ? "record" : "play", (u32)(bits ? bits : 8),
                chans == 2 ? "stereo" : "mono", dsp.rate, autoinit ? " auto-init" : "", bytes, owner_vm);
        last = k;
    }
    if (sh) {
        sh->dma_active = 1;
        sh->debug[0] = (u32)bits; sh->debug[1] = (u32)chans; sh->debug[2] = dsp.rate;
        sh->debug[3] = bytes; sh->debug[4] = (u32)autoinit;
    }
    vxd_timer_arm(1);
}

static void xf_stop(void)
{
    xf.active = 0;
    xf_idle_since = vxd_time_us();
    if (dbg_level >= 2) dbg('I', "DMA stop");
    if (!xf.autoinit) dsp.highspeed = 0;
    if (sh) sh->dma_active = 0;
}

/* awe.7: k bytes the timer may not read: keep the stream moving (IRQs, position) with silence */
static void silence(u32 k)
{
    c_dmabad += k;
    if (xf.bits == 8 || xf.bits == 16) {
        u32 fb = (xf.bits == 16 ? 2u : 1u) * (xf.chans ? xf.chans : 1u), t = xf.carryn + k;
        xf.carryn = (int)(t % fb);
        for (t /= fb; t; t--) pcm_frame(0, 0);
    } else {
        u32 spb = xf.bits == 4 ? 2 : xf.bits == 3 ? 3 : 4;
        for (k *= spb; k; k--) mono(0);
    }
}

/* move up to n bytes through the DOS program's DMA buffer; returns bytes moved */
static u32 xf_pull(u32 n)
{
    u32 got = 0;
    int idx = xf.idx;
    if (!(trapped & (idx ? ST_OK_DMA16 : ST_OK_DMA8)) || !dmach[idx].valid) {
        if (xf.done == 0) trace(8, (u32)idx, (u32)dmach[idx].valid);
        return 0;
    }
    while (got < n) {
        u32 k, rd;
        if (dmach[idx].mode & DMA_MASKED) { if (xf.done == 0 && got == 0) trace(9, dmach[idx].mode, dmach[idx].count); break; }
        if (dmach[idx].count == 0) {
            if (!(dmach[idx].mode & DMA_AUTOINIT) || !dmach[idx].base_count) break;
            dmach[idx].addr = dmach[idx].base_addr;
            dmach[idx].count = dmach[idx].base_count;
        }
        if (xf.done == 0 && got == 0) trace(4, dmach[idx].addr, (dmach[idx].count << 8) | (dmach[idx].mode & 0xFF));
        k = n - got;
        if (k > dmach[idx].count) k = dmach[idx].count;
        rd = dma_at(idx, dmach[idx].addr, k);       /* awe.7: never a raw VDMAD address */
        if (!rd) silence(k);
        else if (xf.record) mset((void *)rd, xf.bits == 16 ? 0 : 0x80, k);
        else convert((const u8 *)rd, k);
        dmach[idx].addr += k; dmach[idx].count -= k; got += k;
        if (dmach[idx].count == 0) {
            if (!(dmach[idx].mode & DMA_AUTOINIT)) dmach[idx].mode |= DMA_MASKED;
            else if (dmach[idx].base_count) {
                /* beta.134-awe.2: an 8237 reloads at terminal count, not at the next byte. Lazily, the IRQ handler saw
                 * the address at the buffer's END; HMI SOS (Descent) then rewrites only the count register, VDMAD
                 * reported that end address and it became the new base: +4 KB per IRQ race, reads ran past the buffer
                 * into zeroed memory = full-scale DC (8-bit 00h), AWE32 music clipped on it = loud static. */
                dmach[idx].addr = dmach[idx].base_addr;
                dmach[idx].count = dmach[idx].base_count;
            }
        }
        if (sh) sh->dma_bytes += k;
    }
    if (got) dma_push(idx);
    return got;
}

void __cdecl sc_tick(void)
{
    u32 now = vxd_time_us();
    if (sh) sh->now_us = now;
    if (xf.active && !xf.paused) {
        u32 target = vxd_muldiv(now - xf.start_us, xf.bps, 1000000UL);
        u32 todo = target > xf.consumed ? target - xf.consumed : 0;
        int stalled = 0;
        if (todo > 2000) trace(5, target, xf.consumed);
        if (todo > xf.bps / 4) todo = xf.bps / 4;          /* never more than 250 ms at once */
        while (todo && xf.active) {
            u32 n = xf.block - xf.done, got;
            if (n > todo) n = todo;
            got = xf.bits ? xf_pull(n) : n;
            xf.done += got; xf.consumed += got; todo -= got; c_dmab += got;
            if (xf.done >= xf.block) {
                xf.done = 0;
                trace(3, xf.consumed, now - xf.start_us);
                raise_irq(xf.bits == 16);
                if (!xf.autoinit) { xf_stop(); break; }
            }
            if (got < n) { stalled = 1; break; }
        }
        if (xf.active) {
            if (stalled || target > xf.consumed + xf.bps / 4) xf_rebase(now);
            if (xf.consumed >= xf.bps * 4) {               /* keep the numbers small */
                xf.start_us += vxd_muldiv(xf.consumed, 1000000UL, xf.bps);
                xf.consumed = 0;
            }
        }
    }
    if (xf.active) vxd_timer_arm(1);
}

/* VDMAD callback. why = 1/2/3: the program is reading the count, page or
 * address register (restore our position over VDMAD's recalculation);
 * anything else: the program changed the channel (reload it). */
void __cdecl sc_dma_changed(int idx, u32 vm, u32 why)
{
    u32 addr, count, mode;
    trace(7, why, idx);
    why &= 0xFF;
    if (why >= 1 && why <= 3) {
        if (sh) sh->debug[11 + (dmach[idx].valid ? 0 : 1)]++;
        trace(11, dmach[idx].valid, BUILD_ID);
        if (dmach[idx].valid) {
            dma_set(idx, vm);
            if (idx && vxd_dma_get(idx, vm, &addr, &count, &mode) && sh) { sh->debug[13] = count; sh->debug[14] = mode; sh->debug[15] = dmach[idx].count; }
            if (idx && vxd_dma_get(idx, vm, &addr, &count, &mode))
                trace(10, dmach[idx].count | (dmach[idx].mode << 20), count | (mode << 20));
        }
        return;
    }
    if (!vxd_dma_get(idx, vm, &addr, &count, &mode)) return;
    count = clamp_count(idx, count);
    trace(6, ((u32)idx << 8) | (mode & 0xFF), count);
    /* beta.134-awe.2: a mask/mode write reads back our own position. A real 8237 keeps its base address/count
     * until the program writes them; taking the position as the new base walked the buffer forward 4 KB per race
     * (Descent + AWE32, D810: reads ran past the buffer into zeroed memory = full-scale DC, AWE clipped on it). */
    if (dmach[idx].valid && dmach[idx].base_count && (mode & DMA_AUTOINIT) &&
        addr == dma_pushed_addr[idx] && count == dma_pushed_count[idx]) {
        dmach[idx].mode = mode;
        c_dmakeep++;
        return;
    }
    dmach[idx].addr = addr; dmach[idx].count = count; dmach[idx].mode = mode;
    dmach[idx].valid = 1;
    if (!(mode & DMA_MASKED)) {
        u32 k;
        dmach[idx].base_addr = addr;
        dmach[idx].base_count = count;
        if (sh) { sh->debug[8] = addr; sh->debug[9] = count; sh->debug[10] = mode; }
        k = dma_prove(idx, vm, addr, count);          /* awe.7: lock or alias it here, in VM context */
        if (dbg_level && k != DMA_NEW + DMA_LOCKED && (k & DMA_NEW))
            dbg('I', (k & 0xFF) == DMA_PHYS ? "DMA %u: physical address %08X (%u bytes, VDS lock), read through %08X"
                                            : "DMA %u: address %08X (%u bytes) not readable, silence (%08X)",
                idx ? (u32)cfg.dma16 : (u32)cfg.dma8, addr, count, dma_at(idx, addr, 1));
    }
}

/* VPICD EOI callback */
void __cdecl sc_eoi(u32 vm)
{
    (void)vm;
    lower_line();
}

/* ---- DSP commands ---- */
static void dsp_reset(void)
{
    if (xf.active) ev_put(EV_RESET, 0, 0, 0);
    if (xf.active) xf_idle_since = vxd_time_us();
    xf.active = 0;
    if (sh) sh->dma_active = 0;
    dsp.cmd = -1; dsp.need = 0; dsp.np = 0;
    dsp.outn = dsp.outp = 0;
    dsp.highspeed = 0;
    dsp.midi_uart = 0;
    dsp.dmaid_a = 0xAA; dsp.dmaid_x = 0x96;
    dsp.speaker = dsp.version >= 0x400 ? 1 : 0;
    dsp.adpcm_useref = 0;
    irq_status = 0;
    lower_line();
    mixer()[0x0E] &= ~2;
}

static int stereo8(void) { return (dsp.version >= 0x300 && dsp.version < 0x400 && stereo_bit()) ? 2 : 1; }

static u32 len16(void) { return (u32)dsp.p[0] | ((u32)dsp.p[1] << 8); }

/* parameter bytes each command takes */
static int params_for(u8 c)
{
    if (c >= 0xB0 && c <= 0xCF) return 3;
    switch (c) {
    case 0x10: case 0x38: case 0x40: case 0xE0: case 0xE2: case 0xE4: case 0x0F: case 0xF9:
        return 1;
    case 0x14: case 0x16: case 0x17: case 0x24: case 0x41: case 0x42: case 0x48:
    case 0x74: case 0x75: case 0x76: case 0x77: case 0x80: case 0x05: case 0x0E:
        return 2;
    }
    return 0;
}

static void dsp_dma_id(u8 v)
{
    dsp.dmaid_a = (u8)(dsp.dmaid_a + (v ^ dsp.dmaid_x));
    dsp.dmaid_x = (u8)((dsp.dmaid_x >> 2) | (dsp.dmaid_x << 6));
    if (!(trapped & ST_OK_DMA8) || !dmach[0].valid) return;
    if ((dmach[0].mode & DMA_MASKED) || !dmach[0].count) return;
    { u32 rd = dma_at(0, dmach[0].addr, 1); if (rd) *(volatile u8 *)rd = dsp.dmaid_a; else c_dmabad++; }
    dmach[0].addr++; dmach[0].count--;
    if (!dmach[0].count && !(dmach[0].mode & DMA_AUTOINIT)) dmach[0].mode |= DMA_MASKED;
    dma_push(0);
}

static void dsp_exec(u8 c)
{
    u8 *p = dsp.p;
    switch (c) {
    /* --- output --- */
    case 0x10: ev_put(EV_DAC, p[0], 0, 0); break;
    case 0x14: xf_start(8, stereo8(), 0, 0, len16() + 1, 0); break;
    case 0x1C: xf_start(8, stereo8(), 0, 1, dsp.blocksize, 0); break;
    case 0x90: dsp.highspeed = 1; xf_start(8, stereo8(), 0, 1, dsp.blocksize, 0); break;
    case 0x91: dsp.highspeed = 1; xf_start(8, stereo8(), 0, 0, dsp.blocksize, 0); break;
    case 0x16: case 0x17:
        dsp.adpcm_useref = (c == 0x17); dsp.adpcm_step = 0;
        xf_start(2, 1, 0, 0, len16() + 1, 0); break;
    case 0x74: case 0x75:
        dsp.adpcm_useref = (c == 0x75); dsp.adpcm_step = 0;
        xf_start(4, 1, 0, 0, len16() + 1, 0); break;
    case 0x76: case 0x77:
        dsp.adpcm_useref = (c == 0x77); dsp.adpcm_step = 0;
        xf_start(3, 1, 0, 0, len16() + 1, 0); break;
    case 0x1F: dsp.adpcm_useref = 1; dsp.adpcm_step = 0; xf_start(2, 1, 0, 1, dsp.blocksize, 0); break;
    case 0x7D: dsp.adpcm_useref = 1; dsp.adpcm_step = 0; xf_start(4, 1, 0, 1, dsp.blocksize, 0); break;
    case 0x7F: dsp.adpcm_useref = 1; dsp.adpcm_step = 0; xf_start(3, 1, 0, 1, dsp.blocksize, 0); break;
    case 0x80: xf_start(0, 1, 0, 0, len16() + 1, 0); break;
    /* --- input: the buffer is filled with silence --- */
    case 0x20: dsp_reply(0x80); break;
    case 0x24: xf_start(8, stereo8(), 0, 0, len16() + 1, 1); break;
    case 0x2C: case 0x98: xf_start(8, stereo8(), 0, 1, dsp.blocksize, 1); break;
    case 0x99: xf_start(8, stereo8(), 0, 0, dsp.blocksize, 1); break;
    /* --- MIDI --- */
    case 0x30: case 0x31: break;
    case 0x34: case 0x35: case 0x36: case 0x37: dsp.midi_uart = 1; break;
    case 0x38: ev_put(EV_MIDI, p[0], 0, 1); break;
    /* --- rate and size --- */
    case 0x40:
        dsp.time_const = p[0]; dsp.use_tc = 1; update_tc_rate(); break;
    case 0x41: case 0x42:
        dsp.rate = ((u32)p[0] << 8) | p[1]; dsp.use_tc = 0;
        if (dsp.rate < 1000) dsp.rate = 1000;
        break;
    case 0x48: dsp.blocksize = len16() + 1; break;
    /* --- control --- */
    case 0xD0: if (xf.active && xf.bits != 16) xf.paused = 1; break;
    case 0xD4: case 0x45:
        if (xf.active && xf.paused) { xf.paused = 0; xf_rebase(vxd_time_us()); vxd_timer_arm(1); }
        break;
    case 0xD5: if (xf.active && xf.bits == 16) xf.paused = 1; break;
    case 0xD6: case 0x47:
        if (xf.active && xf.paused) { xf.paused = 0; xf_rebase(vxd_time_us()); vxd_timer_arm(1); }
        break;
    case 0xD1: dsp.speaker = 1; ev_put(EV_SPEAKER, 1, 0, 0); break;
    case 0xD3: dsp.speaker = 0; ev_put(EV_SPEAKER, 0, 0, 0); break;
    case 0xD8: dsp_reply(dsp.speaker ? 0xFF : 0x00); break;
    case 0xD9: case 0xDA: if (xf.active) xf.autoinit = 0; break;   /* stop after this block */
    /* --- identification --- */
    case 0xE0: dsp_reply((u8)~p[0]); break;
    case 0xE1: dsp_reply((u8)(dsp.version >> 8)); dsp_reply((u8)dsp.version); break;
    case 0xE2: dsp_dma_id(p[0]); break;
    case 0xE3: {
        int i;
        for (i = 0; copyright[i]; i++) dsp_reply((u8)copyright[i]);
        dsp_reply(0);
        break;
    }
    case 0xE4: dsp.test_reg = p[0]; break;
    case 0xE8: dsp_reply(dsp.test_reg); break;
    case 0xF2: raise_irq(0); break;
    case 0xF3: if (dsp.version >= 0x400) raise_irq(1); break;
    case 0xF1: dsp_reply(0); break;
    case 0xF8: dsp_reply(0); break;
    case 0x0F: dsp_reply(0); break;           /* SB16 ASP register read */
    case 0x04: dsp_reply(0xFF); break;        /* SB16 DSP status */
    default:
        if (c >= 0xB0 && c <= 0xCF && dsp.version >= 0x400) {
            int sixteen = c < 0xC0;
            int autoinit = (c & 0x04) != 0;
            int record = (c & 0x08) != 0;
            int chans = (p[0] & 0x20) ? 2 : 1;
            int sign = (p[0] & 0x10) != 0;
            u32 n = ((u32)p[1] | ((u32)p[2] << 8)) + 1;
            xf_start(sixteen ? 16 : 8, chans, sign, autoinit, n * (sixteen ? 2 : 1), record);
        }
        break;
    }
}

static void dsp_write(u8 v)
{
    if (dsp.highspeed && xf.active) return;            /* high-speed mode ignores commands */
    if (dsp.midi_uart && dsp.cmd < 0) { ev_put(EV_MIDI, v, 0, 1); return; }
    if (dsp.cmd < 0) {
        if (sh) sh->dsp_cmds++;
        dsp.np = 0;
        dsp.need = params_for(v);
        if (!dsp.need) { dsp_exec(v); return; }
        dsp.cmd = v;
        return;
    }
    dsp.p[dsp.np++] = v;
    if (--dsp.need <= 0) {
        u8 c = (u8)dsp.cmd;
        dsp.cmd = -1;
        dsp_exec(c);
    }
}

static u8 dsp_read_data(void)
{
    if (dsp.outp < dsp.outn) {
        u8 v = dsp.out[dsp.outp++];
        if (dsp.outp >= dsp.outn) dsp.outp = dsp.outn = 0;
        return v;
    }
    return 0xFF;
}

/* ====================================================================== */
/* port dispatch (called by the I/O trap stub for byte I/O)               */
/* ====================================================================== */
/* ====================================================================== */
/* game port 201h and INT 15h AH=84h for DOS boxes                        */
/* (the stick values come from the helper, which reads the Windows        */
/* joystick API; Windows' own programs keep the real port)                */
/* ====================================================================== */
static u32 joy_t0, sys_vm, joy_port = 0x201;


/* NUKEDJOY.VXD (VJoyD minidriver) finds the shared block through our DDB */
extern u32 SC55W_DDB[];
#pragma aux SC55W_DDB "*"
#define DDB_RSV1 17
#define DDB_RSV2 18
static void ddb_export(SC55W_SHARED *p)
{
    if (p) { SC55W_DDB[DDB_RSV1] = (u32)p; SC55W_DDB[DDB_RSV2] = SC55W_DDB_MAGIC; }
    else { SC55W_DDB[DDB_RSV2] = 0; SC55W_DDB[DDB_RSV1] = 0; }
}
static u32 vol_saved = 0xFFFFFFFFUL, vol_set;
static u32 awevol_saved = 0xFFFFFFFFUL, awevol_set;   /* "AWE32 MIDI Synth" volume (IF 11) */

static u8 joy_read(void)
{
    u32 dt = vxd_time_us() - joy_t0;
    u8 v = 0;
    int i;
    for (i = 0; i < 4; i++) {
        /* an axis bit stays 1 for 8..1008 us after a write, by stick position;
           no stick: it never drops, as on a real port */
        if (!(sh->joy_present & (1 << (i >> 1)))) { v |= (u8)(1 << i); continue; }
        if (dt < 8 + (u32)sh->joy_axis[i] * 1000u / 65535u) v |= (u8)(1 << i);
    }
    if (sh->joy_mode == 3) {                       /* GrIP: no axes, frames on the button lines */
        u32 n = sh->joy_grip_n++, bit = (n >> 2) % 24, clk = !((n >> 1) & 1), k;
        v = 0x0F;
        for (k = 0; k < 2; k++) {
            u32 f = sh->joy_grip[k];
            if (!f) { v |= (u8)(0x30 << (k * 2)); continue; }
            if (clk) v |= (u8)(0x10 << (k * 2));
            if ((f >> bit) & 1) v |= (u8)(0x20 << (k * 2));
        }
        sh->joy_reads++;
        return v;
    }
    v |= (u8)((~sh->joy_buttons & 0x0F) << 4);    /* buttons: 0 = pressed */
    sh->joy_reads++;
    return v;
}

/* INT 15h AH=84h from the asm hook; returns 1 when answered */
int __cdecl sc_int15(u32 vm, u8 *cl)
{
    u32 *eax = (u32 *)(cl + 0x1C), *ebx = (u32 *)(cl + 0x10), *ecx = (u32 *)(cl + 0x18),
        *edx = (u32 *)(cl + 0x14), *efl = (u32 *)(cl + 0x2C);
    u32 dx = *edx & 0xFFFF;
    if (!sh || !(trapped & ST_OK_JBIOS) || vm == sys_vm || !sh->joy_present) return 0;
    if (dx == 0) {                                  /* buttons: AL bits 4-7, 0 = pressed */
        *eax = (*eax & 0xFFFFFF00UL) | (u8)((~sh->joy_buttons & 0x0F) << 4);
    } else if (dx == 1) {                           /* axes: AX BX CX DX, 0..255 */
        u32 a[4];
        int i;
        for (i = 0; i < 4; i++) a[i] = (sh->joy_present & (1 << (i >> 1))) ? (u32)sh->joy_axis[i] >> 8 : 0;
        *eax = (*eax & 0xFFFF0000UL) | a[0];
        *ebx = (*ebx & 0xFFFF0000UL) | a[1];
        *ecx = (*ecx & 0xFFFF0000UL) | a[2];
        *edx = (*edx & 0xFFFF0000UL) | a[3];
    } else return 0;
    *efl &= ~1UL;
    sh->joy_reads++;
    return 1;
}

u32 __cdecl sc_in(u32 vm, u32 port)
{
    u32 off;
    if (awe_port(port)) return awe_in8(port);
    if ((trapped & ST_OK_JOY) && port == joy_port) {
        c_joy++;                                      /* debug link S-line counts: one add, link on or off */
        if (vm == sys_vm && !(cfg.joy & 8)) return vxd_port_in(port);
        return joy_read();
    }
    if ((trapped & ST_OK_SB) && port >= cfg.sb_port && port < (u32)cfg.sb_port + 16) {
        off = port - cfg.sb_port;
        c_sb++;
        switch (off) {
        case 0x0: case 0x2: case 0x8: return cfg.opl ? opl_read_status() : 0xFF;
        case 0x1: case 0x3: case 0x9: return 0xFF;
        case 0x4: return dsp.version >= 0x300 ? mix_index : 0xFF;
        case 0x5: return dsp.version >= 0x300 ? mixer_read() : 0xFF;
        case 0x6: return 0xFF;
        case 0xA: return dsp_read_data();
        case 0xC: dsp.ws = (u8)(dsp.ws + 0x80); return (u8)(dsp.ws | 0x7F);
        case 0xE: c_ack++; ack_irq(0); return (u8)(dsp.outp < dsp.outn ? 0xFF : 0x7F);
        case 0xF: c_ack++; ack_irq(1); return 0xFF;
        }
        return 0xFF;
    }
    if ((trapped & ST_OK_OPL) && port >= 0x388 && port <= 0x38B) {
        c_opl++;
        return (port == 0x388) ? opl_read_status() : 0xFF;
    }
    if ((trapped & ST_OK_MPU) && (port == cfg.mpu_port || port == (u32)cfg.mpu_port + 1)) {
        c_mpu++;
        return mpu_read(port);
    }
    (void)vm;
    return 0xFF;
}

void __cdecl sc_out(u32 vm, u32 port, u32 val)
{
    u8 v = (u8)val;
    u32 off;
    if (awe_port(port)) { awe_out8(port, v); return; }
    if ((trapped & ST_OK_JOY) && port == joy_port) {
        c_joy++;
        if (vm == sys_vm && !(cfg.joy & 8)) vxd_port_out(port, val);
        else joy_t0 = vxd_time_us();
        return;
    }
    if ((trapped & ST_OK_SB) && port >= cfg.sb_port && port < (u32)cfg.sb_port + 16) {
        off = port - cfg.sb_port;
        c_sb++;
        switch (off) {
        case 0x0: case 0x8: if (cfg.opl) opl_index[0] = v; return;
        case 0x1: case 0x9: if (cfg.opl) opl_write_data(0, v); return;
        case 0x2: if (cfg.opl && dsp.version >= 0x300) opl_index[1] = v; return;
        case 0x3: if (cfg.opl && dsp.version >= 0x300) opl_write_data(1, v); return;
        case 0x4: mix_index = v; return;
        case 0x5: if (dsp.version >= 0x300) mixer_write(v); return;
        case 0x6:
            if (dbg_level && (v & 1) && vm != owner_vm) dbg('I', "vm=%08X uses the Sound Blaster (DSP reset)", vm);
            owner_vm = vm;
            if (v & 1) { dsp.reset_state = 1; dsp_reset(); }
            else if (dsp.reset_state == 1) { dsp.reset_state = 0; dsp.outn = dsp.outp = 0; dsp_reply(0xAA); }
            return;
        case 0xC: owner_vm = vm; if (sh) sh->last_vm = vm; dsp_write(v); return;
        }
        return;
    }
    if ((trapped & ST_OK_OPL) && port >= 0x388 && port <= 0x38B) {
        int bank = (port >= 0x38A) ? 1 : 0;
        c_opl++;
        if (port & 1) opl_write_data(bank, v);
        else opl_index[bank] = v;
        return;
    }
    if ((trapped & ST_OK_MPU) && (port == cfg.mpu_port || port == (u32)cfg.mpu_port + 1)) {
        last_mpu_vm = vm; c_mpu++;
        mpu_write(port, v);
        return;
    }
}

#include "dbg98.c"

/* ====================================================================== */
/* attach / detach                                                        */
/* ====================================================================== */
static int trap_range(u32 base, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++) {
        if (vxd_install_io(base + i) != 0) {
            while (i--) vxd_remove_io(base + i);
            return 0;
        }
    }
    return 1;
}

/* ====================================================================== */
/* programs in DOS boxes (INT 21h EXEC), for the game pad layouts          */
/* ====================================================================== */
#define NVMS 8
static struct { u32 vm, serial, depth; SC55W_PROG prog[SC55W_NPROG]; } vms[NVMS];
static u32 prog_serial, hooked21;
static int nest_busy;
static u8 nest_save[256], dta_save[128];

static u8 *v86(u32 vm, u32 seg, u32 off)
{
    return (u8 *)(*(u32 *)(vm + 4) + ((seg & 0xFFFF) << 4) + (off & 0xFFFF));   /* CB_High_Linear */
}

static int vm_slot(u32 vm, int make)
{
    int i, fr = -1;
    for (i = 0; i < NVMS; i++) {
        if (vms[i].vm == vm) return i;
        if (!vms[i].vm && fr < 0) fr = i;
    }
    if (!make) return -1;
    if (fr < 0) fr = (int)(prog_serial % NVMS);       /* full: reuse one */
    mset(&vms[fr], 0, sizeof vms[fr]);
    vms[fr].vm = vm;
    return fr;
}

static SC55W_AWE *aw;     /* (defined with the AWE32 code below) */
void __cdecl sc_vm_gone(u32 vm)
{
    int i = vm_slot(vm, 0);
    if (i >= 0) vms[i].vm = 0;
    if (aw && aw->vm == vm) { aw->vm = 0; aw->vm_gone++; }   /* the AWE32 MIDI Synth may take the EMU8000 back */
    if (vm && vm == owner_vm) {     /* awe.7: its DMA buffer goes with it - the timer read it after it was freed (0E in convert) */
        if (xf.active) xf_stop();
        dmach[0].valid = dmach[1].valid = 0;
        dma_unprove(0); dma_unprove(1);
        irq_line = 0; owner_vm = 0;
        if (dbg_level) dbg('I', "DOS box gone while it owned the Sound Blaster: DMA stopped");
    }
}

/* Create_VM (7) / VM_Not_Executeable (0Bh) / Destroy_VM (0Ch) */
void __cdecl sc_vm_msg(u32 vm, u32 msg)
{
    if (msg == 0x0B || msg == 0x0C) sc_vm_gone(vm);   /* VM_Not_Executeable (0Bh) comes first: stop reading its memory then */
    if (dbg_level && msg != 0x0B) dbg('I', msg == 0x0C ? "DOS box stop vm=%08X" : "DOS box start vm=%08X", vm);
}

/* Sys_Dynamic_Device_Init: the debug link's clock starts here */
void __cdecl sc_dyn_init(void)
{
    load_ms = vxd_time_ms();
}

/* AX=4B00h EXEC (before DOS runs it): full name and size with nested DOS calls */
static void note_exec(u32 vm, u8 *cl)
{
    u32 *r_eax = (u32 *)(cl + 0x1C), *r_ecx = (u32 *)(cl + 0x18), *r_edx = (u32 *)(cl + 0x14),
        *r_esi = (u32 *)(cl + 0x04), *r_edi = (u32 *)(cl + 0x00), *r_ebx = (u32 *)(cl + 0x10),
        *r_es = (u32 *)(cl + 0x38), *r_ds = (u32 *)(cl + 0x3C), *r_efl = (u32 *)(cl + 0x2C);
    u32 pseg = *r_ds & 0xFFFF, poff = *r_edx & 0xFFFF, dseg, doff, size = 0;
    u8 *dta, full[128];
    int i, ok = 0, slot;
    if (nest_busy) return;
    nest_busy = 1;
    full[0] = 0;
    vxd_nest_begin(nest_save);
    *r_eax = 0x2F00;                                  /* DTA -> ES:BX */
    vxd_nest_int21();
    dseg = *r_es & 0xFFFF; doff = *r_ebx & 0xFFFF;
    dta = v86(vm, dseg, doff);
    mcpy(dta_save, dta, 128);
    *r_eax = 0x6000; *r_ds = pseg; *r_esi = poff; *r_es = dseg; *r_edi = doff;   /* TRUENAME */
    vxd_nest_int21();
    if (!(*r_efl & 1)) { mcpy(full, dta, 128); full[127] = 0; }
    *r_eax = 0x4E00; *r_ecx = 0x27; *r_ds = pseg; *r_edx = poff;                /* FINDFIRST */
    vxd_nest_int21();
    if (!(*r_efl & 1)) { size = *(u32 *)(dta + 0x1A); ok = full[0] != 0; }
    mcpy(dta, dta_save, 128);
    vxd_nest_end(nest_save);
    nest_busy = 0;
    if (!ok) return;
    slot = vm_slot(vm, 1);
    if (vms[slot].depth == SC55W_NPROG) {             /* deep: drop the oldest */
        for (i = 1; i < SC55W_NPROG; i++) vms[slot].prog[i - 1] = vms[slot].prog[i];
        vms[slot].depth--;
    }
    vms[slot].prog[vms[slot].depth].size = size;
    mcpy(vms[slot].prog[vms[slot].depth].path, full, 128);
    vms[slot].depth++;
    vms[slot].serial = ++prog_serial;
    if (dbg_level) dbg('I', "vm=%08X runs %s (%u bytes)", vm, (const char *)full, size);
}

/* from the asm INT 21h hook: AX=4B00h, AH=4Ch / 31h / 00h */
void __cdecl sc_int21(u32 vm, u8 *cl)
{
    u32 ax = *(u32 *)(cl + 0x1C) & 0xFFFF;
    int slot;
    if (!hooked21 || vm == sys_vm) return;
    if ((ax >> 8) == 0x4B) {
        if ((ax & 0xFF) == 0) note_exec(vm, cl);
        return;
    }
    slot = vm_slot(vm, 0);                            /* a program ends */
    if (slot >= 0 && vms[slot].depth) {
        vms[slot].depth--;
        vms[slot].serial = ++prog_serial;
        if (dbg_level) dbg('I', "vm=%08X program ends (AH=%02Xh)", vm, ax >> 8);
    }
}

static void untrap_range(u32 base, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++) vxd_remove_io(base + i);
}

/* ====================================================================== */
/* AWE32 / EMU8000 (AWE line): ports base+0..3, +400h..403h, +800h..803h   */
/* ====================================================================== */
/* see sc55wif.h SC55W_AWE: writes -> AWE ring (the helper's emu8k.c renders them); reads are answered here at
   once from the register mirror. The sample-RAM streams and WC are the VxD's own. (awe.3 also measured blocking
   the DOS box until the helper answered: 4-32x slower, WC wrong - see HANDOFF; mirror only.) */
static SC55W_AWE *aw;
static u32 aw_size, awe_base, trapped_awe;
static u16 *aw_rom, *aw_ram;
static u32 aw_ram_end, aw_ram_alloc;       /* word addresses: end of RAM, end of the allocated blocks */
static u32 aw_reg[4][8][32];               /* raw register file as written (Data0..Data3, reg, channel) */
static u32 aw_wev[4][32];                  /* AWE ring position + 1 of the last write to CPF / CVCF / CCCA / VTFT */
static u32 aw_non[32];                     /* beta.131-awe.4: ring position + 1 of the last note-on (DCYSUSV bit 7 clear) */
static u32 aw_smalr, aw_smarr, aw_smalw, aw_smarw;
static u16 aw_smld_buf, aw_smrd_buf;
static u8  aw_ch, aw_rg, aw_rnd, aw_env[32];
static u8  aw_wl[6], aw_rl[6], aw_rv[6];   /* byte I/O: low byte written / high byte read, per word port */

#define AW_ADDR 0xFFFFFFUL

static void awe_ev(u32 idx, u16 v)
{
    u32 h = aw->ev_head;
    SC55W_AWEEV *e;
    if (h - aw->ev_tail >= AWERING_SIZE) { aw->overflow++; return; }
    e = &aw->ev[h & (AWERING_SIZE - 1)];
    e->time = vxd_time_us();
    e->val = v;
    e->idx = (u8)idx;
    aw->ev_head = h + 1;
}

static u16 awe_ram_rd(u32 a)
{
    a &= AW_ADDR;
    if (a < 0x80000UL) return aw_rom[a];
    if (a >= AWE_RAM_START && a < aw_ram_alloc) return aw_ram[a - AWE_RAM_START];
    return 0;
}

static void awe_ram_wr(u32 a, u16 w)
{
    a &= AW_ADDR;
    if (aw_ram_end <= AWE_RAM_START || a < AWE_RAM_START || a >= 0xFFFFE0UL) return;
    while (a >= aw_ram_end) a -= aw_ram_end - AWE_RAM_START;     /* wraps like the card (emu8k_ram_write) */
    aw_ram[a - AWE_RAM_START] = w;
    aw->ram_writes++;
}

static int awe_dword1(u32 r, u32 ch)   /* Data1/Data2 pair forms one dword */
{
    return r == 0 || (r == 1 && (ch == 9 || ch == 10 || ch == 13 || ch == 14 || (ch >= 20 && ch <= 23)));
}

/* the dynamic registers: the helper's snapshot unless the program wrote them since */
static int awe_fresh(int k, u32 ch) { u32 w = aw_wev[k][ch]; return w && (s32)(w - 1 - aw->snap_ev) >= 0; }
static u32 awe_cpf(u32 ch)  { return awe_fresh(0, ch) ? (aw_reg[0][0][ch] & 0xFFFF0000UL) | (aw->cpf[ch] & 0xFFFF) : aw->cpf[ch]; }
static u32 awe_cvcf(u32 ch) { return awe_fresh(1, ch) ? aw_reg[0][2][ch] : aw->cvcf[ch]; }
/* beta.131-awe.4: VTFT as the chip shows it (DOS awe.2 emu8k.c vtft_now): its envelope engine rewrites the targets
 * every sample. A note-on the helper has not rendered yet = the attack's start (volume target 0; 86Box 005Ch); else the
 * helper's live value unless the program wrote VTFT since. HMI SOS (Descent) picks the voice to take from VTFT: the
 * written initial attenuation (33D2h) made it take sounding voices (thin, wrong instruments). */
static u32 awe_vtft(u32 ch)
{
    u32 n = aw_non[ch];
    if (n && (s32)(n - 1 - aw->snap_ev) >= 0) return aw_reg[0][3][ch] & 0xFFFF;
    return awe_fresh(3, ch) ? aw_reg[0][3][ch] : aw->vtft[ch];
}
static u32 awe_ccca(u32 ch) { return awe_fresh(2, ch) ? aw_reg[1][0][ch] : (aw_reg[1][0][ch] & 0xFF000000UL) | (aw->ccca[ch] & AW_ADDR); }

static u32 awe_cfg1_raw(u32 ch)
{
    switch (ch) {
    case 20: return aw_smalr;
    case 21: return aw_smarr;
    case 22: return aw_smalw;
    case 23: return aw_smarw;
    }
    return aw_reg[1][1][ch];   /* HWCF4-7 */
}

/* emu8k_read() of the register file (p = Data port 0..3, r = register, ch = channel) */
static u32 awe_read(u32 p, u32 r, u32 ch)
{
    u32 h1, h2, h3;
    u16 v;
    switch (p) {
    case 0:
        if (r == 0) return awe_cpf(ch);
        if (r == 2) return awe_cvcf(ch);
        if (r == 3) return awe_vtft(ch);
        return aw_reg[0][r][ch];
    case 1:
        if (r == 0) return awe_ccca(ch);
        if (r == 1) {
            h1 = aw_reg[1][1][29]; h2 = aw_reg[1][1][30]; h3 = aw_reg[1][1][31];
            switch (ch) {
            case 9: case 10: case 13: case 14: case 20: case 21: case 22: case 23: return awe_cfg1_raw(ch);
            case 26: v = aw_smld_buf; aw_smld_buf = awe_ram_rd(aw_smalr); aw_smalr = (aw_smalr + 1) & AW_ADDR; aw->ram_reads++; return v;
            case 29: return (h1 & 0xFE) | (h3 & 1);
            case 30: return ((h2 >> 4) & 0x0E) | (h1 & 1) | ((h3 & 2) ? 0x10 : 0) | ((h3 & 4) ? 0x40 : 0) |
                            ((h3 & 8) ? 0x20 : 0) | ((h3 & 0x10) ? 0x80 : 0);
            case 31: return h2 & 0x1F;
            }
            return 0xFFFF;
        }
        return aw_reg[1][r][ch];
    case 2:
        if (r == 0) return 0xFFFF;
        if (r == 1) {
            if (ch == 26) { v = aw_smrd_buf; aw_smrd_buf = awe_ram_rd(aw_smarr); aw_smarr = (aw_smarr + 1) & AW_ADDR; aw->ram_reads++; return v; }
            if (ch == 27) return vxd_muldiv(vxd_time_us(), 441, 10000) & 0xFFFF;   /* WC: 44.1 kHz sample counter */
            return 0xFFFF;
        }
        return aw_reg[2][r][ch];
    default:
        if (r == 6) return 0xFFFF;
        if (r == 7) return 0x1C | ((aw_reg[3][7][0] & 2) ? 0xFF02 : 0);
        return aw_reg[3][r][ch];
    }
}


static u16 awe_rd16(u32 idx)
{
    u32 r = aw_rg, ch = aw_ch, d;
    aw->reads++;
    switch (idx) {
    case 5: aw_rnd = (u8)((aw_rnd + 1) & 0x1F); return (u16)(((0x80 | aw_rnd) << 8) | (r << 5) | ch);
    case 0: case 1: d = awe_read(0, r, ch); return (u16)(idx == 1 ? d >> 16 : d);
    case 2: case 3:
        if (awe_dword1(r, ch)) {
            d = r == 0 ? awe_ccca(ch) : awe_cfg1_raw(ch);
            return (u16)(idx == 3 ? d >> 16 : d);
        }
        return (u16)awe_read(idx == 2 ? 1 : 2, r, ch);
    }
    return (u16)awe_read(3, r, ch);
}

static void awe_wr16(u32 idx, u16 w)
{
    u32 r = aw_rg, ch = aw_ch, p, d, *m;
    aw->writes++;
    if (idx == 5) { aw_ch = (u8)(w & 31); aw_rg = (u8)((w >> 5) & 7); awe_ev(idx, w); return; }
    if (r == 1 && (idx == 2 || idx == 3)) {
        /* sample-RAM streams: the VxD's own, never through the ring */
        if (idx == 2 && ch == 26) { awe_ram_wr(aw_smalw, w); aw_smalw = (aw_smalw + 1) & AW_ADDR; return; }
        if (idx == 3 && ch == 26) { awe_ram_wr(aw_smarw, w); aw_smarw = (aw_smarw + 1) & AW_ADDR; return; }
        if (ch >= 20 && ch <= 23) {
            u32 *a = ch == 20 ? &aw_smalr : ch == 21 ? &aw_smarr : ch == 22 ? &aw_smalw : &aw_smarw;
            *a = (idx == 3 ? (*a & 0xFFFF) | ((u32)(w & 0xFF) << 16) : (*a & 0xFFFF0000UL) | w) & AW_ADDR;
            return;
        }
    }
    awe_ev(idx, w);
    /* the mirror */
    if (idx <= 1) {
        m = &aw_reg[0][r][ch];
        d = r == 0 ? awe_cpf(ch) : r == 2 ? awe_cvcf(ch) : r == 3 ? awe_vtft(ch) : *m;
        *m = idx ? (d & 0xFFFF) | ((u32)w << 16) : (d & 0xFFFF0000UL) | w;
        if (r == 0) aw_wev[0][ch] = aw->ev_head;
        if (r == 2) aw_wev[1][ch] = aw->ev_head;
        if (r == 3) aw_wev[3][ch] = aw->ev_head;
        return;
    }
    if (idx <= 3 && awe_dword1(r, ch)) {
        m = &aw_reg[1][r][ch];
        d = r == 0 ? awe_ccca(ch) : *m;
        *m = idx == 3 ? (d & 0xFFFF) | ((u32)(r == 1 ? w & 0xFF : w) << 16) : (d & 0xFFFF0000UL) | w;
        if (r == 0) aw_wev[2][ch] = aw->ev_head;
        return;
    }
    p = idx == 2 ? 1 : idx == 3 ? 2 : 3;
    if (p == 3 && r == 7) { aw_reg[3][7][0] = w; return; }      /* ID: one register */
    aw_reg[p][r][ch] = w;
    if (p == 1 && r == 5) {   /* DCYSUSV: envelope on -> HWCF3 = 4 (emu8k_write: Doom / OpenCP never set it) */
        int was = aw_env[ch];
        aw_env[ch] = (u8)!(w & 0x80);
        if (aw_env[ch]) aw_non[ch] = aw->ev_head;   /* note-on: VTFT = attack start until rendered */
        if (aw_env[ch] && !was && aw_reg[1][1][31] != 4) aw_reg[1][1][31] = 4;
    }
}

/* byte ports: as DOS SBEMU's vawe.c (low byte latched until the high byte comes) */
static int awe_byteidx(u32 port, u32 *woff_idx)
{
    u32 off = port - awe_base, w;
    if (off < 4) w = off >> 1;
    else if (off - 0x400 < 4) w = 2 + ((off - 0x400) >> 1);
    else if (off - 0x800 < 4) w = 4 + ((off - 0x800) >> 1);
    else return -1;
    *woff_idx = w;
    return (int)(off & 1);
}

static u8 awe_in8(u32 port)
{
    u32 i; int hi = awe_byteidx(port, &i);
    u16 w;
    c_awe++;                                          /* debug link S-line awe=: one add, link on or off */
    if (hi < 0) return 0xFF;
    if (!hi) { w = awe_rd16(i); aw_rl[i] = (u8)(w >> 8); aw_rv[i] = 1; return (u8)w; }
    if (aw_rv[i]) { aw_rv[i] = 0; return aw_rl[i]; }
    return (u8)(awe_rd16(i) >> 8);
}

static void awe_out8(u32 port, u8 v)
{
    u32 i; int hi = awe_byteidx(port, &i);
    c_awe++;
    if (hi < 0) return;
    if (!hi) { aw_wl[i] = v; if (i == 5) awe_wr16(5, v); }
    else awe_wr16(i, (u16)(aw_wl[i] | (v << 8)));
    aw_rv[i] = 0;
}

static int awe_port(u32 port)
{
    u32 off = port - awe_base;
    return trapped_awe && (off < 4 || off - 0x400 < 4 || off - 0x800 < 4);
}

/* word I/O from the asm stub; bit 31 = not ours (split into bytes) */
u32 __cdecl sc_iow(u32 vm, u32 port, u32 val, u32 type)
{
    u32 i;
    if (!awe_port(port) || (port & 1) || awe_byteidx(port, &i) != 0) return 0x80000000UL;
    aw->vm = vm; c_awe++;                             /* one count per word access (bytes counted in awe_in8/out8) */
    if (type == 0x0C) { awe_wr16(i, (u16)val); aw_rv[i] = 0; return 0; }
    return awe_rd16(i);
}

static void awe_reset_mirror(void)
{
    u32 ch;
    mset(aw_reg, 0, sizeof aw_reg);
    mset(aw_wev, 0, sizeof aw_wev);
    mset(aw_non, 0, sizeof aw_non);
    mset(aw_env, 0, sizeof aw_env);
    mset(aw_rv, 0, sizeof aw_rv);
    for (ch = 0; ch < 32; ch++) {
        aw_reg[1][5][ch] = ch < 30 ? 0x807F : 0x80;   /* DCYSUSV as AWEUTIL /S leaves it (awe.2 emu8k.c): 0-29 released
                                                         807Fh, 30/31 DRAM refresh 0080h; the SDK drivers (Duke, Descent)
                                                         only take voices with bit 7 set, 0080h gave Duke 2 of 30 */
        aw_reg[0][3][ch] = 0xFFFF;     /* VTFT: filter target open */
        aw_reg[2][4][ch] = 0x8000;     /* ATKHLDV */
        aw_reg[2][6][ch] = 0x8000;     /* ATKHLD */
        aw->cvcf[ch] = 0xFFFF;
        aw->vtft[ch] = 0xFFFF;         /* volume target 0, filter open: an idle voice */
    }
    aw_reg[1][1][29] = 0x59; aw_reg[1][1][30] = 0x20; aw_reg[1][1][31] = 0;   /* HWCF1-3 */
    aw_smalr = aw_smarr = aw_smalw = aw_smarw = 0;
    aw_smld_buf = aw_smrd_buf = 0;
    aw_ch = aw_rg = 0;
}

static void awe_untrap(void)
{
    u32 i;
    for (i = 0; i < 4; i++) { vxd_remove_io(awe_base + i); vxd_remove_io(awe_base + 0x400 + i); vxd_remove_io(awe_base + 0x800 + i); }
}

static u32 awe_attach(SC55W_SHARED *s)
{
    SC55W_AWE *a;
    if (!s->awe_port || !s->awe_addr) return 0;
    if (s->awe_port != 0x620 && s->awe_port != 0x640 && s->awe_port != 0x660 && s->awe_port != 0x680) return ST_ERR_AWEBLOCK;
    a = (SC55W_AWE *)vxd_map_block(s->awe_addr, s->awe_size);
    if (!a) return ST_ERR_AWEBLOCK;
    if (a->magic != SC55W_AWE_MAGIC || a->size != s->awe_size || a->rom_off < sizeof(SC55W_AWE) ||
        a->rom_off + 2 * 0x80000UL > a->size || a->ram_off < a->rom_off || a->ram_off + 2 * a->ram_alloc > a->size) {
        vxd_unmap_block((u32)a, s->awe_size);
        return ST_ERR_AWEBLOCK;
    }
    aw = a; aw_size = s->awe_size; awe_base = s->awe_port;
    aw_rom = (u16 *)((u8 *)a + a->rom_off);
    aw_ram = (u16 *)((u8 *)a + a->ram_off);
    aw_ram_end = AWE_RAM_START + a->ram_words;
    aw_ram_alloc = AWE_RAM_START + a->ram_alloc;
    awe_reset_mirror();
    if (trap_range(awe_base, 4)) {
        if (trap_range(awe_base + 0x400, 4)) {
            if (trap_range(awe_base + 0x800, 4)) { trapped_awe = 1; return ST_OK_AWE; }
            untrap_range(awe_base + 0x400, 4);
        }
        untrap_range(awe_base, 4);
    }
    return ST_ERR_AWEPORT;
}

/* serial debug link (dbg98.c), level 1, AWE line: the EMU8000 traps at attach; once a second (S line time, so
   nothing runs while the link is off) who has the chip, and while it is used its voices / sample RAM */
static u32 awe_dbg_vm, awe_dbg_gone, awe_dbg_ramw, awe_dbg_ov, awe_dbg_busy;
static void awe_dbg_attach(u32 st)
{
    SC55W_SHARED *s = sh;
    if (s && (st & ST_OK_AWE))
        dbg('I', "AWE32: EMU8000 ports %X-%X, %X-%X, %X-%X trapped, sample RAM %u KB", awe_base, awe_base + 3,
            awe_base + 0x400, awe_base + 0x403, awe_base + 0x800, awe_base + 0x803, aw ? aw->ram_words / 512 : 0);
    if (st & ST_ERR_AWEPORT)  dbg('E', "AWE32: EMU8000 ports %X/%X/%X belong to another driver (a real AWE card's?)",
                                  s ? s->awe_port : 0, s ? s->awe_port + 0x400 : 0, s ? s->awe_port + 0x800 : 0);
    if (st & ST_ERR_AWEBLOCK) dbg('E', "AWE32: bad EMU8000 block or port from SC55W (AWE32 off for DOS boxes)");
    awe_dbg_vm = aw ? aw->vm : 0; awe_dbg_gone = aw ? aw->vm_gone : 0;
    awe_dbg_ramw = aw ? aw->ram_writes : 0; awe_dbg_ov = aw ? aw->overflow : 0; awe_dbg_busy = 0;
}
static void awe_dbg_stats(u32 acc)
{
    u32 ch, v = 0, vm, rw, ov;
    if (!trapped_awe || !aw) return;
    vm = aw->vm; rw = aw->ram_writes; ov = aw->overflow;
    if (vm != awe_dbg_vm) {
        if (vm) dbg('I', "AWE32: DOS box vm=%08X takes the EMU8000 (the AWE32 MIDI Synth waits)", vm);
        else dbg('I', "AWE32: DOS box vm=%08X closed, the EMU8000 is free for the AWE32 MIDI Synth", awe_dbg_vm);
    } else if (aw->vm_gone != awe_dbg_gone && !vm)
        dbg('I', "AWE32: DOS box closed, the EMU8000 is free for the AWE32 MIDI Synth");
    for (ch = 0; ch < 32; ch++)                     /* DCYSUSV: bit 7 = envelope off, bit 15 = released */
        if (!(aw_reg[1][5][ch] & 0x8080)) v++;      /* = keys held on the DOS box's chip */
    if (acc || rw != awe_dbg_ramw || awe_dbg_busy)
        dbg('S', "awe vm=%08X ports=%u voices=%u/32 ramw=%u ram=%uK", vm, acc, v, rw - awe_dbg_ramw,
            aw->ram_words / 512);
    if (ov != awe_dbg_ov) dbg('E', "AWE32: EMU8000 event ring full, %u events lost (SC55W behind)", ov - awe_dbg_ov);
    awe_dbg_busy = acc || rw != awe_dbg_ramw;     /* one quiet line after use */
    awe_dbg_vm = vm; awe_dbg_gone = aw->vm_gone; awe_dbg_ramw = rw; awe_dbg_ov = ov;
}

static void awe_detach(void)
{
    if (trapped_awe) awe_untrap();
    trapped_awe = 0;
    if (aw) { SC55W_AWE *a = aw; aw = 0; vxd_unmap_block((u32)a, aw_size); }   /* aw = 0 first: the debug link's async
                                                                              time-out reads it (awe_dbg_stats) */
}

static void detach(void)
{
    xf.active = 0;
    lower_line();
    if (trapped & ST_OK_SB)  untrap_range(cfg.sb_port, 16);
    if (trapped & ST_OK_OPL) untrap_range(0x388, 4);
    if (trapped & ST_OK_MPU) untrap_range(cfg.mpu_port, 2);
    if (trapped & ST_OK_IRQ) vxd_unvirt_irq();
    if (trapped & ST_OK_DMA8) vxd_unvirt_dma(0);
    if (trapped & ST_OK_DMA16) vxd_unvirt_dma(1);
    dma_unprove(0); dma_unprove(1);
    if (trapped & ST_OK_JOY) vxd_remove_io(joy_port);
    if (trapped & ST_OK_JBIOS) vxd_hook_int15(0);
    if (hooked21) { vxd_hook_int21(0); hooked21 = 0; }
    if (min_on) { vxd_min_period(0); min_on = 0; }
    awe_detach();
    if (dbg_level && trapped) dbg('I', "detach: traps removed");
    trapped = 0;
    ddb_export(0);
    if (sh) { SC55W_SHARED *p = sh; sh = 0; vxd_unmap_block((u32)p, sh_size); }   /* sh = 0 first: the async link timer reads it */
}

static u32 attach(u32 user_addr)
{
    u32 st = 0;
    SC55W_SHARED *s;
    if (sh) return ST_ERR_BUSY;
    sh_size = sizeof(SC55W_SHARED);
    s = (SC55W_SHARED *)vxd_map_block(user_addr, sh_size);
    if (!s) return ST_ERR_LOCK;
    if (s->magic != SC55W_MAGIC || s->if_version != SC55W_IF_VERSION || s->size != sizeof(SC55W_SHARED)) {
        vxd_unmap_block((u32)s, sh_size);
        return ST_ERR_BLOCK;
    }
    mcpy(&cfg, &s->cfg, sizeof cfg);
    if (cfg.sbtype < 1 || cfg.sbtype > 6) cfg.sbtype = 6;
    mset(&dsp, 0, sizeof dsp);
    mset(&xf, 0, sizeof xf);
    mset(dmach, 0, sizeof dmach);
    dsp.version = dsp_versions[cfg.sbtype];
    dsp.cmd = -1;
    dsp.rate = 22050;
    dsp.blocksize = 0x800;
    irq_status = 0; irq_line = 0; owner_vm = 0;
    mpu_reset_state();
    opl_ctrl = opl_status = 0;
    pcm_rate_sent = 0;
    sh = s;
    sys_vm = vxd_sys_vm();
    s->midi_volume = vol_saved;
    s->midi_volume_set = vol_set;
    s->awe_midi_volume = awevol_saved;
    s->awe_midi_volume_set = awevol_set;
    mixer_reset();
    dsp_reset();

    if (cfg.sb_port) {
        if (trap_range(cfg.sb_port, 16)) st |= ST_OK_SB; else st |= ST_ERR_SBPORT;
    }
    if (cfg.opl) {
        if (trap_range(0x388, 4)) st |= ST_OK_OPL; else st |= ST_ERR_OPLPORT;
    }
    if (cfg.mpu_port) {
        if (trap_range(cfg.mpu_port, 2)) st |= ST_OK_MPU; else st |= ST_ERR_MPUPORT;
    }
    if (cfg.sb_port) {
        if (vxd_virt_irq(cfg.irq) == 0) st |= ST_OK_IRQ; else st |= ST_ERR_IRQ;
        if (vxd_virt_dma(0, cfg.dma8) == 0) st |= ST_OK_DMA8; else st |= ST_ERR_DMA8;
        if (cfg.dma16 && dsp.version >= 0x400) {
            if (vxd_virt_dma(1, cfg.dma16) == 0) st |= ST_OK_DMA16; else st |= ST_ERR_DMA16;
        }
    }
    joy_port = (cfg.joy_port >= 0x200 && cfg.joy_port <= 0x20F) ? cfg.joy_port : 0x201;
    if (cfg.joy & 1) {
        if (vxd_install_io(joy_port) == 0) st |= ST_OK_JOY; else st |= ST_ERR_JOYPORT;
    }
    if (cfg.joy & 2) {
        if (vxd_hook_int15(1) == 0) st |= ST_OK_JBIOS; else st |= ST_ERR_JBIOS;
    }
    if (cfg.joy & 4) {
        mset(vms, 0, sizeof vms);
        if (vxd_hook_int21(1) == 0) { st |= ST_OK_PROG; hooked21 = 1; } else st |= ST_ERR_PROG;
    }
    st |= awe_attach(s);
    trapped = st & 0xFF;
    s->attach_status = st;
    if (dbg_level) dbg_attach(st);
    s->now_us = vxd_time_us();
    ddb_export(s);
    return st;
}

/* ====================================================================== */
/* DeviceIoControl                                                        */
/* ====================================================================== */
/* returns number of bytes written to out, or -1 for an unknown code */
int __cdecl sc_ioctl(u32 code, u8 *in, u32 inlen, u8 *out, u32 outlen)
{
    switch (code) {
    case 0:            /* DIOC_OPEN */
        return 0;
    case 0xFFFFFFFFUL: /* DIOC_CLOSEHANDLE: the helper went away */
        detach();
        return 0;
    case IOCTL_SC55W_VERSION:
        if (outlen >= 4) { *(u32 *)out = SC55W_IF_VERSION; }
        if (outlen >= 8) { *(u32 *)(out + 4) = BUILD_ID; return 8; }
        return outlen >= 4 ? 4 : 0;
    case IOCTL_SC55W_ATTACH: {
        u32 st;
        if (inlen < 4) return -1;
        st = attach(*(u32 *)in);
        if (outlen >= 4) { *(u32 *)out = st; return 4; }
        return 0;
    }
    case IOCTL_SC55W_DETACH:
        detach();
        return 0;
    case IOCTL_SC55W_TIME: {
        u32 now = vxd_time_us();
        period_check(now);
        if (outlen >= 4) { *(u32 *)out = now; return 4; }
        return 0;
    }
    case IOCTL_SC55W_MIDI: {
        u32 i;
        for (i = 0; i < inlen; i++) ev_put(EV_MIDI, in[i], 0, 0);
        return 0;
    }
    case IOCTL_SC55W_RESET:
        dsp_reset();
        mpu_reset_state();
        return 0;
    case IOCTL_SC55W_KEYS: {
        u32 owner = vxd_kbd_owner(), r = 0, i, brk = 1;
        /* only breaks (bit 7, prefixes E0/E1) may go to Windows: VKD carries the shift keys
           (Ctrl, Alt, Shift) a DOS box holds over to Windows when it takes the keyboard */
        for (i = 0; i < inlen; i++)
            if (!(in[i] & 0x80)) brk = 0;
        if (owner && inlen && (owner != vxd_sys_vm() || brk)) r = vxd_force_keys(in, inlen) ? 2 : 1;
        if (outlen >= 4) { *(u32 *)out = r; return 4; }
        return 0;
    }
    case IOCTL_SC55W_DBG: {             /* in: port (0 = off), baud, level; out: status + message */
        u32 r;
        if (inlen < 12 || outlen < 8) return -1;
        r = dbg_open(((u32 *)in)[0], ((u32 *)in)[1], ((u32 *)in)[2], (char *)out + 4, outlen - 4);
        *(u32 *)out = r;
        if (r == 0 && dbg_level && sh) dbg_attach(sh->attach_status);
        return (int)outlen;
    }
    case IOCTL_SC55W_DBG_LINE: {        /* in: kind byte + text (the helper's line) */
        char t[200];
        u32 n = inlen > 1 ? inlen - 1 : 0;
        if (!dbg_level || !inlen) return 0;
        if (n > sizeof t - 1) n = sizeof t - 1;
        mcpy(t, in + 1, n); t[n] = 0;
        dbg_raw(0, "SC55W", (char)in[0], t);
        return 0;
    }
    case IOCTL_SC55W_DBG_CMD: {         /* in: DBGCMD_*; out: status + message */
        u32 r;
        if (inlen < 4 || outlen < 8) return -1;
        r = dbg_cmd(*(u32 *)in, (char *)out + 4, outlen - 4);
        *(u32 *)out = r;
        return (int)outlen;
    }
    case IOCTL_SC55W_FOCUS: {
        SC55W_FOCUS *f = (SC55W_FOCUS *)out;
        u32 owner = vxd_kbd_owner();
        int i;
        if (outlen < sizeof(SC55W_FOCUS)) return -1;
        mset(f, 0, sizeof *f);
        f->vm = owner;
        f->is_dos = owner && owner != vxd_sys_vm();
        i = owner ? vm_slot(owner, 0) : -1;
        if (i >= 0) {
            f->serial = vms[i].serial;
            f->depth = vms[i].depth;
            mcpy(f->prog, vms[i].prog, sizeof f->prog);
        }
        return sizeof(SC55W_FOCUS);
    }
    }
    return -1;
}

/* 16-bit MIDI driver entry (protected-mode API): one byte at a time */
void __cdecl sc_api_midi(u32 b)
{
    ev_put(EV_MIDI, (u8)b, 0, 0);
}

/* 16-bit MIDI driver: Windows MIDI volume (low word left, high word right) */
void __cdecl sc_api_volume(u32 v)
{
    vol_saved = v;
    vol_set = 1;
    if (sh) { sh->midi_volume = v; sh->midi_volume_set = 1; }
}

/* the second device, "AWE32 MIDI Synth" (IF 11): bytes for the helper's EMU8000 MIDI player, and its volume */
void __cdecl sc_api_midi2(u32 b)
{
    ev_put(EV_MIDI, (u8)b, 0, 2);
}
void __cdecl sc_api_volume2(u32 v)
{
    awevol_saved = v;
    awevol_set = 1;
    if (sh) { sh->awe_midi_volume = v; sh->awe_midi_volume_set = 1; }
}

/* the VxD is being unloaded */
void __cdecl sc_exit(void)
{
    detach();
    if (dbg_level) dbg('I', "SC55W.VXD unloads");
    dbg_close();
}

/* 16-bit MIDI driver (PM API AX=5/6): a Windows program opened (1) / closed (0) MIDI device dev
   (0 "NUKED SB-EMU", 1 "AWE32 MIDI Synth") */
void __cdecl sc_api_open(u32 open, u32 clients, u32 dev)
{
    if (dbg_level) dbg('I', open ? "Windows MIDI device %s opened (%u open)" : "Windows MIDI device %s closed (%u open)",
                       dev ? "AWE32 MIDI Synth" : "NUKED SB-EMU", clients);
}
