# gen_filt.py (illusions v0.8): writes the render's hand-written Blackfin assembly, bit for bit the C of illusions_dsp.h:
#   il_filt_m  the filter G, the coupling C182 and the output of a mono block, a sample a turn (il_filt_c)
#   il_line_m  the DOC and the voice line, a DOC frame (3 samples) a turn, FWD / TRIG, no boost (il_line_c)
#   il_line_x  the same with the PLAY MODEs (il_line_x_c: il_osc<1>, il_move, il_node)
#   il_line_b  the same with a VOLUME boost (il_lvl's soft knee; the node by 32-bit multiplies)
#   il_line_mod (v0.18) oscillator 2 modulating oscillator 1: RING / FM / AM / SYNC, any PLAY MODE and boost (il_frame_mod)
#   il_line_bf  (v0.18) il_line_b with both layers FWD / TRIG and no crossfade: the fast oscillator (il_line_x_c)
# python3 gen_filt.py <out.s> [<out.h>]: the .s for the simulator's tests (bitexact8.cpp, bench8.cpp), the .h for
# pack/illusions (illusions_filt_bfin.h: the same text as illusions.cpp's top-level asm). The node's coefficients and
# IL_C_AC are read from illusions_tables.h; the offsets of the structs are checked by static_asserts in illusions_dsp.h.
import sys, re, os
# the tables: pack/illusions/illusions_tables.h (from opt/asm/), else illusions_tables.h here
_tp = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "pack", "illusions", "illusions_tables.h")
_t = open(_tp if os.path.exists(_tp) else "illusions_tables.h").read()
C_AC = int(re.search(r"#define IL_C_AC (\d+)", _t).group(1))
def _arr(n): return [int(x) for x in re.search(n + r"\[\d+\] = \{([^}]*)\}", _t).group(1).split(",")]
# the local block on the stack (P4): the states and the constants of the block
S = [0, 4, 8, 12]; T = [16, 20, 24, 28]
AC, ARGS = 32, 36
XMAX, XMIN, IN11, KM, NKSH, LIM, NLIM, CAC, DMAX, DMIN, GAIN = range(40, 84, 4)   # the order I3 reads them
FRAME = 88                                         # the work block: 22 words

out = []
def e(s): out.append(s)

# v2: parallel issue. Registers in the loop: R0 the chain (u, then each stage's t), R1 the next stage's old t (I1, circular
# over T0..T3), R2..R4 scratch, R5 = 2^27 + 2^15 (the table index: u = (s + R5) >>> 16 = i + 2048), R6 = gm, R7 = -sh;
# P0 the tanh table's centre, P1 IL_CORR, P2 an index, P3 out, P4 the states, P5 = 4096 (the index's top);
# I2 circular over S0..S3 (old s), I3 circular over the block's constants (in order of use).
CONSTS_U = ["XMAX", "XMIN", "IN11", "KM", "NKSH", "LIM", "NLIM", "CAC", "DMAX", "DMIN"]
CONSTS_G = CONSTS_U + ["GAIN"]
def stage(i, tag):
    store_prev = f" || [P4 + {T[i - 1]}] = R0" if i > 0 else ""
    e(f"\tR2 = R0 - R1 (NS) || R3 = [I2++] || NOP;")                 # d; old s
    e(f"\tR2 = R2 >>> 8{store_prev}{' || NOP' if store_prev else ''};")
    e(f"\tR2 *= R6;")
    if i == 3:
        e(f"\tR2 = ASHIFT R2 BY R7.L || R4 = [P4 + {AC}] || R1 = [I1++];")   # the coupling's ac; next sample's t0
    else:
        e(f"\tR2 = ASHIFT R2 BY R7.L || R1 = [I1++] || NOP;")
    e(f"\tR3 = R3 + R2 (NS);")                                          # s
    if i == 3: e(f"\tA0 = R4;")                                         # keep ac
    e(f"\tR4 = R3 + R5 (NS);")
    e(f"\tR4 = R4 >>> 16;")                                             # u = i + 2048
    e(f"\tP2 = R4;")
    e(f"\tCC = P2 <= P5 (IU);")
    e(f"\tIF !CC JUMP .Lclamp_{tag}{i};")
    e(f".Lback_{tag}{i}:")
    e(f"\tP2 = P1 + (P2 << 1);")
    e(f"\tR4 = W[P2] (X);")
    e(f"\tR4 = R4 << 12 || [P4 + {S[i]}] = R3 || NOP;")
    e(f"\tR0 = R4 + R3 (NS);")                                          # t

def clamp(i, tag):
    e(f".Lclamp_{tag}{i}:")
    e(f"\tCC = R3 < 0;")
    e(f"\tR3.H = 0x07FF; R3.L = 0x8000;")
    e(f"\tR2 = -R3;")
    e(f"\tIF CC R3 = R2;")
    e(f"\tP2 = 0;")
    e(f"\tIF CC JUMP .Lback_{tag}{i};")
    e(f"\tP2 = P5;")
    e(f"\tJUMP .Lback_{tag}{i};")

def body(tag, unity):
    e(f"\tLSETUP (.Lb_{tag}, .Le_{tag}) LC0 = P2;")
    e(f".Lb_{tag}:")
    e(f"\tMNOP || R0 = [P3 + 4] || R2 = [I3++];")                     # x; XMAX
    e(f"\tR0 = MIN (R0, R2) || R3 = [P4 + {S[3]}] || R2 = [I3++];")     # XMIN; old s3
    e(f"\tR0 = MAX (R0, R2) || R2 = [I3++] || NOP;")                    # IN11
    e(f"\tR0 *= R2;")
    e(f"\tR0 = R0 >>> 3 || R2 = [I3++] || NOP;")                        # xi; KM
    e(f"\tR3 = R3 >>> 10 || R4 = [I3++] || NOP;")                       # NKSH
    e(f"\tR3 *= R2;")
    e(f"\tR3 = ASHIFT R3 BY R4.L || R2 = [I3++] || NOP;")               # fb; LIM
    e(f"\tR0 = R0 - R3 (NS) || R4 = [I3++] || NOP;")                    # NLIM
    e(f"\tR0 = MIN (R0, R2);")
    e(f"\tR0 = MAX (R0, R4);")
    e(f"\tR2 = R0 >>> 15;")
    e(f"\tP2 = R2;")
    e(f"\tP2 = P0 + (P2 << 1);")
    e(f"\tR2 = R0 << 17 || R3 = W[P2++] (X) || NOP;")                   # a
    e(f"\tR2 = R2 >> 17 || R4 = W[P2] (X) || NOP;")                     # fr; the next entry
    e(f"\tR4 = R4 - R3 (NS);")
    e(f"\tR4 = R4.L * R2.L (IS);")                                      # (t1 - a) fr, 16 x 16
    e(f"\tR4 = R4 >>> 7;")
    e(f"\tR3 = R3 << 8;")
    e(f"\tR0 = R3 + R4 (NS);")
    e(f"\tR0 = R0 << 4;")                                               # u, Q26
    for i in range(4): stage(i, tag)
    # y = s3 (R3); the coupling C182 (ac in A0)
    e(f"\tR3 = R3 << 3 || [P4 + {T[3]}] = R0 || R2 = [I3++];")          # CAC
    e(f"\tR4 = A0;")
    e(f"\tR0 = R3 - R4 (NS);")                                          # d
    e(f"\tR3 = R0 >>> 11;")
    e(f"\tR3 *= R2;")
    e(f"\tR3 = R3 >>> 11 || R2 = [I3++] || NOP;")                       # DMAX
    e(f"\tR4 = R4 + R3 (NS) || R3 = [I3++] || NOP;")                    # DMIN
    e(f"\tR0 = MIN (R0, R2) || [P4 + {AC}] = R4 || NOP;")
    e(f"\tR0 = MAX (R0, R3);")
    if unity:
        e(f"\tR0 = R0 << 2;")
    else:
        e(f"\tR0 = R0 >>> 14 || R2 = [I3++] || NOP;")                   # GAIN
        e(f"\tR0 *= R2;")
        e(f"\tR0 = R0 << 1;")
    e(f"\t[P3++] = R0;")
    e(f".Le_{tag}:")
    e(f"\t[P3++] = R0;")
    e(f"\tJUMP.L .Ldone;")
    for i in range(4): clamp(i, tag)

