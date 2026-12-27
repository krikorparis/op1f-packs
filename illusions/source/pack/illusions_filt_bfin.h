// illusions_filt_bfin.h (v0.50): written by opt/asm/gen_filt50.py, do not edit by hand. The sound's loops by hand in Blackfin
// assembly, bit for bit the C of illusions_dsp.h: il_filt_m (the filter G, the coupling C182 and the output), the voice line in
// passes (il_osc_m, il_node_m, il_lvl_m, il_nodeb_m, il_ring_m, il_am_m, il_fm_m; before v0.50: il_line_m / _x / _b / _bf / _mod),
// il_fade_m (a Drop's fade, from IllusionsDrums), il_width_m, il_out_m, il_udiv_m; and for the page il_minmax_m, il_col_m,
// il_fill_m. Proved in the GNU Blackfin simulator by opt/check50. Included once, by illusions.cpp.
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
	R0.H = 0x1FFF; R0.L = 0xFFFF; [P4 + 88] = R0; R0.H = 0xE000; R0.L = 0; [P4 + 92] = R0;
	R0 = 961 (X); [P4 + 84] = R0;
	R2 = [P5 + 20]; [P4 + 96] = R2;
	P3 = [P5 + 12];
	R0 = 4096 (X); [P4 + 68] = R0; [P4 + 72] = R0; [P4 + 76] = R0; [P4 + 80] = R0;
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
	R0 += 24; I3 = R0; B3 = R0; L3 = 56;
	R1 = [I1++];
	R0 = 32767 (X);
	CC = R2 == R0;
	IF !CC JUMP .Lgain;
	JUMP.L .Lunity;
.Lgain:
	L3 = 60;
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
	R2 = R0 << 1;
	P2 = P0 + (P2 << 2);
	R4 = W[P2 + 4100] (Z);
	R4.L = R4.L * R2.L (TFU) || R3 = [P2] || NOP;
	R4 = R4 << 4;
	R0 = R3 + R4 (NS);
	R2 = R0 - R1 (NS) || R3 = [I2++] || NOP;
	R2 = R2 >>> 8;
	R2 *= R6;
	R2 = ASHIFT R2 BY R7.L || R1 = [I1++] || NOP;
	R3 = R3 + R2 (NS);
	R4 = R3 + R5 (NS) || R2 = [I3++] || NOP;
	R4 = R4 >>> 16;
	P2 = R4;
	CC = R4 <= R2 (IU);
	IF !CC JUMP .Lclamp_g0;
.Lback_g0:
	P2 = P1 + (P2 << 2);
	R4 = [P2];
	R0 = R4 + R3 (NS) || [P4 + 0] = R3 || NOP;
	R2 = R0 - R1 (NS) || R3 = [I2++] || NOP;
	R2 = R2 >>> 8 || [P4 + 16] = R0 || NOP;
	R2 *= R6;
	R2 = ASHIFT R2 BY R7.L || R1 = [I1++] || NOP;
	R3 = R3 + R2 (NS);
	R4 = R3 + R5 (NS) || R2 = [I3++] || NOP;
	R4 = R4 >>> 16;
	P2 = R4;
	CC = R4 <= R2 (IU);
	IF !CC JUMP .Lclamp_g1;
.Lback_g1:
	P2 = P1 + (P2 << 2);
	R4 = [P2];
	R0 = R4 + R3 (NS) || [P4 + 4] = R3 || NOP;
	R2 = R0 - R1 (NS) || R3 = [I2++] || NOP;
	R2 = R2 >>> 8 || [P4 + 20] = R0 || NOP;
	R2 *= R6;
	R2 = ASHIFT R2 BY R7.L || R1 = [I1++] || NOP;
	R3 = R3 + R2 (NS);
	R4 = R3 + R5 (NS) || R2 = [I3++] || NOP;
	R4 = R4 >>> 16;
	P2 = R4;
	CC = R4 <= R2 (IU);
	IF !CC JUMP .Lclamp_g2;
.Lback_g2:
	P2 = P1 + (P2 << 2);
	R4 = [P2];
	R0 = R4 + R3 (NS) || [P4 + 8] = R3 || NOP;
	R2 = R0 - R1 (NS) || R3 = [I2++] || NOP;
	R2 = R2 >>> 8 || [P4 + 24] = R0 || NOP;
	R2 *= R6;
	R2 = ASHIFT R2 BY R7.L || R4 = [P4 + 32] || R1 = [I1++];
	R3 = R3 + R2 (NS);
	A0 = R4;
	R4 = R3 + R5 (NS) || R2 = [I3++] || NOP;
	R4 = R4 >>> 16;
	P2 = R4;
	CC = R4 <= R2 (IU);
	IF !CC JUMP .Lclamp_g3;
.Lback_g3:
	P2 = P1 + (P2 << 2);
	R4 = [P2];
	R0 = R4 + R3 (NS) || [P4 + 12] = R3 || NOP;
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
	R2 = R0 << 1;
	P2 = P0 + (P2 << 2);
	R4 = W[P2 + 4100] (Z);
	R4.L = R4.L * R2.L (TFU) || R3 = [P2] || NOP;
	R4 = R4 << 4;
	R0 = R3 + R4 (NS);
	R2 = R0 - R1 (NS) || R3 = [I2++] || NOP;
	R2 = R2 >>> 8;
	R2 *= R6;
	R2 = ASHIFT R2 BY R7.L || R1 = [I1++] || NOP;
	R3 = R3 + R2 (NS);
	R4 = R3 + R5 (NS) || R2 = [I3++] || NOP;
	R4 = R4 >>> 16;
	P2 = R4;
	CC = R4 <= R2 (IU);
	IF !CC JUMP .Lclamp_u0;
