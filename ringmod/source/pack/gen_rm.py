# gen_rm.py (The Ring v0.12): writes the channel pass by hand in Blackfin assembly, bit for bit rm_channel_c of
# ringmod_dsp.h. One routine, rm_chan_bfin(const RmChanArgs*), two loops:
#   INT  the internal carrier: tu = RM_AUDIO_LEAK - carrier within 16 bits, so the ring and the MIX take the 16 x 16 and
#        dual 16 x 16 multiplies
#   EXT  the live input as the carrier: tu up to 32,779, so the ring and ring x f take 32-bit multiplies
# The C picks rm_chan_bfin only when every f of the block's MIX ramp is 1..32767 (else rm_channel_c runs).
# python3 gen_rm.py <out.s> [<out.h>]: the .s for the simulator's tests, the .h for the pack (the same text in a top-level
# asm, included once by ringmod.cpp). Constants are read from ringmod_tables.h.
import sys, re, os

here = os.path.dirname(os.path.abspath(__file__))
tp = os.environ.get("RM_TABLES") or os.path.join(here, "ringmod_tables.h")
T = open(tp).read()
def const(n): return int(re.search(r"static const int " + n + r" = (-?\d+);", T).group(1))
A_IN, A_WET, A_DC = const("RM_A_IN"), const("RM_A_WET"), const("RM_A_DC")
WET_ARG, DRY_ARG, OUT_GAIN = const("RM_WET_ARG"), const("RM_DRY_ARG"), const("RM_OUT_GAIN")
BLEED = const("RM_BLEED")
for a in (A_IN, A_WET, A_DC): assert 32768 - 128 < a < 32768     # the filters' x*(-k) stays far inside 32 bits

# rm_mulq15(x, c) = (x >> 15) * c + (((x & 0x7fff) * c + 16384) >> 15) = floor((x c + 2^14) / 2^15)
#               = x + ((2^14 - x k) >> 15) with k = 32768 - c, exactly, while x k fits 32 bits (|x| < 2^24 here)
RAIL_HI, RAIL_LO = 445645, -425984
SC_KNEE = 29491

# the work block on the stack (P4): states, ramps, then the constants that I0 reads in turn
IN_X1, IN_Y1, WET_X1, WET_Y1, DC_X1, DC_Y1, G, GS, C, CS, PK, F, FS, ARGP, RCNT = range(0, 60, 4)
KBASE = 64
STREAM = [("NK_IN", -(32768 - A_IN)), ("RAIL_OFF", -RAIL_LO), ("RAIL_RANGE", RAIL_HI - RAIL_LO),
          ("NK_WET", -(32768 - A_WET)), ("C_WET", WET_ARG), ("C_DRY", DRY_ARG), ("TMAX", 16383), ("TMIN", -16384),
          ("M63", 63), ("BLEED", BLEED), ("OUTG", OUT_GAIN), ("NK_DC", -(32768 - A_DC)),
          ("SC_OFF", SC_KNEE), ("SC_RANGE", 2 * SC_KNEE)]
# the hot loops (DRIVE clipping most samples): the rails inline, no branch
STREAM_HOT = [("NK_IN", -(32768 - A_IN)), ("RAIL_HI", RAIL_HI), ("RAIL_LO", RAIL_LO), ("TMAX", 16383), ("M63", 63),
              ("K_RAIL", 52429)] + STREAM[3:]
KHOT = 4 * len(STREAM)                             # in RM_KSTREAM (a read-only C table the C hands over): cool, then hot
FRAME = 64

# RmChanArgs (ringmod_dsp.h; offsets checked there by static_asserts)
A_CH, A_AUDIO, A_TU, A_FRAMES, A_F0, A_FS, A_G0, A_GS, A_C0, A_CS, A_PEAK, A_TANH, A_EXT, A_DUP, A_HOT, A_RAILS, A_KS = range(0, 68, 4)

out = []
def e(s): out.append(s)
used = []
def k(name):                       # the next constant of the stream: checks that each loop reads them in STREAM's order
    used.append(name); return "[I0++]"

def tanh_generic(rin, rout, rt):
    # rout = rm_tanh(rin) (Q12 in, Q15 out) for the slow paths: rin, rt scratch, P2 scratch; P3 = &RM_TANH2[256]
    e(f"\t{rt} = 16383 (X);")
    e(f"\t{rin} = MIN ({rin}, {rt});")
    e(f"\t{rt} = -16384 (X);")
    e(f"\t{rin} = MAX ({rin}, {rt});")
    e(f"\t{rt} = {rin} >>> 6;")
    e(f"\tP2 = {rt};")
    e(f"\t{rt} = 63 (X);")
    e(f"\t{rin} = {rin} & {rt};")
    e(f"\tP2 = P3 + (P2 << 2);")
    e(f"\t{rt} = [P2];")
    e(f"\t{rout} = {rt}.H * {rin}.L (IS);")
    e(f"\t{rout} = {rout} >>> 6;")
    e(f"\t{rt} = {rt}.L (X);")
    e(f"\t{rout} = {rout} + {rt};")

