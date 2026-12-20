# gen_bfin.py (Gristleizer v0.1.5; v0.1.6: the dry's peak for the level cap, gz_take_bfin): writes the frame loop of gz_block_clock in hand-written Blackfin assembly, bit for
# bit gz_frames_c of gristle_dsp.h (the C stays the reference):
#   gz_frames_vca  the frames of a block in VCA mode: the LFO's step every 4 frames, then each frame, left and right:
#                  DRIVE's level, C1/R1, IC2A x11 and its rails, node X (gz_ratio), IC2B, the DC blocker, the
#                  take-back (gz_scale), the peak, MIX, the output clipper
#   gz_frames_vcf  the same with the multiple-feedback band-pass and the FET (gz_fet, one correction) in node X's place
#   .Lgz_lfo       (local) gz_lfo_step or gz_lock_step, then gz_lfo_after: the gate control in R0
#   gz_take_bfin   v0.1.6: gz_take_input_c (the live input in the place's sound's place, or added with saturation)
#   .Lch_vca/vcf   (local) one channel of one frame; the frame loop calls it for the left and the right channel (both
#                  written out would not fit a hardware loop's 2046 bytes: INLINE below, check_loops.py)
# python3 gen_bfin.py <out.s> [<out.h>] [--nopack] [--fault=N]: the .s for the simulator's tests, the .h for
# pack/gristle (gristle_bfin.h: the same text as a top-level asm, included by gristle.cpp only). --fault: one
# instruction changed in one path (tests only: run_fuzz.sh shows each is caught).
#
# Multiplies: gz_mulq15(x, r) = floor(x r / 2^15) for 0 <= r < 2^16, any 32-bit x: 2 (x.H r) + ((x.L r) >> 15), x.H
# signed times r unsigned and x.L times r both unsigned in one dual multiply ((M) on MAC1, (FU)); equal to the C's two
# products modulo 2^32. A signed r (MIX, whose ramp can end a little under 0): mulq15s. gz_mul30 / gz_mul24: the C's
# four 16-bit partial products, each as the C has it. Every other step is the C's own operation on 32-bit words.
# The packer (pack(), at the end) puts each load into the free parallel slot of an earlier 32-bit instruction.
import sys

# GzLoop (gristle_dsp.h): offsets
VGC, VSTEP, MIX, MSTEP, VFS, FSTEP, MANT15, LIM, NLIM, SHA, PK, PAST = 0, 4, 8, 12, 16, 20, 24, 28, 32, 36, 40, 44
RATIO, RATIO_LO, ONE15, LEFT, RIGHT, FRAMES, LOCKED = 48, 52, 56, 60, 64, 68, 72
UP, WAVE, VSHP, WV, DEC, DD, VB, KB4 = 84, 88, 92, 96, 100, 104, 108, 112
KPTR, TANH, SOFTPLUS, TRI, PKD = 116, 120, 124, 128, 132   # v0.1.6: PKD, the dry's peak (out)
# GZ_ASM_K: offsets (the first 16 words reach a parallel slot)
K = dict(HIK=0, LOK=4, V4=8, NV4=12, HP=16, M1=20, CLIP=24, NCLIP=28, Y29=32, NY29=36, ZERO=40, NV=44, ND25=48,
         NV10Q27=52, NV5Q27=56, NV24=60, MIS=64, T2=68, T3=72,
         A9=76, V6=80, A8=84, A10=88, H7=92, BMAX=96, BLMAX=100, VLO=104,
         F1=108, F2=112, F3=116, VGJ=120, VTO=124, SL=128, V12=132, Q27=136, D25=140, V10Q27=144, V5Q27=148, V24=152,
         THRUP=156, THRDN=160, RESET=164, RQ2=168, V7=172, V14=176, ATRI=180, TLHIK=184, TLLOK=188, SQHI=192,
         SQLO=196, C5R6X4=200, I5X4=204, VD1=208, SPAN=212)
# each mode's own constants, copied to the routine's stack frame at its start (SP + 16 .. 60: a parallel slot's reach)
MODE_SP = {"vca": ["A9", "V6", "A8", "A10", "H7", "BMAX", "BLMAX", "VLO"],
           "vcf": ["F1", "F2", "F3", "VGJ", "VTO", "SL", "V12", "Q27", "D25", "V10Q27", "V5Q27", "V24"]}
mode_now = [None]
# --fault=N (tests only): one instruction changed in one path, to show that the proofs reach it
FAULT = [int(a.split('=')[1]) for a in sys.argv if a.startswith('--fault=')] or [0]
sys.argv = [a for a in sys.argv if not a.startswith('--fault=')]
def ef(n, good, bad):
    t = bad if FAULT[0] == n else good
    if t != "NOP;": e(t)
# both channels written out in the frame loop (no call): the loop must stay within 2046 bytes (check_loops.py)
INLINE = {"vca": False, "vcf": False}
# GzState (relative to s): the LFO's
S_RAMP, S_HI, S_TRI, S_CY, S_CZ, S_LFO = 52, 56, 60, 64, 68, 72
S_LKPH, S_LKN, S_LKRISE, S_LKUP, S_LKFALL = 108, 112, 116, 120, 124
# GzChan (relative to s->ch[c]; P4 = s + 4, the right channel 24 further)
C_HPX, C_HPY, C_S3, C_S2, C_DCX, C_DCY, CHAN = 0, 4, 8, 12, 16, 20, 24
# the routine's own stack words: [SP + 0] the frames left, [SP + 4] neg, [SP + 8] neg and not follows (gz_fet)
FRAME = 64                     # [SP + 12]: the channel's gate control; 16 .. 60: VCF_SP

out = []
def e(s): out.append("\t" + s if not s.endswith(":") else s)
def k(reg, name):
    sp = MODE_SP.get(mode_now[0], [])
    if name in sp: e(f"{reg} = [SP + {16 + 4 * sp.index(name)}];")
    else: e(f"{reg} = [P3 + {K[name]}];")

def clamp2(r, hi, nlo, ra, rb):
    """r = gz_clamp(r, -K, K) with K and -K from the table (both loads may ride a parallel slot)"""
    k(ra, hi); k(rb, nlo); e(f"{r} = MIN ({r}, {ra});"); e(f"{r} = MAX ({r}, {rb});")

