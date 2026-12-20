// illusions_filt_bfin.h (v0.8): written by opt/asm/gen_filt.py, do not edit by hand. The render's sample loop by hand in
// Blackfin assembly, bit for bit the C of illusions_dsp.h (il_filt_c, il_line_c, il_line_x_c): il_filt_m (the filter G,
// the coupling C182 and the output, a sample a turn), il_line_m (the DOC and the voice line, a DOC frame of 3 samples a
// turn; FWD / TRIG, no boost), il_line_x (the same with the PLAY MODEs), il_line_b (with a VOLUME boost), il_line_mod
// (v0.18: oscillator 2 modulating oscillator 1, il_frame_mod; proved against its C by opt/asm/fuzz18.cpp, mod_render.cpp),
// il_line_bf (v0.18: il_line_b's work with both layers FWD / TRIG and no crossfade, faster).
// Proved in the GNU Blackfin simulator against v0.7's C (opt/asm/bitexact8.cpp). Included once, by illusions.cpp.
#pragma once
#if defined(__bfin__)
__asm__(R"IL(
/* il_filt_m (illusions v0.8): written by gen_filt.py. The filter G, the coupling C182 and the output of one mono
   block, a sample a turn; bit for bit il_filt_c of illusions_dsp.h. R0: const IlFiltArgs*. */
	.pushsection .text
	.align 4
	.global _il_filt_m
	.type _il_filt_m, STT_FUNC
_il_filt_m:
	[--SP] = (R7:4, P5:3);
	P5 = R0;
	P4 = [P5 + 32];
	[P4 + 36] = R0;
	P0 = [P5 + 0];
	R0 = [P0 + 0]; [P4 + 0] = R0;
	R0 = [P0 + 4]; [P4 + 4] = R0;
	R0 = [P0 + 8]; [P4 + 8] = R0;
	R0 = [P0 + 12]; [P4 + 12] = R0;
	R0 = [P0 + 16]; [P4 + 16] = R0;
	R0 = [P0 + 20]; [P4 + 20] = R0;
	R0 = [P0 + 24]; [P4 + 24] = R0;
	R0 = [P0 + 28]; [P4 + 28] = R0;
	P0 = [P5 + 4]; R0 = [P0]; [P4 + 32] = R0;
	P0 = [P5 + 8];
	R6 = [P0 + 0];
	R7 = [P0 + 4]; R7 = -R7;
	R0 = [P0 + 8]; [P4 + 48] = R0;
	R0 = [P0 + 12]; [P4 + 52] = R0;
	R0 = [P0 + 16]; R0 = -R0; [P4 + 56] = R0;
	R0.H = 0; R0.L = 0xFFFF; [P4 + 40] = R0; R0 = -R0; [P4 + 44] = R0;
	R0.H = 0x00FF; R0.L = 0xFFFF; [P4 + 60] = R0; R0 = -R0; [P4 + 64] = R0;
	R0.H = 0x1FFF; R0.L = 0xFFFF; [P4 + 72] = R0; R0.H = 0xE000; R0.L = 0; [P4 + 76] = R0;
	R0 = 961 (X); [P4 + 68] = R0;
	R2 = [P5 + 20]; [P4 + 80] = R2;
	P3 = [P5 + 12];
	P0 = [P5 + 24];
	P1 = [P5 + 28];
	R0 = [P5 + 16];
	CC = R0 <= 0;
	IF !CC JUMP .Lgo;
	JUMP.L .Lsave;
.Lgo:
	P2 = R0;
	R5.H = 0x0800; R5.L = 0x8000;
	P5 = 4096 (X);
	R0 = P4; I2 = R0; B2 = R0; L2 = 16;
	R0 += 16; I1 = R0; B1 = R0; L1 = 16;
	R0 += 24; I3 = R0; B3 = R0; L3 = 40;
	R1 = [I1++];
	R0 = 32767 (X);
	CC = R2 == R0;
	IF !CC JUMP .Lgain;
	JUMP.L .Lunity;
.Lgain:
	L3 = 44;
	LSETUP (.Lb_g, .Le_g) LC0 = P2;
.Lb_g:
	MNOP || R0 = [P3 + 4] || R2 = [I3++];
	R0 = MIN (R0, R2) || R3 = [P4 + 12] || R2 = [I3++];
	R0 = MAX (R0, R2) || R2 = [I3++] || NOP;
	R0 *= R2;
	R0 = R0 >>> 3 || R2 = [I3++] || NOP;
	R3 = R3 >>> 10 || R4 = [I3++] || NOP;
	R3 *= R2;
	R3 = ASHIFT R3 BY R4.L || R2 = [I3++] || NOP;
	R0 = R0 - R3 (NS) || R4 = [I3++] || NOP;
	R0 = MIN (R0, R2);
	R0 = MAX (R0, R4);
	R2 = R0 >>> 15;
	P2 = R2;
	P2 = P0 + (P2 << 1);
	R2 = R0 << 17 || R3 = W[P2++] (X) || NOP;
	R2 = R2 >> 17 || R4 = W[P2] (X) || NOP;
	R4 = R4 - R3 (NS);
	R4 = R4.L * R2.L (IS);
	R4 = R4 >>> 7;
	R3 = R3 << 8;
	R0 = R3 + R4 (NS);
	R0 = R0 << 4;
	R2 = R0 - R1 (NS) || R3 = [I2++] || NOP;
	R2 = R2 >>> 8;
	R2 *= R6;
	R2 = ASHIFT R2 BY R7.L || R1 = [I1++] || NOP;
	R3 = R3 + R2 (NS);
	R4 = R3 + R5 (NS);
	R4 = R4 >>> 16;
	P2 = R4;
	CC = P2 <= P5 (IU);
	IF !CC JUMP .Lclamp_g0;
.Lback_g0:
	P2 = P1 + (P2 << 1);
	R4 = W[P2] (X);
	R4 = R4 << 12 || [P4 + 0] = R3 || NOP;
	R0 = R4 + R3 (NS);
	R2 = R0 - R1 (NS) || R3 = [I2++] || NOP;
	R2 = R2 >>> 8 || [P4 + 16] = R0 || NOP;
	R2 *= R6;
	R2 = ASHIFT R2 BY R7.L || R1 = [I1++] || NOP;
	R3 = R3 + R2 (NS);
	R4 = R3 + R5 (NS);
	R4 = R4 >>> 16;
	P2 = R4;
	CC = P2 <= P5 (IU);
	IF !CC JUMP .Lclamp_g1;
.Lback_g1:
	P2 = P1 + (P2 << 1);
	R4 = W[P2] (X);
	R4 = R4 << 12 || [P4 + 4] = R3 || NOP;
	R0 = R4 + R3 (NS);
	R2 = R0 - R1 (NS) || R3 = [I2++] || NOP;
	R2 = R2 >>> 8 || [P4 + 20] = R0 || NOP;
	R2 *= R6;
	R2 = ASHIFT R2 BY R7.L || R1 = [I1++] || NOP;
	R3 = R3 + R2 (NS);
	R4 = R3 + R5 (NS);
	R4 = R4 >>> 16;
	P2 = R4;
	CC = P2 <= P5 (IU);
	IF !CC JUMP .Lclamp_g2;
.Lback_g2:
	P2 = P1 + (P2 << 1);
	R4 = W[P2] (X);
	R4 = R4 << 12 || [P4 + 8] = R3 || NOP;
	R0 = R4 + R3 (NS);
	R2 = R0 - R1 (NS) || R3 = [I2++] || NOP;
	R2 = R2 >>> 8 || [P4 + 24] = R0 || NOP;
	R2 *= R6;
	R2 = ASHIFT R2 BY R7.L || R4 = [P4 + 32] || R1 = [I1++];
	R3 = R3 + R2 (NS);
	A0 = R4;
	R4 = R3 + R5 (NS);
	R4 = R4 >>> 16;
	P2 = R4;
	CC = P2 <= P5 (IU);
	IF !CC JUMP .Lclamp_g3;
.Lback_g3:
	P2 = P1 + (P2 << 1);
	R4 = W[P2] (X);
	R4 = R4 << 12 || [P4 + 12] = R3 || NOP;
	R0 = R4 + R3 (NS);
	R3 = R3 << 3 || [P4 + 28] = R0 || R2 = [I3++];
	R4 = A0;
	R0 = R3 - R4 (NS);
	R3 = R0 >>> 11;
	R3 *= R2;
	R3 = R3 >>> 11 || R2 = [I3++] || NOP;
	R4 = R4 + R3 (NS) || R3 = [I3++] || NOP;
	R0 = MIN (R0, R2) || [P4 + 32] = R4 || NOP;
	R0 = MAX (R0, R3);
	R0 = R0 >>> 14 || R2 = [I3++] || NOP;
	R0 *= R2;
	R0 = R0 << 1;
	[P3++] = R0;
.Le_g:
	[P3++] = R0;
	JUMP.L .Ldone;
.Lclamp_g0:
	CC = R3 < 0;
	R3.H = 0x07FF; R3.L = 0x8000;
	R2 = -R3;
	IF CC R3 = R2;
	P2 = 0;
	IF CC JUMP .Lback_g0;
	P2 = P5;
	JUMP .Lback_g0;
.Lclamp_g1:
	CC = R3 < 0;
	R3.H = 0x07FF; R3.L = 0x8000;
	R2 = -R3;
	IF CC R3 = R2;
	P2 = 0;
	IF CC JUMP .Lback_g1;
	P2 = P5;
	JUMP .Lback_g1;
.Lclamp_g2:
	CC = R3 < 0;
	R3.H = 0x07FF; R3.L = 0x8000;
	R2 = -R3;
	IF CC R3 = R2;
	P2 = 0;
	IF CC JUMP .Lback_g2;
	P2 = P5;
	JUMP .Lback_g2;
.Lclamp_g3:
	CC = R3 < 0;
	R3.H = 0x07FF; R3.L = 0x8000;
	R2 = -R3;
	IF CC R3 = R2;
	P2 = 0;
	IF CC JUMP .Lback_g3;
	P2 = P5;
	JUMP .Lback_g3;
.Lunity:
	LSETUP (.Lb_u, .Le_u) LC0 = P2;
.Lb_u:
	MNOP || R0 = [P3 + 4] || R2 = [I3++];
	R0 = MIN (R0, R2) || R3 = [P4 + 12] || R2 = [I3++];
	R0 = MAX (R0, R2) || R2 = [I3++] || NOP;
	R0 *= R2;
	R0 = R0 >>> 3 || R2 = [I3++] || NOP;
	R3 = R3 >>> 10 || R4 = [I3++] || NOP;
	R3 *= R2;
	R3 = ASHIFT R3 BY R4.L || R2 = [I3++] || NOP;
	R0 = R0 - R3 (NS) || R4 = [I3++] || NOP;
	R0 = MIN (R0, R2);
	R0 = MAX (R0, R4);
	R2 = R0 >>> 15;
	P2 = R2;
	P2 = P0 + (P2 << 1);
	R2 = R0 << 17 || R3 = W[P2++] (X) || NOP;
	R2 = R2 >> 17 || R4 = W[P2] (X) || NOP;
	R4 = R4 - R3 (NS);
	R4 = R4.L * R2.L (IS);
	R4 = R4 >>> 7;
	R3 = R3 << 8;
	R0 = R3 + R4 (NS);
	R0 = R0 << 4;
	R2 = R0 - R1 (NS) || R3 = [I2++] || NOP;
	R2 = R2 >>> 8;
	R2 *= R6;
	R2 = ASHIFT R2 BY R7.L || R1 = [I1++] || NOP;
	R3 = R3 + R2 (NS);
	R4 = R3 + R5 (NS);
	R4 = R4 >>> 16;
	P2 = R4;
	CC = P2 <= P5 (IU);
	IF !CC JUMP .Lclamp_u0;
.Lback_u0:
	P2 = P1 + (P2 << 1);
	R4 = W[P2] (X);
	R4 = R4 << 12 || [P4 + 0] = R3 || NOP;
	R0 = R4 + R3 (NS);
	R2 = R0 - R1 (NS) || R3 = [I2++] || NOP;
	R2 = R2 >>> 8 || [P4 + 16] = R0 || NOP;
	R2 *= R6;
	R2 = ASHIFT R2 BY R7.L || R1 = [I1++] || NOP;
	R3 = R3 + R2 (NS);
	R4 = R3 + R5 (NS);
	R4 = R4 >>> 16;
	P2 = R4;
	CC = P2 <= P5 (IU);
	IF !CC JUMP .Lclamp_u1;
.Lback_u1:
	P2 = P1 + (P2 << 1);
	R4 = W[P2] (X);
	R4 = R4 << 12 || [P4 + 4] = R3 || NOP;
	R0 = R4 + R3 (NS);
	R2 = R0 - R1 (NS) || R3 = [I2++] || NOP;
	R2 = R2 >>> 8 || [P4 + 20] = R0 || NOP;
	R2 *= R6;
	R2 = ASHIFT R2 BY R7.L || R1 = [I1++] || NOP;
	R3 = R3 + R2 (NS);
	R4 = R3 + R5 (NS);
	R4 = R4 >>> 16;
	P2 = R4;
	CC = P2 <= P5 (IU);
	IF !CC JUMP .Lclamp_u2;
.Lback_u2:
	P2 = P1 + (P2 << 1);
	R4 = W[P2] (X);
	R4 = R4 << 12 || [P4 + 8] = R3 || NOP;
	R0 = R4 + R3 (NS);
	R2 = R0 - R1 (NS) || R3 = [I2++] || NOP;
	R2 = R2 >>> 8 || [P4 + 24] = R0 || NOP;
	R2 *= R6;
	R2 = ASHIFT R2 BY R7.L || R4 = [P4 + 32] || R1 = [I1++];
	R3 = R3 + R2 (NS);
	A0 = R4;
	R4 = R3 + R5 (NS);
	R4 = R4 >>> 16;
	P2 = R4;
	CC = P2 <= P5 (IU);
	IF !CC JUMP .Lclamp_u3;
.Lback_u3:
	P2 = P1 + (P2 << 1);
	R4 = W[P2] (X);
	R4 = R4 << 12 || [P4 + 12] = R3 || NOP;
	R0 = R4 + R3 (NS);
	R3 = R3 << 3 || [P4 + 28] = R0 || R2 = [I3++];
	R4 = A0;
	R0 = R3 - R4 (NS);
	R3 = R0 >>> 11;
	R3 *= R2;
	R3 = R3 >>> 11 || R2 = [I3++] || NOP;
	R4 = R4 + R3 (NS) || R3 = [I3++] || NOP;
	R0 = MIN (R0, R2) || [P4 + 32] = R4 || NOP;
	R0 = MAX (R0, R3);
	R0 = R0 << 2;
	[P3++] = R0;
.Le_u:
	[P3++] = R0;
	JUMP.L .Ldone;
.Lclamp_u0:
	CC = R3 < 0;
	R3.H = 0x07FF; R3.L = 0x8000;
	R2 = -R3;
	IF CC R3 = R2;
	P2 = 0;
	IF CC JUMP .Lback_u0;
	P2 = P5;
	JUMP .Lback_u0;
.Lclamp_u1:
	CC = R3 < 0;
	R3.H = 0x07FF; R3.L = 0x8000;
	R2 = -R3;
	IF CC R3 = R2;
	P2 = 0;
	IF CC JUMP .Lback_u1;
	P2 = P5;
	JUMP .Lback_u1;
.Lclamp_u2:
	CC = R3 < 0;
	R3.H = 0x07FF; R3.L = 0x8000;
	R2 = -R3;
	IF CC R3 = R2;
	P2 = 0;
	IF CC JUMP .Lback_u2;
	P2 = P5;
	JUMP .Lback_u2;
.Lclamp_u3:
	CC = R3 < 0;
	R3.H = 0x07FF; R3.L = 0x8000;
	R2 = -R3;
	IF CC R3 = R2;
	P2 = 0;
	IF CC JUMP .Lback_u3;
	P2 = P5;
	JUMP .Lback_u3;
.Ldone:
.Lsave:
	L1 = 0; L2 = 0; L3 = 0;
	P5 = [P4 + 36];
	P0 = [P5 + 0];
	R0 = [P4 + 0]; [P0 + 0] = R0; R0 = [P4 + 4]; [P0 + 4] = R0; R0 = [P4 + 8]; [P0 + 8] = R0; R0 = [P4 + 12]; [P0 + 12] = R0;
	R0 = [P4 + 16]; [P0 + 16] = R0; R0 = [P4 + 20]; [P0 + 20] = R0; R0 = [P4 + 24]; [P0 + 24] = R0; R0 = [P4 + 28]; [P0 + 28] = R0;
	P0 = [P5 + 4]; R0 = [P4 + 32]; [P0] = R0;
	(R7:4, P5:3) = [SP++];
	RTS;
	.size _il_filt_m, .-_il_filt_m

	.align 4
	.global _il_line_m
	.type _il_line_m, STT_FUNC
_il_line_m:
	[--SP] = (R7:4, P5:3);
	P5 = R0;
	P4 = [P5 + 0];
	P3 = [P5 + 4];
	P0 = [P5 + 44];
	P1 = [P5 + 48];
	R0.H = 11095; R0.L = 22873; [P5 + 68] = R0;
	R0.H = 12429; R0.L = 24823; [P5 + 72] = R0;
	R0.H = 14287; R0.L = 21737; [P5 + 76] = R0;
	R0.H = 3689; R0.L = 5400; [P5 + 80] = R0;
	R0.H = 4132; R0.L = 6050; [P5 + 84] = R0;
	R0.H = 4750; R0.L = 6954; [P5 + 88] = R0;
	R0 = P5; R0 += 34; R0 += 34; I0 = R0; B0 = R0; L0 = 24;
	R0 = [P5 + 8]; CC = R0 <= 0;
	IF !CC JUMP .Lline_go;
	JUMP.L .Lline_end;
.Lline_go:
	P2 = R0;
	R7 = [P4 + 24];
	R0 = [P5 + 200];
	R1 = 0; CC = R0 == R1; IF !CC JUMP .Lsn0;
	JUMP.L .Lline_00;
.Lsn0:
	R1 = 1; CC = R0 == R1; IF !CC JUMP .Lsn1;
	JUMP.L .Lline_01;
.Lsn1:
	R1 = 2; CC = R0 == R1; IF !CC JUMP .Lsn2;
	JUMP.L .Lline_02;
.Lsn2:
	R1 = 3; CC = R0 == R1; IF !CC JUMP .Lsn3;
	JUMP.L .Lline_10;
.Lsn3:
	R1 = 4; CC = R0 == R1; IF !CC JUMP .Lsn4;
	JUMP.L .Lline_11;
.Lsn4:
	R1 = 5; CC = R0 == R1; IF !CC JUMP .Lsn5;
	JUMP.L .Lline_12;
.Lsn5:
	R1 = 6; CC = R0 == R1; IF !CC JUMP .Lsn6;
	JUMP.L .Lline_20;
.Lsn6:
	R1 = 7; CC = R0 == R1; IF !CC JUMP .Lsn7;
	JUMP.L .Lline_21;
.Lsn7:
	R1 = 8; CC = R0 == R1; IF !CC JUMP .Lsn8;
	JUMP.L .Lline_22;
.Lsn8:
	JUMP.L .Lline_00;
.Lline_00:
	LSETUP (.Llb_00, .Lle_00) LC0 = P2;
.Llb_00:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lz0_00;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loff0_00;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 20] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lend0_00;
.Lst0_00:
	R6 <<= 7;
	[P4 + 8] = R4;
	[P4 + 0] = R2;
.Ld0_00:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lz1_00;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loff1_00;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 24] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R3, 7);
	R3 = R3.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lend1_00;
.Lst1_00:
	R3 <<= 7;
	[P4 + 12] = R4;
	[P4 + 4] = R2;
.Ld1_00:
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Lle_00:
	[P4 + 40] = R0;
	JUMP.L .Lline_out;
.Lend0_00:
	R0 = 0;
	[P4 + 16] = R0;
	JUMP .Lst0_00;
.Lz0_00:
	R6 = 0;
	JUMP .Ld0_00;
.Loff0_00:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ld0_00;
	[P4 + 16] = R6;
	JUMP .Ld0_00;
.Lend1_00:
	R0 = 0;
	[P4 + 20] = R0;
	JUMP .Lst1_00;
.Lz1_00:
	R3 = 0;
	JUMP .Ld1_00;
.Loff1_00:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ld1_00;
	[P4 + 20] = R3;
	JUMP .Ld1_00;
.Lline_01:
	LSETUP (.Llb_01, .Lle_01) LC0 = P2;
