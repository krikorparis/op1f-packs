// one second of a 44.1 kHz clip imported, a FEED_FRAME (2048 samples) at a time: cycles of the largest chunk and of all
#include "illusions_dsp.h"
extern "C" unsigned cycles_now(void); extern "C" void out_int(unsigned);
static short clip[44100]; static unsigned char out[40000]; static IlImp m;
static int sinq(int i) { int p = (i * 37) & 1023; int t = p < 512 ? p - 256 : 768 - p; return t * 110; }   // a triangle, near full scale
int main() {
    for (int i = 0; i < 44100; ++i) clip[i] = (short)sinq(i);
    for (int pass = 0; pass < 4; ++pass) {
#ifdef V32
        il_imp_begin(&m, 0, 34);
#else
        static const int P[4] = {0, 0, 1, 2}, L[4] = {2, 12, 2, 12}; il_imp_begin(&m, P[pass], L[pass], 34);
#endif
        unsigned most = 0, all = 0; int n = 0;
        for (int a = 0; a < 44100; a += 2048) { unsigned t = cycles_now(); n += il_imp_feed(&m, clip + a, 1, a + 2048 <= 44100 ? 2048 : 44100 - a, out + n); t = cycles_now() - t; all += t; if (t > most) most = t; }
        out_int(pass); out_int(most); out_int(all); out_int((unsigned)n);
    }
    return 0;
}
