// cal_drive.cpp: v0.7's DRIVE take-back table (RM_COMP), measured on the model itself. Krikor: DRIVE gets a gain
// compensation before the output clipper, and may get up to 6 dB louder; set for a typical level. Taking back the drive's whole gain would
// keep only small signals at +6 dB; a typical one, which the drive stage's rails squash, would get quieter (a -10
// dBFS sine about 3 dB quieter at DRIVE 100, a -3 dBFS one 10 dB). So the take-back is set where it matters: for each
// DRIVE, the one that makes a 220 Hz sine at -12 dBFS (the dry path, MIX 0) come out 6 dB x DRIVE / 100 louder than at
// DRIVE 0, and at least the drive's whole gain back. Quieter signals then get louder than +6 dB at high DRIVE.
//   g++ -O2 -std=gnu++11 cal_drive.cpp -o cal_drive && ./cal_drive     -> prints the table for gen_tables.py (it reads
//   RM_DRIVE from ringmod_tables.h; its own RM_COMP there is replaced while it measures)
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "ringmod_tables.h"
static unsigned short cal_comp[101];
#define RM_COMP cal_comp
#include "ringmod_dsp.h"

static double level(int d, int c, double amp) {
    static int buf[64];
    RmState s; memset(&s, 0, sizeof s);
    RmValues v = { 500, 0, 500, 0, d, 1, 0, 0 };
    cal_comp[d] = (unsigned short)c;
    double e = 0; int n = 0;
    for (int b = 0; b < 2400; ++b) {
        for (int k = 0; k < 64; ++k) buf[k] = (int)(amp * 2147483647.0 * sin(2 * M_PI * 220.0 * (b * 64 + k) / 44100.0));
        rm_block(&s, buf, buf, 64, &v, 0);
        if (b >= 400) for (int k = 0; k < 64; ++k) { double y = buf[k] / 2147483648.0; e += y * y; ++n; }
    }
    return 10 * log10(e / n);
}

int main() {
    double ref = level(0, 16384, 0.25);
    printf("comp = [");
    for (int d = 0; d <= 100; ++d) {
        int whole = (int)lround(16384 * pow(10, 6.0 * d / 100 / 20) / (RM_DRIVE[d] / 256.0));   // the drive's whole gain back
        double want = ref + 6.0 * d / 100;
        int lo = whole, hi = 16384;                     // the most taken back is the whole gain: no louder than that
        if (level(d, lo, 0.25) >= want) hi = lo;
        while (hi - lo > 1) { int mid = (lo + hi) >> 1; if (level(d, mid, 0.25) < want) lo = mid; else hi = mid; }
        printf("%d%s", hi, d < 100 ? "," : "]\n");
        fflush(stdout);
    }
}