.Llb_01:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lz0_01;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loff0_01;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 20] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lend0_01;
.Lst0_01:
	R6 <<= 7;
	[P4 + 8] = R4;
	[P4 + 0] = R2;
.Ld0_01:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lz1_01;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loff1_01;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 24] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R3, 7);
	R3 = R3.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap1_01;
.Lst1_01:
	R3 <<= 7;
	[P4 + 12] = R4;
	[P4 + 4] = R2;
.Ld1_01:
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Lle_01:
	[P4 + 40] = R0;
	JUMP.L .Lline_out;
.Lend0_01:
	R0 = 0;
	[P4 + 16] = R0;
	JUMP .Lst0_01;
.Lz0_01:
	R6 = 0;
	JUMP .Ld0_01;
.Loff0_01:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ld0_01;
	[P4 + 16] = R6;
	JUMP .Ld0_01;
.Lwrap1_01:
	R0 = [P5 + 64];
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap1_01;
	JUMP .Lst1_01;
.Lz1_01:
	R3 = 0;
	JUMP .Ld1_01;
.Loff1_01:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ld1_01;
	[P4 + 20] = R3;
	JUMP .Ld1_01;
.Lline_02:
	LSETUP (.Llb_02, .Lle_02) LC0 = P2;
.Llb_02:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lz0_02;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loff0_02;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 20] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lend0_02;
.Lst0_02:
	R6 <<= 7;
	[P4 + 8] = R4;
	[P4 + 0] = R2;
.Ld0_02:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lz1_02;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loff1_02;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R0 = [P5 + 172];
	R1 = R2 - R0;
	R0 = [P5 + 180];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxf1_02;
.Lxfb1_02:
	R4 = R4 + R5 (NS) || R5 = [P5 + 24] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R3, 7);
	R3 = R3.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap1_02;
.Lst1_02:
	R3 <<= 7;
	[P4 + 12] = R4;
	[P4 + 4] = R2;
.Ld1_02:
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Lle_02:
	[P4 + 40] = R0;
	JUMP.L .Lline_out;
.Lend0_02:
	R0 = 0;
	[P4 + 16] = R0;
	JUMP .Lst0_02;
.Lz0_02:
	R6 = 0;
	JUMP .Ld0_02;
.Loff0_02:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ld0_02;
	[P4 + 16] = R6;
	JUMP .Ld0_02;
.Lxf1_02:
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 - R0;
	P2 = R0;
	P2 = P1 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R3;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R3 = R3 + R0;
	JUMP .Lxfb1_02;
.Lwrap1_02:
	R0 = [P5 + 64];
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap1_02;
	JUMP .Lst1_02;
.Lz1_02:
	R3 = 0;
	JUMP .Ld1_02;
.Loff1_02:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ld1_02;
	[P4 + 20] = R3;
	JUMP .Ld1_02;
.Lline_10:
	LSETUP (.Llb_10, .Lle_10) LC0 = P2;
.Llb_10:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lz0_10;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loff0_10;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 20] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap0_10;
.Lst0_10:
	R6 <<= 7;
	[P4 + 8] = R4;
	[P4 + 0] = R2;
.Ld0_10:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lz1_10;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loff1_10;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 24] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R3, 7);
	R3 = R3.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lend1_10;
.Lst1_10:
	R3 <<= 7;
	[P4 + 12] = R4;
	[P4 + 4] = R2;
.Ld1_10:
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Lle_10:
	[P4 + 40] = R0;
	JUMP.L .Lline_out;
.Lwrap0_10:
	R0 = [P5 + 60];
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap0_10;
	JUMP .Lst0_10;
.Lz0_10:
	R6 = 0;
	JUMP .Ld0_10;
.Loff0_10:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ld0_10;
	[P4 + 16] = R6;
	JUMP .Ld0_10;
.Lend1_10:
	R0 = 0;
	[P4 + 20] = R0;
	JUMP .Lst1_10;
.Lz1_10:
	R3 = 0;
	JUMP .Ld1_10;
.Loff1_10:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ld1_10;
	[P4 + 20] = R3;
	JUMP .Ld1_10;
.Lline_11:
	LSETUP (.Llb_11, .Lle_11) LC0 = P2;
.Llb_11:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lz0_11;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loff0_11;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 20] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap0_11;
.Lst0_11:
	R6 <<= 7;
	[P4 + 8] = R4;
	[P4 + 0] = R2;
.Ld0_11:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lz1_11;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loff1_11;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 24] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R3, 7);
	R3 = R3.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap1_11;
.Lst1_11:
	R3 <<= 7;
	[P4 + 12] = R4;
	[P4 + 4] = R2;
.Ld1_11:
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Lle_11:
	[P4 + 40] = R0;
	JUMP.L .Lline_out;
.Lwrap0_11:
	R0 = [P5 + 60];
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap0_11;
	JUMP .Lst0_11;
.Lz0_11:
	R6 = 0;
	JUMP .Ld0_11;
.Loff0_11:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ld0_11;
	[P4 + 16] = R6;
	JUMP .Ld0_11;
.Lwrap1_11:
	R0 = [P5 + 64];
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap1_11;
	JUMP .Lst1_11;
.Lz1_11:
	R3 = 0;
	JUMP .Ld1_11;
.Loff1_11:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ld1_11;
	[P4 + 20] = R3;
	JUMP .Ld1_11;
.Lline_12:
	LSETUP (.Llb_12, .Lle_12) LC0 = P2;
.Llb_12:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lz0_12;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loff0_12;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 20] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap0_12;
.Lst0_12:
	R6 <<= 7;
	[P4 + 8] = R4;
	[P4 + 0] = R2;
.Ld0_12:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lz1_12;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loff1_12;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R0 = [P5 + 172];
	R1 = R2 - R0;
	R0 = [P5 + 180];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxf1_12;
.Lxfb1_12:
	R4 = R4 + R5 (NS) || R5 = [P5 + 24] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R3, 7);
	R3 = R3.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap1_12;
.Lst1_12:
	R3 <<= 7;
	[P4 + 12] = R4;
	[P4 + 4] = R2;
.Ld1_12:
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Lle_12:
	[P4 + 40] = R0;
	JUMP.L .Lline_out;
.Lwrap0_12:
	R0 = [P5 + 60];
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap0_12;
	JUMP .Lst0_12;
.Lz0_12:
	R6 = 0;
	JUMP .Ld0_12;
.Loff0_12:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ld0_12;
	[P4 + 16] = R6;
	JUMP .Ld0_12;
.Lxf1_12:
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 - R0;
	P2 = R0;
	P2 = P1 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R3;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R3 = R3 + R0;
	JUMP .Lxfb1_12;
.Lwrap1_12:
	R0 = [P5 + 64];
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap1_12;
	JUMP .Lst1_12;
.Lz1_12:
	R3 = 0;
	JUMP .Ld1_12;
.Loff1_12:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ld1_12;
	[P4 + 20] = R3;
	JUMP .Ld1_12;
.Lline_20:
	LSETUP (.Llb_20, .Lle_20) LC0 = P2;
.Llb_20:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lz0_20;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loff0_20;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R0 = [P5 + 168];
	R1 = R2 - R0;
	R0 = [P5 + 176];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxf0_20;
.Lxfb0_20:
	R4 = R4 + R5 (NS) || R5 = [P5 + 20] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap0_20;
.Lst0_20:
	R6 <<= 7;
	[P4 + 8] = R4;
	[P4 + 0] = R2;
.Ld0_20:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lz1_20;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loff1_20;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 24] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R3, 7);
	R3 = R3.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lend1_20;
.Lst1_20:
	R3 <<= 7;
	[P4 + 12] = R4;
	[P4 + 4] = R2;
.Ld1_20:
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Lle_20:
	[P4 + 40] = R0;
	JUMP.L .Lline_out;
.Lxf0_20:
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 - R0;
	P2 = R0;
	P2 = P0 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R6;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R6 = R6 + R0;
	JUMP .Lxfb0_20;
.Lwrap0_20:
	R0 = [P5 + 60];
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap0_20;
	JUMP .Lst0_20;
.Lz0_20:
	R6 = 0;
	JUMP .Ld0_20;
.Loff0_20:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ld0_20;
	[P4 + 16] = R6;
	JUMP .Ld0_20;
.Lend1_20:
	R0 = 0;
	[P4 + 20] = R0;
	JUMP .Lst1_20;
.Lz1_20:
	R3 = 0;
	JUMP .Ld1_20;
.Loff1_20:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ld1_20;
	[P4 + 20] = R3;
	JUMP .Ld1_20;
.Lline_21:
	LSETUP (.Llb_21, .Lle_21) LC0 = P2;
.Llb_21:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lz0_21;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loff0_21;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R0 = [P5 + 168];
	R1 = R2 - R0;
	R0 = [P5 + 176];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxf0_21;
.Lxfb0_21:
	R4 = R4 + R5 (NS) || R5 = [P5 + 20] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap0_21;
.Lst0_21:
	R6 <<= 7;
	[P4 + 8] = R4;
	[P4 + 0] = R2;
.Ld0_21:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lz1_21;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loff1_21;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 24] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R3, 7);
	R3 = R3.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap1_21;
.Lst1_21:
	R3 <<= 7;
	[P4 + 12] = R4;
	[P4 + 4] = R2;
.Ld1_21:
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Lle_21:
	[P4 + 40] = R0;
	JUMP.L .Lline_out;
.Lxf0_21:
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 - R0;
	P2 = R0;
	P2 = P0 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R6;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R6 = R6 + R0;
	JUMP .Lxfb0_21;
.Lwrap0_21:
	R0 = [P5 + 60];
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap0_21;
	JUMP .Lst0_21;
.Lz0_21:
	R6 = 0;
	JUMP .Ld0_21;
.Loff0_21:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ld0_21;
	[P4 + 16] = R6;
	JUMP .Ld0_21;
.Lwrap1_21:
	R0 = [P5 + 64];
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap1_21;
	JUMP .Lst1_21;
.Lz1_21:
	R3 = 0;
	JUMP .Ld1_21;
.Loff1_21:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ld1_21;
	[P4 + 20] = R3;
	JUMP .Ld1_21;
.Lline_22:
	LSETUP (.Llb_22, .Lle_22) LC0 = P2;
.Llb_22:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lz0_22;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loff0_22;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R0 = [P5 + 168];
	R1 = R2 - R0;
	R0 = [P5 + 176];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxf0_22;
.Lxfb0_22:
	R4 = R4 + R5 (NS) || R5 = [P5 + 20] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap0_22;
.Lst0_22:
	R6 <<= 7;
	[P4 + 8] = R4;
	[P4 + 0] = R2;
.Ld0_22:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lz1_22;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loff1_22;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R0 = [P5 + 172];
	R1 = R2 - R0;
	R0 = [P5 + 180];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxf1_22;
.Lxfb1_22:
	R4 = R4 + R5 (NS) || R5 = [P5 + 24] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R3, 7);
	R3 = R3.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap1_22;
.Lst1_22:
	R3 <<= 7;
	[P4 + 12] = R4;
	[P4 + 4] = R2;
.Ld1_22:
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Lle_22:
	[P4 + 40] = R0;
	JUMP.L .Lline_out;
.Lxf0_22:
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 - R0;
	P2 = R0;
	P2 = P0 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R6;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R6 = R6 + R0;
	JUMP .Lxfb0_22;
.Lwrap0_22:
	R0 = [P5 + 60];
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap0_22;
	JUMP .Lst0_22;
.Lz0_22:
	R6 = 0;
	JUMP .Ld0_22;
.Loff0_22:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ld0_22;
	[P4 + 16] = R6;
	JUMP .Ld0_22;
.Lxf1_22:
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 - R0;
	P2 = R0;
	P2 = P1 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R3;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R3 = R3 + R0;
	JUMP .Lxfb1_22;
.Lwrap1_22:
	R0 = [P5 + 64];
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwrap1_22;
	JUMP .Lst1_22;
.Lz1_22:
	R3 = 0;
	JUMP .Ld1_22;
.Loff1_22:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ld1_22;
	[P4 + 20] = R3;
	JUMP .Ld1_22;
.Lline_out:
	[P4 + 24] = R7;
.Lline_end:
	L0 = 0;
	(R7:4, P5:3) = [SP++];
	RTS;
	.size _il_line_m, .-_il_line_m

	.align 4
	.global _il_line_x
	.type _il_line_x, STT_FUNC
_il_line_x:
	[--SP] = (R7:4, P5:3);
	P5 = R0;
	P4 = [P5 + 0];
	P3 = [P5 + 4];
	P0 = [P5 + 44];
	P1 = [P5 + 48];
	R0.H = 11095; R0.L = 22873; [P5 + 68] = R0;
	R0.H = 12429; R0.L = 24823; [P5 + 72] = R0;
	R0.H = 14287; R0.L = 21737; [P5 + 76] = R0;
	R0.H = 3689; R0.L = 5400; [P5 + 80] = R0;
	R0.H = 4132; R0.L = 6050; [P5 + 84] = R0;
	R0.H = 4750; R0.L = 6954; [P5 + 88] = R0;
	R0 = P5; R0 += 34; R0 += 34; I0 = R0; B0 = R0; L0 = 24;
	R0 = [P5 + 8]; CC = R0 <= 0;
	IF !CC JUMP .Llinex_go;
	JUMP.L .Llinex_end;
.Llinex_go:
	P2 = R0;
	R7 = [P4 + 24];
	R0 = [P5 + 260]; R1 = [P5 + 264]; R0 = R0 | R1; CC = R0 == 0;
	IF !CC JUMP .Llinexp;
	LSETUP (.Llbx, .Llex) LC0 = P2;
.Llbx:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzx0;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx0;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R0 = [P5 + 168];
	R1 = R2 - R0;
	R0 = [P5 + 176];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx0;
.Lxfbx0:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 8] = R4;
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	R1 = [P5 + 92];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx0;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx0;
	R1 = [P5 + 132];
	CC = R1 == 0;
	IF CC JUMP .Lppx0;
	R2 = [P5 + 140];
	JUMP .Lstx0;
.Lppx0:
.Lppgx0:
	R1 = [P4 + 144];
	R4 = [P5 + 116];
	R5 = [P5 + 124];
	CC = R1 < 0;
	IF CC JUMP .Lppnx0;
	R2 = R2 + R0;
.Lppcpx0:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx0;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx0;
.Lppnx0:
	R2 = R2 - R0;
.Lppcnx0:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx0;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx0;
.Lppdpx0:
	R1 = 1;
	[P4 + 144] = R1;
	JUMP .Lstx0;
.Lppdnx0:
	R1 = -1;
	[P4 + 144] = R1;
	JUMP .Lstx0;
.Lbwdx0:
	R2 = R2 - R0;
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx0;
	R5 = [P5 + 100];
	R1 = [P5 + 60];
.Lbwx0:
	CC = R2 < R5;
	IF !CC JUMP .Lstx0;
	R2 = R2 + R1;
	JUMP .Lbwx0;
.Lbnlx0:
	R5 = [P5 + 108];
	CC = R2 < R5;
	IF !CC JUMP .Lstx0;
	R1 = 0;
	[P4 + 16] = R1;
	R2 = R5;
	JUMP .Lstx0;
.Lfwdx0:
	R2 = R2 + R0;
	R5 = [P5 + 20];
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx0;
	R1 = [P5 + 60];
.Lfwx0:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0;
	R2 = R2 - R1;
	JUMP .Lfwx0;
.Lfnlx0:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0;
	R1 = 0;
	[P4 + 16] = R1;
	JUMP .Lstx0;
.Lxfx0:
	R0 = [P5 + 192];
	CC = R0 == 0;
	IF CC JUMP .Lxffx0;
	R0 = [P5 + 176];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 + R0;
	JUMP .Lxfjx0;
.Lxffx0:
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 - R0;
.Lxfjx0:
	P2 = R0;
	P2 = P0 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R6;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R6 = R6 + R0;
	JUMP .Lxfbx0;
.Lzx0:
	R6 = 0;
	JUMP .Ldx0;
.Loffx0:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx0;
	[P4 + 16] = R6;
	JUMP .Ldx0;
.Lstx0:
	[P4 + 0] = R2;
.Ldx0:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzx1;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx1;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R0 = [P5 + 172];
	R1 = R2 - R0;
	R0 = [P5 + 180];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx1;
.Lxfbx1:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 12] = R4;
	BITTGL (R3, 7);
	R3 = R3.B (X);
	R3 <<= 7;
	R1 = [P5 + 96];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx1;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx1;
	R1 = [P5 + 136];
	CC = R1 == 0;
	IF CC JUMP .Lppx1;
	R2 = [P5 + 144];
	JUMP .Lstx1;
.Lppx1:
.Lppgx1:
	R1 = [P4 + 148];
	R4 = [P5 + 120];
	R5 = [P5 + 128];
	CC = R1 < 0;
	IF CC JUMP .Lppnx1;
	R2 = R2 + R0;
.Lppcpx1:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx1;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx1;
.Lppnx1:
	R2 = R2 - R0;
.Lppcnx1:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx1;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx1;
.Lppdpx1:
	R1 = 1;
	[P4 + 148] = R1;
	JUMP .Lstx1;
.Lppdnx1:
	R1 = -1;
	[P4 + 148] = R1;
	JUMP .Lstx1;
.Lbwdx1:
	R2 = R2 - R0;
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx1;
	R5 = [P5 + 104];
	R1 = [P5 + 64];
.Lbwx1:
	CC = R2 < R5;
	IF !CC JUMP .Lstx1;
	R2 = R2 + R1;
	JUMP .Lbwx1;
.Lbnlx1:
	R5 = [P5 + 112];
	CC = R2 < R5;
	IF !CC JUMP .Lstx1;
	R1 = 0;
	[P4 + 20] = R1;
	R2 = R5;
	JUMP .Lstx1;
.Lfwdx1:
	R2 = R2 + R0;
	R5 = [P5 + 24];
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx1;
	R1 = [P5 + 64];
.Lfwx1:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1;
	R2 = R2 - R1;
	JUMP .Lfwx1;
.Lfnlx1:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1;
	R1 = 0;
	[P4 + 20] = R1;
	JUMP .Lstx1;
.Lxfx1:
	R0 = [P5 + 196];
	CC = R0 == 0;
	IF CC JUMP .Lxffx1;
	R0 = [P5 + 180];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 + R0;
	JUMP .Lxfjx1;
.Lxffx1:
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 - R0;
.Lxfjx1:
	P2 = R0;
	P2 = P1 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R3;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R3 = R3 + R0;
	JUMP .Lxfbx1;
.Lzx1:
	R3 = 0;
	JUMP .Ldx1;
.Loffx1:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx1;
	[P4 + 20] = R3;
	JUMP .Ldx1;
.Lstx1:
	[P4 + 4] = R2;
.Ldx1:
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Llex:
	[P4 + 40] = R0;
	JUMP .Llinex_out;
.Llinexp:
	LSETUP (.Llbxp, .Llexp) LC0 = P2;
.Llbxp:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzx0p;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx0p;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R0 = [P5 + 168];
	R1 = R2 - R0;
	R0 = [P5 + 176];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx0p;
.Lxfbx0p:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 8] = R4;
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	R1 = [P5 + 92];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx0p;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx0p;
	R1 = [P5 + 132];
	CC = R1 == 0;
	IF CC JUMP .Lppx0p;
	R2 = [P5 + 140];
	JUMP .Lstx0p;
.Lppx0p:
	R1 = [P5 + 116];
	R1 = R2 - R1;
	R4 = [P5 + 268];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lplx0p;
	R1 = [P5 + 124];
	R1 = R1 - R2;
	R4 = [P5 + 276];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphx0p;
.Lppgx0p:
	R1 = [P4 + 144];
	R4 = [P5 + 116];
	R5 = [P5 + 124];
	CC = R1 < 0;
	IF CC JUMP .Lppnx0p;
	R2 = R2 + R0;
.Lppcpx0p:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx0p;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx0p;
.Lppnx0p:
	R2 = R2 - R0;
.Lppcnx0p:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx0p;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx0p;
.Lppdpx0p:
	R1 = 1;
	[P4 + 144] = R1;
	JUMP .Lstx0p;
.Lppdnx0p:
	R1 = -1;
	[P4 + 144] = R1;
	JUMP .Lstx0p;
.Lbwdx0p:
	R2 = R2 - R0;
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx0p;
	R5 = [P5 + 100];
	R1 = [P5 + 60];
.Lbwx0p:
	CC = R2 < R5;
	IF !CC JUMP .Lstx0p;
	R2 = R2 + R1;
	JUMP .Lbwx0p;
.Lbnlx0p:
	R5 = [P5 + 108];
	CC = R2 < R5;
	IF !CC JUMP .Lstx0p;
	R1 = 0;
	[P4 + 16] = R1;
	R2 = R5;
	JUMP .Lstx0p;