def mulq15(dst, x, r, t1, t0, sh=0):
    """dst = gz_mulq15(x, r) >> sh; r a register half (0 .. 65535); t1:t0 a register pair (t1 = t0 + 1), scratch; dst
    may be x. One dual multiply: MAC1 x.H r (M: signed x unsigned), MAC0 x.L r (FU: unsigned x unsigned)."""
    assert int(t1[1]) == int(t0[1]) + 1 and int(t0[1]) % 2 == 0
    e(f"{t1} = {x}.H * {r} (M), {t0} = {x}.L * {r} (FU);")
    e(f"{t0} = {t0} >> 15;")
    e(f"{t1} = {t1} + {t1} (NS);")
    e(f"{dst} = {t0} + {t1} (NS);")
    if sh: e(f"{dst} = {dst} >>> {sh};")

def mulq15s(dst, x, r, t1, t0, sh=0):
    """dst = gz_mulq15(x, r) >> sh for a signed r (-32768 .. 32767, a register half): MAC0 r x.H (IS), MAC1 r x.L
    (M: r signed, x.L unsigned), the low product shifted arithmetically. For MIX, whose ramp ((to - mix) >> 6 rounds
    down) can end up to 63 under 0 in a block's last frames."""
    assert int(t1[1]) == int(t0[1]) + 1 and int(t0[1]) % 2 == 0
    e(f"{t1} = {r} * {x}.L (M), {t0} = {r} * {x}.H (IS);")
    e(f"{t1} = {t1} >>> 15;")
    e(f"{t0} = {t0} + {t0} (NS);")
    e(f"{dst} = {t0} + {t1} (NS);")
    if sh: e(f"{dst} = {dst} >>> {sh};")

def mulpart(dst, a, c, t1, t0, t3, t2, s_hh, s_mid, s_ll):
    """dst = (a.H c.H << s_hh) + ((a.H c.L) >>> s_mid) + ((c.H a.L) >>> s_mid) + ((a.L c.L) >> s_ll): gz_mul30 (2, 14,
    30) or gz_mul24 (8, 8, 24); a, c registers; t1:t0 a pair, t3 odd, t2 even, scratch; t2, t1, t0 not a or c; t3 may
    be; dst may be a or c."""
    assert int(t1[1]) == int(t0[1]) + 1 and int(t0[1]) % 2 == 0
    e(f"{t2} = {a}.H * {c}.H (IS);")
    e(f"{t1} = {a}.H * {c}.L (M), {t0} = {a}.L * {c}.L (FU);")
    e(f"{t3} = {c}.H * {a}.L (M, IS);")
    e(f"{t1} = {t1} >>> {s_mid};")
    e(f"{t3} = {t3} >>> {s_mid};")
    e(f"{t0} = {t0} >> {s_ll};")
    e(f"{t2} = {t2} << {s_hh};")
    e(f"{t2} = {t2} + {t1} (NS);")
    e(f"{t2} = {t2} + {t3} (NS);")
    e(f"{dst} = {t2} + {t0} (NS);")

def mul30(dst, a, c, t1="R1", t0="R0", t3="R3", t2="R2"): mulpart(dst, a, c, t1, t0, t3, t2, 2, 14, 30)

def knee(dst, d, ksh, t_big, ta, tb, tc, td):
    """dst = gz_knee(d, ksh) (d >= 0, a register); P0, P1 and ta..td scratch (ta odd), t_big the K name of the top."""
    big = (4 << 24) >> ksh
    lbl = new("kn")
    e(f"{ta} = 1;"); e(f"{ta} <<= {big.bit_length() - 1};")          # (4 << 24) >> ksh, a power of two
    e(f"CC = {ta} <= {d};")
    k(dst if dst != d else tb, t_big)
    if dst == d: e(f"IF CC {d} = {tb};")
    e(f"IF CC JUMP {lbl};")
    e(f"{tb} = {d} << {ksh};")                                        # u
    e(f"{tc} = {tb} >> 18;")                                          # i
    e(f"{tb} <<= 14;"); e(f"{tb} >>= 24;")                            # f = (u >> 10) & 255
    e(f"P0 = {tc};"); e(f"P1 = [P5 + {TANH}];"); e("P0 = P1 + (P0 << 2);")
    e(f"{tc} = [P0];"); e(f"{td} = [P0 + 4];")
    e(f"{td} = {td} - {tc};"); e(f"{td} >>>= 8;")
    e(f"{ta} = {td}.L * {tb}.L (IS);")
    e(f"{tc} = {tc} + {ta};")
    e(f"{dst} = {tc} >>> {ksh};")
    e(f"{lbl}:")

_n = [0]
def new(tag): _n[0] += 1; return f".L{tag}{_n[0]}"

ool = []        # out-of-line blocks: (lines), placed before or after the loop
def sat(x, tag_list):
    """x = gz_sat(x, GZ_R4558_HI, GZ_R4558_LO, &past), the knees out of line (appended to tag_list). Uses R0, R1,
    R3, R5, R6 out of line only; x must be R2 or R4."""
    hi, lo, back = new("sh"), new("sl"), new("sb")
    k("R0", "HIK"); k("R1", "LOK")
    e(f"CC = R0 < {x};"); e(f"IF CC JUMP {hi};")
    e(f"CC = {x} < R1;"); e(f"IF CC JUMP {lo};")
    e(f"{back}:")
    blk = []
    global out
    keep = out; out = blk
    e(f"{hi}:")
    k("R0", "HIK"); e(f"R6 = {x} - R0;")
    knee("R6", "R6", 2, "T2", "R1", "R3", "R5", "R0")
    k("R0", "HIK"); ef(1, f"{x} = R0 + R6;", f"{x} = R0 - R6;")
    e(f"R0 = [P5 + {PAST}];"); e("R0 += 1;"); e(f"[P5 + {PAST}] = R0;")
    e(f"JUMP {back};")
    e(f"{lo}:")
    k("R0", "LOK"); e(f"R6 = R0 - {x};")
    knee("R6", "R6", 2, "T2", "R1", "R3", "R5", "R0")
    k("R0", "LOK"); ef(2, f"{x} = R0 - R6;", f"{x} = R0 + R6;")
    e(f"R0 = [P5 + {PAST}];"); e("R0 += 1;"); e(f"[P5 + {PAST}] = R0;")
    e(f"JUMP {back};")
    out = keep
    tag_list.extend(blk)

def vgc_of(reg, c):
    e(f"{reg} = [SP + 12];")                                    # the gate control of this channel (the caller's)

