// render.c: demos of the reference model (WAV, 16-bit stereo) and the compensation calibration.
//   render cal                 print the wet gain (dB) to take back, by mode and drive
//   render demo <dir>          write the demo WAVs
#include "gz_ref.h"
#include "signals.h"
#include <stdio.h>

static void wav(const char* path, const float* l, const float* r, long n) {
    FILE* f = fopen(path, "wb"); if (!f) { perror(path); exit(1); }
    unsigned int sr = 44100, br = sr * 4, data = (unsigned)n * 4, riff = 36 + data;
    unsigned short ch = 2, ba = 4, bits = 16, fmt = 1; unsigned int fl = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fl, 4, 1, f);
    fwrite(&fmt, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f);
    fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
    for (long i = 0; i < n; ++i) {
        short a = (short)lrint(fmax(-1, fmin(1, l[i])) * 32767), b = (short)lrint(fmax(-1, fmin(1, r[i])) * 32767);
        fwrite(&a, 2, 1, f); fwrite(&b, 2, 1, f);
    }
    fclose(f);
}

static void run(GzRefKnobs* k, float* l, float* r, long n) {
    GzRefState s; gz_ref_start(&s);
    for (long i = 0; i < n; i += 64) gz_ref_block(&s, k, l + i, r + i, (int)(n - i < 64 ? n - i : 64));
}

static double rms(const float* x, long from, long n) { double a = 0; for (long i = from; i < n; ++i) a += x[i] * x[i]; return sqrt(a / (n - from)); }

// The wet gain (dB, wet over dry RMS, no clipper) for a -12 dBFS sawtooth chord, depth 0.
static double wet_gain(int mode, double drive_db, double bias) {
    long n = 44100; float* l = malloc(n * 4); float* r = malloc(n * 4); float* l0 = malloc(n * 4);
    make_synth(l, r, n);
    for (long i = 0; i < n; ++i) { l[i] *= 0.5f; r[i] = l[i]; l0[i] = l[i]; }   // about -12 dBFS peak
    GzRefKnobs k = {0}; k.speed = 0.3; k.depth = 0; k.bias = bias; k.shape = GZ_SHAPE_CAL; k.wave = 0; k.mode = mode;
    k.drive_db = drive_db; k.mix = 1; k.comp = 0.05;                     // 0.05: stays under the output clipper
    run(&k, l, r, n);
    double g = 20 * log10(rms(l, 4410, n) / 0.05 / rms(l0, 4410, n));
    free(l); free(r); free(l0);
    return g;
}

int main(int argc, char** argv) {
    if (argc > 1 && !strcmp(argv[1], "cal")) {
        for (int mode = 0; mode < 2; ++mode)
            for (int dr = -24; dr <= 24; dr += 4) {
                double g;
                if (mode == 0) g = wet_gain(0, dr, 1.0);
                else { g = 0; for (int i = 0; i < 5; ++i) g += wet_gain(1, dr, 0.6 + 0.1 * i); g /= 5; }
                printf("mode %d drive %+3d dB: wet gain %.2f dB\n", mode, dr, g);
            }
        return 0;
    }
    if (argc > 2 && !strcmp(argv[1], "demo")) {
        long n = 44100 * 8; float* src[3]; const char* name[3] = { "synth", "pluck", "drums" };
        float* l = malloc(n * 4); float* r = malloc(n * 4);
        for (int i = 0; i < 3; ++i) src[i] = malloc(n * 8);
        make_synth(src[0], src[0] + n, n); make_pluck(src[1], src[1] + n, n); make_drums(src[2], src[2] + n, n);
        struct { const char* tag; int mode, wave; double speed, depth, bias, drive; } P[] = {
            { "vca_tri_tremolo", 0, 2, 0.45, 0.6, 0.80, 0 },
            { "vca_square_chop", 0, 3, 0.62, 1.0, 0.72, 0 },
            { "vca_fall_mandolin", 0, 1, 0.85, 1.0, 0.75, 0 },     // the article: fast decaying ramp on the VCA
            { "vcf_rise_bubble", 1, 0, 0.70, 1.0, 0.75, 0 },       // the article: rising ramp into the filter
            { "vcf_tri_slow_sweep", 1, 2, 0.25, 1.0, 0.75, 0 },    // the article: slow triangle in the filter
            { "vcf_fall_waawaa", 1, 1, 0.35, 1.0, 0.72, 0 },
            { "vcf_static_hot", 1, 0, 0.3, 0.0, 0.85, 12 },
        };
        for (unsigned p = 0; p < sizeof P / sizeof P[0]; ++p)
            for (int s = 0; s < 3; ++s) {
                memcpy(l, src[s], n * 4); memcpy(r, src[s] + n, n * 4);
                GzRefKnobs k = {0}; k.speed = P[p].speed; k.depth = P[p].depth; k.bias = P[p].bias; k.shape = GZ_SHAPE_CAL;
                k.wave = P[p].wave; k.mode = P[p].mode; k.drive_db = P[p].drive; k.mix = 1; k.mismatch = 1;
                static double kc[16]; static int have[16];
                if (!have[p]) { double g = P[p].mode ? 0 : wet_gain(0, P[p].drive, 1.0);
                    if (P[p].mode) { for (int i = 0; i < 5; ++i) g += wet_gain(1, P[p].drive, 0.6 + 0.1 * i); g /= 5; }
                    kc[p] = pow(10, -g / 20); have[p] = 1; }
                k.comp = kc[p];
                run(&k, l, r, n);
                char path[512]; snprintf(path, sizeof path, "%s/%s_%s.wav", argv[2], P[p].tag, name[s]);
                wav(path, l, r, n);
            }
        for (int s = 0; s < 3; ++s) { char path[512]; snprintf(path, sizeof path, "%s/dry_%s.wav", argv[2], name[s]); wav(path, src[s], src[s] + n, n); }
        return 0;
    }
    fprintf(stderr, "usage: render cal | render demo <dir>\n");
    return 2;
}
