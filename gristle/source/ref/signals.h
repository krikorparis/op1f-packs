// signals.h: test material for the renders and the calibration (generated, no samples needed).
#ifndef SIGNALS_H
#define SIGNALS_H
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct { double ph; } Saw;
static double blep(double t, double dt) {
    if (t < dt) { t /= dt; return t + t - t * t - 1.0; }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt; return t * t + t + t + 1.0; }
    return 0.0;
}
static double saw_next(Saw* s, double f) {
    double dt = f / 44100.0;
    double v = 2.0 * s->ph - 1.0 - blep(s->ph, dt);
    s->ph += dt; if (s->ph >= 1.0) s->ph -= 1.0;
    return v;
}

// a synth part: sawtooth chords, two voices a side detuned, 4 chords of 2 s
static void make_synth(float* l, float* r, long n) {
    static const double CH[4][3] = { {110.0, 164.81, 220.0}, {98.0, 146.83, 196.0}, {87.31, 130.81, 174.61}, {98.0, 146.83, 233.08} };
    Saw s[6]; memset(s, 0, sizeof s);
    for (long i = 0; i < n; ++i) {
        int c = (int)((i / 88200) & 3);
        double a = 0, b = 0;
        for (int v = 0; v < 3; ++v) { a += saw_next(&s[v], CH[c][v] * 1.002); b += saw_next(&s[3 + v], CH[c][v] * 0.998); }
        long t = i % 88200; double env = t < 400 ? t / 400.0 : (t > 86000 ? (88200 - t) / 2200.0 : 1.0);
        l[i] = (float)(0.25 * a * env / 3 * 2); r[i] = (float)(0.25 * b * env / 3 * 2);
    }
}

// a plucked part (Karplus-Strong), an arpeggio, a little apart left and right
static void make_pluck(float* l, float* r, long n) {
    static const double NOTE[8] = { 82.41, 123.47, 164.81, 207.65, 246.94, 207.65, 164.81, 123.47 };
    static float line[2048]; int len = 1, at = 0; double lp = 0;
    unsigned seed = 1;
    for (long i = 0; i < n; ++i) {
        if (i % 11025 == 0) {
            len = (int)(44100.0 / NOTE[(i / 11025) & 7]);
            for (int k = 0; k < len; ++k) { seed = seed * 1664525u + 1013904223u; line[k] = (float)(((seed >> 9) & 0xffff) / 32768.0 - 1.0); }
            at = 0; lp = 0;
        }
        double y = line[at];
        int nx = at + 1 == len ? 0 : at + 1;
        double v = 0.497 * (line[at] + line[nx]);
        lp = v; line[at] = (float)lp; at = nx;
        l[i] = (float)(0.5 * y); r[i] = (float)(0.45 * y);
    }
}

// drums: kick, snare, hats, 120 bpm
static void make_drums(float* l, float* r, long n) {
    unsigned seed = 7; double kph = 0;
    for (long i = 0; i < n; ++i) {
        long step = i % 5512; int beat = (int)((i / 5512) & 15);
        double t = step / 44100.0, y = 0;
        if (beat % 4 == 0) { double f = 50 + 120 * exp(-t * 30); kph += f / 44100.0; y += 0.9 * sin(2 * M_PI * kph) * exp(-t * 8); }
        seed = seed * 1664525u + 1013904223u; double nz = ((seed >> 9) & 0xffff) / 32768.0 - 1.0;
        if (beat % 8 == 4) y += 0.5 * nz * exp(-t * 18) + 0.3 * sin(2 * M_PI * 190 * t) * exp(-t * 20);
        if (beat % 2 == 1) y += 0.15 * nz * exp(-t * 60);
        l[i] = (float)y; r[i] = (float)y;
    }
    float pk = 0;                                   // held below full scale: the OP-1 can't pass more
    for (long i = 0; i < n; ++i) if (fabsf(l[i]) > pk) pk = fabsf(l[i]);
    if (pk > 0.98f) for (long i = 0; i < n; ++i) { l[i] *= 0.98f / pk; r[i] *= 0.98f / pk; }
}
#endif
