// the base's functions as stand-ins for test_keys33.cpp (op1f_sample_drop records what it is asked)
extern "C" {
const Op1fCard op1f_card_illusions = {};
const unsigned op1f_sample_1 = 1, op1f_more_1 = 1, op1f_read_part_1 = 1, op1f_hold_1 = 1;
unsigned op1f_cards_calling() asm("op1f_cards_calling");
unsigned op1f_cards_calling() { return 1; }
void* op1f_cards_canvas() asm("op1f_cards_canvas");
void* op1f_cards_canvas() { return cur; }
void op1f_log(int, const char*, int, const char*, ...) {}
void* op1f_memory(const Op1fCard*, unsigned ask) { return ask == 1 ? (void*)pool_mem : 0; }
int op1f_page_stand_in(const Op1fCard*, unsigned, void*) { return 1; }
int op1f_page_hold(const Op1fCard*, unsigned) { return 1; }
unsigned op1f_riding(const Op1fCard*, unsigned) { return 0; }
int op1f_param_get(const Op1fCard*, unsigned, unsigned, unsigned i, int* o) { *o = params_[i & 7]; return 0; }
int op1f_param_set(const Op1fCard*, unsigned, unsigned, unsigned i, int v) { params_[i & 7] = v; return 0; }
int op1f_param_heard(const Op1fCard*, unsigned, unsigned, unsigned i, int* o) { *o = params_[i & 7]; return 0; }
int op1f_more_get(const Op1fCard*, unsigned, unsigned, unsigned i, int* o) { if (i > 63) return -5; *o = mores_[i]; return 0; }
int op1f_more_set(const Op1fCard*, unsigned, unsigned, unsigned i, int v) { if (i < 64) mores_[i] = v; return 0; }
int op1f_sample_get(const Op1fCard*, unsigned, Op1fSample*) { return -6; }
int op1f_sample_drop(const Op1fCard*, unsigned ask, unsigned slot) { drop_calls = drop_calls + 1u; drop_arg_slot = slot; drop_arg_ask = ask; return drop_next; }
int op1f_write(const Op1fCard*, unsigned, const char*, const void*, unsigned n) { return (int)n; }
int op1f_read_part(const Op1fCard*, unsigned, const char*, unsigned, void*, unsigned) { return -1; }
int op1f_read(const Op1fCard*, unsigned, const char*, void*, unsigned) { return -1; }   // v0.40-v0.42: not used by the input function
int op1f_list(const Op1fCard*, unsigned, char*, unsigned) { return 0; }
int op1f_remove(const Op1fCard*, unsigned, const char*) { return -1; }
void op1f_paint_block(void*, int, int, int, int, const unsigned short*, int, int) {}
void op1f_paint_box(void*, int, int, int, int, unsigned) {}
int op1f_paint_text(void*, int, int, const char*, unsigned, int) { return 0; }
}