e("/* il_filt_m (illusions v0.8): written by gen_filt.py. The filter G, the coupling C182 and the output of one mono")
e("   block, a sample a turn; bit for bit il_filt_c of illusions_dsp.h. R0: const IlFiltArgs*. */")
e("\t.pushsection .text")
e("\t.align 4")
e("\t.global _il_filt_m")
e("\t.type _il_filt_m, STT_FUNC")
e("_il_filt_m:")
e("\t[--SP] = (R7:4, P5:3);")
e("\tP5 = R0;")
e("\tP4 = [P5 + 32];")                             # the work block (22 words)
e(f"\t[P4 + {ARGS}] = R0;")
e("\tP0 = [P5 + 0];")                              # f: s0..s3, t0..t3
for k in range(8): e(f"\tR0 = [P0 + {4 * k}]; [P4 + {4 * k}] = R0;")
e(f"\tP0 = [P5 + 4]; R0 = [P0]; [P4 + {AC}] = R0;")
e("\tP0 = [P5 + 8];")                              # c
e("\tR6 = [P0 + 0];")                              # gm
e("\tR7 = [P0 + 4]; R7 = -R7;")                    # -sh
e(f"\tR0 = [P0 + 8]; [P4 + {IN11}] = R0;")
e(f"\tR0 = [P0 + 12]; [P4 + {KM}] = R0;")
e(f"\tR0 = [P0 + 16]; R0 = -R0; [P4 + {NKSH}] = R0;")
e(f"\tR0.H = 0; R0.L = 0xFFFF; [P4 + {XMAX}] = R0; R0 = -R0; [P4 + {XMIN}] = R0;")
e(f"\tR0.H = 0x00FF; R0.L = 0xFFFF; [P4 + {LIM}] = R0; R0 = -R0; [P4 + {NLIM}] = R0;")
e(f"\tR0.H = 0x1FFF; R0.L = 0xFFFF; [P4 + {DMAX}] = R0; R0.H = 0xE000; R0.L = 0; [P4 + {DMIN}] = R0;")
e(f"\tR0 = {C_AC} (X); [P4 + {CAC}] = R0;")
e(f"\tR2 = [P5 + 20]; [P4 + {GAIN}] = R2;")
e("\tP3 = [P5 + 12];")                             # out
e("\tP0 = [P5 + 24];")                             # the tanh table's centre
e("\tP1 = [P5 + 28];")                             # IL_CORR
e("\tR0 = [P5 + 16];")                             # n
e("\tCC = R0 <= 0;")
e("\tIF !CC JUMP .Lgo;")
e("\tJUMP.L .Lsave;")
e(".Lgo:")
e("\tP2 = R0;")
e("\tR5.H = 0x0800; R5.L = 0x8000;")               # 2^27 + 2^15
e("\tP5 = 4096 (X);")
e("\tR0 = P4; I2 = R0; B2 = R0; L2 = 16;")
e("\tR0 += 16; I1 = R0; B1 = R0; L1 = 16;")
e(f"\tR0 += {XMAX - 16}; I3 = R0; B3 = R0; L3 = {4 * len(CONSTS_U)};")
e("\tR1 = [I1++];")                                # t0
e("\tR0 = 32767 (X);")
e("\tCC = R2 == R0;")
e("\tIF !CC JUMP .Lgain;")
e("\tJUMP.L .Lunity;")
e(".Lgain:")
e(f"\tL3 = {4 * len(CONSTS_G)};")
body("g", False)
e(".Lunity:")
body("u", True)
e(".Ldone:")
e(".Lsave:")
e("\tL1 = 0; L2 = 0; L3 = 0;")
e("\tP5 = [P4 + %d];" % ARGS)
e("\tP0 = [P5 + 0];")
e("\tR0 = [P4 + 0]; [P0 + 0] = R0; R0 = [P4 + 4]; [P0 + 4] = R0; R0 = [P4 + 8]; [P0 + 8] = R0; R0 = [P4 + 12]; [P0 + 12] = R0;")
e("\tR0 = [P4 + 16]; [P0 + 16] = R0; R0 = [P4 + 20]; [P0 + 20] = R0; R0 = [P4 + 24]; [P0 + 24] = R0; R0 = [P4 + 28]; [P0 + 28] = R0;")
e("\tP0 = [P5 + 4]; R0 = [P4 + %d]; [P0] = R0;" % AC)
e("\t(R7:4, P5:3) = [SP++];")
e("\tRTS;")
e("\t.size _il_filt_m, .-_il_filt_m")
# ---------------------------------------------------------------- il_line_m: the DOC and the voice line, whole frames
# v2: the common path falls through (no taken branch); one loop for each pair of oscillator states (v0.10: no loop, a
# loop, a loop with its crossfade: 9 loops, the variant chosen by C in IlLineArgs.sel); the
# levels and the node on the 16 x 16 MACs (every value is within 16 bits on the PLAIN path: |a|, |b| <= 16,255, the
# node and the bins < 32,768 for any start, the coefficients < 2^15).
# Registers: R7 the node, R6 osc A's value then a, R3 osc B's value then b, R0..R5 scratch; P0 / P1 the layers' data,
# P2 an index, P3 x (the odd words of out), P4 the voice, P5 the args; I0 circular over the node's coefficient pairs.
NODE_B = _arr("IL_NODE_B"); NODE_E = _arr("IL_NODE_E")
assert all(0 <= c < 32768 for c in NODE_B + NODE_E)
PAIRS = [(NODE_B[3], NODE_B[0]), (NODE_B[4], NODE_B[1]), (NODE_B[5], NODE_B[2]),
         (NODE_E[0], NODE_B[6]), (NODE_E[1], NODE_B[7]), (NODE_E[2], NODE_B[8])]   # (H, L)
LA_COEF = 68                                       # IlLineArgs: the six pairs after o[1] (filled here)
def osc(o, pd, loop, tag, dst):
    on, idx, frac = 16 + 4 * o, 4 * o, 8 + 4 * o
    e(f"\tR0 = [P4 + {on}];")
    e(f"\tR1 = [P5 + {36 + 4 * o}];")                  # frames
    e(f"\tCC = R0 == 0;")
    e(f"\tIF CC JUMP .Lz{o}{tag};")
    e(f"\tR2 = [P4 + {idx}];")
    e(f"\tCC = R2 < R1 (IU);")
    e(f"\tIF !CC JUMP .Loff{o}{tag};")
    e(f"\tP2 = R2;")
    e(f"\tP2 = {pd} + P2;")
    e(f"\tR4 = [P4 + {frac}];")
    e(f"\tR5 = [P5 + {28 + 4 * o}];")                  # inc
    e(f"\t{dst} = B[P2] (Z);")
    if loop == 2:                                  # v0.10: in the loop's crossfade zone? (i - xb < xn, unsigned)
        e(f"\tR0 = [P5 + {168 + 4 * o}];")
        e(f"\tR1 = R2 - R0;")
        e(f"\tR0 = [P5 + {176 + 4 * o}];")
        e(f"\tCC = R1 < R0 (IU);")
        e(f"\tIF CC JUMP .Lxf{o}{tag};")
        e(f".Lxfb{o}{tag}:")
    e(f"\tR4 = R4 + R5 (NS) || R5 = [P5 + {20 + 4 * o}] || NOP;")   # lim
    e(f"\tR0 = R4 >> 16;")
    e(f"\tR2 = R2 + R0 (NS);")
    e(f"\tR4 = R4.L (Z);")
    e(f"\tBITTGL ({dst}, 7);")
    e(f"\t{dst} = {dst}.B (X);")
    e(f"\tCC = R2 < R5 (IU);")
    e(f"\tIF !CC JUMP .L{'wrap' if loop else 'end'}{o}{tag};")
    e(f".Lst{o}{tag}:")
    e(f"\t{dst} <<= 7;")
    e(f"\t[P4 + {frac}] = R4;")
    e(f"\t[P4 + {idx}] = R2;")
    e(f".Ld{o}{tag}:")
