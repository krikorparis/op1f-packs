// il2_guard.h (from Illusions2 v0.4, il2_guard.h, which works on Krikor's unit; in Illusions since v0.53, 2026-12-27): the names of this engine's saved presets kept taken.
// Against Illusions2's file: the pack's name in the log lines, in the list's first line and in these comments; v0.54: gd_code_ok compares checksums, not the firmware's bytes.
// The unit (OS 1.7.3) names a preset it saves DATE#NN, NN = the first of 01..99 with no file user/audio/preset_synth/snapshot/DATE#NN.raw. It looks at that
// .raw only. The disk mode removes the .raw of every preset that is not a sampler's or a drum kit's (a pack engine's is a "dsynth"), the preset itself stays; so
// the next save of the same day was given the same name and wrote over it (Illusions2/PROGRESS.md (ap)..(aw), GUARD_FOR_OTHER_PACKS.md).
// The guard: each save's name is noted; after the disk mode, and at the start, a noted name whose preset is still there and whose .raw is gone gets its .raw
// again: an empty file, as the unit's own save makes it. A name whose preset is gone (renamed, deleted) is noted no more: the unit may give it.
//   illusionstemp/guard_names.txt: the day and the numbers noted. One day only: the unit never gives a name of a day past.
// It calls three of the firmware's file routines, those the base itself calls from its frame function (build_r2_folders.cpp), and reads the text of the last
// save's path. It changes nothing in the firmware. Other code at one of the three places (another OS): it stays off and says so.
// Everything here runs in the frame function, never with the disk mode open. A name a frame.
#pragma once
typedef int (*GdSizeFn)(const char* path);                  // a file's size, -1 none
typedef int (*GdOpenFn)(const char* path, const char* mode);   // a handle, -1 when it cannot be opened
typedef void (*GdCloseFn)(int handle);
#ifdef OP1F_HOST
static int gd_host_size(const char* path); static int gd_host_open(const char* path, const char* mode); static void gd_host_close(int handle);
static char gd_host_path[256]; static u32 gd_host_other;     // the computer tests' unit; 1: other code at the places
#define GD_SIZE gd_host_size
#define GD_OPEN gd_host_open
#define GD_CLOSE gd_host_close
#define GD_PATH ((const char*)gd_host_path)
static int gd_code_ok(void) { return !gd_host_other; }
#else
#define GD_SIZE ((GdSizeFn)0x8c051f9cu)
#define GD_OPEN ((GdOpenFn)0x8fcba988u)
#define GD_CLOSE ((GdCloseFn)0x8fcba8acu)
#define GD_PATH ((const char*)0x849a8dc4u)                  // the .raw path of the unit's last save of a preset
static int gd_code_ok(void) {                               // v0.54: a checksum (FNV-1a) of the first 4 words of each, as OS 1.7.3 has them: no byte of the firmware in the pack
    static const u32 AT[3] = {0x8c051f9cu, 0x8fcba988u, 0x8fcba8acu}, SUM[3] = {0xa2634744u, 0xf56a8ed3u, 0xd76f48b6u};
    for (u32 i = 0; i < 3u; ++i) { u32 h = 2166136261u; for (u32 k = 0; k < 4u; ++k) h = (h ^ ((const volatile u32*)AT[i])[k]) * 16777619u; if (h != SUM[i]) return 0; }
    return 1;
}
#endif
enum { GD_DAY = 12, GD_MOST = 99 };
static const char GD_RAW[] = "user/audio/preset_synth/snapshot/", GD_JSON[] = "user/synth_presets/snapshot/", GD_LIST[] = "guard_names.txt", GD_TAG[] = "day: ";
static struct { char day[GD_DAY]; u32 has[4], state, at, dirty, listed, back; } gd;   // state: 0 not looked at yet, 1 on, 2 off; at: the number looked at (0: none to do)
static int gd_has(u32 n) { return (int)((gd.has[n >> 5] >> (n & 31u)) & 1u); }
static void gd_path(char* p, const char* folder, u32 n, const char* end) {
    while (*folder) *p++ = *folder++;
    for (const char* d = gd.day; *d; ++d) *p++ = *d;
    u32 t = 0; while (n >= 10u) { n -= 10u; ++t; }
    *p++ = '#'; *p++ = (char)('0' + t); *p++ = (char)('0' + n); while (*end) *p++ = *end++; *p = 0;
}
// "DAY#NN" at t: its number, the day into `day`; 0: not such a name. `end`: what must follow it
static u32 gd_name(const char* t, char* day, const char* end) {
    u32 k = 0;
    while ((*t >= '0' && *t <= '9') || *t == '-') { if (k + 1u >= (u32)GD_DAY) return 0; day[k++] = *t++; }
    day[k] = 0;
    if (!k || t[0] != '#' || t[1] < '0' || t[1] > '9' || t[2] < '0' || t[2] > '9') return 0;
    const u32 n = (u32)(t[1] - '0') * 10u + (u32)(t[2] - '0');
    for (t += 3; *end; ++end, ++t) if (*t != *end) return 0;
    return *t ? 0u : n;
}
static int gd_on(void) {
    if (!gd.state) {
        gd.state = gd_code_ok() ? 1u : 2u;
        if (gd.state == 1u) op1f_log(3, LOG_FILE, __LINE__, "illusions: guard on: its presets' names stay taken after the disk mode");
        else op1f_log(2, LOG_FILE, __LINE__, "illusions: guard OFF: this OS has other file routines; a preset not renamed may be written over by a save of the same day after the disk mode");
    }
    return gd.state == 1u;
}
static void gd_saved(void) {                                // a preset of this engine was saved: its name noted
    if (!gd_on()) return;
    const char* p = GD_PATH; for (const char* f = GD_RAW; *f; ++f, ++p) if (*p != *f) return;
    char day[GD_DAY]; const u32 n = gd_name(p, day, ".raw"); if (!n) return;
    if (!same_text(day, gd.day)) { for (u32 i = 0; i < (u32)GD_DAY; ++i) gd.day[i] = day[i]; for (u32 i = 0; i < 4u; ++i) gd.has[i] = 0; gd.at = 0; }
    char path[72]; gd_path(path, GD_RAW, n, ".raw"); if (GD_SIZE(path) < 0) return;   // (a tape's save tells too: the text is then an older save's)
    if (gd_has(n)) return;
    gd.has[n >> 5] |= 1u << (n & 31u); gd.dirty = 1;
    op1f_log(3, LOG_FILE, __LINE__, "illusions: guard: preset %s#%u noted", gd.day, n);
}
static void gd_load(void) {                                 // the list of the session before (names_buf: nothing else uses it in that frame)
    gd.listed = 1; if (gd.day[0]) return;
    const int got = op1f_read(CARD, FOLDER_TEMP, GD_LIST, names_buf, (u32)NAMES_ROOM - 1u); if (got <= 0) return;
    names_buf[got] = 0; const char* p = names_buf;
    for (; *p; ++p) { u32 k = 0; while (GD_TAG[k] && p[k] == GD_TAG[k]) ++k; if (!GD_TAG[k]) { p += k; break; } }
    u32 k = 0; while (((*p >= '0' && *p <= '9') || *p == '-') && k + 1u < (u32)GD_DAY) gd.day[k++] = *p++;
    gd.day[k] = 0;
    while (*p) { if (p[0] == '#' && p[1] >= '0' && p[1] <= '9' && p[2] >= '0' && p[2] <= '9') { const u32 n = (u32)(p[1] - '0') * 10u + (u32)(p[2] - '0'); if (n) gd.has[n >> 5] |= 1u << (n & 31u); } ++p; }
}
static void gd_begin(void) { if (!gd_on()) return; if (!gd.listed) gd_load(); gd.back = 0; gd.at = gd.day[0] ? 1u : 0u; }   // the start, or the disk mode closed
static int gd_step(void) {                                  // one noted name a frame looked at; 1: it used the frame
    if (gd.state != 1u) return 0;
    while (gd.at && gd.at <= (u32)GD_MOST && !gd_has(gd.at)) ++gd.at;
    if (gd.at > (u32)GD_MOST) { gd.at = 0; if (gd.back) op1f_log(3, LOG_FILE, __LINE__, "illusions: guard: %u name(s) of %s taken again after the disk mode", gd.back, gd.day); }
    if (gd.at) {
        const u32 n = gd.at++; char path[72];
        gd_path(path, GD_JSON, n, ".json");
        if (GD_SIZE(path) < 0) { gd.has[n >> 5] &= ~(1u << (n & 31u)); gd.dirty = 1; op1f_log(3, LOG_FILE, __LINE__, "illusions: guard: preset %s#%u is gone (renamed or deleted): its name is free", gd.day, n); return 1; }
        gd_path(path, GD_RAW, n, ".raw");
        if (GD_SIZE(path) >= 0) return 1;
        const int h = GD_OPEN(path, "w+b");
        if (h < 0) op1f_log(2, LOG_FILE, __LINE__, "illusions: guard: %s could not be made", path); else { GD_CLOSE(h); ++gd.back; }
        return 1;
    }
    if (!gd.dirty) return 0;
    gd.dirty = 0; u32 k = 0; char* t = names_buf;
    put_text(t, &k, "illusions: the names of the presets saved with it that day; their markers are put back after the disk mode, so that no later save takes one of these names.\n");
    put_text(t, &k, GD_TAG); put_text(t, &k, gd.day); put_text(t, &k, "\npresets:");
    for (u32 n = 1; n <= (u32)GD_MOST; ++n) if (gd_has(n)) { char x[24]; gd_path(x, " ", n, ""); put_text(t, &k, x); }
    put_text(t, &k, "\n");
    const int w = op1f_write(CARD, FOLDER_TEMP, GD_LIST, names_buf, k);
    if (w != (int)k) op1f_log(2, LOG_FILE, __LINE__, "illusions: illusionstemp/%s not written (%d)", GD_LIST, w);
    return 1;
}
