# gen_filt50.py (illusions v0.50): writes the sound's hand-written Blackfin assembly and the filter's tables.
#   python3 gen_filt50.py <illusions_tables.h> <out.s> <illusions_filt_tab.h> [<illusions_filt_bfin.h>]
# This file: il_filt_m (the filter G, the coupling C182, the output), from gen_filt.py (v0.8). gen_line50.py: everything else.
# v0.50's filter: the correction and tanh tables already shifted (IL_CORR12, IL_TANH12), and other work put between an index and its use.
import sys, re, os
# the tables: pack/illusions/illusions_tables.h (from opt/asm/), else illusions_tables.h here
_t = open(sys.argv[1]).read()
TSTEP = 4 * 1025
C_AC = int(re.search(r"#define IL_C_AC (\d+)", _t).group(1))
def _arr(n): return [int(x) for x in re.search(n + r"\[\d+\] = \{([^}]*)\}", _t).group(1).split(",")]
# the local block on the stack (P4): the states and the constants of the block
S = [0, 4, 8, 12]; T = [16, 20, 24, 28]
AC, ARGS = 32, 36
XMAX, XMIN, IN11, KM, NKSH, LIM, NLIM, TOP, TOP2, TOP3, TOP4, CAC, DMAX, DMIN, GAIN = range(40, 100, 4)   # the order I3 reads them
FRAME = 100                                         # the work block: 25 words

out = []
def e(s): out.append(s)

# v2: parallel issue. Registers in the loop: R0 the chain (u, then each stage's t), R1 the next stage's old t (I1, circular
# over T0..T3), R2..R4 scratch, R5 = 2^27 + 2^15 (the table index: u = (s + R5) >>> 16 = i + 2048), R6 = gm, R7 = -sh;
# P0 the tanh table's centre, P1 IL_CORR, P2 an index, P3 out, P4 the states, P5 = 4096 (the index's top);
# I2 circular over S0..S3 (old s), I3 circular over the block's constants (in order of use).
CONSTS_U = ["XMAX", "XMIN", "IN11", "KM", "NKSH", "LIM", "NLIM", "TOP", "TOP2", "TOP3", "TOP4", "CAC", "DMAX", "DMIN"]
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
    e(f"\tR4 = R3 + R5 (NS) || R2 = [I3++] || NOP;")               # v0.50: 4096 in R2: the index is not waited for twice
    e(f"\tR4 = R4 >>> 16;")                                             # u = i + 2048
    e(f"\tP2 = R4;")
    e(f"\tCC = R4 <= R2 (IU);")
    e(f"\tIF !CC JUMP .Lclamp_{tag}{i};")
    e(f".Lback_{tag}{i}:")
    e(f"\tP2 = P1 + (P2 << 2);")
    e(f"\tR4 = [P2];")                                                  # v0.50: IL_CORR12, the correction x 4096
    e(f"\tR0 = R4 + R3 (NS) || [P4 + {S[i]}] = R3 || NOP;")              # t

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
    e(f"\tR2 = R0 << 1;")                                               # the fraction, 16 bits
    e(f"\tP2 = P0 + (P2 << 2);")
    e(f"\tR4 = W[P2 + {TSTEP}] (Z);")                                  # v0.50: IL_TANH12: the steps x 256 behind the values x 4096
    e(f"\tR4.L = R4.L * R2.L (TFU) || R3 = [P2] || NOP;")
    e(f"\tR4 = R4 << 4;")
    e(f"\tR0 = R3 + R4 (NS);")                                          # u, Q26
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
e("\tP4 = [P5 + 32];")                             # the work block (25 words)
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
e("\tR0 = 4096 (X); [P4 + %d] = R0; [P4 + %d] = R0; [P4 + %d] = R0; [P4 + %d] = R0;" % (TOP, TOP2, TOP3, TOP4))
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
import gen_line50
TXT, PAIRS = gen_line50.make(_t)
_f = "\n".join(out) + "\n\t.popsection\n"
_tan = _arr("IL_TANH"); _cor = _arr("IL_CORR")
_dif = [b - a for a, b in zip(_tan, _tan[1:])] + [0]
assert min(_dif) >= 0 and max(_dif) <= 128
def _tab(t, n, v): return f"static const {t} {n}[{len(v)}] = {{{','.join(map(str, v))}}};\n"
_steps = [d * 256 for d in _dif]
open(sys.argv[2], "w").write(_f + TXT)
open(sys.argv[3], "w").write("""// illusions_filt_tab.h (v0.50): written by opt/asm/gen_filt50.py, do not edit by hand. The filter's tables as its assembly reads
// them: IL_CORR12 = IL_CORR x 4096; IL_TANH12 = IL_TANH x 4096, then the steps to the next value x 256 (1025 further).
#pragma once
""" + _tab("int", "IL_CORR12", [c << 12 for c in _cor]) + _tab("int", "IL_TANH12", [a << 12 for a in _tan] + _steps)
 + _tab("int", "IL_NODE_PAIRS", [(h << 16) | l for h, l in PAIRS] + [0x00010001]))
if len(sys.argv) > 4: open(sys.argv[4], "w").write("""// illusions_filt_bfin.h (v0.50): written by opt/asm/gen_filt50.py, do not edit by hand. The sound's loops by hand in Blackfin
// assembly, bit for bit the C of illusions_dsp.h: il_filt_m (the filter G, the coupling C182 and the output), the voice line in
// passes (il_osc_m, il_node_m, il_lvl_m, il_nodeb_m, il_ring_m, il_am_m, il_fm_m; before v0.50: il_line_m / _x / _b / _bf / _mod),
// il_fade_m (a Drop's fade, from IllusionsDrums), il_width_m, il_out_m, il_udiv_m; and for the page il_minmax_m, il_col_m,
// il_fill_m. Proved in the GNU Blackfin simulator by opt/check50. Included once, by illusions.cpp.
#pragma once
#if defined(__bfin__)
__asm__(R"IL(
""" + _f + TXT + """)IL");
#endif
""")
