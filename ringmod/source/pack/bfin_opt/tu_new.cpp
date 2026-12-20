#include "ringmod_dsp.h"
extern "C" void new_block(void* s, int* l, int* r, unsigned n, const int* v, const int* ext, const int* clk) {
    rm_block_clock((RmState*)s, l, r, n, (const RmValues*)v, ext, (const RmClock*)clk);
}
extern "C" unsigned new_state_bytes(void) { return sizeof(RmState); }
extern "C" unsigned new_tu_offset(void) { return __builtin_offsetof(RmState, tu); }
// the channel pass alone, for the fuzz: the dispatcher (asm when RM_ASM on the Blackfin) and the C
extern "C" void new_chan(void* ch, int* audio, const int* tu, unsigned n, int ext, int* dup, int f0, int fs, int g0, int gs, int c0, int cs, int* pk) {
    static RmState fs_state; fs_state.hot = (unsigned)(ext >> 1); rm_channel(&fs_state, (RmChan*)ch, audio, tu, n, ext & 1, dup, f0, fs, g0, gs, c0, cs, pk);
}
extern "C" void new_chan_c(void* ch, int* audio, const int* tu, unsigned n, int f0, int fs, int g0, int gs, int c0, int cs, int* pk) {
    rm_channel_c((RmChan*)ch, audio, tu, n, f0, fs, g0, gs, c0, cs, pk);
}
extern "C" unsigned new_hot(void* st) { return ((RmState*)st)->hot; }
extern "C" unsigned new_rails_offset(void) { return __builtin_offsetof(RmState, rails); }
extern "C" unsigned new_note_inc(int note, int ratio) { return rm_note_inc(note, ratio); }   // v0.15
