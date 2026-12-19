// korggu_page.h: Korggu's page, a green Vectrex screen, and what it shows of the ear's answers. Display thread
// only. Drawn with the base's op1f_paint_line and op1f_paint_box alone (level 4), every frame; a computer's preview
// (render_preview.cpp) runs the same code over the base's own line routine.
//
// The beam: every stroke goes into a list (kg_seg), then the list is drawn in passes, the wide dark glow first, the
// bright core last, so the cores lie on top of every glow as a vector screen's phosphor does.
// What is on the screen (480 x 224, the base's title covered):
//   top        REF (A4, blue knob) at the left, KORGGU in the middle, GATE (grey) at the right
//   the arc    -50 .. +50 cents, a tick every 10, the needle on the smoothed deviation
//   the note   big, in the middle, with its sharp and its octave; C D E or DO RE MI (shift + ochre). With no note,
//              a turning wireframe (the Vectrex's attract mode). The two triangles beside it: the left one lights
//              when the note is flat (tune up), the right one when sharp; both when in tune
//   left       the frequency in Hz; under it the source: SOUND, MIC, LINE or NO INPUT (grey click)
//   right      the deviation in cents, to a tenth; under it MUTE or THRU (red click)
//   bottom     the strobe: its bars run right when sharp, left when flat, and stand still in tune; TRSP (ochre)
//              at the left, SPEED (red) at the right
//   in tune    within 1 cent for a third of a second: the needle and the note brighten and a burst of rays leaves the
//              note (Mine Storm's explosion)
//   colours    (Krikor) the note, the needle and the middle mark green when far off, drawn toward white within 20
//              cents, red once in tune; the arrows red while lit, white in tune
#pragma once
#include "korggu_pitch.h"
#include "korggu_tables.h"
#include "korggu_font.h"

// ---------------------------------------------------------------- what the page knows

enum { KG_SOURCE_SOUND = 0, KG_SOURCE_INPUT = 1 };
enum { KG_HEARD_SOUND = 0, KG_HEARD_MIC = 1, KG_HEARD_LINE = 2, KG_HEARD_NO_INPUT = 3 };
enum { KG_IN_TUNE = 100,      // hundredths of a cent: within 1 cent
       KG_LOCK_FRAMES = 20,   // a third of a second in tune before the burst
       KG_HOLD_FRAMES = 70,   // the last note stays, dimmed, this long after the sound stops
       KG_BURST_FRAMES = 24 };

struct KgValues {             // what the knobs and the more values say, as the frame read them
    int ref10, transpose, gate, speed;
    int notation, source, mute;
    int heard;                // KG_HEARD_*
    int on;                   // the effect switched on
    int waiting;              // switched on, the ear has not enough sound yet
};

struct KgView {
    int note;                 // the note heard (MIDI number, concert pitch), -1 none
    int dev;                  // its deviation, smoothed, hundredths of a cent
    int raw[3], nraw, rat;    // the last answers for that note (median of 3), how many, where the next goes
    int cand, cand_n;         // another note heard: how many answers in a row
    int hold;                 // frames since the last answer with a note
    int needle;               // where the needle is drawn, hundredths of a cent (eased each frame)
    int strobe;               // the strobe's phase, 256ths of a pixel
    int lock, burst;          // frames in tune; frames since the burst began (-1: none)
    int spin;                 // the wireframe's angle, 1024ths of a turn
    kg_u32 hz10;              // the frequency, tenths of a hertz
    int peak;                 // the snapshot's peak, for nothing but the log
    kg_u32 tick, rng;
};

static void kg_view_reset(KgView* v) {
    v->note = -1; v->dev = 0; v->nraw = 0; v->rat = 0; v->cand = -1; v->cand_n = 0; v->hold = 1000;
    v->needle = 0; v->strobe = 0; v->lock = 0; v->burst = -1; v->hz10 = 0; v->peak = 0;
}