def body(tag, ext, hot, dup):
    used.clear()
    e(f"\tLSETUP (.Lb_{tag}, .Le_{tag}) LC0 = P2;")
    e(f".Lb_{tag}:")
    # ---- the input high-pass: vin, then vh = a + ((2^14 - a k) >> 15), a = in_y1 + vin - in_x1
    e(f"\tR0 = [P0];")                                                         # x, Q1.31
    e(f"\tR1 = R0 >>> 14 || R2 = [P4 + {IN_Y1}] || R5 = {k('NK_IN')};")
    e(f"\tR0 = R0 >>> 17 || R3 = [P4 + {IN_X1}] || NOP;")
    e(f"\tR0 = R1 - R0 (NS);")                                                # vin
    e(f"\tR2 = R2 + R0 (NS) || [P4 + {IN_X1}] = R0 || NOP;")
    e(f"\tR2 = R2 - R3 (NS) || R4 = [P4 + {G}] || NOP;")                      # a; g
    e(f"\tR1 = R2;")
    e(f"\tR1 *= R5;")
    e(f"\tR1 = R1 + R7 (NS) || R3 = [P4 + {GS}] || NOP;")                     # R7 = 2^14
    e(f"\tR1 = R1 >>> 15;")
    e(f"\tR2 = R2 + R1 (NS);")                                                # vh
    # ---- DRIVE: vd = ((vh >> 2) g) >> 6, then the rails (out of line)
    e(f"\tR1 = R2 >>> 2 || [P4 + {IN_Y1}] = R2 || NOP;")
    e(f"\tR1 *= R4;")
    e(f"\tR4 = R4 + R3 (NS) || R5 = {k('RAIL_HI' if hot else 'RAIL_OFF')} || NOP;")
    if not hot:
        e(f"\tR1 = R1 >>> 6 || [P4 + {G}] = R4 || R6 = {k('RAIL_RANGE')};")      # vd
        e(f"\tR2 = R1 + R5 (NS) || R4 = [P4 + {PK}] || NOP;")
        e(f"\tCC = R2 <= R6 (IU);")                                          # -425984 <= vd <= 445645
        e(f"\tIF !CC JUMP .Lrail_{tag};")
        e(f".Lrb_{tag}:")
    else:
        # the rails with no branch: cl = clamp(vd), d = vd - cl, s = (52429 tanh((5|d|) >> 6)) >> 15 (0 when d = 0),
        # vd = cl + s above, cl - s below
        e(f"\tR1 = R1 >>> 6 || [P4 + {G}] = R4 || R6 = {k('RAIL_LO')};")     # vd (R5 = RAIL_HI)
        e(f"\tR2 = MIN (R1, R5) || R4 = [P4 + {PK}] || R5 = {k('TMAX')};")
        e(f"\tR2 = MAX (R2, R6) || R6 = {k('M63')} || NOP;")                 # cl
        e(f"\tR3 = R1 - R2 (NS);")                                           # d
        e(f"\tCC = R3 == 0;")
        e(f"\tR0 = CC;")
        e(f"\tA1 += R0.L * R7.L (IS);")                                       # inside the rails: + 2^14
        e(f"\tR0 = ABS R3;")
        e(f"\tR1 = R0 << 2;")
        e(f"\tR1 = R1 + R0 (NS);")
        e(f"\tR1 = R1 >>> 6;")
        e(f"\tR1 = MIN (R1, R5);")                                           # >= 0: no MAX
        e(f"\tR0 = R1 >>> 6;")
        e(f"\tP2 = R0;")
        e(f"\tR1 = R1 & R6;")
        e(f"\tP2 = P3 + (P2 << 2);")
        e(f"\tCC = R3 < 0;")                                                 # the side (kept to the IF below)
        e(f"\tR0 = [P2];")
        e(f"\tR6 = R0.H * R1.L (IS) || R5 = {k('K_RAIL')} || NOP;")
        e(f"\tR6 = R6 >>> 6;")
        e(f"\tR0 = R0.L (X);")
        e(f"\tR0 = R0 + R6 (NS);")
        e(f"\tR0 = R0.L * R5.L (FU);")
        e(f"\tR0 = R0 >> 15;")                                               # s
        e(f"\tR1 = R2 + R0;")
        e(f"\tR0 = R2 - R0;")
        e(f"\tIF CC R1 = R0;")                                               # vd
    # ---- LEVEL's peak, the wet high-pass
    e(f"\tR2 = ABS R1 || R3 = [P4 + {WET_Y1}] || R5 = {k('NK_WET')};")
    e(f"\tR4 = MAX (R4, R2) || R6 = [P4 + {WET_X1}] || NOP;")
    e(f"\tR3 = R3 + R1 (NS) || [P4 + {PK}] = R4 || NOP;")
    e(f"\tR3 = R3 - R6 (NS) || [P4 + {WET_X1}] = R1 || NOP;")                # b
    e(f"\tR2 = R3;")
    e(f"\tR2 *= R5;")
    e(f"\tR2 = R2 + R7 (NS) || R5 = {k('C_WET')} || NOP;")
    e(f"\tR2 = R2 >>> 15 || R6 = {k('C_DRY')} || NOP;")
    e(f"\tR3 = R3 + R2 (NS);")                                                # vw
    e(f"\t[P4 + {WET_Y1}] = R3;")
    # ---- the OTAs' tanh arguments, both lookups interleaved (the pair table: d = t1 - t0 high, t0 low)
    e(f"\tR3 *= R5;")
    e(f"\tR1 *= R6;")
    e(f"\tR3 = R3 >>> 16 || R5 = {k('TMAX')} || NOP;")                        # aw
    e(f"\tR1 = R1 >>> 16 || R6 = {k('TMIN')} || NOP;")                        # ad
    e(f"\tR3 = MIN (R3, R5) || R0 = [P1++] || NOP;")                          # tu = LEAK - carrier
    e(f"\tR1 = MIN (R1, R5);")
    e(f"\tR3 = MAX (R3, R6);")
    e(f"\tR1 = MAX (R1, R6) || R5 = {k('M63')} || NOP;")
    # the indices go to P2 / P5 as early as they can: an address register written by an ALU stalls a load that uses it
    # within a few instructions on the unit (the simulator does not count it)
    e(f"\tR2 = R3 >>> 6;")
    e(f"\tP2 = R2;")
    e(f"\tR4 = R1 >>> 6;")
    e(f"\tP5 = R4;")
    e(f"\tP2 = P3 + (P2 << 2);")
    e(f"\tR3 = R3 & R5;")                                                     # fw
    e(f"\tP5 = P3 + (P5 << 2);")
    e(f"\tR1 = R1 & R5;")                                                     # fd
    e(f"\tR2 = [P2];")
    e(f"\tR4 = [P5];")
    e(f"\tR6 = R2.H * R3.L (IS);")
    e(f"\tR5 = R4.H * R1.L (IS);")
    e(f"\tR6 = R6 >>> 6;")
    e(f"\tR5 = R5 >>> 6;")
    e(f"\tR2 = R2.L (X);")
    e(f"\tR4 = R4.L (X);")
    e(f"\tR2 = R2 + R6 (NS) || R3 = [P4 + {F}] || R1 = {k('BLEED')};")       # F: 32768 - f high, f low
    e(f"\tR4 = R4 + R5 (NS);")                                                # td
    e(f"\tR2 = R2 - R1 (NS) || R5 = [P4 + {FS}] || NOP;")                     # tw
    # ---- the ring and the MIX
    if not ext:
        e(f"\tR0 = R2.L * R0.L (IS);")
        e(f"\tR0 = R0 >>> 15;")                                               # ring, within 16 bits
        e(f"\tR6 = PACK (R4.L, R0.L);")
        e(f"\tR1 = R6.H * R3.H, R0 = R6.L * R3.L (IS);")                      # td (32768 - f), ring f
    else:
        e(f"\tR0 *= R2;")
        e(f"\tR0 = R0 >>> 15;")                                               # ring, up to 32,770
        e(f"\tR6 = R3.L (Z);")
        e(f"\tR0 *= R6;")
        e(f"\tR1 = R4.L * R3.H (IS);")
    e(f"\tR3 = R3 +|+ R5 || R6 = {k('OUTG')} || NOP;")
    e(f"\tR1 = R1 >>> 15 || [P4 + {F}] = R3 || NOP;")
    e(f"\tR0 = R0 >>> 15 || R3 = [P4 + {C}] || NOP;")
    e(f"\tR0 = R0 + R1 (NS) || R4 = [P4 + {CS}] || NOP;")                     # sum
    e(f"\tR0 *= R6;")
    e(f"\tR0 = R0 >>> 14;")
    e(f"\tR0 *= R3;")
    e(f"\tR3 = R3 + R4 (NS) || R1 = [P4 + {DC_Y1}] || R5 = {k('NK_DC')};")
    e(f"\tR0 = R0 >>> 14 || [P4 + {C}] = R3 || NOP;")                         # y
    # ---- the DC blocker, the soft clipper (out of line), the output
    e(f"\tR1 = R1 + R0 (NS) || R2 = [P4 + {DC_X1}] || NOP;")
    e(f"\tR1 = R1 - R2 (NS) || [P4 + {DC_X1}] = R0 || NOP;")
    e(f"\tR2 = R1;")
    e(f"\tR2 *= R5;")
    e(f"\tR2 = R2 + R7 (NS) || R5 = {k('SC_OFF')} || NOP;")
    e(f"\tR2 = R2 >>> 15 || R6 = {k('SC_RANGE')} || NOP;")
    e(f"\tR1 = R1 + R2 (NS);")                                                # yd
    e(f"\tR2 = R1 + R5 (NS) || [P4 + {DC_Y1}] = R1 || NOP;")
    e(f"\tCC = R2 <= R6 (IU);")                                              # |yd| <= 29491
    e(f"\tIF !CC JUMP .Lsoft_{tag};")
    e(f".Lsb_{tag}:")
    e(f"\tR0 = R1 << 16;")
    if dup: e(f"\t[I1++] = R0;")                                            # the mono shortcut's right side
    e(f".Le_{tag}:")
    e(f"\t[P0++] = R0;")
    e(f"\tJUMP.L .Ldone;")
    assert used == [n for n, _ in (STREAM_HOT if hot else STREAM)], (tag, used)
    if not hot: rails(tag)
    soft(tag)

