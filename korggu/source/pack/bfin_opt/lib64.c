/* 64-bit helpers for the simulator's test program only (its phase steps); the pack uses none */
unsigned long long __udivdi3(unsigned long long n, unsigned long long d) { unsigned long long q = 0, r = 0; for (int i = 63; i >= 0; --i) { r = (r << 1) | ((n >> i) & 1); if (r >= d) { r -= d; q |= 1ull << i; } } return q; }
