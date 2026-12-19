/* korggu_bfin.s: Korggu's inner loops by hand in Blackfin assembly. Each is bit for bit its C reference in
   korggu_pitch.h or korggu_dsp.h (proved in the GNU Blackfin simulator: bfin_opt/run_sim.sh). Registers: only the
   call-clobbered ones (R0-R3, P0-P2, I0-I2, M0-M1, A0, A1, LC0/LT0/LB0); L0-L2 are left at 0 as found. */
	.text
	.align 4

/* kg_u32 kg_sqdiff_bfin(const short* a, const short* b, kg_u32 n)
   The sum of (a[i] - b[i])^2 for i < n, shifted right by 8 (kg_sqdiff_c). n even, at least 2. Two samples a turn:
   the 16-bit halves loaded into R0 (a) and R1 (b), subtracted as a pair, squared into A1 and A0 in one instruction:
   one cycle a sample. Reads a[n], a[n+1], b[n], b[n+1] (the pipeline's read ahead): the callers pad. */
	.global _kg_sqdiff_bfin
	.type _kg_sqdiff_bfin, STT_FUNC
_kg_sqdiff_bfin:
	I0 = R0;
	I1 = R1;
	R2 >>= 1;
	P0 = R2;
	A1 = A0 = 0;
	R0.L = W[I0++];
	R1.L = W[I1++];
	R0.H = W[I0++];
	R1.H = W[I1++];
	LSETUP (.Lsq_b, .Lsq_e) LC0 = P0;
.Lsq_b:	R2 = R0 -|- R1 || R0.L = W[I0++] || R1.L = W[I1++];
.Lsq_e:	A1 += R2.H * R2.H, A0 += R2.L * R2.L (IS) || R0.H = W[I0++] || R1.H = W[I1++];
	A0 += A1;
	A0 = A0 >>> 8;
	R0 = A0;
	RTS;
	.size _kg_sqdiff_bfin, .-_kg_sqdiff_bfin

/* void kg_take_bfin(short* to, const int* left, const int* right, kg_u32 step)
   64 frames to mono: to[i] = (left[i x step] >> 17) + (right[i x step] >> 17), step 1 (the effect's two sides) or
   2 (the unit's input block, interleaved). Reads nothing past the 64th frame. Four arguments: the fourth on the
   stack at [SP + 12]. */
	.global _kg_take_bfin
	.type _kg_take_bfin, STT_FUNC
_kg_take_bfin:
	P2 = R0;
	I0 = R1;
	I1 = R2;
	R3 = [SP + 12];
	R3 <<= 2;
	M0 = R3;
	M1 = R3;
	P0 = 64;
	LSETUP (.Ltk_b, .Ltk_e) LC0 = P0;
.Ltk_b:	MNOP || R0 = [I0 ++ M0] || R1 = [I1 ++ M1];
	R0 >>>= 17;
	R1 >>>= 17;
	R0 = R0 + R1;
.Ltk_e:	W[P2++] = R0;
	RTS;
	.size _kg_take_bfin, .-_kg_take_bfin

/* void kg_zero_bfin(int* left, int* right)
   Both sides' 64 frames to silence. */
	.global _kg_zero_bfin
	.type _kg_zero_bfin, STT_FUNC
_kg_zero_bfin:
	P0 = R0;
	P1 = R1;
	R2 = 0;
	P2 = 64;
	LSETUP (.Lz_b, .Lz_e) LC0 = P2;
.Lz_b:	[P0++] = R2;
.Lz_e:	[P1++] = R2;
	RTS;
	.size _kg_zero_bfin, .-_kg_zero_bfin