def xfade_path(o, pd, tag, dst):                   # v0.10: code = a + ((b - a) w >> 15), b a loop earlier (FWD)
    e(f".Lxf{o}{tag}:")
    e(f"\tR0 = [P5 + {184 + 4 * o}];")            # 2^23 / xn
    e(f"\tR1 *= R0;")
    e(f"\tR1 >>= 8;")                             # w, Q15 (< 32768)
    e(f"\tR0 = [P5 + {60 + 4 * o}];")             # span
    e(f"\tR0 = R2 - R0;")
    e(f"\tP2 = R0;")
    e(f"\tP2 = {pd} + P2;")
    e(f"\tR0 = B[P2] (Z);")
    e(f"\tR0 = R0 - {dst};")
    e(f"\tR0 = R0.L * R1.L (IS);")
    e(f"\tR0 >>>= 15;")
    e(f"\t{dst} = {dst} + R0;")
    e(f"\tJUMP .Lxfb{o}{tag};")
def osc_rare(o, loop, tag, dst, pd="P0"):
    on, idx, frac = 16 + 4 * o, 4 * o, 8 + 4 * o
    if loop == 2: xfade_path(o, pd, tag, dst)
    if loop:                                       # while (i >= loop_end) i -= span
        e(f".Lwrap{o}{tag}:")
        e(f"\tR0 = [P5 + {60 + 4 * o}];")
        e(f"\tR2 = R2 - R0;")
        e(f"\tCC = R2 < R5 (IU);")
        e(f"\tIF !CC JUMP .Lwrap{o}{tag};")
        e(f"\tJUMP .Lst{o}{tag};")
    else:                                          # past the end: the oscillator stops after this frame
        e(f".Lend{o}{tag}:")
        e(f"\tR0 = 0;")
        e(f"\t[P4 + {on}] = R0;")
        e(f"\tJUMP .Lst{o}{tag};")
    e(f".Lz{o}{tag}:")                             # not sounding (or an empty layer): 0
    e(f"\t{dst} = 0;")
    e(f"\tJUMP .Ld{o}{tag};")
    e(f".Loff{o}{tag}:")                           # i >= frames: 0, and it stops (an empty layer keeps its state)
    e(f"\t{dst} = 0;")
    e(f"\tCC = R1 == 0;")
    e(f"\tIF CC JUMP .Ld{o}{tag};")
    e(f"\t[P4 + {on}] = {dst};")
    e(f"\tJUMP .Ld{o}{tag};")
def line_loop(l0, l1):
    tag = f"_{l0}{l1}"
    e(f".Lline{tag}:")
    e(f"\tLSETUP (.Llb{tag}, .Lle{tag}) LC0 = P2;")
    e(f".Llb{tag}:")
    osc(0, "P0", l0, tag, "R6")
    osc(1, "P1", l1, tag, "R3")
    e("\tR0 = [P5 + 12];")                         # ga
    e("\tR1 = [P5 + 16];")                         # gb
    e("\tR6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;")
    e("\tR3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;")
    e("\tR6 = R6 >>> 15 || R2 = [I0++] || NOP;")   # a
    e("\tR3 = R3 >>> 15;")                         # b
    e("\tA1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;")
    e("\tA1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;")
    e("\tR5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;")
    e("\tA1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);")
    e("\tA1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);")
    e("\tR1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);")
    e("\tR4 = R4 >>> 15;")                         # bin 0
    e("\tR5 = R5 >>> 15 || [P3] = R4 || NOP;")     # bin 1
    e("\tR0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;") # bin 2
    e("\tR7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;")   # the node
    e("\t[P4 + 32] = R4;")
    e("\t[P4 + 36] = R5;")
    e("\tP3 += 24;")
    e(f".Lle{tag}:")
    e("\t[P4 + 40] = R0;")
    e("\tJUMP.L .Lline_out;")
    osc_rare(0, l0, tag, "R6", "P0")
    osc_rare(1, l1, tag, "R3", "P1")
e("")
e("\t.align 4")
e("\t.global _il_line_m")
e("\t.type _il_line_m, STT_FUNC")
e("_il_line_m:")
e("\t[--SP] = (R7:4, P5:3);")
e("\tP5 = R0;")
e("\tP4 = [P5 + 0];")
e("\tP3 = [P5 + 4];")
e("\tP0 = [P5 + 44];")
e("\tP1 = [P5 + 48];")
for k, (h, l) in enumerate(PAIRS):
    e(f"\tR0.H = {h}; R0.L = {l}; [P5 + {LA_COEF + 4 * k}] = R0;")
e(f"\tR0 = P5; R0 += {LA_COEF // 2}; R0 += {LA_COEF // 2}; I0 = R0; B0 = R0; L0 = 24;")
e("\tR0 = [P5 + 8]; CC = R0 <= 0;")
e("\tIF !CC JUMP .Lline_go;")
e("\tJUMP.L .Lline_end;")
e(".Lline_go:")
e("\tP2 = R0;")
e("\tR7 = [P4 + 24];")
e("\tR0 = [P5 + 200];")                            # v0.10: the variant, 3 x state 0 + state 1 (0 no loop, 1 loop, 2 loop + fade)
for k in range(9):
    e(f"\tR1 = {k}; CC = R0 == R1; IF !CC JUMP .Lsn{k};")
    e(f"\tJUMP.L .Lline_{k // 3}{k % 3};")
    e(f".Lsn{k}:")
e("\tJUMP.L .Lline_00;")
for l0 in (0, 1, 2):
    for l1 in (0, 1, 2): line_loop(l0, l1)
e(".Lline_out:")
e("\t[P4 + 24] = R7;")
e(".Lline_end:")
e("\tL0 = 0;")
e("\t(R7:4, P5:3) = [SP++];")
e("\tRTS;")
e("\t.size _il_line_m, .-_il_line_m")
# ---------------------------------------------------------------- il_line_x: the same with the PLAY MODEs (no boost)
# A generic oscillator (FWD / TRIG, BWD, ping-pong) a frame, by branches: il_osc<1> and il_move. The levels and the node
# as il_line_m (both levels <= 32767: every value within 16 bits).
DIR = 144                                          # IlVoice: dir[2]
PZ, PNL, PNH, PQL, PQH = 260, 268, 276, 284, 292   # v0.25: IlLineArgs' fwdbwd turn crossfade
def pp_zone(o, t):                                 # v0.25: s = i - lo < pnl, or s = hi - i < pnh: into the mix
    e(f"\tR1 = [P5 + {116 + 4 * o}];")
    e(f"\tR1 = R2 - R1;")
    e(f"\tR4 = [P5 + {PNL + 4 * o}];")
    e(f"\tCC = R1 < R4 (IU);")
    e(f"\tIF CC JUMP .Lpl{t};")
    e(f"\tR1 = [P5 + {124 + 4 * o}];")
    e(f"\tR1 = R1 - R2;")
    e(f"\tR4 = [P5 + {PNH + 4 * o}];")
    e(f"\tCC = R1 < R4 (IU);")
    e(f"\tIF CC JUMP .Lph{t};")
