// 32-bit unsigned values meeting int and long: conditionals, conversions, operators.
long h(long u, long v);
long u1(long a, long c) { return a > c ? (unsigned)(-46) : (unsigned)(c); }
long u2(long a, long c) { return a > c ? (unsigned)(a) : (unsigned)(c); }
long u3(long a, long c) { long y = (unsigned)a; return y + c * 0; }
long u4(long a, long b) { return (unsigned)a < b; }
long u5(long a, long b) { return (unsigned)a * (unsigned)b; }
long u6(long a, long b) { return ((unsigned)(a) ^ -45) + b * 0; }
long u7(long a, long b) { return (unsigned)(a) % ((b & 7) + 1); }
long u8(long a, long b) { return a > b ? (unsigned)(a) : b; }
long u9(long a, long b) { return a > b ? (unsigned)(-46) : b; }
long u10(long a, long b) { return (short)((unsigned)((long)((unsigned long)(-64) << (b & 63)))) + a * 0; }
long u11(long a, long b) { return a > b ? h(a, b) : (unsigned)(a); }
long u12(long a, long b) { return a < b ? (unsigned)(h(a, b)) : (unsigned)(-46); }
long u13(long a, long b) { return (a > b) == 1 ? (unsigned)(-46) : (unsigned)(h(a, b)); }
long u14(long a, long b) { int t = (int)a; return a > b ? t : (unsigned)b; }
long u15(long a, long b) { return (unsigned)(a) * (a < b); }
long u16(long a, long b) { return ((unsigned)(a) & b) + 0; }
long u17(long a, long b) { return ((unsigned)(a) | (int)b); }
long u18(long a, long b) { return (unsigned)(a) + (int)b; }
long u19(long a, long b) { return (unsigned)(a) / ((b & 7) + 1); }
long u20(long a, long b) { return (a > b ? (unsigned)a : (unsigned)b) >> 1; }
