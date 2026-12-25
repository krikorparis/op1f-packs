// test_rec42.cpp (v0.42, 2026-12-24): illusions_listen in Blackfin assembly (illusions_rec_bfin.h) against its C (il_listen_c), in the
// GNU Blackfin simulator (run_rec42.sh): both given the same words and the same block, every word either may write, the
// ring around where a block goes (and the whole ring every 64th trial) and the scratch block compared.
// DBG pairs: 0x100 trials, 0x200 differences, 0x300 most cycles of the C, 0x400 of the assembly, 0x410 the assembly's most
// cycles in a recording block (EXT and MASTER), 0x420 idle (DROP), 0x500 the first differing trial; 0x601 registers kept.
#include "illusions.cpp"
extern "C" unsigned cycles_now(void);
extern "C" void out_int(unsigned);
static void say(unsigned k, unsigned v) { out_int(k); out_int(v); }
static int params_[8], mores_[64];
static unsigned char pool_mem[64];
static unsigned short* cur;
static volatile int drop_next = 5; static volatile unsigned drop_calls, drop_arg_slot, drop_arg_ask;
#include "glue_prelude_bfin.h"
static unsigned rng = 4242; static unsigned rnd(unsigned n) { rng = rng * 1664525u + 1013904223u; return ((rng >> 16) * n) >> 16; }
static unsigned rnd32() { return (rnd(65536) << 16) | rnd(65536); }
static short ring_[RING];
static int inblk[128], L_[64], R_[64];
struct Area { volatile void* p; unsigned n; };
#define AR(x) {(volatile void*)&x, sizeof x}
static Area kb[] = {AR(rec_source), AR(rec_state), AR(rec_wr), AR(rec_rd), AR(rec_over), AR(rec_peak), AR(rec_fold), AR(rec_ring), AR(rec_in), AR(rec_scratch)};
static u32 before_[200], after_[200]; static short win_[256], winc_[256];
static void save_(u32* d) { for (const Area& a : kb) { volatile const u32* s = (volatile const u32*)a.p; for (unsigned i = 0; i < a.n / 4u; ++i) *d++ = s[i]; } }
static void load_(const u32* d) { for (const Area& a : kb) { volatile u32* s = (volatile u32*)a.p; for (unsigned i = 0; i < a.n / 4u; ++i) s[i] = *d++; } }
static unsigned differs(const u32* d) { for (const Area& a : kb) { volatile const u32* s = (volatile const u32*)a.p; for (unsigned i = 0; i < a.n / 4u; ++i) if (*d++ != s[i]) return 1; } return 0; }
static unsigned ring_sum() { unsigned k = 0; for (int i = 0; i < RING; ++i) k = (k ^ (unsigned short)ring_[i]) * 16777619u; return k; }
extern "C" unsigned regs_kept(void* f, unsigned a, unsigned b, unsigned c) __asm__("_regs_kept");
__asm__(".text\n.align 4\n_regs_kept:\n[--SP] = RETS;\n[--SP] = (R7:4, P5:3);\nP0 = R0;\nR0 = R1;\nR1 = R2;\nR2 = [SP + 44];\nR4 = 0x44 (X);\nR5 = 0x55 (X);\nR6 = 0x66 (X);\nR7 = 0x77 (X);\nP3 = 0x33 (X);\nP4 = 0x34 (X);\nP5 = 0x35 (X);\n"
    "SP += -12;\nCALL (P0);\nSP += 12;\nR1 = 0;\nR2 = 0x44 (X);\nCC = R4 == R2;\nR3 = CC;\nR1 = R1 + R3;\nR2 = 0x55 (X);\nCC = R5 == R2;\nR3 = CC;\nR1 = R1 + R3;\nR2 = 0x66 (X);\nCC = R6 == R2;\nR3 = CC;\nR1 = R1 + R3;\nR2 = 0x77 (X);\nCC = R7 == R2;\nR3 = CC;\nR1 = R1 + R3;\n"
    "R2 = 0x33 (X);\nR3 = P3;\nCC = R3 == R2;\nR3 = CC;\nR1 = R1 + R3;\nR2 = 0x34 (X);\nR3 = P4;\nCC = R3 == R2;\nR3 = CC;\nR1 = R1 + R3;\nR2 = 0x35 (X);\nR3 = P5;\nCC = R3 == R2;\nR3 = CC;\nR1 = R1 + R3;\nR0 = R1;\n(R7:4, P5:3) = [SP++];\nRETS = [SP++];\nRTS;\n");
