// test_clock.cpp (v0.11 BETA): the LFO locked to the unit's tempo, on a computer (ringmod_dsp.h alone).
// Checks the locked cycle's length against `period` for each division and group, the slower division when the LFO
// cannot go that fast, the phase's share kept across a tempo or division change, NOTES setting it back, FREE not, the
// free LFO's sound unchanged when not locked (the same samples as v0.10's rm_block), and rm_udiv against a division.
//   g++ -O2 -std=gnu++11 -Wall -Werror test_clock.cpp -o test_clock && ./test_clock
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "ringmod_dsp.h"

static int fails = 0, checks = 0;
#define CHECK(c, ...) do { int ok_ = (c); ++checks; printf("  [%s] ", ok_ ? "PASS" : "FAIL"); printf(__VA_ARGS__); printf("\n"); fails += !ok_; } while (0)

static RmState st;
static int L[64], R[64];
static RmValues V = { 4000, 100, 500, 50, 30, 1, 0, 0 };

static void silence() { for (int k = 0; k < 64; ++k) L[k] = R[k] = 0; }

// Samples per LFO cycle, measured over `blocks` blocks: the count of the phase's wraps.
static double cycle_of(RmClock* c, int blocks) {
    rm_start(&st, &V);
    silence(); rm_block_clock(&st, L, R, 64, &V, 0, c);
    unsigned prev = st.l_phase; int wraps = 0; long first = -1, last = -1;
    for (int b = 1; b <= blocks; ++b) {
        silence(); rm_block_clock(&st, L, R, 64, &V, 0, c);
        if (st.l_phase < prev) { ++wraps; if (first < 0) first = b; last = b; }
        prev = st.l_phase;
    }
    return wraps > 1 ? (double)(last - first) * 64.0 / (wraps - 1) : 0.0;
}

