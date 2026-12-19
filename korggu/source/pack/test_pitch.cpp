// test_pitch.cpp: the ear on a computer. Builds snapshots of known notes (sine, saw, a plucked string with its
// harmonics a hair sharp, a square, with noise; 28 Hz .. 2.2 kHz, any detune, loud and quiet) and says how far
// kg_hear's answer is from the truth, in cents, and how many answers name the wrong note.
//   g++ -O2 -std=gnu++11 -o test_pitch test_pitch.cpp && ./test_pitch [cases]
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include "korggu_pitch.h"

static KgWork work;
static short snap[KG_SNAP];

static double frand(unsigned* s) { *s = *s * 1664525u + 1013904223u; return (*s >> 8) / 16777216.0; }

// kind 0 sine, 1 saw, 2 plucked (decaying, inharmonic a hair), 3 square, 4 sine + 2nd harmonic louder than the first
static void make(int kind, double f, double amp, double noise, unsigned* rng) {
    double ph = frand(rng) * 2 * M_PI;
    for (int i = 0; i < KG_SNAP; ++i) {
        double t = i / (double)KG_RATE, v = 0;
        if (kind == 0) v = sin(2 * M_PI * f * t + ph);
        else if (kind == 1) { for (int h = 1; h * f < 20000; ++h) v += sin(h * (2 * M_PI * f * t + ph)) / h; v *= 0.6; }
        else if (kind == 2) {
            for (int h = 1; h <= 12 && h * f < 20000; ++h) {
                double fh = h * f * sqrt(1 + 0.00002 * h * h);            // a string's stiffness
                v += sin(2 * M_PI * fh * t + h * ph) * exp(-t * (2 + h)) / h;
            }
        } else if (kind == 3) { for (int h = 1; h * f < 20000; h += 2) v += sin(h * (2 * M_PI * f * t + ph)) / h; v *= 0.8; }
        else { v = 0.3 * sin(2 * M_PI * f * t + ph) + 0.7 * sin(2 * 2 * M_PI * f * t + 2 * ph); }
        v = v * amp + noise * (frand(rng) * 2 - 1);
        if (v > 1) v = 1;
        if (v < -1) v = -1;
        snap[i] = (short)lround(v * 32767);
    }
}

int main(int argc, char** argv) {
    int cases = argc > 1 ? atoi(argv[1]) : 3000;
    unsigned rng = 12345;
    const char* kinds[5] = { "sine", "saw", "pluck", "square", "2nd>1st" };
    double worst[5] = {0}, sum[5] = {0};
    int count[5] = {0}, wrong[5] = {0}, deaf[5] = {0};
    double band_worst[8] = {0};
    for (int c = 0; c < cases; ++c) {
        int kind = c % 5;
        double midi = 23 + frand(&rng) * (97 - 23);                  // B0 (30.9 Hz) .. C#7 (2217 Hz)
        double f = 440 * pow(2, (midi - 69) / 12);
        double amp = pow(10, -(frand(&rng) * 50) / 20);              // 0 .. -50 dBFS
        double noise = amp * 0.01;
        make(kind, f, amp, noise, &rng);
        int ref10 = 4300 + (int)(frand(&rng) * 201);
        KgHeard h;
        kg_hear(&work, snap, ref10, 8, &h);
        double truth = 1200 * log2(f / (ref10 / 10.0)) * 100;         // hundredths of a cent above REF's A4
        if (kind == 2) {}                                             // the pluck's fundamental is f itself
        if (!h.voiced) { ++deaf[kind]; if (deaf[kind] <= 3) printf("  deaf: %s %.2f Hz, %.1f dBFS\n", kinds[kind], f, 20 * log10(amp)); continue; }
        double err = (h.cents - truth) / 100.0;
        if (fabs(err) > 50) { ++wrong[kind]; if (wrong[kind] <= 3) printf("  wrong: %s %.2f Hz heard %+.1f cents off (clarity %d)\n", kinds[kind], f, err, h.clarity); continue; }
        ++count[kind];
        sum[kind] += fabs(err);
        if (fabs(err) > worst[kind]) worst[kind] = fabs(err);
        int band = (int)((midi - 23) / 10);
        if (band > 7) band = 7;
        if (fabs(err) > band_worst[band] && kind != 2) band_worst[band] = fabs(err);
    }
    printf("%d cases\n", cases);
    for (int k = 0; k < 5; ++k)
        printf("%-8s heard %4d, deaf %3d, wrong note %3d, error mean %.4f worst %.4f cents\n", kinds[k], count[k], deaf[k], wrong[k],
               count[k] ? sum[k] / count[k] : 0.0, worst[k]);
    printf("worst error by range (sine, saw, square, 2nd>1st):\n");
    for (int b = 0; b < 8; ++b) printf("  %6.1f Hz ..  %.4f cents\n", 440 * pow(2, (23 + b * 10 - 69) / 12.0), band_worst[b]);
    // noise alone (white, and white low-passed): how often a note is named where there is none
    int named = 0;
    for (int c = 0; c < 400; ++c) {
        double amp = pow(10, -(frand(&rng) * 40) / 20), lp = 0, a = (c & 1) ? 0.05 : 1.0;
        for (int i = 0; i < KG_SNAP; ++i) { lp += a * ((frand(&rng) * 2 - 1) - lp); snap[i] = (short)lround(lp * amp * 32767); }
        KgHeard h;
        kg_hear(&work, snap, 4400, 8, &h);
        named += h.voiced;
    }
    printf("noise alone: a note named in %d of 400 (white and low-passed)\n", named);
    // the C reference of the sums against plain arithmetic
    short a[2048 + 8], bb[2048 + 8];
    for (int i = 0; i < 2056; ++i) { a[i] = (short)((rand() % 16383) - 8191); bb[i] = (short)((rand() % 16383) - 8191); }
    unsigned long long s = 0;
    for (int i = 0; i < 2048; ++i) { long long d = a[i] - bb[i]; s += (unsigned long long)(d * d); }
    printf("sqdiff check: %s\n", kg_sqdiff_c(a, bb, 2048) == (kg_u32)(s >> 8) ? "ok" : "WRONG");
    return 0;
}
