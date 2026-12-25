// illusions_keys.h (v0.43: only the 24 note keys record): Illusions v0.33 (2026-12-23; v0.33b: no FADE click; v0.42: the musical keys record on SAMPLING, the grey
// click there turns the sampling source, no Drop while recording): the input function (knobs, their clicks, the Drop key) by hand in Blackfin
// assembly (Krikor: the interface as important as the audio thread), as IllusionsDrums' idr_keys.h. Included by
// illusions.cpp right after il_input_c, the C it does the work of, word for word (opt/keys33/test_keys33.cpp gives both the
// same state and compares every word either may write, in the GNU Blackfin simulator). The clicks go by IL_ACT's table.
// The words shared with the C carry fixed assembler names (IL_SYM); every offset and number used here is held below.
#pragma once
#ifdef __bfin__
#define ILK_AT(T, m, n) static_assert(__builtin_offsetof(T, m) == n, "illusions_keys.h reads " #T "." #m)
ILK_AT(Op1fInput, bytes, 0); ILK_AT(Op1fInput, what, 4); ILK_AT(Op1fInput, key, 8); ILK_AT(Op1fInput, turn, 12); ILK_AT(Op1fInput, shift, 24);
ILK_AT(Op1fInput, mine, 28); ILK_AT(Op1fInput, thread, 36);
static_assert(INPUT_LEVEL_4 == 40 && SLOTS == 8 && VIEWS == 6 && KEY_DROP == 11 && CLICK_BLUE == 54 && CLICK_RED == 57 && ASK_ENGINE == 0
              && OP1F_DOWN == 1 && OP1F_DOWN_SHIFT == 2 && OP1F_UP == 3 && OP1F_TURN == 4 && OP1F_KEY_THREAD == 1 && VIEW_NONE == 0
              && KEY_LOW == 13 && KEY_HIGH == 53 && KEY_SHIFT == 38 && VIEW_SAMPLING == 1 && REC_IDLE == 0 && REC_ON == 1 && REC_STOP == 2
              && REC_SOURCES == 3,
              "illusions_keys.h's own numbers");
