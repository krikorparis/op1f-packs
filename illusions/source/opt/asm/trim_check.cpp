// trim_check.cpp (2026-12-19): does a voice read any frame at or past its END (play_end)? Two runs a case: A the layers
// whole with one filling past END, B the layers' frames cut at END with another filling past it. Same output = it never
// reads there, so gen_presets.py may cut a preset's layers after the last frame its sound uses.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "illusions.cpp"
static unsigned short canv[2][480 * 256];
static unsigned short* cur;
static int params_[8] = {64, 20, 7, 50, 34, 0, 0, 0}, mores_[64];
static unsigned char pool_mem[2 * REGION + 64];
extern "C" {
const Op1fCard op1f_card_illusions = {};
const unsigned op1f_sample_1 = 1, op1f_more_1 = 1, op1f_read_part_1 = 1, op1f_hold_1 = 1;
unsigned op1f_cards_calling() asm("op1f_cards_calling");
unsigned op1f_cards_calling() { return 1; }
void* op1f_cards_canvas() asm("op1f_cards_canvas");
void* op1f_cards_canvas() { return cur; }
void op1f_log(int, const char*, int, const char*, ...) {}
void* op1f_memory(const Op1fCard*, unsigned ask) { return ask == 1 ? (void*)pool_mem : 0; }
int op1f_page_stand_in(const Op1fCard*, unsigned, void*) { return 1; }
int op1f_page_hold(const Op1fCard*, unsigned) { return 1; }
unsigned op1f_riding(const Op1fCard*, unsigned) { return 0; }
int op1f_param_get(const Op1fCard*, unsigned, unsigned, unsigned i, int* o) { *o = params_[i & 7]; return 0; }
int op1f_param_heard(const Op1fCard*, unsigned, unsigned, unsigned i, int* o) { *o = params_[i & 7]; return 0; }
int op1f_more_get(const Op1fCard*, unsigned, unsigned, unsigned i, int* o) { if (i > 63) return -5; *o = mores_[i]; return 0; }
int op1f_more_set(const Op1fCard*, unsigned, unsigned, unsigned i, int v) { if (i < 64) mores_[i] = v; return 0; }
int op1f_sample_get(const Op1fCard*, unsigned, Op1fSample*) { return -6; }
int op1f_sample_drop(const Op1fCard*, unsigned, unsigned) { return -6; }
int op1f_write(const Op1fCard*, unsigned, const char*, const void*, unsigned n) { return (int)n; }
int op1f_read_part(const Op1fCard*, unsigned, const char*, unsigned, void*, unsigned) { return -1; }
void op1f_paint_block(void*, int, int, int, int, const unsigned short*, int, int) {}
void op1f_paint_box(void*, int, int, int, int, unsigned) {}
int op1f_paint_text(void*, int, int, const char*, unsigned, int) { return 0; }
}


