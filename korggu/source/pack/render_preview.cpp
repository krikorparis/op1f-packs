// render_preview.cpp: Korggu's page on a computer, drawn by the same code as on the unit (korggu_page.h) over a copy
// of the base's line and box routines (module/build_r6b_paint.cpp: Bresenham, a square pen of `width` whose top-left
// stands (width - 1) / 2 above and left of the point). Writes PPM frames for gen_preview.py.
//   g++ -O2 -o render_preview render_preview.cpp && ./render_preview out_dir
#include <cstdio>
#include <cstring>
#include <cmath>
#define OP1F_COLOUR(r, g, b) ((((unsigned)(r) & 0xf8u) << 8) | (((unsigned)(g) & 0xfcu) << 3) | (((unsigned)(b) & 0xffu) >> 3))
static unsigned short fb[224][480];
static void box(int x, int y, int w, int h, unsigned c) {
    if (w <= 0 || h <= 0) return;
    if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; }
    if (x >= 480 || y >= 224 || w <= 0 || h <= 0) return;
    if (w > 480 - x) w = 480 - x; if (h > 224 - y) h = 224 - y;
    for (int j = y; j < y + h; ++j) for (int i = x; i < x + w; ++i) fb[j][i] = (unsigned short)c;
}
static long lines_drawn, pixels_drawn;
void op1f_paint_box(void*, int x, int y, int w, int h, unsigned c) { box(x, y, w, h, c); }
void op1f_paint_line(void*, int x0, int y0, int x1, int y1, int width, unsigned colour) {
    if (width < 1 || width > 16) return;
    ++lines_drawn;
    int back = (width - 1) >> 1;
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
    int dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
    int error = dx + dy;
    for (;;) {
        box(x0 - back, y0 - back, width, width, colour); pixels_drawn += width * width;
        if (x0 == x1 && y0 == y1) break;
        int twice = error << 1;
        if (twice >= dy) { error += dy; x0 += sx; }
        if (twice <= dx) { error += dx; y0 += sy; }
    }
}
#include "korggu_page.h"

static void save(const char* dir, const char* name) {
    char path[256]; snprintf(path, sizeof path, "%s/%s.ppm", dir, name);
    FILE* f = fopen(path, "wb"); fprintf(f, "P6 480 224 255\n");
    for (int y = 0; y < 224; ++y) for (int x = 0; x < 480; ++x) {
        unsigned c = fb[y][x]; unsigned char p[3] = { (unsigned char)((c >> 11) << 3), (unsigned char)(((c >> 5) & 63) << 2), (unsigned char)((c & 31) << 3) };
        fwrite(p, 1, 3, f);
    }
    fclose(f);
}
// a KgHeard for a frequency against REF
static KgHeard heard_of(double hz, int ref10) {
    KgHeard h; memset(&h, 0, sizeof h);
    double period = 44100.0 / hz; unsigned k = (unsigned)(3400 / period); if (!k) k = 1;
    h.voiced = 1; h.k = k; h.lag_q8 = (unsigned)lround(k * period * 256);
    h.cents = (int)lround(1200 * log2(hz / (ref10 / 10.0)) * 100); h.peak = 12000; h.clarity = 40;
    return h;
}
static KgView V;
static KgValues base_values() { KgValues k; k.ref10 = 4400; k.transpose = 0; k.gate = 40; k.speed = 50; k.notation = 0; k.source = 0; k.mute = 0; k.heard = 0; k.on = 1; k.waiting = 0; return k; }
static void frame(KgValues* k, const char* dir, const char* name) {
    kg_view_frame(&V, k);
    memset(fb, 0, sizeof fb);
    lines_drawn = pixels_drawn = 0;
    kg_paint(fb, &V, k);
    if (name) { save(dir, name); printf("%-14s %4ld lines, %6ld pen pixels\n", name, lines_drawn, pixels_drawn); }
}
// settle the view on a frequency for n frames (an answer every second frame, as on the unit)
static void settle(KgValues* k, double hz, int n, const char* dir, const char* name) {
    for (int i = 0; i < n; ++i) {
        if (i & 1) { KgHeard h = heard_of(hz, k->ref10); kg_view_heard(&V, &h, k->speed); }
        frame(k, dir, i == n - 1 ? name : 0);
    }
}
int main(int argc, char** argv) {
    const char* dir = argc > 1 ? argv[1] : ".";
    KgValues k = base_values();
    kg_view_reset(&V);
    for (int i = 0; i < 40; ++i) frame(&k, dir, i == 39 ? "1_idle" : 0);
    kg_view_reset(&V);
    settle(&k, 82.41 * pow(2, -18.4 / 1200), 30, dir, "2_e2_flat");             // a guitar's low E, 18.4 cents flat
    kg_view_reset(&V);
    settle(&k, 440.0 * pow(2, 0.3 / 1200), 30, dir, 0);                         // A4 within a cent: the lock and burst
    for (int i = 0; i < 6; ++i) { KgHeard h = heard_of(440.0 * pow(2, 0.3 / 1200), 4400); kg_view_heard(&V, &h, 50); frame(&k, dir, i == 5 ? "3_a4_tuned" : 0); }
    kg_view_reset(&V);
    KgValues s = k; s.notation = 1; s.mute = 1; s.transpose = 2; s.ref10 = 4420;
    settle(&s, 442.0 * pow(2, (54 - 69 + 0.126) / 12.0), 30, dir, "4_solfege");   // concert F#3 +12.6 cents at A4 = 442: SOL#3 with TRSP +2
    kg_view_reset(&V);
    KgValues o = k; o.on = 0; frame(&o, dir, "5_off");
    kg_view_reset(&V);
    KgValues ni = k; ni.source = 1; ni.heard = KG_HEARD_NO_INPUT; frame(&ni, dir, "6_no_input");
    // a film: a low E string tuned up from -35 cents to in tune (for a GIF)
    kg_view_reset(&V);
    char name[32]; int fno = 0;
    for (int i = 0; i < 150; ++i) {
        double c = i < 110 ? -35 + 35.0 * i / 110 : 0.4;
        if (i & 1) { KgHeard h = heard_of(82.41 * pow(2, c / 1200), 4400); kg_view_heard(&V, &h, 50); }
        snprintf(name, sizeof name, "film_%03d", fno++);
        kg_view_frame(&V, &k); memset(fb, 0, sizeof fb); kg_paint(fb, &V, &k); save(dir, name);
    }
    return 0;
}