def pp_mix(o, pd, dst, t):
    def tail(lab):                                 # A = value >>> 7 (code - 128), B = mirror code - 128: (A + ((B - A) w >> 15)) << 7
        e(f"\tP2 = R5;")
        e(f"\tP2 = {pd} + P2;")
        e(f"\tR5 = B[P2] (Z);")
        e(f"\tBITTGL (R5, 7);")
        e(f"\tR5 = R5.B (X);")
        e(f"\tR1 = {dst} >>> 7;")
        e(f"\tR5 = R5 - R1;")
        e(f"\tR5 = R5.L * R4.L (IS);")
        e(f"\tR5 >>>= 15;")
        e(f"\tR1 = R1 + R5;")
        e(f"\t{dst} = R1 << 7;")
        e(f"\tJUMP .Lppg{t};")
    e(f".Lpl{t}:")                                 # v0.25: at lo: w from (pnl - s), the mirror lo - s
    e(f"\tR4 = R4 - R1;")
    e(f"\tR5 = [P5 + {PQL + 4 * o}];")
    e(f"\tR4 *= R5;")
    e(f"\tR4 >>= 10;")
    e(f"\tR5 = [P5 + {116 + 4 * o}];")
    e(f"\tR5 = R5 - R1;")
    tail("l")
    e(f".Lph{t}:")                                 # at hi: w from (pnh - s), the mirror hi + s
    e(f"\tR4 = R4 - R1;")
    e(f"\tR5 = [P5 + {PQH + 4 * o}];")
    e(f"\tR4 *= R5;")
    e(f"\tR4 >>= 10;")
    e(f"\tR5 = [P5 + {124 + 4 * o}];")
    e(f"\tR5 = R5 + R1;")
    tail("h")
def oscx(o, pd, dst, sfx="", incoff=None, pp=None):   # v0.18: sfx for its own labels, incoff: where its step is read
    # v0.25 pp: fwdbwd's turn crossfade: None, looked at when the layer has one (il_line_b, il_line_mod); True, always (il_line_x's
    # loop for a call with one); False, none (il_line_x's loop otherwise: v0.24's code)
    on, idx, frac, t = 16 + 4 * o, 4 * o, 8 + 4 * o, f"x{o}{sfx}"
    e(f"\tR0 = [P4 + {on}];")
    e(f"\tR1 = [P5 + {36 + 4 * o}];")
    e(f"\tCC = R0 == 0;")
    e(f"\tIF CC JUMP .Lz{t};")
    e(f"\tR2 = [P4 + {idx}];")
    e(f"\tCC = R2 < R1 (IU);")
    e(f"\tIF !CC JUMP .Loff{t};")
    e(f"\tP2 = R2;")
    e(f"\tP2 = {pd} + P2;")
    e(f"\tR4 = [P4 + {frac}];")
    e(f"\tR5 = [P5 + {28 + 4 * o if incoff is None else incoff}];")
    e(f"\t{dst} = B[P2] (Z);")
    e(f"\tR0 = [P5 + {168 + 4 * o}];")           # v0.10: the loop's crossfade zone (FWD and BWD; none in ping-pong)
    e(f"\tR1 = R2 - R0;")
    e(f"\tR0 = [P5 + {176 + 4 * o}];")
    e(f"\tCC = R1 < R0 (IU);")
    e(f"\tIF CC JUMP .Lxf{t};")
    e(f".Lxfb{t}:")
    e(f"\tR4 = R4 + R5;")
    e(f"\tR0 = R4 >> 16;")                         # adv
    e(f"\tR4 = R4.L (Z);")
    e(f"\t[P4 + {frac}] = R4;")
    e(f"\tBITTGL ({dst}, 7);")
    e(f"\t{dst} = {dst}.B (X);")
    e(f"\t{dst} <<= 7;")
    e(f"\tR1 = [P5 + {92 + 4 * o}];")              # cls
    e(f"\tCC = R1 == 0;")
    e(f"\tIF CC JUMP .Lfwd{t};")
    e(f"\tCC = R1 == 1;")
    e(f"\tIF CC JUMP .Lbwd{t};")
    # ping-pong
    e(f"\tR1 = [P5 + {132 + 4 * o}];")             # deg
    e(f"\tCC = R1 == 0;")
    e(f"\tIF CC JUMP .Lpp{t};")
    e(f"\tR2 = [P5 + {140 + 4 * o}];")
    e(f"\tJUMP .Lst{t};")
    e(f".Lpp{t}:")
    # v0.25: fwdbwd's turn crossfade (il_ppmix): near the loop's first frame lo (s = i - lo < pnl) or last frame hi
    # (s = hi - i < pnh) the value is mixed with the mirror frame (lo - s, hi + s), w = (n - s) x 2^24 / n >> 10
    if pp is None:                                 # a not-taken branch without one
        e(f"\tR1 = [P5 + {PZ + 4 * o}];")
        e(f"\tCC = R1 == 0;")
        e(f"\tIF !CC JUMP .Lpz{t};")
    elif pp:
        pp_zone(o, t)
    e(f".Lppg{t}:")
    e(f"\tR1 = [P4 + {DIR + 4 * o}];")
    e(f"\tR4 = [P5 + {116 + 4 * o}];")             # lo
    e(f"\tR5 = [P5 + {124 + 4 * o}];")             # hi
    e(f"\tCC = R1 < 0;")
    e(f"\tIF CC JUMP .Lppn{t};")
    e(f"\tR2 = R2 + R0;")
    e(f".Lppcp{t}:")                               # forwards: past hi?
    e(f"\tCC = R5 < R2;")
    e(f"\tIF !CC JUMP .Lppdp{t};")
    e(f"\tR1 = R5 + R5;")
    e(f"\tR2 = R1 - R2;")
    e(f"\tJUMP .Lppcn{t};")
    e(f".Lppn{t}:")
    e(f"\tR2 = R2 - R0;")
    e(f".Lppcn{t}:")                               # backwards: under lo?
    e(f"\tCC = R2 < R4;")
    e(f"\tIF !CC JUMP .Lppdn{t};")
    e(f"\tR1 = R4 + R4;")
    e(f"\tR2 = R1 - R2;")
    e(f"\tJUMP .Lppcp{t};")
    e(f".Lppdp{t}:")
    e(f"\tR1 = 1;")
    e(f"\t[P4 + {DIR + 4 * o}] = R1;")
    e(f"\tJUMP .Lst{t};")
    e(f".Lppdn{t}:")
    e(f"\tR1 = -1;")
    e(f"\t[P4 + {DIR + 4 * o}] = R1;")
    e(f"\tJUMP .Lst{t};")
    # BWD
    e(f".Lbwd{t}:")
    e(f"\tR2 = R2 - R0;")
    e(f"\tR1 = [P5 + {52 + 4 * o}];")              # loop
    e(f"\tCC = R1 == 0;")
    e(f"\tIF CC JUMP .Lbnl{t};")
    e(f"\tR5 = [P5 + {100 + 4 * o}];")             # loop start
    e(f"\tR1 = [P5 + {60 + 4 * o}];")              # span
    e(f".Lbw{t}:")
    e(f"\tCC = R2 < R5;")
    e(f"\tIF !CC JUMP .Lst{t};")
    e(f"\tR2 = R2 + R1;")
    e(f"\tJUMP .Lbw{t};")
    e(f".Lbnl{t}:")
    e(f"\tR5 = [P5 + {108 + 4 * o}];")             # play start
    e(f"\tCC = R2 < R5;")
    e(f"\tIF !CC JUMP .Lst{t};")
    e(f"\tR1 = 0;")
    e(f"\t[P4 + {on}] = R1;")
    e(f"\tR2 = R5;")
    e(f"\tJUMP .Lst{t};")
    # FWD / TRIG
    e(f".Lfwd{t}:")
    e(f"\tR2 = R2 + R0;")
    e(f"\tR5 = [P5 + {20 + 4 * o}];")              # lim
    e(f"\tR1 = [P5 + {52 + 4 * o}];")
    e(f"\tCC = R1 == 0;")
    e(f"\tIF CC JUMP .Lfnl{t};")
    e(f"\tR1 = [P5 + {60 + 4 * o}];")
    e(f".Lfw{t}:")
    e(f"\tCC = R2 < R5 (IU);")
    e(f"\tIF CC JUMP .Lst{t};")
    e(f"\tR2 = R2 - R1;")
    e(f"\tJUMP .Lfw{t};")
    e(f".Lfnl{t}:")
    e(f"\tCC = R2 < R5 (IU);")
    e(f"\tIF CC JUMP .Lst{t};")
    e(f"\tR1 = 0;")
    e(f"\t[P4 + {on}] = R1;")
    e(f"\tJUMP .Lst{t};")
    e(f".Lxf{t}:")                                 # BWD: d = xn - 1 - d, b a loop later
    e(f"\tR0 = [P5 + {192 + 4 * o}];")
    e(f"\tCC = R0 == 0;")
    e(f"\tIF CC JUMP .Lxff{t};")
    e(f"\tR0 = [P5 + {176 + 4 * o}];")
    e(f"\tR0 += -1;")
    e(f"\tR1 = R0 - R1;")
    e(f"\tR0 = [P5 + {184 + 4 * o}];")
    e(f"\tR1 *= R0;")
    e(f"\tR1 >>= 8;")
    e(f"\tR0 = [P5 + {60 + 4 * o}];")
    e(f"\tR0 = R2 + R0;")
    e(f"\tJUMP .Lxfj{t};")
    e(f".Lxff{t}:")
    e(f"\tR0 = [P5 + {184 + 4 * o}];")
    e(f"\tR1 *= R0;")
    e(f"\tR1 >>= 8;")
    e(f"\tR0 = [P5 + {60 + 4 * o}];")
    e(f"\tR0 = R2 - R0;")
    e(f".Lxfj{t}:")
    e(f"\tP2 = R0;")
    e(f"\tP2 = {pd} + P2;")
    e(f"\tR0 = B[P2] (Z);")
    e(f"\tR0 = R0 - {dst};")
    e(f"\tR0 = R0.L * R1.L (IS);")
    e(f"\tR0 >>>= 15;")
    e(f"\t{dst} = {dst} + R0;")
    e(f"\tJUMP .Lxfb{t};")
    if pp is None:
        e(f".Lpz{t}:")
        pp_zone(o, t)
        e(f"\tJUMP .Lppg{t};")
    if pp is not False: pp_mix(o, pd, dst, t)
    e(f".Lz{t}:")
    e(f"\t{dst} = 0;")
    e(f"\tJUMP .Ld{t};")
    e(f".Loff{t}:")
    e(f"\t{dst} = 0;")
    e(f"\tCC = R1 == 0;")
    e(f"\tIF CC JUMP .Ld{t};")
    e(f"\t[P4 + {on}] = {dst};")
    e(f"\tJUMP .Ld{t};")
    e(f".Lst{t}:")
    e(f"\t[P4 + {idx}] = R2;")
    e(f".Ld{t}:")