def node_vca(c, oo):
    """R2 = vp -> R2 = o (IC2B's output, before gz_sat): -10 x gz_mulq15(vth, gz_ratio(...))."""
    k("R6", "M1")
    mulq15("R2", "R2", "R6.L", "R1", "R0")                       # vth
    e("[SP + 8] = R2;")                                          # vth kept (SP + 8 is the VCF's only)
    # gz_ratio's column. a = vth + 9 V: its clamp to 0 .. 18 V - 1 never acts, vp being IC2A's gz_sat output (within
    # its rails, -7.3 .. +8 V: a within 3 .. 15.6 V), so it is left out. The three column scales as one: cv = a below
    # 8 V; (a - 6 V) << 2 from 8 V (= ((a - 8 V) << 2) + 64 columns); a + 6 V from 10 V (= a - 10 V + 128 columns);
    # then i = cv >> 21 and fi = (cv << 11) >> 24 (the added columns' bits leave fi by the shift).
    k("R3", "A9"); k("R4", "V6"); k("R5", "A8"); k("R6", "A10")
    e("R0 = R2 + R3;")                                           # a
    e("R1 = R0 - R4;"); e("R1 = R1 << 2;"); e("R3 = R0 + R4;")
    e("CC = R6 <= R0;"); e("IF CC R1 = R3;")
    e("CC = R5 <= R0;"); e("IF CC R0 = R1;")                     # cv
    e("R3 = R0 >> 21;")                                          # i
    e("R4 = R0 << 11;"); e("R4 = R4 >> 24;")                     # fi
    # the row: the gate below -3.5 V reads the low table (1/8 V rows from -6 V: bl >> 3 in the main rows' scale)
    e("R6 = [SP + 12];")                                         # this channel's gate control
    k("R0", "H7"); k("R1", "ZERO"); k("R5", "BMAX")
    e("R0 = R6 + R0;"); e("R0 = MAX (R0, R1);"); e("R0 = MIN (R0, R5);")
    k("R5", "V6"); e("R5 = R5 + R6;"); e("R5 = MAX (R5, R1);"); k("R1", "BLMAX"); e("R5 = MIN (R5, R1);")
    ef(5, "R5 = R5 >> 3;", "R5 = R5 >> 2;")
    e(f"P0 = [P5 + {RATIO}];"); e(f"P1 = [P5 + {RATIO_LO}];")
    k("R1", "VLO"); e("CC = R6 < R1;"); e("IF CC R0 = R5;"); e("IF CC P0 = P1;")
    k("R6", "NV")
    e("R5 = R0 >> 18;"); e("R5 = R5.L * R6.L (IS);")           # g x GZ_NV_VCA
    e("R5 = R5 + R3;"); e("P2 = R5;"); e("P0 = P0 + (P2 << 1);")
    e("R0 = R0 << 14;"); e("R0 = R0 >> 24;")                     # fg
    e("R5 = W[P0] (Z);"); e("R6 = W[P0 + 2] (Z);"); e("R1 = W[P0 + 386] (Z);"); e("R3 = W[P0 + 388] (Z);")
    e("R6 = R6 - R5;"); e("R3 = R3 - R1;")
    e("R2 = R6.L * R4.L (IS);"); e("R3 = R3.L * R4.L (IS);")
    e("R2 = R2 >>> 8;"); e("R3 = R3 >>> 8;"); e("R5 = R5 + R2;"); e("R1 = R1 + R3;")   # x0, x1
    e("R1 = R1 - R5;"); e("R1 = R1.L * R0.L (IS);"); e("R1 = R1 >>> 8;"); e("R5 = R5 + R1;")   # the ratio
    e("R2 = [SP + 8];")                                          # vth
    mulq15("R2", "R2", "R5.L", "R1", "R0")                       # vx
    e("R0 = R2 << 3;"); e("R1 = R2 + R2;"); e("R2 = R0 + R1;"); e("R2 = -R2;")

