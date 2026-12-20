// test_held.cpp (v0.14; v0.16: the freespace page): the held page against a page drawn whole, frame by frame, on a computer, with the base's own
// paint code (build_r6b_paint.cpp) and two pictures as the display has them. Each frame: the picture in hand is the
// one of two frames before (held), or cleared black and drawn whole; after the frame function it must equal, pixel for
// pixel, the same state painted whole on a clean picture. Also counts what a held frame stores and how many calls.
// Build (computer): g++ -std=gnu++11 -O2 -DOP1F_HOST -I<open-field>/module -I. -include glue_prelude.h -c test_held.cpp, and the
// base's paint code with this folder's mock_paint_r1.h: g++ ... -DOP1F_HOST -I. -I<open-field>/module -include glue_prelude.h -c
// <open-field>/module/build_r6b_paint.cpp; link both. 0 pixels may differ.
#include "held_stubs.inc"
unsigned long long g_puts;
static unsigned short pics[2][480 * 256], refc[480 * 256];
static unsigned short* cur;
extern "C" unsigned op1f_cards_calling() { return 1; }
extern "C" void* op1f_cards_canvas() { return cur; }
extern "C" void op1f_paint_take(unsigned, unsigned*, unsigned*);
extern "C" int op1f_page_hold(const Op1fCard*, unsigned) { return 1; }
extern "C" const unsigned op1f_hold_1 = 1;
static unsigned fno, ms_now, whole_left = 3;
static int shift_now;
struct Stat { unsigned long long px; unsigned calls; };
static Stat run_frame(int force_whole = 0) {
    if (pending_ticket && !unit_stalls && --frames_until == 0) {
        buf[pending_slot] = lifted; buf_stereo[pending_slot] = lifted_stereo; buf_dropped[pending_slot] = (unsigned)(lifted.size() / (lifted_stereo + 1));
        buf_done[pending_slot] = (unsigned)pending_ticket; pending_ticket = 0;
    }
    read_budget = 256 << 10;
    if (force_whole) whole_left = 3;
    const unsigned p = fno & 1u, held = whole_left ? 0u : 1u;
    if (whole_left) --whole_left;
    cur = pics[p];
    if (!held) for (int i = 0; i < 480 * 256; ++i) cur[i] = 0;
    Op1fFrameHeld f = {}; f.frame.bytes = (unsigned)sizeof(Op1fFrameHeld); f.frame.page = &op1f_card_illusions; f.frame.canvas = cur; f.frame.shift = (unsigned)shift_now;
    f.frame.frame = fno; f.frame.ms = ms_now; f.held = held; f.picture = p;
    unsigned a, b; op1f_paint_take(0, &a, &b); g_puts = 0;
    illusions_frame(&f.frame);
    unsigned calls; op1f_paint_take(0, &calls, &b);
    Stat st = {g_puts, calls};
    ++fno; ms_now += 17;
    return st;
}
static long diff_ref(const char* when) {
    cur = refc; for (int i = 0; i < 480 * 256; ++i) refc[i] = 0;
    const unsigned pic = (fno - 1u) & 1u;
    pg_clear(); panes_of(shown_where); compose(refc, 0, 0, 480, 224); pg_mode = 1; pg_paint = (1u << IT_COUNT) - 1u;
    paint(refc, shown_where, shown_how, (unsigned)shift_now); pg_mode = 0;
    long d = 0; int fx = -1, fy = -1;
    for (int x = 0; x < 480; ++x) for (int y = 0; y < 224; ++y) if (refc[x * 256 + y] != pics[pic][x * 256 + y]) { if (!d) { fx = 479 - x; fy = y; } ++d; }
    if (d) printf("  DIFF %s frame %u: %ld pixels (first at %d,%d)\n", when, fno - 1, d, fx, fy);
    return d;
}
static int key(unsigned k, unsigned what, int shift = 0) { Op1fInput e = {}; e.bytes = 40; e.what = what; e.key = k; e.mine = 1; e.shift = (unsigned)shift; e.thread = OP1F_KEY_THREAD; return illusions_input(&e); }
static void turn(unsigned knob, int t, int shift = 0) { Op1fInput e = {}; e.bytes = 40; e.what = OP1F_TURN; e.key = knob; e.turn = t; e.mine = 1; e.shift = (unsigned)shift; e.thread = OP1F_KEY_THREAD; illusions_input(&e); }
static void drop_into(int layer, const std::vector<short>& clip, int st) {
    if ((int)(drop_target & 1u) != layer) { key(CLICK_GREY, OP1F_DOWN); key(CLICK_GREY, OP1F_UP); }
    params[0][P_RATE] = 129 - st; lifted = clip;   // v0.15: the value turned the other way lifted_stereo = 0;
    key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP);
    int n = 0; while ((job.kind != JOB_NONE || drop_ticket) && n < 4000) { run_frame(); ++n; diff_ref("during a drop"); }
}
static void save(const char* name, unsigned p) {
    FILE* f = fopen(name, "wb");
    for (int y = 0; y < 224; ++y) for (int x = 0; x < 480; ++x) fwrite(&pics[p][(479 - x) * 256 + y], 2, 1, f);
    fclose(f);
}
int main(int argc, char** argv) {
    const int starts[8] = {64, 20, 7, 50, 95, 0, 0, 0}, mstarts[28] = {0, 0, 0, 4095, 255, 0, 0, 4095, 255, 0, 0, 0, 0, 4095, 255, 0, 0, 4095, 255, 0, 0, 49, 0, 0, 49, 0, 0, 0};
    for (int s = 0; s < 8; ++s) { for (int i = 0; i < 8; ++i) params[s][i] = starts[i]; for (int i = 0; i < 28; ++i) mores[s][i] = mstarts[i]; }
    riding = 1u; illusions_shown(0, OP1F_SHOWN_UP);
    long bad = 0;
    for (int i = 0; i < 6; ++i) { run_frame(); bad += diff_ref("start"); }
    std::vector<short> a, b;
    for (int i = 0; i < 52000; ++i) { double t = i / 44100.0; a.push_back((short)(13000 * exp(-t * 2.2) * (sin(t * 2 * M_PI * 220) * .7 + sin(t * 2 * M_PI * 661) * .3 * exp(-t * 6)))); }
    for (int i = 0; i < 90000; ++i) { double t = i / 44100.0; double env = t < .4 ? t / .4 : 1.0 - (t - .4) * .25; b.push_back((short)(7000 * env * (sin(t * 2 * M_PI * 110) + .5 * sin(t * 2 * M_PI * 110.7 * 2) * sin(t * 3.1)))); }
    drop_into(0, a, 34);
    for (int i = 0; i < 30; ++i) { run_frame(); bad += diff_ref("layer 2 empty"); }
    drop_into(1, b, 40);
    key(CLICK_GREY, OP1F_DOWN); key(CLICK_GREY, OP1F_UP);
    mores[0][mi(0, F_LOOP)] = 1; mores[0][mi(0, F_LSTART)] = 22; mores[0][mi(0, F_LEND)] = 40; mores[0][mi(0, F_LEND) + 1] = 255;
    mores[0][mi(0, F_START)] = 1; mores[0][M_FADE] = 30; mores[0][mi(1, F_LOOP)] = 1; mores[0][mi(1, F_LSTART)] = 30; mores[0][mi(1, F_LEND)] = 60;
    mores[0][vi(1, V_VOL)] = 52; mores[0][vi(1, V_TUNE)] = 200;
    // idle: crowd walking, nothing sounding
    unsigned long long px = 0, calls = 0; int n = 0;
    for (int i = 0; i < 240; ++i) { Stat s = run_frame(); bad += diff_ref("idle"); if (i >= 10) { px += s.px; calls += s.calls; ++n; } }
    printf("idle (the building moving), held frames: %.0f pixels, %.0f calls a frame on average\n", (double)px / n, (double)calls / n);
    save("held_idle.bin", (fno - 1) & 1u);
    // a note held for 4 s: the crystal turns, glow and screens; a second note at 1 s
    px = calls = 0; n = 0; unsigned long long most = 0;
    for (int i = 0; i < 240; ++i) {
        if (i == 0 || i == 60) skin_notes[0] = skin_notes[0] + 1u;
        skin_sounding[0] = skin_sounding[0] + 1u;
        Stat s = run_frame(); bad += diff_ref("sounding"); px += s.px; calls += s.calls; ++n; if (s.px > most) most = s.px;
        if (i == 100) save("held_sounding.bin", (fno - 1) & 1u);
    }
    printf("sounding (notes: the note level, the building moving), held frames: %.0f pixels, %.0f calls a frame on average, %llu pixels at most\n", (double)px / n, (double)calls / n, most);
    px = calls = 0; n = 0;
    for (int i = 0; i < 300; ++i) { Stat s = run_frame(); bad += diff_ref("after the sound"); px += s.px; calls += s.calls; ++n; }
    printf("after the sound (the note level falling, then idle): %.0f pixels, %.0f calls a frame\n", (double)px / n, (double)calls / n);
    // the views, turns, shift, zoom, fades; a knob value moving; whole frames now and then (popups)
    params[0][P_FREQ] = 70; run_frame(); bad += diff_ref("freq turned");
    Stat s1 = run_frame(); bad += diff_ref("freq turned 2"); printf("a value changes (both pictures, the building moving): %llu pixels, %u calls\n", s1.px, s1.calls);
    key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1); for (int i = 0; i < 4; ++i) { skin_sounding[0]++; run_frame(); bad += diff_ref("EDIT"); }
    turn(0, 2 * 1024); for (int i = 0; i < 4; ++i) { run_frame(); bad += diff_ref("EDIT turn"); }
    shift_now = 1; turn(1, -1024, 1); for (int i = 0; i < 4; ++i) { skin_sounding[0]++; run_frame(); bad += diff_ref("EDIT zoom"); }
    shift_now = 0; key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1); for (int i = 0; i < 4; ++i) { run_frame(); bad += diff_ref("LOOP"); }
    save("held_loop.bin", (fno - 1) & 1u);
    key(CLICK_RED, OP1F_DOWN); key(CLICK_RED, OP1F_UP); for (int i = 0; i < 4; ++i) { skin_sounding[0]++; run_frame(); bad += diff_ref("fades"); }
    turn(0, 3 * 1024); for (int i = 0; i < 4; ++i) { run_frame(); bad += diff_ref("fade turn"); }
    key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1); for (int i = 0; i < 4; ++i) { run_frame(); bad += diff_ref("main again"); }
    run_frame(1); bad += diff_ref("a popup: whole"); for (int i = 0; i < 6; ++i) { run_frame(); bad += diff_ref("after the popup"); }
    shift_now = 1; for (int i = 0; i < 6; ++i) { skin_sounding[0]++; run_frame(); bad += diff_ref("shift page"); }
    turn(2, 3 * 1024, 1); for (int i = 0; i < 6; ++i) { run_frame(); bad += diff_ref("shift VOLUME"); }
    save("held_shift.bin", (fno - 1) & 1u);
    {   // v0.19: the shift page at 3x with its longest values: TUNE -12 st with cents on the name line, VOLUME +24 dB, fbwd, -inf; then fine
        const int kt = mores[0][vi(0, V_TUNE)], kv = mores[0][vi(0, V_VOL)], km = mores[0][vi(0, V_MODE)];
        mores[0][vi(0, V_TUNE)] = -1185; mores[0][vi(0, V_VOL)] = 73; mores[0][vi(0, V_MODE)] = 2;
        for (int i = 0; i < 6; ++i) { run_frame(); bad += diff_ref("shift, the longest values"); }
        save("held_shift_wide.bin", (fno - 1) & 1u);
        tune_fine = 1; for (int i = 0; i < 6; ++i) { run_frame(); bad += diff_ref("shift, tune fine"); }
        save("held_shift_fine.bin", (fno - 1) & 1u); tune_fine = 0;
        mores[0][vi(0, V_VOL)] = 0; mores[0][vi(0, V_TUNE)] = 250; for (int i = 0; i < 6; ++i) { run_frame(); bad += diff_ref("shift, -inf, +2st +50c"); }
        save("held_shift_inf.bin", (fno - 1) & 1u);
        mores[0][vi(0, V_TUNE)] = kt; mores[0][vi(0, V_VOL)] = kv; mores[0][vi(0, V_MODE)] = km; }
    key(CLICK_GREY, OP1F_DOWN_SHIFT, 1); key(CLICK_GREY, OP1F_UP, 1); for (int i = 0; i < 4; ++i) { run_frame(); bad += diff_ref("erase armed"); }
    key(CLICK_GREY, OP1F_DOWN); key(CLICK_GREY, OP1F_UP);
    key(CLICK_GREY, OP1F_DOWN_SHIFT, 1); key(CLICK_GREY, OP1F_UP, 1); key(CLICK_GREY, OP1F_DOWN_SHIFT, 1); key(CLICK_GREY, OP1F_UP, 1);
    for (int i = 0; i < 8; ++i) { run_frame(); bad += diff_ref("erase layer 2"); }
    shift_now = 0; for (int i = 0; i < 8; ++i) { run_frame(); bad += diff_ref("layout: layer 2 empty"); }
    save("held_one_pane.bin", (fno - 1) & 1u);
    drop_refused = OP1F_EMPTY; for (int i = 0; i < 6; ++i) { skin_sounding[0]++; run_frame(); bad += diff_ref("status line"); }
    save("held_status.bin", (fno - 1) & 1u);
    drop_refused = 0; for (int i = 0; i < 6; ++i) { skin_sounding[0]++; run_frame(); bad += diff_ref("status gone"); }
    drop_into(1, b, 50);
    for (int i = 0; i < 10; ++i) { run_frame(); bad += diff_ref("layer 2 back"); }
    { const unsigned keep = lay_frames[1]; lay_frames[1] = 0;   // v0.16: layer 1 alone (tall pane, drawn in two bands)
      for (int i = 0; i < 12; ++i) { if (i == 3) skin_notes[0]++; run_frame(); bad += diff_ref("layer 1 alone"); }
      save("held_tall.bin", (fno - 1) & 1u);
      shift_now = 1; turn(1, -1024, 1); key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1);
      for (int i = 0; i < 6; ++i) { run_frame(); bad += diff_ref("layer 1 alone, EDIT zoom"); }
      save("held_tall_zoom.bin", (fno - 1) & 1u);
      shift_now = 0; key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1); key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1);
      for (int i = 0; i < 6; ++i) { run_frame(); bad += diff_ref("layer 1 alone, main"); }
      lay_frames[1] = keep; for (int i = 0; i < 6; ++i) { run_frame(); bad += diff_ref("layer 2 again"); } }
    { const int keep = mores[0][vi(0, V_VOL)]; mores[0][vi(0, V_VOL)] = 57;   // v0.16: past full scale (red), loop with its fade
      shift_now = 0; for (int i = 0; i < 8; ++i) { run_frame(); bad += diff_ref("layer 1 at +8 dB"); }
      save("held_hot.bin", (fno - 1) & 1u); mores[0][vi(0, V_VOL)] = keep; }
    {   // v0.17: INPUT with AUTO PAN on the grey knob; the main view's red click: OUTPUT / LAYER MIX
      shift_now = 0; key(CLICK_BLUE, OP1F_DOWN_SHIFT, 1); key(CLICK_BLUE, OP1F_UP, 1);
      for (int i = 0; i < 6; ++i) { run_frame(); bad += diff_ref("INPUT"); }
      save("held_input_off.bin", (fno - 1) & 1u);
      { const int kd = mores[0][M_DRIVE], kf = mores[0][M_FOLD]; mores[0][M_DRIVE] = 30; mores[0][M_FOLD] = FOLD_MIX;   // v0.19: the widest texts ("30db", "l+r"): 3x
        for (int i = 0; i < 6; ++i) { run_frame(); bad += diff_ref("INPUT, DRIVE 30, l+r"); }
        save("held_input_wide.bin", (fno - 1) & 1u); mores[0][M_DRIVE] = kd; mores[0][M_FOLD] = kf; }
      turn(2, 3 * 1024); turn(2, 3 * 1024); turn(2, 3 * 1024); turn(2, 3 * 1024);
      for (int i = 0; i < 6; ++i) { run_frame(); bad += diff_ref("INPUT, AUTO PAN turned"); }
      save("held_input_pan.bin", (fno - 1) & 1u);
      mores[0][M_MOD] = 40; mores[0][M_MODT] = 1; for (int i = 0; i < 6; ++i) { run_frame(); bad += diff_ref("INPUT, the modulation"); }   // v0.18
      save("held_input_mod.bin", (fno - 1) & 1u);
      key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1); key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1);
      for (int i = 0; i < 6; ++i) { run_frame(); bad += diff_ref("INPUT, the modulation's type"); }
      save("held_input_mod2.bin", (fno - 1) & 1u); mores[0][M_MOD] = 0; mores[0][M_MODT] = 0;
      key(CLICK_BLUE, OP1F_DOWN); key(CLICK_BLUE, OP1F_UP); for (int i = 0; i < 6; ++i) { run_frame(); bad += diff_ref("main, OUTPUT"); }
      save("held_main_output.bin", (fno - 1) & 1u);
      { const int ko = mores[0][M_OUT]; mores[0][M_OUT] = 24; for (int i = 0; i < 6; ++i) { run_frame(); bad += diff_ref("main, OUTPUT +24"); }   // v0.19: "24db": 3x
        save("held_main_out24.bin", (fno - 1) & 1u); mores[0][M_OUT] = ko; }
      key(CLICK_RED, OP1F_DOWN); key(CLICK_RED, OP1F_UP); for (int i = 0; i < 6; ++i) { run_frame(); bad += diff_ref("main, LAYER MIX"); }
      save("held_main_mix.bin", (fno - 1) & 1u);
      key(CLICK_RED, OP1F_DOWN); key(CLICK_RED, OP1F_UP); for (int i = 0; i < 4; ++i) { run_frame(); bad += diff_ref("main, OUTPUT again"); } }
    {   // v0.21: KEYS: the strip held as it changes (on, split, xfade, offset, the zones' numbers), the KEYS page, shift on it
        for (int i = (int)M_KEYS; i < (int)MORES; ++i) mores[0][i] = IL_MORE_START[i];
        for (int i = 0; i < 4; ++i) { run_frame(); bad += diff_ref("keys: off, the hint"); }
        save("held_keys_hint.bin", (fno - 1) & 1u);
        key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1); key(CLICK_RED, OP1F_DOWN); key(CLICK_RED, OP1F_UP);
        for (int i = 0; i < 4; ++i) { run_frame(); bad += diff_ref("KEYS page, off"); }
        key(CLICK_BLUE, OP1F_DOWN); key(CLICK_BLUE, OP1F_UP); for (int i = 0; i < 4; ++i) { skin_sounding[0]++; run_frame(); bad += diff_ref("KEYS on"); }
        save("held_keys_page.bin", (fno - 1) & 1u);
        for (int k = 0; k < 6; ++k) { turn(0, 1024); run_frame(); bad += diff_ref("KEYS split"); turn(1, -1024); run_frame(); bad += diff_ref("KEYS xfade"); }
        shift_now = 1; turn(1, 5 * 1024, 1); for (int i = 0; i < 4; ++i) { run_frame(); bad += diff_ref("KEYS offset"); }
        save("held_keys_shift.bin", (fno - 1) & 1u); shift_now = 0;
        for (int i = 0; i < 3; ++i) { key(CLICK_GREY, OP1F_DOWN); key(CLICK_GREY, OP1F_UP); run_frame(); bad += diff_ref("KEYS mod"); run_frame(); bad += diff_ref("KEYS mod 2"); }
        turn(1, -20 * 1024); for (int i = 0; i < 4; ++i) { run_frame(); bad += diff_ref("KEYS xfade 0"); }
        key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1); key(CLICK_RED, OP1F_DOWN_SHIFT, 1); key(CLICK_RED, OP1F_UP, 1);
        for (int i = 0; i < 6; ++i) { skin_sounding[0]++; run_frame(); bad += diff_ref("main, keys on"); }
        save("held_keys_main.bin", (fno - 1) & 1u);
        { const unsigned keep = lay_frames[1]; lay_frames[1] = 0; for (int i = 0; i < 4; ++i) { run_frame(); bad += diff_ref("keys on, layer 2 gone"); }
          lay_frames[1] = keep; for (int i = 0; i < 4; ++i) { run_frame(); bad += diff_ref("keys on, layer 2 back"); } }
        {   // v0.22: the keys being played, lit white (a chord, one let go, a black key, keys off)
            loop_view = VIEW_KEYS; lit_note[0][0] = 61; lit_note[0][1] = 65; lit_note[0][2] = 68;
            for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("lit: a chord"); }
            save("held_keys_lit.bin", (fno - 1) & 1u);
            lit_note[0][1] = 0; lit_note[0][3] = 75; for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("lit: one let go, d#5 down"); }
            loop_view = VIEW_NONE; for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("lit: main view"); }
            save("held_keys_lit_main.bin", (fno - 1) & 1u);
            mores[0][M_KEYS] = 0; for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("lit: keys off"); }
            save("held_keys_lit_off.bin", (fno - 1) & 1u);
            for (int k = 0; k < 8; ++k) { lit_note[0][k] = 0; } mores[0][M_KEYS] = 1; for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("lit: none"); }
        }
        {   // v0.23: VEL/KEYS: the pages, their bar, the heading, lit velocities, layer 2 gone on det / mod
            loop_view = VIEW_KEYS; kpage = KP_KEYS; mores[0][M_KEYS] = 1;
            for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("vel: keymap with the heading"); }
            const char* NM[3] = {"vel mix", "vel det", "vel mod"};
            for (int pg = 1; pg <= 3; ++pg) {
                key(CLICK_BLUE, OP1F_DOWN_SHIFT, 1); key(CLICK_BLUE, OP1F_UP, 1);
                for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref(NM[pg - 1]); }
                char fn[40]; snprintf(fn, sizeof fn, "held_vel%d_off.bin", pg); save(fn, (fno - 1) & 1u);
                key(CLICK_BLUE, OP1F_DOWN); key(CLICK_BLUE, OP1F_UP);
                for (int i = 0; i < 3; ++i) { skin_sounding[0]++; run_frame(); bad += diff_ref("vel page on"); }
                for (int k = 0; k < 5; ++k) { turn(0, 1024); run_frame(); bad += diff_ref("vel split"); turn(1, -2 * 1024); run_frame(); bad += diff_ref("vel xfade"); }
                turn(2, pg == 1 ? 1024 : -25 * 1024); for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("vel grey"); }
                lit_vel[0][0] = 31; lit_vel[0][1] = 101; for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("vel lit"); }
                snprintf(fn, sizeof fn, "held_vel%d_on.bin", pg); save(fn, (fno - 1) & 1u);
                turn(3, 1024); for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("vel return 10ms"); }   // v0.24: a time
                turn(3, 10 * 1024); for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("vel return fast"); }
                snprintf(fn, sizeof fn, "held_vel%d_ret.bin", pg); save(fn, (fno - 1) & 1u);
                turn(3, 3 * 1024); for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("vel return fast 2"); }
                turn(3, 200 * 1024); for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("vel return 9.5s"); }
                snprintf(fn, sizeof fn, "held_vel%d_ret127.bin", pg); save(fn, (fno - 1) & 1u);
                turn(3, -200 * 1024); for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("vel return off"); }
                lit_vel[0][1] = 0; for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("vel one let go"); }
                lit_vel[0][0] = 0;
                { const unsigned keep = lay_frames[1]; lay_frames[1] = 0; for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("vel, layer 2 gone"); }
                  snprintf(fn, sizeof fn, "held_vel%d_empty2.bin", pg); save(fn, (fno - 1) & 1u);
                  lay_frames[1] = keep; for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("vel, layer 2 back"); } }
            }
            key(CLICK_BLUE, OP1F_DOWN_SHIFT, 1); key(CLICK_BLUE, OP1F_UP, 1);
            for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("vel: keymap again"); }
            save("held_vel0_keys.bin", (fno - 1) & 1u);
            loop_view = VIEW_NONE; for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("vel: main view, heading gone"); }
            save("held_vel_main.bin", (fno - 1) & 1u);
            for (int i = (int)M_VEL; i < (int)MORES; ++i) mores[0][i] = IL_MORE_START[i];
            for (int i = 0; i < 3; ++i) { run_frame(); bad += diff_ref("vel: all off"); }
        }
        mores[0][M_KEYS] = 0; for (int i = 0; i < 4; ++i) { run_frame(); bad += diff_ref("keys off again"); }
    }
    // the first whole frame's cost
    Stat w = run_frame(1); bad += diff_ref("whole");
    printf("a frame drawn whole: %llu pixels, %u calls (v0.13 painted 50-67k pixels, 500-1,040 calls every frame)\n", w.px, w.calls);
    printf("%s: %ld pixels differ in all (frames %u)\n", bad ? "FAIL" : "ok", bad, fno);
    return bad ? 1 : 0;
}