.Lfwdx0p:
	R2 = R2 + R0;
	R5 = [P5 + 20];
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx0p;
	R1 = [P5 + 60];
.Lfwx0p:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0p;
	R2 = R2 - R1;
	JUMP .Lfwx0p;
.Lfnlx0p:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0p;
	R1 = 0;
	[P4 + 16] = R1;
	JUMP .Lstx0p;
.Lxfx0p:
	R0 = [P5 + 192];
	CC = R0 == 0;
	IF CC JUMP .Lxffx0p;
	R0 = [P5 + 176];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 + R0;
	JUMP .Lxfjx0p;
.Lxffx0p:
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 - R0;
.Lxfjx0p:
	P2 = R0;
	P2 = P0 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R6;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R6 = R6 + R0;
	JUMP .Lxfbx0p;
.Lplx0p:
	R4 = R4 - R1;
	R5 = [P5 + 284];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 116];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgx0p;
.Lphx0p:
	R4 = R4 - R1;
	R5 = [P5 + 292];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 124];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgx0p;
.Lzx0p:
	R6 = 0;
	JUMP .Ldx0p;
.Loffx0p:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx0p;
	[P4 + 16] = R6;
	JUMP .Ldx0p;
.Lstx0p:
	[P4 + 0] = R2;
.Ldx0p:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzx1p;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx1p;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R0 = [P5 + 172];
	R1 = R2 - R0;
	R0 = [P5 + 180];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx1p;
.Lxfbx1p:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 12] = R4;
	BITTGL (R3, 7);
	R3 = R3.B (X);
	R3 <<= 7;
	R1 = [P5 + 96];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx1p;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx1p;
	R1 = [P5 + 136];
	CC = R1 == 0;
	IF CC JUMP .Lppx1p;
	R2 = [P5 + 144];
	JUMP .Lstx1p;
.Lppx1p:
	R1 = [P5 + 120];
	R1 = R2 - R1;
	R4 = [P5 + 272];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lplx1p;
	R1 = [P5 + 128];
	R1 = R1 - R2;
	R4 = [P5 + 280];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphx1p;
.Lppgx1p:
	R1 = [P4 + 148];
	R4 = [P5 + 120];
	R5 = [P5 + 128];
	CC = R1 < 0;
	IF CC JUMP .Lppnx1p;
	R2 = R2 + R0;
.Lppcpx1p:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx1p;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx1p;
.Lppnx1p:
	R2 = R2 - R0;
.Lppcnx1p:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx1p;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx1p;
.Lppdpx1p:
	R1 = 1;
	[P4 + 148] = R1;
	JUMP .Lstx1p;
.Lppdnx1p:
	R1 = -1;
	[P4 + 148] = R1;
	JUMP .Lstx1p;
.Lbwdx1p:
	R2 = R2 - R0;
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx1p;
	R5 = [P5 + 104];
	R1 = [P5 + 64];
.Lbwx1p:
	CC = R2 < R5;
	IF !CC JUMP .Lstx1p;
	R2 = R2 + R1;
	JUMP .Lbwx1p;
.Lbnlx1p:
	R5 = [P5 + 112];
	CC = R2 < R5;
	IF !CC JUMP .Lstx1p;
	R1 = 0;
	[P4 + 20] = R1;
	R2 = R5;
	JUMP .Lstx1p;
.Lfwdx1p:
	R2 = R2 + R0;
	R5 = [P5 + 24];
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx1p;
	R1 = [P5 + 64];
.Lfwx1p:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1p;
	R2 = R2 - R1;
	JUMP .Lfwx1p;
.Lfnlx1p:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1p;
	R1 = 0;
	[P4 + 20] = R1;
	JUMP .Lstx1p;
.Lxfx1p:
	R0 = [P5 + 196];
	CC = R0 == 0;
	IF CC JUMP .Lxffx1p;
	R0 = [P5 + 180];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 + R0;
	JUMP .Lxfjx1p;
.Lxffx1p:
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 - R0;
.Lxfjx1p:
	P2 = R0;
	P2 = P1 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R3;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R3 = R3 + R0;
	JUMP .Lxfbx1p;
.Lplx1p:
	R4 = R4 - R1;
	R5 = [P5 + 288];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 120];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgx1p;
.Lphx1p:
	R4 = R4 - R1;
	R5 = [P5 + 296];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 128];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgx1p;
.Lzx1p:
	R3 = 0;
	JUMP .Ldx1p;
.Loffx1p:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx1p;
	[P4 + 20] = R3;
	JUMP .Ldx1p;
.Lstx1p:
	[P4 + 4] = R2;
.Ldx1p:
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Llexp:
	[P4 + 40] = R0;
.Llinex_out:
	[P4 + 24] = R7;
.Llinex_end:
	L0 = 0;
	(R7:4, P5:3) = [SP++];
	RTS;
	.size _il_line_x, .-_il_line_x

	.align 4
	.global _il_line_b
	.type _il_line_b, STT_FUNC
_il_line_b:
	[--SP] = (R7:4, P5:3);
	P5 = R0;
	P4 = [P5 + 0];
	P3 = [P5 + 4];
	P0 = [P5 + 44];
	P1 = [P5 + 48];
	R0 = [P5 + 8]; CC = R0 <= 0;
	IF !CC JUMP .Llineb_go;
	JUMP.L .Llineb_end;
.Llineb_go:
	P2 = R0;
	R7 = [P4 + 24];
	LSETUP (.Llbb, .Lleb) LC0 = P2;
.Llbb:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzy0;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffy0;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R0 = [P5 + 168];
	R1 = R2 - R0;
	R0 = [P5 + 176];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfy0;
.Lxfby0:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 8] = R4;
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	R1 = [P5 + 92];
	CC = R1 == 0;
	IF CC JUMP .Lfwdy0;
	CC = R1 == 1;
	IF CC JUMP .Lbwdy0;
	R1 = [P5 + 132];
	CC = R1 == 0;
	IF CC JUMP .Lppy0;
	R2 = [P5 + 140];
	JUMP .Lsty0;
.Lppy0:
	R1 = [P5 + 260];
	CC = R1 == 0;
	IF !CC JUMP .Lpzy0;
.Lppgy0:
	R1 = [P4 + 144];
	R4 = [P5 + 116];
	R5 = [P5 + 124];
	CC = R1 < 0;
	IF CC JUMP .Lppny0;
	R2 = R2 + R0;
.Lppcpy0:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpy0;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcny0;
.Lppny0:
	R2 = R2 - R0;
.Lppcny0:
	CC = R2 < R4;
	IF !CC JUMP .Lppdny0;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpy0;
.Lppdpy0:
	R1 = 1;
	[P4 + 144] = R1;
	JUMP .Lsty0;
.Lppdny0:
	R1 = -1;
	[P4 + 144] = R1;
	JUMP .Lsty0;
.Lbwdy0:
	R2 = R2 - R0;
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lbnly0;
	R5 = [P5 + 100];
	R1 = [P5 + 60];
.Lbwy0:
	CC = R2 < R5;
	IF !CC JUMP .Lsty0;
	R2 = R2 + R1;
	JUMP .Lbwy0;
.Lbnly0:
	R5 = [P5 + 108];
	CC = R2 < R5;
	IF !CC JUMP .Lsty0;
	R1 = 0;
	[P4 + 16] = R1;
	R2 = R5;
	JUMP .Lsty0;
.Lfwdy0:
	R2 = R2 + R0;
	R5 = [P5 + 20];
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lfnly0;
	R1 = [P5 + 60];
.Lfwy0:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lsty0;
	R2 = R2 - R1;
	JUMP .Lfwy0;
.Lfnly0:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lsty0;
	R1 = 0;
	[P4 + 16] = R1;
	JUMP .Lsty0;
.Lxfy0:
	R0 = [P5 + 192];
	CC = R0 == 0;
	IF CC JUMP .Lxffy0;
	R0 = [P5 + 176];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 + R0;
	JUMP .Lxfjy0;
.Lxffy0:
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 - R0;
.Lxfjy0:
	P2 = R0;
	P2 = P0 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R6;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R6 = R6 + R0;
	JUMP .Lxfby0;
.Lpzy0:
	R1 = [P5 + 116];
	R1 = R2 - R1;
	R4 = [P5 + 268];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lply0;
	R1 = [P5 + 124];
	R1 = R1 - R2;
	R4 = [P5 + 276];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphy0;
	JUMP .Lppgy0;
.Lply0:
	R4 = R4 - R1;
	R5 = [P5 + 284];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 116];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgy0;
.Lphy0:
	R4 = R4 - R1;
	R5 = [P5 + 292];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 124];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgy0;
.Lzy0:
	R6 = 0;
	JUMP .Ldy0;
.Loffy0:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldy0;
	[P4 + 16] = R6;
	JUMP .Ldy0;
.Lsty0:
	[P4 + 0] = R2;
.Ldy0:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzy1;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffy1;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R0 = [P5 + 172];
	R1 = R2 - R0;
	R0 = [P5 + 180];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfy1;
.Lxfby1:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 12] = R4;
	BITTGL (R3, 7);
	R3 = R3.B (X);
	R3 <<= 7;
	R1 = [P5 + 96];
	CC = R1 == 0;
	IF CC JUMP .Lfwdy1;
	CC = R1 == 1;
	IF CC JUMP .Lbwdy1;
	R1 = [P5 + 136];
	CC = R1 == 0;
	IF CC JUMP .Lppy1;
	R2 = [P5 + 144];
	JUMP .Lsty1;
.Lppy1:
	R1 = [P5 + 264];
	CC = R1 == 0;
	IF !CC JUMP .Lpzy1;
.Lppgy1:
	R1 = [P4 + 148];
	R4 = [P5 + 120];
	R5 = [P5 + 128];
	CC = R1 < 0;
	IF CC JUMP .Lppny1;
	R2 = R2 + R0;
.Lppcpy1:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpy1;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcny1;
.Lppny1:
	R2 = R2 - R0;
.Lppcny1:
	CC = R2 < R4;
	IF !CC JUMP .Lppdny1;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpy1;
.Lppdpy1:
	R1 = 1;
	[P4 + 148] = R1;
	JUMP .Lsty1;
.Lppdny1:
	R1 = -1;
	[P4 + 148] = R1;
	JUMP .Lsty1;
.Lbwdy1:
	R2 = R2 - R0;
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lbnly1;
	R5 = [P5 + 104];
	R1 = [P5 + 64];
.Lbwy1:
	CC = R2 < R5;
	IF !CC JUMP .Lsty1;
	R2 = R2 + R1;
	JUMP .Lbwy1;
.Lbnly1:
	R5 = [P5 + 112];
	CC = R2 < R5;
	IF !CC JUMP .Lsty1;
	R1 = 0;
	[P4 + 20] = R1;
	R2 = R5;
	JUMP .Lsty1;
.Lfwdy1:
	R2 = R2 + R0;
	R5 = [P5 + 24];
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lfnly1;
	R1 = [P5 + 64];
.Lfwy1:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lsty1;
	R2 = R2 - R1;
	JUMP .Lfwy1;
.Lfnly1:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lsty1;
	R1 = 0;
	[P4 + 20] = R1;
	JUMP .Lsty1;
.Lxfy1:
	R0 = [P5 + 196];
	CC = R0 == 0;
	IF CC JUMP .Lxffy1;
	R0 = [P5 + 180];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 + R0;
	JUMP .Lxfjy1;
.Lxffy1:
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 - R0;
.Lxfjy1:
	P2 = R0;
	P2 = P1 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R3;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R3 = R3 + R0;
	JUMP .Lxfby1;
.Lpzy1:
	R1 = [P5 + 120];
	R1 = R2 - R1;
	R4 = [P5 + 272];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lply1;
	R1 = [P5 + 128];
	R1 = R1 - R2;
	R4 = [P5 + 280];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphy1;
	JUMP .Lppgy1;
.Lply1:
	R4 = R4 - R1;
	R5 = [P5 + 288];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 120];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgy1;
.Lphy1:
	R4 = R4 - R1;
	R5 = [P5 + 296];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 128];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgy1;
.Lzy1:
	R3 = 0;
	JUMP .Ldy1;
.Loffy1:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldy1;
	[P4 + 20] = R3;
	JUMP .Ldy1;
.Lsty1:
	[P4 + 4] = R2;
.Ldy1:
	R0 = [P5 + 12];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb0;
	R6 = R6.L * R0.L (IS);
	R6 >>>= 15;
	JUMP .Llvdb0;
.Lboostb0:
	R0 = [P5 + 156];
	R6 = R6.L * R0.L (IS);
	R6 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R6;
	IF CC JUMP .Lspb0;
	R1 = -R0;
	CC = R6 < R1;
	IF CC JUMP .Lsnb0;
	JUMP .Llvdb0;
.Lspb0:
	R1 = R6 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = R0 + R1;
	JUMP .Llvdb0;
.Lsnb0:
	R1 = -R6;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = -R0;
	R6 = R6 - R1;
.Llvdb0:
	R0 = [P5 + 16];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb1;
	R3 = R3.L * R0.L (IS);
	R3 >>>= 15;
	JUMP .Llvdb1;
.Lboostb1:
	R0 = [P5 + 160];
	R3 = R3.L * R0.L (IS);
	R3 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R3;
	IF CC JUMP .Lspb1;
	R1 = -R0;
	CC = R3 < R1;
	IF CC JUMP .Lsnb1;
	JUMP .Llvdb1;
.Lspb1:
	R1 = R3 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = R0 + R1;
	JUMP .Llvdb1;
.Lsnb1:
	R1 = -R3;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = -R0;
	R3 = R3 - R1;
.Llvdb1:
	R0 = 22873 (X); R0 *= R7;
	R1 = 24823 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 21737 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 0] = R2; [P4 + 32] = R2;
	R0 = 11095 (X); R0 *= R7;
	R1 = 12429 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 14287 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 8] = R2; [P4 + 36] = R2;
	R0 = 5400 (X); R0 *= R7;
	R1 = 6050 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 6954 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 16] = R2; [P4 + 40] = R2;
	R0 = 3689 (X); R0 *= R7;
	R1 = 4132 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 4750 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R7 = R0 >>> 14;
	P3 += 24;
.Lleb:
	[P4 + 24] = R7;
.Llineb_end:
	(R7:4, P5:3) = [SP++];
	RTS;
	.size _il_line_b, .-_il_line_b

	.align 4
	.global _il_line_mod
	.type _il_line_mod, STT_FUNC
_il_line_mod:
	[--SP] = (R7:4, P5:3);
	P5 = R0;
	P4 = [P5 + 0];
	P3 = [P5 + 4];
	P0 = [P5 + 44];
	P1 = [P5 + 48];
	R0 = [P5 + 8]; CC = R0 <= 0;
	IF !CC JUMP .Llinemod_go;
	JUMP.L .Llinemod_end;
.Llinemod_go:
	P2 = R0;
	R7 = [P4 + 24];
	R0 = 0;
	[P5 + 256] = R0;
	R1 = [P5 + 204];
	CC = BITTST (R1, 3);
	IF CC JUMP .Lsel_b;
	R0.H = 11095; R0.L = 22873; [P5 + 68] = R0;
	R0.H = 12429; R0.L = 24823; [P5 + 72] = R0;
	R0.H = 14287; R0.L = 21737; [P5 + 76] = R0;
	R0.H = 3689; R0.L = 5400; [P5 + 80] = R0;
	R0.H = 4132; R0.L = 6050; [P5 + 84] = R0;
	R0.H = 4750; R0.L = 6954; [P5 + 88] = R0;
	R0 = P5; R0 += 34; R0 += 34; I0 = R0; B0 = R0; L0 = 24;

	CC = BITTST (R1, 2);
	IF !CC JUMP .Lsel_00;
	R0 = 4 (X); CC = R1 == R0; IF !CC JUMP .Lsn010;
	JUMP.L .Lmod010;
.Lsn010:
	R0 = 5 (X); CC = R1 == R0; IF !CC JUMP .Lsn110;
	JUMP.L .Lmod110;
.Lsn110:
	R0 = 6 (X); CC = R1 == R0; IF !CC JUMP .Lsn210;
	JUMP.L .Lmod210;
.Lsn210:
	JUMP.L .Lmod310;
.Lsel_00:
	R0 = 0 (X); CC = R1 == R0; IF !CC JUMP .Lsn000;
	JUMP.L .Lmod000;
.Lsn000:
	R0 = 1 (X); CC = R1 == R0; IF !CC JUMP .Lsn100;
	JUMP.L .Lmod100;
.Lsn100:
	R0 = 2 (X); CC = R1 == R0; IF !CC JUMP .Lsn200;
	JUMP.L .Lmod200;
.Lsn200:
	JUMP.L .Lmod300;
.Lsel_b:

	CC = BITTST (R1, 2);
	IF !CC JUMP .Lsel_10;
	R0 = 12 (X); CC = R1 == R0; IF !CC JUMP .Lsn011;
	JUMP.L .Lmod011;
.Lsn011:
	R0 = 13 (X); CC = R1 == R0; IF !CC JUMP .Lsn111;
	JUMP.L .Lmod111;
.Lsn111:
	R0 = 14 (X); CC = R1 == R0; IF !CC JUMP .Lsn211;
	JUMP.L .Lmod211;
.Lsn211:
	JUMP.L .Lmod311;
.Lsel_10:
	R0 = 8 (X); CC = R1 == R0; IF !CC JUMP .Lsn001;
	JUMP.L .Lmod001;
.Lsn001:
	R0 = 9 (X); CC = R1 == R0; IF !CC JUMP .Lsn101;
	JUMP.L .Lmod101;
.Lsn101:
	R0 = 10 (X); CC = R1 == R0; IF !CC JUMP .Lsn201;
	JUMP.L .Lmod201;
.Lsn201:
	JUMP.L .Lmod301;
.Lmod010:
	LSETUP (.Lmb010, .Lme010) LC0 = P2;
.Lmb010:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzf1_010;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Lofff1_010;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 24] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R3, 7);
	R3 = R3.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lrf1_010;
.Lstf1_010:
	R3 <<= 7;
	[P4 + 12] = R4;
	[P4 + 4] = R2;
.Ldf1_010:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzf0_010;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Lofff0_010;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 20] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lrf0_010;
.Lstf0_010:
	R6 <<= 7;
	[P4 + 8] = R4;
	[P4 + 0] = R2;
.Ldf0_010:
	R0 = [P5 + 212];
	R0 = R3.L * R0.L (IS);
	R1 = 16256 (X);
	R0 >>>= 8;
	R0 = MIN (R0, R1);
	R1 = -16384 (X);
	R0 = MAX (R0, R1);
	R0 = R6.L * R0.L (IS);
	R0 >>>= 14;
	R1 = [P5 + 208];
	R0 = R0 - R6;
	R0 *= R1;
	R0 >>>= 15;
	R6 = R6 + R0;
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Lme010:
	[P4 + 40] = R0;
	JUMP.L .Llinemod_out;
.Lrf1_010:
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lef1_010;
	R0 = [P5 + 64];
.Lwf1_010:
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwf1_010;
	JUMP .Lstf1_010;
.Lef1_010:
	R0 = 0;
	[P4 + 20] = R0;
	JUMP .Lstf1_010;
.Lzf1_010:
	R3 = 0;
	JUMP .Ldf1_010;
.Lofff1_010:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldf1_010;
	[P4 + 20] = R3;
	JUMP .Ldf1_010;
.Lrf0_010:
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lef0_010;
	R0 = [P5 + 60];
.Lwf0_010:
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwf0_010;
	JUMP .Lstf0_010;
.Lef0_010:
	R0 = 0;
	[P4 + 16] = R0;
	JUMP .Lstf0_010;
.Lzf0_010:
	R6 = 0;
	JUMP .Ldf0_010;
.Lofff0_010:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldf0_010;
	[P4 + 16] = R6;
	JUMP .Ldf0_010;
.Lmod110:
	LSETUP (.Lmb110, .Lme110) LC0 = P2;
.Lmb110:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzf1_110;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Lofff1_110;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 24] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R3, 7);
	R3 = R3.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lrf1_110;
.Lstf1_110:
	R3 <<= 7;
	[P4 + 12] = R4;
	[P4 + 4] = R2;
.Ldf1_110:
	R0 = [P5 + 212];
	R0 = R3.L * R0.L (IS);
	R1 = 16256 (X);
	R0 >>>= 8;
	R0 = MIN (R0, R1);
	R1 = -16384 (X);
	R0 = MAX (R0, R1);
	R1 = [P5 + 236];
	R1 = R1.L * R0.L (IS);
	R0 = [P5 + 28];
	R1 >>>= 2;
	R0 = R0 + R1;
	R1 = 0;
	R0 = MAX (R0, R1);
	[P5 + 240] = R0;
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzf0_110;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Lofff0_110;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 240];
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 20] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lrf0_110;
.Lstf0_110:
	R6 <<= 7;
	[P4 + 8] = R4;
	[P4 + 0] = R2;