static int kg_clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static int kg_median3(int a, int b, int c) {
    if (a > b) { int t = a; a = b; b = t; }
    if (b > c) b = c;
    return a > b ? a : b;
}

// One answer of the ear. `speed` 0 .. 100: how fast the reading follows (the smoothing of the answers).
static void kg_view_heard(KgView* v, const KgHeard* h, int speed) {
    v->peak = h->peak;
    if (!h->voiced) return;
    // the nearest note and the deviation from it, with no division
    int note = 69, d = h->cents;
    while (d >= 5000) { d -= 10000; ++note; }
    while (d < -5000) { d += 10000; --note; }
    if (note < 0 || note > 127) return;
    if (note != v->note) {
        if (note == v->cand) ++v->cand_n; else { v->cand = note; v->cand_n = 1; }
        if (v->note >= 0 && v->cand_n < 2 && v->hold < 8) return;   // one stray answer does not move the note
        v->note = note; v->nraw = 0; v->rat = 0; v->dev = d; v->lock = 0; v->cand = -1; v->cand_n = 0;
    }
    v->hold = 0;
    v->raw[v->rat] = d;
    if (++v->rat == 3) v->rat = 0;
    if (v->nraw < 3) ++v->nraw;
    int target = v->nraw >= 3 ? kg_median3(v->raw[0], v->raw[1], v->raw[2]) : d;
    int alpha = 24 + 2 * kg_clamp(speed, 0, 100);                    // 24 .. 224 of 256
    v->dev += ((target - v->dev) * alpha) >> 8;
    // the frequency in tenths of a hertz: 441,000 x 2^12 / the period in 4096ths of a frame (lag / k)
    kg_u32 p16 = kg_udiv(h->lag_q8 << 8, h->k);
    kg_u32 p12 = p16 >> 4;
    if (p12) v->hz10 = kg_udiv((441000u << 12) + (p12 >> 1), p12);   // rounded
}

// Once a frame: the needle, the strobe, the lock, the burst, the hold.
static void kg_view_frame(KgView* v, const KgValues* k) {
    ++v->tick;
    if (v->hold < 1000) ++v->hold;
    int live = k->on && v->note >= 0 && v->hold <= 12;
    if (v->note >= 0 && v->hold > KG_HOLD_FRAMES) v->note = -1;
    int target = live ? kg_clamp(v->dev, -5000, 5000) : 0;
    v->needle += (target - v->needle) >> 2;
    if (live) {
        int run = kg_clamp((v->dev * 41) >> 6, -2048, 2048);         // a cent: 0.16 px a frame; at most 8 px
        v->strobe += run;
    }
    if (live && v->dev <= KG_IN_TUNE && v->dev >= -KG_IN_TUNE) {
        if (++v->lock == KG_LOCK_FRAMES) v->burst = 0;
    } else if (!live || v->dev > 2 * KG_IN_TUNE || v->dev < -2 * KG_IN_TUNE) {
        v->lock = 0;
    }
    if (v->burst >= 0 && ++v->burst > KG_BURST_FRAMES) v->burst = -1;
    v->spin += live ? 0 : 7;
}

// ---------------------------------------------------------------- the beam

enum { KG_SEGS = 720 };
struct KgSeg { short x0, y0, x1, y1; unsigned char bright, weight, tint, red; };
static KgSeg kg_list[KG_SEGS];
static int kg_n;

// a stroke at brightness 0 .. 255; weight 0 thin (small letters), 1 normal, 2 heavy (the note, the needle)
// The ink the next strokes take (v0.1, Krikor): green, drawn toward white by kg_tint (0 .. 256), or red
static int kg_tint, kg_red;
static void kg_ink(int tint, int red) { kg_tint = tint < 0 ? 0 : tint > 256 ? 256 : tint; kg_red = red; }

