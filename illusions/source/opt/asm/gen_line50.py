# gen_line50.py (illusions v0.50): the voice line in passes, by hand in Blackfin assembly, bit for bit the C of illusions_dsp.h
# (il_line_c, il_line_x_c, il_line_mod_c). Before v0.50 one loop did both oscillators, every PLAY MODE asked for each frame.
#   il_osc_m    one oscillator over n DOC frames, all its state in registers, a loop for each way it can move
#   il_node_m   the levels (up to 32767) and the voice line's node, 16 x 16 MACs          il_lvl_m, il_nodeb_m  the same with a boost
#   il_ring_m, il_am_m, il_fm_m   oscillator 2 on oscillator 1's values, or its steps
# Also the fade's ramp (IllusionsDrums' il_fade_m), WIDTH, OUTPUT, the division, a wave's lowest / highest code, the panes' columns.
import re
# il_fade_m: IllusionsDrums/opt/asm/gen_filt_idr.py (v0.8), as it is
FADE = """	.align 4
	.global _il_fade_m
	.type _il_fade_m, STT_FUNC
_il_fade_m:
	[--SP] = (R7:4, P5:3);
	P4 = R0;
	P0 = [P4 + 0];
	P1 = [P4 + 4];
	R0 = [P4 + 8];
	R1 = [P4 + 12];
	R2 = 32767 (X);
	R3 = 256 (X);
	R5 = -256 (X);
	P3 = 0;
	CC = P1 <= 0;
	IF CC JUMP .Lfd_done;
	CC = R1 == 0;
	IF !CC JUMP .Lfd_any;
	R7 = 0;
	LSETUP (.Lfz_a, .Lfz_b) LC0 = P1;
.Lfz_a:
	R0 = R0 + R5;
	R0 = MAX (R0, R7);
	R6 = [P0];
	R6 >>>= 16;
	R6 = R6.L * R0.L (IS);
	R6 <<= 1;
	[P0++] = R6;
.Lfz_b:
	[P0++] = R6;
	JUMP .Lfd_done;
.Lfd_any:
	LSETUP (.Lfd_a, .Lfd_b) LC0 = P1;
.Lfd_a:
	CC = R0 < R1;
	R4 = R5;
	IF CC R4 = R3;
	CC = R0 == R1;
	IF CC R4 = P3;
	R0 = R0 + R4;
	CC = R0 < 0;
	IF CC R0 = R1;
	CC = R2 < R0;
	IF CC R0 = R1;
	R6 = [P0];
	R7 = [P0 + 4];
	R4 = R6 >>> 16;
	R4 = R4.L * R0.L (IS);
	R4 = R4 << 1;
	CC = R0 == R2;
	IF CC R4 = R6;
	IF !CC R7 = R4;
	[P0++] = R4;
.Lfd_b:
	[P0++] = R7;
.Lfd_done:
	[P4 + 8] = R0;
	(R7:4, P5:3) = [SP++];
	RTS;
	.size _il_fade_m, .-_il_fade_m"""