.Ldf0_110:
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Lme110:
	[P4 + 40] = R0;
	JUMP.L .Llinemod_out;
.Lrf1_110:
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lef1_110;
	R0 = [P5 + 64];
.Lwf1_110:
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwf1_110;
	JUMP .Lstf1_110;
.Lef1_110:
	R0 = 0;
	[P4 + 20] = R0;
	JUMP .Lstf1_110;
.Lzf1_110:
	R3 = 0;
	JUMP .Ldf1_110;
.Lofff1_110:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldf1_110;
	[P4 + 20] = R3;
	JUMP .Ldf1_110;
.Lrf0_110:
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lef0_110;
	R0 = [P5 + 60];
.Lwf0_110:
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwf0_110;
	JUMP .Lstf0_110;
.Lef0_110:
	R0 = 0;
	[P4 + 16] = R0;
	JUMP .Lstf0_110;
.Lzf0_110:
	R6 = 0;
	JUMP .Ldf0_110;
.Lofff0_110:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldf0_110;
	[P4 + 16] = R6;
	JUMP .Ldf0_110;
.Lmod210:
	LSETUP (.Lmb210, .Lme210) LC0 = P2;
.Lmb210:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzf1_210;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Lofff1_210;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 24] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R3, 7);
	R3 = R3.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lrf1_210;
.Lstf1_210:
	R3 <<= 7;
	[P4 + 12] = R4;
	[P4 + 4] = R2;
.Ldf1_210:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzf0_210;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Lofff0_210;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 20] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lrf0_210;
.Lstf0_210:
	R6 <<= 7;
	[P4 + 8] = R4;
	[P4 + 0] = R2;
.Ldf0_210:
	R0 = [P5 + 212];
	R0 = R3.L * R0.L (IS);
	R1 = 16256 (X);
	R0 >>>= 8;
	R0 = MIN (R0, R1);
	R1 = -16384 (X);
	R0 = MAX (R0, R1);
	R0 >>>= 7;
	R1 = 128 (X);
	R0 = R0 + R1;
	R1 = [P5 + 208];
	R0 = R0.L * R1.L (FU);
	R2 = [P5 + 216];
	R0 >>= 8;
	R0 = R0 + R2;
	R6 = R6.L * R0.L (IS);
	R3 = R3.L * R2.L (IS);
	R6 >>>= 15;
	R3 >>>= 15;
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Lme210:
	[P4 + 40] = R0;
	JUMP.L .Llinemod_out;
.Lrf1_210:
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lef1_210;
	R0 = [P5 + 64];
.Lwf1_210:
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwf1_210;
	JUMP .Lstf1_210;
.Lef1_210:
	R0 = 0;
	[P4 + 20] = R0;
	JUMP .Lstf1_210;
.Lzf1_210:
	R3 = 0;
	JUMP .Ldf1_210;
.Lofff1_210:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldf1_210;
	[P4 + 20] = R3;
	JUMP .Ldf1_210;
.Lrf0_210:
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lef0_210;
	R0 = [P5 + 60];
.Lwf0_210:
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwf0_210;
	JUMP .Lstf0_210;
.Lef0_210:
	R0 = 0;
	[P4 + 16] = R0;
	JUMP .Lstf0_210;
.Lzf0_210:
	R6 = 0;
	JUMP .Ldf0_210;
.Lofff0_210:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldf0_210;
	[P4 + 16] = R6;
	JUMP .Ldf0_210;
.Lmod310:
	LSETUP (.Lmb310, .Lme310) LC0 = P2;
.Lmb310:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzf1_310;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Lofff1_310;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 24] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R3, 7);
	R3 = R3.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lrf1_310;
.Lstf1_310:
	R3 <<= 7;
	[P4 + 12] = R4;
	[P4 + 4] = R2;
.Ldf1_310:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzf0_310;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Lofff0_310;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 20] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lrf0_310;
.Lstf0_310:
	R6 <<= 7;
	[P4 + 8] = R4;
	[P4 + 0] = R2;
.Ldf0_310:
	R0 = [P5 + 256];
	CC = R0 == 0;
	IF !CC JUMP .Lsyf310;
.Lsyd310:
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Lme310:
	[P4 + 40] = R0;
	JUMP.L .Llinemod_out;
.Lrf1_310:
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lef1_310;
	R1 = R2 - R0;
	R0 = [P5 + 64];
.Lwf1_310:
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwf1_310;
	CC = R2 < R1 (IU);
	R1 = CC;
	[P5 + 256] = R1;
	JUMP .Lstf1_310;
.Lef1_310:
	R0 = 0;
	[P4 + 20] = R0;
	JUMP .Lstf1_310;
.Lzf1_310:
	R3 = 0;
	JUMP .Ldf1_310;
.Lofff1_310:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldf1_310;
	[P4 + 20] = R3;
	JUMP .Ldf1_310;
.Lrf0_310:
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lef0_310;
	R0 = [P5 + 60];
.Lwf0_310:
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwf0_310;
	JUMP .Lstf0_310;
.Lef0_310:
	R0 = 0;
	[P4 + 16] = R0;
	JUMP .Lstf0_310;
.Lzf0_310:
	R6 = 0;
	JUMP .Ldf0_310;
.Lofff0_310:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldf0_310;
	[P4 + 16] = R6;
	JUMP .Ldf0_310;
.Lsyf310:
	R0 = 0;
	[P5 + 256] = R0;
	R0 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lsyd310;
	R0 = [P5 + 220];
	R1 = 0;
	R2 = 1;
	[P4 + 0] = R0;
	[P4 + 8] = R1;
	[P4 + 16] = R2;
	R0 = [P5 + 224];
	[P4 + 144] = R0;
	JUMP .Lsyd310;
.Lmod000:
	LSETUP (.Lmb000, .Lme000) LC0 = P2;
.Lmb000:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzx1_000;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx1_000;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R0 = [P5 + 172];
	R1 = R2 - R0;
	R0 = [P5 + 180];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx1_000;
.Lxfbx1_000:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 12] = R4;
	BITTGL (R3, 7);
	R3 = R3.B (X);
	R3 <<= 7;
	R1 = [P5 + 96];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx1_000;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx1_000;
	R1 = [P5 + 136];
	CC = R1 == 0;
	IF CC JUMP .Lppx1_000;
	R2 = [P5 + 144];
	JUMP .Lstx1_000;
.Lppx1_000:
	R1 = [P5 + 264];
	CC = R1 == 0;
	IF !CC JUMP .Lpzx1_000;
.Lppgx1_000:
	R1 = [P4 + 148];
	R4 = [P5 + 120];
	R5 = [P5 + 128];
	CC = R1 < 0;
	IF CC JUMP .Lppnx1_000;
	R2 = R2 + R0;
.Lppcpx1_000:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx1_000;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx1_000;
.Lppnx1_000:
	R2 = R2 - R0;
.Lppcnx1_000:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx1_000;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx1_000;
.Lppdpx1_000:
	R1 = 1;
	[P4 + 148] = R1;
	JUMP .Lstx1_000;
.Lppdnx1_000:
	R1 = -1;
	[P4 + 148] = R1;
	JUMP .Lstx1_000;
.Lbwdx1_000:
	R2 = R2 - R0;
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx1_000;
	R5 = [P5 + 104];
	R1 = [P5 + 64];
.Lbwx1_000:
	CC = R2 < R5;
	IF !CC JUMP .Lstx1_000;
	R2 = R2 + R1;
	JUMP .Lbwx1_000;
.Lbnlx1_000:
	R5 = [P5 + 112];
	CC = R2 < R5;
	IF !CC JUMP .Lstx1_000;
	R1 = 0;
	[P4 + 20] = R1;
	R2 = R5;
	JUMP .Lstx1_000;
.Lfwdx1_000:
	R2 = R2 + R0;
	R5 = [P5 + 24];
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx1_000;
	R1 = [P5 + 64];
.Lfwx1_000:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1_000;
	R2 = R2 - R1;
	JUMP .Lfwx1_000;
.Lfnlx1_000:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1_000;
	R1 = 0;
	[P4 + 20] = R1;
	JUMP .Lstx1_000;
.Lxfx1_000:
	R0 = [P5 + 196];
	CC = R0 == 0;
	IF CC JUMP .Lxffx1_000;
	R0 = [P5 + 180];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 + R0;
	JUMP .Lxfjx1_000;
.Lxffx1_000:
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 - R0;
.Lxfjx1_000:
	P2 = R0;
	P2 = P1 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R3;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R3 = R3 + R0;
	JUMP .Lxfbx1_000;
.Lpzx1_000:
	R1 = [P5 + 120];
	R1 = R2 - R1;
	R4 = [P5 + 272];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lplx1_000;
	R1 = [P5 + 128];
	R1 = R1 - R2;
	R4 = [P5 + 280];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphx1_000;
	JUMP .Lppgx1_000;
.Lplx1_000:
	R4 = R4 - R1;
	R5 = [P5 + 288];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 120];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgx1_000;
.Lphx1_000:
	R4 = R4 - R1;
	R5 = [P5 + 296];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 128];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgx1_000;
.Lzx1_000:
	R3 = 0;
	JUMP .Ldx1_000;
.Loffx1_000:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx1_000;
	[P4 + 20] = R3;
	JUMP .Ldx1_000;
.Lstx1_000:
	[P4 + 4] = R2;
.Ldx1_000:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzx0_000;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx0_000;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R0 = [P5 + 168];
	R1 = R2 - R0;
	R0 = [P5 + 176];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx0_000;
.Lxfbx0_000:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 8] = R4;
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	R1 = [P5 + 92];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx0_000;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx0_000;
	R1 = [P5 + 132];
	CC = R1 == 0;
	IF CC JUMP .Lppx0_000;
	R2 = [P5 + 140];
	JUMP .Lstx0_000;
.Lppx0_000:
	R1 = [P5 + 260];
	CC = R1 == 0;
	IF !CC JUMP .Lpzx0_000;
.Lppgx0_000:
	R1 = [P4 + 144];
	R4 = [P5 + 116];
	R5 = [P5 + 124];
	CC = R1 < 0;
	IF CC JUMP .Lppnx0_000;
	R2 = R2 + R0;
.Lppcpx0_000:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx0_000;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx0_000;
.Lppnx0_000:
	R2 = R2 - R0;
.Lppcnx0_000:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx0_000;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx0_000;
.Lppdpx0_000:
	R1 = 1;
	[P4 + 144] = R1;
	JUMP .Lstx0_000;
.Lppdnx0_000:
	R1 = -1;
	[P4 + 144] = R1;
	JUMP .Lstx0_000;
.Lbwdx0_000:
	R2 = R2 - R0;
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx0_000;
	R5 = [P5 + 100];
	R1 = [P5 + 60];
.Lbwx0_000:
	CC = R2 < R5;
	IF !CC JUMP .Lstx0_000;
	R2 = R2 + R1;
	JUMP .Lbwx0_000;
.Lbnlx0_000:
	R5 = [P5 + 108];
	CC = R2 < R5;
	IF !CC JUMP .Lstx0_000;
	R1 = 0;
	[P4 + 16] = R1;
	R2 = R5;
	JUMP .Lstx0_000;
.Lfwdx0_000:
	R2 = R2 + R0;
	R5 = [P5 + 20];
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx0_000;
	R1 = [P5 + 60];
.Lfwx0_000:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0_000;
	R2 = R2 - R1;
	JUMP .Lfwx0_000;
.Lfnlx0_000:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0_000;
	R1 = 0;
	[P4 + 16] = R1;
	JUMP .Lstx0_000;
.Lxfx0_000:
	R0 = [P5 + 192];
	CC = R0 == 0;
	IF CC JUMP .Lxffx0_000;
	R0 = [P5 + 176];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 + R0;
	JUMP .Lxfjx0_000;
.Lxffx0_000:
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 - R0;
.Lxfjx0_000:
	P2 = R0;
	P2 = P0 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R6;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R6 = R6 + R0;
	JUMP .Lxfbx0_000;
.Lpzx0_000:
	R1 = [P5 + 116];
	R1 = R2 - R1;
	R4 = [P5 + 268];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lplx0_000;
	R1 = [P5 + 124];
	R1 = R1 - R2;
	R4 = [P5 + 276];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphx0_000;
	JUMP .Lppgx0_000;
.Lplx0_000:
	R4 = R4 - R1;
	R5 = [P5 + 284];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 116];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgx0_000;
.Lphx0_000:
	R4 = R4 - R1;
	R5 = [P5 + 292];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 124];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgx0_000;
.Lzx0_000:
	R6 = 0;
	JUMP .Ldx0_000;
.Loffx0_000:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx0_000;
	[P4 + 16] = R6;
	JUMP .Ldx0_000;
.Lstx0_000:
	[P4 + 0] = R2;
.Ldx0_000:
	R0 = [P5 + 212];
	R0 = R3.L * R0.L (IS);
	R1 = 16256 (X);
	R0 >>>= 8;
	R0 = MIN (R0, R1);
	R1 = -16384 (X);
	R0 = MAX (R0, R1);
	R0 = R6.L * R0.L (IS);
	R0 >>>= 14;
	R1 = [P5 + 208];
	R0 = R0 - R6;
	R0 *= R1;
	R0 >>>= 15;
	R6 = R6 + R0;
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Lme000:
	[P4 + 40] = R0;
	JUMP.L .Llinemod_out;
.Lmod100:
	LSETUP (.Lmb100, .Lme100) LC0 = P2;
.Lmb100:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzx1_100;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx1_100;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R0 = [P5 + 172];
	R1 = R2 - R0;
	R0 = [P5 + 180];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx1_100;
.Lxfbx1_100:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 12] = R4;
	BITTGL (R3, 7);
	R3 = R3.B (X);
	R3 <<= 7;
	R1 = [P5 + 96];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx1_100;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx1_100;
	R1 = [P5 + 136];
	CC = R1 == 0;
	IF CC JUMP .Lppx1_100;
	R2 = [P5 + 144];
	JUMP .Lstx1_100;
.Lppx1_100:
	R1 = [P5 + 264];
	CC = R1 == 0;
	IF !CC JUMP .Lpzx1_100;
.Lppgx1_100:
	R1 = [P4 + 148];
	R4 = [P5 + 120];
	R5 = [P5 + 128];
	CC = R1 < 0;
	IF CC JUMP .Lppnx1_100;
	R2 = R2 + R0;
.Lppcpx1_100:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx1_100;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx1_100;
.Lppnx1_100:
	R2 = R2 - R0;
.Lppcnx1_100:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx1_100;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx1_100;
.Lppdpx1_100:
	R1 = 1;
	[P4 + 148] = R1;
	JUMP .Lstx1_100;
.Lppdnx1_100:
	R1 = -1;
	[P4 + 148] = R1;
	JUMP .Lstx1_100;
.Lbwdx1_100:
	R2 = R2 - R0;
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx1_100;
	R5 = [P5 + 104];
	R1 = [P5 + 64];
.Lbwx1_100:
	CC = R2 < R5;
	IF !CC JUMP .Lstx1_100;
	R2 = R2 + R1;
	JUMP .Lbwx1_100;
.Lbnlx1_100:
	R5 = [P5 + 112];
	CC = R2 < R5;
	IF !CC JUMP .Lstx1_100;
	R1 = 0;
	[P4 + 20] = R1;
	R2 = R5;
	JUMP .Lstx1_100;
.Lfwdx1_100:
	R2 = R2 + R0;
	R5 = [P5 + 24];
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx1_100;
	R1 = [P5 + 64];
.Lfwx1_100:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1_100;
	R2 = R2 - R1;
	JUMP .Lfwx1_100;
.Lfnlx1_100:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1_100;
	R1 = 0;
	[P4 + 20] = R1;
	JUMP .Lstx1_100;
.Lxfx1_100:
	R0 = [P5 + 196];
	CC = R0 == 0;
	IF CC JUMP .Lxffx1_100;
	R0 = [P5 + 180];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 + R0;
	JUMP .Lxfjx1_100;
.Lxffx1_100:
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 - R0;
.Lxfjx1_100:
	P2 = R0;
	P2 = P1 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R3;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R3 = R3 + R0;
	JUMP .Lxfbx1_100;
.Lpzx1_100:
	R1 = [P5 + 120];
	R1 = R2 - R1;
	R4 = [P5 + 272];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lplx1_100;
	R1 = [P5 + 128];
	R1 = R1 - R2;
	R4 = [P5 + 280];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphx1_100;
	JUMP .Lppgx1_100;
.Lplx1_100:
	R4 = R4 - R1;
	R5 = [P5 + 288];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 120];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgx1_100;
.Lphx1_100:
	R4 = R4 - R1;
	R5 = [P5 + 296];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 128];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgx1_100;
.Lzx1_100:
	R3 = 0;
	JUMP .Ldx1_100;
.Loffx1_100:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx1_100;
	[P4 + 20] = R3;
	JUMP .Ldx1_100;
.Lstx1_100:
	[P4 + 4] = R2;
.Ldx1_100:
	R0 = [P5 + 212];
	R0 = R3.L * R0.L (IS);
	R1 = 16256 (X);
	R0 >>>= 8;
	R0 = MIN (R0, R1);
	R1 = -16384 (X);
	R0 = MAX (R0, R1);
	R1 = [P5 + 236];
	R1 = R1.L * R0.L (IS);
	R0 = [P5 + 28];
	R1 >>>= 2;
	R0 = R0 + R1;
	R1 = 0;
	R0 = MAX (R0, R1);
	[P5 + 240] = R0;
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzx0_100;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx0_100;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 240];
	R6 = B[P2] (Z);
	R0 = [P5 + 168];
	R1 = R2 - R0;
	R0 = [P5 + 176];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx0_100;
.Lxfbx0_100:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 8] = R4;
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	R1 = [P5 + 92];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx0_100;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx0_100;
	R1 = [P5 + 132];
	CC = R1 == 0;
	IF CC JUMP .Lppx0_100;
	R2 = [P5 + 140];
	JUMP .Lstx0_100;
.Lppx0_100:
	R1 = [P5 + 260];
	CC = R1 == 0;
	IF !CC JUMP .Lpzx0_100;
.Lppgx0_100:
	R1 = [P4 + 144];
	R4 = [P5 + 116];
	R5 = [P5 + 124];
	CC = R1 < 0;
	IF CC JUMP .Lppnx0_100;
	R2 = R2 + R0;
.Lppcpx0_100:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx0_100;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx0_100;
.Lppnx0_100:
	R2 = R2 - R0;
.Lppcnx0_100:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx0_100;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx0_100;
.Lppdpx0_100:
	R1 = 1;
	[P4 + 144] = R1;
	JUMP .Lstx0_100;
.Lppdnx0_100:
	R1 = -1;
	[P4 + 144] = R1;
	JUMP .Lstx0_100;
.Lbwdx0_100:
	R2 = R2 - R0;
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx0_100;
	R5 = [P5 + 100];
	R1 = [P5 + 60];
.Lbwx0_100:
	CC = R2 < R5;
	IF !CC JUMP .Lstx0_100;
	R2 = R2 + R1;
	JUMP .Lbwx0_100;
.Lbnlx0_100:
	R5 = [P5 + 108];
	CC = R2 < R5;
	IF !CC JUMP .Lstx0_100;
	R1 = 0;
	[P4 + 16] = R1;
	R2 = R5;
	JUMP .Lstx0_100;
.Lfwdx0_100:
	R2 = R2 + R0;
	R5 = [P5 + 20];
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx0_100;
	R1 = [P5 + 60];
.Lfwx0_100:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0_100;
	R2 = R2 - R1;
	JUMP .Lfwx0_100;
.Lfnlx0_100:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0_100;
	R1 = 0;
	[P4 + 16] = R1;
	JUMP .Lstx0_100;
.Lxfx0_100:
	R0 = [P5 + 192];
	CC = R0 == 0;
	IF CC JUMP .Lxffx0_100;
	R0 = [P5 + 176];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 + R0;
	JUMP .Lxfjx0_100;
.Lxffx0_100:
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 - R0;
.Lxfjx0_100:
	P2 = R0;
	P2 = P0 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R6;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R6 = R6 + R0;
	JUMP .Lxfbx0_100;
.Lpzx0_100:
	R1 = [P5 + 116];
	R1 = R2 - R1;
	R4 = [P5 + 268];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lplx0_100;
	R1 = [P5 + 124];
	R1 = R1 - R2;
	R4 = [P5 + 276];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphx0_100;
	JUMP .Lppgx0_100;
