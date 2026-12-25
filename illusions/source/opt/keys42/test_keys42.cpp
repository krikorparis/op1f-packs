// test_keys42.cpp (v0.42, 2026-12-24; from test_keys33.cpp: the musical keys, the recording words, the source click): illusions_input in Blackfin assembly (illusions_keys.h) against its C (il_input_c), in the GNU
// Blackfin simulator (run_keys33.sh): both given the same state, every word either may write compared, and what each asked
// op1f_sample_drop. DBG pairs: 0x100 + i trials, 0x200 + i differences, 0x300 + i most cycles of the C, 0x400 + i of the assembly
// (i: 0 every event in every page and state, 1 random runs); 0x600 words compared; 0x601 registers R4-R7 / P3-P5 kept.
#include "illusions.cpp"
extern "C" unsigned cycles_now(void);
extern "C" void out_int(unsigned);
static void say(unsigned k, unsigned v) { out_int(k); out_int(v); }
static int params_[8], mores_[64];
static unsigned char pool_mem[64];
static unsigned short* cur;
static volatile int drop_next = 5; static volatile unsigned drop_calls, drop_arg_slot, drop_arg_ask;   // the stand-in's answer, what it was asked
#include "glue_prelude_bfin.h"
static unsigned rng = 77; static unsigned rnd(unsigned n) { rng = rng * 1664525u + 1013904223u; return ((rng >> 16) * n) >> 16; }
struct Area { volatile void* p; unsigned n; };
#define AR(x) {(volatile void*)&x, sizeof x}
static Area kb[] = {AR(shown_where), AR(loop_view), AR(turned), AR(turned_fine), AR(turned_shift), AR(turns_seen), AR(turns_shift_seen), AR(zoom_knob),
    AR(ui_clicks), AR(drop_asked), AR(drop_ticket), AR(drop_refused), AR(drop_slot), AR(drop_layer), AR(drop_target), AR(took_down), AR(drop_down_at), AR(drop_asked_at),
    AR(drop_asks), AR(drop_ask_answer), AR(frame_now), AR(quiet), AR(drop_next), AR(drop_calls), AR(drop_arg_slot), AR(drop_arg_ask),
    AR(rec_source), AR(rec_state), AR(rec_key), AR(rec_slot), AR(rec_layer), AR(rec_wr), AR(rec_rd), AR(rec_over), AR(rec_starts), AR(rec_taken), AR(importing), AR(rec_ring)};
static u32 before_[600], after_[600];
static void save_(u32* d) { for (const Area& a : kb) { volatile const u32* s = (volatile const u32*)a.p; for (unsigned i = 0; i < a.n / 4u; ++i) *d++ = s[i]; } }
static void load_(const u32* d) { for (const Area& a : kb) { volatile u32* s = (volatile u32*)a.p; for (unsigned i = 0; i < a.n / 4u; ++i) s[i] = *d++; } }
static unsigned differs(const u32* d) { for (const Area& a : kb) { volatile const u32* s = (volatile const u32*)a.p; for (unsigned i = 0; i < a.n / 4u; ++i) if (*d++ != s[i]) return 1; } return 0; }
extern "C" unsigned regs_kept(void* f, unsigned a, unsigned b, unsigned c) __asm__("_regs_kept");
__asm__(".text\n.align 4\n_regs_kept:\n[--SP] = RETS;\n[--SP] = (R7:4, P5:3);\nP0 = R0;\nR0 = R1;\nR1 = R2;\nR2 = [SP + 44];\nR4 = 0x44 (X);\nR5 = 0x55 (X);\nR6 = 0x66 (X);\nR7 = 0x77 (X);\nP3 = 0x33 (X);\nP4 = 0x34 (X);\nP5 = 0x35 (X);\n"
    "SP += -12;\nCALL (P0);\nSP += 12;\nR1 = 0;\nR2 = 0x44 (X);\nCC = R4 == R2;\nR3 = CC;\nR1 = R1 + R3;\nR2 = 0x55 (X);\nCC = R5 == R2;\nR3 = CC;\nR1 = R1 + R3;\nR2 = 0x66 (X);\nCC = R6 == R2;\nR3 = CC;\nR1 = R1 + R3;\nR2 = 0x77 (X);\nCC = R7 == R2;\nR3 = CC;\nR1 = R1 + R3;\n"
    "R2 = 0x33 (X);\nR3 = P3;\nCC = R3 == R2;\nR3 = CC;\nR1 = R1 + R3;\nR2 = 0x34 (X);\nR3 = P4;\nCC = R3 == R2;\nR3 = CC;\nR1 = R1 + R3;\nR2 = 0x35 (X);\nR3 = P5;\nCC = R3 == R2;\nR3 = CC;\nR1 = R1 + R3;\nR0 = R1;\n(R7:4, P5:3) = [SP++];\nRETS = [SP++];\nRTS;\n");
