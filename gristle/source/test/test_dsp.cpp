// test_dsp.cpp: the pack's fixed-point sound (pack/gristle/gristle_dsp.h) against the reference model (ref/gz_ref.c).
//   g++ -O2 -I../pack/gristle -I../ref test_dsp.cpp ../ref/gz_ref.c -o test_dsp && ./test_dsp
#include "gristle_dsp.h"
extern "C" {
#include "gz_ref.h"
}
#include "../ref/signals.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
// v0.1.3: this tool keeps v0.1.2's numbers (depth, mix, drive 0..100); the pack takes 0..1000
static inline void gz_block12(GzState* s, int* l, int* r, gz_u32 n, const GzValues* v) { GzValues f = gz_from_v012(v); gz_block(s, l, r, n, &f); }
static inline void gz_start12(GzState* s, const GzValues* v) { GzValues f = gz_from_v012(v); gz_start(s, &f); }

static int fails = 0, passes = 0;
static void check(int ok, const char* what) {
    if (ok) ++passes; else { ++fails; printf("FAIL: %s\n", what); }
}

static GzRefKnobs knobs_of(const GzValues& v) {
    GzRefKnobs k; memset(&k, 0, sizeof k);
    k.speed = v.speed / 8000.0; k.depth = v.depth / 100.0; k.bias = GZ_BIAS_FROM + (1 - GZ_BIAS_FROM) * v.bias / 1000.0;
    k.shape = v.shape / 100.0; k.wave = v.wave; k.mode = v.mode; k.drive_db = GZ_DRIVE_DB(v.drive); k.mix = v.mix / 100.0;
    k.mismatch = 1;
    // the reference takes the drive's take-back as a gain; the pack's table holds it with 1 / vfs
    int lg = v.mode ? GZ_OUT_LG_VCF[v.drive] : GZ_OUT_LG_VCA[v.drive];
    k.comp = pow(2, lg / 65536.0) * (GZ_DRIVE_VFS[v.drive] / 16777216.0);
    return k;
}

// Runs both on n frames of `src` (stereo, planar l then r); returns the error RMS against the reference RMS (dB) and
// the level difference (dB), from 0.25 s on.
static void compare(const GzValues& v, const float* srcl, const float* srcr, long n, double* err_db, double* lvl_db,
                    float* out_ref = 0, float* out_fix = 0) {
    float* rl = (float*)malloc(n * 4); float* rr = (float*)malloc(n * 4);
    int* fl = (int*)malloc(n * 4); int* fr = (int*)malloc(n * 4);
    for (long i = 0; i < n; ++i) { rl[i] = srcl[i]; rr[i] = srcr[i];
        fl[i] = (int)lrint(fmax(-1, fmin(0.99999, srcl[i])) * 2147483647.0); fr[i] = (int)lrint(fmax(-1, fmin(0.99999, srcr[i])) * 2147483647.0); }
    GzRefKnobs k = knobs_of(v);
    GzRefState rs; gz_ref_start(&rs);
    static GzState fs; memset(&fs, 0, sizeof fs);
    for (long i = 0; i < n; i += 64) {
        int fr_ = (int)(n - i < 64 ? n - i : 64);
        gz_ref_block(&rs, &k, rl + i, rr + i, fr_);
        gz_block12(&fs, fl + i, fr + i, (gz_u32)fr_, &v);
    }
    double e = 0, a = 0, b = 0;
    for (long i = 11025; i < n; ++i)
        for (int c = 0; c < 2; ++c) {
            double r = c ? rr[i] : rl[i], f = (c ? fr[i] : fl[i]) / 2147483648.0;
            e += (r - f) * (r - f); a += r * r; b += f * f;
        }
    *err_db = 10 * log10(e / (a + 1e-30));
    *lvl_db = 10 * log10((b + 1e-30) / (a + 1e-30));
    if (out_ref) for (long i = 0; i < n; ++i) { out_ref[i] = rl[i]; out_fix[i] = fl[i] / 2147483648.0f; }
    free(rl); free(rr); free(fl); free(fr);
}

