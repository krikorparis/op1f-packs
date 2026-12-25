// illusions_rec_bfin.h: Illusions v0.42 (2026-12-24): the listening stage (illusions_listen) by hand in Blackfin assembly
// (Krikor: new audio code in Blackfin). Included by illusions.cpp right after il_listen_c, the C it does the work of, word
// for word (opt/rec42/test_rec42.cpp gives both the same state and blocks and compares every word either may write and the
// ring, in the GNU Blackfin simulator). The words shared with the C carry fixed assembler names (IL_SYM).
#pragma once
#ifdef __bfin__
#define ILR_AT(T, m, n) static_assert(__builtin_offsetof(T, m) == n, "illusions_rec_bfin.h reads " #T "." #m)
ILR_AT(Op1fBlock, bytes, 0); ILR_AT(Op1fBlock, frames, 12); ILR_AT(Op1fBlock, left, 16); ILR_AT(Op1fBlock, right, 20);
static_assert(STAGE_LEVEL_6 == 36 && REC_FRAMES == 64 && RING == 16384 && REC_EXT == 1 && REC_ON == 1 && REC_STOP == 2
              && FOLD_L == 1 && FOLD_R == 2, "illusions_rec_bfin.h's own numbers");
#define ILR_ADDR(p, s) #p ".L = " s ";\n" #p ".H = " s ";\n"
// R0 the block. Uses R0-R7, P0-P5 (R4-R7, P3-P5 saved) and LC0 / LT0 / LB0, as the render's loops do.
__asm__(
".text\n.align 4\n.global illusions_listen\n.type illusions_listen, STT_FUNC\nillusions_listen:\n"
    ILR_ADDR(P1, "_ilk_rec_source") "R1 = [P1];\nCC = R1 == 0;\nIF CC JUMP .Lir_ret;\n"                // DROP: nothing
    "[--SP] = (R7:4, P5:3);\n"
    "P0 = R0;\nR2 = [P0];\nR3 = 36;\nCC = R2 < R3 (IU);\nIF CC JUMP .Lir_out;\n"
    "R2 = [P0 + 12];\nR3 = 64;\nCC = R2 == R3;\nIF !CC JUMP .Lir_out;\n"
    ILR_ADDR(P1, "_ilk_rec_ring") "R4 = [P1];\nCC = R4 == 0;\nIF CC JUMP .Lir_out;\n"                   // R4: the ring
    "CC = R1 == 1;\nIF !CC JUMP .Lir_master;\n"
    ILR_ADDR(P3, "_ilk_rec_in") "P3 = [P3];\nP4 = P3;\nP4 += 4;\nP5 = 8;\nJUMP .Lir_go;\n"                      // EXT: OS 1.7.3's input block (rec_in)
".Lir_master:\n"
    "P3 = [P0 + 16];\nP4 = [P0 + 20];\nP5 = 4;\n"                                                        // MASTER: the block
".Lir_go:\n"
    ILR_ADDR(P1, "_ilk_rec_fold") "R5 = [P1];\n"
    ILR_ADDR(P1, "_ilk_rec_wr") "R7 = [P1];\n"                                                         // R7: wr
    ILR_ADDR(P2, "_ilk_rec_scratch") "R6 = 0;\n"                                                       // P2: where; R6: keep
    ILR_ADDR(P1, "_ilk_rec_state") "R0 = [P1];\nCC = R0 == 1;\nIF !CC JUMP .Lir_loop;\n"
    ILR_ADDR(P0, "_ilk_rec_rd") "R0 = [P0];\nR0 = R7 - R0;\nR1 = 16320 (X);\nCC = R1 < R0 (IU);\nIF !CC JUMP .Lir_room;\n"
    ILR_ADDR(P0, "_ilk_rec_over") "R0 = 1;\n[P0] = R0;\nR0 = 2;\n[P1] = R0;\nJUMP .Lir_loop;\n"        // the ring full: it stops
".Lir_room:\n"
    "R0 = 16383 (X);\nR0 = R7 & R0;\nR0 <<= 1;\nR0 = R4 + R0;\nP2 = R0;\nR6 = 1;\n"
".Lir_loop:\n"
    ILR_ADDR(P1, "_ilk_rec_peak") "R4 = [P1];\n"                                                       // R4: the peak
    "P0 = 64;\n"
    "LSETUP (.Lir_b, .Lir_e) LC0 = P0;\n"
".Lir_b:\n"
    "R0 = [P3 ++ P5];\nR1 = [P4 ++ P5];\nR0 >>>= 16;\nR1 >>>= 16;\nR3 = R0 + R1;\nR2 = R3 >>> 1;\n"
    "CC = R5 == 1;\nIF CC R2 = R0;\nCC = R5 == 2;\nIF CC R2 = R1;\n"
    "W[P2++] = R2;\nR3 = ABS R2;\n"
".Lir_e:\n"
    "R4 = MAX (R4, R3);\n"
    "[P1] = R4;\n"
    "CC = R6 == 0;\nIF CC JUMP .Lir_out;\n"
    "R0 = 64 (X);\nR7 = R7 + R0;\n" ILR_ADDR(P1, "_ilk_rec_wr") "[P1] = R7;\n"
".Lir_out:\n"
    "(R7:4, P5:3) = [SP++];\n"
".Lir_ret:\n"
    "RTS;\n"
".size illusions_listen, .-illusions_listen\n");
#else
extern "C" void illusions_listen(const Op1fBlock* now) { il_listen_c(now); }
#endif