def node_store(tag):
    e("\tR0 = [P5 + 12];")
    e("\tR1 = [P5 + 16];")
    e("\tR6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;")
    e("\tR3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;")
    e("\tR6 = R6 >>> 15 || R2 = [I0++] || NOP;")
    e("\tR3 = R3 >>> 15;")
    e("\tA1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;")
    e("\tA1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;")
    e("\tR5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;")
    e("\tA1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);")
    e("\tA1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);")
    e("\tR1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);")
    e("\tR4 = R4 >>> 15;")
    e("\tR5 = R5 >>> 15 || [P3] = R4 || NOP;")
    e("\tR0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;")
    e("\tR7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;")
    e("\t[P4 + 32] = R4;")
    e("\t[P4 + 36] = R5;")
    e("\tP3 += 24;")
    e(f".Lle{tag}:")
    e("\t[P4 + 40] = R0;")
e("")
e("\t.align 4")
e("\t.global _il_line_x")
e("\t.type _il_line_x, STT_FUNC")
e("_il_line_x:")
e("\t[--SP] = (R7:4, P5:3);")
e("\tP5 = R0;")
e("\tP4 = [P5 + 0];")
e("\tP3 = [P5 + 4];")
e("\tP0 = [P5 + 44];")
e("\tP1 = [P5 + 48];")
for k, (h, l) in enumerate(PAIRS):
    e(f"\tR0.H = {h}; R0.L = {l}; [P5 + {LA_COEF + 4 * k}] = R0;")
e(f"\tR0 = P5; R0 += {LA_COEF // 2}; R0 += {LA_COEF // 2}; I0 = R0; B0 = R0; L0 = 24;")
e("\tR0 = [P5 + 8]; CC = R0 <= 0;")
e("\tIF !CC JUMP .Llinex_go;")
e("\tJUMP.L .Llinex_end;")
e(".Llinex_go:")
e("\tP2 = R0;")
e("\tR7 = [P4 + 24];")
e(f"\tR0 = [P5 + {PZ}]; R1 = [P5 + {PZ + 4}]; R0 = R0 | R1; CC = R0 == 0;")   # v0.25: a fwdbwd turn crossfade: its own loop
e("\tIF !CC JUMP .Llinexp;")
e("\tLSETUP (.Llbx, .Llex) LC0 = P2;")
e(".Llbx:")
oscx(0, "P0", "R6", pp=False)
oscx(1, "P1", "R3", pp=False)
node_store("x")
e("\tJUMP .Llinex_out;")
e(".Llinexp:")
e("\tLSETUP (.Llbxp, .Llexp) LC0 = P2;")
e(".Llbxp:")
oscx(0, "P0", "R6", "p", pp=True)
oscx(1, "P1", "R3", "p", pp=True)
node_store("xp")
e(".Llinex_out:")
e("\t[P4 + 24] = R7;")
e(".Llinex_end:")
e("\tL0 = 0;")
e("\t(R7:4, P5:3) = [SP++];")
e("\tRTS;")
e("\t.size _il_line_x, .-_il_line_x")
# ---------------------------------------------------------------- il_line_b: with a boost (a level over 32767)
# il_lvl: (x g) >> 15 at a level <= 32767, else il_soft((x (g >> 4)) >> 11): a soft knee from 1.5 (24,576) with the
# tanh table. The values then pass 16 bits (|a|, |b| <= 40,960): the node by 32-bit multiplies.
def tanh_r1(t):                                    # R1 = il_tanh22(R1) (R2, R4, R5, P2)
    e("\tR4.H = 0x00FF; R4.L = 0xFFFF;")
    e("\tR1 = MIN (R1, R4);")
    e("\tR4 = -R4;")
    e("\tR1 = MAX (R1, R4);")
    e("\tR2 = R1 >>> 15;")
    e("\tR2 <<= 1;")
    e("\tR4 = [P5 + 164];")
    e("\tR2 = R2 + R4;")
    e("\tP2 = R2;")
    e("\tR5 = R1 << 17;")
    e("\tR5 >>= 17;")
    e("\tR2 = W[P2] (X);")
    e("\tR4 = W[P2 + 2] (X);")
    e("\tR4 = R4 - R2;")
    e("\tR4 = R4.L * R5.L (IS);")
    e("\tR4 >>>= 7;")
    e("\tR2 <<= 8;")
    e("\tR1 = R2 + R4;")