static void kg_seg(int x0, int y0, int x1, int y1, int bright, int weight) {
    if (kg_n >= KG_SEGS || bright <= 0) return;
    KgSeg* s = &kg_list[kg_n++];
    s->x0 = (short)x0; s->y0 = (short)y0; s->x1 = (short)x1; s->y1 = (short)y1;
    s->bright = (unsigned char)(bright > 255 ? 255 : bright);
    s->weight = (unsigned char)weight;
    s->tint = (unsigned char)(kg_tint > 255 ? 255 : kg_tint);
    s->red = (unsigned char)kg_red;
}

static unsigned kg_green(int r, int g, int b, int bright) {
    return OP1F_COLOUR((r * bright) >> 8, (g * bright) >> 8, (b * bright) >> 8);
}

// A stroke with a square pen of `width` (the base's op1f_paint_line: the pen's top-left (width - 1) / 2 above and left
// of each point). A level or upright stroke is the same pixels as one box, which costs the base one call in place
// of one a pixel: those go as op1f_paint_box (most of the letters, the strobe's frame, the brackets).
static void kg_pen(void* canvas, const KgSeg* s, int width, unsigned colour) {
    int back = (width - 1) >> 1;
    if (s->y0 == s->y1 || s->x0 == s->x1) {
        int x = s->x0 < s->x1 ? s->x0 : s->x1, y = s->y0 < s->y1 ? s->y0 : s->y1;
        int w = (s->x0 < s->x1 ? s->x1 - s->x0 : s->x0 - s->x1) + width;
        int h = (s->y0 < s->y1 ? s->y1 - s->y0 : s->y0 - s->y1) + width;
        op1f_paint_box(canvas, x - back, y - back, w, h, colour);
    } else {
        op1f_paint_line(canvas, s->x0, s->y0, s->x1, s->y1, width, colour);
    }
}

// A stroke's colour in pass 0 (the heavy strokes' wide glow), 1 (the glow; `thin` for the small letters') or 2 (the
// core): Vectrex green, drawn toward white by the stroke's tint, or red.
static unsigned kg_beam(const KgSeg* s, int pass, int thin) {
    static const unsigned char GREEN[4][3] = { {0, 72, 24}, {24, 150, 56}, {200, 255, 200}, {0, 96, 34} };
    static const unsigned char WHITE[4][3] = { {56, 56, 56}, {150, 150, 150}, {255, 255, 255}, {90, 90, 90} };
    static const unsigned char RED[4][3] = { {80, 0, 0}, {190, 28, 18}, {255, 170, 150}, {110, 10, 6} };
    int i = pass == 1 && thin ? 3 : pass;
    if (s->red) return kg_green(RED[i][0], RED[i][1], RED[i][2], s->bright);
    int t = s->tint;
    int r = GREEN[i][0] + (((WHITE[i][0] - GREEN[i][0]) * t) >> 8);
    int g = GREEN[i][1] + (((WHITE[i][1] - GREEN[i][1]) * t) >> 8);
    int b = GREEN[i][2] + (((WHITE[i][2] - GREEN[i][2]) * t) >> 8);
    return kg_green(r, g, b, s->bright);
}

static void kg_flush(void* canvas) {
    for (int i = 0; i < kg_n; ++i)                                    // the wide glow of the heavy strokes
        if (kg_list[i].weight == 2) kg_pen(canvas, &kg_list[i], 5, kg_beam(&kg_list[i], 0, 0));
    for (int i = 0; i < kg_n; ++i)                                    // the glow
        kg_pen(canvas, &kg_list[i], 3, kg_beam(&kg_list[i], 1, kg_list[i].weight == 0));
    for (int i = 0; i < kg_n; ++i)                                    // the core
        kg_pen(canvas, &kg_list[i], 1, kg_beam(&kg_list[i], 2, 0));
    kg_n = 0;
}

// ---------------------------------------------------------------- letters

// a text's width in pixels at `px16` sixteenths of a pixel a half unit (a letter is 8 half units, 12 with its gap)
static int kg_text_w(const char* t, int px16) {
    int n = 0;
    while (t[n]) ++n;
    return n ? ((n * 12 - 4) * px16) >> 4 : 0;
}