.Lback_u0:
	P2 = P1 + (P2 << 2);
	R4 = [P2];
	R0 = R4 + R3 (NS) || [P4 + 0] = R3 || NOP;
	R2 = R0 - R1 (NS) || R3 = [I2++] || NOP;
	R2 = R2 >>> 8 || [P4 + 16] = R0 || NOP;
	R2 *= R6;
	R2 = ASHIFT R2 BY R7.L || R1 = [I1++] || NOP;
	R3 = R3 + R2 (NS);
	R4 = R3 + R5 (NS) || R2 = [I3++] || NOP;
	R4 = R4 >>> 16;
	P2 = R4;
	CC = R4 <= R2 (IU);
	IF !CC JUMP .Lclamp_u1;
.Lback_u1:
	P2 = P1 + (P2 << 2);
	R4 = [P2];
	R0 = R4 + R3 (NS) || [P4 + 4] = R3 || NOP;
	R2 = R0 - R1 (NS) || R3 = [I2++] || NOP;
	R2 = R2 >>> 8 || [P4 + 20] = R0 || NOP;
	R2 *= R6;
	R2 = ASHIFT R2 BY R7.L || R1 = [I1++] || NOP;
	R3 = R3 + R2 (NS);
	R4 = R3 + R5 (NS) || R2 = [I3++] || NOP;
	R4 = R4 >>> 16;
	P2 = R4;
	CC = R4 <= R2 (IU);
	IF !CC JUMP .Lclamp_u2;
.Lback_u2:
	P2 = P1 + (P2 << 2);
	R4 = [P2];
	R0 = R4 + R3 (NS) || [P4 + 8] = R3 || NOP;
	R2 = R0 - R1 (NS) || R3 = [I2++] || NOP;
	R2 = R2 >>> 8 || [P4 + 24] = R0 || NOP;
	R2 *= R6;
	R2 = ASHIFT R2 BY R7.L || R4 = [P4 + 32] || R1 = [I1++];
	R3 = R3 + R2 (NS);
	A0 = R4;
	R4 = R3 + R5 (NS) || R2 = [I3++] || NOP;
	R4 = R4 >>> 16;
	P2 = R4;
	CC = R4 <= R2 (IU);
	IF !CC JUMP .Lclamp_u3;
.Lback_u3:
	P2 = P1 + (P2 << 2);
	R4 = [P2];
	R0 = R4 + R3 (NS) || [P4 + 12] = R3 || NOP;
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
	.popsection
	.pushsection .text
	.align 4
	.global _il_osc_m
	.type _il_osc_m, STT_FUNC
_il_osc_m:
	[--SP] = (R7:4, P5:3);
	P5 = R0;
	P1 = [P5 + 340];
	P3 = [P5 + 308];
	P4 = [P5 + 332];
	P2 = [P5 + 300];
	P0 = [P5 + 44];
	CC = P1 == 0;
	IF CC JUMP .Lo_ret;
	R0 = [P2 + 16];
	R2 = [P2];
	R4 = [P2 + 8];
	R1 = [P5 + 36];
	CC = R0 == 0;
	IF CC JUMP .Lo_zero;
	CC = R2 < R1 (IU);
	IF CC JUMP .Lo_go (BP);
	CC = R1 == 0;
	IF CC JUMP .Lo_zero;
.Lo_off:
	P2 = [P5 + 300];
	R0 = 0;
	[P2 + 16] = R0;
.Lo_zero:
	R0 = 0;
	CC = P1 == 0;
	IF CC JUMP .Lo_out;
	LSETUP (.Lo_z, .Lo_z) LC0 = P1;
.Lo_z:
	W[P3++] = R0;
.Lo_out:
	P2 = [P5 + 300];
	[P2] = R2;
	[P2 + 8] = R4;
	R0 = 0;
	LC0 = R0;
	[P5 + 332] = P4;
.Lo_ret:
	(R7:4, P5:3) = [SP++];
	RTS;
.Lo_go:
	R0 = [P5 + 316];
	I1 = R0;
	R0 = [P5 + 324];
	M1 = R0;
	R0 = [P5 + 92];
	R1 = [P5 + 176];
	R5 = [I1 ++ M1];
	CC = R0 == 0;
	IF !CC JUMP .Lo_nf;
	CC = R1 == 0;
	IF !CC JUMP .Lo_f1;
	JUMP.L .Lsf0;
.Lo_f1:
	JUMP.L .Lsf1;
.Lo_nf:
	CC = R0 == 1;
	IF !CC JUMP .Lo_pp;
	CC = R1 == 0;
	IF !CC JUMP .Lo_b1;
	JUMP.L .Lsb0;
.Lo_b1:
	JUMP.L .Lsb1;
.Lo_pp:
	R0 = [P5 + 132];
	CC = R0 == 0;
	IF !CC JUMP .Lo_deg;
	R0 = [P5 + 260];
	CC = R0 == 0;
	IF CC JUMP .Lo_ppd;
	R1 = [P5 + 116];
	R0 = [P5 + 268];
	R1 = R1 + R0;
	[P5 + 348] = R1;
	R3 = [P5 + 124];
	R0 = [P5 + 276];
	R3 = R3 - R0;
	R3 = R3 - R1;
	R3 += 1;
	[P5 + 356] = R3;
.Lo_ppd:
	R1 = [P2 + 144];
	CC = R1 == 0;
	IF !CC JUMP .Lo_ppe;
	[P4++] = P1;
