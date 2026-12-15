/* test.c — measurements of the MF-102 model against the hardware specs. */
#include "mf102.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

#define FS 48000.0f
#define PI 3.14159265358979

static void setup(mf102_t *m) {
    mf102_init(m, FS);
    mf102_set(m, MF102_DRIFT, 0); mf102_set(m, MF102_NOISE, 0);
    mf102_set(m, MF102_AMOUNT, 0); mf102_set(m, MF102_DRIVE, 0);
}

/* level (dBFS of a sine peak) of frequency f in x[0..n) — windowed Goertzel */
static double level_db(const float *x, int n, double f) {
    double re = 0, im = 0, wsum = 0;
    for (int i = 0; i < n; i++) {
        double w = 0.5 - 0.5 * cos(2 * PI * i / (n - 1));
        re += w * x[i] * cos(2 * PI * f * i / FS);
        im -= w * x[i] * sin(2 * PI * f * i / FS);
        wsum += w;
    }
    return 20 * log10(2 * sqrt(re * re + im * im) / wsum + 1e-12);
}

static double zc_freq(const float *x, int n) {
    int first = -1, last = -1, cnt = 0;
    for (int i = 1; i < n; i++)
        if (x[i - 1] < 0 && x[i] >= 0) { if (first < 0) first = i; last = i; cnt++; }
    return cnt > 1 ? (cnt - 1) * FS / (double)(last - first) : 0;
}

/* FREQUENCY pot position that gives the frequency hz on the current range */
static float pos_for(float hz, int hi) {
    float lo = hi ? 30.f : 0.6f, top = hi ? 4000.f : 80.f;
    float f = 1.0f / (1.0f / hz - 2 * 1.5e-6f);       /* undo Schmitt delay */
    return logf(f / lo) / logf(top / lo);
}

