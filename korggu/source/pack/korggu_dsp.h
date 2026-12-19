// korggu_dsp.h: what Korggu does on the audio thread, once a 64-frame block (korggu_process, korggu.cpp):
//   - the block (or the unit's input block) taken to mono, 16 bits, into the ring the page's ear reads: only while
//     the page of that place is on the screen, otherwise nothing is taken
//   - THRU (the default from v0.2) or MUTE (as a Boss pedal): muted, the sound is faded out over one block and then silent;
//     THRU leaves it untouched. A switch fades over one block (64 frames, 1.5 ms): no click.
// The loops are by hand in Blackfin assembly (korggu_bfin.s), bit for bit these C references.
#pragma once
#include "korggu_pitch.h"

enum { KG_FRAMES = 64, KG_UNITY = 65536 };

struct KgState {
    kg_u32 magic;             // KG_MAGIC once started
    int gain;                 // 0 .. 65536: where the fade stands
};
enum { KG_MAGIC = 0x4b475531 };   // "KGU1"

// 64 frames to mono into `to`: (left >> 17) + (right >> 17), `step` 1 (two sides) or 2 (interleaved input).
static inline void kg_take_c(short* to, const int* left, const int* right, kg_u32 step) {
    for (kg_u32 i = 0; i < (kg_u32)KG_FRAMES; ++i) to[i] = (short)((left[i * step] >> 17) + (right[i * step] >> 17));
}

static inline void kg_zero_c(int* left, int* right) {
    for (kg_u32 i = 0; i < (kg_u32)KG_FRAMES; ++i) { left[i] = 0; right[i] = 0; }
}

#if defined(__bfin__) && defined(KG_ASM)
extern "C" void kg_take_bfin(short* to, const int* left, const int* right, kg_u32 step);
extern "C" void kg_zero_bfin(int* left, int* right);
#define kg_take kg_take_bfin
#define kg_zero kg_zero_bfin
#else
#define kg_take kg_take_c
#define kg_zero kg_zero_c
#endif

// x times g / 65536, g 0 .. 65536, toward 0 (crush's `scaled`, with no branch).
static inline int kg_scaled(int x, kg_u32 g) {
    kg_u32 sign = 0u - ((kg_u32)x >> 31);
    kg_u32 m = ((kg_u32)x ^ sign) - sign;
    kg_u32 p = (m >> 16) * g + (((m & 0xffffu) * g) >> 16);
    return (int)((p ^ sign) - sign);
}

// The fade toward `target` (0 muted, 65536 through) over this block. Only a switch's block multiplies; then the
// block is either left as it is or made silent.
static inline void kg_gain(KgState* s, int* left, int* right, int target) {
    int g = s->gain;
    if (g == target) {
        if (g == 0) kg_zero(left, right);
        return;
    }
    int step = (target - g) >> 6;                 // over the 64 frames: +-1024 a frame
    for (kg_u32 i = 0; i < (kg_u32)KG_FRAMES; ++i) {
        g += step;
        left[i] = kg_scaled(left[i], (kg_u32)g);
        right[i] = kg_scaled(right[i], (kg_u32)g);
    }
    s->gain = target;
}