def lvl(o, dst, sfx=""):
    t = f"b{o}{sfx}"
    e(f"\tR0 = [P5 + {12 + 4 * o}];")              # ga / gb
    e(f"\tR1 = 32767 (X);")
    e(f"\tCC = R1 < R0;")
    e(f"\tIF CC JUMP .Lboost{t};")
    e(f"\t{dst} = {dst}.L * R0.L (IS);")
    e(f"\t{dst} >>>= 15;")
    e(f"\tJUMP .Llvd{t};")
    e(f".Lboost{t}:")
    e(f"\tR0 = [P5 + {156 + 4 * o}];")             # g >> 4
    e(f"\t{dst} = {dst}.L * R0.L (IS);")           # |x| <= 16,256, g >> 4 <= 32,458
    e(f"\t{dst} >>>= 11;")
    e(f"\tR0 = 24576 (X);")
    e(f"\tCC = R0 < {dst};")
    e(f"\tIF CC JUMP .Lsp{t};")
    e(f"\tR1 = -R0;")
    e(f"\tCC = {dst} < R1;")
    e(f"\tIF CC JUMP .Lsn{t};")
    e(f"\tJUMP .Llvd{t};")
    e(f".Lsp{t}:")
    e(f"\tR1 = {dst} - R0;")
    e(f"\tR1 <<= 8;")
    tanh_r1(t)
    e(f"\tR1 >>>= 8;")
    e(f"\tR0 = 24576 (X);")
    e(f"\t{dst} = R0 + R1;")
    e(f"\tJUMP .Llvd{t};")
    e(f".Lsn{t}:")
    e(f"\tR1 = -{dst};")
    e(f"\tR1 = R1 - R0;")
    e(f"\tR1 <<= 8;")
    tanh_r1(t)
    e(f"\tR1 >>>= 8;")
    e(f"\tR0 = 24576 (X);")
    e(f"\t{dst} = -R0;")
    e(f"\t{dst} = {dst} - R1;")
    e(f".Llvd{t}:")
def node32_row(coef, dst):
    # v0.13: oscillator 2's term (B[2] no longer 0 since it is strobed at tick 4) can take the first bin's sum past 32
    # bits with both layers in the soft knee: x = s B0 + a B1 and y = b B2 each fit, and floor((x + y) / 2^15) is
    # ((x >> 1) + (y >> 1) + (x & y & 1)) >> 14, exactly (il_node's C does the same)
    e(f"\tR0 = {coef[0]} (X); R0 *= R7;")
    e(f"\tR1 = {coef[1]} (X); R1 *= R6; R0 = R0 + R1;")
    if coef[2]:
        e(f"\tR1 = {coef[2]} (X); R1 *= R3;")
        e("\tR4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;")
        e("\tR0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;")
        e(f"\t{dst} = R0 >>> 14;")
    else:
        e(f"\t{dst} = R0 >>> 15;")
e("")
e("\t.align 4")
e("\t.global _il_line_b")
e("\t.type _il_line_b, STT_FUNC")
e("_il_line_b:")
e("\t[--SP] = (R7:4, P5:3);")
e("\tP5 = R0;")
e("\tP4 = [P5 + 0];")
e("\tP3 = [P5 + 4];")
e("\tP0 = [P5 + 44];")
e("\tP1 = [P5 + 48];")
e("\tR0 = [P5 + 8]; CC = R0 <= 0;")
e("\tIF !CC JUMP .Llineb_go;")
e("\tJUMP.L .Llineb_end;")
e(".Llineb_go:")
e("\tP2 = R0;")
e("\tR7 = [P4 + 24];")
e("\tLSETUP (.Llbb, .Lleb) LC0 = P2;")
e(".Llbb:")
_o = len(out); oscx(0, "P0", "R6"); oscx(1, "P1", "R3")
for k in range(_o, len(out)): out[k] = out[k].replace("x0", "y0").replace("x1", "y1")   # its own labels
lvl(0, "R6")
lvl(1, "R3")
for k in range(3):
    node32_row(NODE_B[3 * k:3 * k + 3], "R2")
    e(f"\t[P3 + {8 * k}] = R2; [P4 + {32 + 4 * k}] = R2;")
node32_row(NODE_E, "R7")
e("\tP3 += 24;")
e(".Lleb:")
e("\t[P4 + 24] = R7;")
e(".Llineb_end:")
e("\t(R7:4, P5:3) = [SP++];")
e("\tRTS;")
e("\t.size _il_line_b, .-_il_line_b")
# ---------------------------------------------------------------- il_line_mod (v0.18): oscillator 2 modulating oscillator 1
# il_frame_mod of illusions_dsp.h a DOC frame (mono): oscillator 2 first, then oscillator 1 with FM's step, then RING /
# AM on the two values or SYNC's restart, the levels (il_lvl) and the node. 16 loops, no test of the setting a frame:
# 4 types x the oscillators (fast: both layers FWD / TRIG and no crossfade, il_line_m's oscillator with loop or end in
# its rare path; general: il_line_x's, every PLAY MODE and crossfade) x the levels (no boost: 16 x 16 levels and the
# node on the MACs, every value within 16 bits as il_line_m; a boost: il_lvl's soft knee as il_line_b and the node by
# 32-bit multiplies). IlLineArgs.msel = type + 4 fast + 8 boost (C).
M_TYPE, M_AMT, M_NQ, M_AMC, M_START0, M_DIR0, M_BOOST, M_FAST, M_KQ, M_INC, M_I1, M_D1, M_ON1, M_FLAG = range(204, 260, 4)
def osc_fast(o, pd, dst, tag, incoff=None):
    on, idx, frac, t = 16 + 4 * o, 4 * o, 8 + 4 * o, f"f{o}_{tag}"
    e(f"\tR0 = [P4 + {on}];")
    e(f"\tR1 = [P5 + {36 + 4 * o}];")
    e(f"\tCC = R0 == 0;")
    e(f"\tIF CC JUMP .Lz{t};")
    e(f"\tR2 = [P4 + {idx}];")
    e(f"\tCC = R2 < R1 (IU);")
    e(f"\tIF !CC JUMP .Loff{t};")
    e(f"\tP2 = R2;")
    e(f"\tP2 = {pd} + P2;")
    e(f"\tR4 = [P4 + {frac}];")
    e(f"\tR5 = [P5 + {28 + 4 * o if incoff is None else incoff}];")
    e(f"\t{dst} = B[P2] (Z);")
    e(f"\tR4 = R4 + R5 (NS) || R5 = [P5 + {20 + 4 * o}] || NOP;")   # lim
    e(f"\tR0 = R4 >> 16;")
    e(f"\tR2 = R2 + R0 (NS);")
    e(f"\tR4 = R4.L (Z);")
    e(f"\tBITTGL ({dst}, 7);")
    e(f"\t{dst} = {dst}.B (X);")
    e(f"\tCC = R2 < R5 (IU);")
    e(f"\tIF !CC JUMP .Lr{t};")
    e(f".Lst{t}:")
    e(f"\t{dst} <<= 7;")
    e(f"\t[P4 + {frac}] = R4;")
    e(f"\t[P4 + {idx}] = R2;")
    e(f".Ld{t}:")
