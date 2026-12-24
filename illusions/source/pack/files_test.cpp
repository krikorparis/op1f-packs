// files_test.cpp (v0.40, v0.41): the layer files' life through illusions_changed and the frame (computer only).
//   g++ -std=gnu++11 -O1 -DOP1F_HOST -I<open-field>/module -include glue_prelude.h files_test.cpp && ./a.out
#define main glue_main
#include "glue_test.cpp"
#undef main
static int ffails, fpasses;
#define T(c, ...) do { if (c) { ++fpasses; printf("ok    "); } else { ++ffails; printf("FAIL  "); } printf(__VA_ARGS__); printf("\n"); } while (0)
static void frames(int n) { for (int i = 0; i < n; ++i) frame(); }
static void told(unsigned slot, unsigned how) { illusions_changed(OP1F_KEEP_SYNTH, slot, how); }
static void settle() { int n = 0; while ((job.kind != JOB_NONE || drop_ticket) && n < 3000) { frame(); ++n; } frames(3); }
static int count_in(unsigned f) { int n = 0; const std::string pre = std::to_string(f) + "/"; for (auto& kv : files) if (kv.first.compare(0, pre.size(), pre) == 0) ++n; return n; }
static std::string nm(u32 n) { char t[16]; ill_name(t, n); return t; }
static void drop_into(unsigned slot, unsigned layer, int frames_n, double f0) {
    lifted.clear(); for (int i = 0; i < frames_n; ++i) lifted.push_back((short)(15000 * sin(i * f0))); lifted_stereo = 0;
    illusions_shown(slot, OP1F_SHOWN_UP); drop_target = layer;
    key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP); settle();
}
int main() {
    // a unit with 70 old files in "illusions" (folder 1 shows 64 of them) and an old sound's layer 0abc.ilm
    for (int i = 0; i < 70; ++i) { char t[16]; snprintf(t, sizeof t, "%04x.ilm", 0x100 + i); files[fk(0, t)] = std::vector<unsigned char>(20, 128); }
    std::vector<unsigned char> old(16 + 3000, 0); memcpy(old.data(), "ILM1", 4); old[4] = 3000 & 255; old[5] = 3000 >> 8; old[9] = 34;
    for (int i = 0; i < 3000; ++i) old[16 + i] = (unsigned char)(128 + 100 * sin(i * 0.1));
    files[fk(0, "0abc.ilm")] = old;
    riding = 0x03u; test_screen = 77;
    frames(3);
    T(fl_scanned && fl_count[0] == 71 && temps_n == 0, "the folders read at the first frames: illusions 71 files, no temporary");
    told(0, OP1F_KEPT_START); told(1, OP1F_KEPT_START); frames(2);
    T(fl_start_seen, "the start's reports seen");
    // 1. a drop: a temporary file in illusionstemp, kind 1
    drop_into(0, 0, 8000, 0.05);
    const u32 d1 = (u32)mores[0][M_ID1];
    T(mores[0][M_KIND1] == 1 && files.count(fk(FOLDER_TEMP, nm(d1).c_str())) && temps_has(d1), "a drop: illusionstemp/%s, kind 1, temporary", nm(d1).c_str());
    T(d1 == 1u, "numbers in drop order: the first is ill_00001 (%u)", d1);
    frames(2);
    T(files.count(fk(FOLDER_TEMP, "temp_list.txt")) && std::string(files[fk(FOLDER_TEMP, "temp_list.txt")].begin(), files[fk(FOLDER_TEMP, "temp_list.txt")].end()).find("ill_00001.wav used by synth 1") != std::string::npos,
      "temp_list.txt names it, used by synth 1");
    // 2. the save of slot 1: the file moves into illusions_2 (illusions shows 64 already), same number, slot unchanged
    told(0, OP1F_KEPT_SAVED); frames(3);
    T(!files.count(fk(FOLDER_TEMP, nm(d1).c_str())) && files.count(fk(1, nm(d1).c_str())) && mores[0][M_ID1] == (int)d1 && !temps_has(d1),
      "save: %s moved into illusions_2 (illusions shows 64), the sound unchanged, no longer temporary", nm(d1).c_str());
    { u32 fr = 0, st = 0; const auto& b = files[fk(1, nm(d1).c_str())]; T(wav_parse(b.data(), (u32)b.size(), &fr, &st) && fr == lay_frames[0] && memcmp(b.data() + HEAD, region(0, 0) + HEAD, fr) == 0, "the kept file is the layer's WAV (%u frames at %u us)", fr, st); }
    // 3. a restart: the kept file is found in illusions_2
    for (int i = 0; i < 16; ++i) { lay_frames[i] = 0; have[i].valid = 0; }
    settle();
    T(lay_frames[0] > 0, "after a restart the kept file is read back from illusions_2 (%u frames)", (unsigned)lay_frames[0]);
    // 4. browsing: loads while the list (screen 45) is shown copy nothing; the slot's unsaved drop is erased at once
    drop_into(0, 1, 5000, 0.11);
    const u32 d2 = (u32)mores[0][M_ID2];
    T(temps_has(d2), "a drop into layer 2: illusionstemp/%s, temporary", nm(d2).c_str());
    test_screen = 45;
    mores[0][M_ID1] = 0xabc; mores[0][M_KIND1] = 0; mores[0][M_ID2] = (int)d1; mores[0][M_KIND2] = 1;   // the previewed sound: old 0abc.ilm + the kept file
    told(0, OP1F_KEPT_LOADED); settle(); frames(5);
    T(!files.count(fk(FOLDER_TEMP, nm(d2).c_str())) && !temps_has(d2), "a preview (list shown): the slot's unsaved drop %s erased at once", nm(d2).c_str());
    T(mores[0][M_ID1] == 0xabc && mores[0][M_ID2] == (int)d1 && temps_n == 0, "while the list is shown nothing is copied");
    T(lay_frames[0] == 3000 && region(0, 0)[0] == 'R' && memcmp(region(0, 0) + HEAD, old.data() + 16, 3000) == 0, "the old .ilm read with its codes at HEAD, its header now a WAV's");
    // 5. the list closed: the sound stays: both layers copied, the slot pointed at the copies, the originals untouched
    const size_t ilm_before = files[fk(0, "0abc.ilm")].size(); const auto kept_before = files[fk(1, nm(d1).c_str())];
    test_screen = 77; frames(4);
    const u32 c1 = (u32)mores[0][M_ID1], c2 = (u32)mores[0][M_ID2];
    T(mores[0][M_KIND1] == 1 && mores[0][M_KIND2] == 1 && temps_has(c1) && temps_has(c2) && c1 != 0xabc && c2 != d1, "list closed: layers copied as illusionstemp/%s and %s, kind 1, temporary", nm(c1).c_str(), nm(c2).c_str());
    T(files[fk(0, "0abc.ilm")].size() == ilm_before && files[fk(1, nm(d1).c_str())] == kept_before, "the originals untouched (0abc.ilm, %s)", nm(d1).c_str());
    { const auto& b = files[fk(FOLDER_TEMP, nm(c1).c_str())]; T(b.size() == wav_bytes(3000) && memcmp(b.data() + HEAD, old.data() + 16, 3000) == 0, "the copy of 0abc.ilm is a WAV of its codes"); }
    T(job.kind == JOB_NONE && lay_frames[0] == 3000, "no reload after the copy (the region already holds it)");
    // 6. a second slot with an unsaved drop; then a load on slot 1: slot 1's copies erased, slot 2's drop kept
    drop_into(1, 0, 4000, 0.07);
    const u32 e1 = (u32)mores[1][M_ID1];
    test_screen = 45; mores[0][M_ID1] = 0; mores[0][M_KIND1] = 0; mores[0][M_ID2] = 0; mores[0][M_KIND2] = 0;
    told(0, OP1F_KEPT_LOADED); frames(4);
    T(!temps_has(c1) && !temps_has(c2) && !files.count(fk(FOLDER_TEMP, nm(c1).c_str())) && temps_has(e1), "a load on synth 1: its unsaved copies erased; synth 2's unsaved drop %s kept", nm(e1).c_str());
    test_screen = 77; frames(4);
    T(temps_n == 1, "the empty sound left in place: nothing to copy (%u temporary)", temps_n);
    // 7. synth 2 moved to another engine: its drop erased
    riding = 0x01u; told(1, OP1F_KEPT_ENGINE); frames(4);
    T(!temps_has(e1) && !files.count(fk(FOLDER_TEMP, nm(e1).c_str())), "synth 2 moved to another engine: its unsaved drop %s erased", nm(e1).c_str());
    riding = 0x03u;
    // 8. a save of a slot not riding illusions: nothing moved
    riding = 0x01u; drop_into(0, 0, 3000, 0.09); const u32 g1 = (u32)mores[0][M_ID1];
    told(1, OP1F_KEPT_SAVED); frames(3);
    T(temps_has(g1), "a save of synth 2 (another engine): synth 1's unsaved drop stays temporary");
    // 9. disk mode: no file work; after it, the folders read again (a file deleted on the computer)
    test_disk = 1; told(0, OP1F_KEPT_SAVED); frames(4);
    T(temps_has(g1) && files.count(fk(FOLDER_TEMP, nm(g1).c_str())), "in disk mode a save moves nothing yet");
    files.erase(fk(0, "0100.ilm"));
    test_disk = 0; frames(6);
    T(fl_count[0] == 70 && !temps_has(g1) && files.count(fk(1, nm(g1).c_str())), "disk mode closed: folders read again (illusions 70), the pending save done: %s in illusions_2", nm(g1).c_str());
    // 10. a factory sound loaded: given, then copied from the pack's table once the list is closed
    { const IlPreset* pr = &IL_PRESET[0]; test_screen = 45;
      for (int i = 0; i < (int)MORES; ++i) mores[0][i] = IL_MORE_START[i];
      params[0][P_PRESET] = pr->code; told(0, OP1F_KEPT_LOADED);
      int n = 0; while ((params[0][P_PRESET] || job.kind != JOB_NONE) && n < 200) { frame(); ++n; }
      T(mores[0][M_ID1] == pr->more[M_ID1] && temps_n == 0, "factory '%s' previewed: given from the pack, nothing copied while the list is shown", pr->name);
      test_screen = 77; frames(4);
      const u32 f1 = (u32)mores[0][M_ID1];
      T(mores[0][M_KIND1] == 1 && temps_has(f1) && files[fk(FOLDER_TEMP, nm(f1).c_str())].size() == preset_file((u32)pr->more[M_ID1])->bytes,
        "list closed: its layer copied as illusionstemp/%s (%u bytes = the pack's WAV)", nm(f1).c_str(), (unsigned)files[fk(FOLDER_TEMP, nm(f1).c_str())].size());
      T(memcmp(files[fk(FOLDER_TEMP, nm(f1).c_str())].data(), preset_file((u32)pr->more[M_ID1])->data, preset_file((u32)pr->more[M_ID1])->bytes) == 0, "the copy is the factory layer's WAV to the byte");
      char fl[64]; snprintf(fl, sizeof fl, "factory layer %04x (in the pack) copied as", (unsigned)pr->more[M_ID1]);
      T(log_text.find(fl) != std::string::npos, "v0.41: the log line names it '%s'", fl); }
    // 11. v0.41: two layer folders: illusions and illusions_2 both show 64 -> the save goes into illusions_2 past 64
    for (int i = 0; i < 70; ++i) { char t[16]; snprintf(t, sizeof t, "x%03d.ilm", i); files[fk(1, t)] = std::vector<unsigned char>(4, 0); }
    test_disk = 1; frames(1); test_disk = 0; frames(3);
    log_text.clear(); told(0, OP1F_KEPT_SAVED); frames(4);
    const u32 f1 = (u32)mores[0][M_ID1];
    T(files.count(fk(1, nm(f1).c_str())) && !temps_has(f1) && log_text.find("both hold 64 files or more") != std::string::npos,
      "both folders show 64: the save goes into illusions_2 past 64 (%s), with a log line", nm(f1).c_str());
    T(FOLDERS == 3 && FOLDER_TEMP == 2 && LAYER_FOLDERS == 2, "v0.41: three folders: illusions, illusions_2, illusionstemp");
    // 12. numbers: never one a file has (the highest + 1, across folders)
    files[fk(1, nm(ill_max + 1).c_str())] = std::vector<unsigned char>(4, 0); const u32 taken = ill_max + 1;
    drop_into(0, 1, 2000, 0.2);
    T((u32)mores[0][M_ID2] == taken + 1, "a number another folder has is skipped (%s taken, the drop is %s)", nm(taken).c_str(), nm((u32)mores[0][M_ID2]).c_str());
    // 13. the start with a temporary file no sound uses: erased; one a slot uses: kept
    files[fk(FOLDER_TEMP, nm(40000).c_str())] = std::vector<unsigned char>(wav_bytes(10), 128);
    fl_scanned = 0; told(0, OP1F_KEPT_START); frames(4);
    T(!files.count(fk(FOLDER_TEMP, nm(40000).c_str())) && temps_has((u32)mores[0][M_ID2]), "at the start: a temporary file no sound uses erased, the slot's unsaved drop kept");
    // 14. v0.41: a number is never given twice: a temporary file erased, then a restart: the next number is after it
    { drop_into(0, 0, 1500, 0.3); const u32 a = (u32)mores[0][M_ID1];
      mores[0][M_ID1] = 0; mores[0][M_KIND1] = 0; told(0, OP1F_KEPT_LOADED); frames(6);
      T(!files.count(fk(FOLDER_TEMP, nm(a).c_str())), "an unused temporary file erased (%s)", nm(a).c_str());
      const u32 last = ill_max;                           // a, or the copy the load made of the slot's other layer after it
      const std::string lt(files[fk(FOLDER_TEMP, "temp_list.txt")].begin(), files[fk(FOLDER_TEMP, "temp_list.txt")].end());
      char want[48]; snprintf(want, sizeof want, "last number given: %05u", last);
      T(lt.find(want) != std::string::npos, "temp_list.txt keeps '%s'", want);
      // a restart: the statics as the unit starts them, the files kept
      ill_max = 0; fl_scanned = 0; told(0, OP1F_KEPT_START); frames(4);
      T(ill_max == last && last >= a, "after a restart the last number given is read back (%u)", ill_max);
      drop_into(0, 0, 1500, 0.31);
      T((u32)mores[0][M_ID1] == last + 1u && !has_file(nm(a)), "the next drop is %s: %s (erased) is not given again", nm((u32)mores[0][M_ID1]).c_str(), nm(a).c_str());
      // temp_list.txt deleted on the computer: the highest on the disk is the floor
      files.erase(fk(FOLDER_TEMP, "temp_list.txt")); ill_max = 0; fl_scanned = 0; frames(4);
      T(ill_max >= last + 1u, "temp_list.txt gone: numbering goes on after the highest file on the disk (%u)", ill_max); }
    // 14b. the highest number given is erased, then a restart: it is not given again (v0.40 gave it again)
    { mores[0][M_ID1] = mores[0][M_ID2] = 0; mores[0][M_KIND1] = mores[0][M_KIND2] = 0; mores[1][M_ID1] = mores[1][M_ID2] = 0;
      told(0, OP1F_KEPT_LOADED); frames(6);
      drop_into(0, 0, 1500, 0.32); const u32 top = (u32)mores[0][M_ID1];
      mores[0][M_ID1] = 0; mores[0][M_KIND1] = 0; told(0, OP1F_KEPT_LOADED); frames(6);
      u32 highest_on_disk = 0; for (const auto& kv : files) { const size_t sl = kv.first.find('/'); const int k = ill_number(kv.first.c_str() + sl + 1); if (k > 0 && (u32)k > highest_on_disk) highest_on_disk = (u32)k; }
      T(!has_file(nm(top)) && highest_on_disk < top, "%s (the highest given) erased: the highest on the disk is now %u", nm(top).c_str(), highest_on_disk);
      ill_max = 0; fl_scanned = 0; told(0, OP1F_KEPT_START); frames(4);
      drop_into(0, 0, 1500, 0.33);
      T((u32)mores[0][M_ID1] == top + 1u, "after a restart the next drop is %s, not %s again", nm((u32)mores[0][M_ID1]).c_str(), nm(top).c_str()); }
    // 15. v0.41: illusions_2/READ_ME_file_count.txt: the real counts, written again after disk mode, and again if deleted
    { const auto it = files.find(fk(1, "READ_ME_file_count.txt"));
      T(it != files.end(), "illusions_2/READ_ME_file_count.txt is there");
      const std::string t(it->second.begin(), it->second.end());
      char l0[80], l1[80]; snprintf(l0, sizeof l0, "illusions   : %d file(s) on the unit, %d of them", count_in(0), count_in(0) > 64 ? count_in(0) - 64 : 0);
      snprintf(l1, sizeof l1, "illusions_2 : %d file(s) on the unit (this note included), %d of them", count_in(1), count_in(1) > 64 ? count_in(1) - 64 : 0);
      T(t.find(l0) != std::string::npos && t.find(l1) != std::string::npos, "its counts are the folders' real ones (%d, %d)", count_in(0), count_in(1));
      T(t.find("first 64 files") != std::string::npos && t.find("unmount and mount again") != std::string::npos && t.find("no longer played") != std::string::npos,
        "it tells the 64 shown, how to see the others, and that a removed file is no longer played");
      files.erase(fk(1, "READ_ME_file_count.txt")); for (int i = 0; i < 5; ++i) files.erase(fk(1, (std::string("x00") + char('0' + i) + ".ilm").c_str()));
      test_disk = 1; frames(1); test_disk = 0; frames(6);
      const auto it2 = files.find(fk(1, "READ_ME_file_count.txt"));
      T(it2 != files.end() && fl_count[1] == (u32)count_in(1), "deleted on the computer: written again after disk mode, count %u = the folder's %d", fl_count[1], count_in(1)); }
    // 16. v0.41: the log names a factory layer as one
    T(log_text.find("ffc") == std::string::npos || log_text.find("ffc1.ilm") == std::string::npos, "no factory layer named as an old .ilm");
    printf("%s (%d passed, %d failed)\n", ffails ? "FAILED" : "all passed", fpasses, ffails);
    return ffails ? 1 : 0;
}