def rails(tag):
    # ---- the rails: vd = 445645 + ((52429 tanh(((vd - 445645) 5) >> 6)) >> 15), and below the same mirrored
    e(f".Lrail_{tag}:")
    e(f"\tR0 = [P4 + {RCNT}];")                                             # counted: the C picks the hot loop
    e(f"\tR0 += 1;")
    e(f"\t[P4 + {RCNT}] = R0;")
    e(f"\tCC = R2 < 0;")
    e(f"\tIF CC JUMP .Lrlo_{tag};")
    e(f"\tR0.H = {(RAIL_HI >> 16) & 0xffff:#x}; R0.L = {RAIL_HI & 0xffff:#x};")
    e(f"\tR2 = R1 - R0 (NS);")
    e(f"\tR3 = R2 << 2;")
    e(f"\tR2 = R2 + R3;")
    e(f"\tR2 >>>= 6;")
    tanh_generic("R2", "R3", "R5")
    e(f"\tR5 = 52429 (Z);")
    e(f"\tR3 = R3.L * R5.L (FU);")
    e(f"\tR3 >>= 15;")
    e(f"\tR1 = R0 + R3;")
    e(f"\tJUMP .Lrb_{tag};")
    e(f".Lrlo_{tag}:")
    e(f"\tR0.H = {(RAIL_LO >> 16) & 0xffff:#x}; R0.L = {RAIL_LO & 0xffff:#x};")
    e(f"\tR2 = R0 - R1 (NS);")
    e(f"\tR3 = R2 << 2;")
    e(f"\tR2 = R2 + R3;")
    e(f"\tR2 >>>= 6;")
    tanh_generic("R2", "R3", "R5")
    e(f"\tR5 = 52429 (Z);")
    e(f"\tR3 = R3.L * R5.L (FU);")
    e(f"\tR3 >>= 15;")
    e(f"\tR1 = R0 - R3;")
    e(f"\tJUMP .Lrb_{tag};")

