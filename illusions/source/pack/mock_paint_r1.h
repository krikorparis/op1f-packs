// mock_paint_r1.h (v0.14 tests): the base's paint code on a computer: each pixel stored is counted
extern unsigned long long g_puts;
#define PUT(at, value) (++g_puts, *(at) = (value))
