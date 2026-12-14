// SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU (testrig/opl3latch)
// capture: play a music file with AdPlug and log every OPL register write as
// binary records {u32 time in native OPL samples (49716 Hz), u16 reg (bank<<8|reg), u16 val}.
// usage: capture IN OUT.EV [seconds]
#include <adplug/adplug.h>
#include <adplug/opl.h>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
struct Rec : public Copl {
    FILE *f; uint32_t t = 0;
    Rec(FILE *o) : f(o) { currType = TYPE_OPL3; }
    void write(int reg, int val) override {
        uint32_t r[2] = { t, (uint32_t)((currChip ? 0x100 : 0) | (reg & 0xff)) | ((uint32_t)(val & 0xff) << 16) };
        fwrite(r, 4, 2, f);
    }
    void init() override {}
};
int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "usage: capture IN OUT.EV [seconds]\n"); return 1; }
    double secs = argc > 3 ? atof(argv[3]) : 60.0;
    FILE *o = fopen(argv[2], "wb"); if (!o) return 1;
    Rec opl(o);
    CPlayer *p = CAdPlug::factory(argv[1], &opl);
    if (!p) { fprintf(stderr, "%s: unsupported\n", argv[1]); return 2; }
    double tt = 0, end = secs * 49716.0;
    while (tt < end) {
        if (!p->update()) break;
        tt += 49716.0 / p->getrefresh();
        opl.t = (uint32_t)tt;
    }
    uint32_t e[2] = { (uint32_t)tt, 0xFFFFFFFFu }; fwrite(e, 4, 2, o); // end marker
    fclose(o); delete p;
    printf("%s %.1f s\n", argv[1], tt / 49716.0);
    return 0;
}