static void kg_text(int x, int y, const char* t, int px16, int bright, int weight) {
    for (int i = 0; t[i]; ++i) {
        int c = (unsigned char)t[i];
        if (c < 32 || c > 127) continue;
        int first = KG_GLYPH[c - 32][0], count = KG_GLYPH[c - 32][1];
        int ox = x + ((i * 12 * px16) >> 4);
        for (int k = first; k < first + count; ++k) {
            const KgStroke* s = &KG_STROKES[k];
            kg_seg(ox + ((s->x0 * px16) >> 4), y + ((s->y0 * px16) >> 4), ox + ((s->x1 * px16) >> 4), y + ((s->y1 * px16) >> 4),
                   bright, weight);
        }
    }
}

static void kg_text_c(int mid, int y, const char* t, int px16, int bright, int weight) {
    kg_text(mid - (kg_text_w(t, px16) >> 1), y, t, px16, bright, weight);
}

static void kg_text_r(int right, int y, const char* t, int px16, int bright, int weight) {
    kg_text(right - kg_text_w(t, px16), y, t, px16, bright, weight);
}

// a whole number 0 .. 99999 as text, with no division; `point` puts a point before the last digit
static int kg_number(char* out, int n, int sign, int point) {
    int at = 0;
    if (sign) out[at++] = n < 0 ? '-' : '+';
    if (n < 0) n = -n;
    static const int TEN[5] = { 10000, 1000, 100, 10, 1 };
    int started = 0;
    for (int i = 0; i < 5; ++i) {
        int d = 0;
        while (n >= TEN[i]) { n -= TEN[i]; ++d; }
        if (point && i == 3 && !started) started = 1;                 // "0.3", not ".3"
        if (d || started || i == 4) { out[at++] = (char)('0' + d); started = 1; }
        if (point && i == 3) out[at++] = '.';
    }
    out[at] = 0;
    return at;
}

static void kg_join(char* out, const char* a, const char* b) {
    int at = 0;
    for (int i = 0; a[i]; ++i) out[at++] = a[i];
    for (int i = 0; b[i]; ++i) out[at++] = b[i];
    out[at] = 0;
}

static const char* const KG_LETTER[12] = { "C", "C", "D", "D", "E", "F", "F", "G", "G", "A", "A", "B" };
static const char* const KG_SOLFEGE[12] = { "DO", "DO", "Re", "Re", "MI", "FA", "FA", "SOL", "SOL", "LA", "LA", "SI" };
static const unsigned char KG_SHARP[12] = { 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0 };

// ---------------------------------------------------------------- the page's parts

enum { PIVOT_X = 240, PIVOT_Y = 318, ARC_R = 262, NEEDLE_IN = 180, NOTE_Y = 141, NOTE_MID = 240, TRI_Y = 155,
       STROBE_X0 = 150, STROBE_X1 = 330, STROBE_Y0 = 197, STROBE_Y1 = 209 };

// sin and cos (Q14) of the needle's angle for hundredths of a cent, -5000 .. 5000
static void kg_angle(int c, int* sn, int* cs) {
    c = kg_clamp(c, -5000, 5000) + 5000;                             // 0 .. 10000
    int i = (c * 655) >> 16;                                         // / 100
    if (i > 99) i = 99;
    int f = c - i * 100;                                             // 0 .. 100
    int s0 = KG_NEEDLE[i][0], s1 = KG_NEEDLE[i + 1][0], c0 = KG_NEEDLE[i][1], c1 = KG_NEEDLE[i + 1][1];
    *sn = s0 + (((s1 - s0) * f * 655) >> 16);
    *cs = c0 + (((c1 - c0) * f * 655) >> 16);
}