.Lplx0_100:
	R4 = R4 - R1;
	R5 = [P5 + 284];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 116];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgx0_100;
.Lphx0_100:
	R4 = R4 - R1;
	R5 = [P5 + 292];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 124];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgx0_100;
.Lzx0_100:
	R6 = 0;
	JUMP .Ldx0_100;
.Loffx0_100:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx0_100;
	[P4 + 16] = R6;
	JUMP .Ldx0_100;
.Lstx0_100:
	[P4 + 0] = R2;
.Ldx0_100:
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Lme100:
	[P4 + 40] = R0;
	JUMP.L .Llinemod_out;
.Lmod200:
	LSETUP (.Lmb200, .Lme200) LC0 = P2;
.Lmb200:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzx1_200;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx1_200;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R0 = [P5 + 172];
	R1 = R2 - R0;
	R0 = [P5 + 180];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx1_200;
.Lxfbx1_200:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 12] = R4;
	BITTGL (R3, 7);
	R3 = R3.B (X);
	R3 <<= 7;
	R1 = [P5 + 96];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx1_200;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx1_200;
	R1 = [P5 + 136];
	CC = R1 == 0;
	IF CC JUMP .Lppx1_200;
	R2 = [P5 + 144];
	JUMP .Lstx1_200;
.Lppx1_200:
	R1 = [P5 + 264];
	CC = R1 == 0;
	IF !CC JUMP .Lpzx1_200;
.Lppgx1_200:
	R1 = [P4 + 148];
	R4 = [P5 + 120];
	R5 = [P5 + 128];
	CC = R1 < 0;
	IF CC JUMP .Lppnx1_200;
	R2 = R2 + R0;
.Lppcpx1_200:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx1_200;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx1_200;
.Lppnx1_200:
	R2 = R2 - R0;
.Lppcnx1_200:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx1_200;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx1_200;
.Lppdpx1_200:
	R1 = 1;
	[P4 + 148] = R1;
	JUMP .Lstx1_200;
.Lppdnx1_200:
	R1 = -1;
	[P4 + 148] = R1;
	JUMP .Lstx1_200;
.Lbwdx1_200:
	R2 = R2 - R0;
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx1_200;
	R5 = [P5 + 104];
	R1 = [P5 + 64];
.Lbwx1_200:
	CC = R2 < R5;
	IF !CC JUMP .Lstx1_200;
	R2 = R2 + R1;
	JUMP .Lbwx1_200;
.Lbnlx1_200:
	R5 = [P5 + 112];
	CC = R2 < R5;
	IF !CC JUMP .Lstx1_200;
	R1 = 0;
	[P4 + 20] = R1;
	R2 = R5;
	JUMP .Lstx1_200;
.Lfwdx1_200:
	R2 = R2 + R0;
	R5 = [P5 + 24];
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx1_200;
	R1 = [P5 + 64];
.Lfwx1_200:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1_200;
	R2 = R2 - R1;
	JUMP .Lfwx1_200;
.Lfnlx1_200:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1_200;
	R1 = 0;
	[P4 + 20] = R1;
	JUMP .Lstx1_200;
.Lxfx1_200:
	R0 = [P5 + 196];
	CC = R0 == 0;
	IF CC JUMP .Lxffx1_200;
	R0 = [P5 + 180];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 + R0;
	JUMP .Lxfjx1_200;
.Lxffx1_200:
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 - R0;
.Lxfjx1_200:
	P2 = R0;
	P2 = P1 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R3;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R3 = R3 + R0;
	JUMP .Lxfbx1_200;
.Lpzx1_200:
	R1 = [P5 + 120];
	R1 = R2 - R1;
	R4 = [P5 + 272];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lplx1_200;
	R1 = [P5 + 128];
	R1 = R1 - R2;
	R4 = [P5 + 280];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphx1_200;
	JUMP .Lppgx1_200;
.Lplx1_200:
	R4 = R4 - R1;
	R5 = [P5 + 288];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 120];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgx1_200;
.Lphx1_200:
	R4 = R4 - R1;
	R5 = [P5 + 296];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 128];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgx1_200;
.Lzx1_200:
	R3 = 0;
	JUMP .Ldx1_200;
.Loffx1_200:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx1_200;
	[P4 + 20] = R3;
	JUMP .Ldx1_200;
.Lstx1_200:
	[P4 + 4] = R2;
.Ldx1_200:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzx0_200;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx0_200;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R0 = [P5 + 168];
	R1 = R2 - R0;
	R0 = [P5 + 176];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx0_200;
.Lxfbx0_200:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 8] = R4;
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	R1 = [P5 + 92];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx0_200;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx0_200;
	R1 = [P5 + 132];
	CC = R1 == 0;
	IF CC JUMP .Lppx0_200;
	R2 = [P5 + 140];
	JUMP .Lstx0_200;
.Lppx0_200:
	R1 = [P5 + 260];
	CC = R1 == 0;
	IF !CC JUMP .Lpzx0_200;
.Lppgx0_200:
	R1 = [P4 + 144];
	R4 = [P5 + 116];
	R5 = [P5 + 124];
	CC = R1 < 0;
	IF CC JUMP .Lppnx0_200;
	R2 = R2 + R0;
.Lppcpx0_200:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx0_200;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx0_200;
.Lppnx0_200:
	R2 = R2 - R0;
.Lppcnx0_200:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx0_200;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx0_200;
.Lppdpx0_200:
	R1 = 1;
	[P4 + 144] = R1;
	JUMP .Lstx0_200;
.Lppdnx0_200:
	R1 = -1;
	[P4 + 144] = R1;
	JUMP .Lstx0_200;
.Lbwdx0_200:
	R2 = R2 - R0;
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx0_200;
	R5 = [P5 + 100];
	R1 = [P5 + 60];
.Lbwx0_200:
	CC = R2 < R5;
	IF !CC JUMP .Lstx0_200;
	R2 = R2 + R1;
	JUMP .Lbwx0_200;
.Lbnlx0_200:
	R5 = [P5 + 108];
	CC = R2 < R5;
	IF !CC JUMP .Lstx0_200;
	R1 = 0;
	[P4 + 16] = R1;
	R2 = R5;
	JUMP .Lstx0_200;
.Lfwdx0_200:
	R2 = R2 + R0;
	R5 = [P5 + 20];
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx0_200;
	R1 = [P5 + 60];
.Lfwx0_200:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0_200;
	R2 = R2 - R1;
	JUMP .Lfwx0_200;
.Lfnlx0_200:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0_200;
	R1 = 0;
	[P4 + 16] = R1;
	JUMP .Lstx0_200;
.Lxfx0_200:
	R0 = [P5 + 192];
	CC = R0 == 0;
	IF CC JUMP .Lxffx0_200;
	R0 = [P5 + 176];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 + R0;
	JUMP .Lxfjx0_200;
.Lxffx0_200:
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 - R0;
.Lxfjx0_200:
	P2 = R0;
	P2 = P0 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R6;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R6 = R6 + R0;
	JUMP .Lxfbx0_200;
.Lpzx0_200:
	R1 = [P5 + 116];
	R1 = R2 - R1;
	R4 = [P5 + 268];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lplx0_200;
	R1 = [P5 + 124];
	R1 = R1 - R2;
	R4 = [P5 + 276];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphx0_200;
	JUMP .Lppgx0_200;
.Lplx0_200:
	R4 = R4 - R1;
	R5 = [P5 + 284];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 116];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgx0_200;
.Lphx0_200:
	R4 = R4 - R1;
	R5 = [P5 + 292];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 124];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgx0_200;
.Lzx0_200:
	R6 = 0;
	JUMP .Ldx0_200;
.Loffx0_200:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx0_200;
	[P4 + 16] = R6;
	JUMP .Ldx0_200;
.Lstx0_200:
	[P4 + 0] = R2;
.Ldx0_200:
	R0 = [P5 + 212];
	R0 = R3.L * R0.L (IS);
	R1 = 16256 (X);
	R0 >>>= 8;
	R0 = MIN (R0, R1);
	R1 = -16384 (X);
	R0 = MAX (R0, R1);
	R0 >>>= 7;
	R1 = 128 (X);
	R0 = R0 + R1;
	R1 = [P5 + 208];
	R0 = R0.L * R1.L (FU);
	R2 = [P5 + 216];
	R0 >>= 8;
	R0 = R0 + R2;
	R6 = R6.L * R0.L (IS);
	R3 = R3.L * R2.L (IS);
	R6 >>>= 15;
	R3 >>>= 15;
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Lme200:
	[P4 + 40] = R0;
	JUMP.L .Llinemod_out;
.Lmod300:
	LSETUP (.Lmb300, .Lme300) LC0 = P2;
.Lmb300:
	R0 = [P4 + 4];
	R1 = [P4 + 148];
	R2 = [P4 + 20];
	[P5 + 244] = R0;
	[P5 + 248] = R1;
	[P5 + 252] = R2;
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzx1_300;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx1_300;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R0 = [P5 + 172];
	R1 = R2 - R0;
	R0 = [P5 + 180];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx1_300;
.Lxfbx1_300:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 12] = R4;
	BITTGL (R3, 7);
	R3 = R3.B (X);
	R3 <<= 7;
	R1 = [P5 + 96];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx1_300;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx1_300;
	R1 = [P5 + 136];
	CC = R1 == 0;
	IF CC JUMP .Lppx1_300;
	R2 = [P5 + 144];
	JUMP .Lstx1_300;
.Lppx1_300:
	R1 = [P5 + 264];
	CC = R1 == 0;
	IF !CC JUMP .Lpzx1_300;
.Lppgx1_300:
	R1 = [P4 + 148];
	R4 = [P5 + 120];
	R5 = [P5 + 128];
	CC = R1 < 0;
	IF CC JUMP .Lppnx1_300;
	R2 = R2 + R0;
.Lppcpx1_300:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx1_300;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx1_300;
.Lppnx1_300:
	R2 = R2 - R0;
.Lppcnx1_300:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx1_300;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx1_300;
.Lppdpx1_300:
	R1 = 1;
	[P4 + 148] = R1;
	JUMP .Lstx1_300;
.Lppdnx1_300:
	R1 = -1;
	[P4 + 148] = R1;
	JUMP .Lstx1_300;
.Lbwdx1_300:
	R2 = R2 - R0;
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx1_300;
	R5 = [P5 + 104];
	R1 = [P5 + 64];
.Lbwx1_300:
	CC = R2 < R5;
	IF !CC JUMP .Lstx1_300;
	R2 = R2 + R1;
	JUMP .Lbwx1_300;
.Lbnlx1_300:
	R5 = [P5 + 112];
	CC = R2 < R5;
	IF !CC JUMP .Lstx1_300;
	R1 = 0;
	[P4 + 20] = R1;
	R2 = R5;
	JUMP .Lstx1_300;
.Lfwdx1_300:
	R2 = R2 + R0;
	R5 = [P5 + 24];
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx1_300;
	R1 = [P5 + 64];
.Lfwx1_300:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1_300;
	R2 = R2 - R1;
	JUMP .Lfwx1_300;
.Lfnlx1_300:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1_300;
	R1 = 0;
	[P4 + 20] = R1;
	JUMP .Lstx1_300;
.Lxfx1_300:
	R0 = [P5 + 196];
	CC = R0 == 0;
	IF CC JUMP .Lxffx1_300;
	R0 = [P5 + 180];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 + R0;
	JUMP .Lxfjx1_300;
.Lxffx1_300:
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 - R0;
.Lxfjx1_300:
	P2 = R0;
	P2 = P1 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R3;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R3 = R3 + R0;
	JUMP .Lxfbx1_300;
.Lpzx1_300:
	R1 = [P5 + 120];
	R1 = R2 - R1;
	R4 = [P5 + 272];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lplx1_300;
	R1 = [P5 + 128];
	R1 = R1 - R2;
	R4 = [P5 + 280];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphx1_300;
	JUMP .Lppgx1_300;
.Lplx1_300:
	R4 = R4 - R1;
	R5 = [P5 + 288];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 120];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgx1_300;
.Lphx1_300:
	R4 = R4 - R1;
	R5 = [P5 + 296];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 128];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgx1_300;
.Lzx1_300:
	R3 = 0;
	JUMP .Ldx1_300;
.Loffx1_300:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx1_300;
	[P4 + 20] = R3;
	JUMP .Ldx1_300;
.Lstx1_300:
	[P4 + 4] = R2;
.Ldx1_300:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzx0_300;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx0_300;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R0 = [P5 + 168];
	R1 = R2 - R0;
	R0 = [P5 + 176];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx0_300;
.Lxfbx0_300:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 8] = R4;
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	R1 = [P5 + 92];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx0_300;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx0_300;
	R1 = [P5 + 132];
	CC = R1 == 0;
	IF CC JUMP .Lppx0_300;
	R2 = [P5 + 140];
	JUMP .Lstx0_300;
.Lppx0_300:
	R1 = [P5 + 260];
	CC = R1 == 0;
	IF !CC JUMP .Lpzx0_300;
.Lppgx0_300:
	R1 = [P4 + 144];
	R4 = [P5 + 116];
	R5 = [P5 + 124];
	CC = R1 < 0;
	IF CC JUMP .Lppnx0_300;
	R2 = R2 + R0;
.Lppcpx0_300:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx0_300;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx0_300;
.Lppnx0_300:
	R2 = R2 - R0;
.Lppcnx0_300:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx0_300;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx0_300;
.Lppdpx0_300:
	R1 = 1;
	[P4 + 144] = R1;
	JUMP .Lstx0_300;
.Lppdnx0_300:
	R1 = -1;
	[P4 + 144] = R1;
	JUMP .Lstx0_300;
.Lbwdx0_300:
	R2 = R2 - R0;
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx0_300;
	R5 = [P5 + 100];
	R1 = [P5 + 60];
.Lbwx0_300:
	CC = R2 < R5;
	IF !CC JUMP .Lstx0_300;
	R2 = R2 + R1;
	JUMP .Lbwx0_300;
.Lbnlx0_300:
	R5 = [P5 + 108];
	CC = R2 < R5;
	IF !CC JUMP .Lstx0_300;
	R1 = 0;
	[P4 + 16] = R1;
	R2 = R5;
	JUMP .Lstx0_300;
.Lfwdx0_300:
	R2 = R2 + R0;
	R5 = [P5 + 20];
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx0_300;
	R1 = [P5 + 60];
.Lfwx0_300:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0_300;
	R2 = R2 - R1;
	JUMP .Lfwx0_300;
.Lfnlx0_300:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0_300;
	R1 = 0;
	[P4 + 16] = R1;
	JUMP .Lstx0_300;
.Lxfx0_300:
	R0 = [P5 + 192];
	CC = R0 == 0;
	IF CC JUMP .Lxffx0_300;
	R0 = [P5 + 176];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 + R0;
	JUMP .Lxfjx0_300;
.Lxffx0_300:
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 - R0;
.Lxfjx0_300:
	P2 = R0;
	P2 = P0 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R6;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R6 = R6 + R0;
	JUMP .Lxfbx0_300;
.Lpzx0_300:
	R1 = [P5 + 116];
	R1 = R2 - R1;
	R4 = [P5 + 268];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lplx0_300;
	R1 = [P5 + 124];
	R1 = R1 - R2;
	R4 = [P5 + 276];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphx0_300;
	JUMP .Lppgx0_300;
.Lplx0_300:
	R4 = R4 - R1;
	R5 = [P5 + 284];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 116];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgx0_300;
.Lphx0_300:
	R4 = R4 - R1;
	R5 = [P5 + 292];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 124];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgx0_300;
.Lzx0_300:
	R6 = 0;
	JUMP .Ldx0_300;
.Loffx0_300:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx0_300;
	[P4 + 16] = R6;
	JUMP .Ldx0_300;
.Lstx0_300:
	[P4 + 0] = R2;
.Ldx0_300:
	R1 = [P4 + 4];
	R2 = [P5 + 244];
	CC = R1 < R2 (IU);
	R4 = CC;
	CC = R2 < R1 (IU);
	R5 = CC;
	R1 = [P5 + 96];
	CC = R1 == 1;
	IF CC R4 = R5;
	R5 = [P4 + 148];
	R2 = [P5 + 248];
	CC = R5 == R2;
	CC = !CC;
	R5 = CC;
	R2 = 2;
	CC = R1 == R2;
	IF CC R4 = R5;
	R0 = [P5 + 252];
	CC = R0 == 0;
	IF CC R4 = R0;
	CC = R4 == 0;
	IF !CC JUMP .Lsyr300;
.Lsyd300:
	R0 = [P5 + 12];
	R1 = [P5 + 16];
	R6 = R6.L * R0.L (IS) || R0 = [I0++] || NOP;
	R3 = R3.L * R1.L (IS) || R1 = [I0++] || NOP;
	R6 = R6 >>> 15 || R2 = [I0++] || NOP;
	R3 = R3 >>> 15;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R3.L * R2.H), R4 = (A0 += R3.L * R2.L) (IS) || R2 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS);
	A1 += R6.L * R1.H, A0 += R6.L * R1.L (IS);
	R1 = (A1 += R3.L * R2.H), R0 = (A0 += R3.L * R2.L) (IS);
	R4 = R4 >>> 15;
	R5 = R5 >>> 15 || [P3] = R4 || NOP;
	R0 = R0 >>> 15 || [P3 + 8] = R5 || NOP;
	R7 = R1 >>> 15 || [P3 + 16] = R0 || NOP;
	[P4 + 32] = R4;
	[P4 + 36] = R5;
	P3 += 24;
.Lme300:
	[P4 + 40] = R0;
	JUMP.L .Llinemod_out;
.Lsyr300:
	R0 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lsyd300;
	R0 = [P5 + 220];
	R1 = 0;
	R2 = 1;
	[P4 + 0] = R0;
	[P4 + 8] = R1;
	[P4 + 16] = R2;
	R0 = [P5 + 224];
	[P4 + 144] = R0;
	JUMP .Lsyd300;
.Lmod011:
	LSETUP (.Lmb011, .Lme011) LC0 = P2;
.Lmb011:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzf1_011;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Lofff1_011;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 24] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R3, 7);
	R3 = R3.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lrf1_011;
.Lstf1_011:
	R3 <<= 7;
	[P4 + 12] = R4;
	[P4 + 4] = R2;
.Ldf1_011:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzf0_011;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Lofff0_011;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 20] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lrf0_011;
.Lstf0_011:
	R6 <<= 7;
	[P4 + 8] = R4;
	[P4 + 0] = R2;
.Ldf0_011:
	R0 = [P5 + 212];
	R0 = R3.L * R0.L (IS);
	R1 = 16256 (X);
	R0 >>>= 8;
	R0 = MIN (R0, R1);
	R1 = -16384 (X);
	R0 = MAX (R0, R1);
	R0 = R6.L * R0.L (IS);
	R0 >>>= 14;
	R1 = [P5 + 208];
	R0 = R0 - R6;
	R0 *= R1;
	R0 >>>= 15;
	R6 = R6 + R0;
	R0 = [P5 + 12];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb0_011;
	R6 = R6.L * R0.L (IS);
	R6 >>>= 15;
	JUMP .Llvdb0_011;
.Lboostb0_011:
	R0 = [P5 + 156];
	R6 = R6.L * R0.L (IS);
	R6 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R6;
	IF CC JUMP .Lspb0_011;
	R1 = -R0;
	CC = R6 < R1;
	IF CC JUMP .Lsnb0_011;
	JUMP .Llvdb0_011;
.Lspb0_011:
	R1 = R6 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = R0 + R1;
	JUMP .Llvdb0_011;
.Lsnb0_011:
	R1 = -R6;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = -R0;
	R6 = R6 - R1;
.Llvdb0_011:
	R0 = [P5 + 16];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb1_011;
	R3 = R3.L * R0.L (IS);
	R3 >>>= 15;
	JUMP .Llvdb1_011;
.Lboostb1_011:
	R0 = [P5 + 160];
	R3 = R3.L * R0.L (IS);
	R3 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R3;
	IF CC JUMP .Lspb1_011;
	R1 = -R0;
	CC = R3 < R1;
	IF CC JUMP .Lsnb1_011;
	JUMP .Llvdb1_011;
.Lspb1_011:
	R1 = R3 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = R0 + R1;
	JUMP .Llvdb1_011;
.Lsnb1_011:
	R1 = -R3;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = -R0;
	R3 = R3 - R1;
