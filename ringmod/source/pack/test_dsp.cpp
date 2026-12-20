// test_dsp.cpp: checks of the fixed-point MF-102 sound (ringmod_dsp.h) on a computer, block by block as the base
// calls it (64 frames of Q1.31 stereo, 44,100 Hz).
//   g++ -O2 -std=gnu++11 -Wall -Werror test_dsp.cpp v02_ref.cpp -o test_dsp && ./test_dsp [in.wav out.wav key=value...]
// Checks 1-9 are v0.2's, with the same audio on both sides; 10-15 are v0.3's (stereo, offset, clipper, external
// carrier, the mono shortcut, against v0.2, cost).
#include "ringmod_dsp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

static const double FS = 44100.0, PI = 3.14159265358979;

static int q31(double x) { x = x > 0.9999999 ? 0.9999999 : x < -1.0 ? -1.0 : x; return (int)lrint(x * 2147483647.0); }

// Stereo: inL/inR in, outL/outR out (outR may be 0); ext: an external carrier (interleaved, 2n floats) or 0.
static void run2(RmState* s, const RmValues* v, const float* inL, const float* inR, float* outL, float* outR, int n,
                 const float* ext = 0) {
    int l[64], r[64], e[128];
    for (int at = 0; at < n; at += 64) {
        int m = n - at < 64 ? n - at : 64;
        for (int k = 0; k < 64; ++k) {
            l[k] = q31(k < m ? inL[at + k] : 0.0);
            r[k] = q31(k < m ? inR[at + k] : 0.0);
            if (ext) { e[2 * k] = q31(k < m ? ext[2 * (at + k)] : 0.0); e[2 * k + 1] = q31(k < m ? ext[2 * (at + k) + 1] : 0.0); }
        }
        RmValues w = *v; if (ext) w.source = RM_SRC_IN_CARRIER;   // v0.13: the live input as the carrier (v0.12's EXT)
        rm_block(s, l, r, 64, &w, ext ? e : 0);
        for (int k = 0; k < m; ++k) {
            outL[at + k] = (float)(l[k] / 2147483648.0);
            if (outR) outR[at + k] = (float)(r[k] / 2147483648.0);
        }
    }
}

// The same audio on both sides: the left output (the right is checked equal in check 14).
static void run(RmState* s, const RmValues* v, const float* in, float* out, int n) { run2(s, v, in, in, out, 0, n); }

void v02_fresh();
void v02_run(int* buf, int n_blocks, int freq, int mix, int rate, int amount, int drive, int range, int wave);

static double level_db(const float* x, int n, double f) {
    double re = 0, im = 0, ws = 0;
    for (int i = 0; i < n; i++) {
        double w = 0.5 - 0.5 * cos(2 * PI * i / (n - 1));
        re += w * x[i] * cos(2 * PI * f * i / FS); im -= w * x[i] * sin(2 * PI * f * i / FS); ws += w;
    }
    return 20 * log10(2 * sqrt(re * re + im * im) / ws + 1e-12);
}

// the strongest level within +/-1.5 % of f (the carrier drifts, as the circuit's does), and where it is
static double peak_near(const float* x, int n, double f, double* where) {
    double best = -999, at = f;
    for (double g = f * 0.985; g <= f * 1.015; g += f * 0.0005) { double l = level_db(x, n, g); if (l > best) { best = l; at = g; } }
    if (where) *where = at;
    return best;
}

static RmValues defaults() { RmValues v = { 4000, 100, 500, 0, 0, 1, 0, 0 }; return v; }   // v0.8: FREQ 0..8000

// FREQUENCY value for a carrier of hz (HI or LO), measured through rm_carrier_tenths
static int freq_for(double hz, int hi) {
    RmValues v = defaults(); v.range = hi;
    int best = 0; double err = 1e9;
    for (int p = 0; p <= RM_FREQ_TOP; ++p) { v.freq = p; double e = fabs(rm_carrier_tenths(&v) / 10.0 - hz); if (e < err) { err = e; best = p; } }
    return best;
}

static int fails = 0;
#define CHECK(c, ...) do { int ok_ = (c); printf("  [%s] ", ok_ ? "PASS" : "FAIL"); printf(__VA_ARGS__); printf("\n"); fails += !ok_; } while (0)