def soft(tag):
    # ---- the soft clipper: |y| > 29491 -> 29491 + ((3277 tanh(over + over / 4)) >> 15), the sign kept
    e(f".Lsoft_{tag}:")
    e(f"\tR2 = ABS R1;")
    e(f"\tR0 = {SC_KNEE} (X);")
    e(f"\tR2 = R2 - R0;")
    e(f"\tR3 = R2 >>> 2;")
    e(f"\tR2 = R2 + R3;")
    tanh_generic("R2", "R3", "R5")
    e(f"\tR5 = 3277 (X);")
    e(f"\tR3 = R3.L * R5.L (IS);")
    e(f"\tR3 >>>= 15;")
    e(f"\tR3 = R3 + R0;")
    e(f"\tCC = R1 < 0;")
    e(f"\tR2 = -R3;")
    e(f"\tIF CC R3 = R2;")
    e(f"\tR1 = R3;")
    e(f"\tJUMP .Lsb_{tag};")

def setk(reg, v):
    v &= 0xffffffff
    e(f"\t{reg}.H = {v >> 16:#x}; {reg}.L = {v & 0xffff:#x};")

e("/* rm_chan_bfin (The Ring v0.12): written by gen_rm.py, do not edit by hand. The channel pass (input high-pass, DRIVE")
e("   and the rails, LEVEL's peak, the wet high-pass, the OTAs, the ring, MIX, the take-back, the DC blocker, the soft")
e("   clipper) of one side's block, a sample a turn; bit for bit rm_channel_c of ringmod_dsp.h. R0: const RmChanArgs*. */")
e("\t.pushsection .text")
e("\t.align 4")
e("\t.global _rm_chan_bfin")
e("\t.type _rm_chan_bfin, STT_FUNC")
e("_rm_chan_bfin:")
e("\t[--SP] = (R7:4, P5:3);")
e(f"\tP1 = -{FRAME} (X);")
e("\tSP = SP + P1;")
e("\tP4 = SP;")
e("\tP5 = R0;")
e(f"\t[P4 + {ARGP}] = R0;")
e(f"\tP0 = [P5 + {A_CH}];")
for off in (IN_X1, IN_Y1, WET_X1, WET_Y1, DC_X1, DC_Y1):
    e(f"\tR0 = [P0 + {off}]; [P4 + {off}] = R0;")
for src, dst in ((A_G0, G), (A_GS, GS), (A_C0, C), (A_CS, CS)):
    e(f"\tR0 = [P5 + {src}]; [P4 + {dst}] = R0;")