.Lo_ppe:
	R0 = [P5 + 260];
	CC = R1 < 0;
	IF CC JUMP .Lo_ppn;
	CC = R0 == 0;
	IF !CC JUMP .Lo_pf1;
	JUMP.L .Lspf0;
.Lo_pf1:
	JUMP.L .Lspf1;
.Lo_ppn:
	CC = R0 == 0;
	IF !CC JUMP .Lo_pb1;
	JUMP.L .Lspb0;
.Lo_pb1:
	JUMP.L .Lspb1;
.Lo_deg:
	R7 = [P5 + 140];
	R3 = 16384 (X);
	P2 = R2;
	P2 = P0 + P2;
	LSETUP (.Ltdg, .Ledg) LC0 = P1;
.Ltdg:
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [I1 ++ M1] || NOP;
	R2 = R7;
	P2 = R2;
	R4 = R4.L (Z);
	R6 <<= 7;
	R6 = R6 - R3 (NS);
	W[P3++] = R6;
.Ledg:
	P2 = P0 + P2;
	JUMP.L .Lo_out;
.Lsf0:
	R7 = [P5 + 20];
	R3 = 16384 (X);
	P2 = R2;
	P2 = P0 + P2;
	LSETUP (.Ltf0, .Lef0) LC0 = P1;
.Ltf0:
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [I1 ++ M1] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0;
	CC = R2 < R7 (IU);
	IF !CC JUMP .Lwf0;
.Lbf0:
	P2 = R2;
	R4 = R4.L (Z);
	R6 <<= 7;
	R6 = R6 - R3 (NS);
	W[P3++] = R6;
.Lef0:
	P2 = P0 + P2;
	JUMP.L .Lo_out;
.Lwf0:
	R1 = [P5 + 52];
	CC = R1 == 0;
	R0 = R2 - R0;
	R1 = [P5 + 60];
	IF CC JUMP .Lqf0;
.Lwwf0:
	R2 = R2 - R1;
	CC = R2 < R7 (IU);
	IF !CC JUMP .Lwwf0;
	CC = R2 < R0 (IU);
	IF !CC JUMP .Lnrf0;
	P1 = LC0;
	[P4++] = P1;
.Lnrf0:
	JUMP .Lbf0;
.Lqf0:
	R4 = R4.L (Z);
	R6 <<= 7;
	R6 = R6 - R3 (NS);
	W[P3++] = R6;
	P1 = LC0;
	P1 += -1;
	JUMP.L .Lo_off;
.Lsf1:
	R7 = [P5 + 20];
	R1 = [P5 + 168];
	R3 = [P5 + 176];
	P2 = R2;
	P2 = P0 + P2;
	LSETUP (.Ltf1, .Lef1) LC0 = P1;
.Ltf1:
	R0 = R2 - R1;
	R6 = B[P2] (Z);
	CC = R0 < R3 (IU);
	IF CC JUMP .Lxf1;
.Lxbf1:
	R4 = R4 + R5 (NS) || R5 = [I1 ++ M1] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0;
	CC = R2 < R7 (IU);
	IF !CC JUMP .Lwf1;
.Lbf1:
	P2 = R2;
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	W[P3++] = R6;
.Lef1:
	P2 = P0 + P2;
	JUMP.L .Lo_out;
.Lwf1:
	R1 = [P5 + 52];
	CC = R1 == 0;
	R0 = R2 - R0;
	R1 = [P5 + 60];
	IF CC JUMP .Lqf1;
.Lwwf1:
	R2 = R2 - R1;
	CC = R2 < R7 (IU);
	IF !CC JUMP .Lwwf1;
	CC = R2 < R0 (IU);
	IF !CC JUMP .Lnrf1;
	P1 = LC0;
	[P4++] = P1;
.Lnrf1:
	R1 = [P5 + 168];
	JUMP .Lbf1;
.Lqf1:
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	W[P3++] = R6;
	P1 = LC0;
	P1 += -1;
	JUMP.L .Lo_off;
.Lxf1:
	R1 = [P5 + 184];
	R0 *= R1;
	R0 >>= 8;
	R1 = [P5 + 60];
	R1 = R2 - R1;
	P2 = R1;
	P2 = P0 + P2;
	R1 = B[P2] (Z);
	R1 = R1 - R6;
	R1 = R1.L * R0.L (IS);
	R1 >>>= 15;
	R6 = R6 + R1;
	R1 = [P5 + 168];
	R3 = [P5 + 176];
	JUMP .Lxbf1;
.Lsb0:
	R7 = [P5 + 100];
	R0 = [P5 + 52];
	R1 = [P5 + 108];
	CC = R0 == 0;
	IF CC R7 = R1;
	R3 = 16384 (X);
	P2 = R2;
	P2 = P0 + P2;
	LSETUP (.Ltb0, .Leb0) LC0 = P1;
.Ltb0:
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [I1 ++ M1] || NOP;
	R0 = R4 >> 16;
	R2 = R2 - R0;
	CC = R2 < R7;
	IF CC JUMP .Lwb0;
.Lbb0:
	P2 = R2;
	R4 = R4.L (Z);
	R6 <<= 7;
	R6 = R6 - R3 (NS);
	W[P3++] = R6;
.Leb0:
	P2 = P0 + P2;
	JUMP.L .Lo_out;
.Lwb0:
	R1 = [P5 + 52];
	CC = R1 == 0;
	R0 = R2 + R0;
	R1 = [P5 + 60];
	IF CC JUMP .Lqb0;
.Lwwb0:
	R2 = R2 + R1;
	CC = R2 < R7;
	IF CC JUMP .Lwwb0;
	CC = R0 < R2 (IU);
	IF !CC JUMP .Lnrb0;
	P1 = LC0;
	[P4++] = P1;
