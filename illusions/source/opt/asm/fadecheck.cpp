// x86: g++ -O2 -std=gnu++11 -w -I<a folder with dsp_new.h (pack/illusions/illusions_dsp.h, its include renamed) and tables.h> fadecheck.cpp
// fadecheck: the loop's crossfade on a sine of 173 frames looped over 730 (a jump at the loop point): the biggest step between two
// frames the oscillator gives, over many loops, FWD and BWD, fade 0 / 50 / 100 %.
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include "dsp_new.h"
static unsigned char ramp[6000];
int main() {
    for (int i = 0; i < 6000; ++i) ramp[i] = (unsigned char)lround(128 + 100 * sin(i * 2 * M_PI / 173));   // a sine of 173 frames
    int bad = 0;
    for (int mode = 0; mode < 2; ++mode) for (int pct = 0; pct <= 100; pct += 50) {
        IlLayer L; memset(&L, 0, sizeof L); L.data = ramp; L.frames = 6000; L.loop_start = 2200; L.loop_end = 2930; L.play_end = 6000;
        L.mode = mode ? IL_BWD : IL_FWD; L.fade = (il_u32)pct;
        IlVoice v; memset(&v, 0, sizeof v); il_begin(&v, 0, il_start_of(&L), 0); v.dir[0] = il_dir_of(&L);
        il_xf_of(&L, &v, 0);
        int last = 0, most = 0, in_loop = 0; long n_in = 0;
        for (int k = 0; k < 20000; ++k) {
            const il_u32 i = v.idx[0]; int l, r;
            il_osc<1>(&v, 0, &L, 65536u, &l, &r);
            if (i >= 2200 && i < 2930) { if (in_loop && abs(l - last) > most) most = abs(l - last); in_loop = 1; ++n_in; }
            last = l;
        }
        printf("%s fade %3d%%: zone %u frames, biggest step inside the loop %d codes\n", mode ? "bwd" : "fwd", pct, L.xn, most >> 7);
        if (pct && most >> 7 > 8) bad = 1;
        if (!pct && most >> 7 < 30) bad = 1;
    }
    printf(bad ? "FAIL\n" : "ok\n");
    return bad;
}