e(f"\tP0 = [P5 + {A_PEAK}];")
e(f"\tR0 = [P0]; [P4 + {PK}] = R0;")
e(f"\tR0 = [P5 + {A_F0}];")                                  # F = (32768 - f0) high, f0 low
e("\tR1 = 0x4000 (X);")
e("\tR1 = R1 + R1;")
e("\tR1 = R1 - R0;")
e("\tR0 = PACK (R1.L, R0.L);")
e(f"\t[P4 + {F}] = R0;")
e(f"\tR0 = [P5 + {A_FS}];")                                  # FS = -fs high, fs low
e("\tR1 = -R0;")
e("\tR0 = PACK (R1.L, R0.L);")
e(f"\t[P4 + {FS}] = R0;")
e("\tR0 = 0;")
e(f"\t[P4 + {RCNT}] = R0;")
e("\tA1 = 0;")
e(f"\tP3 = [P5 + {A_TANH}];")                                # &RM_TANH2[0]; the centre is entry 256
e("\tP2 = 1024;")
e("\tP3 = P3 + P2;")
e(f"\tP0 = [P5 + {A_AUDIO}];")
e(f"\tP1 = [P5 + {A_TU}];")
e("\tR7 = 0x4000 (X);")
# which loop: ext (EXT), hot (the rails inline), dup (the mono shortcut writes the right side too; INT only)
LOOPS = [("i", False, False, False), ("id", False, False, True), ("h", False, True, False), ("hd", False, True, True),
         ("x", True, False, False), ("xh", True, True, False)]
e(f"\tR1 = [P5 + {A_HOT}];")
e("\tCC = R1 == 0;")
e(f"\tP2 = [P5 + {A_KS}];")
e(f"\tR2 = {4 * len(STREAM)};")
e("\tIF CC JUMP .Lcool;")
assert KHOT < 64
e(f"\tP2 += {KHOT};")
e(f"\tR2 = {4 * len(STREAM_HOT)};")
e(".Lcool:")
e("\tI0 = P2;")
e("\tB0 = P2;")
e("\tL0 = R2;")
e(f"\tR0 = [P5 + {A_EXT}];")
e(f"\tR2 = [P5 + {A_DUP}];")
e("\tI1 = R2;")
e(f"\tP2 = [P5 + {A_FRAMES}];")
for line in ["CC = R0 == 0;", "IF CC JUMP .Lnx;", "CC = R1 == 0;", "IF CC JUMP .Lgx;", "JUMP.L .Lgo_xh;",
             ".Lgx:", "JUMP.L .Lgo_x;", ".Lnx:", "CC = R2 == 0;", "IF CC JUMP .Lnd;", "CC = R1 == 0;", "IF CC JUMP .Lgid;",
             "JUMP.L .Lgo_hd;", ".Lgid:", "JUMP.L .Lgo_id;", ".Lnd:", "CC = R1 == 0;", "IF CC JUMP .Lgi;", "JUMP.L .Lgo_h;",
             ".Lgi:", "JUMP.L .Lgo_i;"]:
    e(line if line.endswith(":") else "\t" + line)
for tag, ext, hot, dup in LOOPS:
    e(f".Lgo_{tag}:")
    body(tag, ext, hot, dup)
e(".Ldone:")
e(f"\tP5 = [P4 + {ARGP}];")
e(f"\tP0 = [P5 + {A_CH}];")
for off in (IN_X1, IN_Y1, WET_X1, WET_Y1, DC_X1, DC_Y1):
    e(f"\tR0 = [P4 + {off}]; [P0 + {off}] = R0;")
e(f"\tP0 = [P5 + {A_PEAK}];")
e(f"\tR0 = [P4 + {PK}]; [P0] = R0;")
e(f"\tR0 = [P5 + {A_HOT}];")
e("\tCC = R0 == 0;")
e(f"\tR0 = [P4 + {RCNT}];")
e("\tIF CC JUMP .Lcounted;")
e("\tR1 = A1.W;")
e("\tR1 >>= 14;")
e(f"\tR0 = [P5 + {A_FRAMES}];")
e("\tR0 = R0 - R1;")
e(".Lcounted:")
e(f"\t[P5 + {A_RAILS}] = R0;")
e("\tL0 = 0;")
e(f"\tP1 = {FRAME} (X);")
e("\tSP = SP + P1;")
e("\t(R7:4, P5:3) = [SP++];")
e("\tRTS;")
e("\t.size _rm_chan_bfin, .-_rm_chan_bfin")
e("\t.popsection")