.Llvdb1_011:
	R0 = 22873 (X); R0 *= R7;
	R1 = 24823 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 21737 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 0] = R2; [P4 + 32] = R2;
	R0 = 11095 (X); R0 *= R7;
	R1 = 12429 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 14287 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 8] = R2; [P4 + 36] = R2;
	R0 = 5400 (X); R0 *= R7;
	R1 = 6050 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 6954 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 16] = R2; [P4 + 40] = R2;
	R0 = 3689 (X); R0 *= R7;
	R1 = 4132 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 4750 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R7 = R0 >>> 14;
.Lme011:
	P3 += 24;
	JUMP.L .Llinemod_out;
.Lrf1_011:
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lef1_011;
	R0 = [P5 + 64];
.Lwf1_011:
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwf1_011;
	JUMP .Lstf1_011;
.Lef1_011:
	R0 = 0;
	[P4 + 20] = R0;
	JUMP .Lstf1_011;
.Lzf1_011:
	R3 = 0;
	JUMP .Ldf1_011;
.Lofff1_011:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldf1_011;
	[P4 + 20] = R3;
	JUMP .Ldf1_011;
.Lrf0_011:
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lef0_011;
	R0 = [P5 + 60];
.Lwf0_011:
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwf0_011;
	JUMP .Lstf0_011;
.Lef0_011:
	R0 = 0;
	[P4 + 16] = R0;
	JUMP .Lstf0_011;
.Lzf0_011:
	R6 = 0;
	JUMP .Ldf0_011;
.Lofff0_011:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldf0_011;
	[P4 + 16] = R6;
	JUMP .Ldf0_011;
.Lmod111:
	LSETUP (.Lmb111, .Lme111) LC0 = P2;
.Lmb111:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzf1_111;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Lofff1_111;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 24] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R3, 7);
	R3 = R3.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lrf1_111;
.Lstf1_111:
	R3 <<= 7;
	[P4 + 12] = R4;
	[P4 + 4] = R2;
.Ldf1_111:
	R0 = [P5 + 212];
	R0 = R3.L * R0.L (IS);
	R1 = 16256 (X);
	R0 >>>= 8;
	R0 = MIN (R0, R1);
	R1 = -16384 (X);
	R0 = MAX (R0, R1);
	R1 = [P5 + 236];
	R1 = R1.L * R0.L (IS);
	R0 = [P5 + 28];
	R1 >>>= 2;
	R0 = R0 + R1;
	R1 = 0;
	R0 = MAX (R0, R1);
	[P5 + 240] = R0;
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzf0_111;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Lofff0_111;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 240];
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 20] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lrf0_111;
.Lstf0_111:
	R6 <<= 7;
	[P4 + 8] = R4;
	[P4 + 0] = R2;
.Ldf0_111:
	R0 = [P5 + 12];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb0_111;
	R6 = R6.L * R0.L (IS);
	R6 >>>= 15;
	JUMP .Llvdb0_111;
.Lboostb0_111:
	R0 = [P5 + 156];
	R6 = R6.L * R0.L (IS);
	R6 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R6;
	IF CC JUMP .Lspb0_111;
	R1 = -R0;
	CC = R6 < R1;
	IF CC JUMP .Lsnb0_111;
	JUMP .Llvdb0_111;
.Lspb0_111:
	R1 = R6 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = R0 + R1;
	JUMP .Llvdb0_111;
.Lsnb0_111:
	R1 = -R6;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = -R0;
	R6 = R6 - R1;
.Llvdb0_111:
	R0 = [P5 + 16];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb1_111;
	R3 = R3.L * R0.L (IS);
	R3 >>>= 15;
	JUMP .Llvdb1_111;
.Lboostb1_111:
	R0 = [P5 + 160];
	R3 = R3.L * R0.L (IS);
	R3 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R3;
	IF CC JUMP .Lspb1_111;
	R1 = -R0;
	CC = R3 < R1;
	IF CC JUMP .Lsnb1_111;
	JUMP .Llvdb1_111;
.Lspb1_111:
	R1 = R3 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = R0 + R1;
	JUMP .Llvdb1_111;
.Lsnb1_111:
	R1 = -R3;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = -R0;
	R3 = R3 - R1;
.Llvdb1_111:
	R0 = 22873 (X); R0 *= R7;
	R1 = 24823 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 21737 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 0] = R2; [P4 + 32] = R2;
	R0 = 11095 (X); R0 *= R7;
	R1 = 12429 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 14287 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 8] = R2; [P4 + 36] = R2;
	R0 = 5400 (X); R0 *= R7;
	R1 = 6050 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 6954 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 16] = R2; [P4 + 40] = R2;
	R0 = 3689 (X); R0 *= R7;
	R1 = 4132 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 4750 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R7 = R0 >>> 14;
.Lme111:
	P3 += 24;
	JUMP.L .Llinemod_out;
.Lrf1_111:
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lef1_111;
	R0 = [P5 + 64];
.Lwf1_111:
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwf1_111;
	JUMP .Lstf1_111;
.Lef1_111:
	R0 = 0;
	[P4 + 20] = R0;
	JUMP .Lstf1_111;
.Lzf1_111:
	R3 = 0;
	JUMP .Ldf1_111;
.Lofff1_111:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldf1_111;
	[P4 + 20] = R3;
	JUMP .Ldf1_111;
.Lrf0_111:
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lef0_111;
	R0 = [P5 + 60];
.Lwf0_111:
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwf0_111;
	JUMP .Lstf0_111;
.Lef0_111:
	R0 = 0;
	[P4 + 16] = R0;
	JUMP .Lstf0_111;
.Lzf0_111:
	R6 = 0;
	JUMP .Ldf0_111;
.Lofff0_111:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldf0_111;
	[P4 + 16] = R6;
	JUMP .Ldf0_111;
.Lmod211:
	LSETUP (.Lmb211, .Lme211) LC0 = P2;
.Lmb211:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzf1_211;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Lofff1_211;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 24] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R3, 7);
	R3 = R3.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lrf1_211;
.Lstf1_211:
	R3 <<= 7;
	[P4 + 12] = R4;
	[P4 + 4] = R2;
.Ldf1_211:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzf0_211;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Lofff0_211;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 20] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lrf0_211;
.Lstf0_211:
	R6 <<= 7;
	[P4 + 8] = R4;
	[P4 + 0] = R2;
.Ldf0_211:
	R0 = [P5 + 212];
	R0 = R3.L * R0.L (IS);
	R1 = 16256 (X);
	R0 >>>= 8;
	R0 = MIN (R0, R1);
	R1 = -16384 (X);
	R0 = MAX (R0, R1);
	R0 >>>= 7;
	R1 = 128 (X);
	R0 = R0 + R1;
	R1 = [P5 + 208];
	R0 = R0.L * R1.L (FU);
	R2 = [P5 + 216];
	R0 >>= 8;
	R0 = R0 + R2;
	R6 = R6.L * R0.L (IS);
	R3 = R3.L * R2.L (IS);
	R6 >>>= 15;
	R3 >>>= 15;
	R0 = [P5 + 12];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb0_211;
	R6 = R6.L * R0.L (IS);
	R6 >>>= 15;
	JUMP .Llvdb0_211;
.Lboostb0_211:
	R0 = [P5 + 156];
	R6 = R6.L * R0.L (IS);
	R6 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R6;
	IF CC JUMP .Lspb0_211;
	R1 = -R0;
	CC = R6 < R1;
	IF CC JUMP .Lsnb0_211;
	JUMP .Llvdb0_211;
.Lspb0_211:
	R1 = R6 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = R0 + R1;
	JUMP .Llvdb0_211;
.Lsnb0_211:
	R1 = -R6;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = -R0;
	R6 = R6 - R1;
.Llvdb0_211:
	R0 = [P5 + 16];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb1_211;
	R3 = R3.L * R0.L (IS);
	R3 >>>= 15;
	JUMP .Llvdb1_211;
.Lboostb1_211:
	R0 = [P5 + 160];
	R3 = R3.L * R0.L (IS);
	R3 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R3;
	IF CC JUMP .Lspb1_211;
	R1 = -R0;
	CC = R3 < R1;
	IF CC JUMP .Lsnb1_211;
	JUMP .Llvdb1_211;
.Lspb1_211:
	R1 = R3 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = R0 + R1;
	JUMP .Llvdb1_211;
.Lsnb1_211:
	R1 = -R3;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = -R0;
	R3 = R3 - R1;
.Llvdb1_211:
	R0 = 22873 (X); R0 *= R7;
	R1 = 24823 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 21737 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 0] = R2; [P4 + 32] = R2;
	R0 = 11095 (X); R0 *= R7;
	R1 = 12429 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 14287 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 8] = R2; [P4 + 36] = R2;
	R0 = 5400 (X); R0 *= R7;
	R1 = 6050 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 6954 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 16] = R2; [P4 + 40] = R2;
	R0 = 3689 (X); R0 *= R7;
	R1 = 4132 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 4750 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R7 = R0 >>> 14;
.Lme211:
	P3 += 24;
	JUMP.L .Llinemod_out;
.Lrf1_211:
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lef1_211;
	R0 = [P5 + 64];
.Lwf1_211:
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwf1_211;
	JUMP .Lstf1_211;
.Lef1_211:
	R0 = 0;
	[P4 + 20] = R0;
	JUMP .Lstf1_211;
.Lzf1_211:
	R3 = 0;
	JUMP .Ldf1_211;
.Lofff1_211:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldf1_211;
	[P4 + 20] = R3;
	JUMP .Ldf1_211;
.Lrf0_211:
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lef0_211;
	R0 = [P5 + 60];
.Lwf0_211:
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwf0_211;
	JUMP .Lstf0_211;
.Lef0_211:
	R0 = 0;
	[P4 + 16] = R0;
	JUMP .Lstf0_211;
.Lzf0_211:
	R6 = 0;
	JUMP .Ldf0_211;
.Lofff0_211:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldf0_211;
	[P4 + 16] = R6;
	JUMP .Ldf0_211;
.Lmod311:
	LSETUP (.Lmb311, .Lme311) LC0 = P2;
.Lmb311:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzf1_311;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Lofff1_311;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 24] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R3, 7);
	R3 = R3.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lrf1_311;
.Lstf1_311:
	R3 <<= 7;
	[P4 + 12] = R4;
	[P4 + 4] = R2;
.Ldf1_311:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzf0_311;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Lofff0_311;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 20] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lrf0_311;
.Lstf0_311:
	R6 <<= 7;
	[P4 + 8] = R4;
	[P4 + 0] = R2;
.Ldf0_311:
	R0 = [P5 + 256];
	CC = R0 == 0;
	IF !CC JUMP .Lsyf311;
.Lsyd311:
	R0 = [P5 + 12];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb0_311;
	R6 = R6.L * R0.L (IS);
	R6 >>>= 15;
	JUMP .Llvdb0_311;
.Lboostb0_311:
	R0 = [P5 + 156];
	R6 = R6.L * R0.L (IS);
	R6 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R6;
	IF CC JUMP .Lspb0_311;
	R1 = -R0;
	CC = R6 < R1;
	IF CC JUMP .Lsnb0_311;
	JUMP .Llvdb0_311;
.Lspb0_311:
	R1 = R6 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = R0 + R1;
	JUMP .Llvdb0_311;
.Lsnb0_311:
	R1 = -R6;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = -R0;
	R6 = R6 - R1;
.Llvdb0_311:
	R0 = [P5 + 16];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb1_311;
	R3 = R3.L * R0.L (IS);
	R3 >>>= 15;
	JUMP .Llvdb1_311;
.Lboostb1_311:
	R0 = [P5 + 160];
	R3 = R3.L * R0.L (IS);
	R3 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R3;
	IF CC JUMP .Lspb1_311;
	R1 = -R0;
	CC = R3 < R1;
	IF CC JUMP .Lsnb1_311;
	JUMP .Llvdb1_311;
.Lspb1_311:
	R1 = R3 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = R0 + R1;
	JUMP .Llvdb1_311;
.Lsnb1_311:
	R1 = -R3;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = -R0;
	R3 = R3 - R1;
.Llvdb1_311:
	R0 = 22873 (X); R0 *= R7;
	R1 = 24823 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 21737 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 0] = R2; [P4 + 32] = R2;
	R0 = 11095 (X); R0 *= R7;
	R1 = 12429 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 14287 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 8] = R2; [P4 + 36] = R2;
	R0 = 5400 (X); R0 *= R7;
	R1 = 6050 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 6954 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 16] = R2; [P4 + 40] = R2;
	R0 = 3689 (X); R0 *= R7;
	R1 = 4132 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 4750 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R7 = R0 >>> 14;
.Lme311:
	P3 += 24;
	JUMP.L .Llinemod_out;
.Lrf1_311:
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lef1_311;
	R1 = R2 - R0;
	R0 = [P5 + 64];
.Lwf1_311:
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwf1_311;
	CC = R2 < R1 (IU);
	R1 = CC;
	[P5 + 256] = R1;
	JUMP .Lstf1_311;
.Lef1_311:
	R0 = 0;
	[P4 + 20] = R0;
	JUMP .Lstf1_311;
.Lzf1_311:
	R3 = 0;
	JUMP .Ldf1_311;
.Lofff1_311:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldf1_311;
	[P4 + 20] = R3;
	JUMP .Ldf1_311;
.Lrf0_311:
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lef0_311;
	R0 = [P5 + 60];
.Lwf0_311:
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwf0_311;
	JUMP .Lstf0_311;
.Lef0_311:
	R0 = 0;
	[P4 + 16] = R0;
	JUMP .Lstf0_311;
.Lzf0_311:
	R6 = 0;
	JUMP .Ldf0_311;
.Lofff0_311:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldf0_311;
	[P4 + 16] = R6;
	JUMP .Ldf0_311;
.Lsyf311:
	R0 = 0;
	[P5 + 256] = R0;
	R0 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lsyd311;
	R0 = [P5 + 220];
	R1 = 0;
	R2 = 1;
	[P4 + 0] = R0;
	[P4 + 8] = R1;
	[P4 + 16] = R2;
	R0 = [P5 + 224];
	[P4 + 144] = R0;
	JUMP .Lsyd311;
.Lmod001:
	LSETUP (.Lmb001, .Lme001) LC0 = P2;
.Lmb001:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzx1_001;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx1_001;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R0 = [P5 + 172];
	R1 = R2 - R0;
	R0 = [P5 + 180];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx1_001;
.Lxfbx1_001:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 12] = R4;
	BITTGL (R3, 7);
	R3 = R3.B (X);
	R3 <<= 7;
	R1 = [P5 + 96];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx1_001;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx1_001;
	R1 = [P5 + 136];
	CC = R1 == 0;
	IF CC JUMP .Lppx1_001;
	R2 = [P5 + 144];
	JUMP .Lstx1_001;
.Lppx1_001:
	R1 = [P5 + 264];
	CC = R1 == 0;
	IF !CC JUMP .Lpzx1_001;
.Lppgx1_001:
	R1 = [P4 + 148];
	R4 = [P5 + 120];
	R5 = [P5 + 128];
	CC = R1 < 0;
	IF CC JUMP .Lppnx1_001;
	R2 = R2 + R0;
.Lppcpx1_001:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx1_001;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx1_001;
.Lppnx1_001:
	R2 = R2 - R0;
.Lppcnx1_001:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx1_001;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx1_001;
.Lppdpx1_001:
	R1 = 1;
	[P4 + 148] = R1;
	JUMP .Lstx1_001;
.Lppdnx1_001:
	R1 = -1;
	[P4 + 148] = R1;
	JUMP .Lstx1_001;
.Lbwdx1_001:
	R2 = R2 - R0;
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx1_001;
	R5 = [P5 + 104];
	R1 = [P5 + 64];
.Lbwx1_001:
	CC = R2 < R5;
	IF !CC JUMP .Lstx1_001;
	R2 = R2 + R1;
	JUMP .Lbwx1_001;
.Lbnlx1_001:
	R5 = [P5 + 112];
	CC = R2 < R5;
	IF !CC JUMP .Lstx1_001;
	R1 = 0;
	[P4 + 20] = R1;
	R2 = R5;
	JUMP .Lstx1_001;
.Lfwdx1_001:
	R2 = R2 + R0;
	R5 = [P5 + 24];
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx1_001;
	R1 = [P5 + 64];
.Lfwx1_001:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1_001;
	R2 = R2 - R1;
	JUMP .Lfwx1_001;
.Lfnlx1_001:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1_001;
	R1 = 0;
	[P4 + 20] = R1;
	JUMP .Lstx1_001;
.Lxfx1_001:
	R0 = [P5 + 196];
	CC = R0 == 0;
	IF CC JUMP .Lxffx1_001;
	R0 = [P5 + 180];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 + R0;
	JUMP .Lxfjx1_001;
.Lxffx1_001:
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 - R0;
.Lxfjx1_001:
	P2 = R0;
	P2 = P1 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R3;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R3 = R3 + R0;
	JUMP .Lxfbx1_001;
.Lpzx1_001:
	R1 = [P5 + 120];
	R1 = R2 - R1;
	R4 = [P5 + 272];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lplx1_001;
	R1 = [P5 + 128];
	R1 = R1 - R2;
	R4 = [P5 + 280];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphx1_001;
	JUMP .Lppgx1_001;
.Lplx1_001:
	R4 = R4 - R1;
	R5 = [P5 + 288];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 120];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgx1_001;
.Lphx1_001:
	R4 = R4 - R1;
	R5 = [P5 + 296];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 128];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgx1_001;
.Lzx1_001:
	R3 = 0;
	JUMP .Ldx1_001;
.Loffx1_001:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx1_001;
	[P4 + 20] = R3;
	JUMP .Ldx1_001;
.Lstx1_001:
	[P4 + 4] = R2;
.Ldx1_001:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzx0_001;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx0_001;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R0 = [P5 + 168];
	R1 = R2 - R0;
	R0 = [P5 + 176];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx0_001;
.Lxfbx0_001:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 8] = R4;
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	R1 = [P5 + 92];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx0_001;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx0_001;
	R1 = [P5 + 132];
	CC = R1 == 0;
	IF CC JUMP .Lppx0_001;
	R2 = [P5 + 140];
	JUMP .Lstx0_001;
.Lppx0_001:
	R1 = [P5 + 260];
	CC = R1 == 0;
	IF !CC JUMP .Lpzx0_001;
.Lppgx0_001:
	R1 = [P4 + 144];
	R4 = [P5 + 116];
	R5 = [P5 + 124];
	CC = R1 < 0;
	IF CC JUMP .Lppnx0_001;
	R2 = R2 + R0;
.Lppcpx0_001:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx0_001;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx0_001;
.Lppnx0_001:
	R2 = R2 - R0;
.Lppcnx0_001:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx0_001;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx0_001;
.Lppdpx0_001:
	R1 = 1;
	[P4 + 144] = R1;
	JUMP .Lstx0_001;
.Lppdnx0_001:
	R1 = -1;
	[P4 + 144] = R1;
	JUMP .Lstx0_001;
.Lbwdx0_001:
	R2 = R2 - R0;
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx0_001;
	R5 = [P5 + 100];
	R1 = [P5 + 60];
.Lbwx0_001:
	CC = R2 < R5;
	IF !CC JUMP .Lstx0_001;
	R2 = R2 + R1;
	JUMP .Lbwx0_001;
.Lbnlx0_001:
	R5 = [P5 + 108];
	CC = R2 < R5;
	IF !CC JUMP .Lstx0_001;
	R1 = 0;
	[P4 + 16] = R1;
	R2 = R5;
	JUMP .Lstx0_001;
.Lfwdx0_001:
	R2 = R2 + R0;
	R5 = [P5 + 20];
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx0_001;
	R1 = [P5 + 60];
.Lfwx0_001:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0_001;
	R2 = R2 - R1;
	JUMP .Lfwx0_001;
.Lfnlx0_001:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0_001;
	R1 = 0;
	[P4 + 16] = R1;
	JUMP .Lstx0_001;
.Lxfx0_001:
	R0 = [P5 + 192];
	CC = R0 == 0;
	IF CC JUMP .Lxffx0_001;
	R0 = [P5 + 176];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 + R0;
	JUMP .Lxfjx0_001;
.Lxffx0_001:
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 - R0;
.Lxfjx0_001:
	P2 = R0;
	P2 = P0 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R6;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R6 = R6 + R0;
	JUMP .Lxfbx0_001;
.Lpzx0_001:
	R1 = [P5 + 116];
	R1 = R2 - R1;
	R4 = [P5 + 268];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lplx0_001;
	R1 = [P5 + 124];
	R1 = R1 - R2;
	R4 = [P5 + 276];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphx0_001;
	JUMP .Lppgx0_001;
.Lplx0_001:
	R4 = R4 - R1;
	R5 = [P5 + 284];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 116];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgx0_001;
.Lphx0_001:
	R4 = R4 - R1;
	R5 = [P5 + 292];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 124];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgx0_001;