static void kg_ray(int c, int r0, int r1, int bright, int weight) {
    int sn, cs;
    kg_angle(c, &sn, &cs);
    kg_seg(PIVOT_X + ((sn * r0) >> 14), PIVOT_Y - ((cs * r0) >> 14), PIVOT_X + ((sn * r1) >> 14), PIVOT_Y - ((cs * r1) >> 14), bright, weight);
}

static void kg_arc(const KgView* v, int live, int tint, int red) {
    int b = live ? 150 : 90;
    int px = 0, py = 0;
    for (int c = -5000; c <= 5000; c += 500) {                       // the arc in 20 strokes
        int sn, cs;
        kg_angle(c, &sn, &cs);
        int x = PIVOT_X + ((sn * ARC_R) >> 14), y = PIVOT_Y - ((cs * ARC_R) >> 14);
        if (c > -5000) kg_seg(px, py, x, y, b, 0);
        px = x; py = y;
    }
    for (int c = -5000; c <= 5000; c += 1000) {
        int major = c == 0 || c == 5000 || c == -5000;
        if (c == 0) kg_ink(tint, red);                              // the middle mark: the tune's colour
        kg_ray(c, ARC_R, ARC_R + (major ? 18 : 9), major ? b + 60 : b, major);
        if (c == 0) kg_ink(0, 0);
    }
    kg_text(10, 100, "-50", 15, b, 0);
    kg_text_r(470, 100, "+50", 15, b, 0);
}

static void kg_needle(const KgView* v, int live, int tuned) {
    int b = !live ? 70 : tuned ? 255 : 210;
    kg_ray(v->needle, NEEDLE_IN, ARC_R - 4, b, 2);
}

static void kg_triangle(int x_base, int dir, int bright) {
    int tip = x_base + dir * 16;
    kg_seg(x_base, TRI_Y, x_base, TRI_Y + 24, bright, 1);
    kg_seg(x_base, TRI_Y, tip, TRI_Y + 12, bright, 1);
    kg_seg(x_base, TRI_Y + 24, tip, TRI_Y + 12, bright, 1);
}

// The Vectrex's attract mode: an octahedron turning in two planes, nearer edges brighter.
static void kg_wireframe(const KgView* v, int bright) {
    static const signed char P[6][3] = { {1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1} };
    static const unsigned char E[12][2] = { {0,2},{0,3},{0,4},{0,5},{1,2},{1,3},{1,4},{1,5},{2,4},{2,5},{3,4},{3,5} };
    int a = (v->spin >> 4) & 63, b = ((v->spin * 3) >> 6) & 63;
    int sa = KG_TURN[a][0], ca = KG_TURN[a][1], sb = KG_TURN[b][0], cb = KG_TURN[b][1];
    int X[6], Y[6], Z[6];
    for (int i = 0; i < 6; ++i) {
        int x = P[i][0] * 16384, y = P[i][1] * 16384, z = P[i][2] * 16384;
        int x1 = (x * ca - z * sa) >> 14, z1 = (x * sa + z * ca) >> 14;      // about y
        int y1 = (y * cb - z1 * sb) >> 14, z2 = (y * sb + z1 * cb) >> 14;    // about x
        X[i] = NOTE_MID + ((x1 * 28) >> 14);
        Y[i] = NOTE_Y + 24 + ((y1 * 28) >> 14);
        Z[i] = z2;
    }
    for (int e = 0; e < 12; ++e) {
        int p = E[e][0], q = E[e][1];
        int depth = (Z[p] + Z[q]) >> 8;                              // -128 .. 128
        kg_seg(X[p], Y[p], X[q], Y[q], (bright * (192 + (depth >> 1))) >> 8, 1);
    }
}