.Lnrb0:
	JUMP .Lbb0;
.Lqb0:
	R2 = R7;
	CC = R0 < R2 (IU);
	IF !CC JUMP .Lnrb0q;
	P1 = LC0;
	[P4++] = P1;
.Lnrb0q:
	R4 = R4.L (Z);
	R6 <<= 7;
	R6 = R6 - R3 (NS);
	W[P3++] = R6;
	P1 = LC0;
	P1 += -1;
	JUMP.L .Lo_off;
.Lsb1:
	R7 = [P5 + 100];
	R0 = [P5 + 52];
	R1 = [P5 + 108];
	CC = R0 == 0;
	IF CC R7 = R1;
	R1 = [P5 + 168];
	R3 = [P5 + 176];
	P2 = R2;
	P2 = P0 + P2;
	LSETUP (.Ltb1, .Leb1) LC0 = P1;
.Ltb1:
	R0 = R2 - R1;
	R6 = B[P2] (Z);
	CC = R0 < R3 (IU);
	IF CC JUMP .Lxb1;
.Lxbb1:
	R4 = R4 + R5 (NS) || R5 = [I1 ++ M1] || NOP;
	R0 = R4 >> 16;
	R2 = R2 - R0;
	CC = R2 < R7;
	IF CC JUMP .Lwb1;
.Lbb1:
	P2 = R2;
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	W[P3++] = R6;
.Leb1:
	P2 = P0 + P2;
	JUMP.L .Lo_out;
.Lwb1:
	R1 = [P5 + 52];
	CC = R1 == 0;
	R0 = R2 + R0;
	R1 = [P5 + 60];
	IF CC JUMP .Lqb1;
.Lwwb1:
	R2 = R2 + R1;
	CC = R2 < R7;
	IF CC JUMP .Lwwb1;
	CC = R0 < R2 (IU);
	IF !CC JUMP .Lnrb1;
	P1 = LC0;
	[P4++] = P1;
.Lnrb1:
	R1 = [P5 + 168];
	JUMP .Lbb1;
.Lqb1:
	R2 = R7;
	CC = R0 < R2 (IU);
	IF !CC JUMP .Lnrb1q;
	P1 = LC0;
	[P4++] = P1;
.Lnrb1q:
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	W[P3++] = R6;
	P1 = LC0;
	P1 += -1;
	JUMP.L .Lo_off;
.Lxb1:
	R3 += -1;
	R0 = R3 - R0;
	R1 = [P5 + 184];
	R0 *= R1;
	R0 >>= 8;
	R1 = [P5 + 60];
	R1 = R2 + R1;
	P2 = R1;
	P2 = P0 + P2;
	R1 = B[P2] (Z);
	R1 = R1 - R6;
	R1 = R1.L * R0.L (IS);
	R1 >>>= 15;
	R6 = R6 + R1;
	R1 = [P5 + 168];
	R3 = [P5 + 176];
	JUMP .Lxbb1;
.Lspf0:
	P2 = [P5 + 300];
	R0 = 1 (X);
	[P2 + 144] = R0;
	R7 = [P5 + 124];
	R3 = 16384 (X);
	P2 = R2;
	P2 = P0 + P2;
	LSETUP (.Ltpf0, .Lepf0) LC0 = P1;
.Ltpf0:
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [I1 ++ M1] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0;
	CC = R7 < R2;
	IF CC JUMP .Lwpf0;
.Lbpf0:
	P2 = R2;
	R4 = R4.L (Z);
	R6 <<= 7;
	R6 = R6 - R3 (NS);
	W[P3++] = R6;
.Lepf0:
	P2 = P0 + P2;
	JUMP.L .Lo_out;
.Lwpf0:
	R0 = [P5 + 116];
.Lwwpf0:
	R1 = R7 + R7;
	R2 = R1 - R2;
	CC = R2 < R0;
	IF !CC JUMP .Lvpf0;
	R1 = R0 + R0;
	R2 = R1 - R2;
	CC = R7 < R2;
	IF CC JUMP .Lwwpf0;
	JUMP .Lbpf0;
.Lvpf0:
	P1 = LC0;
	[P4++] = P1;
	P2 = [P5 + 300];
	R0 = -1 (X);
	[P2 + 144] = R0;
	R4 = R4.L (Z);
	R6 <<= 7;
	R6 = R6 - R3 (NS);
	W[P3++] = R6;
	P1 = LC0;
	P1 += -1;
	CC = P1 == 0;
	IF !CC JUMP .Lupf0;
	JUMP.L .Lo_out;
.Lupf0:
	JUMP.L .Lspb0;
.Lspb0:
	P2 = [P5 + 300];
	R0 = -1 (X);
	[P2 + 144] = R0;
	R7 = [P5 + 116];
	R3 = 16384 (X);
	P2 = R2;
	P2 = P0 + P2;
	LSETUP (.Ltpb0, .Lepb0) LC0 = P1;
.Ltpb0:
	R6 = B[P2] (Z);
	R4 = R4 + R5 (NS) || R5 = [I1 ++ M1] || NOP;
	R0 = R4 >> 16;
	R2 = R2 - R0;
	CC = R2 < R7;
	IF CC JUMP .Lwpb0;
.Lbpb0:
	P2 = R2;
	R4 = R4.L (Z);
	R6 <<= 7;
	R6 = R6 - R3 (NS);
	W[P3++] = R6;
.Lepb0:
	P2 = P0 + P2;
	JUMP.L .Lo_out;
.Lwpb0:
	R0 = [P5 + 124];
