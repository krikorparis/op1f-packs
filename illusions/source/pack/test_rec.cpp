// test_rec.cpp (v0.42, 2026-12-24): sampling from EXT / MASTER on a computer, with the base's stand-ins (held_stubs.inc) and its
// paint code (as test_held.cpp). The stage (illusions_listen, its C here) is called with blocks as the audio thread would,
// the frame function between them. Checks: a recording gives the same codes as the same audio dropped (mono, and a stereo
// cut folded L + R, L, R, from MASTER), the key's down and up, the source click and its return to DROP, no Drop while
// recording, a ring that fills, a full region, a tap with nothing recorded, no recording during a Drop's import, the meter.
// Build: g++ -std=gnu++11 -O1 -DOP1F_HOST -I<of>/module -I. -include glue_prelude.h -c test_rec.cpp; the paint code as
// test_held.cpp; link both.
#include "held_stubs.inc"
unsigned long long g_puts;
static unsigned short pic[480 * 256];
extern "C" unsigned op1f_cards_calling() { return 1; }
extern "C" void* op1f_cards_canvas() { return pic; }
extern "C" int op1f_page_hold(const Op1fCard*, unsigned) { return 1; }
extern "C" const unsigned op1f_hold_1 = 1;
static unsigned fno, ms_now;
static int passed, failed;
static void check(int ok, const char* what) { if (ok) ++passed; else ++failed; printf("%s  %s\n", ok ? "ok  " : "FAIL", what); }
static void frame() {
    if (pending_ticket && --frames_until == 0) {
        buf[pending_slot] = lifted; buf_stereo[pending_slot] = lifted_stereo; buf_dropped[pending_slot] = (unsigned)(lifted.size() / (lifted_stereo + 1));
        buf_done[pending_slot] = (unsigned)pending_ticket; pending_ticket = 0;
    }
    read_budget = 256 << 10;
    Op1fFrameHeld f = {}; f.frame.bytes = (unsigned)sizeof(Op1fFrameHeld); f.frame.page = &op1f_card_illusions; f.frame.canvas = pic;
    f.frame.frame = fno; f.frame.ms = ms_now; f.held = 0; f.picture = 0;
    illusions_frame(&f.frame); ++fno; ms_now += 17;
}
static int key(unsigned k, unsigned what, int shift = 0, unsigned mine = 1) {
    Op1fInput e = {}; e.bytes = 40; e.what = what; e.key = k; e.mine = mine; e.shift = (unsigned)shift;
    e.thread = (k >= 13 && k <= 53) ? 0u : OP1F_KEY_THREAD; return illusions_input(&e);
}
static void click(unsigned k, int sh) { key(k, sh ? OP1F_DOWN_SHIFT : OP1F_DOWN, sh); key(k, OP1F_UP, sh); }
static int Lb[64], Rb[64];
static void block(const std::vector<short>& L, const std::vector<short>& R, size_t at) {   // one stage call, the audio at `at`
    for (int i = 0; i < 64; ++i) {
        const int l = at + i < L.size() ? L[at + i] : 0, r = at + i < R.size() ? R[at + i] : 0;
        Lb[i] = l * 65536 + (int)((at + i) * 7919u & 0xffffu);      // low bits the 16-bit clip does not have (dropped by >> 16)
        Rb[i] = r * 65536 + (int)((at + i) * 104729u & 0xffffu);
        il_host_input[2 * i] = Lb[i]; il_host_input[2 * i + 1] = Rb[i];
    }
    Op1fBlock b = {}; b.bytes = 36; b.point = OP1F_AT_MASTER_OUT; b.host = 2; b.frames = 64; b.left = Lb; b.right = Rb;
    illusions_listen(&b);
}
// the audio played through the stage while key k is held: 11 or 12 blocks a frame (735 samples), as 44,100 / 60
static void record(unsigned k, const std::vector<short>& L, const std::vector<short>& R) {
    check(key(k, OP1F_DOWN) == 1, "the held key's down is taken (it plays no note)");
    size_t at = 0; unsigned acc = 0;
    while (at < L.size()) { acc += 735; while (acc >= 64 && at < L.size()) { block(L, R, at); at += 64; acc -= 64; } frame(); }
    check(key(k, OP1F_UP) == 1, "its up is taken");
    for (int n = 0; n < 400 && rec_state != REC_IDLE; ++n) frame();
}
static std::vector<unsigned char> codes_of(unsigned slot, unsigned layer) {
    const unsigned char* d = (const unsigned char*)op1f_memory(0, 1) + (slot * 2 + layer) * 401408 + 44;
    return std::vector<unsigned char>(d, d + lay_frames[slot * 2 + layer]);
}
static void drop(const std::vector<short>& clip, unsigned stereo) {
    lifted = clip; lifted_stereo = stereo;
    key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP);
    for (int n = 0; n < 600 && (job.kind != JOB_NONE || drop_ticket); ++n) frame();
}
int main() {
    const int starts[8] = {64, 20, 7, 50, 95, 0, 0, 0};
    for (int s = 0; s < 8; ++s) {
        for (int i = 0; i < 8; ++i) params[s][i] = starts[i];
        for (int i = 0; i < (int)MORES; ++i) mores[s][i] = IL_MORE_START[i];
    }
    riding = 1u; illusions_shown(0, OP1F_SHOWN_UP);
    for (int i = 0; i < 4; ++i) frame();
    check(rec_ring != 0, "the ring is set once the working memory is there");
    // a mono clip, 700 blocks long
    std::vector<short> a, z; for (int i = 0; i < 64 * 700; ++i) { double t = i / 44100.0; a.push_back((short)(20000 * exp(-t * 1.5) * sin(t * 2 * M_PI * 196) + 3000 * sin(t * 2 * M_PI * 1500))); }
    params[0][P_RATE] = 129 - 34;
    drop(a, 0);
    const std::vector<unsigned char> dropped = codes_of(0, 0);
    const int id_drop = mores[0][M_ID1];
    check(dropped.size() > 29000, "the clip dropped into layer 1 (44,800 samples at 34 us: ~29,880 codes)");
    // the source click on SAMPLING
    click(CLICK_GREY, 0); frame();
    check(rec_source == REC_DROP, "MAIN: the grey click is not the source's");
    check(key(39, OP1F_DOWN) == 0 && rec_state == REC_IDLE, "MAIN: a key plays as always");
    click(CLICK_BLUE, 1); frame();
    check(loop_view == VIEW_SAMPLING && rec_source == REC_DROP, "SAMPLING opens on DROP");
    check(key(40, OP1F_DOWN) == 0 && rec_state == REC_IDLE, "SAMPLING with DROP: a key plays as always");
    click(CLICK_GREY, 0); frame(); check(rec_source == REC_EXT, "grey click: EXT");
    click(CLICK_GREY, 0); frame(); check(rec_source == REC_MASTER, "grey click: MASTER");
    click(CLICK_GREY, 0); frame(); check(rec_source == REC_DROP, "grey click: DROP again");
    click(CLICK_GREY, 0); frame();
    click(CLICK_BLUE, 1); frame(); check(loop_view == VIEW_NONE && rec_source == REC_DROP, "leaving SAMPLING puts the source back on DROP");
    click(CLICK_BLUE, 1); click(CLICK_GREY, 0); frame(); check(rec_source == REC_EXT, "SAMPLING again, EXT");
    // the meter: a full-scale input, then one 20 dB lower
    { std::vector<short> f(64 * 20, 32767), g(64 * 20, 3277); for (int n = 0; n < 4; ++n) { block(f, f, 0); frame(); }
      check(meter_db == 0, "meter: a full-scale input reads 0 dB");
      for (int n = 0; n < 30; ++n) { block(g, g, 0); frame(); }
      check(meter_db == -20, "meter: 3277 reads -20 dB (falling 1 dB a frame)"); }
    {   // v0.43: only the 24 note keys record; any other key goes on to the unit
        static const unsigned NOTE[24] = {39, 40, 41, 42, 28, 29, 30, 31, 48, 49, 50, 51, 52, 53, 13, 14, 15, 32, 22, 23, 24, 25, 26, 27};
        int others = 0;
        for (unsigned k = 0; k < 66; ++k) {
            int is_note = 0; for (int i = 0; i < 24; ++i) is_note |= NOTE[i] == k;
            if (is_note || k == KEY_DROP || (k >= 54 && k <= 57)) continue;
            if (key(k, OP1F_DOWN) != 0 || rec_state != REC_IDLE) ++others;
        }
        check(others == 0, "v0.43: a key not among the 24 note keys does not record (and is not taken)");
        int notes = 0;
        for (int i = 0; i < 24; ++i) { if (key(NOTE[i], OP1F_DOWN) == 1 && rec_state == REC_ON) ++notes; key(NOTE[i], OP1F_UP); for (int n = 0; n < 50 && rec_state != REC_IDLE; ++n) frame(); }
        check(notes == 24, "v0.43: each of the 24 note keys records");
        for (int n = 0; n < 200; ++n) frame();
    }
    // EXT, mono: the same codes as the same clip dropped
    record(30, a, a);
    const std::vector<unsigned char> rec1 = codes_of(0, 0);
    check(rec1.size() == dropped.size(), "EXT: as many codes as the drop");
    check(rec1 == dropped, "EXT: the same codes as the same audio dropped");
    check(rec_loud >= 19000 && rec_loud <= 23500, "v0.45: the recording's level kept for its log line (the clip's peak)");
    check(mores[0][M_ID1] != id_drop && mores[0][M_ID1] > 0 && mores[0][M_KIND1] == 1, "EXT: the sound's layer 1 is the recording's new file");
    { char nm[16]; ill_name(nm, (u32)mores[0][M_ID1]); check(files.count(nm) == 1 && files[nm].size() == wav_bytes((u32)rec1.size()), "EXT: kept as a temporary WAV file, as a Drop's"); }
    check(quiet[0] == 0 && rec_state == REC_IDLE && job.kind == JOB_NONE, "EXT: done, the sound plays again");
    check(rec_source == REC_EXT && loop_view == VIEW_SAMPLING, "EXT: still on SAMPLING with EXT");
    // MASTER, a stereo cut folded L + R, L, R (STEREO CUT), against the same cut dropped
    { std::vector<short> L, R, st; for (int i = 0; i < 64 * 400; ++i) { double t = i / 44100.0; L.push_back((short)(15000 * sin(t * 2 * M_PI * 220))); R.push_back((short)(9000 * sin(t * 2 * M_PI * 331) + 4000)); st.push_back(L.back()); st.push_back(R.back()); }
      static const char* NAME[3] = {"MASTER, l+r: the same codes as the stereo cut dropped", "MASTER, l: the same codes as the stereo cut dropped", "MASTER, r: the same codes as the stereo cut dropped"};
      for (int fold = 0; fold < 3; ++fold) {
          mores[0][M_FOLD] = fold;
          click(CLICK_RED, 0); frame();                       // layer 2 this time
          drop(st, 1); const std::vector<unsigned char> d2 = codes_of(0, 1);
          while (rec_source != REC_MASTER) { click(CLICK_GREY, 0); frame(); }
          record(41, L, R); const std::vector<unsigned char> r2 = codes_of(0, 1);
          check(d2.size() > 10000 && r2 == d2, NAME[fold]);
          click(CLICK_RED, 0); frame();
      }
      mores[0][M_FOLD] = 0; }
    // keys while recording, the Drop refused, the page left during a recording
    {   while (rec_source != REC_EXT) { click(CLICK_GREY, 0); frame(); }
        check(key(25, OP1F_DOWN) == 1 && rec_state == REC_ON, "a recording starts on the key's down");
        for (int n = 0; n < 20; ++n) { block(a, a, 64 * n); } frame();
        check(key(27, OP1F_DOWN) == 1, "another key during the recording: taken (ignored)");
        check(key(KEY_DROP, OP1F_DOWN) == 1 && drop_asked == 0 && !(took_down & 0x100u), "Drop during the recording: taken, nothing asked");
        key(KEY_DROP, OP1F_UP);
        check(key(27, OP1F_UP) == 1 && rec_state == REC_ON, "the other key's up: taken, the recording goes on");
        click(CLICK_GREY, 0); check(rec_source == REC_EXT, "the source does not turn while recording");
        click(CLICK_BLUE, 1); frame(); check(loop_view == VIEW_NONE && rec_state == REC_ON && rec_source == REC_EXT, "SAMPLING left during the recording: it goes on");
        for (int n = 20; n < 40; ++n) { block(a, a, 64 * n); } frame();
        illusions_shown(0, 0);                                // the page gone too: the up still comes (mine 0)
        check(key(25, OP1F_UP, 0, 0) == 1 && rec_state == REC_STOP, "the held key's up stops it, the page gone");
        for (int n = 0; n < 50 && rec_state != REC_IDLE; ++n) frame();
        printf("  (40 blocks: %u codes)\n", lay_frames[0]);
        check(rec_state == REC_IDLE && lay_frames[0] > 1690 && lay_frames[0] < 1730, "kept: 40 blocks at 34 us (2,560 samples x 22.68 / 34: ~1,707 codes)");
        illusions_shown(0, OP1F_SHOWN_UP); frame(); check(rec_source == REC_DROP, "after it, off SAMPLING: DROP");
        check(key(25, OP1F_UP) == 0, "an up whose down was not taken is not taken");
    }
    // a ring that fills (the frame not running), then a full region (SAMPLE RATE's fastest, 13 s held)
    {   click(CLICK_BLUE, 1); click(CLICK_GREY, 0); frame();
        key(48, OP1F_DOWN);
        for (int n = 0; n < 300; ++n) block(a, a, 64 * (n % 600));
        check(rec_over == 1 && rec_state == REC_STOP, "the ring full: stopped there, marked");
        check(rec_wr <= (u32)RING, "the ring never overwritten");
        for (int n = 0; n < 60 && rec_state != REC_IDLE; ++n) frame();
        check(rec_state == REC_IDLE && lay_frames[0] > 0, "the part taken is kept");
        check(key(48, OP1F_UP) == 1, "its key's up still taken");
        params[0][P_RATE] = 99;                               // 30 us: 400,128 codes = 12.0 s
        std::vector<short> lng(44100 * 13); for (size_t i = 0; i < lng.size(); ++i) lng[i] = (short)(12000 * sin(i * 0.031));
        key(49, OP1F_DOWN);
        size_t at = 0; unsigned acc = 0;
        while (at < lng.size()) { acc += 735; while (acc >= 64 && at < lng.size()) { block(lng, lng, at); at += 64; acc -= 64; } frame(); }
        check(rec_state != REC_ON, "a full region stops the recording, the key still held");
        for (int n = 0; n < 60 && rec_state != REC_IDLE; ++n) frame();
        check(lay_frames[0] == (u32)CODES_MOST, "the layer holds the region's 400,128 codes");
        check(key(49, OP1F_UP) == 1 && rec_state == REC_IDLE, "the key's up after it: taken, nothing more");
        params[0][P_RATE] = 129 - 34;
    }
    // a tap with nothing recorded: the sound's own layer comes back
    {   const u32 before = lay_frames[0]; const int id = mores[0][M_ID1];
        key(50, OP1F_DOWN); key(50, OP1F_UP);
        for (int n = 0; n < 200 && (rec_state != REC_IDLE || lay_frames[0] != before); ++n) frame();
        printf("  (tap: id %d -> %d, frames %u -> %u, state %u, job %u)\n", id, mores[0][M_ID1], before, lay_frames[0], rec_state, job.kind);
        check(mores[0][M_ID1] == id && lay_frames[0] == before, "a tap with no block: not kept, the layer as it was (reloaded)");
    }
    // no recording while a Drop's import runs
    {   lifted = a; lifted_stereo = 0; key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP);
        int n = 0; while (job.kind != JOB_FEED && n < 20) { frame(); ++n; }
        check(job.kind == JOB_FEED && importing == 1, "a Drop's import under way");
        check(key(51, OP1F_DOWN) == 0 && rec_state == REC_IDLE, "no recording during it (the key plays)");
        for (n = 0; n < 200 && job.kind != JOB_NONE; ++n) frame();
        check(importing == 0, "after it, recordings again");
    }
    printf("all %s (%d passed, %d failed)\n", failed ? "NOT passed" : "passed", passed, failed);
    return failed ? 1 : 0;
}