def make(tables):
    def arr(n): return [int(x) for x in re.search(n + r"\[\d+\] = \{([^}]*)\}", tables).group(1).split(",")]
    B, E = arr("IL_NODE_B"), arr("IL_NODE_E")
    assert all(0 <= c < 32768 for c in B + E)
    PAIRS = [(B[3], B[0]), (B[4], B[1]), (B[5], B[2]), (E[0], B[6]), (E[1], B[7]), (E[2], B[8])]   # (H, L)
    out = []
    def e(s):
        for q in s.strip("\n").split("\n"): out.append(q if q.endswith(":") else "\t" + q.strip())
    def fn(name):
        e(f".align 4\n.global _{name}\n.type _{name}, STT_FUNC"); out.append(f"_{name}:")
    def end(name): e(f".size _{name}, .-_{name}")
    e(".pushsection .text")
    # IlLineArgs seen from args + 4 o; the pass's own words OV.. (pairs too)
    LIM, INC, FRAMES, DATA, LOOP, SPAN, CLS, LS, PS, LO, HI, DEG, DEGP = 20, 28, 36, 44, 52, 60, 92, 100, 108, 116, 124, 132, 140
    XB, XN, XQ, PZ, PNL, PNH, PQL, PQH = 168, 176, 184, 260, 268, 276, 284, 292
    OV, OO, OI, OS, OL, ON, OA, OC = range(300, 364, 8)
    # P0 data, P1 count / scratch, P2 address, P3 out, P4 the list of jumps back (SYNC), P5 args; R2 frame, R4 fraction, R5 the
    # next step (I1, M1: 0 when it is the block's), R6 the value, R7 the edge
    def conv(zone):
        if zone: e("BITTGL (R6, 7);\nR6 = R6.B (X);\nR6 <<= 7;")
        else: e("R6 <<= 7;\nR6 = R6 - R3 (NS);")
    def record(t, a, b):                            # a < b (unsigned): a jump back seen by SYNC
        e(f"CC = {a} < {b} (IU);\nIF !CC JUMP .Lnr{t};\nP1 = LC0;\n[P4++] = P1;"); e(f".Lnr{t}:")
    def start(t):
        e(f"P2 = R2;\nP2 = P0 + P2;\nLSETUP (.Lt{t}, .Le{t}) LC0 = P1;"); e(f".Lt{t}:")
    def tail(t, zone):
        e(f".Lb{t}:"); e("P2 = R2;\nR4 = R4.L (Z);"); conv(zone); e("W[P3++] = R6;"); e(f".Le{t}:"); e("P2 = P0 + P2;")
    def last(zone): e("R4 = R4.L (Z);"); conv(zone); e("W[P3++] = R6;\nP1 = LC0;\nP1 += -1;")
    fn("il_osc_m")
    e(f"""[--SP] = (R7:4, P5:3);
        P5 = R0;
        P1 = [P5 + {ON}];
        P3 = [P5 + {OO}];
        P4 = [P5 + {OL}];
        P2 = [P5 + {OV}];
        P0 = [P5 + {DATA}];
        CC = P1 == 0;
        IF CC JUMP .Lo_ret;
        R0 = [P2 + 16];
        R2 = [P2];
        R4 = [P2 + 8];
        R1 = [P5 + {FRAMES}];
        CC = R0 == 0;
        IF CC JUMP .Lo_zero;
        CC = R2 < R1 (IU);
        IF CC JUMP .Lo_go (BP);
        CC = R1 == 0;
        IF CC JUMP .Lo_zero;""")
    e(".Lo_off:"); e("P2 = [P5 + %d];\nR0 = 0;\n[P2 + 16] = R0;" % OV)
    e(".Lo_zero:")
    e("R0 = 0;\nCC = P1 == 0;\nIF CC JUMP .Lo_out;\nLSETUP (.Lo_z, .Lo_z) LC0 = P1;"); e(".Lo_z:"); e("W[P3++] = R0;")
    e(".Lo_out:")
    e(f"P2 = [P5 + {OV}];\n[P2] = R2;\n[P2 + 8] = R4;\nR0 = 0;\nLC0 = R0;\n[P5 + {OL}] = P4;")
    e(".Lo_ret:"); e("(R7:4, P5:3) = [SP++];\nRTS;")
    e(".Lo_go:")
    e(f"""R0 = [P5 + {OI}];
        I1 = R0;
        R0 = [P5 + {OS}];
        M1 = R0;
        R0 = [P5 + {CLS}];
        R1 = [P5 + {XN}];
        R5 = [I1 ++ M1];
        CC = R0 == 0;
        IF !CC JUMP .Lo_nf;
        CC = R1 == 0;
        IF !CC JUMP .Lo_f1;
        JUMP.L .Lsf0;""")
    e(".Lo_f1:"); e("JUMP.L .Lsf1;")
    e(".Lo_nf:"); e("CC = R0 == 1;\nIF !CC JUMP .Lo_pp;\nCC = R1 == 0;\nIF !CC JUMP .Lo_b1;\nJUMP.L .Lsb0;")
    e(".Lo_b1:"); e("JUMP.L .Lsb1;")
    e(".Lo_pp:")
    e(f"""R0 = [P5 + {DEG}];
        CC = R0 == 0;
        IF !CC JUMP .Lo_deg;
        R0 = [P5 + {PZ}];
        CC = R0 == 0;
        IF CC JUMP .Lo_ppd;
        R1 = [P5 + {LO}];
        R0 = [P5 + {PNL}];
        R1 = R1 + R0;
        [P5 + {OA}] = R1;
        R3 = [P5 + {HI}];
        R0 = [P5 + {PNH}];
        R3 = R3 - R0;
        R3 = R3 - R1;
        R3 += 1;
        [P5 + {OC}] = R3;""")
    e(".Lo_ppd:")
    e(f"""R1 = [P2 + 144];
        CC = R1 == 0;
        IF !CC JUMP .Lo_ppe;
        [P4++] = P1;""")                            # a way of 0 becomes 1 at once: il_frame_mod sees a turn
    e(".Lo_ppe:")
    e(f"""R0 = [P5 + {PZ}];
        CC = R1 < 0;
        IF CC JUMP .Lo_ppn;
        CC = R0 == 0;
        IF !CC JUMP .Lo_pf1;
        JUMP.L .Lspf0;""")
    e(".Lo_pf1:"); e("JUMP.L .Lspf1;")
    e(".Lo_ppn:"); e("CC = R0 == 0;\nIF !CC JUMP .Lo_pb1;\nJUMP.L .Lspb0;")
    e(".Lo_pb1:"); e("JUMP.L .Lspb1;")
    e(".Lo_deg:")                                   # a span of one frame: it stays there
    e(f"R7 = [P5 + {DEGP}];\nR3 = 16384 (X);\nP2 = R2;\nP2 = P0 + P2;\nLSETUP (.Ltdg, .Ledg) LC0 = P1;")
    e(".Ltdg:"); e("R6 = B[P2] (Z);\nR4 = R4 + R5 (NS) || R5 = [I1 ++ M1] || NOP;\nR2 = R7;\nP2 = R2;\nR4 = R4.L (Z);"); conv(0); e("W[P3++] = R6;"); e(".Ledg:"); e("P2 = P0 + P2;\nJUMP.L .Lo_out;")
    def mix():                                      # a in R6 (the raw code), b's frame in R1, w in R0
        e("P2 = R1;\nP2 = P0 + P2;\nR1 = B[P2] (Z);\nR1 = R1 - R6;\nR1 = R1.L * R0.L (IS);\nR1 >>>= 15;\nR6 = R6 + R1;")
    for f in (1, 0):                                # FWD / TRIG, BWD
        for zone in (0, 1):
            t = ("f" if f else "b") + str(zone)
            out.append(f".Ls{t}:")
            if f: e(f"R7 = [P5 + {LIM}];")
            else: e(f"R7 = [P5 + {LS}];\nR0 = [P5 + {LOOP}];\nR1 = [P5 + {PS}];\nCC = R0 == 0;\nIF CC R7 = R1;")
            if zone: e(f"R1 = [P5 + {XB}];\nR3 = [P5 + {XN}];")
            else: e("R3 = 16384 (X);")
            start(t)
            if zone:
                e(f"R0 = R2 - R1;\nR6 = B[P2] (Z);\nCC = R0 < R3 (IU);\nIF CC JUMP .Lx{t};"); e(f".Lxb{t}:")
            else: e("R6 = B[P2] (Z);")
            e("R4 = R4 + R5 (NS) || R5 = [I1 ++ M1] || NOP;\nR0 = R4 >> 16;")
            if f: e(f"R2 = R2 + R0;\nCC = R2 < R7 (IU);\nIF !CC JUMP .Lw{t};")
            else: e(f"R2 = R2 - R0;\nCC = R2 < R7;\nIF CC JUMP .Lw{t};")
            tail(t, zone)
            e("JUMP.L .Lo_out;")
            e(f".Lw{t}:")
            e(f"R1 = [P5 + {LOOP}];\nCC = R1 == 0;")
            e("R0 = R2 - R0;" if f else "R0 = R2 + R0;")   # the frame before this step
            e(f"R1 = [P5 + {SPAN}];\nIF CC JUMP .Lq{t};")
            e(f".Lww{t}:")
            e(f"R2 = R2 - R1;\nCC = R2 < R7 (IU);\nIF !CC JUMP .Lww{t};" if f else f"R2 = R2 + R1;\nCC = R2 < R7;\nIF CC JUMP .Lww{t};")
            record(t, "R2" if f else "R0", "R0" if f else "R2")
            if zone: e(f"R1 = [P5 + {XB}];")
            e(f"JUMP .Lb{t};")
            e(f".Lq{t}:")                           # the end of a layer without a loop: this frame, then silence
            if not f: e("R2 = R7;"); record(t + "q", "R0", "R2")
            last(zone); e("JUMP.L .Lo_off;")
            if zone:
                e(f".Lx{t}:")
                if not f: e("R3 += -1;\nR0 = R3 - R0;")
                e(f"R1 = [P5 + {XQ}];\nR0 *= R1;\nR0 >>= 8;\nR1 = [P5 + {SPAN}];")
                e("R1 = R2 - R1;" if f else "R1 = R2 + R1;"); mix()
                e(f"R1 = [P5 + {XB}];\nR3 = [P5 + {XN}];\nJUMP .Lxb{t};")
    for zone in (0, 1):                             # ping-pong: a loop a way, left at the turn
        for f in (1, 0):
            t = ("pf" if f else "pb") + str(zone); o = ("pb" if f else "pf") + str(zone)
            out.append(f".Ls{t}:")
            e(f"P2 = [P5 + {OV}];\nR0 = {1 if f else -1} (X);\n[P2 + 144] = R0;\nR7 = [P5 + {HI if f else LO}];")
            if zone: e(f"R1 = [P5 + {OA}];\nR3 = [P5 + {OC}];")
            else: e("R3 = 16384 (X);")
            start(t)
            if zone:
                e(f"R0 = R2 - R1;\nR6 = B[P2] (Z);\nCC = R0 < R3 (IU);\nIF !CC JUMP .Lx{t};"); e(f".Lxb{t}:")
            else: e("R6 = B[P2] (Z);")
            e("R4 = R4 + R5 (NS) || R5 = [I1 ++ M1] || NOP;\nR0 = R4 >> 16;")
            if f: e(f"R2 = R2 + R0;\nCC = R7 < R2;\nIF CC JUMP .Lw{t};")
            else: e(f"R2 = R2 - R0;\nCC = R2 < R7;\nIF CC JUMP .Lw{t};")
            tail(t, zone)
            e("JUMP.L .Lo_out;")
            e(f".Lw{t}:")
            e(f"R0 = [P5 + {LO if f else HI}];")
            e(f".Lww{t}:")
            e("R1 = R7 + R7;\nR2 = R1 - R2;")
            e(f"CC = R2 < R0;\nIF !CC JUMP .Lv{t};" if f else f"CC = R0 < R2;\nIF !CC JUMP .Lv{t};")
            e("R1 = R0 + R0;\nR2 = R1 - R2;")
            e(f"CC = R7 < R2;\nIF CC JUMP .Lww{t};" if f else f"CC = R2 < R7;\nIF CC JUMP .Lww{t};")
            if zone: e(f"R1 = [P5 + {OA}];")
            e(f"JUMP .Lb{t};")
            e(f".Lv{t}:")                           # it goes the other way now
            e(f"P1 = LC0;\n[P4++] = P1;\nP2 = [P5 + {OV}];\nR0 = {-1 if f else 1} (X);\n[P2 + 144] = R0;"); last(zone)
            e(f"CC = P1 == 0;\nIF !CC JUMP .Lu{t};\nJUMP.L .Lo_out;"); e(f".Lu{t}:"); e(f"JUMP.L .Ls{o};")
            if zone:                                # near a turn: the mirror frame's share (il_ppmix)
                e(f".Lx{t}:")
                e(f"R1 = [P5 + {LO}];\nR0 = R2 - R1;\nR3 = [P5 + {PNL}];\nCC = R0 < R3 (IU);\nIF !CC JUMP .Lxh{t};")
                e(f"R3 = R3 - R0;\nR1 = R1 - R0;\nR0 = [P5 + {PQL}];"); e(f".Lxj{t}:"); e("R0 *= R3;\nR0 >>= 10;"); mix()
                e(f".Lxn{t}:"); e(f"R1 = [P5 + {OA}];\nR3 = [P5 + {OC}];\nJUMP .Lxb{t};")
                e(f".Lxh{t}:"); e(f"R1 = [P5 + {HI}];\nR0 = R1 - R2;\nR3 = [P5 + {PNH}];\nCC = R0 < R3 (IU);\nIF !CC JUMP .Lxn{t};\nR3 = R3 - R0;\nR1 = R1 + R0;\nR0 = [P5 + {PQH}];\nJUMP .Lxj{t};")
    end("il_osc_m")
    # IlPass: 0 a16, 4 b16, 8 x, 12 n, 16 ga, 20 gb, 24 node, 28 bins, 32 a32, 36 b32, 40 tanh, 44 nq, 48 amt, 52 amc, 56 kq, 60 inc0, 64 incs, 68 pairs
    def coefs(k): e(f"R0 = [P5 + 68];\nR0 += {k};\nI0 = R0;\nB0 = R0;\nL0 = {24 - k + (0 if k else 4)};" if 0 else f"R0 = [P5 + 68];\nI0 = R0;\nB0 = R0;\nL0 = {k};")
    fn("il_node_m")
    e("[--SP] = (R7:4, P5:3);\nP5 = R0;\nP4 = [P5 + 24];\nP1 = [P5 + 12];\nR2 = [P5];\nI1 = R2;\nR2 = [P5 + 4];\nI2 = R2;\nR2 = [P5 + 8];\nI3 = R2;\nM3 = 8;" if 0 else
      "[--SP] = (R7:4, P5:3);\nP5 = R0;\nP4 = [P5 + 24];\nP1 = [P5 + 12];\nR2 = [P5];\nI1 = R2;\nR2 = [P5 + 4];\nI2 = R2;\nR2 = [P5 + 8];\nI3 = R2;\nR2 = 8;\nM3 = R2;")
    e("R3 = [P5 + 16];\nR2 = [P5 + 20];\nR3 = PACK (R2.L, R3.L);"); coefs(24)
    e("R7 = [P4];\nR2.L = W[I1++];\nR2.H = W[I2++];\nR0 = [I0++];\nLSETUP (.Lna, .Lnb) LC0 = P1;")
    e(".Lna:")
    e("""R2.H = R2.H * R3.H, R2.L = R2.L * R3.L (T) || R1 = [I0++] || NOP;
        A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
        A1 += R2.L * R1.H, A0 += R2.L * R1.L (IS) || R1 = [I0++] || NOP;
        R5 = (A1 += R2.H * R0.H), R4 = (A0 += R2.H * R0.L) (IS) || R0 = [I0++] || NOP;
        A1 = R7.L * R1.H, A0 = R7.L * R1.L (IS) || R1 = [I0++] || NOP;
        A1 += R2.L * R0.H, A0 += R2.L * R0.L (IS) || R0 = [I0++] || NOP;
        R7 = (A1 += R2.H * R1.H), R6 = (A0 += R2.H * R1.L) (IS);
        R4 = R4 >>> 15 || R2.L = W[I1++] || NOP;
        R5 = R5 >>> 15 || [I3 ++ M3] = R4 || R2.H = W[I2++];
        R6 = R6 >>> 15 || [I3 ++ M3] = R5 || NOP;""")
    e(".Lnb:"); e("R7 = R7 >>> 15 || [I3 ++ M3] = R6 || NOP;")
    e("[P4] = R7;\nP4 = [P5 + 28];\n[P4] = R4;\n[P4 + 4] = R5;\n[P4 + 8] = R6;\nL0 = 0;\n(R7:4, P5:3) = [SP++];\nRTS;")
    end("il_node_m")
    # il_lvl (illusions_dsp.h): R0 {in16, out32, n, level (g or g >> 4), shift (15 or 11), tanh}
    fn("il_lvl_m")
    e("""[--SP] = (R7:4, P5:3);
        P5 = R0;
        R0 = [P5];
        I1 = R0;
        P3 = [P5 + 4];
        P1 = [P5 + 8];
        R7 = [P5 + 12];
        R6 = [P5 + 16];
        R6 = -R6;
        P0 = [P5 + 20];
        R5 = 24576 (X);
        R0.L = W[I1++];
        LSETUP (.Lla, .Llb) LC0 = P1;""")
    e(".Lla:"); e("R0 = R0.L * R7.L (IS);\nR0 = ASHIFT R0 BY R6.L;\nR1 = ABS R0;\nCC = R5 < R1;\nIF CC JUMP .Lls;"); e(".Llc:"); e("[P3++] = R0;"); e(".Llb:"); e("R0.L = W[I1++];")
    e("(R7:4, P5:3) = [SP++];\nRTS;")
    e(".Lls:")
    e("""R1 = R1 - R5;
        R1 <<= 8;
        R4.H = 0x00FF; R4.L = 0xFFFF;
        R1 = MIN (R1, R4);
        R2 = R1 >>> 15;
        P2 = R2;
        R1 <<= 17;
        R1 >>= 17;
        P2 = P0 + (P2 << 1);
        R2 = W[P2] (X);
        R4 = W[P2 + 2] (X);
        R4 = R4 - R2;
        R4 = R4.L * R1.L (IS);
        R4 >>>= 7;
        R2 <<= 8;
        R1 = R2 + R4;
        R1 >>>= 8;
        R1 = R1 + R5;
        R2 = -R1;
        CC = R0 < 0;
        R0 = R1;
        IF CC R0 = R2;
        JUMP .Llc;""")
    end("il_lvl_m")
    # the node with values past 16 bits: v = 2 (v >> 1) + (v & 1), the first on the fractional MACs (which double), the second on
    # the integer ones, the sum on 40 bits
    fn("il_nodeb_m")
    e("[--SP] = (R7:4, P5:3);\nP5 = R0;\nP4 = [P5 + 24];\nP1 = [P5 + 12];\nR2 = [P5 + 32];\nI1 = R2;\nR2 = [P5 + 36];\nI2 = R2;\nR2 = [P5 + 8];\nI3 = R2;\nR2 = 8;\nM3 = R2;")
    e("R0 = [P5 + 68];\nR0 += 24;\nI0 = R0;\nR0 += -24;\nB0 = R0;\nL0 = 28;")     # the mask, then the six pairs
    e("R7 = [P4];\nMNOP || R2 = [I1++] || R3 = [I2++];\nR5 = [I0++];\nLSETUP (.Lba, .Lbb) LC0 = P1;")
    e(".Lba:")
    e("""R4 = PACK (R3.L, R2.L) || R0 = [I0++] || NOP;
        R4 = R4 & R5;
        R5 = R7 & R5;
        R6 = R7 << 15 || R1 = [I0++] || NOP;
        R2 <<= 15;
        R3 <<= 15;
        A1 = R6.H * R0.H, A0 = R6.H * R0.L;
        A1 += R5.L * R0.H, A0 += R5.L * R0.L (IS) || R0 = [I0++] || NOP;
        A1 += R2.H * R1.H, A0 += R2.H * R1.L;
        A1 += R4.L * R1.H, A0 += R4.L * R1.L (IS) || R1 = [I0++] || NOP;
        A1 += R3.H * R0.H, A0 += R3.H * R0.L;
        A1 += R4.H * R0.H, A0 += R4.H * R0.L (IS) || R0 = [I0++] || NOP;
        A0 = A0 >>> 15;
        R7 = A0.W;
        A1 = A1 >>> 15;
        [I3 ++ M3] = R7;
        R7 = A1.W;
        A1 = R6.H * R1.H, A0 = R6.H * R1.L || [I3 ++ M3] = R7 || NOP;
        A1 += R5.L * R1.H, A0 += R5.L * R1.L (IS) || R1 = [I0++] || NOP;
        A1 += R2.H * R0.H, A0 += R2.H * R0.L;
        A1 += R4.L * R0.H, A0 += R4.L * R0.L (IS) || R5 = [I0++] || NOP;
        A1 += R3.H * R1.H, A0 += R3.H * R1.L;
        A1 += R4.H * R1.H, A0 += R4.H * R1.L (IS) || R2 = [I1++] || R3 = [I2++];
        A0 = A0 >>> 15;
        A1 = A1 >>> 15;
        R6 = A0.W;
        R7 = A1.W;""")
    e(".Lbb:"); e("[I3 ++ M3] = R6;")
    e("[P4] = R7;\nP4 = [P5 + 28];\nP2 = [P5 + 8];\nP1 = P1 + (P1 << 1);\nP2 = P2 + (P1 << 2);\nP2 = P2 + (P1 << 2);\nR0 = [P2 + -24];\n[P4] = R0;\nR0 = [P2 + -16];\n[P4 + 4] = R0;\n[P4 + 8] = R6;\nL0 = 0;\n(R7:4, P5:3) = [SP++];\nRTS;")
    end("il_nodeb_m")
    head = "[--SP] = (R7:4, P5:3);\nP5 = R0;\nR0 = [P5];\nI1 = R0;\nP3 = R0;\nR0 = [P5 + 4];\nI2 = R0;\nP4 = R0;\nP1 = [P5 + 12];\nR7 = [P5 + 44];\nR4 = 16256 (X);\nR5 = -16384 (X);\n"
    bn = "R0 = R1.L * R7.L (IS);\nR0 >>>= 8;\nR0 = MIN (R0, R4);\nR0 = MAX (R0, R5);\n"
    foot = "(R7:4, P5:3) = [SP++];\nRTS;"
    fn("il_ring_m"); e(head + "R3 = [P5 + 48];\nMNOP || R2.L = W[I1++] || R1.L = W[I2++];\nLSETUP (.Lra, .Lrb) LC0 = P1;"); e(".Lra:")
    e(bn + "R0 = R2.L * R0.L (IS);\nR0 >>>= 14;\nR2 = R2.L (X);\nR0 = R0 - R2;\nR0 *= R3;\nR0 >>>= 15;\nR0 = R0 + R2 (NS) || R2.L = W[I1++] || R1.L = W[I2++];"); e(".Lrb:"); e("W[P3++] = R0;\n" + foot); end("il_ring_m")
    fn("il_am_m"); e(head + "R3 = [P5 + 48];\nR6 = [P5 + 52];\nMNOP || R2.L = W[I1++] || R1.L = W[I2++];\nLSETUP (.Laa, .Lab) LC0 = P1;"); e(".Laa:")
    e(bn + "R0 >>>= 7;\nBITTGL (R0, 7);\nR0 = R0.B (Z);\nR0 = R0.L * R3.L (FU);\nR0 >>= 8;\nR0 = R0 + R6;\nR0 = R2.L * R0.L (IS);\nR1 = R1.L * R6.L (IS);\nR0 >>>= 15;\nR1 >>>= 15;\nW[P4++] = R1;\nMNOP || R2.L = W[I1++] || R1.L = W[I2++];"); e(".Lab:"); e("W[P3++] = R0;\n" + foot); end("il_am_m")
    fn("il_fm_m"); e(head + "R3 = [P5 + 56];\nR6 = [P5 + 60];\nP3 = [P5 + 64];\nR2 = 0;\nR1.L = W[I2++];\nLSETUP (.Lfa, .Lfb) LC0 = P1;"); e(".Lfa:")
    e(bn + "R0 = R0.L * R3.L (IS);\nR0 >>>= 2;\nR0 = R0 + R6 (NS) || R1.L = W[I2++] || NOP;\nR0 = MAX (R0, R2);"); e(".Lfb:"); e("[P3++] = R0;\n" + foot); end("il_fm_m")
    out.append(FADE)
    # WIDTH: {out, n, left gain, right gain, left limit, right limit}: each side held, then x >> 8 times its gain
    fn("il_width_m")
    e("[--SP] = (R7:4);\nP2 = R0;\nP0 = [P2];\nR0 = P0;\nI0 = R0;\nP1 = [P2 + 4];\nR2 = [P2 + 8];\nR3 = [P2 + 12];\nR4 = [P2 + 16];\nR6 = [P2 + 20];\nR5 = -R4;\nR7 = -R6;\nP2 = 8;\nLSETUP (.Lwa, .Lwb) LC0 = P1;")
    e(".Lwa:"); e("""R0 = [P0 ++ P2];
        R1 = MIN (R0, R6);
        R0 = MIN (R0, R4);
        R0 = MAX (R0, R5);
        R1 = MAX (R1, R7);
        R0 = R0 >>> 8;
        R0 *= R2;
        R1 = R1 >>> 8 || [I0++] = R0 || NOP;
        R1 *= R3;"""); e(".Lwb:"); e("[I0++] = R1;\n(R7:4) = [SP++];\nRTS;"); end("il_width_m")
    # OUTPUT: {out, n, gain, limit}, both sides the same
    fn("il_out_m")
    e("P2 = R0;\nP0 = [P2];\nP1 = [P2 + 4];\nR2 = [P2 + 8];\nR3 = [P2 + 12];\nR1 = -R3;\nLSETUP (.Loa, .Lob) LC0 = P1;")
    e(".Loa:"); e("R0 = [P0];\nR0 = MIN (R0, R3);\nR0 = MAX (R0, R1);\nR0 = R0 >>> 8;\nR0 *= R2;\n[P0++] = R0;"); e(".Lob:"); e("[P0++] = R0;\nRTS;"); end("il_out_m")
    # the division: only as many steps as the quotient has bits (a / 0: 0xffffffff, as il_udiv_c)
    fn("il_udiv_m")
    e("""CC = R1 == 0;
        IF CC JUMP .Lud0;
        CC = R0 < R1 (IU);
        IF CC JUMP .Lud1;
        CC = R1 < 0;
        IF CC JUMP .Lud2;
        R2.L = SIGNBITS R1;
        R2 = R2.L (X);
        R3 = R0 >> 1;
        R3.L = SIGNBITS R3;
        R3 = R3.L (X);
        R2 = R2 - R3;
        R2 += 1;
        R1 <<= R2;
        P1 = R2;
        P1 += 1;
        R2 = 0;
        LSETUP (.Luda, .Ludb) LC0 = P1;""")
    e(".Luda:"); e("R3 = R0 - R1;\nCC = R1 <= R0 (IU);\nIF CC R0 = R3;\nR2 = ROT R2 BY 1;"); e(".Ludb:"); e("R1 >>= 1;\nR0 = R2;\nRTS;")
    e(".Lud0:"); e("R0 = -1 (X);\nRTS;"); e(".Lud1:"); e("R0 = 0;\nRTS;"); e(".Lud2:"); e("R0 = 1;\nRTS;"); end("il_udiv_m")
    # the lowest and highest code of n (1 or more): R0 = low | high << 8
    fn("il_minmax_m")
    e("""[--SP] = (R7:4);
        P0 = R0;
        P1 = R1;
        R4 = 255 (X);
        R5 = 0;
        R2 = R0;
        P2 = 12;
        CC = P1 < P2;
        IF CC JUMP .Lmmt;""")
    e(".Lmmh:"); e("R2 = P0;\nR3 = 3;\nR2 = R2 & R3;\nCC = R2 == 0;\nIF CC JUMP .Lmmg;\nR3 = B[P0++] (Z);\nR4 = MIN (R4, R3);\nR5 = MAX (R5, R3);\nP1 += -1;\nJUMP .Lmmh;")
    e(".Lmmg:")
    e("""R0 = P0;
        I0 = R0;
        R4 = PACK (R4.L, R4.L);
        R5 = PACK (R5.L, R5.L);
        P2 = P1 >> 2;
        R3 = P1;
        R2 = 3;
        R3 = R3 & R2;
        P1 = R3;
        P0 = P0 + (P2 << 2);
        R2 = [I0++];
        P2 += -1;
        LSETUP (.Lmma, .Lmmb) LC0 = P2;""")
    e(".Lmma:"); e("""(R1, R0) = BYTEUNPACK R3:2 || R2 = [I0++] || NOP;
        R4 = MIN (R4, R0) (V);
        R5 = MAX (R5, R0) (V);
        R4 = MIN (R4, R1) (V);"""); e(".Lmmb:"); e("R5 = MAX (R5, R1) (V);")
    e("""(R1, R0) = BYTEUNPACK R3:2;
        R4 = MIN (R4, R0) (V);
        R5 = MAX (R5, R0) (V);
        R4 = MIN (R4, R1) (V);
        R5 = MAX (R5, R1) (V);
        R0 = R4 >> 16;
        R4 = R4.L (Z);
        R4 = MIN (R4, R0);
        R0 = R5 >> 16;
        R5 = R5.L (Z);
        R5 = MAX (R5, R0);""")
    e(".Lmmt:"); e("CC = P1 == 0;\nIF CC JUMP .Lmmd;\nLSETUP (.Lmmu, .Lmmv) LC0 = P1;"); e(".Lmmu:"); e("R3 = B[P0++] (Z);\nR4 = MIN (R4, R3);"); e(".Lmmv:"); e("R5 = MAX (R5, R3);")
    e(".Lmmd:"); e("R5 <<= 8;\nR0 = R4 | R5;\n(R7:4) = [SP++];\nRTS;"); end("il_minmax_m")
    # a column of a pane, n pixels a row apart: a pixel under 8 (the wave's mass) takes the next of three colours, any other stays.
    # R0 the first pixel, R1 the row in bytes, R2 n, [SP + 12] the three colours (their own place in the turn: [SP + 16], bytes)
    fn("il_col_m")
    e("""[--SP] = R7;
        P0 = R0;
        P1 = R1;
        P2 = R2;
        R0 = [SP + 16];
        B0 = R0;
        R1 = [SP + 20];
        R0 = R0 + R1;
        I0 = R0;
        L0 = 6;
        R3 = 8;
        CC = P2 <= 0;
        IF CC JUMP .Lcld;
        LSETUP (.Lcla, .Lclb) LC0 = P2;""")
    e(".Lcla:"); e("R0 = W[P0] (Z);\nR1.L = W[I0++];\nCC = R0 < R3;\nIF !CC R1 = R0;"); e(".Lclb:"); e("W[P0 ++ P1] = R1.L;")
    e(".Lcld:"); e("R0 = I0;\nR1 = B0;\nR0 = R0 - R1;\nL0 = 0;\nR7 = [SP++];\nRTS;"); end("il_col_m")
    # a box in the pane's buffer: R0 the first pixel, R1 the row in bytes, R2 w, [SP + 12] h (both 1 or more), [SP + 16] the colour
    fn("il_fill_m")
    e("""P0 = R0;
        P1 = R1;
        R3 = [SP + 12];
        P2 = R3;
        R3 = [SP + 16];
        CC = R2 == 1;
        IF !CC JUMP .Lflw;
        LSETUP (.Lflc, .Lflc) LC0 = P2;""")
    e(".Lflc:"); e("W[P0 ++ P1] = R3.L;\nRTS;")
    e(".Lflw:")
    e("""[--SP] = (R7:6);
        R3 = PACK (R3.L, R3.L);
        R7 = R2 << 1;
        R1 = R1 - R7;
        P1 = R1;
        R6 = R2 >> 1;
        LSETUP (.Lflr, .Lfls) LC1 = P2;""")
    e(".Lflr:")
    e("""R7 = P0;
        R1 = R2;
        CC = BITTST (R7, 1);
        IF !CC JUMP .Lfl1;
        W[P0++] = R3;
        R1 += -1;""")
    e(".Lfl1:"); e("R7 = R1 >> 1;\nCC = R7 == 0;\nIF CC JUMP .Lfl2;\nP2 = R7;\nLSETUP (.Lflp, .Lflp) LC0 = P2;"); e(".Lflp:"); e("[P0++] = R3;")
    e(".Lfl2:"); e("CC = BITTST (R1, 0);\nIF !CC JUMP .Lfls;\nW[P0++] = R3;"); e(".Lfls:"); e("P0 = P0 + P1;\n(R7:6) = [SP++];\nRTS;"); end("il_fill_m")
    e(".popsection")
    return "\n".join(out) + "\n", PAIRS
if __name__ == "__main__":
    import sys
    s, p = make(open(sys.argv[1]).read()); open(sys.argv[2], "w").write(s); print(p)
