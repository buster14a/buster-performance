// 32-bit conditionals whose register keeps an upper half, used where the value widens (#3743).
long h(long u, long v);
long v1(long a, long b, int k, unsigned u, int i) { long y = (k == 12345 ? (unsigned)(-46) : (unsigned)(h(a, b))); return y; }
long v2(long a, long b, int k, unsigned u, int i) { long y = (k == -9 ? -46 : u); return y + a * 0 + b * 0 + i * 0; }
long v3(long a, long b, int k, unsigned u, int i) { return (long)(unsigned long)(unsigned)(k == -9 ? -1 : i) + a * 0 + b * 0 + u * 0; }
long v4(long a, long b, int k, unsigned u, int i) { return (long)(unsigned long)(unsigned)(k == -9 ? 5 : (int)h(a, b)) + u * 0 + i * 0; }
long v5(long a, long b, int k, unsigned u, int i) { long y = (k == -9 ? (unsigned)h(a, b) : (unsigned)h(b, a)); return y + u * 0 + i * 0; }
long v6(long a, long b, int k, unsigned u, int i) { long y = (k == -9 ? u : (unsigned)(a + b)); return y + i * 0; }
long v7(long a, long b, int k, unsigned u, int i) { long y = (k == -9 ? -46 : (unsigned)(a * b)); return y + u * 0 + i * 0; }
long v8(long a, long b, int k, unsigned u, int i) { long y = k != 4 ? (k == 3 ? 1u : (unsigned)h(a, b)) : u; return y + i * 0; }
long v9(long a, long b, int k, unsigned u, int i) { unsigned long z = (unsigned long)(k == -9 ? -46 : u) + 1; return (long)z + a * 0 + b * 0 + i * 0; }
long v10(long a, long b, int k, unsigned u, int i) { return h((k == -9 ? -46 : u), 0) + a * 0 + b * 0 + i * 0; }
long v11(long a, long b, int k, unsigned u, int i) { return ((k == -9 ? -46 : u) > 4000000000L) + a * 0 + b * 0 + i * 0; }
long v12(long a, long b, int k, unsigned u, int i) { long y = 0; y = (k == 12345 ? (unsigned)(-46) : (unsigned)(h(a, b))); return y + u * 0 + i * 0; }
long v13(long a, long b, int k, unsigned u, int i) { long y = (k == -9 ? (unsigned short)-2 : (unsigned)h(a, b)); return y + u * 0 + i * 0; }
long v14(long a, long b, int k, unsigned u, int i) { long y = (k == 12345 ? 7u : (unsigned)h(a, b)) * 2L; return y + u * 0 + i * 0; }
long v15(long a, long b, int k, unsigned u, int i) { long y = (long)(k == -9 ? -46 : u) + (long)(k == -9 ? -1 : i); return y + a * 0 + b * 0; }
long v16(long a, long b, int k, unsigned u, int i) { long y = (k == -9 ? (int)h(a, b) : -7); return y + u * 0 + i * 0; }