static IlVoice vs; static int outb[256], mv[64];
static unsigned rs = 99; static unsigned rnd() { rs = rs * 1664525u + 1013904223u; return rs >> 8; }
static unsigned long long run(unsigned cut, unsigned fill, unsigned full0, unsigned full1, unsigned e0, unsigned e1, int note, int blocks) {
    for (unsigned l = 0; l < 2; ++l) { unsigned char* d = pool_mem + l * REGION + HEAD; const unsigned full = l ? full1 : full0, e = l ? e1 : e0;
        unsigned s = fill + l; for (unsigned i = e; i < full; ++i) { s = s * 1103515245u + 12345u; d[i] = (unsigned char)(((s >> 16) & 254u) + 1u); }
        lay_frames[l] = cut ? e : full; }
    for (unsigned i = 0; i < sizeof vs / 4; ++i) ((int*)&vs)[i] = 0;
    Op1fVoiceBlockMore b = {}; b.block.bytes = 60; b.block.slot = 0; b.block.frames = 128; b.block.rate = 88200; b.block.out = outb;
    b.block.values = params_; b.block.state = &vs; b.more = mv; b.more_count = MORES; b.block.velocity = 100 << 24;
    unsigned st = 1u << 26; for (int k = 0; k < note - 69; ++k) st = (unsigned)((unsigned long long)st * 1059463u / 1000000u); for (int k = 0; k < 69 - note; ++k) st = (unsigned)((unsigned long long)st * 1000000u / 1059463u);
    b.block.step = st; unsigned long long h = 1469598103934665603ull;
    for (int blk = 0; blk < blocks; ++blk) { b.block.events = blk == 0 ? (OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS) : blk == blocks - 30 ? OP1F_VOICE_ENDS : 0;
        illusions_render(&b.block); for (int k = 0; k < 256; ++k) { h ^= (unsigned)outb[k]; h *= 1099511628211ull; } }
    return h;
}
int main() {
    pool = pool_mem; long diff = 0, cases = 0;
    for (int c = 0; c < 8000; ++c) {
        const unsigned full0 = 2000 + rnd() % 60000, full1 = 2000 + rnd() % 60000;
        for (unsigned l = 0; l < 2; ++l) { unsigned char* d = pool_mem + l * REGION + HEAD; for (unsigned i = 0; i < (l ? full1 : full0); ++i) d[i] = (unsigned char)(1 + rnd() % 255);
            lay_st[l] = 30 + rnd() % 70; lay_stereo[l] = 0; lay_nq[l] = 256 + rnd() % 4000; }
        for (int i = 0; i < 64; ++i) mv[i] = 0; for (int i = 0; i < (int)MORES; ++i) mv[i] = IL_MORE_START[i];
        unsigned e[2];
        for (unsigned l = 0; l < 2; ++l) { const unsigned full = l ? full1 : full0;
            const unsigned end = 300 + rnd() % (full - 300), start = rnd() % (end / 2);
            e[l] = end + 1;                              // END's frame + 1 = play_end
            const unsigned base = l * PER_LAYER;
            mv[base + F_START] = start >> 8; mv[base + F_START + 1] = start & 255; mv[base + F_END] = end >> 8; mv[base + F_END + 1] = end & 255;
            mv[base + F_LOOP] = rnd() & 1; const unsigned ls = start + rnd() % (end - start), le = ls + rnd() % (end + 1 - ls);
            mv[base + F_LSTART] = ls >> 8; mv[base + F_LSTART + 1] = ls & 255; mv[base + F_LEND] = le >> 8; mv[base + F_LEND + 1] = le & 255;
            mv[vi(l, V_MODE)] = rnd() % 3; mv[vi(l, V_VOL)] = (rnd() & 3) ? 49 : rnd() % 74; mv[vi(l, V_TUNE)] = (rnd() & 1) ? (int)(rnd() % 2401) - 1200 : 0;
            mv[M_FADE + l] = (rnd() & 1) ? rnd() % 101 : 0; }
        mv[M_MOD] = (rnd() & 1) ? rnd() % 101 : 0; mv[M_MODT] = rnd() % 4; mv[M_KEYS] = rnd() & 1; mv[M_OCT1] = (int)(rnd() % 5) - 2; mv[M_OCT2] = (int)(rnd() % 5) - 2;
        params_[0] = rnd() % 100; params_[1] = rnd() % 41; params_[2] = rnd() % 100; params_[3] = rnd() % 101;
        for (unsigned l = 0; l < 2; ++l) {   // what gen_presets.py keeps: END, a BWD loop's crossfade past the loop end, the peak
            const unsigned full = l ? full1 : full0, base = l * PER_LAYER; unsigned keep = e[l];
            unsigned s_ = ((unsigned)mv[base + F_START] << 8) + (unsigned)mv[base + F_START + 1], en = keep; if (s_ >= en) s_ = en - 1;
            if (mv[base + F_LOOP] && mv[vi(l, V_MODE)] == 1 && mv[M_FADE + l]) {
                unsigned ls = ((unsigned)mv[base + F_LSTART] << 8) + (unsigned)mv[base + F_LSTART + 1], le = ((unsigned)mv[base + F_LEND] << 8) + (unsigned)mv[base + F_LEND + 1] + 1u;
                if (le > en) le = en; if (ls < s_) ls = s_;
                if (ls < le) { const unsigned span = le - ls; unsigned n = il_mulhi(span * (unsigned)mv[M_FADE + l], 42949673u);
                    const unsigned room = full > le ? full - le : 0u; if (n > room) n = room; if (n > span) n = span; if (le + n > keep) keep = le + n; } }
            const unsigned char* d = pool_mem + l * REGION + HEAD; unsigned pk = 0, pa = 1;
            for (unsigned i = 0; i < full; ++i) { const unsigned a = d[i] >= 128 ? d[i] - 128u : 128u - d[i]; if (a > pa) { pa = a; pk = i; } }
            if (pk + 1 > keep) keep = pk + 1;
            e[l] = keep; }
        const int note = 30 + rnd() % 70, blocks = 60 + rnd() % 300;
        const unsigned long long a = run(0, 7, full0, full1, e[0], e[1], note, blocks), bb = run(1, 12345, full0, full1, e[0], e[1], note, blocks);
        if (a != bb) { ++diff; if (diff <= 12) printf("case %d: e %u/%u full %u/%u loop %d/%d mode %d/%d fade %d/%d mod %d type %d keys %d note %d\n", c, e[0], e[1], full0, full1, mv[F_LOOP], mv[PER_LAYER + F_LOOP], mv[vi(0, V_MODE)], mv[vi(1, V_MODE)], mv[M_FADE], mv[M_FADE + 1], mv[M_MOD], mv[M_MODT], mv[M_KEYS], note); } ++cases;
    }
    printf("%ld cases, %ld differ\n", cases, diff); return diff != 0;
}