# ---- rm_car_bfin(const RmCarArgs*): the carrier pass, bit for bit rm_carrier_c of ringmod_dsp.h. Three loops:
#   mode 0  the internal carrier, one side: tu0 = LEAK - carrier(phase)
#   mode 1  the internal carrier and the right one OFFSET from it: tu0, tu1 = LEAK - carrier(phase + off)
#   mode 2  the live input (stereo words in turn): tu = LEAK - tanh(((x >> 16) RM_EXT_ARG) >> 16), no clamp needed
#           (|argument| <= 11,469 < 16,384)
# RmCarArgs: tu0 0, tu1 4, frames 8, phase 12, c_inc 16, inc_step 20, off 24, off_step 28, car2 32, tanh2 36, ext 40,
# mode 44; phase, c_inc, off written back (modes 0, 1).
EXT_ARG = const("RM_EXT_ARG"); LEAK = const("RM_AUDIO_LEAK")
assert 0 < EXT_ARG < 32768 and (32768 * EXT_ARG) >> 16 < 16384 and 0 < LEAK < 64
e("")
e("/* rm_car_bfin (v0.12): written by gen_rm.py. The carrier pass; bit for bit rm_carrier_c. R0: RmCarArgs*. */")
e("\t.pushsection .text")
e("\t.align 4")
e("\t.global _rm_car_bfin")
e("\t.type _rm_car_bfin, STT_FUNC")
e("_rm_car_bfin:")
e("\t[--SP] = (R7:4, P5:3);")
e("\tP4 = R0;")
e("\tP0 = [P4 + 0];")
e("\tP1 = [P4 + 4];")
e("\tP2 = [P4 + 8];")                                  # frames (> 0)
e("\tR0 = [P4 + 12];")
e("\tR1 = [P4 + 16];")
e("\tR2 = [P4 + 24];")
e("\tR3 = [P4 + 44];")
e("\tCC = R3 == 0;")
e("\tIF CC JUMP .Lcm0;")
e("\tCC = R3 == 1;")
e("\tIF CC JUMP .Lcm1;")
e("\tCC = R3 == 3;")
e("\tIF CC JUMP .Lcm3;")
# ---- mode 2: the live input
e("\tP3 = [P4 + 36];")
e("\tP5 = 1024;")
e("\tP3 = P3 + P5;")                                   # &RM_TANH2[256]
e("\tP0 = [P4 + 40];")                                 # ext
e("\tP1 = [P4 + 0];")                                  # tu0
e("\tP4 = [P4 + 4];")                                  # tu1 (the args are not needed again in this mode)
e(f"\tR7 = {EXT_ARG} (X);")
e("\tR6 = 6 (X);")                                     # EXTRACT pattern: bit 0, 6 bits
e("\tLSETUP (.Lcxb, .Lcxe) LC0 = P2;")
e(".Lcxb:")
e("\tR0 = [P0++];")
e("\tR1 = [P0++];")
e("\tR2 = PACK (R1.H, R0.H);")
e("\tR1 = R2.H * R7.L, R0 = R2.L * R7.L (IS);")
e("\tR0 = R0 >>> 16;")
e("\tR1 = R1 >>> 16;")
e("\tR2 = R0 >>> 6;")
e("\tR3 = R1 >>> 6;")
e("\tP2 = R2;")
e("\tP5 = R3;")
e("\tR0 = EXTRACT (R0, R6.L) (Z);")
e("\tR1 = EXTRACT (R1, R6.L) (Z);")
e("\tP2 = P3 + (P2 << 2);")
e("\tP5 = P3 + (P5 << 2);")
e("\tR2 = [P2];")
e("\tR3 = [P5];")
e("\tR4 = R2.H * R0.L (IS);")
e("\tR5 = R3.H * R1.L (IS);")
e("\tR4 = R4 >>> 6;")
e("\tR5 = R5 >>> 6;")
e("\tR2 = R2.L (X);")
e("\tR3 = R3.L (X);")
e("\tR2 = R2 + R4;")
e("\tR3 = R3 + R5;")
e("\tR2 = -R2;")
e("\tR3 = -R3;")
e(f"\tR2 += {LEAK};")
e(f"\tR3 += {LEAK};")
e("\t[P1++] = R2;")
e(".Lcxe:")
e("\t[P4++] = R3;")
e("\tJUMP .Lcdone;")
# ---- v0.13, mode 3: the unit's signal as the carrier (SIGNAL AS CARRIER): mode 2's loop on two planar arrays
# (RmCarArgs left 48, right 52); the right read through I1 (L1 is 0 by the ABI)
e(".Lcm3:")
e("\tP3 = [P4 + 36];")
e("\tP5 = 1024;")
e("\tP3 = P3 + P5;")
e("\tP0 = [P4 + 48];")                                 # left
e("\tR0 = [P4 + 52];")                                 # right
e("\tI1 = R0;")
e("\tP1 = [P4 + 0];")
e("\tP4 = [P4 + 4];")
e(f"\tR7 = {EXT_ARG} (X);")
e("\tR6 = 6 (X);")
e("\tLSETUP (.Lc3b, .Lc3e) LC0 = P2;")
e(".Lc3b:")
e("\tR0 = [P0++];")
e("\tR1 = [I1++];")
e("\tR2 = PACK (R1.H, R0.H);")
e("\tR1 = R2.H * R7.L, R0 = R2.L * R7.L (IS);")
e("\tR0 = R0 >>> 16;")
e("\tR1 = R1 >>> 16;")
e("\tR2 = R0 >>> 6;")
e("\tR3 = R1 >>> 6;")
e("\tP2 = R2;")
e("\tP5 = R3;")
e("\tR0 = EXTRACT (R0, R6.L) (Z);")
e("\tR1 = EXTRACT (R1, R6.L) (Z);")
e("\tP2 = P3 + (P2 << 2);")
e("\tP5 = P3 + (P5 << 2);")
e("\tR2 = [P2];")
e("\tR3 = [P5];")
e("\tR4 = R2.H * R0.L (IS);")
e("\tR5 = R3.H * R1.L (IS);")
e("\tR4 = R4 >>> 6;")
e("\tR5 = R5 >>> 6;")
e("\tR2 = R2.L (X);")
e("\tR3 = R3.L (X);")
e("\tR2 = R2 + R4;")
e("\tR3 = R3 + R5;")
e("\tR2 = -R2;")
e("\tR3 = -R3;")
e(f"\tR2 += {LEAK};")
e(f"\tR3 += {LEAK};")
e("\t[P1++] = R2;")
e(".Lc3e:")
e("\t[P4++] = R3;")
e("\tJUMP .Lcdone;")
# ---- mode 0: one side
e(".Lcm0:")
e("\tP3 = [P4 + 32];")                                 # RM_CARRIER2
e("\tR2 = [P4 + 20];")                                 # inc_step
e("\tR7.L = 0x0F08;")                                  # EXTRACT pattern: bit 15, 8 bits
e("\tLSETUP (.Lc0b, .Lc0e) LC0 = P2;")
e(".Lc0b:")
e("\tR3 = R0 >> 23;")
e("\tR4 = EXTRACT (R0, R7.L) (Z);")
e("\tP2 = R3;")
e("\tR0 = R0 + R1;")
e("\tP2 = P3 + (P2 << 2);")
e("\tR1 = R1 + R2;")
e("\tR5 = [P2];")
e("\tR3 = R5.H * R4.L (IS);")
e("\tR3 = R3 >>> 8;")
e("\tR5 = R5.L (X);")
e("\tR5 = R5 + R3;")
e("\tR5 = -R5;")
e(f"\tR5 += {LEAK};")
e(".Lc0e:")
e("\t[P0++] = R5;")
e("\tJUMP .Lcsave;")
# ---- mode 1: both sides, the right OFFSET
e(".Lcm1:")
e("\tP3 = [P4 + 32];")
e("\tR7.L = 0x0F08;")
e("\tLSETUP (.Lc1b, .Lc1e) LC0 = P2;")
e(".Lc1b:")
e("\tR3 = R0 >> 23;")
e("\tR4 = EXTRACT (R0, R7.L) (Z);")
e("\tP2 = R3;")
e("\tR3 = R0 + R2;")                                   # phase + off
e("\tP2 = P3 + (P2 << 2);")
e("\tR5 = R3 >> 23;")
e("\tR3 = EXTRACT (R3, R7.L) (Z);")
e("\tP5 = R5;")
e("\tR5 = [P2];")
e("\tP5 = P3 + (P5 << 2);")
e("\tR6 = R5.H * R4.L (IS);")
e("\tR6 = R6 >>> 8;")
e("\tR5 = R5.L (X);")
e("\tR5 = R5 + R6;")
e("\tR5 = -R5;")
e(f"\tR5 += {LEAK};")
e("\t[P0++] = R5;")
e("\tR5 = [P5];")
e("\tR6 = R5.H * R3.L (IS);")
e("\tR6 = R6 >>> 8 || R4 = [P4 + 20] || NOP;")       # inc_step
e("\tR5 = R5.L (X);")
e("\tR5 = R5 + R6 (NS) || R3 = [P4 + 28] || NOP;")    # off_step
e("\tR5 = -R5;")
e(f"\tR5 += {LEAK};")
e("\tR0 = R0 + R1 (NS) || [P1++] = R5 || NOP;")
e("\tR1 = R1 + R4;")
e(".Lc1e:")
e("\tR2 = R2 + R3;")
e(".Lcsave:")
e("\t[P4 + 12] = R0;")
e("\t[P4 + 16] = R1;")
e("\t[P4 + 24] = R2;")
e(".Lcdone:")
e("\t(R7:4, P5:3) = [SP++];")
e("\tRTS;")
e("\t.size _rm_car_bfin, .-_rm_car_bfin")
e("\t.popsection")