static void kg_note(const KgView* v, const KgValues* k, int live, int tuned) {
    int n = v->note + k->transpose;
    if (n < 0) n = 0;
    int pc = n, oct = -1;
    while (pc >= 12) { pc -= 12; ++oct; }
    const char* name = k->notation ? KG_SOLFEGE[pc] : KG_LETTER[pc];
    int px16 = 64;                                                   // 6 units tall: 48 px
    while (kg_text_w(name, px16) > 120 && px16 > 40) px16 -= 4;      // SOL fits between the triangles
    int bright = !live ? 110 : tuned ? 255 : 220;
    int w = kg_text_w(name, px16), x = NOTE_MID - (w >> 1) - 10;
    kg_text(x, NOTE_Y, name, px16, bright, 2);
    if (KG_SHARP[pc]) kg_text(x + w + 6, NOTE_Y, "#", 24, bright, 1);
    char o[4];
    if (oct < 0) { o[0] = '-'; o[1] = '1'; o[2] = 0; } else { o[0] = (char)('0' + oct); o[1] = 0; }
    kg_text(x + w + 6, NOTE_Y + 31, o, 20, bright - 30, 1);
    if (tuned) {                                                     // the in-tune frame: brackets round the note
        int l = x - 10, r = x + w + 26, t = NOTE_Y - 7, bt = NOTE_Y + 54;
        kg_seg(l, t, l + 8, t, 200, 1); kg_seg(l, t, l, t + 8, 200, 1);
        kg_seg(r, t, r - 8, t, 200, 1); kg_seg(r, t, r, t + 8, 200, 1);
        kg_seg(l, bt, l + 8, bt, 200, 1); kg_seg(l, bt, l, bt - 8, 200, 1);
        kg_seg(r, bt, r - 8, bt, 200, 1); kg_seg(r, bt, r, bt - 8, 200, 1);
    }
}

static void kg_burst(const KgView* v) {
    if (v->burst < 0) return;
    int t = v->burst, b = 255 - t * 10, r0 = 34 + t * 4, r1 = r0 + 8 + (t >> 1);
    int cx = NOTE_MID, cy = NOTE_Y + 24;
    for (int i = 0; i < 16; ++i) {
        int c = KG_BURST[i][0], s = KG_BURST[i][1];
        kg_seg(cx + ((c * r0) >> 14), cy + ((s * r0) >> 15), cx + ((c * r1) >> 14), cy + ((s * r1) >> 15), b, 1);
    }
}

static void kg_strobe(const KgView* v, int live, int tuned) {
    int b = live ? (tuned ? 255 : 200) : 60;
    kg_seg(STROBE_X0, STROBE_Y0 - 2, STROBE_X1, STROBE_Y0 - 2, 90, 0);
    kg_seg(STROBE_X0, STROBE_Y1 + 2, STROBE_X1, STROBE_Y1 + 2, 90, 0);
    int phase = (v->strobe >> 8) & 15;                               // bars every 16 px
    for (int x = STROBE_X0 - 16 + phase; x < STROBE_X1; x += 16) {
        int x0 = x, x1 = x + 6;
        if (x0 < STROBE_X0 || x1 > STROBE_X1) continue;
        kg_seg(x0, STROBE_Y1, x1, STROBE_Y0, b, 1);
    }
}

// ---------------------------------------------------------------- the whole page

static const unsigned KG_KNOB[4] = { OP1F_COLOUR(0x3c, 0x60, 0x87), OP1F_COLOUR(0x8a, 0x65, 0x3c),
                                     OP1F_COLOUR(0xa2, 0xa4, 0xa6), OP1F_COLOUR(0xe5, 0x28, 0x17) };