def node_vcf(c, oo, blocks):
    """R2 = vp -> R2 = oi (before IC2B's gz_sat); the band-pass's states updated after the sat (vcf_after)."""
    k("R6", "F1")
    mulq15("R4", "R2", "R6.L", "R1", "R0", 7)                    # A0 vp
    e(f"R3 = [P4 + {oo + C_S3}];")
    mulq15("R0", "R3", "R6.H", "R1", "R0", 7)                    # B3 s3
    e("R4 = R4 - R0;")
    e(f"R5 = [P4 + {oo + C_S2}];")
    k("R6", "F2")
    mulq15("R0", "R5", "R6.L", "R1", "R0", 4)                    # B2 s2
    e("R4 = R4 + R0;")                                           # dl
    e("R0 = R3 + R4;")                                           # vx (Q27)
    # gz_fet
    e("R1 = R0 >>> 3;")                                          # vx24
    vgc_of("R6", c)
    k("R2", "VGJ"); e("R6 = MIN (R6, R2);")
    e("R5 = R1 + R2;"); e("CC = R5 < R6;"); e("R2 = CC;"); e("IF CC R6 = R5;")   # follows
    e("CC = R0 < 0;")
    e("R5 = R6 - R1;"); e("IF CC R6 = R5;")                      # vgs
    e("R5 = -R0;"); e("IF CC R0 = R5;")                          # vds
    e("R1 = CC;"); e("[SP + 4] = R1;")                           # neg
    e("CC = R2 < R1;"); e("R2 = CC;"); e("[SP + 8] = R2;")       # neg and not follows
    e("R3 = R0 >>> 3;")                                          # vds24
    k("R5", "VTO"); e("R6 = R6 - R5;")                           # vov
    pinch, soft, softb, satl, fetb, done = new("pin"), new("sof"), new("sob"), new("sat"), new("feb"), new("fdo")
    k("R5", "SL"); e("R1 = -R5;"); e(f"CC = R6 <= R1;"); e(f"IF CC JUMP {pinch};")
    e(f"CC = R6 < R5;"); e(f"IF CC JUMP {soft};")
    e(f"{softb}:")
    k("R5", "ZERO"); e("R1 = MAX (R3, R5);"); k("R5", "V12"); e("R1 = MIN (R1, R5);")   # clamp(vds24, 0, 12 V)
    k("R5", "F2")
    e("R2 = R1.L * R5.H (FU);"); e("R5 = R1.H * R5.H (M, IS);"); e("R2 >>= 15;"); e("R5 = R5 + R5;"); e("R2 = R2 + R5;")
    e("R2 >>>= 7;")                                              # t
    e("CC = R3 < R6;"); e(f"IF !CC JUMP {satl};")
    # triode
    e("R5 = R6 + R6;"); e("R5 = R5 - R3;")                       # 2 vov - vds24
    k("R3", "F2")
    e("R6 = R5.L * R3.H (FU);"); e("R3 = R5.H * R3.H (M, IS);"); e("R6 >>= 15;"); e("R3 = R3 + R3;"); e("R6 = R6 + R3;")
    e("R6 >>>= 7;")                                              # g
    e("R5 = R6 + R2;"); e("R3 = R6 - R2;")
    e("R2 = [SP + 8];"); e("CC = R2 == 0;"); e("IF !CC R3 = R5;")    # slope
    e("R6 >>>= 9;")                                              # g >> 9
    k("R5", "Q27"); e("CC = R0 < R5;"); e("IF !CC R0 = R1;")
    mulq15("R0", "R0", "R6.L", "R1", "R0")
    ef(8, "R5 = R0 << 3;", "R5 = R0 << 2;"); e("IF !CC R0 = R5;")                     # e
    e(f"{fetb}:")
    e("R1 = [SP + 4];"); e("CC = R1 == 0;"); e("R5 = -R0;"); e("IF !CC R0 = R5;")   # neg: -e
    k("R5", "ZERO"); e("R3 = MAX (R3, R5);"); k("R5", "SL"); e("R3 = MIN (R3, R5);"); e("R3 >>>= 9;")
    mulq15("R2", "R0", "R3.L", "R3", "R2")
    e("R4 = R4 - R0;"); e("R4 = R4 + R2;")                       # d
    e(f"{done}:")
    clamp2("R4", "D25", "ND25", "R0", "R1")
    e("R2 = R4 << 5;"); e("R0 = R4 << 1;"); e("R2 = R2 + R0;"); e("R2 = R2 + R4;")   # d x 35
    k("R6", "F3")
    mulq15("R0", "R4", "R6.L", "R1", "R0")
    e("R2 = R2 + R0;"); e("R2 = -R2;")                           # oi
    # out of line: pinched off (d = dl), the soft edge, saturation
    global out
    keep = out; out = blocks
    e(f"{pinch}:"); ef(6, "NOP;", "R4 += 1;"); e(f"JUMP {done};")
    e(f"{soft}:")
    e("R1 = R6 + R5;")                                           # u = vov + 2^23
    e("R5 = R1 >> 17;"); e("P0 = R5;"); e(f"P1 = [P5 + {SOFTPLUS}];"); e("P0 = P1 + (P0 << 2);")
    e("R1 <<= 15;"); e("R1 >>= 24;")                             # f = (u >> 9) & 255
    e("R6 = [P0];"); e("R5 = [P0 + 4];"); e("R5 = R5 - R6;"); e("R5 *= R1;"); ef(7, "R5 >>>= 8;", "R5 >>>= 7;"); e("R6 = R6 + R5;")
    e(f"JUMP {softb};")
    e(f"{satl}:")
    mulpart("R2", "R6", "R6", "R1", "R0", "R3", "R2", 8, 8, 24)   # gz_mul24(vov, vov)
    k("R5", "F2")
    e("R0 = R2.L * R5.H (FU);"); e("R1 = R2.H * R5.H (M, IS);"); e("R0 >>= 15;"); e("R1 = R1 + R1;"); e("R0 = R0 + R1;")
    e("R0 >>>= 7;"); ef(9, "R0 <<= 3;", "R0 <<= 2;")                              # e
    e("R2 = R6.L * R5.H (FU);"); e("R3 = R6.H * R5.H (M, IS);"); e("R2 >>= 15;"); e("R3 = R3 + R3;"); e("R2 = R2 + R3;")
    e("R2 >>>= 7;"); e("R3 = R2 + R2;")
    e("R2 = [SP + 8];"); e("CC = R2 == 0;"); e("R2 = 0;"); e("IF CC R3 = R2;")    # slope
    e(f"JUMP {fetb};")
    out = keep

def vcf_after(oo):
    """after IC2B's sat: R4 = d, R2 = o; C3's and C2's histories."""
    e(f"R3 = [P4 + {oo + C_S3}];")
    e("R0 = R3 + R4;")                                           # s3 + d
    e("R1 = R0 >>> 3;"); e("R1 = R1 - R2;")                      # v2
    clamp2("R0", "V10Q27", "NV10Q27", "R5", "R6")
    e("R3 >>>= 1;"); e("R0 = R0 - R3;")
    clamp2("R0", "V5Q27", "NV5Q27", "R5", "R6")
    e("R0 = R0 + R0;"); e(f"[P4 + {oo + C_S3}] = R0;")
    e(f"R5 = [P4 + {oo + C_S2}];"); e("R1 = R1 + R1;"); e("R1 = R1 - R5;")
    clamp2("R1", "V24", "NV24", "R5", "R6")
    e(f"[P4 + {oo + C_S2}] = R1;")

