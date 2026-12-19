// sim_main.cpp: Korggu in the GNU Blackfin simulator. 1) the sums: kg_sqdiff_bfin against kg_sqdiff_c over random
// buffers, every length and alignment used; 2) kg_take_bfin and kg_zero_bfin against C; 3) the whole ear, C sums
// against the assembly's, on test notes (sine, saw), with the cycles of each; 4) the audio pass's cycles.
#include "korggu_pitch.h"
#include "korggu_dsp.h"
#include "sim_sine.h"
extern "C" void out_int(int);
extern "C" unsigned cycles_now();
extern "C" void hear_c(const short* snap, int ref10, int gate, KgHeard* h);
extern "C" void hear_asm(const short* snap, int ref10, int gate, KgHeard* h);
extern "C" kg_u32 sq_c(const short* a, const short* b, kg_u32 n);
extern "C" void take_c(short* to, const int* l, const int* r, kg_u32 step);
extern "C" kg_u32 kg_sqdiff_bfin(const short* a, const short* b, kg_u32 n);
extern "C" void kg_take_bfin(short* to, const int* left, const int* right, kg_u32 step);
extern "C" void kg_zero_bfin(int* left, int* right);

static unsigned rng = 1;
static unsigned rnd() { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
static short A[4200], B[4200];
static short snap[KG_SNAP];
static int L[64], R[64], IN[128];
static short t1[64], t2[64];

int main() {
    // 1) the sums
    int bad = 0, runs = 0;
    for (int r = 0; r < 3000; ++r) {
        int full = (r & 1);                               // within +-16,383 (n <= 512) or +-8,191 (n <= 2048)
        int lim = full ? 16383 : 8191;
        int n = 2 * (1 + (int)(rnd() % (full ? 256u : 1024u)));
        int oa = rnd() % 64, ob = rnd() % 64;
        for (int i = 0; i < n + 4; ++i) {
            A[oa + i] = (short)((int)(rnd() % (2u * lim + 1)) - lim);
            B[ob + i] = (r % 7 == 0) ? (short)(((rnd() & 1) ? lim : -lim)) : (short)((int)(rnd() % (2u * lim + 1)) - lim);
            if (r % 7 == 0) A[oa + i] = -B[ob + i];         // the extremes: every difference at the limit
        }
        if (kg_sqdiff_bfin(A + oa, B + ob, n) != sq_c(A + oa, B + ob, n)) ++bad;
        ++runs;
    }
    out_int(runs); out_int(bad);
    // 2) the audio pass
    bad = 0;
    for (int r = 0; r < 500; ++r) {
        for (int i = 0; i < 64; ++i) { L[i] = (int)(rnd() << 8) ^ (int)(rnd() << 16); R[i] = (int)(rnd() << 8) ^ (int)rnd(); }
        for (int i = 0; i < 128; ++i) IN[i] = (int)(rnd() << 8) ^ (int)(rnd() << 20);
        take_c(t1, L, R, 1); kg_take_bfin(t2, L, R, 1);
        for (int i = 0; i < 64; ++i) bad += t1[i] != t2[i];
        take_c(t1, IN, IN + 1, 2); kg_take_bfin(t2, IN, IN + 1, 2);
        for (int i = 0; i < 64; ++i) bad += t1[i] != t2[i];
    }
    kg_zero_bfin(L, R);
    for (int i = 0; i < 64; ++i) bad += L[i] != 0 || R[i] != 0;
    out_int(bad);
    // 3) the whole ear on notes: 30.9 Hz .. 2093 Hz, sine and saw, loud and quiet
    static const int HZ100[12] = { 3087, 4120, 5500, 8241, 11000, 14683, 19600, 24694, 32963, 44000, 88000, 209300 };
    int differ = 0;
    unsigned worst_asm = 0, worst_c = 0, sum_asm = 0, sum_c = 0;
    int heard = 0;
    for (int c = 0; c < 48; ++c) {
        int hz100 = HZ100[c % 12], saw = (c / 12) & 1, quiet = c >= 24;
        unsigned inc = (unsigned)(((unsigned long long)hz100 << 32) / 4410000ull);   // phase step a frame (computed here once)
        unsigned ph = rnd() << 8;
        for (int i = 0; i < KG_SNAP; ++i) {
            int v = saw ? (int)(ph >> 16) - 32768 : SIM_SINE[ph >> 22];
            snap[i] = (short)((quiet ? v >> 6 : v) * 7 / 8);
            ph += inc;
        }
        KgHeard a, b;
        unsigned t0 = cycles_now(); hear_c(snap, 4400, 8, &a); unsigned t1c = cycles_now() - t0;
        t0 = cycles_now(); hear_asm(snap, 4400, 8, &b); unsigned t1a = cycles_now() - t0;
        if (a.voiced != b.voiced || a.cents != b.cents || a.lag_q8 != b.lag_q8) ++differ;
        heard += b.voiced;
        if (t1a > worst_asm) worst_asm = t1a;
        if (t1c > worst_c) worst_c = t1c;
        sum_asm += t1a >> 4; sum_c += t1c >> 4;
        if (c < 12) { out_int(hz100); out_int(b.cents); out_int(t1a); }
    }
    out_int(differ); out_int(heard); out_int(worst_c); out_int(sum_c / 48 * 16); out_int(worst_asm); out_int(sum_asm / 48 * 16);
    // 4) the audio pass's cycles: take + zero (muted), take alone (thru), a switch's fade
    KgState s; s.magic = KG_MAGIC; s.gain = 0;
    short* to = A;
    unsigned t0 = cycles_now(); kg_take_bfin(to, L, R, 1); kg_gain(&s, L, R, 0); unsigned muted = cycles_now() - t0;
    s.gain = 0; t0 = cycles_now(); kg_take_bfin(to, L, R, 1); kg_gain(&s, L, R, 65536); unsigned fade = cycles_now() - t0;
    t0 = cycles_now(); kg_take_bfin(to, L, R, 1); kg_gain(&s, L, R, 65536); unsigned thru = cycles_now() - t0;
    out_int(muted); out_int(fade); out_int(thru);
    return 0;
}