int main(void) {
    const int N = (int)FS * 25;
    float *x = calloc(N, sizeof(float)), *y = calloc(N, sizeof(float)), *c = calloc(N, sizeof(float));
    mf102_t m;
    int fails = 0;
#define CHECK(cond, ...) do { int ok_ = (cond); printf("  [%s] ", ok_ ? "PASS" : "FAIL"); printf(__VA_ARGS__); printf("\n"); fails += !ok_; } while (0)

    printf("1. Carrier frequency range (CARRIER OUTPUT jack)\n");
    struct { int hi; float pos; double expect; } cr[] = { {0,0,0.6}, {0,1,80}, {1,0,30}, {1,1,4000} };
    for (int k = 0; k < 4; k++) {
        setup(&m); mf102_set(&m, MF102_RANGE, (float)cr[k].hi); mf102_set(&m, MF102_FREQ, cr[k].pos); mf102_snap(&m);
        mf102_process(&m, x, y, N, NULL, c, NULL);
        double f = zc_freq(c, N);
        CHECK(fabs(f / cr[k].expect - 1) < 0.03, "%s pos %.0f: %.3f Hz (manual: %.1f Hz)", cr[k].hi ? "HI" : "LO", cr[k].pos, f, cr[k].expect);
    }

    printf("2. LFO rate range (LFO OUT jack)\n");
    for (int k = 0; k < 2; k++) {
        setup(&m); mf102_set(&m, MF102_RATE, (float)k); mf102_snap(&m);
        mf102_process(&m, x, y, N, NULL, NULL, c);
        double f = zc_freq(c, N);
        double e = k ? 25 : 0.1;
        CHECK(fabs(f / e - 1) < 0.05, "RATE %d: %.3f Hz (spec %.1f Hz)", k, f, e);
    }

    printf("3. LFO AMOUNT sweep depth\n");
    {
        setup(&m); mf102_set(&m, MF102_FREQ, 0.5f); mf102_set(&m, MF102_AMOUNT, 1); mf102_set(&m, MF102_RATE, 0.5f); mf102_snap(&m);
        double mn = 1e9, mx = 0;
        for (int b = 0; b < 400; b++) {
            mf102_process(&m, x, y, 480, NULL, NULL, NULL);
            double f = mf102_carrier_hz(&m); if (f < mn) mn = f; if (f > mx) mx = f;
        }
        CHECK(fabs(log2(mx / mn) - 3.0) < 0.1, "AMOUNT 10: carrier swept %.1f..%.1f Hz = %.2f octaves (spec: up to 3)", mn, mx, log2(mx / mn));
    }

    printf("4. Ring modulation, 440 Hz in (-20 dBFS), carrier 1000 Hz, MIX 10, DRIVE 0\n");
    {
        setup(&m); mf102_set(&m, MF102_FREQ, pos_for(1000, 1)); mf102_set(&m, MF102_MIX, 1); mf102_snap(&m);
        for (int i = 0; i < N; i++) x[i] = 0.1f * (float)sin(2 * PI * 440 * i / FS);
        mf102_process(&m, x, y, N, NULL, NULL, NULL);
        int s = (int)FS, n = (int)FS * 4;
        double d = level_db(y + s, n, 560), u = level_db(y + s, n, 1440);
        double a = level_db(y + s, n, 440), cb = level_db(y + s, n, 1000);
        double h3l = level_db(y + s, n, 2560), h3u = level_db(y + s, n, 3440);
        printf("     560 Hz (diff) %.1f dB | 1440 Hz (sum) %.1f dB | 440 Hz bleed %.1f dB | 1000 Hz carrier bleed %.1f dB\n", d, u, a, cb);
        printf("     carrier 3rd-harmonic products 2560 Hz %.1f dB, 3440 Hz %.1f dB\n", h3l, h3u);
        CHECK(fabs(d - u) < 0.5, "sum and difference equal (%.2f dB apart)", fabs(d - u));
        CHECK(d - a > 40 && d - cb > 35, "input >40 dB / carrier >35 dB down (%.1f / %.1f dB)", d - a, d - cb);
        CHECK(d - h3l > 25, "carrier is sine-like: 3rd-harmonic sidebands %.1f dB down", d - h3l);
    }

    printf("5. Dry level and wet/dry balance (1 kHz, -20 dBFS, DRIVE 0)\n");
    {
        for (int i = 0; i < N; i++) x[i] = 0.1f * (float)sin(2 * PI * 1000 * i / FS);
        setup(&m); mf102_set(&m, MF102_MIX, 0); mf102_snap(&m);
        mf102_process(&m, x, y, N, NULL, NULL, NULL);
        double dry = level_db(y + 48000, 96000, 1000);
        CHECK(fabs(dry + 20) < 0.3, "MIX 0: dry out %.2f dBFS (in -20 dBFS)", dry);
        setup(&m); mf102_set(&m, MF102_MIX, 1); mf102_set(&m, MF102_FREQ, pos_for(300, 1)); mf102_snap(&m);
        mf102_process(&m, x, y, N, NULL, NULL, NULL);
        double w = level_db(y + 48000, 96000, 700), w2 = level_db(y + 48000, 96000, 1300);
        double wrms = 10 * log10(pow(10, w / 10) + pow(10, w2 / 10));
        printf("     MIX 10: sidebands %.1f / %.1f dB, total %.1f dB vs dry -20 dB -> wet is %+.1f dB\n", w, w2, wrms, wrms + 20);
    }

    printf("6. MIX law (U11C/U11D pair): ring sideband level vs MIX pot\n     ");
    for (int k = 0; k <= 10; k++) {
        setup(&m); mf102_set(&m, MF102_MIX, k / 10.f); mf102_set(&m, MF102_FREQ, pos_for(300, 1)); mf102_snap(&m);
        mf102_process(&m, x, y, 96000, NULL, NULL, NULL);
        printf("%d:%+.0f/%+.0f  ", k, level_db(y + 24000, 72000, 700) + 20, level_db(y + 24000, 72000, 1000) + 20);
    }
    printf("\n     (pos: wet sideband dB / dry 1 kHz dB, relative to input)\n");

    printf("7. DRIVE: THD of dry path, 200 Hz at -10 dBFS\n     ");
    for (int k = 0; k <= 4; k++) {
        for (int i = 0; i < N; i++) x[i] = 0.316f * (float)sin(2 * PI * 200 * i / FS);
        setup(&m); mf102_set(&m, MF102_MIX, 0); mf102_set(&m, MF102_DRIVE, k / 4.f); mf102_snap(&m);
        mf102_process(&m, x, y, 96000, NULL, NULL, NULL);
        double f0 = pow(10, level_db(y + 48000, 48000, 200) / 20), h = 0;
        for (int j = 2; j <= 15; j++) h += pow(10, level_db(y + 48000, 48000, 200 * j) / 10);
        printf("drive %.2f: %.1f%% (out %.1f dB, LED %d)  ", k / 4.f, 100 * sqrt(h) / f0, 20 * log10(f0), mf102_level_led(&m));
    }
    printf("\n");

    printf("8. LEVEL LED vs input level (DRIVE 0)\n     ");
    const char *led[] = { "off", "green", "amber", "red" };
    for (int db = -40; db <= 0; db += 6) {
        for (int i = 0; i < 24000; i++) x[i] = (float)pow(10, db / 20.) * (float)sin(2 * PI * 300 * i / FS);
        setup(&m); mf102_process(&m, x, y, 24000, NULL, NULL, NULL);
        printf("%d dB:%s  ", db, led[mf102_level_led(&m)]);
    }
    printf("\n");

    printf("9. Robustness: random settings, loud noise, external carrier\n");
    {
        unsigned s = 1; int bad = 0;
        for (int t = 0; t < 30; t++) {
            setup(&m);
            for (int p = 0; p < MF102_NUM_PARAMS; p++) { s = s * 1103515245 + 12345; mf102_set(&m, (mf102_param)p, (s >> 16) / 65535.f); }
            for (int i = 0; i < 48000; i++) { s = s * 1103515245 + 12345; x[i] = (s >> 8) / 8388608.f - 1; c[i] = (float)sin(i * 0.01); }
            mf102_process(&m, x, y, 48000, t & 1 ? c : NULL, NULL, NULL);
            for (int i = 0; i < 48000; i++) if (!isfinite(y[i]) || fabsf(y[i]) > 1.0f) bad++;
        }
        CHECK(bad == 0, "no NaN/Inf, output always within +/-1.0 (%d bad samples)", bad);
    }

    printf("10. Speed (this machine, -O2, oversample x%d)\n", MF102_OVERSAMPLE);
    {
        setup(&m); mf102_set(&m, MF102_AMOUNT, 0.5f); mf102_snap(&m);
        for (int i = 0; i < N; i++) x[i] = 0.3f * (float)sin(i * 0.05);
        clock_t t0 = clock();
        for (int r = 0; r < 5; r++) mf102_process(&m, x, y, N, NULL, NULL, NULL);
        double sec = (double)(clock() - t0) / CLOCKS_PER_SEC, audio = 5.0 * N / FS;
        printf("     %.1f s of audio in %.3f s = %.0fx real time, %.0f ns/sample\n", audio, sec, audio / sec, 1e9 * sec / (audio * FS));
    }

    printf("\n%s (%d failure%s)\n", fails ? "SOME CHECKS FAILED" : "ALL CHECKS PASSED", fails, fails == 1 ? "" : "s");
    return fails != 0;
}