.Lzx0_001:
	R6 = 0;
	JUMP .Ldx0_001;
.Loffx0_001:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx0_001;
	[P4 + 16] = R6;
	JUMP .Ldx0_001;
.Lstx0_001:
	[P4 + 0] = R2;
.Ldx0_001:
	R0 = [P5 + 212];
	R0 = R3.L * R0.L (IS);
	R1 = 16256 (X);
	R0 >>>= 8;
	R0 = MIN (R0, R1);
	R1 = -16384 (X);
	R0 = MAX (R0, R1);
	R0 = R6.L * R0.L (IS);
	R0 >>>= 14;
	R1 = [P5 + 208];
	R0 = R0 - R6;
	R0 *= R1;
	R0 >>>= 15;
	R6 = R6 + R0;
	R0 = [P5 + 12];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb0_001;
	R6 = R6.L * R0.L (IS);
	R6 >>>= 15;
	JUMP .Llvdb0_001;
.Lboostb0_001:
	R0 = [P5 + 156];
	R6 = R6.L * R0.L (IS);
	R6 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R6;
	IF CC JUMP .Lspb0_001;
	R1 = -R0;
	CC = R6 < R1;
	IF CC JUMP .Lsnb0_001;
	JUMP .Llvdb0_001;
.Lspb0_001:
	R1 = R6 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = R0 + R1;
	JUMP .Llvdb0_001;
.Lsnb0_001:
	R1 = -R6;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = -R0;
	R6 = R6 - R1;
.Llvdb0_001:
	R0 = [P5 + 16];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb1_001;
	R3 = R3.L * R0.L (IS);
	R3 >>>= 15;
	JUMP .Llvdb1_001;
.Lboostb1_001:
	R0 = [P5 + 160];
	R3 = R3.L * R0.L (IS);
	R3 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R3;
	IF CC JUMP .Lspb1_001;
	R1 = -R0;
	CC = R3 < R1;
	IF CC JUMP .Lsnb1_001;
	JUMP .Llvdb1_001;
.Lspb1_001:
	R1 = R3 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = R0 + R1;
	JUMP .Llvdb1_001;
.Lsnb1_001:
	R1 = -R3;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = -R0;
	R3 = R3 - R1;
.Llvdb1_001:
	R0 = 22873 (X); R0 *= R7;
	R1 = 24823 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 21737 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 0] = R2; [P4 + 32] = R2;
	R0 = 11095 (X); R0 *= R7;
	R1 = 12429 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 14287 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 8] = R2; [P4 + 36] = R2;
	R0 = 5400 (X); R0 *= R7;
	R1 = 6050 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 6954 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 16] = R2; [P4 + 40] = R2;
	R0 = 3689 (X); R0 *= R7;
	R1 = 4132 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 4750 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R7 = R0 >>> 14;
.Lme001:
	P3 += 24;
	JUMP.L .Llinemod_out;
.Lmod101:
	LSETUP (.Lmb101, .Lme101) LC0 = P2;
.Lmb101:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzx1_101;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx1_101;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R0 = [P5 + 172];
	R1 = R2 - R0;
	R0 = [P5 + 180];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx1_101;
.Lxfbx1_101:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 12] = R4;
	BITTGL (R3, 7);
	R3 = R3.B (X);
	R3 <<= 7;
	R1 = [P5 + 96];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx1_101;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx1_101;
	R1 = [P5 + 136];
	CC = R1 == 0;
	IF CC JUMP .Lppx1_101;
	R2 = [P5 + 144];
	JUMP .Lstx1_101;
.Lppx1_101:
	R1 = [P5 + 264];
	CC = R1 == 0;
	IF !CC JUMP .Lpzx1_101;
.Lppgx1_101:
	R1 = [P4 + 148];
	R4 = [P5 + 120];
	R5 = [P5 + 128];
	CC = R1 < 0;
	IF CC JUMP .Lppnx1_101;
	R2 = R2 + R0;
.Lppcpx1_101:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx1_101;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx1_101;
.Lppnx1_101:
	R2 = R2 - R0;
.Lppcnx1_101:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx1_101;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx1_101;
.Lppdpx1_101:
	R1 = 1;
	[P4 + 148] = R1;
	JUMP .Lstx1_101;
.Lppdnx1_101:
	R1 = -1;
	[P4 + 148] = R1;
	JUMP .Lstx1_101;
.Lbwdx1_101:
	R2 = R2 - R0;
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx1_101;
	R5 = [P5 + 104];
	R1 = [P5 + 64];
.Lbwx1_101:
	CC = R2 < R5;
	IF !CC JUMP .Lstx1_101;
	R2 = R2 + R1;
	JUMP .Lbwx1_101;
.Lbnlx1_101:
	R5 = [P5 + 112];
	CC = R2 < R5;
	IF !CC JUMP .Lstx1_101;
	R1 = 0;
	[P4 + 20] = R1;
	R2 = R5;
	JUMP .Lstx1_101;
.Lfwdx1_101:
	R2 = R2 + R0;
	R5 = [P5 + 24];
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx1_101;
	R1 = [P5 + 64];
.Lfwx1_101:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1_101;
	R2 = R2 - R1;
	JUMP .Lfwx1_101;
.Lfnlx1_101:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1_101;
	R1 = 0;
	[P4 + 20] = R1;
	JUMP .Lstx1_101;
.Lxfx1_101:
	R0 = [P5 + 196];
	CC = R0 == 0;
	IF CC JUMP .Lxffx1_101;
	R0 = [P5 + 180];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 + R0;
	JUMP .Lxfjx1_101;
.Lxffx1_101:
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 - R0;
.Lxfjx1_101:
	P2 = R0;
	P2 = P1 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R3;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R3 = R3 + R0;
	JUMP .Lxfbx1_101;
.Lpzx1_101:
	R1 = [P5 + 120];
	R1 = R2 - R1;
	R4 = [P5 + 272];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lplx1_101;
	R1 = [P5 + 128];
	R1 = R1 - R2;
	R4 = [P5 + 280];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphx1_101;
	JUMP .Lppgx1_101;
.Lplx1_101:
	R4 = R4 - R1;
	R5 = [P5 + 288];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 120];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgx1_101;
.Lphx1_101:
	R4 = R4 - R1;
	R5 = [P5 + 296];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 128];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgx1_101;
.Lzx1_101:
	R3 = 0;
	JUMP .Ldx1_101;
.Loffx1_101:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx1_101;
	[P4 + 20] = R3;
	JUMP .Ldx1_101;
.Lstx1_101:
	[P4 + 4] = R2;
.Ldx1_101:
	R0 = [P5 + 212];
	R0 = R3.L * R0.L (IS);
	R1 = 16256 (X);
	R0 >>>= 8;
	R0 = MIN (R0, R1);
	R1 = -16384 (X);
	R0 = MAX (R0, R1);
	R1 = [P5 + 236];
	R1 = R1.L * R0.L (IS);
	R0 = [P5 + 28];
	R1 >>>= 2;
	R0 = R0 + R1;
	R1 = 0;
	R0 = MAX (R0, R1);
	[P5 + 240] = R0;
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzx0_101;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx0_101;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 240];
	R6 = B[P2] (Z);
	R0 = [P5 + 168];
	R1 = R2 - R0;
	R0 = [P5 + 176];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx0_101;
.Lxfbx0_101:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 8] = R4;
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	R1 = [P5 + 92];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx0_101;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx0_101;
	R1 = [P5 + 132];
	CC = R1 == 0;
	IF CC JUMP .Lppx0_101;
	R2 = [P5 + 140];
	JUMP .Lstx0_101;
.Lppx0_101:
	R1 = [P5 + 260];
	CC = R1 == 0;
	IF !CC JUMP .Lpzx0_101;
.Lppgx0_101:
	R1 = [P4 + 144];
	R4 = [P5 + 116];
	R5 = [P5 + 124];
	CC = R1 < 0;
	IF CC JUMP .Lppnx0_101;
	R2 = R2 + R0;
.Lppcpx0_101:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx0_101;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx0_101;
.Lppnx0_101:
	R2 = R2 - R0;
.Lppcnx0_101:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx0_101;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx0_101;
.Lppdpx0_101:
	R1 = 1;
	[P4 + 144] = R1;
	JUMP .Lstx0_101;
.Lppdnx0_101:
	R1 = -1;
	[P4 + 144] = R1;
	JUMP .Lstx0_101;
.Lbwdx0_101:
	R2 = R2 - R0;
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx0_101;
	R5 = [P5 + 100];
	R1 = [P5 + 60];
.Lbwx0_101:
	CC = R2 < R5;
	IF !CC JUMP .Lstx0_101;
	R2 = R2 + R1;
	JUMP .Lbwx0_101;
.Lbnlx0_101:
	R5 = [P5 + 108];
	CC = R2 < R5;
	IF !CC JUMP .Lstx0_101;
	R1 = 0;
	[P4 + 16] = R1;
	R2 = R5;
	JUMP .Lstx0_101;
.Lfwdx0_101:
	R2 = R2 + R0;
	R5 = [P5 + 20];
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx0_101;
	R1 = [P5 + 60];
.Lfwx0_101:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0_101;
	R2 = R2 - R1;
	JUMP .Lfwx0_101;
.Lfnlx0_101:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0_101;
	R1 = 0;
	[P4 + 16] = R1;
	JUMP .Lstx0_101;
.Lxfx0_101:
	R0 = [P5 + 192];
	CC = R0 == 0;
	IF CC JUMP .Lxffx0_101;
	R0 = [P5 + 176];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 + R0;
	JUMP .Lxfjx0_101;
.Lxffx0_101:
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 - R0;
.Lxfjx0_101:
	P2 = R0;
	P2 = P0 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R6;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R6 = R6 + R0;
	JUMP .Lxfbx0_101;
.Lpzx0_101:
	R1 = [P5 + 116];
	R1 = R2 - R1;
	R4 = [P5 + 268];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lplx0_101;
	R1 = [P5 + 124];
	R1 = R1 - R2;
	R4 = [P5 + 276];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphx0_101;
	JUMP .Lppgx0_101;
.Lplx0_101:
	R4 = R4 - R1;
	R5 = [P5 + 284];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 116];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgx0_101;
.Lphx0_101:
	R4 = R4 - R1;
	R5 = [P5 + 292];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 124];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgx0_101;
.Lzx0_101:
	R6 = 0;
	JUMP .Ldx0_101;
.Loffx0_101:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx0_101;
	[P4 + 16] = R6;
	JUMP .Ldx0_101;
.Lstx0_101:
	[P4 + 0] = R2;
.Ldx0_101:
	R0 = [P5 + 12];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb0_101;
	R6 = R6.L * R0.L (IS);
	R6 >>>= 15;
	JUMP .Llvdb0_101;
.Lboostb0_101:
	R0 = [P5 + 156];
	R6 = R6.L * R0.L (IS);
	R6 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R6;
	IF CC JUMP .Lspb0_101;
	R1 = -R0;
	CC = R6 < R1;
	IF CC JUMP .Lsnb0_101;
	JUMP .Llvdb0_101;
.Lspb0_101:
	R1 = R6 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = R0 + R1;
	JUMP .Llvdb0_101;
.Lsnb0_101:
	R1 = -R6;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = -R0;
	R6 = R6 - R1;
.Llvdb0_101:
	R0 = [P5 + 16];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb1_101;
	R3 = R3.L * R0.L (IS);
	R3 >>>= 15;
	JUMP .Llvdb1_101;
.Lboostb1_101:
	R0 = [P5 + 160];
	R3 = R3.L * R0.L (IS);
	R3 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R3;
	IF CC JUMP .Lspb1_101;
	R1 = -R0;
	CC = R3 < R1;
	IF CC JUMP .Lsnb1_101;
	JUMP .Llvdb1_101;
.Lspb1_101:
	R1 = R3 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = R0 + R1;
	JUMP .Llvdb1_101;
.Lsnb1_101:
	R1 = -R3;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = -R0;
	R3 = R3 - R1;
.Llvdb1_101:
	R0 = 22873 (X); R0 *= R7;
	R1 = 24823 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 21737 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 0] = R2; [P4 + 32] = R2;
	R0 = 11095 (X); R0 *= R7;
	R1 = 12429 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 14287 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 8] = R2; [P4 + 36] = R2;
	R0 = 5400 (X); R0 *= R7;
	R1 = 6050 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 6954 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 16] = R2; [P4 + 40] = R2;
	R0 = 3689 (X); R0 *= R7;
	R1 = 4132 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 4750 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R7 = R0 >>> 14;
.Lme101:
	P3 += 24;
	JUMP.L .Llinemod_out;
.Lmod201:
	LSETUP (.Lmb201, .Lme201) LC0 = P2;
.Lmb201:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzx1_201;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx1_201;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R0 = [P5 + 172];
	R1 = R2 - R0;
	R0 = [P5 + 180];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx1_201;
.Lxfbx1_201:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 12] = R4;
	BITTGL (R3, 7);
	R3 = R3.B (X);
	R3 <<= 7;
	R1 = [P5 + 96];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx1_201;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx1_201;
	R1 = [P5 + 136];
	CC = R1 == 0;
	IF CC JUMP .Lppx1_201;
	R2 = [P5 + 144];
	JUMP .Lstx1_201;
.Lppx1_201:
	R1 = [P5 + 264];
	CC = R1 == 0;
	IF !CC JUMP .Lpzx1_201;
.Lppgx1_201:
	R1 = [P4 + 148];
	R4 = [P5 + 120];
	R5 = [P5 + 128];
	CC = R1 < 0;
	IF CC JUMP .Lppnx1_201;
	R2 = R2 + R0;
.Lppcpx1_201:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx1_201;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx1_201;
.Lppnx1_201:
	R2 = R2 - R0;
.Lppcnx1_201:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx1_201;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx1_201;
.Lppdpx1_201:
	R1 = 1;
	[P4 + 148] = R1;
	JUMP .Lstx1_201;
.Lppdnx1_201:
	R1 = -1;
	[P4 + 148] = R1;
	JUMP .Lstx1_201;
.Lbwdx1_201:
	R2 = R2 - R0;
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx1_201;
	R5 = [P5 + 104];
	R1 = [P5 + 64];
.Lbwx1_201:
	CC = R2 < R5;
	IF !CC JUMP .Lstx1_201;
	R2 = R2 + R1;
	JUMP .Lbwx1_201;
.Lbnlx1_201:
	R5 = [P5 + 112];
	CC = R2 < R5;
	IF !CC JUMP .Lstx1_201;
	R1 = 0;
	[P4 + 20] = R1;
	R2 = R5;
	JUMP .Lstx1_201;
.Lfwdx1_201:
	R2 = R2 + R0;
	R5 = [P5 + 24];
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx1_201;
	R1 = [P5 + 64];
.Lfwx1_201:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1_201;
	R2 = R2 - R1;
	JUMP .Lfwx1_201;
.Lfnlx1_201:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1_201;
	R1 = 0;
	[P4 + 20] = R1;
	JUMP .Lstx1_201;
.Lxfx1_201:
	R0 = [P5 + 196];
	CC = R0 == 0;
	IF CC JUMP .Lxffx1_201;
	R0 = [P5 + 180];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 + R0;
	JUMP .Lxfjx1_201;
.Lxffx1_201:
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 - R0;
.Lxfjx1_201:
	P2 = R0;
	P2 = P1 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R3;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R3 = R3 + R0;
	JUMP .Lxfbx1_201;
.Lpzx1_201:
	R1 = [P5 + 120];
	R1 = R2 - R1;
	R4 = [P5 + 272];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lplx1_201;
	R1 = [P5 + 128];
	R1 = R1 - R2;
	R4 = [P5 + 280];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphx1_201;
	JUMP .Lppgx1_201;
.Lplx1_201:
	R4 = R4 - R1;
	R5 = [P5 + 288];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 120];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgx1_201;
.Lphx1_201:
	R4 = R4 - R1;
	R5 = [P5 + 296];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 128];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgx1_201;
.Lzx1_201:
	R3 = 0;
	JUMP .Ldx1_201;
.Loffx1_201:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx1_201;
	[P4 + 20] = R3;
	JUMP .Ldx1_201;
.Lstx1_201:
	[P4 + 4] = R2;
.Ldx1_201:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzx0_201;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx0_201;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R0 = [P5 + 168];
	R1 = R2 - R0;
	R0 = [P5 + 176];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx0_201;
.Lxfbx0_201:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 8] = R4;
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	R1 = [P5 + 92];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx0_201;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx0_201;
	R1 = [P5 + 132];
	CC = R1 == 0;
	IF CC JUMP .Lppx0_201;
	R2 = [P5 + 140];
	JUMP .Lstx0_201;
.Lppx0_201:
	R1 = [P5 + 260];
	CC = R1 == 0;
	IF !CC JUMP .Lpzx0_201;
.Lppgx0_201:
	R1 = [P4 + 144];
	R4 = [P5 + 116];
	R5 = [P5 + 124];
	CC = R1 < 0;
	IF CC JUMP .Lppnx0_201;
	R2 = R2 + R0;
.Lppcpx0_201:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx0_201;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx0_201;
.Lppnx0_201:
	R2 = R2 - R0;
.Lppcnx0_201:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx0_201;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx0_201;
.Lppdpx0_201:
	R1 = 1;
	[P4 + 144] = R1;
	JUMP .Lstx0_201;
.Lppdnx0_201:
	R1 = -1;
	[P4 + 144] = R1;
	JUMP .Lstx0_201;
.Lbwdx0_201:
	R2 = R2 - R0;
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx0_201;
	R5 = [P5 + 100];
	R1 = [P5 + 60];
.Lbwx0_201:
	CC = R2 < R5;
	IF !CC JUMP .Lstx0_201;
	R2 = R2 + R1;
	JUMP .Lbwx0_201;
.Lbnlx0_201:
	R5 = [P5 + 108];
	CC = R2 < R5;
	IF !CC JUMP .Lstx0_201;
	R1 = 0;
	[P4 + 16] = R1;
	R2 = R5;
	JUMP .Lstx0_201;
.Lfwdx0_201:
	R2 = R2 + R0;
	R5 = [P5 + 20];
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx0_201;
	R1 = [P5 + 60];
.Lfwx0_201:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0_201;
	R2 = R2 - R1;
	JUMP .Lfwx0_201;
.Lfnlx0_201:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0_201;
	R1 = 0;
	[P4 + 16] = R1;
	JUMP .Lstx0_201;
.Lxfx0_201:
	R0 = [P5 + 192];
	CC = R0 == 0;
	IF CC JUMP .Lxffx0_201;
	R0 = [P5 + 176];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 + R0;
	JUMP .Lxfjx0_201;
.Lxffx0_201:
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 - R0;
.Lxfjx0_201:
	P2 = R0;
	P2 = P0 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R6;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R6 = R6 + R0;
	JUMP .Lxfbx0_201;
.Lpzx0_201:
	R1 = [P5 + 116];
	R1 = R2 - R1;
	R4 = [P5 + 268];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lplx0_201;
	R1 = [P5 + 124];
	R1 = R1 - R2;
	R4 = [P5 + 276];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphx0_201;
	JUMP .Lppgx0_201;
.Lplx0_201:
	R4 = R4 - R1;
	R5 = [P5 + 284];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 116];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgx0_201;
.Lphx0_201:
	R4 = R4 - R1;
	R5 = [P5 + 292];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 124];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgx0_201;
.Lzx0_201:
	R6 = 0;
	JUMP .Ldx0_201;
.Loffx0_201:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx0_201;
	[P4 + 16] = R6;
	JUMP .Ldx0_201;
.Lstx0_201:
	[P4 + 0] = R2;
.Ldx0_201:
	R0 = [P5 + 212];
	R0 = R3.L * R0.L (IS);
	R1 = 16256 (X);
	R0 >>>= 8;
	R0 = MIN (R0, R1);
	R1 = -16384 (X);
	R0 = MAX (R0, R1);
	R0 >>>= 7;
	R1 = 128 (X);
	R0 = R0 + R1;
	R1 = [P5 + 208];
	R0 = R0.L * R1.L (FU);
	R2 = [P5 + 216];
	R0 >>= 8;
	R0 = R0 + R2;
	R6 = R6.L * R0.L (IS);
	R3 = R3.L * R2.L (IS);
	R6 >>>= 15;
	R3 >>>= 15;
	R0 = [P5 + 12];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb0_201;
	R6 = R6.L * R0.L (IS);
	R6 >>>= 15;
	JUMP .Llvdb0_201;
.Lboostb0_201:
	R0 = [P5 + 156];
	R6 = R6.L * R0.L (IS);
	R6 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R6;
	IF CC JUMP .Lspb0_201;
	R1 = -R0;
	CC = R6 < R1;
	IF CC JUMP .Lsnb0_201;
	JUMP .Llvdb0_201;
