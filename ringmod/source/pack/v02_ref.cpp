// v02_ref.cpp: the v0.2 sound (mono, OUTPUT 50), kept only as a reference for test_dsp.cpp. Not part of the pack.
// test_ref_v02.h is v0.2's ringmod_dsp.h, unchanged (v0.3's tables are a superset of v0.2's).
namespace v02 {
#include "test_ref_v02.h"
}
static v02::RmState state;
void v02_fresh() { state.magic = 0; }
void v02_run(int* buf, int n_blocks, int freq, int mix, int rate, int amount, int drive, int range, int wave) {
    v02::RmValues v = { freq, mix, rate, amount, drive, range, wave, 50 };
    for (int b = 0; b < n_blocks; ++b) v02::rm_block(&state, buf + 64 * b, 64, &v);
}