.Lwwpb0:
	R1 = R7 + R7;
	R2 = R1 - R2;
	CC = R0 < R2;
	IF !CC JUMP .Lvpb0;
	R1 = R0 + R0;
	R2 = R1 - R2;
	CC = R2 < R7;
	IF CC JUMP .Lwwpb0;
	JUMP .Lbpb0;
.Lvpb0:
	P1 = LC0;
	[P4++] = P1;
	P2 = [P5 + 300];
	R0 = 1 (X);
	[P2 + 144] = R0;
	R4 = R4.L (Z);
	R6 <<= 7;
	R6 = R6 - R3 (NS);
	W[P3++] = R6;
	P1 = LC0;
	P1 += -1;
	CC = P1 == 0;
	IF !CC JUMP .Lupb0;
	JUMP.L .Lo_out;
.Lupb0:
	JUMP.L .Lspf0;
.Lspf1:
	P2 = [P5 + 300];
	R0 = 1 (X);
	[P2 + 144] = R0;
	R7 = [P5 + 124];
	R1 = [P5 + 348];
	R3 = [P5 + 356];
	P2 = R2;
	P2 = P0 + P2;
	LSETUP (.Ltpf1, .Lepf1) LC0 = P1;
.Ltpf1:
	R0 = R2 - R1;
	R6 = B[P2] (Z);
	CC = R0 < R3 (IU);
	IF !CC JUMP .Lxpf1;
.Lxbpf1:
	R4 = R4 + R5 (NS) || R5 = [I1 ++ M1] || NOP;
	R0 = R4 >> 16;
	R2 = R2 + R0;
	CC = R7 < R2;
	IF CC JUMP .Lwpf1;
.Lbpf1:
	P2 = R2;
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	W[P3++] = R6;
.Lepf1:
	P2 = P0 + P2;
	JUMP.L .Lo_out;
.Lwpf1:
	R0 = [P5 + 116];
.Lwwpf1:
	R1 = R7 + R7;
	R2 = R1 - R2;
	CC = R2 < R0;
	IF !CC JUMP .Lvpf1;
	R1 = R0 + R0;
	R2 = R1 - R2;
	CC = R7 < R2;
	IF CC JUMP .Lwwpf1;
	R1 = [P5 + 348];
	JUMP .Lbpf1;
.Lvpf1:
	P1 = LC0;
	[P4++] = P1;
	P2 = [P5 + 300];
	R0 = -1 (X);
	[P2 + 144] = R0;
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	W[P3++] = R6;
	P1 = LC0;
	P1 += -1;
	CC = P1 == 0;
	IF !CC JUMP .Lupf1;
	JUMP.L .Lo_out;
.Lupf1:
	JUMP.L .Lspb1;
.Lxpf1:
	R1 = [P5 + 116];
	R0 = R2 - R1;
	R3 = [P5 + 268];
	CC = R0 < R3 (IU);
	IF !CC JUMP .Lxhpf1;
	R3 = R3 - R0;
	R1 = R1 - R0;
	R0 = [P5 + 284];
.Lxjpf1:
	R0 *= R3;
	R0 >>= 10;
	P2 = R1;
	P2 = P0 + P2;
	R1 = B[P2] (Z);
	R1 = R1 - R6;
	R1 = R1.L * R0.L (IS);
	R1 >>>= 15;
	R6 = R6 + R1;
.Lxnpf1:
	R1 = [P5 + 348];
	R3 = [P5 + 356];
	JUMP .Lxbpf1;
.Lxhpf1:
	R1 = [P5 + 124];
	R0 = R1 - R2;
	R3 = [P5 + 276];
	CC = R0 < R3 (IU);
	IF !CC JUMP .Lxnpf1;
	R3 = R3 - R0;
	R1 = R1 + R0;
	R0 = [P5 + 292];
	JUMP .Lxjpf1;
.Lspb1:
	P2 = [P5 + 300];
	R0 = -1 (X);
	[P2 + 144] = R0;
	R7 = [P5 + 116];
	R1 = [P5 + 348];
	R3 = [P5 + 356];
	P2 = R2;
	P2 = P0 + P2;
	LSETUP (.Ltpb1, .Lepb1) LC0 = P1;
.Ltpb1:
	R0 = R2 - R1;
	R6 = B[P2] (Z);
	CC = R0 < R3 (IU);
	IF !CC JUMP .Lxpb1;
.Lxbpb1:
	R4 = R4 + R5 (NS) || R5 = [I1 ++ M1] || NOP;
	R0 = R4 >> 16;
	R2 = R2 - R0;
	CC = R2 < R7;
	IF CC JUMP .Lwpb1;
.Lbpb1:
	P2 = R2;
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	W[P3++] = R6;
.Lepb1:
	P2 = P0 + P2;
	JUMP.L .Lo_out;
.Lwpb1:
	R0 = [P5 + 124];
.Lwwpb1:
	R1 = R7 + R7;
	R2 = R1 - R2;
	CC = R0 < R2;
	IF !CC JUMP .Lvpb1;
	R1 = R0 + R0;
	R2 = R1 - R2;
	CC = R2 < R7;
	IF CC JUMP .Lwwpb1;
	R1 = [P5 + 348];
	JUMP .Lbpb1;
.Lvpb1:
	P1 = LC0;
	[P4++] = P1;
	P2 = [P5 + 300];
	R0 = 1 (X);
	[P2 + 144] = R0;
	R4 = R4.L (Z);
	BITTGL (R6, 7);
	R6 = R6.B (X);
	R6 <<= 7;
	W[P3++] = R6;
	P1 = LC0;
	P1 += -1;
	CC = P1 == 0;
	IF !CC JUMP .Lupb1;
	JUMP.L .Lo_out;
