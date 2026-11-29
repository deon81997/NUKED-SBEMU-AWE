// SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU (testrig/sbset)
// Win98 Settings' SBOPTS.TXT reader/writer (win98/helper/opts.cpp) seen from C: what its AWE32 tab would show.
#include "../../win98/helper/opts.h"
#include <cstring>
extern "C" void w98_read(const char* line, char* out, int outsz, int* awe, int* ram, int* mpu, int* fx, char* rom, int romsz)
{
    Options o; o.parse(line);
    std::string f = o.format();
    snprintf(out, outsz, "%s", f.c_str());
    *awe = o.awe; *ram = o.aweram; *mpu = o.awempu; *fx = o.awefx;
    snprintf(rom, romsz, "%s", o.awerom.c_str());
}

// beta.134-awe.3: AWE Control / AWEUTIL fields as Win98 Settings reads them (v[6]) and its line back
extern "C" void w98_read_ctl(const char* line, int* v, char* out, int outsz)
{
    Options o; o.parse(line);
    v[0] = o.awerev; v[1] = o.awecho; v[2] = o.awer; v[3] = o.awec; v[4] = o.awebass; v[5] = o.awetreb;
    snprintf(out, outsz, "%s", o.format().c_str());
}
