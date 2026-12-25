int printf(const char*, ...);
#define P(...) printf(__VA_ARGS__)
/* a block's prototype completes, and only in the block */
long a1(); int kind(int k) { return k; }
long b1(int m) { long a1(long); return a1(m) + _Generic(&a1, long (*)(long): 100, default: 0); }
int  c1(void) { return _Generic(&a1, long (*)(int): 1, default: 2) * 10 + _Generic(&a1, long (*)(long): 1, default: 2); }
long d1(int m) { { long a1(long); m = (int)a1(m); } return a1((long)m); }
double a2(); double b2(int m) { double r = a2((double)m); { double a2(double); r += a2(m); } return r + a2(1.0); }
/* a block without one keeps the file's */
double a3(double); double b3(int m) { double a3(); return a3(m); }
/* typedefs in blocks */
typedef double T4(double); double a4(); double b4(int m) { T4 a4; return a4(m); } double c4(double m) { return a4(m); }
/* functions that wait call it without a prototype */
long a5(); long b5(long m) { return a5(m); } long a5(long); long c5(int m) { return a5(m); }
/* old-style definitions between prototypes, with every kind of parameter */
long a6(char, short, unsigned char, long, double, void*, long, long, short, signed char);
long a6(a, b, c, d, e, p, f, g, h, i) char a; short b; unsigned char c; long d; double e; void* p; long f, g; short h; signed char i;
{ return a + b * 2 + c * 3 + d * 5 + (long)(e * 7) + (p == 0) * 11 + f * 13 + g * 17 + h * 19 + i * 23; }
long b6(int m) { return a6(m + 300, m + 70000, m, m, m, 0, m, m, m + 70000, m + 300); }
/* float: clang and gcc let the prototype decide */
float a7(float); float a7(x) float x; { return x * 2; } float b7(int m) { return a7(m); }
float a8(double); float a8(x) float x; { return x * 2; } float b8(int m) { return a8(m); }
float a9(x) float x; { return x * 2; } float b9(int m) { return a9((double)m); }
static float a10(int, float, double, float); static float a10(i, x, y, z) int i; float x; double y; float z; { return i + x * 2 + (float)y * 3 + z * 4; } float b10(int m) { return a10(m, m, m, m); }
float a11(float,float,float,float,float,float,float,float,float,double); float a11(a,b,c,d,e,f,g,h,i,j) float a,b,c,d,e,f,g,h,i,j; { return a+b*2+c*3+d*4+e*5+f*6+g*7+h*8+i*9+j*10; } float b11(int m) { return a11(m,m,m,m,m,m,m,m,m,m); }
/* _Bool, __int128, long double, structures */
struct s { long a, b, c; }; int a12(_Bool); int a12(x) _Bool x; { return x; } int b12(int m) { return a12(m); }
__int128 a13(__int128); __int128 a13(); int b13(int m) { return (int)(a13(m) >> 64); } __int128 a13(x) __int128 x; { return x; }
long double a14(); long double a14(long double), z14(); long double a14(); int b14(int m) { return (int)a14(m); }
struct s a15(struct s, int*); struct s a15(); struct s a15(s, p) struct s s; int* p; { s.a += *p; return s; } long b15(int m) { struct s s = { m, 2, 3 }; return a15(s, &m).a + a15(s, &m).c; }
/* variadic and pointers */
int a16(const char*, ...); int b16(int m) { return a16("%", m, 2.5, 3L); }
void* a17(unsigned long); void* a17(); void* b17(int m) { return a17(m); }
int a18(void); int a18(); int b18(void) { return a18() + _Generic(&a18, int (*)(void): 10, default: 0); } int a18() { return 3; }
/* the return needs a signature */
double a19() { return 2.5; } double b19(void) { return a19() + _Generic(&a19, double (*)(int): 10, default: 0); }
double a20(void); double a20() { return 2.5; } double b20(void) { return a20() + _Generic(&a20, double (*)(int): 10, default: 0); }
static double a21(); double b21(int m) { return a21((double)m); } static double a21(x) double x; { return x + 1; } double c21(int m) { return a21((double)m); }
static inline long a22(long); static inline long a22(x) long x; { return x * 3; } long b22(int m) { return a22(m); }
extern inline __attribute__((always_inline, gnu_inline)) long a23(long x) { return x * 5; } long a23(); long b23(int m) { return a23(m); }
__attribute__((noinline)) static long a24(long x) { return x * 5; } static long a24(); long b24(int m) { return a24(m); } long (*c24)(long) = a24;
long a25(long), a25(), a25(long); long b25(int m) { return a25(m); }
long (a26)(); long (a26)(long); long b26(int m) { return a26(m); }
long* a27(); long* a27(long*, long); long* b27(long* p, int m) { return a27(p, m); }
int (*a28())(int); int (*a28(long))(int); int b28(int m) { return a28(m)(m); }
int main(void) {
  long arr[5] = { 1, 2, 3, 4, 5 };
  P("1 %ld %d %ld\n", b1(-3), c1(), d1(-3)); P("2 %g %g %g %g\n", b2(3), b3(-4), b4(-5), c4(-6)); P("5 %ld %ld\n", b5(-3), c5(-3));
  P("6 %ld %ld\n", b6(-3), b6(250)); P("7 %g %g %g %g %g\n", b7(-3), b8(-3), b9(-3), b10(-3), b11(-3)); P("12 %d %d %d %ld\n", b12(256), b13(-3), b14(-3), b15(-3));
  P("16 %d %p %d\n", b16(-3), b17(-3), b18()); P("19 %g %g %g %g\n", b19(), b20(), b21(-3), c21(-3)); P("22 %ld %ld %ld %ld %ld %ld\n", b22(-3), b23(-3), b24(-3), c24(-3), b25(-3), b26(-3));
  P("27 %ld %d\n", *b27(arr + 4, -3), b28(-3)); return 0; }