// The carrier frequency measured from the output: a DC-free test, ring-modulate a steady 1 kHz sine at MIX 100
// and find the lower sideband.
static double measured_carrier(RmValues v, float* x, float* y, int n) {
    RmState s; memset(&s, 0, sizeof s);
    for (int i = 0; i < n; i++) x[i] = (float)(0.1 * sin(2 * PI * 1000 * i / FS));
    run(&s, &v, x, y, n);
    double fc = rm_carrier_tenths(&v) / 10.0, at;
    peak_near(y + 22050, n - 22050, 1000 + fc, &at);
    return at - 1000;
}

int main(int argc, char** argv) {
    const int N = (int)FS * 4;
    float* x = (float*)calloc(N * 8, sizeof(float));
    float* y = (float*)calloc(N * 8, sizeof(float));

    if (argc >= 3) {   // render a WAV (16-bit mono 44.1 kHz in, stereo out) through the effect
        FILE* f = fopen(argv[1], "rb"); if (!f) { perror(argv[1]); return 1; }
        static unsigned char head[44]; if (fread(head, 1, 44, f) != 44) return 1;
        int n = 0; short sm; float* in = (float*)calloc(44100 * 120, sizeof(float));
        while (n < 44100 * 120 && fread(&sm, 2, 1, f) == 1) in[n++] = sm / 32768.0f;
        fclose(f);
        RmValues v = defaults();
        for (int a = 3; a < argc; a++) {
            char k[32]; int val;
            if (sscanf(argv[a], "%31[^=]=%d", k, &val) != 2) continue;
            if (!strcmp(k, "freq")) v.freq = val; else if (!strcmp(k, "mix")) v.mix = val;
            else if (!strcmp(k, "rate")) v.rate = val; else if (!strcmp(k, "amount")) v.amount = val;
            else if (!strcmp(k, "drive")) v.drive = val; else if (!strcmp(k, "range")) v.range = val;
            else if (!strcmp(k, "wave")) v.wave = val; else if (!strcmp(k, "offset")) v.offset = val;
        }
        float* outL = (float*)calloc(n + 64, sizeof(float));
        float* outR = (float*)calloc(n + 64, sizeof(float));
        RmState s; memset(&s, 0, sizeof s);
        run2(&s, &v, in, in, outL, outR, n);
        // a stereo 16-bit 44.1 kHz WAV: the input is mono, the offset makes the two sides differ
        FILE* o = fopen(argv[2], "wb");
        unsigned bytes = (unsigned)n * 4u, riff = 36u + bytes, rate = 44100, byte_rate = 44100 * 4;
        unsigned short pcm = 1, ch = 2, align = 4, bits = 16; unsigned fmt_len = 16;
        fwrite("RIFF", 1, 4, o); fwrite(&riff, 4, 1, o); fwrite("WAVEfmt ", 1, 8, o); fwrite(&fmt_len, 4, 1, o);
        fwrite(&pcm, 2, 1, o); fwrite(&ch, 2, 1, o); fwrite(&rate, 4, 1, o); fwrite(&byte_rate, 4, 1, o);
        fwrite(&align, 2, 1, o); fwrite(&bits, 2, 1, o); fwrite("data", 1, 4, o); fwrite(&bytes, 4, 1, o);
        for (int i = 0; i < n; i++) for (int c = 0; c < 2; ++c) {
            int q = (int)lrint((c ? outR : outL)[i] * 32767); q = q > 32767 ? 32767 : q < -32768 ? -32768 : q;
            sm = (short)q; fwrite(&sm, 2, 1, o);
        }
        fclose(o);
        fprintf(stderr, "rendered %d frames, carrier %.1f Hz, LFO %.2f Hz\n", n, rm_carrier_tenths(&v) / 10.0, rm_lfo_tenths(&v) / 10.0);
        return 0;
    }

    printf("1. Carrier range (page readout and measured from the sidebands)\n");
    struct { int hi, freq; double spec; } cr[] = { {0, 0, 0.6}, {0, 8000, 80}, {1, 0, 30}, {1, 8000, 4000} };
    for (int i = 0; i < 4; i++) {
        RmValues v = defaults(); v.range = cr[i].hi; v.freq = cr[i].freq;
        double shown = rm_carrier_tenths(&v) / 10.0;
        double meas = (cr[i].spec >= 30) ? measured_carrier(v, x, y, N) : shown;
        CHECK(fabs(shown / cr[i].spec - 1) < 0.04 && fabs(meas / shown - 1) < 0.02,
              "%s FREQ %d: shown %.1f Hz, measured %.1f Hz (manual %.1f Hz)", cr[i].hi ? "HI" : "LO", cr[i].freq, shown, meas, cr[i].spec);
    }

    printf("2. LFO rate range\n");
    for (int r = 0; r <= 1000; r += 1000) {
        RmValues v = defaults(); v.rate = r;
        double hz = rm_lfo_tenths(&v) / 10.0;
        // measured: count LFO cycles through the state over 40 s
        RmState s; memset(&s, 0, sizeof s);
        int buf[64] = {0}, buf2[64] = {0}; int flips = 0, last = 0;
        for (int b = 0; b < (int)(100 * FS / 64); ++b) { rm_block(&s, buf, buf2, 64, &v, 0); int pos = s.lfo > 0; if (b && pos != last) ++flips; last = pos; }
        double meas = flips / 2.0 / 100.0;
        CHECK(fabs(meas / (r ? 25 : 0.1) - 1) < 0.1, "RATE %d: shown %.2f Hz, measured %.3f Hz (spec %.1f)", r, hz, meas, r ? 25.0 : 0.1);
    }

    printf("3. Ring modulation: 440 Hz at -20 dBFS, carrier ~1 kHz, MIX 100, DRIVE 0\n");
    {
        RmValues v = defaults(); v.freq = freq_for(1000, 1);
        double fc = rm_carrier_tenths(&v) / 10.0;
        RmState s; memset(&s, 0, sizeof s);
        for (int i = 0; i < N; i++) x[i] = (float)(0.1 * sin(2 * PI * 440 * i / FS));
        run(&s, &v, x, y, N);
        int o = 22050, n = N - o;
        double at; double hi = peak_near(y + o, n, fc + 440, &at); fc = at - 440;
        double lo = peak_near(y + o, n, fc - 440, 0), a = level_db(y + o, n, 440), c = peak_near(y + o, n, fc, 0);
        double h3 = peak_near(y + o, n, 3 * fc - 440, 0);
        printf("     carrier %.1f Hz: %.0f Hz %.1f dB, %.0f Hz %.1f dB, 440 Hz bleed %.1f dB, carrier bleed %.1f dB, 3rd-harmonic sideband %.1f dB\n",
               fc, fc - 440, lo, fc + 440, hi, a, c, h3);
        CHECK(fabs(lo - hi) < 0.5, "sum and difference equal");
        CHECK(lo - a > 40 && lo - c > 30, "input %.1f dB and carrier %.1f dB below the sidebands", lo - a, lo - c);
        CHECK(lo - h3 > 40, "sine-like carrier: 3rd-harmonic sideband %.1f dB down", lo - h3);
    }

    printf("4. Dry level (MIX 0) and noise floor\n");
    {
        RmValues v = defaults(); v.mix = 0;
        RmState s; memset(&s, 0, sizeof s);
        for (int i = 0; i < N; i++) x[i] = (float)(0.1 * sin(2 * PI * 1000 * i / FS));
        run(&s, &v, x, y, N);
        double d = level_db(y + 22050, N - 22050, 1000);
        CHECK(fabs(d + 20) < 0.3, "1 kHz -20 dBFS in -> %.2f dBFS out", d);
        double h = 0; for (int j = 2; j < 10; j++) h += pow(10, level_db(y + 22050, N - 22050, 1000.0 * j) / 10);
        CHECK(10 * log10(h) - d < -50, "harmonics %.1f dB below (OTA tanh at this level)", 10 * log10(h) - d);
        memset(x, 0, N * sizeof(float)); v.mix = 100; memset(&s, 0, sizeof s);
        run(&s, &v, x, y, N);
        double e = 0; for (int i = 22050; i < N; i++) e += (double)y[i] * y[i];
        double nf = 10 * log10(e / (N - 22050) + 1e-20);
        CHECK(nf < -55, "silence in, MIX 100: %.1f dBFS out (the residual carrier bleed)", nf);
    }

    printf("5. MIX law, wet sideband / dry level vs MIX\n     ");
    for (int m = 0; m <= 100; m += 10) {
        RmValues v = defaults(); v.mix = m; v.freq = freq_for(300, 1);
        double fc = rm_carrier_tenths(&v) / 10.0;
        RmState s; memset(&s, 0, sizeof s);
        for (int i = 0; i < N / 2; i++) x[i] = (float)(0.1 * sin(2 * PI * 1000 * i / FS));
        run(&s, &v, x, y, N / 2);
        printf("%d:%+.0f/%+.0f ", m, peak_near(y + 11025, N / 2 - 11025, 1000 + fc, 0) + 20, level_db(y + 11025, N / 2 - 11025, 1000) + 20);
    }
    printf("\n");

    printf("6. DRIVE (dry, 200 Hz at -10 dBFS): THD and LEVEL LED\n     ");
    for (int d = 0; d <= 100; d += 25) {
        RmValues v = defaults(); v.mix = 0; v.drive = d;
        RmState s; memset(&s, 0, sizeof s);
        for (int i = 0; i < N / 2; i++) x[i] = (float)(0.316 * sin(2 * PI * 200 * i / FS));
        run(&s, &v, x, y, N / 2);
        double f0 = pow(10, level_db(y + 11025, N / 2 - 11025, 200) / 20), h = 0;
        for (int j = 2; j < 15; j++) h += pow(10, level_db(y + 11025, N / 2 - 11025, 200.0 * j) / 10);
        printf("drive %d: %.1f%% LED %d   ", d, 100 * sqrt(h) / f0, rm_level_led(s.peak));
    }
    printf("\n");

    printf("6b. DRIVE's gain taken back before the clipper (v0.7, set for a typical level): dry 220 Hz sines\n");
    {
        int ok = 1, quiet_ok = 1;
        double amps[2] = { 0.25, 0.01 };
        for (int a_ = 0; a_ < 2; ++a_) {
            double l0 = 0;
            for (int d = 0; d <= 100; d += (d < 75 ? 25 : 5)) {
                RmValues v = defaults(); v.mix = 0; v.drive = d;
                RmState s; memset(&s, 0, sizeof s);
                for (int i = 0; i < N / 2; i++) x[i] = (float)(amps[a_] * sin(2 * PI * 220 * i / FS));
                run(&s, &v, x, y, N / 2);
                double e = 0; for (int i = 11025; i < N / 2; ++i) e += (double)y[i] * y[i];
                double l = 10 * log10(e / (N / 2 - 11025));
                if (d == 0) l0 = l;
                double want = 6.0 * d / 100;
                printf("     %.0f dBFS, DRIVE %d: %+.2f dB%s\n", 20 * log10(amps[a_]), d, l - l0, a_ == 0 ? " (want 6 dB x DRIVE/100)" : "");
                if (a_ == 0 && fabs(l - l0 - want) > 0.2) ok = 0;
                if (a_ == 1 && l - l0 < want - 0.2) quiet_ok = 0;
            }
        }
        CHECK(ok, "a -12 dBFS sine gets 6 dB x DRIVE/100 louder, within 0.2 dB");
        CHECK(quiet_ok, "a quiet (-40 dBFS) one at least that much (never more of the gain taken back than the drive adds)");
    }

    printf("7. Against the float model (same settings, the float model without oversampling)\n");
    {
        // Rendered separately by compare.sh; here only the fixed-point side's statistics.
        printf("     see compare.sh\n");
    }

    printf("8. Extremes: full-scale noise and square waves at every setting corner, no overflow\n");
    {
        int bad = 0; unsigned r = 7;
        int corners[2][8] = { {0, 0, 0, 0, 0, 0, 0, 0}, {8000, 100, 1000, 100, 100, 1, 1, 100} };
        for (int c = 0; c < 256; ++c) {
            RmValues v; int* p = &v.freq;
            for (int k = 0; k < 8; ++k) p[k] = corners[(c >> k) & 1][k];
            RmState s; memset(&s, 0, sizeof s);
            for (int i = 0; i < 8820; ++i) { r = r * 1103515245 + 12345; x[i] = (c & 1) ? ((i / 50) & 1 ? 1.0f : -1.0f) : (float)((r >> 8) / 8388608.0 - 1.0); }
            run(&s, &v, x, y, 8820);
            for (int i = 0; i < 8820; ++i) if (!(fabsf(y[i]) <= 1.0f)) ++bad;
        }
        CHECK(bad == 0, "256 corner settings, %d samples out of range (build with -fsanitize=signed-integer-overflow to catch any wrap)", bad);
    }

    printf("9. Against v0.2 (the approved sound): the same audio on both sides, 5 settings (DRIVE 0: unchanged; else v0.7)\n");
    {
        struct { int freq, mix, rate, amount, drive, range, wave; } st[5] = {
            {500, 100, 500, 0, 0, 1, 0}, {300, 70, 400, 60, 30, 1, 0}, {800, 100, 700, 30, 60, 1, 1},
            {600, 50, 200, 0, 10, 0, 0}, {900, 100, 900, 100, 100, 1, 1} };
        const int B = (int)(4 * FS / 64);
        int* a = (int*)calloc(64 * B, sizeof(int));
        for (int c = 0; c < 5; ++c) {
            unsigned r = 11;
            for (int i = 0; i < 64 * B; ++i) { r = r * 1103515245 + 12345;
                x[i] = (float)(0.25 * sin(2 * PI * 220 * i / FS) + 0.1 * sin(2 * PI * 1370 * i / FS) + 0.02 * ((r >> 8) / 8388608.0 - 1.0)); }
            for (int i = 0; i < 64 * B; ++i) a[i] = q31(x[i]);
            v02_fresh();
            v02_run(a, B, st[c].freq, st[c].mix, st[c].rate, st[c].amount, st[c].drive, st[c].range, st[c].wave);
            RmValues v = { st[c].freq << RM_FREQ_FINE, st[c].mix, st[c].rate, st[c].amount, st[c].drive, st[c].range, st[c].wave, 0 };
            RmState s; memset(&s, 0, sizeof s);
            run(&s, &v, x, y, 64 * B);
            double e_old = 0, e_new = 0, e_d = 0;
            for (int i = 22050; i < 64 * B; ++i) { double o = a[i] / 2147483648.0, n_ = y[i];
                e_old += o * o; e_new += n_ * n_; e_d += (o - n_) * (o - n_); }
            double lv = 10 * log10(e_new / e_old), dd = 10 * log10(e_d / e_old);
            if (st[c].drive == 0) CHECK(fabs(lv) < 0.1 && dd < -40, "setting %d (DRIVE 0): level %+.3f dB against v0.2, difference %.1f dB below the signal", c + 1, lv, dd);
            else printf("     setting %d (DRIVE %d): changed on purpose by v0.7's take-back: %+.2f dB against v0.2\n", c + 1, st[c].drive, lv);
        }
        free(a);
    }

    printf("10. Stereo OFFSET: the same 1 kHz on both sides, carrier 200 Hz, MIX 100\n");
    {
        float* yr = (float*)calloc(N, sizeof(float));
        for (int i = 0; i < N; i++) x[i] = (float)(0.1 * sin(2 * PI * 1000 * i / FS));
        double want[3] = { 1.0, 0.70711, 0.0 };              // v0.8: OFFSET 0, 50, 100 = 0, 45, 90 degrees
        for (int o = 0; o <= 2; ++o) {
            RmValues v = defaults(); v.freq = freq_for(200, 1); v.offset = 50 * o;
            RmState s; memset(&s, 0, sizeof s);
            run2(&s, &v, x, x, y, yr, N);
            double ll = 0, rr = 0, lr = 0;
            for (int i = 22050; i < N; ++i) { ll += (double)y[i] * y[i]; rr += (double)yr[i] * yr[i]; lr += (double)y[i] * yr[i]; }
            double corr = lr / sqrt(ll * rr);
            CHECK(fabs(corr - want[o]) < 0.06 && fabs(10 * log10(rr / ll)) < 0.1,
                  "offset %d: left/right correlation %+.3f (expected %+.3f), levels equal within %.3f dB", 50 * o, corr, want[o], fabs(10 * log10(rr / ll)));
        }
        // v0.8 (Krikor: the offset silenced mono sounds): the two sides summed to one, as a mono speaker or a mono
        // bounce hears them, lose at most 3 dB at the widest offset; v0.7's half cycle cancelled them
        {
            double sum0 = 0, sum1 = 0;
            for (int o = 0; o <= 1; ++o) {
                RmValues v = defaults(); v.freq = freq_for(200, 1); v.offset = o ? RM_OFFSET_TOP : 0;
                RmState s; memset(&s, 0, sizeof s);
                run2(&s, &v, x, x, y, yr, N);
                double e = 0; for (int i = 22050; i < N; ++i) { double m = 0.5 * ((double)y[i] + yr[i]); e += m * m; }
                (o ? sum1 : sum0) = e;
            }
            double db = 10 * log10(sum1 / sum0);
            CHECK(db > -3.2 && db < -2.8, "mono sum at OFFSET 100 (90 degrees): %+.2f dB against OFFSET 0 (v0.7 at 50 %%: silence)", db);
        }
        // offset moved while playing: the right carrier glides, no step
        RmValues v = defaults(); v.freq = freq_for(200, 1);
        RmState s; memset(&s, 0, sizeof s);
        int l[64], r[64], worst = 0, prev = 0, first = 1;
        for (int b = 0; b < 2000; ++b) {
            v.offset = (b / 100) & 1 ? 100 : 0;              // jumps 0 <-> 100 every 100 blocks
            for (int k = 0; k < 64; ++k) l[k] = r[k] = 0;
            int one = s.offset == 0 && v.offset == 0;        // the block reads one carrier for both sides
            rm_block(&s, l, r, 64, &v, 0);
            for (int k = 0; k < 64; ++k) {                   // the right carrier as the channel pass saw it
                int use = one ? s.tu[0][k] : s.tu[1][k];        // v0.12: RM_AUDIO_LEAK - carrier (the steps are the same)
                if (!first) { int d = use - prev; d = d < 0 ? -d : d; if (d > worst) worst = d; } prev = use; first = 0; }
        }
        // the carrier itself moves up to 2*pi*200/44100 * 32768 * 1.4 = ~1300 a frame at 200 Hz
        CHECK(worst < 4000, "offset jumping 0 <-> 100: largest step of the right carrier %d (a 1/64 ramp; full swing is 65534)", worst);
        free(yr);
    }

    printf("11. Output soft clipper: monotonic, slope 1 at the knee, never full scale\n");
    {
        int mono = 1, most = 0, prev = rm_soft_clip(-400000);
        for (int yv = -400000; yv <= 400000; ++yv) { int c = rm_soft_clip(yv); if (c < prev) mono = 0; prev = c; int a = c < 0 ? -c : c; if (a > most) most = a; }
        int k0 = rm_soft_clip(29491), k1 = rm_soft_clip(29491 + 64);
        CHECK(mono, "monotonic over +/-12 x full scale");
        CHECK(most < 32767, "largest output %d (full scale 32767): no sample is ever cut", most);
        CHECK(abs(k1 - k0 - 64) <= 2, "slope at the knee %.3f", (k1 - k0) / 64.0);
        CHECK(rm_soft_clip(20000) == 20000 && rm_soft_clip(-29491) == -29491, "linear below 0.9 full scale");
        // the worst case through the effect: full-scale square, DRIVE 100, MIX 0 and 50
        int peak = 0;
        for (int m = 0; m <= 100; m += 50) {
            RmValues v = defaults(); v.drive = 100; v.mix = m;
            RmState s; memset(&s, 0, sizeof s);
            for (int i = 0; i < N / 4; ++i) x[i] = (i / 100) & 1 ? 1.0f : -1.0f;
            run(&s, &v, x, y, N / 4);
            for (int i = 0; i < N / 4; ++i) { int q = (int)lrint(fabs(y[i]) * 32768); if (q > peak) peak = q; }
        }
        CHECK(peak < 32767, "full-scale square at DRIVE 100: peak %d of 32767", peak);
    }

    printf("12. External carrier (AUX CARRIER IN): 300 Hz sine at 0.5 full scale against 1 kHz at -20 dBFS\n");
    {
        float* ext = (float*)calloc(2 * N, sizeof(float));
        for (int i = 0; i < N; i++) { x[i] = (float)(0.1 * sin(2 * PI * 1000 * i / FS)); ext[2 * i] = ext[2 * i + 1] = (float)(0.5 * sin(2 * PI * 300 * i / FS)); }
        RmValues v = defaults();
        RmState s; memset(&s, 0, sizeof s);
        float* yr = (float*)calloc(N, sizeof(float));
        run2(&s, &v, x, x, y, yr, N, ext);
        int o = 22050, n = N - o;
        double lo = level_db(y + o, n, 700), hi = level_db(y + o, n, 1300), a = level_db(y + o, n, 1000), c = level_db(y + o, n, 300);
        printf("      700 Hz %.1f dB, 1300 Hz %.1f dB, 1 kHz bleed %.1f dB, 300 Hz bleed %.1f dB\n", lo, hi, a, c);
        CHECK(fabs(lo - hi) < 0.5 && lo - a > 40 && lo - c > 30, "sum and difference equal; input and carrier well below");
        RmValues vi = defaults(); vi.freq = freq_for(300, 1);
        RmState si; memset(&si, 0, sizeof si);
        float* yi = (float*)calloc(N, sizeof(float));
        run(&si, &vi, x, yi, N);
        // band energies (the internal carrier drifts, as the circuit's does, which spreads its sideband over a few bins)
        double fc = rm_carrier_tenths(&vi) / 10.0, be = 0, bi = 0;
        for (double g = -12; g <= 12; g += 0.25) { be += pow(10, level_db(y + o, n, 700 + g) / 10); bi += pow(10, level_db(yi + o, n, 1000 - fc + g) / 10); }
        lo = 10 * log10(be); double li = 10 * log10(bi);
        // same peak at the pair's input, but a sine has more fundamental than a triangle: the expected difference is
        // the ratio of the fundamentals of tanh(1.4 sin) and tanh(1.4 triangle)
        double fs_ = 0, ft = 0;
        for (int i = 0; i < 100000; ++i) { double th = 2 * PI * i / 100000, tr = 1 - 4 * fabs(i / 100000.0 - 0.5);
            fs_ += tanh(1.4 * sin(th)) * sin(th); ft += tanh(1.4 * tr) * cos(th); }
        double expect = 20 * log10(fabs(fs_) / fabs(ft));
        CHECK(fabs(lo - li - expect) < 0.3, "level against the internal carrier at the same frequency: %+.2f dB (expected %+.2f dB from the waveforms)", lo - li, expect);
        // a stereo external carrier: left and right carriers differ, so do the outputs
        for (int i = 0; i < N; i++) ext[2 * i + 1] = (float)(0.5 * sin(2 * PI * 450 * i / FS));
        memset(&s, 0, sizeof s);
        run2(&s, &v, x, x, y, yr, N, ext);
        CHECK(level_db(yr + o, n, 550) - level_db(yr + o, n, 700) > 30 && level_db(y + o, n, 700) - level_db(y + o, n, 550) > 30,
              "a stereo external carrier modulates each side with its own side");
        free(ext); free(yr); free(yi);
    }

    printf("13. The mono shortcut: the same audio on both sides\n");
    {
        float* yr = (float*)calloc(N, sizeof(float));
        float* xr = (float*)calloc(N, sizeof(float));
        RmValues v = defaults(); v.freq = freq_for(500, 1); v.amount = 40;
        // 1 s stereo (right a different note), then 3 s the same on both
        for (int i = 0; i < N; i++) { x[i] = (float)(0.2 * sin(2 * PI * 330 * i / FS)); xr[i] = i < 44100 ? (float)(0.2 * sin(2 * PI * 415 * i / FS)) : x[i]; }
        RmState s; memset(&s, 0, sizeof s);
        run2(&s, &v, x, xr, y, yr, N);
        int snap = 44100 + 64 * RM_SNAP_BLOCKS;
        double before = 0, step = 0;
        for (int i = snap - 64; i < snap; ++i) { double d = fabs(y[i] - yr[i]); if (d > before) before = d; }
        step = fabs((yr[snap] - yr[snap - 1]) - (y[snap] - y[snap - 1]));
        int equal = 1; for (int i = snap; i < N; ++i) if (y[i] != yr[i]) equal = 0;
        CHECK(equal, "after %d blocks of the same audio, left and right are equal sample for sample", (int)RM_SNAP_BLOCKS);
        CHECK(before < 3.1e-5 && step < 3.1e-5, "when the right takes over the left's state: the sides differed by %.1e, the right's step changed by %.1e (1 LSB of 16 bits = 3.1e-5)", before, step);
        free(yr); free(xr);
    }

    printf("14. Extremes in stereo: different full-scale noise on each side, offset and external carrier, no overflow\n");
    {
        int bad = 0; unsigned r = 5;
        float* yr = (float*)calloc(N, sizeof(float)); float* xr = (float*)calloc(N, sizeof(float)); float* ext = (float*)calloc(2 * N, sizeof(float));
        for (int c = 0; c < 64; ++c) {
            RmValues v = { (c & 1) ? 1000 : 0, (c & 2) ? 100 : 0, 500, (c & 4) ? 100 : 0, (c & 8) ? 100 : 0, 1, (c & 16) ? 1 : 0, (c & 32) ? 50 : 13 };
            for (int i = 0; i < 8820; ++i) { r = r * 1103515245 + 12345; x[i] = (float)((r >> 8) / 8388608.0 - 1.0);
                r = r * 1103515245 + 12345; xr[i] = (float)((r >> 8) / 8388608.0 - 1.0);
                ext[2 * i] = (i / 37) & 1 ? 1.0f : -1.0f; ext[2 * i + 1] = -ext[2 * i]; }
            for (int e = 0; e < 2; ++e) {
                RmState s; memset(&s, 0, sizeof s);
                run2(&s, &v, x, xr, y, yr, 8820, e ? ext : 0);
                for (int i = 0; i < 8820; ++i) if (!(fabsf(y[i]) < 1.0f) || !(fabsf(yr[i]) < 1.0f)) ++bad;
            }
        }
        CHECK(bad == 0, "128 runs, %d samples at or past full scale", bad);
        free(yr); free(xr); free(ext);
    }

    printf("15. Cost on this computer (not the OP-1), 60 s of audio, against v0.2 (mono)\n");
    {
        const int B = (int)(15 * FS / 64);
        int* a = (int*)calloc(64 * B, sizeof(int)); int* b = (int*)calloc(64 * B, sizeof(int));
        for (int i = 0; i < 64 * B; ++i) { a[i] = q31(0.3 * sin(i * 0.05)); b[i] = q31(0.3 * sin(i * 0.031)); }
        double t[4];
        for (int run_ = 0; run_ < 4; ++run_) {
            int* L = (int*)malloc(64 * B * sizeof(int)); int* R = (int*)malloc(64 * B * sizeof(int));
            memcpy(L, a, 64 * B * sizeof(int)); memcpy(R, run_ == 2 || run_ == 3 ? b : a, 64 * B * sizeof(int));
            RmValues v = defaults(); v.amount = 50; v.drive = 40; v.offset = run_ == 3 ? 25 : 0;
            RmState s; memset(&s, 0, sizeof s);
            clock_t t0 = clock();
            for (int rep = 0; rep < 4; ++rep) {
                if (run_ == 0) { v02_fresh(); v02_run(L, B, 500, 100, 500, 50, 40, 1, 0); }
                else for (int k = 0; k < B; ++k) rm_block(&s, L + 64 * k, R + 64 * k, 64, &v, 0);
            }
            t[run_] = (double)(clock() - t0) / CLOCKS_PER_SEC / (4.0 * 64 * B) * 1e9;
            free(L); free(R);
        }
        printf("      v0.2 mono %.1f ns a frame; v0.3: same audio both sides %.1f (x%.2f), stereo %.1f (x%.2f), stereo + offset %.1f (x%.2f)\n",
               t[0], t[1], t[1] / t[0], t[2], t[2] / t[0], t[3], t[3] / t[0]);
        free(a); free(b);
    }

    printf("\n%s (%d failure%s)\n", fails ? "SOME CHECKS FAILED" : "ALL CHECKS PASSED", fails, fails == 1 ? "" : "s");
    return fails != 0;
}