.Lspb0_201:
	R1 = R6 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = R0 + R1;
	JUMP .Llvdb0_201;
.Lsnb0_201:
	R1 = -R6;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = -R0;
	R6 = R6 - R1;
.Llvdb0_201:
	R0 = [P5 + 16];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb1_201;
	R3 = R3.L * R0.L (IS);
	R3 >>>= 15;
	JUMP .Llvdb1_201;
.Lboostb1_201:
	R0 = [P5 + 160];
	R3 = R3.L * R0.L (IS);
	R3 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R3;
	IF CC JUMP .Lspb1_201;
	R1 = -R0;
	CC = R3 < R1;
	IF CC JUMP .Lsnb1_201;
	JUMP .Llvdb1_201;
.Lspb1_201:
	R1 = R3 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = R0 + R1;
	JUMP .Llvdb1_201;
.Lsnb1_201:
	R1 = -R3;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = -R0;
	R3 = R3 - R1;
.Llvdb1_201:
	R0 = 22873 (X); R0 *= R7;
	R1 = 24823 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 21737 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 0] = R2; [P4 + 32] = R2;
	R0 = 11095 (X); R0 *= R7;
	R1 = 12429 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 14287 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 8] = R2; [P4 + 36] = R2;
	R0 = 5400 (X); R0 *= R7;
	R1 = 6050 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 6954 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 16] = R2; [P4 + 40] = R2;
	R0 = 3689 (X); R0 *= R7;
	R1 = 4132 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 4750 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R7 = R0 >>> 14;
.Lme201:
	P3 += 24;
	JUMP.L .Llinemod_out;
.Lmod301:
	LSETUP (.Lmb301, .Lme301) LC0 = P2;
.Lmb301:
	R0 = [P4 + 4];
	R1 = [P4 + 148];
	R2 = [P4 + 20];
	[P5 + 244] = R0;
	[P5 + 248] = R1;
	[P5 + 252] = R2;
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzx1_301;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx1_301;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R0 = [P5 + 172];
	R1 = R2 - R0;
	R0 = [P5 + 180];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx1_301;
.Lxfbx1_301:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 12] = R4;
	BITTGL (R3, 7);
	R3 = R3.B (X);
	R3 <<= 7;
	R1 = [P5 + 96];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx1_301;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx1_301;
	R1 = [P5 + 136];
	CC = R1 == 0;
	IF CC JUMP .Lppx1_301;
	R2 = [P5 + 144];
	JUMP .Lstx1_301;
.Lppx1_301:
	R1 = [P5 + 264];
	CC = R1 == 0;
	IF !CC JUMP .Lpzx1_301;
.Lppgx1_301:
	R1 = [P4 + 148];
	R4 = [P5 + 120];
	R5 = [P5 + 128];
	CC = R1 < 0;
	IF CC JUMP .Lppnx1_301;
	R2 = R2 + R0;
.Lppcpx1_301:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx1_301;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx1_301;
.Lppnx1_301:
	R2 = R2 - R0;
.Lppcnx1_301:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx1_301;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx1_301;
.Lppdpx1_301:
	R1 = 1;
	[P4 + 148] = R1;
	JUMP .Lstx1_301;
.Lppdnx1_301:
	R1 = -1;
	[P4 + 148] = R1;
	JUMP .Lstx1_301;
.Lbwdx1_301:
	R2 = R2 - R0;
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx1_301;
	R5 = [P5 + 104];
	R1 = [P5 + 64];
.Lbwx1_301:
	CC = R2 < R5;
	IF !CC JUMP .Lstx1_301;
	R2 = R2 + R1;
	JUMP .Lbwx1_301;
.Lbnlx1_301:
	R5 = [P5 + 112];
	CC = R2 < R5;
	IF !CC JUMP .Lstx1_301;
	R1 = 0;
	[P4 + 20] = R1;
	R2 = R5;
	JUMP .Lstx1_301;
.Lfwdx1_301:
	R2 = R2 + R0;
	R5 = [P5 + 24];
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx1_301;
	R1 = [P5 + 64];
.Lfwx1_301:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1_301;
	R2 = R2 - R1;
	JUMP .Lfwx1_301;
.Lfnlx1_301:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx1_301;
	R1 = 0;
	[P4 + 20] = R1;
	JUMP .Lstx1_301;
.Lxfx1_301:
	R0 = [P5 + 196];
	CC = R0 == 0;
	IF CC JUMP .Lxffx1_301;
	R0 = [P5 + 180];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 + R0;
	JUMP .Lxfjx1_301;
.Lxffx1_301:
	R0 = [P5 + 188];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 64];
	R0 = R2 - R0;
.Lxfjx1_301:
	P2 = R0;
	P2 = P1 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R3;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R3 = R3 + R0;
	JUMP .Lxfbx1_301;
.Lpzx1_301:
	R1 = [P5 + 120];
	R1 = R2 - R1;
	R4 = [P5 + 272];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lplx1_301;
	R1 = [P5 + 128];
	R1 = R1 - R2;
	R4 = [P5 + 280];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphx1_301;
	JUMP .Lppgx1_301;
.Lplx1_301:
	R4 = R4 - R1;
	R5 = [P5 + 288];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 120];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgx1_301;
.Lphx1_301:
	R4 = R4 - R1;
	R5 = [P5 + 296];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 128];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P1 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R3 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R3 = R1 << 7;
	JUMP .Lppgx1_301;
.Lzx1_301:
	R3 = 0;
	JUMP .Ldx1_301;
.Loffx1_301:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx1_301;
	[P4 + 20] = R3;
	JUMP .Ldx1_301;
.Lstx1_301:
	[P4 + 4] = R2;
.Ldx1_301:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzx0_301;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Loffx0_301;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R0 = [P5 + 168];
	R1 = R2 - R0;
	R0 = [P5 + 176];
	CC = R1 < R0 (IU);
	IF CC JUMP .Lxfx0_301;
.Lxfbx0_301:
	R4 = R4 + R5;
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	[P4 + 8] = R4;
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	R1 = [P5 + 92];
	CC = R1 == 0;
	IF CC JUMP .Lfwdx0_301;
	CC = R1 == 1;
	IF CC JUMP .Lbwdx0_301;
	R1 = [P5 + 132];
	CC = R1 == 0;
	IF CC JUMP .Lppx0_301;
	R2 = [P5 + 140];
	JUMP .Lstx0_301;
.Lppx0_301:
	R1 = [P5 + 260];
	CC = R1 == 0;
	IF !CC JUMP .Lpzx0_301;
.Lppgx0_301:
	R1 = [P4 + 144];
	R4 = [P5 + 116];
	R5 = [P5 + 124];
	CC = R1 < 0;
	IF CC JUMP .Lppnx0_301;
	R2 = R2 + R0;
.Lppcpx0_301:
	CC = R5 < R2;
	IF !CC JUMP .Lppdpx0_301;
	R1 = R5 + R5;
	R2 = R1 - R2;
	JUMP .Lppcnx0_301;
.Lppnx0_301:
	R2 = R2 - R0;
.Lppcnx0_301:
	CC = R2 < R4;
	IF !CC JUMP .Lppdnx0_301;
	R1 = R4 + R4;
	R2 = R1 - R2;
	JUMP .Lppcpx0_301;
.Lppdpx0_301:
	R1 = 1;
	[P4 + 144] = R1;
	JUMP .Lstx0_301;
.Lppdnx0_301:
	R1 = -1;
	[P4 + 144] = R1;
	JUMP .Lstx0_301;
.Lbwdx0_301:
	R2 = R2 - R0;
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lbnlx0_301;
	R5 = [P5 + 100];
	R1 = [P5 + 60];
.Lbwx0_301:
	CC = R2 < R5;
	IF !CC JUMP .Lstx0_301;
	R2 = R2 + R1;
	JUMP .Lbwx0_301;
.Lbnlx0_301:
	R5 = [P5 + 108];
	CC = R2 < R5;
	IF !CC JUMP .Lstx0_301;
	R1 = 0;
	[P4 + 16] = R1;
	R2 = R5;
	JUMP .Lstx0_301;
.Lfwdx0_301:
	R2 = R2 + R0;
	R5 = [P5 + 20];
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lfnlx0_301;
	R1 = [P5 + 60];
.Lfwx0_301:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0_301;
	R2 = R2 - R1;
	JUMP .Lfwx0_301;
.Lfnlx0_301:
	CC = R2 < R5 (IU);
	IF CC JUMP .Lstx0_301;
	R1 = 0;
	[P4 + 16] = R1;
	JUMP .Lstx0_301;
.Lxfx0_301:
	R0 = [P5 + 192];
	CC = R0 == 0;
	IF CC JUMP .Lxffx0_301;
	R0 = [P5 + 176];
	R0 += -1;
	R1 = R0 - R1;
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 + R0;
	JUMP .Lxfjx0_301;
.Lxffx0_301:
	R0 = [P5 + 184];
	R1 *= R0;
	R1 >>= 8;
	R0 = [P5 + 60];
	R0 = R2 - R0;
.Lxfjx0_301:
	P2 = R0;
	P2 = P0 + P2;
	R0 = B[P2] (Z);
	R0 = R0 - R6;
	R0 = R0.L * R1.L (IS);
	R0 >>>= 15;
	R6 = R6 + R0;
	JUMP .Lxfbx0_301;
.Lpzx0_301:
	R1 = [P5 + 116];
	R1 = R2 - R1;
	R4 = [P5 + 268];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lplx0_301;
	R1 = [P5 + 124];
	R1 = R1 - R2;
	R4 = [P5 + 276];
	CC = R1 < R4 (IU);
	IF CC JUMP .Lphx0_301;
	JUMP .Lppgx0_301;
.Lplx0_301:
	R4 = R4 - R1;
	R5 = [P5 + 284];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 116];
	R5 = R5 - R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgx0_301;
.Lphx0_301:
	R4 = R4 - R1;
	R5 = [P5 + 292];
	R4 *= R5;
	R4 >>= 10;
	R5 = [P5 + 124];
	R5 = R5 + R1;
	P2 = R5;
	P2 = P0 + P2;
	R5 = B[P2] (Z);
	BITTGL (R5, 7);
	R5 = R5.B (X);
	R1 = R6 >>> 7;
	R5 = R5 - R1;
	R5 = R5.L * R4.L (IS);
	R5 >>>= 15;
	R1 = R1 + R5;
	R6 = R1 << 7;
	JUMP .Lppgx0_301;
.Lzx0_301:
	R6 = 0;
	JUMP .Ldx0_301;
.Loffx0_301:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldx0_301;
	[P4 + 16] = R6;
	JUMP .Ldx0_301;
.Lstx0_301:
	[P4 + 0] = R2;
.Ldx0_301:
	R1 = [P4 + 4];
	R2 = [P5 + 244];
	CC = R1 < R2 (IU);
	R4 = CC;
	CC = R2 < R1 (IU);
	R5 = CC;
	R1 = [P5 + 96];
	CC = R1 == 1;
	IF CC R4 = R5;
	R5 = [P4 + 148];
	R2 = [P5 + 248];
	CC = R5 == R2;
	CC = !CC;
	R5 = CC;
	R2 = 2;
	CC = R1 == R2;
	IF CC R4 = R5;
	R0 = [P5 + 252];
	CC = R0 == 0;
	IF CC R4 = R0;
	CC = R4 == 0;
	IF !CC JUMP .Lsyr301;
.Lsyd301:
	R0 = [P5 + 12];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb0_301;
	R6 = R6.L * R0.L (IS);
	R6 >>>= 15;
	JUMP .Llvdb0_301;
.Lboostb0_301:
	R0 = [P5 + 156];
	R6 = R6.L * R0.L (IS);
	R6 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R6;
	IF CC JUMP .Lspb0_301;
	R1 = -R0;
	CC = R6 < R1;
	IF CC JUMP .Lsnb0_301;
	JUMP .Llvdb0_301;
.Lspb0_301:
	R1 = R6 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = R0 + R1;
	JUMP .Llvdb0_301;
.Lsnb0_301:
	R1 = -R6;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = -R0;
	R6 = R6 - R1;
.Llvdb0_301:
	R0 = [P5 + 16];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb1_301;
	R3 = R3.L * R0.L (IS);
	R3 >>>= 15;
	JUMP .Llvdb1_301;
.Lboostb1_301:
	R0 = [P5 + 160];
	R3 = R3.L * R0.L (IS);
	R3 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R3;
	IF CC JUMP .Lspb1_301;
	R1 = -R0;
	CC = R3 < R1;
	IF CC JUMP .Lsnb1_301;
	JUMP .Llvdb1_301;
.Lspb1_301:
	R1 = R3 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = R0 + R1;
	JUMP .Llvdb1_301;
.Lsnb1_301:
	R1 = -R3;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = -R0;
	R3 = R3 - R1;
.Llvdb1_301:
	R0 = 22873 (X); R0 *= R7;
	R1 = 24823 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 21737 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 0] = R2; [P4 + 32] = R2;
	R0 = 11095 (X); R0 *= R7;
	R1 = 12429 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 14287 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 8] = R2; [P4 + 36] = R2;
	R0 = 5400 (X); R0 *= R7;
	R1 = 6050 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 6954 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 16] = R2; [P4 + 40] = R2;
	R0 = 3689 (X); R0 *= R7;
	R1 = 4132 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 4750 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R7 = R0 >>> 14;
.Lme301:
	P3 += 24;
	JUMP.L .Llinemod_out;
.Lsyr301:
	R0 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lsyd301;
	R0 = [P5 + 220];
	R1 = 0;
	R2 = 1;
	[P4 + 0] = R0;
	[P4 + 8] = R1;
	[P4 + 16] = R2;
	R0 = [P5 + 224];
	[P4 + 144] = R0;
	JUMP .Lsyd301;
.Llinemod_out:
	[P4 + 24] = R7;
.Llinemod_end:
	L0 = 0;
	(R7:4, P5:3) = [SP++];
	RTS;
	.size _il_line_mod, .-_il_line_mod

	.align 4
	.global _il_line_bf
	.type _il_line_bf, STT_FUNC
_il_line_bf:
	[--SP] = (R7:4, P5:3);
	P5 = R0;
	P4 = [P5 + 0];
	P3 = [P5 + 4];
	P0 = [P5 + 44];
	P1 = [P5 + 48];
	R0 = [P5 + 8]; CC = R0 <= 0;
	IF !CC JUMP .Llinebf_go;
	JUMP.L .Llinebf_end;
.Llinebf_go:
	P2 = R0;
	R7 = [P4 + 24];
	LSETUP (.Llbbf, .Llebf) LC0 = P2;
.Llbbf:
	R0 = [P4 + 16];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lzf0_bf;
	R2 = [P4 + 0];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Lofff0_bf;
	P2 = R2;
	P2 = P0 + P2;
	R4 = [P4 + 8];
	R5 = [P5 + 28];
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 20] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lrf0_bf;
.Lstf0_bf:
	R6 <<= 7;
	[P4 + 8] = R4;
	[P4 + 0] = R2;
.Ldf0_bf:
	R0 = [P4 + 20];
	R1 = [P5 + 40];
	CC = R0 == 0;
	IF CC JUMP .Lzf1_bf;
	R2 = [P4 + 4];
	CC = R2 < R1 (IU);
	IF !CC JUMP .Lofff1_bf;
	P2 = R2;
	P2 = P1 + P2;
	R4 = [P4 + 12];
	R5 = [P5 + 32];
	R3 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [P5 + 24] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0 (NS);
	R4 = R4.L (Z);
	BITTGL (R3, 7);
	R3 = R3.B (X);
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lrf1_bf;
.Lstf1_bf:
	R3 <<= 7;
	[P4 + 12] = R4;
	[P4 + 4] = R2;
.Ldf1_bf:
	R0 = [P5 + 12];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb0_bf;
	R6 = R6.L * R0.L (IS);
	R6 >>>= 15;
	JUMP .Llvdb0_bf;
.Lboostb0_bf:
	R0 = [P5 + 156];
	R6 = R6.L * R0.L (IS);
	R6 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R6;
	IF CC JUMP .Lspb0_bf;
	R1 = -R0;
	CC = R6 < R1;
	IF CC JUMP .Lsnb0_bf;
	JUMP .Llvdb0_bf;
.Lspb0_bf:
	R1 = R6 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = R0 + R1;
	JUMP .Llvdb0_bf;
.Lsnb0_bf:
	R1 = -R6;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R6 = -R0;
	R6 = R6 - R1;
.Llvdb0_bf:
	R0 = [P5 + 16];
	R1 = 32767 (X);
	CC = R1 < R0;
	IF CC JUMP .Lboostb1_bf;
	R3 = R3.L * R0.L (IS);
	R3 >>>= 15;
	JUMP .Llvdb1_bf;
.Lboostb1_bf:
	R0 = [P5 + 160];
	R3 = R3.L * R0.L (IS);
	R3 >>>= 11;
	R0 = 24576 (X);
	CC = R0 < R3;
	IF CC JUMP .Lspb1_bf;
	R1 = -R0;
	CC = R3 < R1;
	IF CC JUMP .Lsnb1_bf;
	JUMP .Llvdb1_bf;
.Lspb1_bf:
	R1 = R3 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = R0 + R1;
	JUMP .Llvdb1_bf;
.Lsnb1_bf:
	R1 = -R3;
	R1 = R1 - R0;
	R1 <<= 8;
	R4.H = 0x00FF; R4.L = 0xFFFF;
	R1 = MIN (R1, R4);
	R4 = -R4;
	R1 = MAX (R1, R4);
	R2 = R1 >>> 15;
	R2 <<= 1;
	R4 = [P5 + 164];
	R2 = R2 + R4;
	P2 = R2;
	R5 = R1 << 17;
	R5 >>= 17;
	R2 = W[P2] (X);
	R4 = W[P2 + 2] (X);
	R4 = R4 - R2;
	R4 = R4.L * R5.L (IS);
	R4 >>>= 7;
	R2 <<= 8;
	R1 = R2 + R4;
	R1 >>>= 8;
	R0 = 24576 (X);
	R3 = -R0;
	R3 = R3 - R1;
.Llvdb1_bf:
	R0 = 22873 (X); R0 *= R7;
	R1 = 24823 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 21737 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 0] = R2; [P4 + 32] = R2;
	R0 = 11095 (X); R0 *= R7;
	R1 = 12429 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 14287 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 8] = R2; [P4 + 36] = R2;
	R0 = 5400 (X); R0 *= R7;
	R1 = 6050 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 6954 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R2 = R0 >>> 14;
	[P3 + 16] = R2; [P4 + 40] = R2;
	R0 = 3689 (X); R0 *= R7;
	R1 = 4132 (X); R1 *= R6; R0 = R0 + R1;
	R1 = 4750 (X); R1 *= R3;
	R4 = R0 & R1; R5 = 1 (X); R4 = R4 & R5;
	R0 >>>= 1; R1 >>>= 1; R0 = R0 + R1; R0 = R0 + R4;
	R7 = R0 >>> 14;
.Llebf:
	P3 += 24;
	[P4 + 24] = R7;
.Llinebf_end:
	(R7:4, P5:3) = [SP++];
	RTS;
.Lrf0_bf:
	R1 = [P5 + 52];
	CC = R1 == 0;
	IF CC JUMP .Lef0_bf;
	R0 = [P5 + 60];
.Lwf0_bf:
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwf0_bf;
	JUMP .Lstf0_bf;
.Lef0_bf:
	R0 = 0;
	[P4 + 16] = R0;
	JUMP .Lstf0_bf;
.Lzf0_bf:
	R6 = 0;
	JUMP .Ldf0_bf;
.Lofff0_bf:
	R6 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldf0_bf;
	[P4 + 16] = R6;
	JUMP .Ldf0_bf;
.Lrf1_bf:
	R1 = [P5 + 56];
	CC = R1 == 0;
	IF CC JUMP .Lef1_bf;
	R0 = [P5 + 64];
.Lwf1_bf:
	R2 = R2 - R0;
	CC = R2 < R5 (IU);
	IF !CC JUMP .Lwf1_bf;
	JUMP .Lstf1_bf;
.Lef1_bf:
	R0 = 0;
	[P4 + 20] = R0;
	JUMP .Lstf1_bf;
.Lzf1_bf:
	R3 = 0;
	JUMP .Ldf1_bf;
.Lofff1_bf:
	R3 = 0;
	CC = R1 == 0;
	IF CC JUMP .Ldf1_bf;
	[P4 + 20] = R3;
	JUMP .Ldf1_bf;
	.size _il_line_bf, .-_il_line_bf
	.popsection
)IL");
#endif