def osc_fast_rare(o, dst, tag, sync=False):
    # SYNC (oscillator 2): its position can only move back in the loop's wrap path, so il_frame_mod's test (new < old,
    # unsigned) is made there and kept in FLAG
    on, t = 16 + 4 * o, f"f{o}_{tag}"
    e(f".Lr{t}:")
    e(f"\tR1 = [P5 + {52 + 4 * o}];")             # a loop?
    e(f"\tCC = R1 == 0;")
    e(f"\tIF CC JUMP .Le{t};")
    if sync: e(f"\tR1 = R2 - R0;")                 # the position before this step (R0: the advance)
    e(f"\tR0 = [P5 + {60 + 4 * o}];")             # span
    e(f".Lw{t}:")
    e(f"\tR2 = R2 - R0;")
    e(f"\tCC = R2 < R5 (IU);")
    e(f"\tIF !CC JUMP .Lw{t};")
    if sync:
        e(f"\tCC = R2 < R1 (IU);")
        e(f"\tR1 = CC;")
        e(f"\t[P5 + {M_FLAG}] = R1;")
    e(f"\tJUMP .Lst{t};")
    e(f".Le{t}:")
    e(f"\tR0 = 0;")
    e(f"\t[P4 + {on}] = R0;")
    e(f"\tJUMP .Lst{t};")
    e(f".Lz{t}:")
    e(f"\t{dst} = 0;")
    e(f"\tJUMP .Ld{t};")
    e(f".Loff{t}:")
    e(f"\t{dst} = 0;")
    e(f"\tCC = R1 == 0;")
    e(f"\tIF CC JUMP .Ld{t};")
    e(f"\t[P4 + {on}] = {dst};")
    e(f"\tJUMP .Ld{t};")
def bn():                                          # v0.19: R0 = oscillator 2 (R3) at its layer's full scale: b nq >> 8, held to
    e(f"\tR0 = [P5 + {M_NQ}];")                   # -16384..16256 (nq <= 32767, |b| <= 16384: the 16 x 16 multiplier)
    e(f"\tR0 = R3.L * R0.L (IS);")
    e(f"\tR1 = 16256 (X);")
    e(f"\tR0 >>>= 8;")
    e(f"\tR0 = MIN (R0, R1);")
    e(f"\tR1 = -16384 (X);")
    e(f"\tR0 = MAX (R0, R1);")
def fm_inc():                                      # v0.19 FM: inc0 + (kq bn >> 2), held >= 0 -> [M_INC] (kq <= 32767: 16 x 16)
    bn()
    e(f"\tR1 = [P5 + {M_KQ}];")
    e(f"\tR1 = R1.L * R0.L (IS);")
    e(f"\tR0 = [P5 + 28];")
    e(f"\tR1 >>>= 2;")
    e(f"\tR0 = R0 + R1;")
    e(f"\tR1 = 0;")
    e(f"\tR0 = MAX (R0, R1);")
    e(f"\t[P5 + {M_INC}] = R0;")
def ring_am(ty):
    if ty == 0:                                    # RING: a + ((a bn >> 14) - a) amt >> 15 (that factor can reach 32768)
        bn()
        e(f"\tR0 = R6.L * R0.L (IS);")
        e(f"\tR0 >>>= 14;")
        e(f"\tR1 = [P5 + {M_AMT}];")
        e(f"\tR0 = R0 - R6;")
        e(f"\tR0 *= R1;")
        e(f"\tR0 >>>= 15;")
        e(f"\tR6 = R6 + R0;")
    elif ty == 2:                                  # AM on the 16 x 16 multipliers: byte (bn >> 7) + 128, 0..255, x amt <= 32768
        # unsigned (FU: no shift); gl = 32768 - amt + (amt byte >> 8) <= 32767 and 32768 - amt <= 32441 for amt >= 327 (an
        # amount of 1 or more); oscillator 2's own sound (b, not bn) faded by 32768 - amt
        bn()
        e(f"\tR0 >>>= 7;")
        e(f"\tR1 = 128 (X);")
        e(f"\tR0 = R0 + R1;")
        e(f"\tR1 = [P5 + {M_AMT}];")
        e(f"\tR0 = R0.L * R1.L (FU);")                # unsigned, no shift: the product
        e(f"\tR2 = [P5 + {M_AMC}];")
        e(f"\tR0 >>= 8;")
        e(f"\tR0 = R0 + R2;")
        e(f"\tR6 = R6.L * R0.L (IS);")
        e(f"\tR3 = R3.L * R2.L (IS);")
        e(f"\tR6 >>>= 15;")
        e(f"\tR3 >>>= 15;")
def sync_restart(tag, back):                       # oscillator 1 from its start (a layer with frames), then back
    e(f"\tR0 = [P5 + 36];")                        # frames[0]
    e(f"\tCC = R0 == 0;")
    e(f"\tIF CC JUMP {back};")
    e(f"\tR0 = [P5 + {M_START0}];")
    e(f"\tR1 = 0;")
    e(f"\tR2 = 1;")
    e(f"\t[P4 + 0] = R0;")
    e(f"\t[P4 + 8] = R1;")
    e(f"\t[P4 + 16] = R2;")
    e(f"\tR0 = [P5 + {M_DIR0}];")
    e(f"\t[P4 + {DIR}] = R0;")
    e(f"\tJUMP {back};")
def mod_loop(ty, fast, boost):
    tag = f"{ty}{fast}{boost}"
    e(f".Lmod{tag}:")
    e(f"\tLSETUP (.Lmb{tag}, .Lme{tag}) LC0 = P2;")
    e(f".Lmb{tag}:")
    if ty == 3 and not fast:                       # SYNC, general: oscillator 2's position, way and on before its step
        e(f"\tR0 = [P4 + 4];")
        e(f"\tR1 = [P4 + {DIR + 4}];")
        e(f"\tR2 = [P4 + 20];")
        e(f"\t[P5 + {M_I1}] = R0;")
        e(f"\t[P5 + {M_D1}] = R1;")
        e(f"\t[P5 + {M_ON1}] = R2;")
    sfx = f"_{tag}"
    if fast: osc_fast(1, "P1", "R3", tag)
    else: oscx(1, "P1", "R3", sfx)
    if ty == 1: fm_inc()
    inc = M_INC if ty == 1 else None
    if fast: osc_fast(0, "P0", "R6", tag, inc)
    else: oscx(0, "P0", "R6", sfx, inc)
    ring_am(ty)
    if ty == 3:
        if fast:                                   # FLAG: set in oscillator 2's wrap path
            e(f"\tR0 = [P5 + {M_FLAG}];")
            e(f"\tCC = R0 == 0;")
            e(f"\tIF !CC JUMP .Lsyf{tag};")
        else:                                      # general: oscillator 2 jumped back or turned (il_frame_mod's tests), no branch:
            # FWD / TRIG new < old, BWD old < new, ping-pong the way changed (unsigned compares), chosen by cls[1], 0 if it was off
            e(f"\tR1 = [P4 + 4];")                 # the new position
            e(f"\tR2 = [P5 + {M_I1}];")            # the old
            e(f"\tCC = R1 < R2 (IU);")
            e(f"\tR4 = CC;")
            e(f"\tCC = R2 < R1 (IU);")
            e(f"\tR5 = CC;")
            e(f"\tR1 = [P5 + 96];")                # cls[1]: 0 FWD / TRIG, 1 BWD, 2 ping-pong
            e(f"\tCC = R1 == 1;")
            e(f"\tIF CC R4 = R5;")
            e(f"\tR5 = [P4 + {DIR + 4}];")
            e(f"\tR2 = [P5 + {M_D1}];")
            e(f"\tCC = R5 == R2;")
            e(f"\tCC = !CC;")
            e(f"\tR5 = CC;")
            e(f"\tR2 = 2;")
            e(f"\tCC = R1 == R2;")
            e(f"\tIF CC R4 = R5;")
            e(f"\tR0 = [P5 + {M_ON1}];")
            e(f"\tCC = R0 == 0;")
            e(f"\tIF CC R4 = R0;")
            e(f"\tCC = R4 == 0;")
            e(f"\tIF !CC JUMP .Lsyr{tag};")
        e(f".Lsyd{tag}:")
    if boost:
        lvl(0, "R6", sfx)
        lvl(1, "R3", sfx)
        for k in range(3):
            node32_row(NODE_B[3 * k:3 * k + 3], "R2")
            e(f"\t[P3 + {8 * k}] = R2; [P4 + {32 + 4 * k}] = R2;")
        node32_row(NODE_E, "R7")
        e(f".Lme{tag}:")
        e("\tP3 += 24;")
    else:
        e("\tR0 = [P5 + 12];")                    # ga
        e("\tR1 = [P5 + 16];")                    # gb
        e("\tR6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;")
        e("\tR3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;")
        e("\tR6 = R6 >>> 15 || R2 = [I0++] || NOP;")
        e("\tR3 = R3 >>> 15;")
        e("\tA1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;")
        e("\tA1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;")
        e("\tR5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;")
        e("\tA1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);")
        e("\tA1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);")
        e("\tR1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);")
        e("\tR4 = R4 >>> 15;")
        e("\tR5 = R5 >>> 15 || [P3] = R4 || NOP;")
        e("\tR0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;")
        e("\tR7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;")
        e("\t[P4 + 32] = R4;")
        e("\t[P4 + 36] = R5;")
        e("\tP3 += 24;")
        e(f".Lme{tag}:")
        e("\t[P4 + 40] = R0;")
    e("\tJUMP.L .Llinemod_out;")
    if fast:
        osc_fast_rare(1, "R3", tag, sync=(ty == 3))
        osc_fast_rare(0, "R6", tag)
        if ty == 3:
            e(f".Lsyf{tag}:")
            e(f"\tR0 = 0;")
            e(f"\t[P5 + {M_FLAG}] = R0;")
            sync_restart(tag, f".Lsyd{tag}")
    elif ty == 3:                                  # SYNC, general: the restart
        e(f".Lsyr{tag}:")
        sync_restart(tag, f".Lsyd{tag}")
