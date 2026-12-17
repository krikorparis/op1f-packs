/* division helpers for the test programs only (the simulator's link has no libgcc); the pack uses no division */
static unsigned udivmod(unsigned n, unsigned d, unsigned* r) { unsigned q = 0, m = 0; for (int i = 31; i >= 0; --i) { m = (m << 1) | ((n >> i) & 1u); if (m >= d) { m -= d; q |= 1u << i; } } *r = m; return q; }
unsigned __udivsi3(unsigned n, unsigned d) { unsigned r; return udivmod(n, d, &r); }
unsigned __umodsi3(unsigned n, unsigned d) { unsigned r; udivmod(n, d, &r); return r; }
int __divsi3(int n, int d) { unsigned r; unsigned q = udivmod(n < 0 ? -(unsigned)n : (unsigned)n, d < 0 ? -(unsigned)d : (unsigned)d, &r); return ((n < 0) != (d < 0)) ? -(int)q : (int)q; }
int __modsi3(int n, int d) { unsigned r; udivmod(n < 0 ? -(unsigned)n : (unsigned)n, d < 0 ? -(unsigned)d : (unsigned)d, &r); return n < 0 ? -(int)r : (int)r; }