def channel(c, mode, blocks):
    oo = 0
    ib = "I0"
    e(f"R7 = [{ib}];")
    e(f"R6 = [P5 + {VFS}];")
    e("R7 = R7 >>> 7;")                                          # x
    e(f"R1 = [P5 + {PKD}];")                                     # v0.1.6: the dry's peak (the level cap)
    e("R0 = ABS R7;"); ef(17, "R1 = MAX (R1, R0);", "R1 = R0;"); e(f"[P5 + {PKD}] = R1;")
    mulq15("R0", "R7", "R6.L", "R1", "R0"); e("R0 = R0 << 2;")  # vin
    e(f"R2 = [P4 + {oo + C_HPX}];"); e(f"R3 = [P4 + {oo + C_HPY}];"); k("R6", "HP")
    e(f"[P4 + {oo + C_HPX}] = R0;")
    e("R2 = R0 - R2;")                                           # dx
    mulq15("R4", "R2", "R6.L", "R5", "R4", 8)
    mulq15("R0", "R3", "R6.H", "R1", "R0", 7)
    e("R2 = R2 + R3;"); e("R2 = R2 - R4;"); e("R2 = R2 - R0;")   # vh
    e(f"[P4 + {oo + C_HPY}] = R2;")
    clamp2("R2", "V4", "NV4", "R5", "R6")
    e("R3 = R2 << 3;"); e("R4 = R2 + R2;"); e("R2 = R2 + R3;"); e("R2 = R2 + R4;")   # x 11
    sat("R2", blocks)                                            # vp
    if mode == "vca":
        node_vca(c, oo)
        sat("R2", blocks)                                        # o
    else:
        node_vcf(c, oo, blocks)
        sat("R2", blocks)                                        # o
        vcf_after(oo)
    # the DC blocker
    e(f"R0 = [P4 + {oo + C_DCX}];"); e(f"R1 = [P4 + {oo + C_DCY}];"); k("R6", "M1")
    e("R2 = -R2;")                                               # wet
    e(f"[P4 + {oo + C_DCX}] = R2;")
    e("R3 = R2 - R0;"); e("R3 = R3 + R1;")
    mulq15("R0", "R1", "R6.H", "R1", "R0", 10)
    e("R3 = R3 - R0;"); e(f"[P4 + {oo + C_DCY}] = R3;")         # yd
    # gz_scale
    clamp2("R3", "Y29", "NY29", "R4", "R5")
    e(f"R6 = [P5 + {MANT15}];")
    mulq15("R3", "R3", "R6.L", "R1", "R0")
    e(f"R4 = [P5 + {LIM}];"); e(f"R5 = [P5 + {NLIM}];"); e(f"R6 = [P5 + {SHA}];")
    e("R3 = MIN (R3, R4);"); e("R3 = MAX (R3, R5);"); e("R3 = ASHIFT R3 BY R6.L;"); ef(16, "NOP;", "R3 += 1;")
    clamp2("R3", "V4", "NV4", "R4", "R5")                       # y
    e(f"R1 = [P5 + {PK}];")
    e("R0 = ABS R3;"); e("R1 = MAX (R1, R0);"); e(f"[P5 + {PK}] = R1;")
    # MIX (out of line below 100)
    mx, mb = new("mx"), new("mb")
    e(f"R0 = [P5 + {MIX}];"); e(f"R1 = [P5 + {ONE15}];"); e("CC = R0 == R1;"); e(f"IF !CC JUMP {mx};")
    e(f"{mb}:")
    # gz_out_clip (out of line past 0.875)
    ch_, cl_, cb = new("ch"), new("cl"), new("cb")
    k("R0", "CLIP"); k("R1", "NCLIP")
    e("CC = R0 < R3;"); e(f"IF CC JUMP {ch_};")
    e("CC = R3 < R1;"); e(f"IF CC JUMP {cl_};")
    e(f"{cb}:")
    e("R3 = R3 << 7;"); e(f"[{ib}++] = R3;")
    global out
    keep = out; out = blocks
    e(f"{mx}:")
    e("R1 = R1 - R0;")                                           # 32768 - mix (1 .. 32831: unsigned)
    mulq15("R4", "R7", "R1.L", "R5", "R4")
    mulq15s("R3", "R3", "R0.L", "R7", "R6")                      # mix may be a little under 0 (see mulq15s)
    ef(10, "R3 = R3 + R4;", "R3 = R3 - R4;")
    e(f"JUMP {mb};")
    e(f"{ch_}:")
    e("R6 = R3 - R0;")
    knee("R6", "R6", 3, "T3", "R1", "R2", "R4", "R5")
    k("R0", "CLIP"); ef(3, "R3 = R0 + R6;", "R3 = R0 - R6;"); e(f"JUMP {cb};")
    e(f"{cl_}:")
    e("R6 = R1 - R3;")
    knee("R6", "R6", 3, "T3", "R1", "R2", "R4", "R5")
    k("R0", "NCLIP"); ef(4, "R3 = R0 - R6;", "R3 = R0 + R6;"); e(f"JUMP {cb};")
    out = keep

def frames(mode):
    name = f"_gz_frames_{mode}"
    e(f"/* {name[1:]}: written by gen_bfin.py. R0: GzState*, R1: GzLoop*. */")
    e(".align 4")
    e(f".global {name}"); e(f".type {name}, STT_FUNC")
    e(f"{name}:")
    e("[--SP] = (R7:4, P5:3);")
    e("[--SP] = RETS;")                                          # the routine calls its own subroutines
    e(f"SP += -{FRAME};")
    e("P4 = R0;"); e("P4 += 4;"); e("P5 = R1;"); e(f"P3 = [P5 + {KPTR}];")
    for i, nm in enumerate(MODE_SP[mode]): e(f"R0 = [P3 + {K[nm]}];"); e(f"[SP + {16 + 4 * i}] = R0;")
    mode_now[0] = mode
    e(f"R0 = [P5 + {LEFT}];"); e("I2 = R0;"); e(f"R0 = [P5 + {RIGHT}];"); e("I3 = R0;")
    e(f"R0 = [P5 + {FRAMES}];"); e("CC = R0 <= 0;"); e(f"IF !CC JUMP .Lhas_{mode};"); e(f"JUMP.L .Lend_{mode};")
    e(f".Lhas_{mode}:")
    e("[SP] = R0;"); e("R0 += 3;"); e("R0 >>= 2;"); e("P0 = R0;")
    e(f"JUMP.L .Lgo_{mode};")
    global out
    head = out; out = []
    e(f".Lgo_{mode}:")
    e(f"LSETUP (.Log_{mode}, .Loe_{mode}) LC1 = P0;")
    e(f".Log_{mode}:")
    e("CALL .Lgz_lfo;")
    e(f"R1 = [P5 + {VGC}];"); e("R0 = R0 - R1;"); e("R0 >>>= 2;"); e(f"[P5 + {VSTEP}] = R0;")
    e("R0 = [SP];"); e("R1 = 4;"); e("R2 = MIN (R0, R1);"); e("R0 = R0 - R1;"); e("[SP] = R0;"); e("P1 = R2;")
    e(f"LSETUP (.Lib_{mode}, .Lie_{mode}) LC0 = P1;")
    e(f".Lib_{mode}:")
    e(f"R0 = [P5 + {VGC}];"); e(f"R1 = [P5 + {VSTEP}];"); e("R0 = R0 + R1;"); e(f"[P5 + {VGC}] = R0;")
    e("[SP + 12] = R0;"); e("I0 = I2;")
    pre, post = [], []
    if INLINE.get(mode): channel(0, mode, pre)
    else: e(f"CALL .Lch_{mode};")
    e("I2 = I0;"); e(f"R0 = [P5 + {VGC}];"); k("R1", "MIS"); e("R0 = R0 - R1;"); e("[SP + 12] = R0;")
    e("I0 = I3;"); e(f"P4 += {CHAN};")
    if INLINE.get(mode): channel(1, mode, post)
    else: e(f"CALL .Lch_{mode};")
    e("I3 = I0;"); e(f"P4 += -{CHAN};")
    e(f"R0 = [P5 + {MIX}];"); e(f"R1 = [P5 + {MSTEP}];"); e("R0 = R0 + R1;"); e(f"[P5 + {MIX}] = R0;")
    e(f"R0 = [P5 + {VFS}];"); e(f"R1 = [P5 + {FSTEP}];"); e("R0 = R0 + R1;")
    e(f".Lie_{mode}:")
    e(f"[P5 + {VFS}] = R0;")
    e(f".Loe_{mode}:")
    e("NOP;")
    e(f".Lend_{mode}:")
    e(f"SP += {FRAME // 2};"); e(f"SP += {FRAME // 2};")
    e("RETS = [SP++];")
    e("(R7:4, P5:3) = [SP++];")
    e("RTS;")
    body = out; out = head
    out.extend(pre)                                              # the left channel's out-of-line code, before the loop
    out.extend(body)
    out.extend(post)                                             # the right channel's, after it (+-1 KB reach)
    e(f".size {name}, .-{name}")
    if not INLINE.get(mode):
        # one channel: P4 its GzChan, I0 its buffer's cursor (moved on), [SP + 12] its gate control
        blocks = []
        e(f".Lch_{mode}:")
        channel(0, mode, blocks)
        e("RTS;")
        out.extend(blocks)

