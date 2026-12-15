// test_clock.cpp (v0.1.4): the LFO locked to the unit's tempo, SHAPE fixed, BIAS clean, the divider.
//   g++ -O2 -Ipack/gristle test/test_clock.cpp -o build/test_clock && ./build/test_clock
#include "gristle_dsp.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
static int fails = 0, passes = 0;
#define CHECK(c, ...) do { int ok_ = (c); printf("  [%s] ", ok_ ? "PASS" : "FAIL"); printf(__VA_ARGS__); printf("\n"); if (ok_) ++passes; else ++fails; } while (0)

static const gz_u32 P120 = 60211200u;                       // a 96th of a beat at 120 BPM, samples x 2^18 (the header's)
static gz_u32 period_of(double bpm) { return (gz_u32)llround(44100.0 * 60.0 / bpm / 96.0 * 262144.0); }
static double div_beats(int div, int group) { double b = 4.0 / (1 << div); return group == 1 ? b * 1.5 : group == 2 ? b * 2 / 3 : b; }
static const char* const DIVN[7] = { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/64" };
static const char* const GRPN[3] = { "", ".", "T" };

// runs `blocks` blocks of 16 LFO steps with the clock; records the sample at which each cycle begins (the phase wraps)
struct Run { GzState s; GzValues v; GzClock c; long sample; long starts[4096]; int nstarts; };
static void run_init(Run* r, double bpm, int div, int group, int phase) {
    memset(r, 0, sizeof *r);
    GzValues v = { 3600, 1000, 500, 1000, GZ_WAVE_TRI, 0, GZ_SHAPE_FIXED, 500 }; r->v = v;
    gz_start(&r->s, &r->v);
    r->c.lock = 1; r->c.div = div; r->c.group = group; r->c.phase = phase; r->c.period = period_of(bpm);
}
static void run_blocks(Run* r, int blocks) {
    for (int b = 0; b < blocks; ++b) {
        int locked = gz_lock_block(&r->s, &r->c);
        for (int k = 0; k < 16; ++k) {
            gz_u32 was = r->s.lk_ph;
            if (locked) gz_lock_step(&r->s, GZ_WAVE_TRI, GZ_SHAPE_EVEN_V, GZ_DEPTH_WV[100], GZ_DEPTH_DEC[100], GZ_DEPTH_D[100], GZ_BIAS_V[500], 4 * GZ_BIAS_K[500]);
            r->sample += 4;
            // a cycle begins where the phase wraps, or where it was set back to 0 at the block's start
            if (locked && (r->s.lk_ph < was || (k == 0 && was == 0)) && r->nstarts < 4096) {
                long at = r->sample - (long)(r->s.lk_ph >> 8);
                if (!r->nstarts || r->starts[r->nstarts - 1] != at) r->starts[r->nstarts++] = at;
            }
        }
        if (r->c.tape_ok) r->c.tape_place += 64;
    }
}

int main() {
    printf("gristle clock test (v0.1.4)\n");
    // ---- the divider
    { int ok = 1; srand(7);
      for (int i = 0; i < 200000; ++i) {
          gz_u32 d = 1 + ((gz_u32)rand() & 0x3fffffff), n = (gz_u32)rand() * 2u + ((gz_u32)rand() & 1u); int sh = rand() % 9;
          unsigned long long want = ((unsigned long long)n << sh) / d;
          if (want >> 32) continue;
          if (gz_udiv(n, d, sh) != (gz_u32)want || gz_umod(n, d) != n % d) ok = 0;
      }
      CHECK(ok, "gz_udiv / gz_umod: exact against the C divide (200,000 random cases, shifts 0..8)"); }

    // ---- SHAPE fixed
    { GzState s; memset(&s, 0, sizeof s); GzValues v = { 800, 1000, 500, 1000, GZ_WAVE_TRI, 0, GZ_SHAPE_FIXED, 500 }; gz_start(&s, &v);
      int up = gz_speed_tab(GZ_SPEED_UP, 800), starts = 0, was = 0, n = 0, rise = 0, prev = 0;
      for (int k = 0; k < 4000000; ++k) {
          gz_lfo_step(&s, up, GZ_WAVE_TRI, gz_shape_v(v.shape), GZ_DEPTH_WV[100], GZ_DEPTH_DEC[100], GZ_DEPTH_D[100], GZ_BIAS_V[500], 4 * GZ_BIAS_K[500]);
          if (s.hi && !was && ++starts == 3) break;
          was = s.hi;
          if (starts >= 2) { if (n && s.tri > prev) ++rise; prev = s.tri; ++n; }
      }
      double share = (double)rise / (n - 1);
      CHECK(fabs(share - 0.5) < 0.0002, "SHAPE fixed (%.4f V): the triangle rises %.3f %% of its cycle at 0.81 Hz", GZ_SHAPE_EVEN_V / 16777216.0, 100 * share); }

    // ---- cycle lengths: every division, group and a few tempos; no drift over 3 minutes
    { int ok = 1; double worst = 0; int checked = 0;
      static const double BPM[5] = { 60, 90, 120, 145.5, 200 };
      for (int t = 0; t < 5; ++t) for (int g = 0; g < 3; ++g) for (int d = 0; d < 7; ++d) {
          Run* r = (Run*)malloc(sizeof(Run)); run_init(r, BPM[t], d, g, GZ_PHASE_FREE);
          int plays = gz_lock_div(r->c.period, d, g);
          double want = div_beats(plays, g) * 44100.0 * 60.0 / BPM[t];
          int blocks = (int)(180.0 * 44100 / 64);
          run_blocks(r, blocks);
          if (r->nstarts < 3) { ok = 0; free(r); continue; }
          int first = 1, last = r->nstarts - 1;
          double got = (double)(r->starts[last] - r->starts[first]) / (last - first);
          double drift = fabs((r->starts[last] - r->starts[first]) - want * (last - first));   // samples over the run
          // a step of 4 samples at each end, and the cycle's length kept to 1/256 of a sample (Q8)
          if (drift > 8 + (last - first) / 256.0) { ok = 0; printf("     %.1f BPM %s%s: drift %.1f samples over %d cycles of %.2f (got %.3f)\n", BPM[t], DIVN[plays], GRPN[g], drift, last - first, want, got); }
          if (fabs(got - want) / want > worst) worst = fabs(got - want) / want;
          ++checked; free(r);
      }
      CHECK(ok, "locked: %d cases (5 tempos x 7 divisions x 3 groups): cycle as the clock's within 1/256 sample a cycle over 3 min (worst %.2g)", checked, worst); }

    // ---- the fall-back to a slower division of the same group
    { int a = gz_lock_div(period_of(120), 6, 0), b = gz_lock_div(period_of(200), 6, 0), c = gz_lock_div(period_of(120), 6, 2),
          d = gz_lock_div(period_of(140), 6, 0), e = gz_lock_div(period_of(150), 6, 0), f = gz_lock_div(period_of(60), 6, 1);
      printf("     1/64 at 120: %s, at 140: %s, at 150: %s, at 200: %s; 1/64T at 120: %s%s; 1/64. at 60: %s%s\n",
             DIVN[a], DIVN[d], DIVN[e], DIVN[b], DIVN[c], GRPN[2], DIVN[f], GRPN[1]);
      CHECK(a == 6 && d == 6 && e == 5 && b == 5 && c == 5 && f == 6,
            "a division past 39 Hz plays the next slower one of its group (1/64 up to ~146 BPM, then 1/32; 1/64T -> 1/32T at 120)"); }

    // ---- phase: START sets the cycle's start where the tape starts
    { Run* r = (Run*)malloc(sizeof(Run)); run_init(r, 120, GZ_DIV_START, 0, GZ_PHASE_START);
      run_blocks(r, 333); long play_at = r->sample; r->c.playing = 1; r->nstarts = 0; run_blocks(r, 1000);
      CHECK(r->nstarts > 0 && r->starts[0] == play_at, "START: the cycle begins where the tape starts (%ld vs %ld)", r->nstarts ? r->starts[0] : -1, play_at);
      CHECK(r->nstarts > 1 && r->starts[1] - r->starts[0] == 22050, "START: then a quarter at 120 BPM is 22,050 samples (%ld)", r->nstarts > 1 ? r->starts[1] - r->starts[0] : -1);
      r->c.phase = GZ_PHASE_FREE; r->c.playing = 0; run_blocks(r, 10); long was = r->s.lk_ph; r->c.playing = 1; run_blocks(r, 1);
      CHECK(r->s.lk_ph == was + 16 * 1024 || r->s.lk_ph + r->s.lk_n == was + 16 * 1024, "FREE: the tape's start does not move the phase");
      free(r); }

    // ---- phase: BARS follows the tape's place (cycles on the tape's grid from frame 0)
    { Run* r = (Run*)malloc(sizeof(Run)); run_init(r, 120, 0, 0, GZ_PHASE_BARS);   // a bar: 88,200 samples
      run_blocks(r, 100); r->c.playing = 1; r->c.tape_ok = 1; r->c.tape_place = 88200 * 3 + 30000; r->nstarts = 0;
      long tape0 = r->sample - (long)r->c.tape_place;          // where the tape's frame 0 would be on our clock
      run_blocks(r, 6000);
      int ok = r->nstarts >= 3; for (int i = 0; i < r->nstarts; ++i) if ((r->starts[i] - tape0) % 88200 != 0) { ok = 0; printf("     off by %ld\n", (r->starts[i] - tape0) % 88200); }
      CHECK(ok, "BARS: every cycle begins on a bar of the tape (from frame 0), started mid-bar (%d bars)", r->nstarts);
      r->c.tape_place = 88200 * 7 + 100; tape0 = r->sample - (long)r->c.tape_place; r->nstarts = 0; run_blocks(r, 3000);
      ok = r->nstarts >= 1; for (int i = 0; i < r->nstarts; ++i) if ((r->starts[i] - tape0) % 88200 != 0) ok = 0;
      CHECK(ok, "BARS: after a jump of the tape (the loop's return), back on its bars");
      r->c.div = 4; r->c.group = 2; r->c.tape_place = 1000; tape0 = r->sample - 1000; r->nstarts = 0; run_blocks(r, 800);
      gz_u32 n = gz_lock_len(r->c.period, 4, 2); ok = r->nstarts >= 3;
      for (int i = 0; i < r->nstarts; ++i) { long k = (r->starts[i] - tape0) * 256; if (labs(k - (long)llround((double)k / n) * (long)n) > 1024) ok = 0; }
      CHECK(ok, "BARS: 1/16T on the tape's grid too (within a step)");
      free(r); }

    // ---- phase: NOTE sets it back at each note begun
    { Run* r = (Run*)malloc(sizeof(Run)); run_init(r, 100, 1, 0, GZ_PHASE_NOTE);
      run_blocks(r, 77); r->c.notes += 1; long at = r->sample; r->nstarts = 0; run_blocks(r, 3);
      CHECK(r->nstarts == 1 && r->starts[0] == at, "NOTE: a note begun starts the cycle (%ld vs %ld)", r->nstarts ? r->starts[0] : -1, at);
      r->c.phase = GZ_PHASE_START; r->c.notes += 1; r->nstarts = 0; run_blocks(r, 3);
      CHECK(r->nstarts == 0, "START: notes do not move the phase");
      free(r); }

    // ---- the lock's start, a change of tempo and division: no jump of the ramp
    { Run* r = (Run*)malloc(sizeof(Run)); run_init(r, 120, 2, 0, GZ_PHASE_FREE); r->c.lock = 0;
      int up = gz_speed_tab(GZ_SPEED_UP, 3600), worst = 0;
      for (int b = 0; b < 500; ++b) for (int k = 0; k < 16; ++k) gz_lfo_step(&r->s, up, 2, GZ_SHAPE_EVEN_V, GZ_DEPTH_WV[100], GZ_DEPTH_DEC[100], GZ_DEPTH_D[100], GZ_BIAS_V[500], 4 * GZ_BIAS_K[500]);
      int before = r->s.ramp; r->c.lock = 1; run_blocks(r, 1);
      gz_u32 step_rise = (gz_u32)r->s.lk_up * 64u;
      worst = abs(r->s.ramp - before);
      CHECK(r->s.hi || (gz_u32)worst <= step_rise + (gz_u32)r->s.lk_up * 4u, "lock on: the ramp goes on from where it was (moved %.3f V in a block)", worst / 268435456.0);
      run_blocks(r, 200); gz_u32 share0 = gz_udiv(r->s.lk_ph, r->s.lk_n, 16);
      r->c.period = period_of(97); run_blocks(r, 0); gz_lock_block(&r->s, &r->c);
      gz_u32 share1 = gz_udiv(r->s.lk_ph, r->s.lk_n, 16);
      CHECK(share1 + 2 >= share0 && share1 <= share0 + 2, "a new tempo keeps the phase's share of the cycle (%u / %u of 65536)", share0, share1);
      free(r); }

    // ---- no clock, or no tempo: the LFO runs free, as before
    { GzState a, b; memset(&a, 0, sizeof a); memset(&b, 0, sizeof b);
      GzValues v = { 3600, 600, 700, 1000, 2, 0, GZ_SHAPE_FIXED, 500 }; gz_start(&a, &v); gz_start(&b, &v);
      GzClock c; memset(&c, 0, sizeof c); c.lock = 1; c.div = 2; c.period = 0;
      int la[64], ra[64], lb[64], rb[64], same = 1;
      for (int blk = 0; blk < 300; ++blk) {
          for (int i = 0; i < 64; ++i) la[i] = lb[i] = ra[i] = rb[i] = (int)(sin((blk * 64 + i) * 0.05) * 1e9);
          gz_block(&a, la, ra, 64, &v); gz_block_clock(&b, lb, rb, 64, &v, &c);
          for (int i = 0; i < 64; ++i) if (la[i] != lb[i] || ra[i] != rb[i]) same = 0;
      }
      CHECK(same, "locked with no tempo (period 0): the free LFO, sample for sample"); }

    // ---- the take-back's SPEED for a locked rate
    { int ok = 1; for (int sp = 0; sp <= 8000; sp += 37) { int e = gz_speed_of_up(gz_speed_tab(GZ_SPEED_UP, sp)); if (abs(e - sp) > 1) ok = 0; }
      CHECK(ok, "gz_speed_of_up: the inverse of SPEED's rise a sample (within a step, 0..8000)"); }

    // ---- BIAS clean
    { int ok = 1;
      for (int w = 0; w < 4; ++w) for (int d = 0; d <= 1000; d += 250) for (int sp = 800; sp <= 8000; sp += 3600) {
          GzValues v = { sp, d, 0, 1000, w, 0, GZ_SHAPE_FIXED, 500 };
          int b = gz_bias_clean(&v, sp), mid = gz_gate_mid(&v, sp, b);
          if (b > 0 && b < 1000 && abs(mid - GZ_GATE_CLEAN) > (1 << 24) / 50) ok = 0;
          if (w == 2 && sp == 800) printf("     BIAS clean, triangle, DEPTH %d: BIAS %d (shown %d), the swing's middle %.3f V\n", d, b, b / 10, mid / 16777216.0);
      }
      CHECK(ok, "BIAS clean: the gate's swing centred on %.1f V within 20 mV wherever BIAS can reach it", GZ_GATE_CLEAN / 16777216.0); }

    printf("%d passed, %d failed\n", passes, fails);
    return fails != 0;
}