e("")
e("\t.align 4")
e("\t.global _il_line_mod")
e("\t.type _il_line_mod, STT_FUNC")
e("_il_line_mod:")
e("\t[--SP] = (R7:4, P5:3);")
e("\tP5 = R0;")
e("\tP4 = [P5 + 0];")
e("\tP3 = [P5 + 4];")
e("\tP0 = [P5 + 44];")
e("\tP1 = [P5 + 48];")
e("\tR0 = [P5 + 8]; CC = R0 <= 0;")
e("\tIF !CC JUMP .Llinemod_go;")
e("\tJUMP.L .Llinemod_end;")
e(".Llinemod_go:")
e("\tP2 = R0;")
e("\tR7 = [P4 + 24];")
e("\tR0 = 0;")
e(f"\t[P5 + {M_FLAG}] = R0;")
e(f"\tR1 = [P5 + {M_TYPE}];")                      # msel: type + 4 fast + 8 boost
e("\tCC = BITTST (R1, 3);")
e("\tIF CC JUMP .Lsel_b;")
for k, (h, l) in enumerate(PAIRS):                  # the MAC node's coefficient pairs (the no-boost loops)
    e(f"\tR0.H = {h}; R0.L = {l}; [P5 + {LA_COEF + 4 * k}] = R0;")
e(f"\tR0 = P5; R0 += {LA_COEF // 2}; R0 += {LA_COEF // 2}; I0 = R0; B0 = R0; L0 = 24;")
def pick(boost):
    for fast in (1, 0):
        lab = f".Lsel_{boost}{fast}"
        e(f"{lab}:" if fast == 0 else "")
        if fast == 1:
            e("\tCC = BITTST (R1, 2);")
            e(f"\tIF !CC JUMP .Lsel_{boost}0;")
        for ty in (0, 1, 2):
            e(f"\tR0 = {ty + 4 * fast + 8 * boost} (X); CC = R1 == R0; IF !CC JUMP .Lsn{ty}{fast}{boost};")
            e(f"\tJUMP.L .Lmod{ty}{fast}{boost};")
            e(f".Lsn{ty}{fast}{boost}:")
        e(f"\tJUMP.L .Lmod3{fast}{boost};")
pick(0)
e(".Lsel_b:")
pick(1)
for boost in (0, 1):
    for fast in (1, 0):
        for ty in range(4): mod_loop(ty, fast, boost)
e(".Llinemod_out:")
e("\t[P4 + 24] = R7;")
e(".Llinemod_end:")
e("\tL0 = 0;")
e("\t(R7:4, P5:3) = [SP++];")
e("\tRTS;")
e("\t.size _il_line_mod, .-_il_line_mod")
# ---------------------------------------------------------------- il_line_bf (v0.18): il_line_b's work, both layers FWD /
# TRIG and no crossfade: il_line_m's fast oscillator (loop or end in its rare path) instead of the generic one, then
# il_lvl's soft knee and the node by 32-bit multiplies as il_line_b. Bit for bit il_line_x_c (no modulation).
e("")
e("\t.align 4")
e("\t.global _il_line_bf")
e("\t.type _il_line_bf, STT_FUNC")
e("_il_line_bf:")
e("\t[--SP] = (R7:4, P5:3);")
e("\tP5 = R0;")
e("\tP4 = [P5 + 0];")
e("\tP3 = [P5 + 4];")
e("\tP0 = [P5 + 44];")
e("\tP1 = [P5 + 48];")
e("\tR0 = [P5 + 8]; CC = R0 <= 0;")
e("\tIF !CC JUMP .Llinebf_go;")
e("\tJUMP.L .Llinebf_end;")
e(".Llinebf_go:")
e("\tP2 = R0;")
e("\tR7 = [P4 + 24];")
e("\tLSETUP (.Llbbf, .Llebf) LC0 = P2;")
e(".Llbbf:")
osc_fast(0, "P0", "R6", "bf")
osc_fast(1, "P1", "R3", "bf")
lvl(0, "R6", "_bf")
lvl(1, "R3", "_bf")
for k in range(3):
    node32_row(NODE_B[3 * k:3 * k + 3], "R2")
    e(f"\t[P3 + {8 * k}] = R2; [P4 + {32 + 4 * k}] = R2;")
node32_row(NODE_E, "R7")
e(".Llebf:")
e("\tP3 += 24;")
e("\t[P4 + 24] = R7;")
e(".Llinebf_end:")
e("\t(R7:4, P5:3) = [SP++];")
e("\tRTS;")
osc_fast_rare(0, "R6", "bf")
osc_fast_rare(1, "R3", "bf")
e("\t.size _il_line_bf, .-_il_line_bf")
e("\t.popsection")
# argv: [out.s] [out.h]: the assembly for the simulator's tests, and the same as illusions.cpp's top-level asm
text = "\n".join(out) + "\n"
open(sys.argv[1] if len(sys.argv) > 1 else "illusions_filt_bfin.s", "w").write(text)
if len(sys.argv) > 2:
    open(sys.argv[2], "w").write("""// illusions_filt_bfin.h (v0.8): written by opt/asm/gen_filt.py, do not edit by hand. The render's sample loop by hand in
// Blackfin assembly, bit for bit the C of illusions_dsp.h (il_filt_c, il_line_c, il_line_x_c): il_filt_m (the filter G,
// the coupling C182 and the output, a sample a turn), il_line_m (the DOC and the voice line, a DOC frame of 3 samples a
// turn; FWD / TRIG, no boost), il_line_x (the same with the PLAY MODEs), il_line_b (with a VOLUME boost), il_line_mod
// (v0.18: oscillator 2 modulating oscillator 1, il_frame_mod; proved against its C by opt/asm/fuzz18.cpp, mod_render.cpp),
// il_line_bf (v0.18: il_line_b's work with both layers FWD / TRIG and no crossfade, faster).
// Proved in the GNU Blackfin simulator against v0.7's C (opt/asm/bitexact8.cpp). Included once, by illusions.cpp.
#pragma once
#if defined(__bfin__)
__asm__(R"IL(
""" + text + """)IL");
#endif
""")
