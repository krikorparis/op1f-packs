#include "ringmod_dsp.h"
extern "C" void out_int(int);
extern "C" unsigned cycles_now(void);
extern "C" void* memcpy(void* d, const void* s, unsigned n) { unsigned char* p = (unsigned char*)d; const unsigned char* q = (const unsigned char*)s; while (n--) *p++ = *q++; return d; }
extern "C" void* memset(void* d, int c, unsigned n) { unsigned char* p = (unsigned char*)d; while (n--) *p++ = (unsigned char)c; return d; }
static unsigned x = 2463534242u;
static unsigned xs() { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x; }
int main() {
    int bad = 0, n = 0; static const int shs[] = {0, 9, 16, 32, 1, 31};
    for (int t = 0; t < 60000; ++t) {
        unsigned d = (xs() >> 1) | 1u, nn = xs(); int sh = shs[t % 6];
        if (t % 5 == 0) d = (xs() >> (1 + t % 30)) | 1u;
        if (t % 3 == 0 && nn >= d) nn = d - 1u - (xs() % 7u < d - 1u ? xs() % 7u : 0u);
        if (t % 11 == 0) { d = 3; }
        ++n; if (rm_udiv_bfin(nn, d, sh) != rm_udiv_c(nn, d, sh)) ++bad;
    }
    unsigned t0 = cycles_now(); volatile unsigned q = rm_udiv_bfin(123456789u, 987654321u, 32); unsigned t1 = cycles_now(); (void)q;
    unsigned t2 = cycles_now(); volatile unsigned q2 = rm_udiv_c(123456789u, 987654321u, 32); unsigned t3 = cycles_now(); (void)q2;
    out_int(n); out_int(bad); out_int((int)(t1 - t0)); out_int((int)(t3 - t2));
    return 0;
}