int main() {
    const unsigned P120 = 60211200u;                       // 120 beats a minute: a 96th of 22,050 samples, x 2^18
    printf("1. rm_udiv (no '/' on the Blackfin)\n");
    {
        srand(7); int bad = 0;
        for (int i = 0; i < 200000; ++i) {
            unsigned d = (unsigned)(rand() & 0x7fffffff) | 1u, n = (unsigned)rand() * 2u + (unsigned)(rand() & 1);
            int sh = rand() % 3 == 0 ? 16 : rand() % 2 ? 0 : 8;
            unsigned long long want = ((unsigned long long)n << sh) / d;
            if (want >> 32) continue;
            if (rm_udiv(n, d, sh) != (unsigned)want) ++bad;
        }
        CHECK(bad == 0, "rm_udiv == (n << sh) / d on 200,000 random cases");
        CHECK(rm_udiv(5, 10, 32) == 0x80000000u, "rm_udiv(5, 10, 32) is half of 2^32");
    }
    printf("2. the locked cycle against the tempo (120 BPM: a beat 22,050 samples)\n");
    {
        CHECK(((P120 * 3u) >> 13) == 22050u, "period 60,211,200 is a beat of 22,050 samples");
        static const char* const NAME[RM_DIVS] = { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/64" };
        static const char* const GROUP[RM_GROUPS] = { "", ".", "T" };
        double least = 44100.0 / 24.95;                    // the LFO's top, LFO RATE 1000 (24.95 Hz, the table's)
        for (int g = 0; g < RM_GROUPS; ++g) for (int d = 0; d < RM_DIVS; ++d) {
            RmClock c = { 1, d, g, RM_PHASE_FREE, P120, 0 };
            double want = 88200.0 / (1 << d) * (g == 1 ? 1.5 : g == 2 ? 2.0 / 3.0 : 1.0);
            int dd = d;
            while (dd > 0 && 88200.0 / (1 << dd) * (g == 1 ? 1.5 : g == 2 ? 2.0 / 3.0 : 1.0) < least) --dd;
            double plays = 88200.0 / (1 << dd) * (g == 1 ? 1.5 : g == 2 ? 2.0 / 3.0 : 1.0);
            int blocks = (int)(plays * 40 / 64) + 2;       // 40 cycles
            double got = cycle_of(&c, blocks);
            CHECK(fabs(got - plays) <= 64.0 / 39 + 0.01 && st.lk_div == dd,
                  "%s%s: %.1f samples a cycle, wanted %.1f%s (division that plays %d)", NAME[d], GROUP[g], got, plays,
                  dd != d ? " (slower: past 25 Hz)" : "", st.lk_div);
            (void)want;
        }
        // over a long time: no drift (the phase is a count of samples, not a rounded step)
        RmClock c = { 1, 2, 0, RM_PHASE_FREE, P120, 0 };
        rm_start(&st, &V); st.l_phase = 0;
        silence(); rm_block_clock(&st, L, R, 64, &V, 0, &c);
        unsigned ph0 = st.lk_ph;
        for (int b = 0; b < 22050; ++b) { silence(); rm_block_clock(&st, L, R, 64, &V, 0, &c); }   // 64 beats exactly
        CHECK(st.lk_ph == ph0, "after exactly 64 beats (1,411,200 samples) the phase is where it was: no drift");
    }
    printf("3. changes while locked\n");
    {
        RmClock c = { 1, 2, 0, RM_PHASE_FREE, P120, 0 };
        rm_start(&st, &V); st.l_phase = 0x40000000u;       // the free LFO at a quarter
        silence(); rm_block_clock(&st, L, R, 64, &V, 0, &c);
        double share = st.l_phase / 4294967296.0;
        CHECK(fabs(share - (0.25 + 64.0 / 22050)) < 1e-4, "the lock begins where the free LFO was (%.4f of the cycle)", share);
        for (int b = 0; b < 100; ++b) { silence(); rm_block_clock(&st, L, R, 64, &V, 0, &c); }
        double before = st.l_phase / 4294967296.0;
        c.period = P120 / 2 * 3;                           // 80 BPM
        silence(); rm_block_clock(&st, L, R, 64, &V, 0, &c);
        double after = st.l_phase / 4294967296.0, step = 64.0 / 33075;
        CHECK(fabs(after - before - step) < 2e-4, "a tempo change keeps the phase's share (%.4f -> %.4f)", before, after);
        c.div = 3;
        silence(); rm_block_clock(&st, L, R, 64, &V, 0, &c);
        double after2 = st.l_phase / 4294967296.0;
        CHECK(fabs(after2 - after - 64.0 / 16537.5) < 2e-4, "a division change keeps it too (%.4f -> %.4f)", after, after2);
        c.notes = 5;                                       // FREE: notes change nothing
        double b3 = st.l_phase / 4294967296.0;
        silence(); rm_block_clock(&st, L, R, 64, &V, 0, &c);
        CHECK(fabs(st.l_phase / 4294967296.0 - b3 - 64.0 / 16537.5) < 2e-4, "FREE: a note begun does not set the phase back");
        c.phase = RM_PHASE_NOTES;
        silence(); rm_block_clock(&st, L, R, 64, &V, 0, &c);
        CHECK(st.lk_ph != 64u << 8, "NOTES chosen: the count seen already is not a new note");
        c.notes = 6;
        silence(); rm_block_clock(&st, L, R, 64, &V, 0, &c);
        CHECK(st.lk_ph == 64u << 8 && st.lfo < -32000, "NOTES: a note begun sets it back to the cycle's start, the LFO at its lowest (%d)", st.lfo);
        V.wave = 1; c.notes = 7;
        silence(); rm_block_clock(&st, L, R, 64, &V, 0, &c);
        CHECK(st.lfo == -32767, "square: the cycle starts low too");
        V.wave = 0;
        unsigned p = st.l_phase;
        c.lock = 0;
        silence(); rm_block_clock(&st, L, R, 64, &V, 0, &c);
        CHECK(st.lk_on == 0 && st.lk_div == -1 && st.l_phase - p < 0x01000000u, "unlocked: the free LFO goes on from the locked phase");
    }
    printf("4. the sound when not locked is v0.10's\n");
    {
        static RmState a, b;
        RmClock off = { 0, 3, 1, 1, P120, 0 }, none = { 1, 3, 0, 0, 0, 0 };
        int la[64], ra[64], lb[64], rb[64], lc[64], rc[64], same = 1;
        static RmState c2;
        rm_start(&a, &V); rm_start(&b, &V); rm_start(&c2, &V);
        V.amount = 100;
        for (int blk = 0; blk < 2000; ++blk) {
            for (int k = 0; k < 64; ++k) {
                int x = (int)(0.4 * 2147483647.0 * sin((blk * 64 + k) * 0.05));
                la[k] = lb[k] = lc[k] = x; ra[k] = rb[k] = rc[k] = x / 2;
            }
            rm_block(&a, la, ra, 64, &V, 0);
            rm_block_clock(&b, lb, rb, 64, &V, 0, &off);
            rm_block_clock(&c2, lc, rc, 64, &V, 0, &none);
            for (int k = 0; k < 64; ++k) if (la[k] != lb[k] || ra[k] != rb[k] || la[k] != lc[k] || ra[k] != rc[k]) same = 0;
        }
        CHECK(same, "unlocked, and locked with no tempo (period 0): the same samples as rm_block, 2,000 blocks");
        V.amount = 50;
    }
    printf("5. the state\n");
    CHECK(sizeof(RmState) <= 1024, "RmState %u bytes, within the 1,024 the recipe asks", (unsigned)sizeof(RmState));
    printf("\n%s: %d of %d\n", fails ? "SOME CHECKS FAILED" : "ALL CHECKS PASSED", checks - fails, checks);
    return fails != 0;
}
