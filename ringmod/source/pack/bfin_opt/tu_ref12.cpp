#include "ringmod_dsp.h"
extern "C" void ref_block(void* s, int* l, int* r, unsigned n, const int* v, const int* ext, const int* clk) {
    rm_block_clock((RmState*)s, l, r, n, (const RmValues*)v, ext, (const RmClock*)clk);
}
extern "C" unsigned ref_state_bytes(void) { return sizeof(RmState); }
extern "C" unsigned ref_tc_offset(void) { return __builtin_offsetof(RmState, tu); }