#define ILK_ADDR(p, s) #p ".L = " s ";\n" #p ".H = " s ";\n"
// R0 the event; answers R0. Uses R0-R3, P0-P2 only (and the stack around op1f_sample_drop).
__asm__(
".text\n.align 4\n.global illusions_input\n.type illusions_input, STT_FUNC\nillusions_input:\n"
    "P0 = R0;\nR0 = 0;\n"
    "R1 = [P0];\nR2 = 40 (X);\nCC = R1 < R2 (IU);\nIF CC JUMP .Lik_out;\n"
    "R1 = [P0 + 4];\nR2 = [P0 + 8];\n"                                                                    // R1 what, R2 key
    // ---- v0.42: a musical key (13..53 but shift, 38): recording on SAMPLING with EXT / MASTER
    "R0 = 63;\nCC = R2 <= R0 (IU);\nR0 = 0;\nIF !CC JUMP .Lik_nokey;\n"                                   // v0.43: the 24 note keys only
    "R0 = R2 >> 5;\nP2 = R0;\n" ILK_ADDR(P1, "_ilk_note_keys") "P1 = P1 + (P2 << 2);\nR0 = [P1];\nR3 = 31;\nR3 = R2 & R3;\nR0 >>= R3;\n"
    "CC = BITTST (R0, 0);\nR0 = 0;\nIF !CC JUMP .Lik_nokey;\n"
    "R3 = -13 (X);\nR3 = R2 + R3;\n"
    ILK_ADDR(P1, "_ilk_rec_taken") "R0 = R3 >> 5;\nP2 = R0;\nP1 = P1 + (P2 << 2);\n"                    // P1: its word of rec_taken
    "R0 = 31;\nR3 = R3 & R0;\nR0 = 1;\nR0 <<= R3;\nR3 = R0;\nR0 = 0;\n"                               // R3: its bit
    "CC = R1 == 3;\nIF !CC JUMP .Lik_kdown;\n"
    "R1 = [P1];\nR0 = R1 & R3;\nCC = R0 == 0;\nIF CC JUMP .Lik_out;\nR1 = R1 ^ R3;\n[P1] = R1;\n"          // an up taken: its bit off
    ILK_ADDR(P2, "_ilk_rec_state") "R1 = [P2];\nCC = R1 == 1;\nIF !CC JUMP .Lik_yes;\n"
    ILK_ADDR(P1, "_ilk_rec_key") "R1 = [P1];\nCC = R1 == R2;\nIF !CC JUMP .Lik_yes;\n"
    "R1 = 2;\n[P2] = R1;\nJUMP .Lik_yes;\n"                                                              // the key released: stop
".Lik_kdown:\n"
    "CC = R1 == 1;\nIF CC JUMP .Lik_kd1;\nCC = R1 == 2;\nIF !CC JUMP .Lik_out;\n"
".Lik_kd1:\n"
    "R1 = [P0 + 28];\nCC = R1 == 0;\nIF CC JUMP .Lik_out;\n"
    ILK_ADDR(P2, "_ilk_shown_where") "R1 = [P2];\nR0 = 8;\nCC = R1 < R0 (IU);\nR0 = 0;\nIF !CC JUMP .Lik_out;\n"   // R1: where
    ILK_ADDR(P2, "_ilk_rec_state") "R0 = [P2];\nCC = R0 == 0;\nIF CC JUMP .Lik_kidle;\n"
    "R0 = [P1];\nR0 = R0 | R3;\n[P1] = R0;\nJUMP .Lik_yes;\n"                                            // under way: taken, ignored
".Lik_kidle:\n"
    ILK_ADDR(P2, "_ilk_view") "R0 = [P2];\nCC = R0 == 1;\nR0 = 0;\nIF !CC JUMP .Lik_out;\n"
    ILK_ADDR(P2, "_ilk_rec_source") "R0 = [P2];\nCC = R0 == 0;\nR0 = 0;\nIF CC JUMP .Lik_out;\n"
    ILK_ADDR(P2, "_ilk_drop_ticket") "R0 = [P2];\nCC = R0 == 0;\nR0 = 0;\nIF !CC JUMP .Lik_out;\n"
    ILK_ADDR(P2, "_ilk_drop_asked") "R0 = [P2];\nCC = R0 == 0;\nR0 = 0;\nIF !CC JUMP .Lik_out;\n"
    ILK_ADDR(P2, "_ilk_importing") "R0 = [P2];\nCC = R0 == 0;\nR0 = 0;\nIF !CC JUMP .Lik_out;\n"
    ILK_ADDR(P2, "_ilk_rec_ring") "R0 = [P2];\nCC = R0 == 0;\nR0 = 0;\nIF CC JUMP .Lik_out;\n"
    ILK_ADDR(P2, "_ilk_rec_slot") "[P2] = R1;\n"
    ILK_ADDR(P2, "_ilk_drop_target") "R0 = [P2];\nR0 <<= 31;\nR0 >>= 31;\n" ILK_ADDR(P2, "_ilk_rec_layer") "[P2] = R0;\n"
    ILK_ADDR(P2, "_ilk_rec_key") "[P2] = R2;\n"
    "R0 = 0;\n" ILK_ADDR(P2, "_ilk_rec_wr") "[P2] = R0;\n" ILK_ADDR(P2, "_ilk_rec_rd") "[P2] = R0;\n" ILK_ADDR(P2, "_ilk_rec_over") "[P2] = R0;\n"
    ILK_ADDR(P2, "_ilk_quiet") "P0 = R1;\nP2 = P2 + (P0 << 2);\nR0 = 1;\n[P2] = R0;\n"
    ILK_ADDR(P2, "_ilk_rec_starts") "R0 = [P2];\nR0 += 1;\n[P2] = R0;\n"
    "R0 = [P1];\nR0 = R0 | R3;\n[P1] = R0;\n"
    ILK_ADDR(P2, "_ilk_rec_state") "R0 = 1;\n[P2] = R0;\nJUMP .Lik_yes;\n"                             // last: the stage records
".Lik_nokey:\n"
    ILK_ADDR(P1, "_ilk_shown_where") "R3 = [P1];\nR0 = 8;\nCC = R3 < R0 (IU);\nR0 = 0;\nIF !CC JUMP .Lik_out;\n"   // R3: where
    "R0 = [P0 + 28];\nCC = R0 == 0;\nR0 = 0;\nIF CC JUMP .Lik_out;\n"
    "R0 = 4;\nCC = R1 == R0;\nR0 = 0;\nIF !CC JUMP .Lik_keys;\n"
    // ---- a knob turned
    "R1 = 3;\nCC = R2 <= R1 (IU);\nIF !CC JUMP .Lik_out;\n"
    "R1 = [P0 + 24];\n"                                                                                   // R1 shift
    ILK_ADDR(P1, "_ilk_view") "R3 = [P1];\nCC = R3 == 0;\nIF !CC JUMP .Lik_tview;\n"
    "CC = R2 == 0;\nIF CC JUMP .Lik_tm;\n"                                                                // MAIN: the log's counts
    ILK_ADDR(P1, "_ilk_turns_seen") "R3 = [P1];\nR3 += 1;\n[P1] = R3;\n"
    "CC = R1 == 0;\nIF CC JUMP .Lik_tm;\n"
    ILK_ADDR(P1, "_ilk_turns_shift_seen") "R3 = [P1];\nR3 += 1;\n[P1] = R3;\n"
".Lik_tm:\n"
    "CC = R1 == 0;\nIF CC JUMP .Lik_out;\n"                                                               // without shift: the unit's
    ILK_ADDR(P1, "_ilk_turned_shift") "JUMP .Lik_tadd;\n"
".Lik_tview:\n"
    ILK_ADDR(P1, "_ilk_zoom_knob") "[P1] = R2;\n"                                                       // v0.46: with or without shift
    "CC = R1 == 0;\n"
    ILK_ADDR(P1, "_ilk_turned") "IF CC JUMP .Lik_tadd;\n"
    ILK_ADDR(P1, "_ilk_turned_fine")
".Lik_tadd:\n"
    "P2 = R2;\nP1 = P1 + (P2 << 2);\nR1 = [P0 + 12];\nR3 = [P1];\nR3 = R3 + R1;\n[P1] = R3;\n"
".Lik_yes:\n    R0 = 1;\n"
".Lik_out:\n    RTS;\n"
    // ---- a key: the Drop or a knob's click
".Lik_keys:\n"
    ILK_ADDR(P1, "_ilk_took_down")
    "R0 = 11;\nCC = R2 == R0;\nR0 = 0;\nIF CC JUMP .Lik_drop;\n"
    "R2 += -54;\nR3 = 3;\nCC = R2 <= R3 (IU);\nIF !CC JUMP .Lik_out;\n"                                   // R2: the knob 0..3
    "R3 = 1;\nR3 <<= R2;\n"                                                                               // R3: the click's bit
    "CC = R1 == 3;\nIF !CC JUMP .Lik_down;\n"
    "R1 = [P1];\nR0 = R1 & R3;\nCC = R0 == 0;\nIF CC JUMP .Lik_out;\nR1 = R1 ^ R3;\n[P1] = R1;\nJUMP .Lik_yes;\n"   // up: ours if its down was
".Lik_down:\n"
    "CC = R1 == 1;\nIF CC JUMP .Lik_d1;\nCC = R1 == 2;\nIF !CC JUMP .Lik_out;\n"
".Lik_d1:\n"
    "CC = R1 == 2;\nR1 = CC;\nR0 = [P0 + 24];\nCC = R0 == 0;\nR0 = 1;\nIF !CC R1 = R0;\n"                  // R1: with shift
    "R2 <<= 1;\nR2 = R2 + R1;\nR1 = 6;\nR2 *= R1;\n"
    ILK_ADDR(P2, "_ilk_view") "R1 = [P2];\nR2 = R2 + R1;\n"                                              // R1: the page
    "R0.L = _ilk_act;\nR0.H = _ilk_act;\nR0 = R0 + R2;\nP0 = R0;\nR2 = B[P0] (Z);\n"                      // R2: what to do
    "R0 = 0;\nCC = R2 == 0;\nIF CC JUMP .Lik_out;\n"
    "R0 = [P1];\nR0 = R0 | R3;\n[P1] = R0;\n"                                                             // its down taken
    "R3 = 0x20 (X);\nCC = R2 < R3;\nIF CC JUMP .Lik_view;\n"
    "R3 = 0x30 (X);\nCC = R2 < R3;\nIF CC JUMP .Lik_count;\n"
    "R3 = 0x40 (X);\nCC = R2 < R3;\nIF CC JUMP .Lik_dt;\n"
    ILK_ADDR(P0, "_ilk_rec_state") "R0 = [P0];\nCC = R0 == 0;\nIF !CC JUMP .Lik_yes;\n"                // 0x40: v0.42, the source
    ILK_ADDR(P0, "_ilk_rec_source") "R0 = [P0];\nR0 += 1;\nR3 = 3;\nCC = R0 < R3 (IU);\nR3 = 0;\nIF !CC R0 = R3;\n[P0] = R0;\nJUMP .Lik_yes;\n"
".Lik_dt:\n"
    ILK_ADDR(P0, "_ilk_drop_target")                                                                     // 0x30: the drop layer 1 <> 2
    "R0 = [P0];\nR1 = 1;\nR0 = R0 ^ R1;\n[P0] = R0;\nJUMP .Lik_yes;\n"
".Lik_count:\n"
    "R3 = 15;\nR2 = R2 & R3;\nP0 = R2;\n" ILK_ADDR(P2, "_ilk_ui_clicks") "P2 = P2 + (P0 << 2);\nR0 = [P2];\nR0 += 1;\n[P2] = R0;\nJUMP .Lik_yes;\n"
".Lik_view:\n"
    "R3 = 15;\nR2 = R2 & R3;\nCC = R2 == R1;\nIF CC JUMP .Lik_yes;\n[P2] = R2;\n"                         // a new page: no zoom, LOOP END
    ILK_ADDR(P0, "_ilk_zoom_knob") "R0 = 4;\n[P0] = R0;\nJUMP .Lik_yes;\n"
    // ---- the Drop: its down kept, the unit asked at its up (R1 what, R3 where, P1 took_down, R0 0)
".Lik_drop:\n"
    "CC = R1 == 3;\nIF CC JUMP .Lik_dup;\n"
    "CC = R1 == 1;\nIF CC JUMP .Lik_ddn;\nCC = R1 == 2;\nIF !CC JUMP .Lik_out;\n"
".Lik_ddn:\n"
    "R0 = 1;\n"
    ILK_ADDR(P2, "_ilk_drop_ticket") "R1 = [P2];\nCC = R1 == 0;\nIF !CC JUMP .Lik_out;\n"                // one drop at a time
    ILK_ADDR(P2, "_ilk_drop_asked") "R1 = [P2];\nCC = R1 == 0;\nIF !CC JUMP .Lik_out;\n"
    ILK_ADDR(P2, "_ilk_rec_state") "R1 = [P2];\nCC = R1 == 0;\nIF !CC JUMP .Lik_out;\n"                // v0.42: none while recording
    ILK_ADDR(P2, "_ilk_drop_slot") "[P2] = R3;\n"
    ILK_ADDR(P2, "_ilk_drop_target") "R1 = [P2];\nR2 = 1;\nR1 = R1 & R2;\n" ILK_ADDR(P2, "_ilk_drop_layer") "[P2] = R1;\n"
    ILK_ADDR(P2, "_ilk_frame_now") "R1 = [P2];\n" ILK_ADDR(P2, "_ilk_drop_down_at") "[P2] = R1;\n"
    ILK_ADDR(P2, "_ilk_quiet") "P0 = R3;\nP2 = P2 + (P0 << 2);\nR1 = 1;\n[P2] = R1;\n"
    "R1 = [P1];\nBITSET (R1, 8);\n[P1] = R1;\nJUMP .Lik_out;\n"
".Lik_dup:\n"
    "R1 = [P1];\nCC = BITTST (R1, 8);\nIF !CC JUMP .Lik_out;\nBITCLR (R1, 8);\n[P1] = R1;\n"
    "R0 = 1;\nR1 = [P0 + 36];\nCC = R1 == 1;\nIF CC JUMP .Lik_ask;\n"
    ILK_ADDR(P2, "_ilk_drop_slot") "R1 = [P2];\nP0 = R1;\n" ILK_ADDR(P2, "_ilk_quiet") "P2 = P2 + (P0 << 2);\nR1 = 0;\n[P2] = R1;\nJUMP .Lik_out;\n"
".Lik_ask:\n"
    ILK_ADDR(P2, "_ilk_drop_slot") "R2 = [P2];\nR1 = 0;\n"
    "R0.L = op1f_card_illusions;\nR0.H = op1f_card_illusions;\n"
    "LINK 12;\nCALL op1f_sample_drop;\nUNLINK;\n"                                                         // R0: the ticket, or why not
    ILK_ADDR(P1, "_ilk_drop_answer") "[P1] = R0;\n"
    ILK_ADDR(P1, "_ilk_frame_now") "R1 = [P1];\n" ILK_ADDR(P1, "_ilk_drop_asked_at") "[P1] = R1;\n"
    ILK_ADDR(P1, "_ilk_drop_asks") "R1 = [P1];\nR1 += 1;\n[P1] = R1;\n"
    "R1 = 0;\nCC = R0 <= R1;\nIF CC JUMP .Lik_ref;\n"
    ILK_ADDR(P1, "_ilk_drop_ticket") "[P1] = R0;\n"
    ILK_ADDR(P1, "_ilk_drop_layer") "R1 = [P1];\nR1 += 1;\n" ILK_ADDR(P1, "_ilk_drop_asked") "[P1] = R1;\n"
    ILK_ADDR(P1, "_ilk_drop_refused") "R1 = 0;\n[P1] = R1;\nJUMP .Lik_yes;\n"
".Lik_ref:\n"
    ILK_ADDR(P1, "_ilk_drop_refused") "[P1] = R0;\n"
    ILK_ADDR(P1, "_ilk_drop_slot") "R1 = [P1];\nP0 = R1;\n" ILK_ADDR(P1, "_ilk_quiet") "P1 = P1 + (P0 << 2);\nR1 = 0;\n[P1] = R1;\nJUMP .Lik_yes;\n"
".size illusions_input, .-illusions_input\n");
#else
extern "C" int illusions_input(const Op1fInput* e) { return il_input_c(e); }
#endif
