#include "ringmod_dsp.h"
extern "C" unsigned cycles_now(void);
extern "C" void out_int(int);
extern "C" void* memcpy(void* d, const void* s, unsigned n) { unsigned char* p = (unsigned char*)d; const unsigned char* q = (const unsigned char*)s; while (n--) *p++ = *q++; return d; }
extern "C" void* memset(void* d, int c, unsigned n) { unsigned char* p = (unsigned char*)d; while (n--) *p++ = (unsigned char)c; return d; }
static int au[64], tu[64]; static RmChan ch; static int pk;
int main() {
    for (int amp = 0; amp < 3; ++amp)
    for (int hot = 0; hot < 2; ++hot) {
        unsigned best = 0xffffffffu;
        for (int rep = 0; rep < 4; ++rep) {
            for (int k = 0; k < 64; ++k) { au[k] = (k & 8 ? 1 : -1) * (amp == 0 ? 1 << 20 : amp == 1 ? 1 << 28 : 0x7fffffff); tu[k] = 33 - 10000; }
            RmChanArgs a; a.ch = &ch; a.audio = au; a.tu = tu; a.frames = 64; a.f0 = 16000; a.f_step = 0; a.g0 = 8789; a.g_step = 0;
            a.c0 = 2374; a.c_step = 0; a.peak = &pk; a.tanh2 = RM_TANH2; a.ext = 0; a.dup = 0; a.hot = (rm_u32)hot; a.rails = 0;
            unsigned t0 = cycles_now(); rm_chan_bfin(&a); unsigned t1 = cycles_now();
            if (t1 - t0 < best) best = t1 - t0;
            if (rep == 3) { out_int((int)best); out_int((int)a.rails); }
        }
    }
    return 0;
}