def lfo():
    """.Lgz_lfo: P4 = s + 4, P5 = GzLoop*, P3 = K. The LFO's step (gz_lock_step or gz_lfo_step) and gz_lfo_after: R0
    = the gate control at the step's end. Uses R0..R7, P0..P2."""
    e(".Lgz_lfo:")
    e("P2 = P4;"); e("P2 += -4;")                                # s
    e(f"R7 = [P5 + {LOCKED}];"); e("CC = R7 == 0;"); e("IF !CC JUMP .Llk;")
    # gz_lfo_step
    e(f"R0 = [P2 + {S_RAMP}];"); e(f"R1 = [P2 + {S_HI}];"); e(f"R2 = [P5 + {UP}];")
    e("CC = R1 == 0;"); e("IF !CC JUMP .Lfdn;")
    k("R3", "THRUP"); e("R4 = R3 - R0;")                         # gap
    e("R5 = R2 << 2;"); e("R5 = R0 + R5;")                       # ramp + 4 up
    e("CC = R3 < R5;"); e("IF CC JUMP .Lfup_x;")
    e("R0 = R5;"); e("JUMP .Lfset;")
    e(".Lfup_x:")
    e("R6 = 3;")
    e("CC = R2 <= R4;"); e("R7 = CC;"); e("R6 = R6 - R7;")
    e("R5 = R2 + R2;"); e("CC = R5 <= R4;"); e("R7 = CC;"); e("R6 = R6 - R7;")
    e("R5 = R5 + R2;"); e("CC = R5 <= R4;"); e("R7 = CC;"); e("R6 = R6 - R7;")   # 4 - j
    k("R5", "RESET"); e("R5 = R2 - R5;"); e("R5 *= R6;"); e("R0 = R3 + R5;"); ef(12, "NOP;", "R0 += 1;")
    e("R1 = 1;"); e("JUMP .Lfset;")
    e(".Lfdn:")
    k("R5", "RESET"); e("R5 = R5 - R2;")                         # fall
    k("R3", "THRDN"); e("R4 = R0 - R3;")                         # gap
    e("R6 = R5 << 2;"); e("R6 = R0 - R6;")
    e("CC = R6 < R3;"); e("IF CC JUMP .Lfdn_x;")
    e("R0 = R6;"); e("JUMP .Lfset;")
    e(".Lfdn_x:")
    e("R6 = 3;")
    e("CC = R5 <= R4;"); e("R7 = CC;"); e("R6 = R6 - R7;")
    e("R1 = R5 + R5;"); e("CC = R1 <= R4;"); e("R7 = CC;"); e("R6 = R6 - R7;")
    e("R1 = R1 + R5;"); e("CC = R1 <= R4;"); e("R7 = CC;"); e("R6 = R6 - R7;")
    e("R6 *= R2;"); e("R0 = R3 + R6;"); ef(13, "NOP;", "R0 += 1;"); e("R1 = 0;")
    e(".Lfset:")
    e(f"[P2 + {S_RAMP}] = R0;"); e(f"[P2 + {S_HI}] = R1;")
    e("JUMP .Lafter;")
    # gz_lock_step
    e(".Llk:")
    e(f"R0 = [P2 + {S_LKPH}];"); e("R1 = 1024 (Z);"); e("R0 = R0 + R1;")
    e(f"R1 = [P2 + {S_LKN}];"); e("CC = R1 <= R0 (IU);"); e("R2 = R0 - R1;"); e("IF CC R0 = R2;")
    e(f"[P2 + {S_LKPH}] = R0;")
    k("R6", "SPAN")
    e(f"R1 = [P2 + {S_LKRISE}];"); e("CC = R0 < R1 (IU);"); e("IF !CC JUMP .Llkf;")
    e(f"R2 = [P2 + {S_LKUP}];")
    e("R3 = R0 >> 8;"); e("R3 *= R2;")
    e("R4 = R0 << 24;"); e("R4 >>= 24;"); e("R4 *= R2;"); e("R4 >>= 8;")
    e("R3 = R3 + R4;")                                           # a
    k("R0", "THRDN"); e("R0 = R0 + R3;"); k("R1", "THRUP"); e("CC = R6 <= R3 (IU);"); e("IF CC R0 = R1;")
    e("R1 = 0;"); e("JUMP .Lfset;")
    e(".Llkf:")
    e("R0 = R0 - R1;")                                           # t
    e(f"R2 = [P2 + {S_LKFALL}];")
    e("R3 = R0 >> 8;"); e("R3 *= R2;")
    e("R4 = R2 >> 8;"); e("R5 = R0 << 24;"); e("R5 >>= 24;"); e("R4 *= R5;"); ef(11, "NOP;", "R4 += 1;")
    e("R3 = R3 + R4;")                                           # a
    k("R0", "THRUP"); e("R0 = R0 - R3;"); k("R1", "THRDN"); e("CC = R6 <= R3 (IU);"); e("IF CC R0 = R1;")
    e("R1 = 1;"); e("JUMP .Lfset;")
    # gz_lfo_after
    e(".Lafter:")
    e(f"R7 = [P2 + {S_RAMP}];"); e("R7 >>>= 4;")                 # ramp (Q24)
    k("R6", "RQ2"); mul30("R0", "R7", "R6")
    e(f"R1 = [P5 + {VSHP}];"); e("R0 = R0 + R1;")                # vth
    k("R1", "V7"); e("R0 = R0 + R1;"); e("R1 = 0;"); e("R0 = MAX (R0, R1);"); k("R1", "V14"); e("R0 = MIN (R0, R1);")
    e("R0 >>>= 11;")                                             # pos
    e("R1 = R0 >> 8;"); e("R2 = 447 (X);"); e("R1 = MIN (R1, R2);")   # i (448 << 8: 447 and f 256, the same value)
    e("R2 = R1 << 8;"); e("R0 = R0 - R2;")                       # f
    e("P0 = R1;"); e(f"P1 = [P5 + {TRI}];"); e("P0 = P1 + (P0 << 2);")
    e("R1 = [P0];"); e("R2 = [P0 + 4];"); e("R2 = R2 - R1;")     # t[i], d
    e("R3 = R2 >>> 8;"); e("R3 = R3.L * R0.L (IS);")
    e("R4 = R2 << 24;"); e("R4 >>= 24;"); e("R4 = R4.L * R0.L (IS);"); e("R4 >>>= 8;")
    e("R1 = R1 + R3;"); e("R6 = R1 + R4;")                       # target
    e(f"R5 = [P2 + {S_TRI}];"); e("R5 = R5 - R6;")
    k("R4", "ATRI"); mul30("R5", "R5", "R4")
    e("R5 = R5 + R6;")
    # gz_sat on IC3C's rails (the count is a dummy)
    tl = new("tl")
    k("R0", "TLHIK"); e("CC = R0 < R5;"); e("IF !CC JUMP .Ltlo;")
    e("R6 = R5 - R0;"); knee("R6", "R6", 2, "T2", "R1", "R3", "R4", "R2"); k("R0", "TLHIK"); ef(14, "R5 = R0 + R6;", "R5 = R0 - R6;")
    e(f"JUMP {tl};")
    e(".Ltlo:")
    k("R0", "TLLOK"); e("CC = R5 < R0;"); e(f"IF !CC JUMP {tl};")
    e("R6 = R0 - R5;"); knee("R6", "R6", 2, "T2", "R1", "R3", "R4", "R2"); k("R0", "TLLOK"); e("R5 = R0 - R6;")
    e(f"{tl}:")
    e(f"[P2 + {S_TRI}] = R5;")
    # the wave: R7 the ramp, R5 the triangle
    e(f"R0 = [P5 + {WAVE}];")
    e("R1 = R7;")                                                # rising
    e("R2 = -R7;"); e("CC = R0 == 1;"); e("IF CC R1 = R2;")
    e("CC = R0 == 2;"); e("IF CC R1 = R5;")
    k("R2", "SQHI"); k("R3", "SQLO"); e("CC = R7 < 0;"); ef(15, "IF !CC R2 = R3;", "IF CC R2 = R3;"); e("CC = R0 == 3;"); e("IF CC R1 = R2;")
    e(f"R0 = [P2 + {S_LFO}];"); e(f"[P2 + {S_LFO}] = R1;")
    e("R1 >>>= 1;"); e("R0 >>>= 1;"); e("R7 = R1 + R0;")
    e(f"R6 = [P5 + {DD}];"); mul30("R7", "R7", "R6")             # vw
    e(f"R4 = [P2 + {S_CZ}];")
    e("R7 = R7 - R4;"); e(f"R6 = [P5 + {WV}];"); mul30("R7", "R7", "R6"); e("R7 = R7 + R4;")   # aim
    e(f"R5 = [P2 + {S_CY}];")
    e("R6 = R5 - R7;"); e(f"R3 = [P5 + {DEC}];"); mul30("R6", "R6", "R3"); e("R6 = R6 + R7;")   # ny
    e(f"[P2 + {S_CY}] = R6;")
    e("R5 = R5 + R6;"); e("R5 >>>= 1;")                          # my
    e("R5 = R5 - R4;"); k("R6", "C5R6X4"); mul30("R5", "R5", "R6")
    e(f"R7 = [P5 + {VB}];"); e("R7 = R7 - R4;"); e(f"R6 = [P5 + {KB4}];"); mul30("R7", "R7", "R6")
    e("R4 = R4 + R5;"); e("R4 = R4 + R7;"); k("R0", "I5X4"); e("R4 = R4 + R0;")
    e(f"[P2 + {S_CZ}] = R4;")
    k("R0", "VD1"); e("R0 = R0 + R4;")
    e("RTS;")