.Lupb1:
	JUMP.L .Lspf1;
.Lxpb1:
	R1 = [P5 + 116];
	R0 = R2 - R1;
	R3 = [P5 + 268];
	CC = R0 < R3 (IU);
	IF !CC JUMP .Lxhpb1;
	R3 = R3 - R0;
	R1 = R1 - R0;
	R0 = [P5 + 284];
.Lxjpb1:
	R0 *= R3;
	R0 >>= 10;
	P2 = R1;
	P2 = P0 + P2;
	R1 = B[P2] (Z);
	R1 = R1 - R6;
	R1 = R1.L * R0.L (IS);
	R1 >>>= 15;
	R6 = R6 + R1;
.Lxnpb1:
	R1 = [P5 + 348];
	R3 = [P5 + 356];
	JUMP .Lxbpb1;
.Lxhpb1:
	R1 = [P5 + 124];
	R0 = R1 - R2;
	R3 = [P5 + 276];
	CC = R0 < R3 (IU);
	IF !CC JUMP .Lxnpb1;
	R3 = R3 - R0;
	R1 = R1 + R0;
	R0 = [P5 + 292];
	JUMP .Lxjpb1;
	.size _il_osc_m, .-_il_osc_m
	.align 4
	.global _il_node_m
	.type _il_node_m, STT_FUNC
_il_node_m:
	[--SP] = (R7:4, P5:3);
	P5 = R0;
	P4 = [P5 + 24];
	P1 = [P5 + 12];
	R2 = [P5];
	I1 = R2;
	R2 = [P5 + 4];
	I2 = R2;
	R2 = [P5 + 8];
	I3 = R2;
	R2 = 8;
	M3 = R2;
	R3 = [P5 + 16];
	R2 = [P5 + 20];
	R3 = PACK (R2.L, R3.L);
	R0 = [P5 + 68];
	I0 = R0;
	B0 = R0;
	L0 = 24;
	R7 = [P4];
	R2.L = W[I1++];
	R2.H = W[I2++];
	R0 = [I0++];
	LSETUP (.Lna, .Lnb) LC0 = P1;
.Lna:
	R2.H = R2.H * R3.H, R2.L = R2.L * R3.L (T) || R1 = [I0++] || NOP;
	A1 = R7.L * R0.H, A0 = R7.L * R0.L (IS) || R0 = [I0++] || NOP;
	A1 += R2.L * R1.H, A0 += R2.L * R1.L (IS) || R1 = [I0++] || NOP;
	R5 = (A1 += R2.H * R0.H), R4 = (A0 += R2.H * R0.L) (IS) || R0 = [I0++] || NOP;
	A1 = R7.L * R1.H, A0 = R7.L * R1.L (IS) || R1 = [I0++] || NOP;
	A1 += R2.L * R0.H, A0 += R2.L * R0.L (IS) || R0 = [I0++] || NOP;
	R7 = (A1 += R2.H * R1.H), R6 = (A0 += R2.H * R1.L) (IS);
	R4 = R4 >>> 15 || R2.L = W[I1++] || NOP;
	R5 = R5 >>> 15 || [I3 ++ M3] = R4 || R2.H = W[I2++];
	R6 = R6 >>> 15 || [I3 ++ M3] = R5 || NOP;
.Lnb:
	R7 = R7 >>> 15 || [I3 ++ M3] = R6 || NOP;
	[P4] = R7;
	P4 = [P5 + 28];
	[P4] = R4;
	[P4 + 4] = R5;
	[P4 + 8] = R6;
	L0 = 0;
	(R7:4, P5:3) = [SP++];
	RTS;
	.size _il_node_m, .-_il_node_m
	.align 4
	.global _il_lvl_m
	.type _il_lvl_m, STT_FUNC
_il_lvl_m:
	[--SP] = (R7:4, P5:3);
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
	LSETUP (.Lla, .Llb) LC0 = P1;
.Lla:
	R0 = R0.L * R7.L (IS);
	R0 = ASHIFT R0 BY R6.L;
	R1 = ABS R0;
	CC = R5 < R1;
	IF CC JUMP .Lls;
.Llc:
	[P3++] = R0;
.Llb:
	R0.L = W[I1++];
	(R7:4, P5:3) = [SP++];
	RTS;
.Lls:
	R1 = R1 - R5;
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
	JUMP .Llc;
	.size _il_lvl_m, .-_il_lvl_m
	.align 4
	.global _il_nodeb_m
	.type _il_nodeb_m, STT_FUNC
_il_nodeb_m:
	[--SP] = (R7:4, P5:3);
	P5 = R0;
	P4 = [P5 + 24];
	P1 = [P5 + 12];
	R2 = [P5 + 32];
	I1 = R2;
	R2 = [P5 + 36];
	I2 = R2;
	R2 = [P5 + 8];
	I3 = R2;
	R2 = 8;
	M3 = R2;
	R0 = [P5 + 68];
	R0 += 24;
	I0 = R0;
	R0 += -24;
	B0 = R0;
	L0 = 28;
	R7 = [P4];
	MNOP || R2 = [I1++] || R3 = [I2++];
	R5 = [I0++];
	LSETUP (.Lba, .Lbb) LC0 = P1;
.Lba:
	R4 = PACK (R3.L, R2.L) || R0 = [I0++] || NOP;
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
	R7 = A1.W;
