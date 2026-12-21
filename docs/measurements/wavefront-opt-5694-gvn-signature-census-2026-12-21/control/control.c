// Positive control for the buster#5694 census: each function plants duplicates of a known kind.
long reassoc(long a, long b, long c, long* o) { o[0] = (a + b) + c; o[1] = a + (c + b); return 0; }
long commute(long a, long b, long* o) { o[0] = a * b; o[1] = b * a; o[2] = a - b; return 0; }
long shift_mul(long a, long* o) { o[0] = a * 4; o[1] = a << 2; return 0; }
long distrib(long a, long b, long c, long* o) { o[0] = a * (b + c); o[1] = a * b + a * c; return 0; }
long cmp_swap(long a, long b, long* o) { o[0] = a < b; o[1] = b > a; return 0; }
long xor_chain(long a, long b, long c, long* o) { o[0] = (a ^ b) ^ c; o[1] = c ^ (b ^ a); o[2] = (a & b) & c; o[3] = c & (a & b); return 0; }
int narrow(int a, int b, int* o) { o[0] = (a + 1) * 2; o[1] = 2 * a + 2; return 0; }
long plain(long a, long b, long* o) { o[0] = a + b; o[1] = a + b; return 0; }
long near_miss(int a, long* o) { o[0] = (long)(a - 1); o[1] = (long)a - 1; return 0; }