static __attribute__((noinline)) int c_input(const Op1fInput* e) { return il_input_c(e); }
static unsigned N[2], BAD[2], CC_[2], CA[2], firstbad[2];
static void once(unsigned kind, const Op1fInput& e) {
    save_(before_); unsigned t = cycles_now(); const int a = c_input(&e); const unsigned tc = cycles_now() - t; save_(after_);
    load_(before_); t = cycles_now(); const int b = illusions_input(&e); const unsigned ta = cycles_now() - t;
    ++N[kind]; if (a != b || differs(after_)) { if (!BAD[kind]) firstbad[kind] = (e.what << 16) | (e.key << 8) | (unsigned)loop_view; ++BAD[kind]; }
    if (tc > CC_[kind]) CC_[kind] = tc; if (ta > CA[kind]) CA[kind] = ta;
}
int main() {
    unsigned total = 0; for (const Area& a : kb) total += a.n / 4u; say(0x600, total);
    for (unsigned vw = 0; vw < 6u; ++vw) for (unsigned what = 0; what < 6u; ++what) for (unsigned key = 0; key < 66u; ++key) for (unsigned f = 0; f < 64u; ++f) {
        Op1fInput e = {}; e.bytes = f & 32u ? 36u : 40u; e.what = what; e.key = key; e.turn = (int)(rnd(65536) << 8) - (1 << 23); e.shift = f & 1u ? 1u + rnd(3) : 0u;
        e.mine = rnd(16) ? 1u : 0u; e.thread = (f >> 1) & 1u;
        shown_where = rnd(12) ? rnd(8) : 8u + rnd(4); loop_view = (int)vw; took_down = f & 4u ? 0x10fu : (f & 8u ? (rnd(65536) & 0x10fu) : 0u);
        drop_ticket = f & 16u ? 3 : 0; drop_asked = rnd(5) ? 0u : 1u + rnd(2); drop_target = rnd(2); zoom_knob = rnd(5); frame_now = rnd(65536);
        drop_slot = rnd(8); drop_layer = rnd(2); drop_next = rnd(3) ? 1 + (int)rnd(9) : -(int)rnd(9);
        for (int i = 0; i < 8; ++i) quiet[i] = rnd(2);
        rec_state = rnd(3) ? 0u : 1u + rnd(3); rec_source = rnd(5) ? rnd(3) : rnd(9); rec_key = rnd(3) ? 13u + rnd(41) : rnd(66);
        rec_taken[0] = rnd(3) ? 0u : rnd(65536) | (rnd(65536) << 16); rec_taken[1] = rnd(3) ? 0u : rnd(512); if (!rnd(4)) rec_taken[(key - 13u) >> 5 & 1u] |= 1u << ((key - 13u) & 31u);
        importing = rnd(6) ? 0u : 1u; rec_ring = rnd(8) ? (short*)pool_mem : (short*)0; rec_wr = rnd(65536); rec_rd = rnd(65536); rec_over = rnd(2); rec_starts = rnd(65536);
        rec_slot = rnd(8); rec_layer = rnd(2);
        once(0, e);
    }
    loop_view = 0; took_down = 0; drop_ticket = 0; drop_asked = 0; shown_where = 2; rec_state = 0; rec_source = 0; rec_taken[0] = rec_taken[1] = 0; importing = 0; rec_ring = (short*)pool_mem;
    for (int it = 0; it < 20000; ++it) {                    // a life of the page: random keys, clicks, turns, Drops
        Op1fInput e = {}; e.bytes = rnd(40) ? 40u : 36u; e.what = 1u + rnd(4); e.key = e.what == 4u ? rnd(5) : rnd(3) ? 13u + rnd(41) : rnd(8) ? 54u + rnd(4) : 11u; e.turn = ((int)rnd(9) - 4) * 1024;
        e.shift = rnd(2); e.mine = rnd(30) ? 1u : 0u; e.thread = rnd(3) ? 1u : 0u;
        if (!rnd(40)) shown_where = rnd(2) ? rnd(8) : 8u; if (!rnd(20)) { drop_ticket = 0; drop_asked = 0; }
        if (!rnd(25)) loop_view = rnd(3) ? 1 : (int)rnd(6); if (!rnd(30) && rec_state == 2u) rec_state = 0; if (!rnd(200)) importing = rnd(2);   // the frame's part frame_now = frame_now + 1u; drop_next = rnd(3) ? 1 + (int)rnd(9) : -(int)rnd(9);
        once(1, e);
    }
    for (unsigned i = 0; i < 2u; ++i) { say(0x100 + i, N[i]); say(0x200 + i, BAD[i]); say(0x300 + i, CC_[i]); say(0x400 + i, CA[i]); say(0x500 + i, firstbad[i]); }
    {   Op1fInput e = {}; e.bytes = 40; e.what = 1; e.key = 54; e.mine = 1; shown_where = 0; loop_view = 0; unsigned k = 0;
        e.shift = 1; k += regs_kept((void*)illusions_input, (unsigned)&e, 0, 0);
        e.what = 4; e.key = 2; k += regs_kept((void*)illusions_input, (unsigned)&e, 0, 0);
        e.key = 11; e.what = 3; e.thread = 1; took_down = 0x100; drop_ticket = 0; drop_next = 4; k += regs_kept((void*)illusions_input, (unsigned)&e, 0, 0);
        say(0x601, k == 21u); }
    return 0;
}
