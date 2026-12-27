// test_guard.cpp (v0.53): il2_guard.h in this pack, against a model of the unit's saves (computer only). From Illusions2/opt/tests/test_guard.cpp.
// The model: the unit's naming (the firmware's loop: the first DAY#NN with no .raw), its write over what is there, its disk mode (the .raw of presets that are no
// sampler's removed). Random days: saves with illusions and with others, disk modes, renames, deletes, restarts. Added here: the layer files at a save.
//   g++ -std=gnu++11 -O1 -DOP1F_HOST -I<open-field>/module -include glue_prelude.h test_guard.cpp && ./a.out | grep -v '^  log'
#define main glue_main
#include "glue_test.cpp"
#undef main
#undef CHECK
static int gfails, gpasses;
#define CHECK(c, ...) do { if (c) { ++gpasses; printf("ok    "); } else { ++gfails; printf("FAIL  "); } printf(__VA_ARGS__); printf("\n"); } while (0)
static void frames(int n) { for (int i = 0; i < n; ++i) frame(); }
static int day = 360; static long lost, lost_other, saves, disks, starts_n;
static const char OWN[] = "illusions";
static std::string dn(int n) { char t[24]; snprintf(t, sizeof t, "2026-%03i#%02i", day, n); return t; }
static const std::string RAW = "user/audio/preset_synth/snapshot/", JS = "user/synth_presets/snapshot/", LIST = "2/guard_names.txt";
static void tell_saved() { illusions_changed(OP1F_KEEP_SYNTH, 0, OP1F_KEPT_SAVED); }
static std::string unit_save(const char* engine) {
    for (int n = 1; n < 100; ++n) { const std::string r = RAW + dn(n) + ".raw"; if (unit_fs.count(r)) continue;
        snprintf(gd_host_path, sizeof gd_host_path, "%s", r.c_str()); unit_fs[r] = strcmp(engine, "sampler") ? "" : "audio";
        const std::string j = JS + dn(n) + ".json"; auto i = unit_fs.find(j); if (i != unit_fs.end()) { if (i->second == OWN) ++lost; else ++lost_other; }
        unit_fs[j] = engine; ++saves; riding = !strcmp(engine, OWN); tell_saved(); frames(1); return dn(n); }
    return "";
}
static void disk(int rest = 130) { test_disk = 1; for (auto i = unit_fs.begin(); i != unit_fs.end();) { const std::string k = i->first; if (!k.compare(0, RAW.size(), RAW)) { const std::string nm = k.substr(RAW.size(), k.size() - RAW.size() - 4); auto j = unit_fs.find(JS + nm + ".json"); if (j != unit_fs.end() && j->second != "sampler") { i = unit_fs.erase(i); continue; } } ++i; } frames(3); test_disk = 0; frames(rest); ++disks; }
static void restart(int off_in_disk) { if (off_in_disk) disk(0); memset(&gd, 0, sizeof gd); fl_scanned = 0; fl_start_seen = 1; frames(130); ++starts_n; }
static std::vector<std::string> list_now() { std::vector<std::string> v; for (auto& k : unit_fs) if (!k.first.compare(0, JS.size(), JS)) v.push_back(k.first.substr(JS.size(), k.first.size() - JS.size() - 5)); return v; }
static void renamed(const std::string& a, const std::string& b) { unit_fs[JS + b + ".json"] = unit_fs[JS + a + ".json"]; unit_fs.erase(JS + a + ".json"); if (unit_fs.count(RAW + a + ".raw")) { unit_fs[RAW + b + ".raw"] = unit_fs[RAW + a + ".raw"]; unit_fs.erase(RAW + a + ".raw"); } }
static int raws() { int n = 0; for (auto& q : unit_fs) n += !q.first.compare(0, RAW.size(), RAW); return n; }
static void settle() { int n = 0; while ((job.kind != JOB_NONE || drop_ticket) && n < 3000) { frame(); ++n; } frames(3); }
int main() {
    riding = 1; test_screen = 77; frames(3); illusions_changed(OP1F_KEEP_SYNTH, 0, OP1F_KEPT_START); frames(700);
    CHECK(pool && fl_scanned && gd.state == 1 && log_text.find("illusions: guard on") != std::string::npos, "the start: the folders read, the guard on");
    // Krikor's day, 2026-12-26, with illusions in the place of Illusions2: without, then with the guard
    for (int with = 0; with < 2; ++with) { unit_fs.clear(); files.erase(LIST); memset(&gd, 0, sizeof gd); gd_host_other = !with; lost = lost_other = 0; restart(0);
        unit_save("sampler"); const std::string a = unit_save(OWN); disk(); const std::string b = unit_save(OWN); disk(); restart(0); const std::string c = unit_save(OWN), d = unit_save("illusionsdrums"), e = unit_save(OWN); disk();
        printf("  %s: illusions %s, %s, %s; IllusionsDrums %s; illusions %s\n", with ? "guard" : "none ", a.c_str(), b.c_str(), c.c_str(), d.c_str(), e.c_str());
        if (!with) CHECK(lost == 2 && a == "2026-360#02" && b == a && c == a && e == "2026-360#04" && list_now().size() == 4, "without the guard: 2 presets lost, #02 given 3 times, 4 left of 6"); else CHECK(lost == 0 && lost_other == 0 && list_now().size() == 6, "with the guard: none lost, 6 presets of 6"); }
    CHECK(files.count(LIST), "the list is in illusionstemp:"); printf("%s", std::string(files[LIST].begin(), files[LIST].end()).c_str());
    { log_text.clear(); const std::string x = unit_save(OWN); renamed(x, "my sound"); disk(); CHECK(log_text.find("is gone") != std::string::npos && !unit_fs.count(RAW + x + ".raw"), "a preset renamed: no marker left behind"); CHECK(unit_save("illusions2") == x, "its number is given again"); }
    { const std::string x = unit_save(OWN); restart(1); CHECK(unit_fs.count(RAW + x + ".raw"), "switched off in disk mode: the marker is back at the next start"); }
    { memset(&gd, 0, sizeof gd); auto was = unit_fs; gd_host_other = 1; restart(0); unit_save(OWN); disk(); gd_host_other = 0; CHECK(gd.state == 2 && log_text.find("guard OFF") != std::string::npos, "other code at the places: the guard stays off and says so"); memset(&gd, 0, sizeof gd); unit_fs = was; }
    { restart(0); auto was = unit_fs; riding = 1; const u32 h2 = gd.has[2], h0 = gd.has[0]; const char* bad[3] = {"user/audio/preset_synth/snapshot/2026-360#77.raw", "garbage", "user/audio/preset_synth/snapshot/2026-360-1234567#02.raw"};
      for (int i = 0; i < 3; ++i) { snprintf(gd_host_path, sizeof gd_host_path, "%s", bad[i]); tell_saved(); frames(3); }
      CHECK(gd.has[2] == h2 && gd.has[0] == h0 && was == unit_fs, "a tape's save, a text that is no preset's: nothing noted, nothing made"); }
    // this pack's own files: a Drop, the save (its temporary file moves), the disk mode, a second Drop and save; the names and the layer files are all there
    { ++day; unit_fs.clear(); riding = 1; illusions_shown(0, OP1F_SHOWN_UP); std::string n[2]; int id[2];
      for (int k = 0; k < 2; ++k) { lifted.clear(); for (int i = 0; i < 9000 + 1000 * k; ++i) lifted.push_back((short)(15000 * sin(i * (0.05 + 0.03 * k)))); lifted_stereo = 0; drop_target = 0; key(KEY_DROP, OP1F_DOWN); key(KEY_DROP, OP1F_UP); settle();
          id[k] = mores[0][M_ID1]; n[k] = unit_save(OWN); frames(5); if (!k) { disk(2); settle(); frames(130); } }
      char f[2][16]; ill_name(f[0], (u32)id[0]); ill_name(f[1], (u32)id[1]);
      CHECK(id[0] != id[1] && n[0] == dn(1) && n[1] == dn(2), "a Drop saved, disk mode, another Drop saved: %s with %s, %s with %s", n[0].c_str(), f[0], n[1].c_str(), f[1]);
      CHECK(!files.count(fk(FOLDER_TEMP, f[0])) && !files.count(fk(FOLDER_TEMP, f[1])) && (files.count(fk(0, f[0])) || files.count(fk(1, f[0]))) && (files.count(fk(0, f[1])) || files.count(fk(1, f[1]))), "both layer files moved out of illusionstemp and kept"); }
    srand(11); lost = lost_other = saves = disks = starts_n = 0; int over = 0; static const char* E[4] = {OWN, "illusions2", "illusionsdrums", "sampler"};
    for (int d = 0; d < 300; ++d) { ++day; unit_fs.clear(); log_text.clear();
        for (int k = 0; k < 40; ++k) { const int a = rand() % 10; if (a < 5) unit_save(E[rand() % 4]); else if (a < 7) disk(); else if (a == 7) restart(rand() & 1);
            else { auto v = list_now(); if (v.size()) { const std::string x = v[rand() % v.size()]; if (a == 8) { char t[24]; snprintf(t, sizeof t, "name %d", k); renamed(x, t); } else { unit_fs.erase(JS + x + ".json"); unit_fs.erase(RAW + x + ".raw"); } } } }
        disk(); for (auto& q : unit_fs) if (!q.first.compare(0, RAW.size(), RAW)) { const std::string nm = q.first.substr(RAW.size(), q.first.size() - RAW.size() - 4); if (!unit_fs.count(JS + nm + ".json")) ++over; } }
    CHECK(lost == 0 && lost_other > 0, "300 random days, %ld saves, %ld disk modes, %ld starts: %ld illusions presets written over (%ld of the others, which this pack does not guard)", saves, disks, starts_n, lost, lost_other); CHECK(over == 0, "no marker without its preset");
    // the most: 99 names, then a save during the frames that put them back
    unit_fs.clear(); ++day; for (int i = 0; i < 99; ++i) unit_save(OWN); frames(3); disk(0); CHECK(raws() == 0, "99 presets of a day, the disk mode: 0 markers"); frames(102); CHECK(raws() == 99, "99 markers back within 102 frames");
    printf("test_guard: %d ok, %d failed\n", gpasses, gfails); return gfails != 0;
}
