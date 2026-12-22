// How B2 passes types that SysV splits over registers or puts in memory (print_mops shows the registers).
struct P { double x; double y; }; // SysV: xmm0, xmm1
struct Q { long a; long b; };     // SysV: rdi, rsi
struct M { double x; long b; };   // SysV: xmm0, rdi
double take_p(struct P p);
long take_q(struct Q q);
long take_m(struct M m);
__int128 take_i(__int128 i); // SysV: rdi and rsi, back in rax and rdx
double pass_p(struct P p) { return take_p(p); }
long pass_q(struct Q q) { return take_q(q); }
long pass_m(struct M m) { return take_m(m); }
__int128 pass_i(__int128 i) { return take_i(i); }
long double add_ld(long double a, long double b) { return a + b; } // SysV: in memory, back in st(0)
// Needs BMI, which the default target doesn't have.
unsigned shift(unsigned a, unsigned n) { return a << n; }
unsigned and_not(unsigned a, unsigned b) { return ~a & b; }