.Lbb:
	[I3 ++ M3] = R6;
	[P4] = R7;
	P4 = [P5 + 28];
	P2 = [P5 + 8];
	P1 = P1 + (P1 << 1);
	P2 = P2 + (P1 << 2);
	P2 = P2 + (P1 << 2);
	R0 = [P2 + -24];
	[P4] = R0;
	R0 = [P2 + -16];
	[P4 + 4] = R0;
	[P4 + 8] = R6;
	L0 = 0;
	(R7:4, P5:3) = [SP++];
	RTS;
	.size _il_nodeb_m, .-_il_nodeb_m
	.align 4
	.global _il_ring_m
	.type _il_ring_m, STT_FUNC
_il_ring_m:
	[--SP] = (R7:4, P5:3);
	P5 = R0;
	R0 = [P5];
	I1 = R0;
	P3 = R0;
	R0 = [P5 + 4];
	I2 = R0;
	P4 = R0;
	P1 = [P5 + 12];
	R7 = [P5 + 44];
	R4 = 16256 (X);
	R5 = -16384 (X);
	R3 = [P5 + 48];
	MNOP || R2.L = W[I1++] || R1.L = W[I2++];
	LSETUP (.Lra, .Lrb) LC0 = P1;
.Lra:
	R0 = R1.L * R7.L (IS);
	R0 >>>= 8;
	R0 = MIN (R0, R4);
	R0 = MAX (R0, R5);
	R0 = R2.L * R0.L (IS);
	R0 >>>= 14;
	R2 = R2.L (X);
	R0 = R0 - R2;
	R0 *= R3;
	R0 >>>= 15;
	R0 = R0 + R2 (NS) || R2.L = W[I1++] || R1.L = W[I2++];
.Lrb:
	W[P3++] = R0;
	(R7:4, P5:3) = [SP++];
	RTS;
	.size _il_ring_m, .-_il_ring_m
	.align 4
	.global _il_am_m
	.type _il_am_m, STT_FUNC
_il_am_m:
	[--SP] = (R7:4, P5:3);
	P5 = R0;
	R0 = [P5];
	I1 = R0;
	P3 = R0;
	R0 = [P5 + 4];
	I2 = R0;
	P4 = R0;
	P1 = [P5 + 12];
	R7 = [P5 + 44];
	R4 = 16256 (X);
	R5 = -16384 (X);
	R3 = [P5 + 48];
	R6 = [P5 + 52];
	MNOP || R2.L = W[I1++] || R1.L = W[I2++];
	LSETUP (.Laa, .Lab) LC0 = P1;
.Laa:
	R0 = R1.L * R7.L (IS);
	R0 >>>= 8;
	R0 = MIN (R0, R4);
	R0 = MAX (R0, R5);
	R0 >>>= 7;
	BITTGL (R0, 7);
	R0 = R0.B (Z);
	R0 = R0.L * R3.L (FU);
	R0 >>= 8;
	R0 = R0 + R6;
	R0 = R2.L * R0.L (IS);
	R1 = R1.L * R6.L (IS);
	R0 >>>= 15;
	R1 >>>= 15;
	W[P4++] = R1;
	MNOP || R2.L = W[I1++] || R1.L = W[I2++];
.Lab:
	W[P3++] = R0;
	(R7:4, P5:3) = [SP++];
	RTS;
	.size _il_am_m, .-_il_am_m
	.align 4
	.global _il_fm_m
	.type _il_fm_m, STT_FUNC
_il_fm_m:
	[--SP] = (R7:4, P5:3);
	P5 = R0;
	R0 = [P5];
	I1 = R0;
	P3 = R0;
	R0 = [P5 + 4];
	I2 = R0;
	P4 = R0;
	P1 = [P5 + 12];
	R7 = [P5 + 44];
	R4 = 16256 (X);
	R5 = -16384 (X);
	R3 = [P5 + 56];
	R6 = [P5 + 60];
	P3 = [P5 + 64];
	R2 = 0;
	R1.L = W[I2++];
	LSETUP (.Lfa, .Lfb) LC0 = P1;
.Lfa:
	R0 = R1.L * R7.L (IS);
	R0 >>>= 8;
	R0 = MIN (R0, R4);
	R0 = MAX (R0, R5);
	R0 = R0.L * R3.L (IS);
	R0 >>>= 2;
	R0 = R0 + R6 (NS) || R1.L = W[I2++] || NOP;
	R0 = MAX (R0, R2);
.Lfb:
	[P3++] = R0;
	(R7:4, P5:3) = [SP++];
	RTS;
	.size _il_fm_m, .-_il_fm_m
	.align 4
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
	.size _il_fade_m, .-_il_fade_m
	.align 4
	.global _il_width_m
	.type _il_width_m, STT_FUNC
_il_width_m:
	[--SP] = (R7:4);
	P2 = R0;
	P0 = [P2];
	R0 = P0;
	I0 = R0;
	P1 = [P2 + 4];
	R2 = [P2 + 8];
	R3 = [P2 + 12];
	R4 = [P2 + 16];
	R6 = [P2 + 20];
	R5 = -R4;
	R7 = -R6;
	P2 = 8;
	LSETUP (.Lwa, .Lwb) LC0 = P1;
.Lwa:
	R0 = [P0 ++ P2];
	R1 = MIN (R0, R6);
	R0 = MIN (R0, R4);
	R0 = MAX (R0, R5);
	R1 = MAX (R1, R7);
	R0 = R0 >>> 8;
	R0 *= R2;
	R1 = R1 >>> 8 || [I0++] = R0 || NOP;
	R1 *= R3;
.Lwb:
	[I0++] = R1;
	(R7:4) = [SP++];
	RTS;
	.size _il_width_m, .-_il_width_m
	.align 4
	.global _il_out_m
	.type _il_out_m, STT_FUNC
