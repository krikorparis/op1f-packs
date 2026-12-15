// render_fixed.cpp: the pack's fixed-point sound (what the OP-1 will play) on the demo material, WAV out, and a
// loudness table against the dry input.
//   render_fixed <dir>
#include "gristle_dsp.h"
#include "../ref/signals.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
// v0.1.3: this tool keeps v0.1.2's numbers (depth, mix, drive 0..100); the pack takes 0..1000. v0.1.4: SHAPE fixed (GZ_SHAPE_FIXED)
static inline void gz_block12(GzState* s, int* l, int* r, gz_u32 n, const GzValues* v) { GzValues f = gz_from_v012(v); gz_block(s, l, r, n, &f); }
static inline void gz_start12(GzState* s, const GzValues* v) { GzValues f = gz_from_v012(v); gz_start(s, &f); }
static void wav(const char* path, const int* l, const int* r, long n) {
    FILE* f = fopen(path, "wb"); unsigned int sr = 44100, br = sr * 4, data = (unsigned)n * 4, riff = 36 + data;
    unsigned short ch = 2, ba = 4, bits = 16, fmt = 1; unsigned int fl = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fl, 4, 1, f);
    fwrite(&fmt, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f);
    fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
    for (long i = 0; i < n; ++i) { short a = (short)(l[i] >> 16), b = (short)(r[i] >> 16); fwrite(&a, 2, 1, f); fwrite(&b, 2, 1, f); }
    fclose(f);
}
static double rms(const int* x, long n) { double a = 0; for (long i = 0; i < n; ++i) { double v = x[i] / 2147483648.0; a += v * v; } return sqrt(a / n); }
static double peak(const int* x, long n) { double a = 0; for (long i = 0; i < n; ++i) { double v = fabs(x[i] / 2147483648.0); if (v > a) a = v; } return a; }
int main(int argc, char** argv) {
    long n = 44100 * 6; const char* sname[3] = { "synth", "pluck", "drums" };
    float* sl = (float*)malloc(n * 4); float* sr = (float*)malloc(n * 4);
    int* l = (int*)malloc(n * 4); int* r = (int*)malloc(n * 4); int* dl = (int*)malloc(n * 4); int* dr = (int*)malloc(n * 4);
    struct { const char* tag; GzValues v; } P[] = {
        { "default",            { 3600,  60,  700, 100, 2, 0, GZ_SHAPE_FIXED, 50 } },
        { "vca_tri_tremolo",    { 3600,  60,  750, 100, 2, 0, GZ_SHAPE_FIXED, 50 } },
        { "vca_square_chop",    { 4960, 100,  570, 100, 3, 0, GZ_SHAPE_FIXED, 50 } },
        { "vca_fall_mandolin",  { 6800, 100,  620, 100, 1, 0, GZ_SHAPE_FIXED, 50 } },
        { "vca_rise_hot",       { 2400,  80,  800, 100, 0, 0, GZ_SHAPE_FIXED, 90 } },
        { "vcf_rise_bubble",    { 5600, 100,  620, 100, 0, 1, GZ_SHAPE_FIXED, 50 } },
        { "vcf_tri_slow_sweep", { 2000, 100,  620, 100, 2, 1, GZ_SHAPE_FIXED, 50 } },
        { "vcf_fall_waawaa",    { 2800, 100,  570, 100, 1, 1, GZ_SHAPE_FIXED, 50 } },
        { "vcf_static_hot",     { 2400,   0,  770, 100, 0, 1, GZ_SHAPE_FIXED, 75 } },
        { "vcf_square_lowdrive",{ 3600, 100,  700, 100, 3, 1, 20, 20 } },
        // v0.1.2: the gate below -3.5 V (BIAS high, DEPTH full); C3 past 4 V while IC2B is held (VCF, hot DRIVE)
        { "vca_tri_deep",       { 3600, 100, 1000, 100, 2, 0, GZ_SHAPE_FIXED, 50 } },
        { "vcf_tri_hot",        { 2000, 100,  620, 100, 2, 1, GZ_SHAPE_FIXED, 90 } },
        { "vcf_tri_drive100",   { 2000, 100, 1000, 100, 2, 1, GZ_SHAPE_FIXED, 100 } },
    };
    printf("%-22s %-6s %9s %9s %9s %9s\n", "preset", "source", "dry rms", "wet rms", "dry peak", "wet peak");
    const char* only = getenv("RENDER_ONLY");   // a part of the presets' names: only those
    for (unsigned p = 0; p < sizeof P / sizeof P[0]; ++p)
        for (int s = 0; s < 3; ++s) {
            if (only && !strstr(P[p].tag, only)) continue;
            if (s == 0) make_synth(sl, sr, n); else if (s == 1) make_pluck(sl, sr, n); else make_drums(sl, sr, n);
            for (long i = 0; i < n; ++i) { dl[i] = l[i] = (int)lrint(fmax(-1, fmin(0.99999, sl[i])) * 2147483647.0); dr[i] = r[i] = (int)lrint(fmax(-1, fmin(0.99999, sr[i])) * 2147483647.0); }
            static GzState st; memset(&st, 0, sizeof st);
            for (long i = 0; i < n; i += 64) gz_block12(&st, l + i, r + i, (gz_u32)(n - i < 64 ? n - i : 64), &P[p].v);
            printf("%-22s %-6s %8.1fdB %8.1fdB %8.1fdB %8.1fdB\n", P[p].tag, sname[s], 20 * log10(rms(dl, n)), 20 * log10(rms(l, n)), 20 * log10(peak(dl, n)), 20 * log10(peak(l, n)));
            if (argc > 1) { char path[512]; snprintf(path, sizeof path, "%s/%s_%s.wav", argv[1], P[p].tag, sname[s]); wav(path, l, r, n);
                if (p == 0) { snprintf(path, sizeof path, "%s/dry_%s.wav", argv[1], sname[s]); wav(path, dl, dr, n); } }
        }
}
