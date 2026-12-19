// tu_asm.cpp: the ear with the Blackfin assembly (KG_ASM), as the pack builds it
#define KG_ASM
#include "korggu_pitch.h"
static KgWork w;
extern "C" void hear_asm(const short* snap, int ref10, int gate, KgHeard* h) {
    for (int i = 0; i < KG_SNAP; ++i) w.x[i] = snap[i];
    kg_hear(&w, w.x, ref10, gate, h);
}
