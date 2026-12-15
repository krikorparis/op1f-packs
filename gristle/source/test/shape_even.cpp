// shape_even.cpp (v0.1.4): the SHAPE trimmer's voltage (Q24, Q2's base share) where the pack's own triangle rises for
// exactly half of its cycle (Krikor 2026-12-15: SHAPE fixed there, no knob). Bisection between SHAPE 85 and 88 at
// SPEED 800 (0.81 Hz, the build document's slow method 2), then the share at that voltage across SPEED, and the step.
//   g++ -O2 -I../pack/gristle shape_even.cpp -o shape_even && ./shape_even
#include "gristle_dsp.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <initializer_list>
static int t[400000];
static int cycle(int vshp, int speed) {                 // one settled cycle (reset to reset) of the triangle
    GzState s; memset(&s, 0, sizeof s); GzValues v = { speed, 1000, 500, 1000, GZ_WAVE_TRI, 0, 53, 500 }; gz_start(&s, &v);
    int up = gz_speed_tab(GZ_SPEED_UP, speed), n = 0, starts = 0, was = 0;
    for (int k = 0; k < 4000000; ++k) {
        gz_lfo_step(&s, up, GZ_WAVE_TRI, vshp, GZ_DEPTH_WV[100], GZ_DEPTH_DEC[100], GZ_DEPTH_D[100], GZ_BIAS_V[500], 4 * GZ_BIAS_K[500]);
        if (s.hi && !was) { if (++starts == 3) return n; }
        was = s.hi;
        if (starts >= 2 && n < 400000) t[n++] = s.tri;
    }
    return n;
}
static double rising(int len) { int u = 0; for (int i = 1; i < len; ++i) u += t[i] > t[i - 1]; return (double)u / (len - 1); }
static double step(int len) { return fabs((t[len - 1] - t[16]) / 16777216.0); }
int main() {
    int lo = GZ_SHAPE_V[85], hi = GZ_SHAPE_V[88];
    printf("SHAPE 85: %.4f, 86: %.4f, 87: %.4f, 88: %.4f at SPEED 800\n", rising(cycle(GZ_SHAPE_V[85], 800)), rising(cycle(GZ_SHAPE_V[86], 800)), rising(cycle(GZ_SHAPE_V[87], 800)), rising(cycle(GZ_SHAPE_V[88], 800)));
    while (hi - lo > 1) { int m = lo + (hi - lo) / 2; if (rising(cycle(m, 800)) < 0.5) lo = m; else hi = m; }
    double rl = rising(cycle(lo, 800)), rh = rising(cycle(hi, 800));
    int best = fabs(rl - 0.5) <= fabs(rh - 0.5) ? lo : hi;
    double sh = 85 + (double)(best - GZ_SHAPE_V[85]) / (GZ_SHAPE_V[86] - GZ_SHAPE_V[85]);
    printf("GZ_SHAPE_EVEN_V = %d (%.5f V, SHAPE %.3f on the old scale)\n", best, best / 16777216.0, sh);
    for (int sp : { 100, 300, 800, 2000, 3600, 5000, 6500, 8000 }) {
        int len = cycle(best, sp);
        printf("  SPEED %4d (%6.2f Hz): rising %.3f %% of %d steps, step at the reset %.2f V\n", sp, gz_rate_hz100(sp) / 100.0, 100 * rising(len), len, step(len));
    }
}