static void kg_paint(void* canvas, KgView* v, const KgValues* k) {
    op1f_paint_box(canvas, 0, 0, 480, 36, OP1F_COLOUR(0, 0, 0));     // the base's title, covered
    char t[16], n[12];
    int hud = 170;
    // the corners: REF, GATE, TRSP, SPEED
    kg_number(n, k->ref10, 0, 1);
    kg_join(t, "A4 ", n);
    kg_text(24, 7, t, 20, hud, 0);
    kg_number(n, k->gate, 0, 0);
    kg_join(t, "GATE ", n);
    kg_text_r(456, 7, t, 20, hud, 0);
    kg_number(n, k->transpose, k->transpose != 0, 0);
    kg_join(t, "TRSP ", n);
    kg_text(24, 207, t, 18, hud, 0);
    kg_number(n, k->speed, 0, 0);
    kg_join(t, "SPEED ", n);
    kg_text_r(456, 207, t, 18, hud, 0);
    kg_text_c(240, 7, "KORGGU", 20, 220, 0);

    if (!k->on) {
        kg_text_c(240, 120, "OFF", 60, 120, 2);
        kg_flush(canvas);
    } else {
        int live = v->note >= 0 && v->hold <= 12;
        int tuned = live && v->lock >= KG_LOCK_FRAMES;
        int flat = live && v->dev < -KG_IN_TUNE, sharp = live && v->dev > KG_IN_TUNE;
        // v0.1 (Krikor): the note, the needle and the middle mark in green far off, drawn toward white as the note
        // comes within 20 cents, red once in tune (the lock: within 1 cent for a third of a second)
        int a = v->dev < 0 ? -v->dev : v->dev;
        int tint = live && a < 2000 ? ((2000 - a) * 131) >> 10 : 0;   // 0 at 20 cents .. 255 at 0
        kg_arc(v, live, tint, tuned);
        kg_ink(tint, tuned);
        kg_needle(v, live, tuned);
        if (v->note >= 0) kg_note(v, k, live, tuned);
        kg_ink(0, 0);
        if (v->note < 0 && k->heard == KG_HEARD_NO_INPUT) kg_text_c(240, NOTE_Y + 16, "NO INPUT", 22, 200, 1);
        else if (v->note < 0) kg_wireframe(v, k->waiting ? 90 : 170);
        if (k->heard != KG_HEARD_NO_INPUT || v->note >= 0) {
            // the arrows (v0.1, Krikor): red while lit, white in tune, dim green otherwise
            kg_ink(tuned ? 256 : 0, !tuned && flat);
            kg_triangle(150, 1, tuned ? 255 : flat ? 230 : 45);
            kg_ink(tuned ? 256 : 0, !tuned && sharp);
            kg_triangle(330, -1, tuned ? 255 : sharp ? 230 : 45);
            kg_ink(0, 0);
        }
        kg_burst(v);
        kg_strobe(v, live, tuned);
        // left: the frequency and the source; right: the deviation and MUTE / THRU
        if (v->note >= 0 && v->hz10) {
            kg_number(n, (int)(v->hz10 > 99999u ? 99999u : v->hz10), 0, 1);
            kg_text(16, 138, n, 22, live ? 210 : 110, 0);
            kg_text(16, 160, "HZ", 14, 140, 0);
            int a = v->dev < 0 ? -v->dev : v->dev, tenths = ((a + 5) * 6554) >> 16;   // / 10, rounded
            kg_number(n, v->dev < 0 ? -tenths : tenths, 1, 1);              // tenths of a cent
            kg_text_r(464, 138, n, 22, live ? 210 : 110, 0);
            kg_text_r(464, 160, "CENT", 14, 140, 0);
        }
        static const char* const SRC[4] = { "SOUND", "MIC", "LINE", "INPUT" };
        kg_text(16, 180, SRC[k->heard & 3], 16, 170, 0);
        kg_text_r(464, 180, k->mute ? "MUTE" : "THRU", 16, k->mute ? 220 : 150, 0);
        kg_flush(canvas);
    }
    // the knobs' colours beside their values (the only colour on the screen, as a Vectrex overlay's)
    op1f_paint_box(canvas, 12, 10, 6, 6, KG_KNOB[0]);
    op1f_paint_box(canvas, 462, 10, 6, 6, KG_KNOB[2]);
    op1f_paint_box(canvas, 12, 210, 6, 6, KG_KNOB[1]);
    op1f_paint_box(canvas, 462, 210, 6, 6, KG_KNOB[3]);
}