# ---- the packer: a load (or a store) goes into the parallel slot of an earlier 32-bit ALU / MAC instruction, so it
# costs no cycle. A load moves up past instructions that neither name its destination nor write its address register,
# never past a label, a branch, a call, a store or another packed instruction; a store joins only the instruction just
# before it, when that does not write the stored register. Everything else keeps its place.
import re as _re
REG = _re.compile(r"\b(R[0-7]|P[0-5]|SP|FP|I[0-3]|M[0-3]|B[0-3]|L[0-3]|A[01]|CC|LC[01]|RETS|ASTAT)\b")
ALU = [_re.compile(p) for p in [r"^R\d = R\d\.[HL] \* R\d\.[HL]", r"^R\d = (MIN|MAX) \(R\d, R\d\);$",
       r"^R\d = ABS R\d;$", r"^R\d = R\d [+-] R\d \(NS\);$", r"^R\d = R\d (>>>|>>|<<) \d+;$",
       r"^R\d = ASHIFT R\d BY R\d\.L;$", r"^R\d = -R\d \(NS\);$"]]
LOAD = _re.compile(r"^(R\d) = (?:\[(P[0-5]|SP)(?: \+ (\d+))?\]|W\[(P[0-5])(?: \+ (\d+))?\] \((?:Z|X)\)|\[(I[0-3])\]);$")
STORE = _re.compile(r"^\[(P[0-5]|SP)(?: \+ (\d+))?\] = (R\d);$|^\[(I[0-3])\+\+\] = (R\d);$")
def _norm(t):
    """the 32-bit (DSP) spelling of a simple ALU line, or None"""
    m = _re.match(r"^(R\d) (>>>|>>|<<)= (\d+);$", t)
    if m: t = f"{m.group(1)} = {m.group(1)} {m.group(2)} {m.group(3)};"
    m = _re.match(r"^(R\d) = -(R\d);$", t)
    if m: t = f"{m.group(1)} = -{m.group(2)} (NS);"
    m = _re.match(r"^(R\d) = (R\d) ([+-]) (R\d);$", t)
    if m: t = f"{m.group(1)} = {m.group(2)} {m.group(3)} {m.group(4)} (NS);"
    return t if any(p.match(t) for p in ALU) else None