# ---- v0.13: rm_take_bfin(const RmTakeArgs*): the live input takes the unit's signal's place (add 0) or is added to it
# with 32-bit saturation (add 1), bit for bit rm_take_input of ringmod_dsp.h. RmTakeArgs: left 0, right 4, ext 8,
# frames 12 (> 0), add 16.
e("")
e("/* rm_take_bfin (v0.13): written by gen_rm.py. rm_take_input bit for bit. R0: RmTakeArgs*. */")
e("\t.pushsection .text")
e("\t.align 4")
e("\t.global _rm_take_bfin")
e("\t.type _rm_take_bfin, STT_FUNC")
e("_rm_take_bfin:")
e("\t[--SP] = (R7:4, P5:3);")
e("\tP4 = R0;")
e("\tP1 = [P4 + 0];")
e("\tP2 = [P4 + 4];")
e("\tP0 = [P4 + 8];")
e("\tP5 = [P4 + 12];")
e("\tR3 = [P4 + 16];")
e("\tCC = R3 == 0;")
e("\tIF CC JUMP .Ltk0;")
e("\tLSETUP (.Ltab, .Ltae) LC0 = P5;")
e(".Ltab:")
e("\tR0 = [P0++];")
e("\tR1 = [P0++];")
e("\tR2 = [P1];")
e("\tR3 = [P2];")
e("\tR0 = R0 + R2 (S);")
e("\tR1 = R1 + R3 (S);")
e("\t[P1++] = R0;")
e(".Ltae:")
e("\t[P2++] = R1;")
e("\tJUMP .Ltkd;")
e(".Ltk0:")
e("\tLSETUP (.Ltcb, .Ltce) LC0 = P5;")
e(".Ltcb:")
e("\tR0 = [P0++];")
e("\tR1 = [P0++];")
e("\t[P1++] = R0;")
e(".Ltce:")
e("\t[P2++] = R1;")
e(".Ltkd:")
e("\t(R7:4, P5:3) = [SP++];")
e("\tRTS;")
e("\t.size _rm_take_bfin, .-_rm_take_bfin")
e("\t.popsection")

