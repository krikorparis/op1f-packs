// tu_c.cpp: the ear with the C reference sums (the simulator's proof)
#include "korggu_pitch.h"
static KgWork w;
extern "C" void hear_c(const short* snap, int ref10, int gate, KgHeard* h) {
    for (int i = 0; i < KG_SNAP; ++i) w.x[i] = snap[i];
    kg_hear(&w, w.x, ref10, gate, h);
}
extern "C" kg_u32 sq_c(const short* a, const short* b, kg_u32 n) { return kg_sqdiff_c(a, b, n); }
#include "korggu_dsp.h"
extern "C" void take_c(short* to, const int* l, const int* r, kg_u32 step) { kg_take_c(to, l, r, step); }
