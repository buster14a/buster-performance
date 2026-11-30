typedef unsigned long long u64;
/* Records of 16 bytes that hold a long double, by the ABI's classes: a union with integers in both eightbytes is two
   general registers'; one with integers in the first alone is memory's, as is a record that is the long double and
   nothing else (which this path doesn't return); a longer record is memory's by its size. */
union shape { long double f; struct { u64 m; unsigned short se; } i; };
union both { long double f; long i; };
struct wrapped { long double v; };
struct outer { union shape u; };
struct tail { long double v; int n; };
struct words { u64 low; u64 high; };
union narrow { long double f; int b : 7; };          /* an integer in the first eightbyte alone, as a bit-field */
struct holder { struct wrapped w; };                 /* long doubles and nothing else, a level down and in an array */
union twin { long double f; long double g[1]; };
union shape flip(union shape u) { u.i.se ^= 0x8000; return u; }
u64 fold(union shape u) { return u.i.m * 3 + u.i.se; }
long first(union both b) { return b.i; }
union both pick(union both b, int which) { if (which) b.i += 1; else b.f = b.f * 3; return b; }
long double unwrap(int a, struct wrapped w, int b) { return w.v * a + b; }
struct outer nest(int a, struct outer o, long double z) { o.u.f = o.u.f * a + z; return o; }
struct tail more(struct tail t) { t.v = t.v * 2; t.n += 1; return t; }
union narrow bump(union narrow n) { n.b += 9; return n; }
long double inner(int a, struct holder h, union twin t) { return h.w.v * a + t.g[0]; }

union both pick2(union both b, int which) { return pick(b, which); }
long double unwrap2(int a, struct wrapped w, int b) { return unwrap(a, w, b); }
union narrow bump2(union narrow n) { return bump(n); }
long double inner2(int a, struct holder h, union twin t) { return inner(a, h, t); }