# ---- rm_udiv_bfin(n, d, sh) = floor((n 2^sh) / d), 0 < d < 2^31: rm_udiv's steps, a bit a turn (ROT through CC)
e("")
e("/* rm_udiv_bfin (v0.12): written by gen_rm.py. rm_udiv of ringmod_dsp.h bit for bit: R0 n, R1 d, R2 sh; R0 the quotient. */")
e("\t.pushsection .text")
e("\t.align 4")
e("\t.global _rm_udiv_bfin")
e("\t.type _rm_udiv_bfin, STT_FUNC")
e("_rm_udiv_bfin:")
e("\t[--SP] = (R7:4, P5:5);")
e("\tR4 = 0;")                     # r
e("\tR5 = 0;")                     # q
e("\tP5 = 32;")
e("\tLSETUP (.Lub1, .Lue1) LC1 = P5;")
e(".Lub1:")
e("\tR0 = ROT R0 BY 1;")           # CC = n's next bit (from the top)
e("\tR4 = ROT R4 BY 1;")           # r = r << 1 | that bit (r < d < 2^31: the bit out is 0)
e("\tCC = R1 <= R4 (IU);")
e("\tR3 = R4 - R1;")
e("\tIF CC R4 = R3;")
e(".Lue1:")
e("\tR5 = ROT R5 BY 1;")           # q = q << 1 | (r >= d)
e("\tCC = R2 == 0;")
e("\tIF CC JUMP .Lud;")
e("\tP5 = R2;")
e("\tLSETUP (.Lub2, .Lue2) LC1 = P5;")
e(".Lub2:")
e("\tR4 = R4 << 1;")
e("\tCC = R1 <= R4 (IU);")
e("\tR3 = R4 - R1;")
e("\tIF CC R4 = R3;")
e(".Lue2:")
e("\tR5 = ROT R5 BY 1;")
e(".Lud:")
e("\tR0 = R5;")
e("\t(R7:4, P5:5) = [SP++];")
e("\tRTS;")
e("\t.size _rm_udiv_bfin, .-_rm_udiv_bfin")
e("\t.popsection")

text = "\n".join(out) + "\n"
open(sys.argv[1], "w").write(text)
if len(sys.argv) > 2:
    ks = [v for _, v in STREAM] + [v for _, v in STREAM_HOT]
    names = " ".join(n for n, _ in STREAM) + " | " + " ".join(n for n, _ in STREAM_HOT)
    h = ("// ringmod_chan_bfin.h (v0.12): written by gen_rm.py, do not edit by hand. The channel pass by hand in Blackfin\n"
         "// assembly, bit for bit rm_channel_c of ringmod_dsp.h (proved in the GNU Blackfin simulator: README's CPU\n"
         "// section). Included by ringmod_dsp.h on the Blackfin with RM_ASM, so once, by ringmod.cpp.\n"
         "#pragma once\n#if defined(__bfin__) && defined(RM_ASM)\n"
         "// the constants the loops read in turn (I0, circular): the cool loops' %d, then the hot loops' %d\n// %s\n"
         "static const int RM_KSTREAM[%d] = {%s};\n" % (len(STREAM), len(STREAM_HOT), names, len(ks), ",".join(map(str, ks))) +
         "__asm__(R\"RM(\n" + text + ")RM\");\n#endif\n")
    open(sys.argv[2], "w").write(h)