_il_out_m:
	P2 = R0;
	P0 = [P2];
	P1 = [P2 + 4];
	R2 = [P2 + 8];
	R3 = [P2 + 12];
	R1 = -R3;
	LSETUP (.Loa, .Lob) LC0 = P1;
.Loa:
	R0 = [P0];
	R0 = MIN (R0, R3);
	R0 = MAX (R0, R1);
	R0 = R0 >>> 8;
	R0 *= R2;
	[P0++] = R0;
.Lob:
	[P0++] = R0;
	RTS;
	.size _il_out_m, .-_il_out_m
	.align 4
	.global _il_udiv_m
	.type _il_udiv_m, STT_FUNC
_il_udiv_m:
	CC = R1 == 0;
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
	LSETUP (.Luda, .Ludb) LC0 = P1;
.Luda:
	R3 = R0 - R1;
	CC = R1 <= R0 (IU);
	IF CC R0 = R3;
	R2 = ROT R2 BY 1;
.Ludb:
	R1 >>= 1;
	R0 = R2;
	RTS;
.Lud0:
	R0 = -1 (X);
	RTS;
.Lud1:
	R0 = 0;
	RTS;
.Lud2:
	R0 = 1;
	RTS;
	.size _il_udiv_m, .-_il_udiv_m
	.align 4
	.global _il_minmax_m
	.type _il_minmax_m, STT_FUNC
_il_minmax_m:
	[--SP] = (R7:4);
	P0 = R0;
	P1 = R1;
	R4 = 255 (X);
	R5 = 0;
	R2 = R0;
	P2 = 12;
	CC = P1 < P2;
	IF CC JUMP .Lmmt;
.Lmmh:
	R2 = P0;
	R3 = 3;
	R2 = R2 & R3;
	CC = R2 == 0;
	IF CC JUMP .Lmmg;
	R3 = B[P0++] (Z);
	R4 = MIN (R4, R3);
	R5 = MAX (R5, R3);
	P1 += -1;
	JUMP .Lmmh;
.Lmmg:
	R0 = P0;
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
	LSETUP (.Lmma, .Lmmb) LC0 = P2;
.Lmma:
	(R1, R0) = BYTEUNPACK R3:2 || R2 = [I0++] || NOP;
	R4 = MIN (R4, R0) (V);
	R5 = MAX (R5, R0) (V);
	R4 = MIN (R4, R1) (V);
.Lmmb:
	R5 = MAX (R5, R1) (V);
	(R1, R0) = BYTEUNPACK R3:2;
	R4 = MIN (R4, R0) (V);
	R5 = MAX (R5, R0) (V);
	R4 = MIN (R4, R1) (V);
	R5 = MAX (R5, R1) (V);
	R0 = R4 >> 16;
	R4 = R4.L (Z);
	R4 = MIN (R4, R0);
	R0 = R5 >> 16;
	R5 = R5.L (Z);
	R5 = MAX (R5, R0);
.Lmmt:
	CC = P1 == 0;
	IF CC JUMP .Lmmd;
	LSETUP (.Lmmu, .Lmmv) LC0 = P1;
.Lmmu:
	R3 = B[P0++] (Z);
	R4 = MIN (R4, R3);
.Lmmv:
	R5 = MAX (R5, R3);
.Lmmd:
	R5 <<= 8;
	R0 = R4 | R5;
	(R7:4) = [SP++];
	RTS;
	.size _il_minmax_m, .-_il_minmax_m
	.align 4
	.global _il_col_m
	.type _il_col_m, STT_FUNC
_il_col_m:
	[--SP] = R7;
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
	LSETUP (.Lcla, .Lclb) LC0 = P2;
.Lcla:
	R0 = W[P0] (Z);
	R1.L = W[I0++];
	CC = R0 < R3;
	IF !CC R1 = R0;
.Lclb:
	W[P0 ++ P1] = R1.L;
.Lcld:
	R0 = I0;
	R1 = B0;
	R0 = R0 - R1;
	L0 = 0;
	R7 = [SP++];
	RTS;
	.size _il_col_m, .-_il_col_m
	.align 4
	.global _il_fill_m
	.type _il_fill_m, STT_FUNC
_il_fill_m:
	P0 = R0;
	P1 = R1;
	R3 = [SP + 12];
	P2 = R3;
	R3 = [SP + 16];
	CC = R2 == 1;
	IF !CC JUMP .Lflw;
	LSETUP (.Lflc, .Lflc) LC0 = P2;
.Lflc:
	W[P0 ++ P1] = R3.L;
	RTS;
.Lflw:
	[--SP] = (R7:6);
	R3 = PACK (R3.L, R3.L);
	R7 = R2 << 1;
	R1 = R1 - R7;
	P1 = R1;
	R6 = R2 >> 1;
	LSETUP (.Lflr, .Lfls) LC1 = P2;
.Lflr:
	R7 = P0;
	R1 = R2;
	CC = BITTST (R7, 1);
	IF !CC JUMP .Lfl1;
	W[P0++] = R3;
	R1 += -1;
.Lfl1:
	R7 = R1 >> 1;
	CC = R7 == 0;
	IF CC JUMP .Lfl2;
	P2 = R7;
	LSETUP (.Lflp, .Lflp) LC0 = P2;
.Lflp:
	[P0++] = R3;
.Lfl2:
	CC = BITTST (R1, 0);
	IF !CC JUMP .Lfls;
	W[P0++] = R3;
.Lfls:
	P0 = P0 + P1;
	(R7:6) = [SP++];
	RTS;
	.size _il_fill_m, .-_il_fill_m
	.popsection
)IL");
#endif