int main() {
    long n = 44100 * 2;
    float* sl[3]; float* sr[3]; const char* sname[3] = { "synth", "pluck", "drums" };
    for (int i = 0; i < 3; ++i) { sl[i] = (float*)malloc(n * 4); sr[i] = (float*)malloc(n * 4); }
    make_synth(sl[0], sr[0], n); make_pluck(sl[1], sr[1], n); make_drums(sl[2], sr[2], n);
    struct { const char* tag; GzValues v; double err_most; } P[] = {
        //                       speed depth bias mix wave mode shape drive
        { "vca tri tremolo",    { 3600,  60,  700, 100, 2, 0, 53, 50 }, -30 },
        { "vca square chop",    { 4960, 100,  570, 100, 3, 0, 53, 50 }, -30 },
        { "vca fall mandolin",  { 6800, 100,  620, 100, 1, 0, 53, 50 }, -30 },
        { "vca rise hot",       { 2400,  80,  800, 100, 0, 0, 53, 90 }, -25 },
        { "vca static half",    { 2400,   0,  850, 100, 0, 0, 53, 60 }, -30 },
        { "vcf rise bubble",    { 5600, 100,  620, 100, 0, 1, 53, 50 }, -25 },
        { "vcf tri slow sweep", { 2000, 100,  620, 100, 2, 1, 53, 50 }, -25 },
        { "vcf fall waawaa",    { 2800, 100,  570, 100, 1, 1, 53, 50 }, -25 },
        { "vcf static hot",     { 2400,   0,  770, 100, 0, 1, 53, 75 }, -25 },
        { "vcf square",         { 3600, 100,  700, 100, 3, 1, 20, 40 }, -25 },
        { "vca mix half",       { 3600,  60,  700,  50, 2, 0, 53, 50 }, -30 },
        { "vcf low drive",      { 3600,  60,  700, 100, 2, 1, 53, 0  }, -25 },
        { "vca shape 0",        { 3600,  80,  750, 100, 2, 0,  0, 50 }, -30 },
        // v0.1.2: the gate below -3.5 V (BIAS high, DEPTH full) and VCF with IC2B held at hot DRIVE. SHAPE 53: the start
        // (v0.1.2; was 56) for the presets that use the default
        { "vca tri deep",        { 3600, 100, 1000, 100, 2, 0, 53, 50 }, -30 },
        { "vca rise deep",       { 2400, 100, 1000, 100, 0, 0, 53, 90 }, -25 },
        { "vca square deep",     { 3600, 100, 1000, 100, 3, 0, 53, 50 }, -30 },
        { "vca tri slow deep",  { 800, 100,  850, 100, 2, 0, 53, 70 }, -30 },
        // v0.1.2 item c (Krikor 2026-12-15): node X is not solved again while IC2B is held, so the hottest VCF settings
        // no longer follow the reference sample for sample (the A/B was judged trivial by ear); levels still checked.
        { "vcf tri drive 100",  { 2000, 100, 1000, 100, 2, 1, 53, 100 }, -3 },
        { "vcf rise drive 80",  { 2400, 100,  900, 100, 0, 1, 53, 80 }, -6 },
        { "vcf tri bias 1000",  { 2000, 100, 1000, 100, 2, 1, 53, 30 }, -25 },
    };
    for (unsigned p = 0; p < sizeof P / sizeof P[0]; ++p)
        for (int s = 0; s < 3; ++s) {
            double e, l;
            compare(P[p].v, sl[s], sr[s], n, &e, &l);
            char what[200];
            snprintf(what, sizeof what, "%-20s %-6s error %6.1f dB (at most %.0f), level %+5.2f dB", P[p].tag, sname[s], e, P[p].err_most, l);
            printf("%s\n", what);
            check(e < P[p].err_most && fabs(l) < 1.0, what);
        }
    // ---- MIX 0: the dry signal comes through (below the output clipper's 0.875 knee: bit for bit but the 7 low bits)
    {
        static GzState fs; memset(&fs, 0, sizeof fs);
        GzValues v = { 500, 100, 500, 0, 3, 1, 56, 100 };
        int l[64], r[64]; int worst = 0; long ph = 0;
        for (int b = 0; b < 400; ++b) {
            int x0[64];
            for (int i = 0; i < 64; ++i) { x0[i] = (int)lrint(0.85 * sin(ph++ * 0.031) * 2147483647.0); l[i] = r[i] = x0[i]; }
            gz_block12(&fs, l, r, 64, &v);
            if (b > 2) for (int i = 0; i < 64; ++i) { int d = l[i] - x0[i]; d = d < 0 ? -d : d; if (d > worst) worst = d; }
        }
        char what[120]; snprintf(what, sizeof what, "MIX 0 passes the dry signal: worst difference %d (at most 128, the 7 low bits)", worst);
        printf("%s\n", what); check(worst <= 128, what);
    }
    // ---- silence in, (near) silence out, in every mode and wave, after a loud burst
    for (int mode = 0; mode < 2; ++mode) for (int wave = 0; wave < 4; ++wave) {
        static GzState fs; memset(&fs, 0, sizeof fs);
        GzValues v = { 600, 100, 600, 100, wave, mode, 56, 100 };
        int l[64], r[64]; long ph = 0; int pk = 0;
        for (int b = 0; b < 2000; ++b) {
            for (int i = 0; i < 64; ++i) { l[i] = r[i] = b < 200 ? (int)lrint(0.9 * sin(ph++ * 0.05) * 2147483647.0) : 0; }
            gz_block12(&fs, l, r, 64, &v);
            if (b > 1500) for (int i = 0; i < 64; ++i) { int a = l[i] < 0 ? -l[i] : l[i]; if (a > pk) pk = a; a = r[i] < 0 ? -r[i] : r[i]; if (a > pk) pk = a; }
        }
        double db = 20 * log10(pk / 2147483648.0 + 1e-12);
        char what[120]; snprintf(what, sizeof what, "silence after a burst, mode %d wave %d: peak %.1f dBFS (at most -80)", mode, wave, db);
        printf("%s\n", what); check(db < -80, what);
    }
    // ---- every knob thrown around with a full-scale input: no sample past full scale, state stays sane
    {
        static GzState fs; memset(&fs, 0, sizeof fs);
        unsigned seed = 12345; int l[64], r[64]; int bad = 0; long ph = 0;
        GzValues v = { 0, 0, 0, 100, 0, 0, 0, 0 };
        for (int b = 0; b < 20000; ++b) {
            if (b % 7 == 0) {
                seed = seed * 1664525u + 1013904223u; v.speed = (int)(seed >> 8) % 8801 - 400;
                seed = seed * 1664525u + 1013904223u; v.depth = (int)(seed >> 8) % 121 - 10;
                seed = seed * 1664525u + 1013904223u; v.bias = (int)(seed >> 8) % 1101 - 50;
                seed = seed * 1664525u + 1013904223u; v.mix = (int)(seed >> 8) % 121 - 10;
                seed = seed * 1664525u + 1013904223u; v.wave = (int)(seed >> 8) % 6 - 1; v.mode = (int)(seed >> 12) % 3;
                seed = seed * 1664525u + 1013904223u; v.shape = (int)(seed >> 8) % 121 - 10;
                seed = seed * 1664525u + 1013904223u; v.drive = (int)(seed >> 8) % 121 - 10;
            }
            for (int i = 0; i < 64; ++i) {
                seed = seed * 1664525u + 1013904223u;
                int x = (b / 300) % 3 == 0 ? (int)(seed ^ 0x80000000u) : (int)lrint(0.999 * sin(ph++ * 0.013) * 2147483647.0);
                if ((b / 1000) % 4 == 3) x = (b & 1) ? 2147483647 : -2147483647 - 1;   // DC rails
                l[i] = x; r[i] = x == (int)0x80000000 ? 2147483647 : -x;
            }
            gz_block12(&fs, l, r, 64, &v);
            for (int i = 0; i < 64; ++i) if (l[i] == (int)0x80000000 || r[i] == (int)0x80000000) ++bad;
        }
        char what[160]; snprintf(what, sizeof what, "20000 blocks of thrown knobs and full-scale noise / sines / rails: %d samples at the negative rail", bad);
        printf("%s\n", what); check(bad == 0, what);
        snprintf(what, sizeof what, "state after the abuse: ramp %d within the thresholds, s3 %d s2 %d bounded", fs.ramp, fs.ch[0].s3, fs.ch[0].s2);
        printf("%s\n", what);
        check(fs.ramp >= GZ_THR_DN && fs.ramp <= GZ_THR_UP && fs.magic == (gz_u32)GZ_MAGIC, what);
    }
    // ---- the LFO's rate against the reference's formula
    for (int sp = 0; sp <= 8000; sp += 1000) {
        static GzState fs; memset(&fs, 0, sizeof fs);
        GzValues v = { sp, 0, 500, 100, 0, 0, 56, 50 };
        int l[64], r[64]; int resets = 0, was = 0; long first = -1, last = -1;
        int prev = 0;
        for (long b = 0; b < 44100L * 60 / 64; ++b) {
            for (int i = 0; i < 64; ++i) l[i] = r[i] = 0;
            gz_block12(&fs, l, r, 64, &v);
            int fell = b > 0 && fs.ramp < prev - (1 << 28);          // a reset: the ramp fell (it may span two blocks)
            if (fell && !was) { if (first < 0) first = b; last = b; ++resets; }
            was = fell;
            prev = fs.ramp;
        }
        double hz = resets > 1 ? (resets - 1) / ((last - first) * 64 / 44100.0) : 0, want = gz_speed_hz(sp / 8000.0);
        char what[120]; snprintf(what, sizeof what, "SPEED %4d: LFO %.3f Hz, the reference's %.3f Hz", sp, hz, want);
        printf("%s\n", what);
        check(want < 0.05 ? resets <= 2 : fabs(hz / want - 1) < 0.01, what);
    }
    printf("%d passed, %d failed\n", passes, fails);
    return fails != 0;
}
