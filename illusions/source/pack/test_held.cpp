// test_held.cpp (v0.14; v0.16: the freespace page): the held page against a page drawn whole, frame by frame, on a computer, with the base's own
// paint code (build_r6b_paint.cpp) and two pictures as the display has them. Each frame: the picture in hand is the
// one of two frames before (held), or cleared black and drawn whole; after the frame function it must equal, pixel for
// pixel, the same state painted whole on a clean picture. Also counts what a held frame stores and how many calls.
// Build (computer): g++ -std=gnu++11 -O2 -DOP1F_HOST -I<open-field>/module -I. -include glue_prelude.h -c test_held.cpp, and the
// base's paint code with this folder's mock_paint_r1.h: g++ ... -DOP1F_HOST -I. -I<open-field>/module -include glue_prelude.h -c
// <open-field>/module/build_r6b_paint.cpp; link both. 0 pixels may differ.
#include <stdlib.h>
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
    static const int POP = getenv("POP") ? atoi(getenv("POP")) : 0;   // v0.51: 1 a popup always up, 2 popups that come and go
    static unsigned pr = 1; if (POP == 1) whole_left = 3; else if (POP == 2) { pr = pr * 1664525u + 1013904223u; if ((pr >> 16) % 12u == 0u) whole_left = 3u + (pr >> 24) % 20u; }
    const unsigned p = fno & 1u, held = whole_left ? 0u : 1u;
    if (whole_left) --whole_left;
    cur = pics[p];
    if (!held) for (int i = 0; i < 480 * 256; ++i) cur[i] = POP ? (unsigned short)(i * 40503u) : 0;   // (with popups: anything at all, the page covers it)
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
    if ((int)(drop_target & 1u) != layer) { key(CLICK_RED, OP1F_DOWN); key(CLICK_RED, OP1F_UP); }   // v0.33: the red click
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
    if (getenv("TITLE")) { for (int i = 0; i < 1500; ++i) { run_frame(); bad += diff_ref("title"); } printf("title, 1500 frames: %ld pixels differ\n", bad); return bad != 0; }   // v0.51
    std::vector<short> a, b;
    for (int i = 0; i < 52000; ++i) { double t = i / 44100.0; a.push_back((short)(13000 * exp(-t * 2.2) * (sin(t * 2 * M_PI * 220) * .7 + sin(t * 2 * M_PI * 661) * .3 * exp(-t * 6)))); }
    for (int i = 0; i < 90000; ++i) { double t = i / 44100.0; double env = t < .4 ? t / .4 : 1.0 - (t - .4) * .25; b.push_back((short)(7000 * env * (sin(t * 2 * M_PI * 110) + .5 * sin(t * 2 * M_PI * 110.7 * 2) * sin(t * 3.1)))); }
    // v0.48: the empty instrument from its first frame: the title drawn, then flickering, then the first Drop takes it away
    for (int i = 0; i < 400; ++i) { run_frame(); bad += diff_ref("v48 the title"); if (i == 45) save("v48_title_drawing.bin", (fno - 1) & 1u); if (i == 100) save("v48_title.bin", (fno - 1) & 1u); }
    if (!tl_on) { printf("  FAIL v48: no title on the empty instrument\n"); ++bad; }
    drop_into(0, a, 34);
    for (int i = 0; i < 30; ++i) { run_frame(); bad += diff_ref("layer 2 empty"); }
    drop_into(1, b, 40);
    key(CLICK_RED, OP1F_DOWN); key(CLICK_RED, OP1F_UP);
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
    auto click = [](unsigned k, int sh) { key(k, sh ? OP1F_DOWN_SHIFT : OP1F_DOWN, sh); key(k, OP1F_UP, sh); };
    auto hold = [&](const char* what, int frames, int sounding) { for (int i = 0; i < frames; ++i) { if (sounding) skin_sounding[0]++; run_frame(); bad += diff_ref(what); } };
    // v0.33: every page and its shift view, held as they change (the pictures: graphics/menus/v033/)
    save("v33_main.bin", (fno - 1) & 1u);
    shift_now = 1; hold("MAIN shift", 6, 1); save("v33_main_shift.bin", (fno - 1) & 1u);
    turn(0, 3 * 1024, 1); hold("MAIN shift: MOD amount", 4, 0); turn(1, 1024, 1); hold("MAIN shift: MOD TYPE", 4, 0);
    turn(2, 3 * 1024, 1); hold("MAIN shift: WIDTH", 4, 0); turn(3, 6 * 1024, 1); hold("MAIN shift: OUTPUT", 4, 0);
    save("v33_main_shift_set.bin", (fno - 1) & 1u);
    { const int a = mores[0][M_MOD], t = mores[0][M_MODT], w = mores[0][M_PAN], o = mores[0][M_OUT];   // the widest: "sync", "100", "24db"
      mores[0][M_MOD] = 100; mores[0][M_MODT] = 3; mores[0][M_PAN] = 100; mores[0][M_OUT] = 24; hold("MAIN shift, widest", 6, 0);
      save("v33_main_shift_wide.bin", (fno - 1) & 1u); mores[0][M_MOD] = a; mores[0][M_MODT] = t; mores[0][M_PAN] = w; mores[0][M_OUT] = o; }
    shift_now = 0; hold("MAIN again", 4, 1);
    click(CLICK_RED, 0); hold("MAIN, drop layer 2", 4, 0); save("v33_main_drop2.bin", (fno - 1) & 1u); click(CLICK_RED, 0); hold("MAIN, drop layer 1", 4, 0);
    // SAMPLING
    click(CLICK_BLUE, 1); hold("SAMPLING", 6, 1); save("v33_sampling.bin", (fno - 1) & 1u);
    turn(0, 2 * 1024); turn(1, 1024); turn(3, 5 * 1024); hold("SAMPLING turned", 6, 0); save("v33_sampling_set.bin", (fno - 1) & 1u);
    { const int kd = mores[0][M_DRIVE], kf = mores[0][M_FOLD]; mores[0][M_DRIVE] = 30; mores[0][M_FOLD] = FOLD_MIX;   // the widest: "30db", "l+r"
      hold("SAMPLING, DRIVE 30, l+r", 6, 0); save("v33_sampling_wide.bin", (fno - 1) & 1u); mores[0][M_DRIVE] = kd; mores[0][M_FOLD] = kf; }
    shift_now = 1; hold("SAMPLING shift", 4, 0); shift_now = 0;
    click(CLICK_BLUE, 1); hold("SAMPLING closed", 4, 1);
    // EDIT WS: EDIT (layer 1, layer 2), zoom, FADE; SOUND
    click(CLICK_OCHRE, 1); hold("EDIT", 6, 1); save("v33_edit.bin", (fno - 1) & 1u);
    turn(0, 2 * 1024); hold("EDIT turn", 4, 0);
    shift_now = 1; turn(1, -1024, 1); hold("EDIT zoom end", 4, 1); save("v33_edit_zoom_end.bin", (fno - 1) & 1u);
    turn(3, 1024, 1); hold("EDIT zoom loop end (the join)", 4, 1); save("v33_edit_zoom_join.bin", (fno - 1) & 1u); shift_now = 0;
    hold("EDIT shift up", 4, 0);
    click(CLICK_RED, 0); hold("EDIT, layer 2", 6, 1); save("v33_edit_layer2.bin", (fno - 1) & 1u);
    click(CLICK_BLUE, 0); hold("EDIT, layer 2 loop off", 4, 0); save("v33_edit_layer2_loopoff.bin", (fno - 1) & 1u); click(CLICK_BLUE, 0); hold("EDIT, layer 2 loop on", 4, 0);
    click(CLICK_OCHRE, 0); hold("SOUND, layer 2", 6, 1); save("v33_sound_layer2.bin", (fno - 1) & 1u);
    click(CLICK_RED, 0); hold("SOUND, layer 1", 6, 1); save("v33_sound.bin", (fno - 1) & 1u);
    turn(0, 3 * 1024); turn(1, 2 * 1024); turn(3, 1024); hold("SOUND turned", 6, 0);
    turn(2, 3 * 1024); hold("SOUND: FADE turned", 6, 0); save("v33_sound_set.bin", (fno - 1) & 1u);
    shift_now = 1; turn(1, -15 * 1024, 1); hold("SOUND, shift: cents", 6, 0); save("v33_sound_shift.bin", (fno - 1) & 1u); shift_now = 0;
    {   // the longest values: TUNE -12 st with cents on the name line, VOLUME +24 dB, fbwd; then -inf
        const int kt = mores[0][vi(0, V_TUNE)], kv = mores[0][vi(0, V_VOL)], km = mores[0][vi(0, V_MODE)];
        mores[0][vi(0, V_TUNE)] = -1185; mores[0][vi(0, V_VOL)] = 73; mores[0][vi(0, V_MODE)] = 2; hold("SOUND, the longest values", 6, 0);
        save("v33_sound_wide.bin", (fno - 1) & 1u);
        mores[0][vi(0, V_VOL)] = 0; mores[0][vi(0, V_TUNE)] = 250; hold("SOUND, -inf, +2st +50c", 6, 0);
        mores[0][vi(0, V_TUNE)] = kt; mores[0][vi(0, V_VOL)] = kv; mores[0][vi(0, V_MODE)] = km; }
    click(CLICK_OCHRE, 1); hold("main again", 4, 1);
    run_frame(1); bad += diff_ref("a popup: whole"); hold("after the popup", 6, 0);
    // erase from EDIT, layer 2 (shift + red twice), then the layout with layer 2 empty
    click(CLICK_OCHRE, 1); click(CLICK_RED, 0); click(CLICK_RED, 1); hold("erase armed", 4, 0); save("v33_erase_armed.bin", (fno - 1) & 1u);
    click(CLICK_RED, 1); hold("erase layer 2", 8, 0);
    click(CLICK_OCHRE, 0); hold("SOUND, layer 2 empty", 6, 0); save("v33_sound_layer2_empty.bin", (fno - 1) & 1u);
    click(CLICK_OCHRE, 1); hold("layout: layer 2 empty", 8, 0);
    save("held_one_pane.bin", (fno - 1) & 1u);
    drop_refused = OP1F_EMPTY; hold("status line", 6, 1);
    save("held_status.bin", (fno - 1) & 1u);
    drop_refused = 0; hold("status gone", 6, 1);
    drop_into(1, b, 50);
    hold("layer 2 back", 10, 0);
    { const unsigned keep = lay_frames[1]; lay_frames[1] = 0;   // v0.16: layer 1 alone (tall pane, drawn in two bands)
      for (int i = 0; i < 12; ++i) { if (i == 3) skin_notes[0]++; run_frame(); bad += diff_ref("layer 1 alone"); }
      save("held_tall.bin", (fno - 1) & 1u);
      click(CLICK_RED, 0); click(CLICK_OCHRE, 1); shift_now = 1; turn(1, -1024, 1);
      hold("layer 1 alone, EDIT zoom", 6, 0);
      save("held_tall_zoom.bin", (fno - 1) & 1u);
      shift_now = 0; click(CLICK_OCHRE, 1);
      hold("layer 1 alone, main", 6, 0);
      lay_frames[1] = keep; hold("layer 2 again", 6, 0); }
    { const int keep = mores[0][vi(0, V_VOL)]; mores[0][vi(0, V_VOL)] = 57;   // v0.16: past full scale (red), loop with its fade
      shift_now = 0; hold("layer 1 at +8 dB", 8, 0);
      save("held_hot.bin", (fno - 1) & 1u); mores[0][vi(0, V_VOL)] = keep; }
    {   // EDIT MAP: KEYMAP (the strip held as it changes), VEL (one curve), shift on each
        for (int i = (int)M_KEYS; i < (int)MORES; ++i) mores[0][i] = IL_MORE_START[i];
        hold("keys: off, the hint", 4, 0);
        save("held_keys_hint.bin", (fno - 1) & 1u);
        click(CLICK_GREY, 1); hold("KEYMAP, off", 4, 0); save("v33_keymap_off.bin", (fno - 1) & 1u);
        click(CLICK_BLUE, 0); hold("KEYMAP on", 4, 1);
        save("v33_keymap.bin", (fno - 1) & 1u);
        for (int k = 0; k < 6; ++k) { turn(0, 1024); run_frame(); bad += diff_ref("KEYS split"); turn(1, -1024); run_frame(); bad += diff_ref("KEYS xfade"); }
        shift_now = 1; turn(1, 5 * 1024, 1); hold("KEYS offset", 4, 0);
        save("v33_keymap_shift.bin", (fno - 1) & 1u); shift_now = 0;
        for (int i = 0; i < 3; ++i) { click(CLICK_OCHRE, 0); run_frame(); bad += diff_ref("KEYS mod"); run_frame(); bad += diff_ref("KEYS mod 2"); }
        turn(1, -20 * 1024); hold("KEYS xfade 0", 4, 0);
        click(CLICK_GREY, 1); hold("main, keys on", 6, 1);
        save("held_keys_main.bin", (fno - 1) & 1u);
        { const unsigned keep = lay_frames[1]; lay_frames[1] = 0; hold("keys on, layer 2 gone", 4, 0);
          lay_frames[1] = keep; hold("keys on, layer 2 back", 4, 0); }
        {   // v0.22: the keys being played, lit white (a chord, one let go, a black key, keys off)
            loop_view = VIEW_KEYMAP; lit_note[0][0] = 61; lit_note[0][1] = 65; lit_note[0][2] = 68;
            hold("lit: a chord", 3, 0);
            save("held_keys_lit.bin", (fno - 1) & 1u);
            lit_note[0][1] = 0; lit_note[0][3] = 75; hold("lit: one let go, d#5 down", 3, 0);
            loop_view = VIEW_NONE; hold("lit: main view", 3, 0);
            save("held_keys_lit_main.bin", (fno - 1) & 1u);
            mores[0][M_KEYS] = 0; hold("lit: keys off", 3, 0);
            for (int k = 0; k < 8; ++k) { lit_note[0][k] = 0; } mores[0][M_KEYS] = 1; hold("lit: none", 3, 0);
        }
        {   // v0.33 VEL: one page, one curve; MIX by blue clicks; DETUNE, MOD AMT (shift); lit velocities; layer 2 gone
            click(CLICK_GREY, 1); click(CLICK_GREY, 0); hold("VEL, all off", 4, 0); save("v33_vel_off.bin", (fno - 1) & 1u);
            click(CLICK_BLUE, 0); hold("VEL, MIX 1>2", 4, 1); save("v33_vel_mix.bin", (fno - 1) & 1u);
            for (int k = 0; k < 5; ++k) { turn(0, 1024); run_frame(); bad += diff_ref("vel split"); turn(1, -2 * 1024); run_frame(); bad += diff_ref("vel xfade"); }
            turn(2, 4 * 1024); hold("VEL detune", 3, 0);
            shift_now = 1; turn(2, -6 * 1024, 1); hold("VEL, shift: mod amt", 4, 0); save("v33_vel_shift.bin", (fno - 1) & 1u); shift_now = 0;
            lit_vel[0][0] = 31; lit_vel[0][1] = 101; hold("vel lit", 3, 0);
            turn(3, 1024); hold("vel return 10ms", 3, 0); turn(3, 10 * 1024); hold("vel return fast", 3, 0);
            save("v33_vel.bin", (fno - 1) & 1u);
            click(CLICK_BLUE, 0); hold("VEL, MIX 2>1", 3, 0); save("v33_vel_mix21.bin", (fno - 1) & 1u);
            click(CLICK_BLUE, 0); hold("VEL, MIX off (det, mod on)", 3, 0);
            turn(3, 200 * 1024); hold("vel return 9.5s", 3, 0); turn(3, -200 * 1024); hold("vel return off", 3, 0);
            lit_vel[0][1] = 0; hold("vel one let go", 3, 0); lit_vel[0][0] = 0;
            { const unsigned keep = lay_frames[1]; lay_frames[1] = 0; hold("vel, layer 2 gone", 3, 0);
              save("v33_vel_empty2.bin", (fno - 1) & 1u); lay_frames[1] = keep; hold("vel, layer 2 back", 3, 0); }
            click(CLICK_GREY, 0); hold("vel: keymap again", 3, 0);
            click(CLICK_GREY, 1); hold("vel: main view, heading gone", 3, 0);
            save("held_vel_main.bin", (fno - 1) & 1u);
            for (int i = (int)M_VEL; i < (int)MORES; ++i) mores[0][i] = IL_MORE_START[i];
            hold("vel: all off", 3, 0);
        }
        mores[0][M_KEYS] = 0; hold("keys off again", 4, 0);
    }
    {   // v0.42: SAMPLING's sources, the meter, a recording (its clock), a Drop's import there (its clock), held as they change
        static int Lb[64], Rb[64];
        auto blk = [&](int level) { for (int i = 0; i < 64; ++i) { const int v = (int)(level * sin((fno * 64 + i) * 0.05)); Lb[i] = Rb[i] = v * 65536; il_host_input[2 * i] = il_host_input[2 * i + 1] = v * 65536; }
            Op1fBlock k = {}; k.bytes = 36; k.frames = 64; k.left = Lb; k.right = Rb; illusions_listen(&k); };
        auto feed = [&](const char* what, int frames, int level) { for (int i = 0; i < frames; ++i) { for (int k = 0; k < 11; ++k) blk(level); run_frame(); bad += diff_ref(what); } };
        click(CLICK_BLUE, 1); hold("v42 SAMPLING (DROP)", 4, 0); save("v44_drop.bin", (fno - 1) & 1u);
        click(CLICK_GREY, 0); feed("v42 EXT, the meter", 8, 6000); save("v44_ext_meter.bin", (fno - 1) & 1u);
        feed("v42 EXT, loud", 6, 32767); save("v44_ext_hot.bin", (fno - 1) & 1u);
        il_host_kind = 1; feed("v42 EXT, line", 4, 6000); il_host_kind = 0;
        key(30, OP1F_DOWN); feed("v42 recording", 40, 12000); save("v44_recording.bin", (fno - 1) & 1u);
        shift_now = 1; feed("v42 recording, shift", 3, 12000); shift_now = 0;
        key(30, OP1F_UP); feed("v42 the recording ends", 20, 12000); save("v44_recorded.bin", (fno - 1) & 1u);
        click(CLICK_GREY, 0); feed("v42 MASTER", 6, 4000); save("v44_master.bin", (fno - 1) & 1u);
        click(CLICK_GREY, 0); hold("v42 DROP again", 4, 0);
        lifted = b; lifted_stereo = 0; key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP);
        int n = 0, saved = 0;
        while ((job.kind != JOB_NONE || drop_ticket) && n < 400) {
            run_frame(); bad += diff_ref("v42 a Drop's import on SAMPLING: the clock"); ++n;
            if (!saved && job.kind == JOB_FEED && job.pos * 2u > job.frames) { save("v44_drop_clock.bin", (fno - 1) & 1u); saved = 1; }
        }
        hold("v42 after the Drop", 4, 0);
        click(CLICK_GREY, 0); feed("v42 EXT again", 3, 3000);
        click(CLICK_BLUE, 1); hold("v42 SAMPLING closed: DROP, the keyboard back", 6, 0);
    }
    {   // v0.48: both layers emptied: the title on every page, a popup, the page away and back, the status line, a recording, a Drop
        lay_frames[0] = lay_frames[1] = 0; int dims = 0, offs = 0;
        hold("v48 emptied: the title drawn again", 120, 1);
        for (int i = 0; i < 600; ++i) { hold("v48 the title flickers", 1, i & 1); for (u32 l = 0; l < (u32)NAME_LETTERS; ++l) { const u32 st = tl_st >> (2u * l) & 3u; dims += st == 1u; offs += st == 2u; } }
        printf("v48: over 600 frames a letter was dim in %d, off in %d\n", dims, offs);
        if (!dims || !offs) { printf("  FAIL v48: no flicker\n"); ++bad; }
        shift_now = 1; hold("v48 title, MAIN shift", 40, 0); shift_now = 0;
        click(CLICK_RED, 0); hold("v48 title, the other drop layer", 40, 0); click(CLICK_RED, 0); hold("v48 title, drop layer back", 40, 0);
        run_frame(1); bad += diff_ref("v48 title, a popup"); hold("v48 title, after the popup", 40, 0);
        ms_now += 3000; run_frame(1); bad += diff_ref("v48 title, the page back"); if (tl_n >= (u32)NAME_PX) { printf("  FAIL v48: not drawn again\n"); ++bad; } hold("v48 title, drawn after the page was away", 120, 0);
        drop_refused = OP1F_EMPTY; hold("v48 title, status line", 60, 0); save("v48_title_status.bin", (fno - 1) & 1u); drop_refused = 0; hold("v48 title, status gone", 40, 0);
        const unsigned pages[4] = {CLICK_BLUE, CLICK_OCHRE, CLICK_GREY, CLICK_GREY};
        for (int g = 0; g < 4; ++g) {
            click(pages[g], 1); if (g == 3) click(CLICK_GREY, 0);
            hold("v48 title, a page", 80, 0); shift_now = 1; hold("v48 title, a page, shift", 40, 0); shift_now = 0;
            char nm[40]; snprintf(nm, sizeof nm, "v48_title_page%d.bin", g); save(nm, (fno - 1) & 1u);
            if (g == 1) { click(CLICK_OCHRE, 0); hold("v48 title, SOUND", 80, 0); }
            click(pages[g], 1); hold("v48 title, MAIN again", 20, 0);
        }
        { const unsigned k = lay_frames[1]; lay_frames[1] = 20000; hold("v48 a sample in layer 2 alone: no title", 6, 0); if (tl_on) { printf("  FAIL v48: a title with layer 2\n"); ++bad; } lay_frames[1] = k; hold("v48 empty again", 90, 0); }
        static int L[64], R[64];
        auto feed = [&](const char* what, int frames) { for (int i = 0; i < frames; ++i) { for (int k = 0; k < 11; ++k) { for (int j = 0; j < 64; ++j) { const int v = (int)(12000 * sin((fno * 64 + j) * 0.05)); L[j] = R[j] = v * 65536; il_host_input[2 * j] = il_host_input[2 * j + 1] = v * 65536; }
            Op1fBlock b = {}; b.bytes = 36; b.frames = 64; b.left = L; b.right = R; illusions_listen(&b); } run_frame(); bad += diff_ref(what); } };
        click(CLICK_BLUE, 1); click(CLICK_GREY, 0); feed("v48 title, EXT", 60);
        key(30, OP1F_DOWN); feed("v48 title, recording", 40); save("v48_title_recording.bin", (fno - 1) & 1u); key(30, OP1F_UP); feed("v48 recorded: the title gone", 30);
        if (tl_on || !(lay_frames[0] || lay_frames[1])) { printf("  FAIL v48: the title after a recording (on %u, layers %u %u)\n", tl_on, lay_frames[0], lay_frames[1]); ++bad; }
        save("v48_recorded.bin", (fno - 1) & 1u);
        click(CLICK_GREY, 0); click(CLICK_GREY, 0); click(CLICK_BLUE, 1); hold("v48 MAIN", 6, 0);
        lay_frames[0] = lay_frames[1] = 0; hold("v48 emptied again", 30, 0);
        lifted = a; lifted_stereo = 0; key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP);
        { int n = 0; while ((job.kind != JOB_NONE || drop_ticket) && n < 4000) { run_frame(); ++n; bad += diff_ref("v48 a Drop on the title"); } }
        hold("v48 after the Drop", 10, 0); if (tl_on) { printf("  FAIL v48: the title after a Drop\n"); ++bad; }
        for (u32 k = 0; k < (u32)IL_PRESET_COUNT; ++k) {      // each factory preset loading on the empty instrument: the title until its first layer is in
            for (int i = 0; i < (int)MORES; ++i) mores[0][i] = IL_MORE_START[i];
            for (int i = 0; i < 5; ++i) params[0][i] = starts[i];
            lay_frames[0] = lay_frames[1] = 0; hold("v48 emptied for a preset", 12, 0);
            params[0][P_PRESET] = IL_PRESET[k].code; int n = 0, up = 0;
            while ((params[0][P_PRESET] || job.kind != JOB_NONE || !(lay_frames[0] || lay_frames[1])) && n < 400) { run_frame(); ++n; up += tl_on != 0; bad += diff_ref("v48 a preset loading"); }
            hold("v48 a preset loaded", 6, 1);
            if (n >= 400 || tl_on || !(lay_frames[0] || lay_frames[1])) { printf("  FAIL v48: preset %u (%d frames, title %u)\n", k, n, tl_on); ++bad; }
            printf("v48: preset %u loaded in %d frames, the title up for %d\n", k, n, up);
        }
    }
    // the first whole frame's cost
    Stat w = run_frame(1); bad += diff_ref("whole");
    printf("a frame drawn whole: %llu pixels, %u calls (v0.13 painted 50-67k pixels, 500-1,040 calls every frame)\n", w.px, w.calls);
    printf("%s: %ld pixels differ in all (frames %u)\n", bad ? "FAIL" : "ok", bad, fno);
    return bad ? 1 : 0;
}
