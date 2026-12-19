// sim_page.cpp: the page's drawing cost in the simulator: korggu_page.h over a copy of the base's line and box
// routines (column by column into a 480 x 224 picture, as module/build_r6b_paint.cpp fills), the busiest state
// (A4 in tune, the burst). The base's own routine also checks the canvas on each call: not counted here.
#define OP1F_COLOUR(r, g, b) ((((unsigned)(r) & 0xf8u) << 8) | (((unsigned)(g) & 0xfcu) << 3) | (((unsigned)(b) & 0xffu) >> 3))
static unsigned short fbuf[480 * 256];
static void fill(int x, int y, int w, int h, unsigned short c) {
    for (int cx = x; cx < x + w; ++cx) { unsigned short* at = fbuf + ((unsigned)(479 - cx) << 8) + (unsigned)y; for (int j = 0; j < h; ++j) at[j] = c; }
}
static void box(int x, int y, int w, int h, unsigned c) {
    if (w <= 0 || h <= 0) return;
    if (x < 0) { w += x; x = 0; if (w <= 0) return; } if (y < 0) { h += y; y = 0; if (h <= 0) return; }
    if (x >= 480 || y >= 224) return;
    if (w > 480 - x) w = 480 - x; if (h > 224 - y) h = 224 - y;
    fill(x, y, w, h, (unsigned short)c);
}
void op1f_paint_box(void*, int x, int y, int w, int h, unsigned c) { box(x, y, w, h, c); }
void op1f_paint_line(void*, int x0, int y0, int x1, int y1, int width, unsigned colour) {
    if (width < 1 || width > 16) return;
    int back = (width - 1) >> 1;
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
    int dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
    int error = dx + dy;
    for (;;) {
        box(x0 - back, y0 - back, width, width, colour);
        if (x0 == x1 && y0 == y1) break;
        int twice = error << 1;
        if (twice >= dy) { error += dy; x0 += sx; }
        if (twice <= dx) { error += dx; y0 += sy; }
    }
}
#include "korggu_page.h"
extern "C" void out_int(int);
extern "C" unsigned cycles_now();
int main() {
    KgView v; kg_view_reset(&v);
    KgValues k; k.ref10 = 4400; k.transpose = 0; k.gate = 40; k.speed = 50; k.notation = 0; k.source = 0; k.mute = 1; k.heard = 0; k.on = 1; k.waiting = 0;
    KgHeard h; h.voiced = 1; h.cents = 30; h.k = 33; h.lag_q8 = 33 * 25656; h.peak = 9000; h.clarity = 30;  // A4 +0.3
    unsigned worst = 0, sum = 0;
    for (int f = 0; f < 60; ++f) {
        if (f & 1) kg_view_heard(&v, &h, 50);
        kg_view_frame(&v, &k);
        unsigned t0 = cycles_now();
        kg_paint(fbuf, &v, &k);
        unsigned t = cycles_now() - t0;
        if (f >= 20) { if (t > worst) worst = t; sum += t >> 4; }
    }
    out_int(worst); out_int(sum / 40 * 16);
    kg_view_reset(&v);
    unsigned t0 = cycles_now(); kg_view_frame(&v, &k); kg_paint(fbuf, &v, &k); out_int(cycles_now() - t0);   // idle
    return 0;
}
