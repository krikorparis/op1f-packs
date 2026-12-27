#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <map>
#include <string>
#include <vector>
#include <algorithm>
#include "illusions.cpp"
// v0.53: the unit's own disk for il2_guard.h: presets (.json, their engine as text) and their .raw markers
static std::map<std::string, std::string> unit_fs;
static int gd_host_size(const char* p) { auto i = unit_fs.find(p); return i == unit_fs.end() ? -1 : (int)i->second.size(); }
static int gd_host_open(const char* p, const char* m) { if (strcmp(m, "w+b")) return -1; unit_fs[p] = ""; return 3; }
static void gd_host_close(int) {}
// ---- stand-ins for the base
static int params[8][8], mores[8][MORES];   // v0.21: 41
static int heard_shift;                                   // v0.10: what an LFO adds to the values render hears
static std::map<std::string, std::vector<unsigned char>> files;
static std::vector<short> buf[8]; static unsigned buf_stereo[8], buf_dropped[8], buf_done[8];
static std::vector<short> lifted; static unsigned lifted_stereo;
static int pending_ticket = 0, ticket_next = 1, pending_slot = -1, frames_until = 0, unit_stalls = 0;
static std::vector<unsigned char> memory_block(16 * 401408 + 32768 + 215040 + 64);
static unsigned riding = 0;
static int read_budget;
extern "C" {
const Op1fCard op1f_card_illusions = {};
const unsigned op1f_sample_1 = 1, op1f_more_1 = 1, op1f_read_part_1 = 1;
void op1f_log(int, const char*, int, const char* f, ...) { va_list a; va_start(a, f); printf("  log: "); vprintf(f, a); printf("\n"); va_end(a); }
void* op1f_memory(const Op1fCard*, unsigned ask) { return ask == 1 ? (void*)(((size_t)memory_block.data() + 31) & ~(size_t)31) : 0; }
int op1f_page_stand_in(const Op1fCard*, unsigned, void*) { return 1; }
unsigned op1f_riding(const Op1fCard*, unsigned) { return riding; }
int op1f_param_get(const Op1fCard*, unsigned, unsigned p, unsigned i, int* o) { if (p > 7 || i > 7) return OP1F_BAD_NAME; *o = params[p][i]; return 0; }
int op1f_param_heard(const Op1fCard* c, unsigned a, unsigned p, unsigned i, int* o) { const int r = op1f_param_get(c, a, p, i, o); *o += heard_shift; return r; }
int op1f_param_set(const Op1fCard*, unsigned, unsigned p, unsigned i, int v) { params[p][i] = v; return 0; }
int op1f_more_get(const Op1fCard*, unsigned, unsigned p, unsigned i, int* o) { if (p > 7 || i >= (unsigned)MORES) return OP1F_BAD_NAME; *o = mores[p][i]; return 0; }
int op1f_more_set(const Op1fCard*, unsigned, unsigned p, unsigned i, int v) { mores[p][i] = v; return 0; }
int op1f_sample_get(const Op1fCard*, unsigned p, Op1fSample* s) {
    if (p > 7) return OP1F_BAD_NAME;
    s->bytes = 36; s->data = buf[p].empty() ? 0 : buf[p].data(); s->stereo = buf_stereo[p]; s->room = 529200; s->capacity = 529200;
    s->dropped = buf_dropped[p]; s->ticket = 0; s->done = buf_done[p]; s->answer = (int)buf_dropped[p]; return 0;
}
int op1f_sample_drop(const Op1fCard*, unsigned, unsigned p) {
    if (pending_ticket) return OP1F_BUSY;
    if (lifted.empty()) return OP1F_EMPTY;
    pending_ticket = ticket_next++; pending_slot = (int)p; frames_until = 3; return pending_ticket;
}
int op1f_write(const Op1fCard*, unsigned, const char* name, const void* d, unsigned n) { files[name].assign((const unsigned char*)d, (const unsigned char*)d + n); return (int)n; }
int op1f_remove(const Op1fCard*, unsigned, const char* name) { return files.erase(name) ? 0 : OP1F_NO_FILE; }   // v0.40
int op1f_list(const Op1fCard*, unsigned, char*, unsigned) { return 0; }   // v0.40: the page test lists nothing
int op1f_read(const Op1fCard*, unsigned, const char* name, void* out, unsigned room) {   // v0.37
    auto it = files.find(name); if (it == files.end()) return OP1F_NO_FILE;
    if (it->second.size() > room) return OP1F_TOO_LARGE;
    memcpy(out, it->second.data(), it->second.size()); return (int)it->second.size();
}
int op1f_read_part(const Op1fCard*, unsigned, const char* name, unsigned off, void* out, unsigned n) {
    auto it = files.find(name); if (it == files.end()) return OP1F_NO_FILE;
    if ((int)n > read_budget) return OP1F_NOT_NOW;
    read_budget -= (int)n;
    if (off >= it->second.size()) return 0;
    unsigned m = std::min<unsigned>(n, (unsigned)it->second.size() - off); memcpy(out, it->second.data() + off, m); return (int)m;
}
}