static __attribute__((noinline)) void c_listen(const Op1fBlock* b) { il_listen_c(b); }
static int sample() { const unsigned k = rnd(10); return k == 0 ? (int)0x80000000u : k == 1 ? 0x7fffffff : k < 5 ? (int)rnd32() : ((int)rnd(65536) - 32768) << 16 | (int)rnd(65536 >> 4); }
int main() {
    unsigned N = 0, BAD = 0, CC_ = 0, CA = 0, CREC = 0, CIDLE = 0, first = 0;
    for (int it = 0; it < 6000; ++it) {
        for (int i = 0; i < 128; ++i) inblk[i] = sample();
        for (int i = 0; i < 64; ++i) { L_[i] = sample(); R_[i] = sample(); }
        Op1fBlock b = {}; b.bytes = rnd(20) ? 36u : 32u; b.point = 3; b.host = 2; b.frames = rnd(25) ? 64u : 63u; b.left = L_; b.right = R_;
        rec_source = rnd(8) ? rnd(3) : rnd(7); rec_state = rnd(6) ? rnd(2) : rnd(4); rec_fold = rnd(8) ? rnd(3) : rnd(6);
        rec_ring = rnd(16) ? ring_ : (short*)0; rec_in = inblk;
        const unsigned near = rnd(4);
        rec_rd = rnd32(); rec_wr = near == 0 ? rec_rd + RING - 64u : near == 1 ? rec_rd + RING - 64u + 1u + rnd(200) : near == 2 ? rec_rd + 64u * rnd(256) : rnd32();
        rec_over = rnd(2); rec_peak = rnd(3) ? rnd(40000) : rnd32();
        const unsigned at = rec_wr & (RING - 1), w0 = (at - 64u) & (RING - 1);
        for (int i = 0; i < 256; ++i) ring_[(w0 + i) & (RING - 1)] = (short)rnd(65536);
        for (int i = 0; i < 64; ++i) rec_scratch[i] = (short)rnd(65536);
        for (int i = 0; i < 256; ++i) win_[i] = ring_[(w0 + i) & (RING - 1)];
        const int full = (it & 63) == 0; unsigned s0 = full ? ring_sum() : 0, sc = 0;
        save_(before_);
        unsigned t = cycles_now(); c_listen(&b); const unsigned tc = cycles_now() - t; save_(after_);
        if (full) sc = ring_sum();                          // the whole ring as the C left it
        for (int i = 0; i < 256; ++i) { winc_[i] = ring_[(w0 + i) & (RING - 1)]; ring_[(w0 + i) & (RING - 1)] = win_[i]; }
        load_(before_);
        t = cycles_now(); illusions_listen(&b); const unsigned ta = cycles_now() - t;
        unsigned bad = differs(after_);
        for (int i = 0; i < 256; ++i) if (winc_[i] != ring_[(w0 + i) & (RING - 1)]) bad = 1;
        if (full && ring_sum() != sc) bad = 1;              // the whole ring as the assembly left it
        (void)s0;
        ++N; if (bad) { if (!BAD) first = (unsigned)it + 1u; ++BAD; }
        if (tc > CC_) CC_ = tc; if (ta > CA) CA = ta;
        const u32 src = before_[0];
        if ((src == 1u || src == 2u) && before_[1] == 1u && b.bytes == 36u && b.frames == 64u && rec_ring && ta > CREC) CREC = ta;
        if (src == 0u && ta > CIDLE) CIDLE = ta;
    }
    say(0x100, N); say(0x200, BAD); say(0x300, CC_); say(0x400, CA); say(0x410, CREC); say(0x420, CIDLE); say(0x500, first);
    {   Op1fBlock b = {}; b.bytes = 36; b.frames = 64; b.left = L_; b.right = R_; rec_ring = ring_; rec_wr = 0; rec_rd = 0; rec_state = 1; unsigned k = 0;
        rec_source = 2; k += regs_kept((void*)illusions_listen, (unsigned)&b, 0, 0);
        rec_source = 1; k += regs_kept((void*)illusions_listen, (unsigned)&b, 0, 0);
        rec_source = 0; k += regs_kept((void*)illusions_listen, (unsigned)&b, 0, 0);
        say(0x601, k == 21u); }
    return 0;
}