def _regs(t): return set(REG.findall(t))
def _dests(t):
    d = set(_re.findall(r"(?:^|, |IF !?CC )(R\d|P[0-5]|I[0-3]|CC|SP|A[01]|LC[01]|RETS)\s*(?:=|\+=|-=|>>=|>>>=|<<=)(?!=)", t))
    d |= set(_re.findall(r"(I[0-3]|P[0-5]|SP)\+\+", t))
    return d
def _barrier(t):
    return t.endswith(":") or t.startswith(".") or "JUMP" in t or "CALL" in t or "RTS" in t or "LSETUP" in t \
        or "SP++" in t or "--SP" in t or t.startswith("/*") or t == "NOP;" or "SP +=" in t
_MEMW = _re.compile(r"\[(P[0-5]|SP|I[0-3])(?:\+\+)?(?: \+ (\d+))?\] =")
def _clobbers(t, base, off):
    """a store in t that may write the word a load from [base + off] reads: the same base and offset (each base
    register reaches its own memory: P3 the constants, P0..P2 the tables, P4 the state, P5 the GzLoop, SP the
    frame, I0..I3 the buffers; none of them overlaps another)"""
    for m in _MEMW.finditer(t):
        b, o = m.group(1), int(m.group(2) or 0)
        if b == base and (o == off or b.startswith("I")): return True
    return False
def pack(lines):
    L = [l.strip() for l in lines]
    slot = [None] * len(L)            # a packed instruction's 16-bit part
    gone = [False] * len(L)
    for j, t in enumerate(L):
        m = LOAD.match(t)
        if m:
            off = int(m.group(3) or m.group(5) or 0)
            if (m.group(2) and (off > 60 or off % 4)) or (m.group(4) and (off > 30 or off % 2)): continue
            dest = m.group(1); addr = m.group(2) or m.group(4) or m.group(6)
            i = j - 1
            while i >= 0:
                u = L[i]
                if gone[i]: i -= 1; continue
                if slot[i] is None and _norm(u) and dest not in _regs(u) and addr not in _dests(u) \
                        and not _clobbers(u, addr, off): break
                if _barrier(u) or dest in _regs(u) or addr in _dests(u) or _clobbers(u, addr, off) \
                        or (slot[i] and (dest in _regs(slot[i]) or _clobbers(slot[i] + ";", addr, off))): i = -1; break
                i -= 1
            if i >= 0: L[i] = _norm(L[i]); slot[i] = t[:-1]; gone[j] = True
            continue
        m = STORE.match(t)
        if m and j > 0 and not gone[j - 1] and slot[j - 1] is None and _norm(L[j - 1]):
            off = int(m.group(2) or 0); src = m.group(3) or m.group(5); addr = m.group(1) or m.group(4)
            if off <= 60 and off % 4 == 0 and src not in _dests(L[j - 1]) and addr not in _dests(L[j - 1]):
                L[j - 1] = _norm(L[j - 1]); slot[j - 1] = t[:-1]; gone[j] = True
    res = []
    for k, t in enumerate(L):
        if gone[k]: continue
        if slot[k]: t = f"{t[:-1]} || {slot[k]} || NOP;"
        res.append(t if (t.endswith(":") or t.startswith(".")) else "\t" + t)
    return res

e("/* gristle_bfin (Gristleizer v0.1.6): written by opt/asm/gen_bfin.py, do not edit by hand. */")
e(".pushsection .text")
frames("vca")
frames("vcf")
mode_now[0] = None
e(".align 4")
lfo()
e(".popsection")
out = pack(out) if "--nopack" not in sys.argv else out
sys.argv = [a for a in sys.argv if a != "--nopack"]
# v0.1.6: gz_take_bfin, gz_take_input_c bit for bit (The Ring's rm_take_bfin, v0.13): R0 a GzTakeArgs* (left 0, right 4,
# ext 8, frames 12 (> 0), add 16). Saturating adds (S) as gz_sat_add. Not packed (its loads move their pointers).
TAKE = [
    "/* gz_take_bfin (v0.1.6): written by gen_bfin.py. gz_take_input_c bit for bit. R0: GzTakeArgs*. */",
    ".pushsection .text", ".align 4", ".global _gz_take_bfin", ".type _gz_take_bfin, STT_FUNC", "_gz_take_bfin:",
    "\t[--SP] = (R7:4, P5:3);", "\tP4 = R0;", "\tP1 = [P4 + 0];", "\tP2 = [P4 + 4];", "\tP0 = [P4 + 8];", "\tP5 = [P4 + 12];",
    "\tR3 = [P4 + 16];", "\tCC = R3 == 0;", "\tIF CC JUMP .Ltk0;",
    "\tLSETUP (.Ltab, .Ltae) LC0 = P5;", ".Ltab:", "\tR0 = [P0++];", "\tR1 = [P0++];", "\tR2 = [P1];", "\tR3 = [P2];",
    "\t" + ("R0 = R0 + R2 (NS);" if FAULT[0] == 18 else "R0 = R0 + R2 (S);"), "\tR1 = R1 + R3 (S);", "\t[P1++] = R0;", ".Ltae:",
    "\t[P2++] = R1;", "\tJUMP .Ltkd;",
    ".Ltk0:", "\tLSETUP (.Ltcb, .Ltce) LC0 = P5;", ".Ltcb:", "\tR0 = [P0++];", "\tR1 = [P0++];", "\t[P1++] = R0;", ".Ltce:",
    "\t" + ("[P2++] = R0;" if FAULT[0] == 19 else "[P2++] = R1;"),
    ".Ltkd:", "\t(R7:4, P5:3) = [SP++];", "\tRTS;", ".size _gz_take_bfin, .-_gz_take_bfin", ".popsection"]
out.extend(TAKE)
text = "\n".join(out) + "\n"
open(sys.argv[1] if len(sys.argv) > 1 else "gristle_bfin.s", "w").write(text)
if len(sys.argv) > 2:
    open(sys.argv[2], "w").write("""// gristle_bfin.h (v0.1.6): written by opt/asm/gen_bfin.py, do not edit by hand. The frames of gz_block_clock by hand in
// Blackfin assembly, bit for bit gz_frames_c of gristle_dsp.h: gz_frames_vca, gz_frames_vcf (each frame, left and right,
// from DRIVE's level to the output clipper; v0.1.6: the dry's peak for the level cap) and the LFO's step every 4 frames;
// v0.1.6: gz_take_bfin (the INPUT modes). Proved in the GNU Blackfin simulator
// against the C (opt/asm/bitexact.cpp, fuzz.cpp). Included once, by gristle.cpp.
#pragma once
#if defined(__bfin__)
__asm__(R"GZ(
""" + text + """)GZ");
#endif
""")
