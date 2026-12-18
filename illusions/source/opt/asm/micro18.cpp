// micro18.cpp: the simulator's cycles of the line routines on 42 DOC frames, the same state: il_line_m / il_line_x /
// il_line_b / il_line_bf (no modulation) and il_line_mod's four types, fast loops (FWD, no boost) and general loops (+3 dB on layer 2).
#include "dsp_new.h"
extern "C" void out_int(int);
extern "C" unsigned cycles_now(void);
extern "C" void* memcpy(void* d, const void* s, unsigned n) { unsigned char* p = (unsigned char*)d; const unsigned char* q = (const unsigned char*)s; while (n--) *p++ = *q++; return d; }
extern "C" void* memset(void* d, int c, unsigned n) { unsigned char* p = (unsigned char*)d; while (n--) *p++ = (unsigned char)c; return d; }
static unsigned char data[2][40000]; static int o[256];
static IlLayer L[2]; static IlVoice v0, v; static IlLineArgs a;
static void setup(int boost) {
    for (int l = 0; l < 2; ++l) { memset(&L[l], 0, sizeof L[l]); L[l].data = data[l]; L[l].frames = l ? 40000 : 30000; L[l].loop_start = l ? 9000 : 6000; L[l].loop_end = l ? 9377 : 10100; L[l].play_end = 0; L[l].mode = IL_FWD; }
    memset(&v0, 0, sizeof v0); v0.on[0] = v0.on[1] = 1; v0.dir[0] = v0.dir[1] = 1; v0.idx[0] = 6050; v0.idx[1] = 9300;
    memset(&a, 0, sizeof a); a.ga = 32767; a.gb = boost ? 46286 : 32767;
    il_osc_args(&a, 0, &L[0], 700000u); il_osc_args(&a, 1, &L[1], 1100000u);
    a.g4[0] = a.ga >> 4; a.g4[1] = a.gb >> 4; a.tanh = IL_TANH + 512; a.sel = 3 * 1 + 1; a.nfr = 42; a.x = o + 1;
}
template <class F> static void time(F f) { unsigned best = ~0u; for (int r = 0; r < 4; ++r) { memcpy(&v, &v0, sizeof v); a.v = &v; const unsigned t0 = cycles_now(); f(); const unsigned t = cycles_now() - t0; if (t < best) best = t; } out_int((int)best); }
int main() {
    unsigned s = 1; for (int l = 0; l < 2; ++l) for (int i = 0; i < 40000; ++i) { s = s * 1103515245u + 12345u; data[l][i] = (unsigned char)(((s >> 16) & 254u) + 1u); }
    setup(0); time([] { il_line_m(&a); }); time([] { il_line_x(&a); });
    for (int ty = 0; ty < 4; ++ty) { il_mod.on = 1; il_mod.type = ty; il_mod.amt = 32768; il_mod.start0 = 0; il_mod.dir0 = 1; il_mod.nq = 600; il_mod.kq = 9000; il_mod_args(&a); time([] { il_line_mod(&a); }); }
    setup(1); time([] { il_line_b(&a); }); time([] { il_line_bf(&a); });   // v0.18: il_line_bf, the same frames
    for (int ty = 0; ty < 4; ++ty) { il_mod.type = ty; il_mod_args(&a); time([] { il_line_mod(&a); }); }
    a.nfr = 1; time([] { il_line_mod(&a); });   // one frame (a frame the block cuts)
    // general loops: layer 2 in ping-pong (no boost, then +3 dB), against il_line_x / il_line_b
    for (int boost = 0; boost < 2; ++boost) {
        setup(boost); L[1].mode = IL_PPF; il_osc_args(&a, 1, &L[1], 1100000u); a.nfr = 42;
        if (boost) time([] { il_line_b(&a); }); else time([] { il_line_x(&a); });
        for (int ty = 0; ty < 4; ++ty) { il_mod.type = ty; il_mod_args(&a); time([] { il_line_mod(&a); }); }
    }
    return 0;
}
