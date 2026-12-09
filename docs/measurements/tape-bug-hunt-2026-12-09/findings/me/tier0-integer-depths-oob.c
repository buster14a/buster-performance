#include <stdio.h>
static void pr(int id, unsigned long n, const void *p, int sg) {
  const unsigned char *b = p; printf("%d %lu %d ", id, n, sg);
  for (unsigned long i = 0; i < n; i++) printf("%02x", b[n - 1 - i]);
  putchar('\n');
}
static void prf(int id, unsigned long n, long double v) {
  if (v != v) printf("%d %lu nan\n", id, n); else printf("%d %lu %La\n", id, n, v);
}
static void prb(int id, int b) { printf("%d %c\n", id, b ? 'T' : 'F'); }
#define PI(id, e) do { __typeof__(e) t_ = (e); pr(id, sizeof t_, &t_, (__typeof__(e))-1 < 0); } while (0)
#define PF(id, e) do { __typeof__(e) t_ = (e); prf(id, sizeof t_, t_); } while (0)
static void sinkp(void *p) { (void)p; }
#include <stdarg.h>
static void va(int id, const char *fmt, ...) {
  va_list ap; va_start(ap, fmt);
  for (; *fmt; fmt++, id++) {
    switch (*fmt) {
      case 'i': { int v = va_arg(ap, int); PI(id, v); break; }
      case 'u': { unsigned v = va_arg(ap, unsigned); PI(id, v); break; }
      case 'l': { long v = va_arg(ap, long); PI(id, v); break; }
      case 'm': { unsigned long v = va_arg(ap, unsigned long); PI(id, v); break; }
      case 'q': { __int128 v = va_arg(ap, __int128); PI(id, v); break; }
      case 'Q': { unsigned __int128 v = va_arg(ap, unsigned __int128); PI(id, v); break; }
      case 'd': { double v = va_arg(ap, double); PF(id, v); break; }
      case 'L': { long double v = va_arg(ap, long double); PF(id, v); break; }
    }
  }
  va_end(ap);
}
enum E { E0, E1, E2, E7 = 7, EBIG = 0x7fffffff };
enum N { NMIN = -2147483647 - 1, NNEG = -1, N0 = 0, N1, NBIG = 0x7fffffff };
static volatile int vtrue = 1, vfalse = 0;
struct S0_3 { char c; short d; long m; char e; };
struct S0_5 { char c; short d; int m; char e; };
struct S0_5 s0_6 = { 1, 1, 32, 3 };
static volatile __int128 vg0_8 = ((__int128)65LL);
_Bool ar0_11[1] = { ((_Bool)0) };
static volatile short vg0_13 = ((short)64);
static short id0_12(short x) { return x; }
static volatile short vg0_14 = ((short)21845);
static volatile long long vg0_17 = 64LL;
static long long id0_16(long long x) { return x; }
short ar0_19[4] = { ((short)0), ((short)64), ((short)2), ((short)(-32768)) };
static unsigned long cv1(int pad, int x) { (void)pad; return x; }
static long (*volatile cv2_p)(_Bool);
static long cv2(_Bool x) { return x; }
static long (*volatile cv2_p)(_Bool) = cv2;
static unsigned cv3(unsigned long x) { return x; }
static unsigned long cv4(double x) { return x; }
static float (*volatile cv5_p)(unsigned);
static float cv5(unsigned x) { return x; }
static float (*volatile cv5_p)(unsigned) = cv5;
static _Bool cv6(long long x) { _Bool y = x; return y; }
static double cv7(int pad, long x) { (void)pad; return x; }
static double (*volatile cv8_p)(long long);
static double cv8(long long x) { return x; }
static double (*volatile cv8_p)(long long) = cv8;
static long (*volatile cv9_p)(unsigned long);
static long cv9(unsigned long x) { return x; }
static long (*volatile cv9_p)(unsigned long) = cv9;
static long long cv10(unsigned long x) { long long y = x; return y; }
static _Bool cv11(unsigned char x) { return x; }
static unsigned char cv12(long long x) { unsigned char y = x; return y; }
static _Bool (*volatile cv13_p)(unsigned __int128);
static _Bool cv13(unsigned __int128 x) { return x; }
static _Bool (*volatile cv13_p)(unsigned __int128) = cv13;
static short cv14(unsigned x) { short y = x; return y; }
static unsigned char cv15(int pad, __int128 x) { (void)pad; return x; }
static unsigned char (*volatile cv16_p)(long);
static unsigned char cv16(long x) { return x; }
static unsigned char (*volatile cv16_p)(long) = cv16;
static unsigned char cv17(unsigned char x) { unsigned char y = x; return y; }
static _Bool cv18(long x) { return x; }
static short (*volatile cv19_p)(unsigned __int128);
static short cv19(unsigned __int128 x) { return x; }
static short (*volatile cv19_p)(unsigned __int128) = cv19;
static unsigned long (*volatile cv20_p)(unsigned __int128);
static unsigned long cv20(unsigned __int128 x) { return x; }
static unsigned long (*volatile cv20_p)(unsigned __int128) = cv20;
static unsigned char m21(long a0, int a1, unsigned char a2, float a3, double a4) { PI(503, a0); PI(504, a1); PI(505, a2); PF(506, a3); PF(507, a4); return a2; }
static long double (*volatile cv22_p)(float);
static long double cv22(float x) { return x; }
static long double (*volatile cv22_p)(float) = cv22;
static _Bool cv23(int pad, long double x) { (void)pad; return x; }
static unsigned long (*volatile cv24_p)(unsigned);
static unsigned long cv24(unsigned x) { return x; }
static unsigned long (*volatile cv24_p)(unsigned) = cv24;
static unsigned char cv25(double x) { unsigned char y = x; return y; }
static float cv26(int x) { float y = x; return y; }
static unsigned cv27(unsigned long x) { unsigned y = x; return y; }
static short (*volatile cv28_p)(unsigned);
static short cv28(unsigned x) { return x; }
static short (*volatile cv28_p)(unsigned) = cv28;
static short (*volatile cv29_p)(unsigned);
static short cv29(unsigned x) { return x; }
static short (*volatile cv29_p)(unsigned) = cv29;
static __int128 cv30(int pad, short x) { (void)pad; return x; }
static int cv31(unsigned char x) { int y = x; return y; }
static float (*volatile cv32_p)(double);
static float cv32(double x) { return x; }
static float (*volatile cv32_p)(double) = cv32;
static long long cv33(unsigned char x) { long long y = x; return y; }
static long double cv34(int pad, long long x) { (void)pad; return x; }
static __int128 cv35(int pad, short x) { (void)pad; return x; }
static __int128 (*volatile cv36_p)(short);
static __int128 cv36(short x) { return x; }
static __int128 (*volatile cv36_p)(short) = cv36;
static _Bool cv37(unsigned long x) { return x; }
static unsigned cv38(double x) { return x; }
static short cv39(int pad, unsigned long x) { (void)pad; return x; }
static _Bool cv40(int pad, double x) { (void)pad; return x; }
static unsigned long (*volatile cv41_p)(__int128);
static unsigned long cv41(__int128 x) { return x; }
static unsigned long (*volatile cv41_p)(__int128) = cv41;
static unsigned __int128 cv42(unsigned x) { return x; }
static long double (*volatile cv43_p)(unsigned long);
static long double cv43(unsigned long x) { return x; }
static long double (*volatile cv43_p)(unsigned long) = cv43;
static __int128 cv44(int pad, unsigned __int128 x) { (void)pad; return x; }
static double m45(int a0, _Bool a1, __int128 a2, unsigned __int128 a3, double a4, __int128 a5, unsigned __int128 a6, int a7, long long a8, __int128 a9, __int128 a10, int a11, float a12, unsigned char a13, unsigned a14, short a15, __int128 a16, unsigned char a17) { PI(713, a0); PI(714, a1); PI(715, a2); PI(716, a3); PF(717, a4); PI(718, a5); PI(719, a6); PI(720, a7); PI(721, a8); PI(722, a9); PI(723, a10); PI(724, a11); PF(725, a12); PI(726, a13); PI(727, a14); PI(728, a15); PI(729, a16); PI(730, a17); return a17; }
static unsigned cv46(float x) { unsigned y = x; return y; }
static long long cv47(unsigned __int128 x) { long long y = x; return y; }
static unsigned (*volatile cv48_p)(short);
static unsigned cv48(short x) { return x; }
static unsigned (*volatile cv48_p)(short) = cv48;
static unsigned __int128 cv49(short x) { unsigned __int128 y = x; return y; }
static unsigned long cv50(float x) { unsigned long y = x; return y; }
static long long m51(short a0, unsigned char a1, short a2, __int128 a3, double a4, float a5) { PI(734, a0); PI(735, a1); PI(736, a2); PI(737, a3); PF(738, a4); PF(739, a5); return a2; }
static void f0(void) {
  static double sl0_1 = 0x1000001p-1;
  __int128 ar0_2[3] = { ((__int128)1311768467463790320LL), ((__int128)(((unsigned __int128)0x7ae0706bb976cULL << 64) | 0xf0e7f5a521f10cbfULL)), ((__int128)5LL) };
  struct S0_3 s0_4 = { 1, 1, 100L, 3 };
  static long long sl0_7 = 256LL;
  __int128 h0_9 = vg0_8;
  static unsigned __int128 sl0_10 = ((unsigned __int128)8LL);
  short h0_15 = vg0_14;
  long long ar0_18[3] = { 65535LL, 64LL, 9223372036854775807LL };
  va(0, "d", ((float)id0_16(vg0_17))); //C
  PI(101, cv2_p(cv1(1, ar0_18[0]))); //C
  va(101, "iiiQudliiiiQ", (s0_6.m <= ar0_19[2]), ar0_19[2], (-1698898192), ((unsigned __int128)33LL), cv3(id0_12(vg0_13)), cv5_p(cv4(s0_6.m)), ar0_18[0], s0_6.m, (!0x1p63f), ar0_11[0], cv6(s0_4.m), sl0_10); //C
  va(201, "diQdldQdlimi", 0x1p63f, (~(id0_16(vg0_17) || 0x1p63f)), (((unsigned char)12) - (((unsigned __int128)33LL) - h0_15)), cv7(7, s0_4.m), (id0_12(vg0_13) * (sl0_7 + sl0_7)), sl0_1, (((unsigned __int128)33LL) + s0_6.m), cv8_p(ar0_18[0]), cv10(cv9_p(h0_15)), cv12(cv11(ar0_19[2])), ((unsigned long)cv13_p(((unsigned char)12))), cv15(15, cv14(ar0_19[2]))); //C
  PF(302, ((float)cv16_p((sl0_10 ? s0_4.m : s0_4.m)))); //C
  va(302, "imiidiqi", ar0_19[2], ((unsigned long)cv17(id0_16(vg0_17))), (+(h0_9 != h0_15)), cv18(ar0_11[0]), (ar0_11[0] * 0x1p63f), h0_15, h0_9, ar0_19[2]); //C
  va(402, "li", ar0_18[0], cv19_p(((unsigned __int128)33LL))); //C
  PI(508, m21((h0_9 || s0_4.m), sl0_1, cv20_p(s0_6.m), ((unsigned char)12), h0_15)); //C
  va(508, "ilQiiidimi", ((int)((unsigned __int128)33LL)), ((long long)((unsigned char)12)), (sl0_10 / s0_6.m), cv23(23, cv22_p(0x1p63f)), (0x1p63f < ar0_11[0]), h0_15, 0x1p63f, id0_12(vg0_13), cv24_p(((unsigned char)12)), ar0_19[2]); //C
  PI(609, cv25(id0_12(vg0_13))); //C
  va(609, "ldid", ar0_18[0], ((double)((__int128)127LL)), id0_12(vg0_13), ((0x1p63f > ((unsigned char)12)) / cv26(((unsigned char)12)))); //C
  PI(710, cv27(sl0_1)); //C
  PI(711, (cv29_p(cv28_p(id0_12(vg0_13))) % (sl0_10 == sl0_10))); //C
  PI(712, (cv33((sl0_1 > ((double)((__int128)127LL)))) < cv34(34, (id0_12(vg0_13) & ar0_11[0])))); //C
  PF(731, m45((cv36_p(s0_4.m) && (((unsigned __int128)33LL) ? sl0_10 : ar0_19[2])), cv38(cv37(((unsigned char)12))), sl0_10, h0_15, (ar0_11[0] || ar0_2[0]), id0_16(vg0_17), (sl0_10 >> ((unsigned char)12)), ((((double)((__int128)127LL)) ? ar0_19[2] : ((unsigned char)12)) / (sl0_1 && ar0_18[0])), (id0_12(vg0_13) || h0_9), (ar0_2[0] <= ar0_18[0]), h0_15, cv40(40, cv39(39, ar0_19[2])), cv41_p((sl0_1 == s0_6.m)), ((ar0_19[2] >= ar0_11[0]) != cv42(s0_6.m)), (ar0_2[0] || id0_12(vg0_13)), id0_12(vg0_13), (h0_9 >= (+((unsigned char)12))), ar0_11[0])); //C
  PI(732, cv47(cv46(id0_16(vg0_17)))); //C
  PI(733, cv48_p(ar0_11[0])); //C
  PI(740, m51((((-1698898192) == ar0_2[0]) & (!id0_12(vg0_13))), (((short)((unsigned char)12)) >= sl0_1), (!(+h0_9)), ((-1698898192) ^ cv50(sl0_1)), sl0_7, id0_12(vg0_13))); //C
}
static volatile long vg1_1 = (-9223372036854775807L - 1);
static volatile float vg1_3 = (-0x1p0f);
struct S1_5 { double dd; char c; double m; char e; };
struct S1_5 s1_6 = { 1, 1, 0x1fffffffffffffp10, 3 };
static unsigned g1_7 = 1u;
struct B1_8 { unsigned long pre : 57; unsigned char m : 7; unsigned post : 17; };
static volatile double vg1_10 = 0xffffffffp0;
struct S1_12 { char c; unsigned m; char e; };
struct S1_12 s1_13 = { 1, 0x10000u, 3 };
float ar1_14[4] = { 0xffffp0f, 0x0p0f, 0xffffffp104f, 0x1p-1f };
static volatile int vg1_15 = 2;
static volatile double vg1_17 = 0x1p-1074;
static volatile long vg1_20 = 2L;
static volatile unsigned char vg1_24 = 2;
static long long (*volatile cv52_p)(int);
static long long cv52(int x) { return x; }
static long long (*volatile cv52_p)(int) = cv52;
static _Bool m53(long double a0, long double a1) { PF(742, a0); PF(743, a1); return a0; }
static unsigned char cv54(_Bool x) { return x; }
static unsigned (*volatile cv55_p)(long long);
static unsigned cv55(long long x) { return x; }
static unsigned (*volatile cv55_p)(long long) = cv55;
static short cv56(int x) { short y = x; return y; }
static unsigned cv57(int pad, unsigned char x) { (void)pad; return x; }
static long long cv58(int pad, _Bool x) { (void)pad; return x; }
static short cv59(unsigned x) { return x; }
static int (*volatile cv60_p)(_Bool);
static int cv60(_Bool x) { return x; }
static int (*volatile cv60_p)(_Bool) = cv60;
static short cv61(int pad, long long x) { (void)pad; return x; }
static double cv62(long x) { double y = x; return y; }
static unsigned m63(long double a0, long long a1, long a2, float a3, long double a4, short a5, unsigned char a6, short a7) { PF(846, a0); PI(847, a1); PI(848, a2); PF(849, a3); PF(850, a4); PI(851, a5); PI(852, a6); PI(853, a7); return a7; }
static long long (*volatile cv64_p)(short);
static long long cv64(short x) { return x; }
static long long (*volatile cv64_p)(short) = cv64;
static short cv65(int pad, __int128 x) { (void)pad; return x; }
static long cv66(int x) { long y = x; return y; }
static unsigned __int128 cv67(unsigned long x) { unsigned __int128 y = x; return y; }
static __int128 cv68(long x) { return x; }
static _Bool cv69(int x) { _Bool y = x; return y; }
static __int128 cv70(int pad, unsigned long x) { (void)pad; return x; }
static short cv71(long x) { short y = x; return y; }
static unsigned long cv72(int pad, long x) { (void)pad; return x; }
static long double (*volatile cv73_p)(long double);
static long double cv73(long double x) { return x; }
static long double (*volatile cv73_p)(long double) = cv73;
static long (*volatile cv74_p)(unsigned __int128);
static long cv74(unsigned __int128 x) { return x; }
static long (*volatile cv74_p)(unsigned __int128) = cv74;
static unsigned m75(long double a0, __int128 a1, long a2, _Bool a3, long long a4, _Bool a5, unsigned __int128 a6, unsigned char a7, unsigned __int128 a8, unsigned char a9, double a10, short a11) { PF(958, a0); PI(959, a1); PI(960, a2); PI(961, a3); PI(962, a4); PI(963, a5); PI(964, a6); PI(965, a7); PI(966, a8); PI(967, a9); PF(968, a10); PI(969, a11); return a6; }
static __int128 cv76(unsigned x) { __int128 y = x; return y; }
static short cv77(unsigned x) { return x; }
static _Bool (*volatile cv78_p)(short);
static _Bool cv78(short x) { return x; }
static _Bool (*volatile cv78_p)(short) = cv78;
static long double cv79(int pad, int x) { (void)pad; return x; }
static unsigned char cv80(_Bool x) { unsigned char y = x; return y; }
static unsigned cv81(short x) { unsigned y = x; return y; }
static unsigned cv82(double x) { unsigned y = x; return y; }
static long double cv83(int pad, short x) { (void)pad; return x; }
static unsigned cv84(_Bool x) { return x; }
static long long m85(_Bool a0, long double a1, unsigned long a2, unsigned char a3, unsigned long a4, int a5, unsigned __int128 a6, _Bool a7, unsigned __int128 a8, long double a9, long long a10, unsigned __int128 a11, float a12, long long a13) { PI(971, a0); PF(972, a1); PI(973, a2); PI(974, a3); PI(975, a4); PI(976, a5); PI(977, a6); PI(978, a7); PI(979, a8); PF(980, a9); PI(981, a10); PI(982, a11); PF(983, a12); PI(984, a13); return a0; }
static long (*volatile cv86_p)(unsigned long);
static long cv86(unsigned long x) { return x; }
static long (*volatile cv86_p)(unsigned long) = cv86;
static unsigned char cv87(int x) { return x; }
static double cv88(double x) { return x; }
static _Bool (*volatile cv89_p)(unsigned __int128);
static _Bool cv89(unsigned __int128 x) { return x; }
static _Bool (*volatile cv89_p)(unsigned __int128) = cv89;
static float (*volatile cv90_p)(long long);
static float cv90(long long x) { return x; }
static float (*volatile cv90_p)(long long) = cv90;
static unsigned cv91(int pad, unsigned char x) { (void)pad; return x; }
static unsigned cv92(_Bool x) { return x; }
static _Bool (*volatile cv93_p)(int);
static _Bool cv93(int x) { return x; }
static _Bool (*volatile cv93_p)(int) = cv93;
static long double cv94(int pad, float x) { (void)pad; return x; }
static long double cv95(_Bool x) { return x; }
static unsigned (*volatile cv96_p)(unsigned);
static unsigned cv96(unsigned x) { return x; }
static unsigned (*volatile cv96_p)(unsigned) = cv96;
static _Bool cv97(double x) { _Bool y = x; return y; }
static long double cv98(long long x) { long double y = x; return y; }
static long double cv99(unsigned long x) { long double y = x; return y; }
static unsigned cv100(long double x) { return x; }
static unsigned cv101(__int128 x) { unsigned y = x; return y; }
static unsigned char cv102(unsigned char x) { unsigned char y = x; return y; }
static void f1(long double p0, double p1) {
  long h1_2 = vg1_1;
  float h1_4 = vg1_3;
  struct B1_8 b1_9 = { 1, ((unsigned char)2), 1 };
  double h1_11 = vg1_10;
  int i1_16 = vg1_15;
  double a1_18 = vg1_17; double *pa1_19 = &a1_18; sinkp(pa1_19);
  long a1_21 = vg1_20; long *pa1_22 = &a1_21; sinkp(pa1_22);
  unsigned __int128 ar1_23[3] = { (((unsigned __int128)0xffffffffffffffffULL << 64) | 0xffffffffffffffffULL), (((unsigned __int128)0xffffffffffffffffULL << 64) | 0xffffffffffffffffULL), (((unsigned __int128)0x0ULL << 64) | 0x8000000000000000ULL) };
  unsigned char i1_25 = vg1_24;
  PF(741, ((long double)cv52_p((-2843LL)))); //C
  PI(744, m53(b1_9.m, ((ar1_14[i1_16] != s1_6.m) * (p1 ? h1_11 : s1_13.m)))); //C
  va(744, "iLuuLllidi", cv54(h1_4), (p0 * ((_Bool)((__int128)(((unsigned __int128)0x7fffffffffffffffULL << 64) | 0xffffffffffffffffULL)))), cv55_p((s1_13.m || p0)), cv57(57, cv56(b1_9.m)), ((long double)g1_7), cv58(58, (g1_7 | s1_13.m)), (cv59(h1_11) - (((short)(-1)) | h1_2)), ((short)(-1)), a1_18, (cv60_p(((short)(-1))) > ((-2843LL) / s1_13.m))); //C
  PI(845, ((p0 > (-2843LL)) == cv61(61, g1_7))); //C
  PI(854, m63(cv62(((_Bool)((__int128)(((unsigned __int128)0x7fffffffffffffffULL << 64) | 0xffffffffffffffffULL)))), ((_Bool)((__int128)(((unsigned __int128)0x7fffffffffffffffULL << 64) | 0xffffffffffffffffULL))), h1_11, (a1_18 / s1_13.m), (((short)(-1)) - (h1_2 ? (*pa1_22) : h1_11)), (-2843LL), ((p0 != 65535UL) == g1_7), ((long long)(p1 || p1)))); //C
  PF(855, (0x1fffffffffffffp11 ? p0 : b1_9.m)); //C
  va(855, "dddillllddm", h1_11, (g1_7 - h1_4), ((-2843LL) / h1_4), (h1_4 && h1_4), ((long)a1_18), (*pa1_22), cv64_p((h1_2 < a1_18)), cv66(cv65(65, 65535UL)), (+0x1fffffffffffffp11), h1_4, (s1_13.m % 65535UL)); //C
  PI(956, cv67(s1_6.m)); //C
  PI(957, (cv68(g1_7) <= (((_Bool)((__int128)(((unsigned __int128)0x7fffffffffffffffULL << 64) | 0xffffffffffffffffULL))) * b1_9.m))); //C
  PI(970, m75(s1_13.m, (cv70(70, g1_7) ? (h1_2 <= p0) : (-(*pa1_22))), ((_Bool)((__int128)(((unsigned __int128)0x7fffffffffffffffULL << 64) | 0xffffffffffffffffULL))), cv71(65535UL), cv72(72, (65535UL == (*(ar1_23 + i1_25)))), cv73_p((h1_4 >= h1_2)), cv74_p(b1_9.m), (((_Bool)((__int128)(((unsigned __int128)0x7fffffffffffffffULL << 64) | 0xffffffffffffffffULL))) && (*pa1_22)), (ar1_14[i1_16] > h1_2), (s1_6.m >= p0), p0, h1_2)); //C
  PI(985, m85(s1_13.m, h1_4, cv77((*pa1_22)), cv78_p((p0 <= g1_7)), (p0 < g1_7), 65535UL, ((s1_6.m > (*pa1_22)) >> cv80(((short)(-1)))), a1_18, cv82(cv81((*pa1_22))), cv83(83, b1_9.m), g1_7, ((b1_9.m | (-2843LL)) / (p1 != p0)), (-2843LL), cv84(h1_11))); //C
  va(985, "liilQduduLi", (~cv86_p(s1_13.m)), cv87(((_Bool)((__int128)(((unsigned __int128)0x7fffffffffffffffULL << 64) | 0xffffffffffffffffULL)))), ((_Bool)((__int128)(((unsigned __int128)0x7fffffffffffffffULL << 64) | 0xffffffffffffffffULL))), h1_2, ((*(ar1_23 + i1_25)) % cv89_p(g1_7)), ((s1_6.m < (-2843LL)) + cv90_p(h1_4)), cv91(91, (-g1_7)), s1_6.m, cv92(h1_11), p0, (0x1fffffffffffffp11 && ar1_14[i1_16])); //C
  va(1085, "iii", (0x1fffffffffffffp11 == g1_7), cv93_p((g1_7 < (*pa1_22))), ((short)(-1))); //C
  va(1185, "d", (s1_13.m * ((float)g1_7))); //C
  va(1285, "LLidLimuiuid", cv95((s1_13.m >= (*(ar1_23 + i1_25)))), ((65535UL + p0) / cv96_p((*pa1_22))), ((short)(-1)), s1_6.m, cv98(cv97(h1_11)), (0x1fffffffffffffp11 || 0x1fffffffffffffp11), 65535UL, cv100(cv99(s1_13.m)), (ar1_14[i1_16] || s1_6.m), s1_13.m, cv102(cv101(s1_13.m)), h1_4); //C
  PI(1386, (0x1fffffffffffffp11 ? ((_Bool)((__int128)(((unsigned __int128)0x7fffffffffffffffULL << 64) | 0xffffffffffffffffULL))) : (-2843LL))); //C
  PI(1387, (g1_7 - (*pa1_22))); //C
  va(1387, "dddi", ((float)ar1_14[i1_16]), 0x1fffffffffffffp11, (((*pa1_22) >= (-2843LL)) - p1), (+b1_9.m)); //C
}
struct S2_1 { long q; unsigned char m; char e; };
struct B2_3 { unsigned long pre : 31; unsigned char m : 8; unsigned post : 5; };
struct B2_3 b2_4 = { 1, ((unsigned char)255), 1 };
static volatile long double vg2_5 = 0x7fffffffffffffffp0L;
long long ar2_7[4] = { 0LL, 65LL, (-9223372036854775807LL), (-3LL) };
volatile unsigned __int128 g2_8 = ((unsigned __int128)0LL);
struct B2_9 { unsigned long pre : 63; unsigned char m : 1; unsigned post : 1; };
volatile unsigned char g2_11 = ((unsigned char)127);
double g2_12 = 0x1p-1022;
static double g2_13 = 0x7p0;
_Bool g2_14 = ((_Bool)1);
static volatile long double vg2_16 = (-0x1p127L);
static long double id2_15(long double x) { return x; }
static long long cv103(long long x) { return x; }
static unsigned cv104(long double x) { return x; }
static float cv105(int pad, unsigned char x) { (void)pad; return x; }
static long long (*volatile cv106_p)(long double);
static long long cv106(long double x) { return x; }
static long long (*volatile cv106_p)(long double) = cv106;
static unsigned long cv107(__int128 x) { return x; }
static _Bool cv108(unsigned long x) { return x; }
static unsigned long (*volatile cv109_p)(long);
static unsigned long cv109(long x) { return x; }
static unsigned long (*volatile cv109_p)(long) = cv109;
static unsigned long cv110(int pad, short x) { (void)pad; return x; }
static unsigned char cv111(unsigned x) { return x; }
static float m112(unsigned a0) { PI(1691, a0); return a0; }
static long double cv113(unsigned long x) { return x; }
static __int128 m114(unsigned long a0, unsigned a1, unsigned long a2) { PI(1694, a0); PI(1695, a1); PI(1696, a2); return a2; }
static int cv115(unsigned __int128 x) { int y = x; return y; }
static int cv116(int x) { return x; }
static long double (*volatile cv117_p)(_Bool);
static long double cv117(_Bool x) { return x; }
static long double (*volatile cv117_p)(_Bool) = cv117;
static unsigned char (*volatile cv118_p)(long long);
static unsigned char cv118(long long x) { return x; }
static unsigned char (*volatile cv118_p)(long long) = cv118;
static int cv119(long double x) { int y = x; return y; }
static int (*volatile cv120_p)(unsigned long);
static int cv120(unsigned long x) { return x; }
static int (*volatile cv120_p)(unsigned long) = cv120;
static long cv121(short x) { long y = x; return y; }
static unsigned char m122(unsigned long a0, unsigned a1, long double a2, short a3, unsigned __int128 a4, unsigned long a5, unsigned __int128 a6, long a7, _Bool a8, int a9, short a10, _Bool a11, long long a12, unsigned __int128 a13) { PI(1698, a0); PI(1699, a1); PF(1700, a2); PI(1701, a3); PI(1702, a4); PI(1703, a5); PI(1704, a6); PI(1705, a7); PI(1706, a8); PI(1707, a9); PI(1708, a10); PI(1709, a11); PI(1710, a12); PI(1711, a13); return a2; }
static float (*volatile cv123_p)(long long);
static float cv123(long long x) { return x; }
static float (*volatile cv123_p)(long long) = cv123;
static unsigned char cv124(int pad, short x) { (void)pad; return x; }
static unsigned char cv125(int pad, long long x) { (void)pad; return x; }
static _Bool (*volatile cv126_p)(__int128);
static _Bool cv126(__int128 x) { return x; }
static _Bool (*volatile cv126_p)(__int128) = cv126;
static long double cv127(float x) { return x; }
static long double cv128(int x) { return x; }
static int cv129(int pad, short x) { (void)pad; return x; }
static double (*volatile cv130_p)(int);
static double cv130(int x) { return x; }
static double (*volatile cv130_p)(int) = cv130;
static unsigned (*volatile cv131_p)(float);
static unsigned cv131(float x) { return x; }
static unsigned (*volatile cv131_p)(float) = cv131;
static double cv132(short x) { return x; }
static _Bool m133(long long a0, _Bool a1, unsigned a2, _Bool a3, unsigned long a4, long long a5, float a6, unsigned char a7, __int128 a8, short a9, long long a10, int a11, float a12, __int128 a13) { PI(1714, a0); PI(1715, a1); PI(1716, a2); PI(1717, a3); PI(1718, a4); PI(1719, a5); PF(1720, a6); PI(1721, a7); PI(1722, a8); PI(1723, a9); PI(1724, a10); PI(1725, a11); PF(1726, a12); PI(1727, a13); return a4; }
static unsigned char cv134(float x) { return x; }
static int cv135(long x) { int y = x; return y; }
static _Bool (*volatile cv136_p)(unsigned);
static _Bool cv136(unsigned x) { return x; }
static _Bool (*volatile cv136_p)(unsigned) = cv136;
static short m137(unsigned long a0, long long a1, int a2, double a3, unsigned char a4) { PI(1729, a0); PI(1730, a1); PI(1731, a2); PF(1732, a3); PI(1733, a4); return a0; }
static unsigned (*volatile cv138_p)(long double);
static unsigned cv138(long double x) { return x; }
static unsigned (*volatile cv138_p)(long double) = cv138;
static unsigned char cv139(int x) { unsigned char y = x; return y; }
static float (*volatile cv140_p)(double);
static float cv140(double x) { return x; }
static float (*volatile cv140_p)(double) = cv140;
static long double (*volatile cv141_p)(_Bool);
static long double cv141(_Bool x) { return x; }
static long double (*volatile cv141_p)(_Bool) = cv141;
static _Bool cv142(int pad, double x) { (void)pad; return x; }
static unsigned long cv143(short x) { return x; }
static unsigned char cv144(int pad, _Bool x) { (void)pad; return x; }
static __int128 cv145(int pad, long x) { (void)pad; return x; }
static float cv146(long double x) { float y = x; return y; }
static int cv147(long x) { int y = x; return y; }
static short cv148(_Bool x) { return x; }
static float cv149(short x) { float y = x; return y; }
static unsigned char m150(double a0, float a1, int a2, long a3, short a4, unsigned a5, long long a6, long long a7, double a8, long a9) { PF(1740, a0); PF(1741, a1); PI(1742, a2); PI(1743, a3); PI(1744, a4); PI(1745, a5); PI(1746, a6); PI(1747, a7); PF(1748, a8); PI(1749, a9); return a8; }
static void f2(unsigned char p0) {
  struct S2_1 s2_2 = { 1, ((unsigned char)255), 3 };
  long double h2_6 = vg2_5;
  struct B2_9 b2_10 = { 1, ((unsigned char)0), 1 };
  PF(1488, (g2_12 * g2_14)); //C
  PI(1489, (-(p0 < g2_8))); //C
  PI(1490, cv104(cv103(g2_13))); //C
  va(1490, "liiddqim", ar2_7[1], g2_11, (((__int128)1431655765LL) <= ar2_7[1]), cv105(105, p0), ((float)cv106_p(s2_2.m)), ((__int128)1431655765LL), (g2_12 == g2_14), cv107((s2_2.m >= ar2_7[1]))); //C
  va(1590, "iiqLiiidmmQL", (g2_8 != g2_11), (h2_6 || g2_13), (+(-((__int128)1431655765LL))), ((long double)g2_14), ((unsigned char)8), (+b2_10.m), ((id2_15(vg2_16) && s2_2.m) && cv108(b2_4.m)), g2_13, (cv109_p(g2_11) ^ s2_2.m), cv110(110, ((unsigned)s2_2.m)), g2_8, (h2_6 - cv111(g2_13))); //C
  PF(1692, m112(((-0x1p63) <= (~g2_11)))); //C
  PF(1693, ((float)((unsigned long)g2_11))); //C
  PI(1697, m114((+cv113(b2_4.m)), (ar2_7[1] >= s2_2.m), ((unsigned long)(g2_11 + b2_4.m)))); //C
  PI(1712, m122((b2_10.m + cv115(ar2_7[1])), cv116(g2_14), g2_13, g2_14, ((unsigned __int128)(-1L)), ((long long)cv117_p(p0)), g2_11, cv118_p(g2_12), cv119(((unsigned char)8)), ((_Bool)((unsigned char)8)), cv120_p(g2_12), cv121(((unsigned)b2_10.m)), (s2_2.m * (g2_11 > s2_2.m)), p0)); //C
  PI(1713, cv125(125, cv124(124, (+ar2_7[1])))); //C
  PI(1728, m133(g2_14, ((g2_12 < g2_11) * cv126_p(s2_2.m)), ((short)p0), (ar2_7[1] & g2_11), (!((unsigned char)8)), ((short)((unsigned char)8)), (b2_4.m | s2_2.m), b2_10.m, (id2_15(vg2_16) == s2_2.m), cv129(129, cv128(g2_13)), ((g2_14 & g2_11) ? (g2_11 / s2_2.m) : ((double)s2_2.m)), (g2_13 == (g2_12 >= p0)), ((long long)g2_12), b2_10.m)); //C
  PI(1734, m137(cv135(cv134(b2_10.m)), cv136_p(g2_14), b2_10.m, g2_14, s2_2.m)); //C
  PI(1735, (cv139(cv138_p(p0)) < ((unsigned __int128)(+g2_14)))); //C
  PI(1736, (-(cv140_p(((unsigned char)8)) != (g2_11 ? p0 : g2_13)))); //C
  PF(1737, ((double)(((int)g2_8) + (((unsigned char)8) + h2_6)))); //C
  PI(1738, (cv141_p(((unsigned char)8)) || cv142(142, g2_13))); //C
  PI(1739, cv143(g2_11)); //C
  PI(1750, m150(g2_14, ((double)__builtin_infl()), cv146(b2_4.m), cv148(((long double)s2_2.m)), ((g2_8 == g2_14) != (!id2_15(vg2_16))), g2_11, (b2_10.m & s2_2.m), (((double)__builtin_infl()) <= g2_14), cv149(s2_2.m), p0)); //C
}
struct B3_1 { unsigned pre : 7; long m : 57; unsigned post : 5; };
struct S3_3 { long q; long m; char e; };
struct S3_3 s3_4 = { 1, 0L, 3 };
struct S3_5 { double dd; char c; float m; char e; };
static volatile unsigned vg3_7 = 4294967295u;
unsigned ar3_9[1] = { 0x64u };
struct S3_10 { char c; short d; float m; char e; };
static volatile unsigned __int128 vg3_12 = ((unsigned __int128)1431655765LL);
static volatile unsigned char vg3_15 = ((unsigned char)0);
static unsigned char id3_14(unsigned char x) { return x; }
struct S3_16 { char c; int m; char e; };
struct S3_18 { char c[3]; unsigned __int128 m; char e; };
struct S3_18 s3_19 = { { 1 }, ((unsigned __int128)2LL), 3 };
static unsigned __int128 cv151(unsigned __int128 x) { return x; }
static short cv152(unsigned char x) { short y = x; return y; }
static unsigned cv153(int pad, __int128 x) { (void)pad; return x; }
static long cv154(long double x) { return x; }
static unsigned long (*volatile cv155_p)(unsigned long);
static unsigned long cv155(unsigned long x) { return x; }
static unsigned long (*volatile cv155_p)(unsigned long) = cv155;
static short cv156(unsigned __int128 x) { short y = x; return y; }
static short m157(unsigned char a0, __int128 a1, unsigned char a2, _Bool a3, long a4, float a5, unsigned long a6, unsigned char a7, unsigned char a8, unsigned long a9, int a10, float a11, unsigned __int128 a12, long double a13, _Bool a14, int a15, long long a16, _Bool a17) { PI(1853, a0); PI(1854, a1); PI(1855, a2); PI(1856, a3); PI(1857, a4); PF(1858, a5); PI(1859, a6); PI(1860, a7); PI(1861, a8); PI(1862, a9); PI(1863, a10); PF(1864, a11); PI(1865, a12); PF(1866, a13); PI(1867, a14); PI(1868, a15); PI(1869, a16); PI(1870, a17); return a15; }
static long cv158(unsigned __int128 x) { long y = x; return y; }
static long long (*volatile cv159_p)(__int128);
static long long cv159(__int128 x) { return x; }
static long long (*volatile cv159_p)(__int128) = cv159;
static int cv160(__int128 x) { int y = x; return y; }
static float cv161(_Bool x) { return x; }
static unsigned __int128 (*volatile cv162_p)(unsigned char);
static unsigned __int128 cv162(unsigned char x) { return x; }
static unsigned __int128 (*volatile cv162_p)(unsigned char) = cv162;
static unsigned char cv163(unsigned x) { return x; }
static __int128 cv164(long x) { return x; }
static unsigned long cv165(unsigned x) { return x; }
static long long cv166(int pad, int x) { (void)pad; return x; }
static unsigned char cv167(int pad, short x) { (void)pad; return x; }
static unsigned cv168(unsigned x) { return x; }
static _Bool cv169(long double x) { return x; }
static unsigned m170(int a0, _Bool a1, float a2, unsigned __int128 a3, long a4, short a5, short a6, unsigned __int128 a7, unsigned a8, int a9, __int128 a10, long a11, long long a12, unsigned long a13) { PI(2073, a0); PI(2074, a1); PF(2075, a2); PI(2076, a3); PI(2077, a4); PI(2078, a5); PI(2079, a6); PI(2080, a7); PI(2081, a8); PI(2082, a9); PI(2083, a10); PI(2084, a11); PI(2085, a12); PI(2086, a13); return a13; }
static __int128 (*volatile cv171_p)(unsigned __int128);
static __int128 cv171(unsigned __int128 x) { return x; }
static __int128 (*volatile cv171_p)(unsigned __int128) = cv171;
static long (*volatile cv172_p)(unsigned);
static long cv172(unsigned x) { return x; }
static long (*volatile cv172_p)(unsigned) = cv172;
static unsigned cv173(unsigned long x) { return x; }
static __int128 cv174(__int128 x) { return x; }
static unsigned long cv175(int pad, unsigned long x) { (void)pad; return x; }
static unsigned cv176(int pad, __int128 x) { (void)pad; return x; }
static __int128 (*volatile cv177_p)(unsigned __int128);
static __int128 cv177(unsigned __int128 x) { return x; }
static __int128 (*volatile cv177_p)(unsigned __int128) = cv177;
static unsigned (*volatile cv178_p)(long long);
static unsigned cv178(long long x) { return x; }
static unsigned (*volatile cv178_p)(long long) = cv178;
static unsigned cv179(_Bool x) { return x; }
static unsigned (*volatile cv180_p)(double);
static unsigned cv180(double x) { return x; }
static unsigned (*volatile cv180_p)(double) = cv180;
static unsigned __int128 (*volatile cv181_p)(short);
static unsigned __int128 cv181(short x) { return x; }
static unsigned __int128 (*volatile cv181_p)(short) = cv181;
static _Bool cv182(unsigned __int128 x) { _Bool y = x; return y; }
static float cv183(float x) { return x; }
static double cv184(int pad, long long x) { (void)pad; return x; }
static float (*volatile cv185_p)(long long);
static float cv185(long long x) { return x; }
static float (*volatile cv185_p)(long long) = cv185;
static _Bool m186(_Bool a0, unsigned long a1, unsigned __int128 a2, __int128 a3, unsigned __int128 a4) { PI(2592, a0); PI(2593, a1); PI(2594, a2); PI(2595, a3); PI(2596, a4); return a2; }
static void f3(float p0) {
  struct B3_1 b3_2 = { 1, 4294967295L, 1 };
  struct S3_5 s3_6 = { 1, 1, (-__builtin_inff()), 3 };
  unsigned h3_8 = vg3_7;
  struct S3_10 s3_11 = { 1, 1, 0x1p-126f, 3 };
  unsigned __int128 h3_13 = vg3_12;
  struct S3_16 s3_17 = { 1, (-716941511), 3 };
  va(1750, "l", ((-h3_8) & (b3_2.m - ((short)0)))); //C
  PI(1851, ((~h3_13) % (2147483648UL * 4294967295u))); //C
  PI(1852, ((((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffffeULL) == (((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffffeULL))); //C
  PI(1871, m157((s3_19.m || ar3_9[0]), s3_4.m, cv152(id3_14(vg3_15)), ar3_9[0], (~ar3_9[0]), 2147483648UL, ((float)h3_8), ((short)0), p0, s3_11.m, (h3_13 >= s3_17.m), ((short)0), (h3_13 != s3_4.m), (h3_13 && s3_17.m), cv154(cv153(153, ((short)0))), (((unsigned)p0) ? ((int)2147483648UL) : (s3_4.m ^ s3_17.m)), (cv155_p(((short)0)) * cv156(s3_19.m)), ((unsigned long)((unsigned char)id3_14(vg3_15))))); //C
  va(1871, "Qldiildud", ((((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffffeULL) | (((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffffeULL)), cv158(id3_14(vg3_15)), s3_11.m, cv160(cv159_p(ar3_9[0])), id3_14(vg3_15), s3_4.m, s3_6.m, h3_8, cv161(s3_6.m)); //C
  va(1971, "Qluml", cv162_p(s3_4.m), ((long)(ar3_9[0] | 2147483648UL)), h3_8, (cv163(s3_17.m) ? (h3_8 % s3_17.m) : (h3_8 & 2147483648UL)), s3_4.m); //C
  PI(2072, ((short)(((unsigned char)2147483648UL) / (b3_2.m & (((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffffeULL))))); //C
  PI(2087, m170((4294967295u * cv165(4294967295u)), p0, (b3_2.m ^ 2147483648UL), cv167(167, cv166(166, ((short)0))), ((((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffffeULL) < ((short)0)), (id3_14(vg3_15) && s3_6.m), ((b3_2.m <= 2147483648UL) < ((long long)b3_2.m)), ((((short)0) != h3_13) % cv168(2147483648UL)), (-b3_2.m), s3_11.m, cv169(((short)0)), ((unsigned char)(h3_8 - ar3_9[0])), (~((short)0)), id3_14(vg3_15))); //C
  PI(2088, (id3_14(vg3_15) >= (ar3_9[0] + s3_4.m))); //C
  va(2088, "uilu", cv173(cv172_p(4294967295u)), (p0 >= ar3_9[0]), ((long)cv174(s3_17.m)), (cv175(175, h3_8) ? (((short)0) / s3_17.m) : cv176(176, h3_13))); //C
  PI(2189, cv177_p((+s3_19.m))); //C
  va(2189, "uiduQl", ((unsigned)h3_13), ((((short)0) + id3_14(vg3_15)) << ((_Bool)s3_6.m)), s3_6.m, h3_8, (h3_13 ^ s3_19.m), (+b3_2.m)); //C
  va(2289, "Qil", (((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffffeULL), ((short)0), s3_4.m); //C
  va(2389, "dil", p0, ((short)0), (b3_2.m + 4294967295u)); //C
  PI(2490, (b3_2.m != 2147483648UL)); //C
  va(2490, "dullui", (cv178_p(2147483648UL) / (2147483648UL * s3_11.m)), cv179(s3_17.m), s3_4.m, s3_4.m, ar3_9[0], (cv180_p(s3_4.m) != (s3_19.m % ar3_9[0]))); //C
  PI(2591, (cv182(cv181_p(s3_4.m)) >> ((unsigned long)(s3_17.m && ar3_9[0])))); //C
  PI(2597, m186((((int)s3_4.m) ? (s3_4.m ? ar3_9[0] : h3_8) : (!p0)), ((long)(ar3_9[0] == 2147483648UL)), ((b3_2.m >= s3_4.m) * b3_2.m), s3_19.m, (ar3_9[0] < p0))); //C
}
static volatile unsigned vg4_1 = 0x2000u;
short ar4_4[3] = { ((short)127), ((short)33), ((short)21845) };
struct B4_5 { unsigned pre : 31; long long m : 45; unsigned post : 5; };
struct B4_5 b4_6 = { 1, 1431655765LL, 1 };
struct S4_7 { long q; unsigned long m; char e; };
struct S4_7 s4_8 = { 1, 65535UL, 3 };
static volatile unsigned __int128 vg4_9 = (((unsigned __int128)0x0ULL << 64) | 0x8000000000000000ULL);
static double cv187(_Bool x) { double y = x; return y; }
static int cv188(double x) { int y = x; return y; }
static float (*volatile cv189_p)(long);
static float cv189(long x) { return x; }
static float (*volatile cv189_p)(long) = cv189;
static _Bool (*volatile cv190_p)(__int128);
static _Bool cv190(__int128 x) { return x; }
static _Bool (*volatile cv190_p)(__int128) = cv190;
static unsigned char (*volatile cv191_p)(long);
static unsigned char cv191(long x) { return x; }
static unsigned char (*volatile cv191_p)(long) = cv191;
static __int128 (*volatile cv192_p)(unsigned);
static __int128 cv192(unsigned x) { return x; }
static __int128 (*volatile cv192_p)(unsigned) = cv192;
static double (*volatile cv193_p)(float);
static double cv193(float x) { return x; }
static double (*volatile cv193_p)(float) = cv193;
static unsigned cv194(long long x) { unsigned y = x; return y; }
static unsigned cv195(__int128 x) { return x; }
static long double cv196(int pad, short x) { (void)pad; return x; }
static unsigned char (*volatile cv197_p)(unsigned long);
static unsigned char cv197(unsigned long x) { return x; }
static unsigned char (*volatile cv197_p)(unsigned long) = cv197;
static long long cv198(int pad, short x) { (void)pad; return x; }
static long double m199(long a0) { PI(2803, a0); return a0; }
static double (*volatile cv200_p)(_Bool);
static double cv200(_Bool x) { return x; }
static double (*volatile cv200_p)(_Bool) = cv200;
static unsigned cv201(unsigned __int128 x) { return x; }
static unsigned long cv202(unsigned __int128 x) { return x; }
static long double cv203(long double x) { return x; }
static long long cv204(int pad, long double x) { (void)pad; return x; }
static long double (*volatile cv205_p)(long long);
static long double cv205(long long x) { return x; }
static long double (*volatile cv205_p)(long long) = cv205;
static unsigned long cv206(float x) { unsigned long y = x; return y; }
static unsigned long (*volatile cv207_p)(long long);
static unsigned long cv207(long long x) { return x; }
static unsigned long (*volatile cv207_p)(long long) = cv207;
static double cv208(int pad, double x) { (void)pad; return x; }
static long long cv209(long long x) { long long y = x; return y; }
static double cv210(unsigned long x) { return x; }
static long cv211(__int128 x) { return x; }
static long (*volatile cv212_p)(unsigned);
static long cv212(unsigned x) { return x; }
static long (*volatile cv212_p)(unsigned) = cv212;
static long cv213(unsigned char x) { long y = x; return y; }
static unsigned cv214(double x) { unsigned y = x; return y; }
static double cv215(float x) { return x; }
static double m216(unsigned __int128 a0, float a1, _Bool a2, float a3, long double a4, __int128 a5, unsigned a6, unsigned char a7, long double a8, int a9, double a10, unsigned __int128 a11, long double a12, _Bool a13, long double a14, unsigned long a15, long long a16, unsigned long a17) { PI(2805, a0); PF(2806, a1); PI(2807, a2); PF(2808, a3); PF(2809, a4); PI(2810, a5); PI(2811, a6); PI(2812, a7); PF(2813, a8); PI(2814, a9); PF(2815, a10); PI(2816, a11); PF(2817, a12); PI(2818, a13); PF(2819, a14); PI(2820, a15); PI(2821, a16); PI(2822, a17); return a9; }
static unsigned long cv217(unsigned __int128 x) { return x; }
static unsigned long m218(long double a0, long double a1, float a2, double a3, float a4, unsigned a5, _Bool a6, long long a7) { PF(2824, a0); PF(2825, a1); PF(2826, a2); PF(2827, a3); PF(2828, a4); PI(2829, a5); PI(2830, a6); PI(2831, a7); return a1; }
static float cv219(long long x) { return x; }
static short cv220(int pad, unsigned __int128 x) { (void)pad; return x; }
static float cv221(long long x) { float y = x; return y; }
static long cv222(int pad, long x) { (void)pad; return x; }
static unsigned char (*volatile cv223_p)(int);
static unsigned char cv223(int x) { return x; }
static unsigned char (*volatile cv223_p)(int) = cv223;
static _Bool (*volatile cv224_p)(int);
static _Bool cv224(int x) { return x; }
static _Bool (*volatile cv224_p)(int) = cv224;
static long m225(float a0, long a1, short a2, long double a3, short a4, unsigned long a5, unsigned __int128 a6, unsigned __int128 a7) { PF(3036, a0); PI(3037, a1); PI(3038, a2); PF(3039, a3); PI(3040, a4); PI(3041, a5); PI(3042, a6); PI(3043, a7); return a4; }
static _Bool cv226(int x) { return x; }
static unsigned long (*volatile cv227_p)(__int128);
static unsigned long cv227(__int128 x) { return x; }
static unsigned long (*volatile cv227_p)(__int128) = cv227;
static unsigned (*volatile cv228_p)(int);
static unsigned cv228(int x) { return x; }
static unsigned (*volatile cv228_p)(int) = cv228;
static double (*volatile cv229_p)(int);
static double cv229(int x) { return x; }
static double (*volatile cv229_p)(int) = cv229;
static long (*volatile cv230_p)(long long);
static long cv230(long long x) { return x; }
static long (*volatile cv230_p)(long long) = cv230;
static unsigned __int128 cv231(int pad, short x) { (void)pad; return x; }
static long double m232(__int128 a0, double a1, int a2, unsigned long a3, unsigned __int128 a4, unsigned a5, int a6, int a7, _Bool a8, long long a9, unsigned long a10, __int128 a11, float a12, float a13) { PI(3145, a0); PF(3146, a1); PI(3147, a2); PI(3148, a3); PI(3149, a4); PI(3150, a5); PI(3151, a6); PI(3152, a7); PI(3153, a8); PI(3154, a9); PI(3155, a10); PI(3156, a11); PF(3157, a12); PF(3158, a13); return a5; }
static void f4(void) {
  unsigned a4_2 = vg4_1; unsigned *pa4_3 = &a4_2; sinkp(pa4_3);
  unsigned __int128 a4_10 = vg4_9; unsigned __int128 *pa4_11 = &a4_10; sinkp(pa4_11);
  static unsigned long sl4_12 = 1UL;
  PI(2598, ((__int128)(-(a4_2 * 0x1p-1L)))); //C
  PF(2599, cv189_p(cv188(cv187((-8))))); //C
  va(2599, "QLiliiuQu", ((unsigned __int128)b4_6.m), ((long double)cv190_p(b4_6.m)), (0L < sl4_12), 0L, cv191_p((-8)), (((unsigned)a4_2) < 0x1p-1L), ((0x1p-16382L > ar4_4[2]) * a4_2), (+((*pa4_11) ^ (-8))), cv195(cv194((-8)))); //C
  va(2699, "iQiLlimli", ((_Bool)0), ((unsigned __int128)cv196(196, sl4_12)), cv197_p(0L), 0x1p-1L, ((long long)((_Bool)0)), (-8), (sl4_12 - sl4_12), (((_Bool)0) + 0L), (b4_6.m <= ar4_4[2])); //C
  PI(2800, cv198(198, s4_8.m)); //C
  PI(2801, (-(sl4_12 * s4_8.m))); //C
  PI(2802, (s4_8.m ^ a4_2)); //C
  PF(2804, m199(ar4_4[2])); //C
  PF(2823, m216((a4_2 >= sl4_12), cv200_p(ar4_4[2]), s4_8.m, ((_Bool)0), cv201(0L), (-ar4_4[2]), (cv202(sl4_12) <= s4_8.m), a4_2, cv204(204, cv203(sl4_12)), ((float)cv206(b4_6.m)), cv207_p(sl4_12), (~(-8)), b4_6.m, cv210(cv209(a4_2)), 0x1p-1L, ((_Bool)0x1p-16382L), cv212_p(a4_2), cv215(cv214(a4_2)))); //C
  PI(2832, m218((s4_8.m + s4_8.m), cv217(a4_2), 0x1p-16382L, ar4_4[2], a4_2, (s4_8.m % s4_8.m), ((0L | sl4_12) <= (a4_2 ^ 0L)), (((_Bool)0) ? sl4_12 : sl4_12))); //C
  va(2832, "dim", cv219(a4_2), (+(0x1p-1L != ((_Bool)0))), s4_8.m); //C
  PI(2933, ((((_Bool)0) - 0L) == (0L && 0x1p-16382L))); //C
  va(2933, "dii", cv221(b4_6.m), ((_Bool)0), ((_Bool)0)); //C
  PI(3034, (!(ar4_4[2] + (*pa4_11)))); //C
  PF(3035, (0x1p-1L * (-8))); //C
  PI(3044, m225(ar4_4[2], (0L - ((_Bool)0)), sl4_12, cv222(222, ((_Bool)0)), s4_8.m, cv223_p(b4_6.m), (cv224_p(s4_8.m) != (*pa4_11)), (((unsigned char)0x1p-16382L) == (0x1p-1L > 0x1p-16382L)))); //C
  va(3044, "Li", (b4_6.m - 0x1p-16382L), cv226(sl4_12)); //C
  PF(3159, m232(((*pa4_11) + a4_2), (~((_Bool)0)), (sl4_12 < 0x1p-16382L), (((_Bool)0) - ar4_4[2]), (*pa4_11), cv227_p((((_Bool)0) ^ sl4_12)), ar4_4[2], ((0x1p-1L ? ar4_4[2] : s4_8.m) - cv228_p(s4_8.m)), cv229_p((ar4_4[2] < sl4_12)), (((long long)(-8)) ^ (0x1p-16382L >= 0x1p-16382L)), (0x1p-1L / s4_8.m), cv230_p(((-8) | b4_6.m)), ((-8) / sl4_12), ((((_Bool)0) ^ a4_2) != cv231(231, (-8))))); //C
}
unsigned long g5_1 = 1UL;
static volatile __int128 vg5_3 = ((__int128)(-3LL));
long long ar5_6[3] = { 0LL, 255LL, 2LL };
static volatile unsigned vg5_7 = 2;
struct S5_10 { double dd; char c; float m; char e; };
struct B5_12 { unsigned long pre : 57; _Bool m : 1; unsigned post : 17; };
struct B5_12 b5_13 = { 1, ((_Bool)0), 1 };
struct B5_14 { unsigned pre : 13; unsigned char m : 3; unsigned post : 17; };
static volatile _Bool vg5_16 = ((_Bool)1);
int ar5_18[5] = { (-1), (-2147483647 - 1), (-1), 64, 0 };
static volatile long vg5_19 = 2;
static volatile long vg5_22 = 255L;
static long id5_21(long x) { return x; }
static volatile unsigned char vg5_24 = 0;
static long cv233(short x) { long y = x; return y; }
static unsigned __int128 cv234(unsigned char x) { unsigned __int128 y = x; return y; }
static long double cv235(int pad, int x) { (void)pad; return x; }
static float cv236(double x) { float y = x; return y; }
static unsigned cv237(int pad, long long x) { (void)pad; return x; }
static long cv238(int x) { return x; }
static double m239(_Bool a0, unsigned __int128 a1, long long a2, long a3, int a4, unsigned __int128 a5, long long a6) { PI(3260, a0); PI(3261, a1); PI(3262, a2); PI(3263, a3); PI(3264, a4); PI(3265, a5); PI(3266, a6); return a3; }
static unsigned char m240(unsigned __int128 a0, short a1) { PI(3268, a0); PI(3269, a1); return a0; }
static float cv241(int pad, unsigned long x) { (void)pad; return x; }
static short cv242(_Bool x) { return x; }
static long (*volatile cv243_p)(unsigned long);
static long cv243(unsigned long x) { return x; }
static long (*volatile cv243_p)(unsigned long) = cv243;
static long long (*volatile cv244_p)(long long);
static long long cv244(long long x) { return x; }
static long long (*volatile cv244_p)(long long) = cv244;
static __int128 cv245(unsigned __int128 x) { __int128 y = x; return y; }
static short cv246(unsigned long x) { return x; }
static unsigned char cv247(int x) { unsigned char y = x; return y; }
static float cv248(short x) { float y = x; return y; }
static _Bool cv249(float x) { return x; }
static short m250(float a0, long double a1, long double a2, long double a3, float a4, long a5, double a6, unsigned char a7, unsigned char a8, unsigned long a9, double a10, long a11, long a12, unsigned a13, unsigned char a14, long double a15, double a16, unsigned a17) { PF(3375, a0); PF(3376, a1); PF(3377, a2); PF(3378, a3); PF(3379, a4); PI(3380, a5); PF(3381, a6); PI(3382, a7); PI(3383, a8); PI(3384, a9); PF(3385, a10); PI(3386, a11); PI(3387, a12); PI(3388, a13); PI(3389, a14); PF(3390, a15); PF(3391, a16); PI(3392, a17); return a3; }
static float cv251(int x) { return x; }
static double cv252(_Bool x) { return x; }
static unsigned long cv253(unsigned char x) { return x; }
static long cv254(long long x) { return x; }
static unsigned long cv255(unsigned char x) { unsigned long y = x; return y; }
static unsigned __int128 cv256(int pad, _Bool x) { (void)pad; return x; }
static __int128 cv257(int pad, unsigned long x) { (void)pad; return x; }
static unsigned __int128 cv258(int pad, _Bool x) { (void)pad; return x; }
static int cv259(__int128 x) { int y = x; return y; }
static short cv260(long double x) { return x; }
static int cv261(int x) { return x; }
static long (*volatile cv262_p)(unsigned __int128);
static long cv262(unsigned __int128 x) { return x; }
static long (*volatile cv262_p)(unsigned __int128) = cv262;
static _Bool cv263(int pad, long double x) { (void)pad; return x; }
static _Bool cv264(short x) { _Bool y = x; return y; }
static unsigned cv265(int pad, unsigned __int128 x) { (void)pad; return x; }
static float m266(long double a0, unsigned char a1, unsigned a2, float a3, unsigned char a4, unsigned long a5, unsigned char a6, unsigned a7, double a8, long long a9) { PF(3499, a0); PI(3500, a1); PI(3501, a2); PF(3502, a3); PI(3503, a4); PI(3504, a5); PI(3505, a6); PI(3506, a7); PF(3507, a8); PI(3508, a9); return a3; }
static int cv267(long x) { return x; }
static void f5(void) {
  double ar5_2[2] = { 0xffffffffp0, 0x1000001p0 };
  __int128 a5_4 = vg5_3; __int128 *pa5_5 = &a5_4; sinkp(pa5_5);
  unsigned i5_8 = vg5_7;
  static short sl5_9 = ((short)0);
  struct S5_10 s5_11 = { 1, 1, 0x1p-1f, 3 };
  struct B5_14 b5_15 = { 1, ((unsigned char)3), 1 };
  _Bool h5_17 = vg5_16;
  long i5_20 = vg5_19;
  float ar5_23[1] = { (-0x3p-1f) };
  unsigned char i5_25 = vg5_24;
  va(3159, "lQiiimqdLdd", cv233(id5_21(vg5_22)), cv234(ar5_6[i5_8]), ((_Bool)(1LL - 1LL)), (((*pa5_5) <= h5_17) || sl5_9), (*(ar5_18 + i5_20)), g5_1, ((*pa5_5) & b5_15.m), (ar5_2[1] + id5_21(vg5_22)), cv235(235, ((*pa5_5) > ar5_6[i5_8])), cv236((b5_13.m ? id5_21(vg5_22) : h5_17)), ar5_2[1]); //C
  PF(3267, m239((((*(ar5_23 + i5_25)) / ar5_2[1]) < (~ar5_6[i5_8])), ((unsigned __int128)((long double)h5_17)), ((int)ar5_6[i5_8]), ((g5_1 == 4294967296UL) != (ar5_2[1] ? sl5_9 : (*(ar5_23 + i5_25)))), s5_11.m, cv237(237, (!h5_17)), cv238(b5_15.m))); //C
  PI(3270, m240((ar5_2[1] > sl5_9), g5_1)); //C
  PI(3271, cv242(((long)cv241(241, id5_21(vg5_22))))); //C
  va(3271, "l", (cv243_p(sl5_9) ? ((_Bool)b5_15.m) : cv244_p(g5_1))); //C
  PI(3372, cv245(h5_17)); //C
  PI(3373, ((long long)(((*(ar5_18 + i5_20)) >= (*(ar5_23 + i5_25))) & ((*(ar5_18 + i5_20)) == sl5_9)))); //C
  PF(3374, (sl5_9 ? h5_17 : (*(ar5_23 + i5_25)))); //C
  PI(3393, m250(s5_11.m, 4294967296UL, sl5_9, b5_13.m, ((*pa5_5) ? b5_13.m : 4294967296UL), cv246((g5_1 + b5_13.m)), ar5_2[1], s5_11.m, ((!ar5_6[i5_8]) | (((unsigned __int128)5LL) != (*pa5_5))), (b5_13.m <= s5_11.m), (sl5_9 >= 1LL), cv247(b5_15.m), (*(ar5_18 + i5_20)), (s5_11.m == 1LL), cv249(ar5_2[1]), ((_Bool)(*pa5_5)), ((double)s5_11.m), (h5_17 || ar5_6[i5_8]))); //C
  PI(3394, (h5_17 < s5_11.m)); //C
  PI(3395, (!(h5_17 != (1LL <= g5_1)))); //C
  PI(3396, (4294967296UL * ((unsigned __int128)5LL))); //C
  PI(3397, ((*(ar5_18 + i5_20)) % ar5_6[i5_8])); //C
  PI(3398, (cv255(cv254(b5_15.m)) < ((h5_17 - h5_17) ? (b5_15.m ? g5_1 : id5_21(vg5_22)) : (ar5_6[i5_8] | 4294967296UL)))); //C
  va(3398, "iQiiqllmmiii", ((g5_1 || b5_15.m) << b5_15.m), (cv256(256, 1LL) & (b5_15.m >= id5_21(vg5_22))), ((*(ar5_18 + i5_20)) & sl5_9), ((*(ar5_23 + i5_25)) && ar5_6[i5_8]), cv257(257, (4294967296UL % ar5_6[i5_8])), ar5_6[i5_8], ar5_6[i5_8], ((*(ar5_18 + i5_20)) * ((*(ar5_23 + i5_25)) ? g5_1 : g5_1)), (cv258(258, b5_15.m) ? (~4294967296UL) : cv259(4294967296UL)), ((int)id5_21(vg5_22)), cv261(cv260(b5_15.m)), ((-g5_1) || (ar5_6[i5_8] % id5_21(vg5_22)))); //C
  PF(3509, m266(cv263(263, cv262_p(g5_1)), h5_17, sl5_9, b5_13.m, (b5_13.m == g5_1), b5_13.m, b5_13.m, ar5_2[1], b5_13.m, cv265(265, cv264(sl5_9)))); //C
  PI(3510, ((unsigned long)((*pa5_5) && ar5_6[i5_8]))); //C
  PI(3511, cv267((-sl5_9))); //C
}
struct S6_1 { long q; long long m; char e; };
struct S6_1 s6_2 = { 1, 32LL, 3 };
static volatile __int128 vg6_3 = ((__int128)1LL);
volatile double g6_6 = 0x0p0;
struct B6_7 { unsigned long pre : 40; unsigned long m : 34; unsigned post : 5; };
struct B6_7 b6_8 = { 1, 32UL, 1 };
static volatile unsigned vg6_9 = 0x100u;
struct S6_12 { long q; unsigned long m; char e; };
struct S6_12 s6_13 = { 1, 255UL, 3 };
static volatile float vg6_15 = 0x1p-126f;
float g6_19 = 0x3p-1f;
static unsigned char cv268(int pad, long x) { (void)pad; return x; }
static unsigned (*volatile cv269_p)(_Bool);
static unsigned cv269(_Bool x) { return x; }
static unsigned (*volatile cv269_p)(_Bool) = cv269;
static float cv270(_Bool x) { float y = x; return y; }
static int cv271(_Bool x) { int y = x; return y; }
static __int128 cv272(_Bool x) { return x; }
static long long (*volatile cv273_p)(unsigned __int128);
static long long cv273(unsigned __int128 x) { return x; }
static long long (*volatile cv273_p)(unsigned __int128) = cv273;
static short cv274(_Bool x) { short y = x; return y; }
static long long cv275(int pad, double x) { (void)pad; return x; }
static long double m276(unsigned a0, int a1, unsigned char a2, long a3, _Bool a4, unsigned char a5, long long a6, unsigned a7) { PI(3518, a0); PI(3519, a1); PI(3520, a2); PI(3521, a3); PI(3522, a4); PI(3523, a5); PI(3524, a6); PI(3525, a7); return a0; }
static short (*volatile cv277_p)(unsigned);
static short cv277(unsigned x) { return x; }
static short (*volatile cv277_p)(unsigned) = cv277;
static long long cv278(_Bool x) { long long y = x; return y; }
static unsigned __int128 cv279(unsigned char x) { unsigned __int128 y = x; return y; }
static unsigned __int128 cv280(int pad, unsigned char x) { (void)pad; return x; }
static double cv281(int pad, long double x) { (void)pad; return x; }
static double cv282(long double x) { return x; }
static _Bool cv283(_Bool x) { _Bool y = x; return y; }
static unsigned char cv284(int pad, __int128 x) { (void)pad; return x; }
static unsigned char cv285(int x) { return x; }
static short cv286(int pad, float x) { (void)pad; return x; }
static long cv287(int pad, int x) { (void)pad; return x; }
static void f6(void) {
  __int128 a6_4 = vg6_3; __int128 *pa6_5 = &a6_4; sinkp(pa6_5);
  unsigned a6_10 = vg6_9; unsigned *pa6_11 = &a6_10; sinkp(pa6_11);
  struct S6_12 *ps6_14 = &s6_13;
  float a6_16 = vg6_15; float *pa6_17 = &a6_16; sinkp(pa6_17);
  double ar6_18[5] = { 0x1p32, (-0x1fffffffffffffp971), 0x1fffffffffffffp-1, 0x0p0, (-0x1p-1074) };
  PI(3512, (((_Bool)a6_4) ^ ((long long)a6_4))); //C
  PI(3513, cv268(268, (((long)ar6_18[2]) & ((_Bool)1)))); //C
  PI(3514, ((unsigned char)((_Bool)1))); //C
  PI(3515, ((((_Bool)1) > (*pa6_17)) | (*pa6_11))); //C
  PI(3516, cv269_p((127 <= (*pa6_11)))); //C
  PI(3517, (((short)((unsigned char)32)) + s6_2.m)); //C
  PF(3526, m276((s6_2.m + s6_2.m), cv271(cv270(((_Bool)1))), (b6_8.m && a6_4), ((((short)18446744073709551613UL) < ar6_18[2]) | ((unsigned char)32)), ((unsigned long)((unsigned char)2)), ((unsigned)cv273_p(127)), (((_Bool)1) < ((short)18446744073709551613UL)), cv275(275, cv274(((unsigned long)((unsigned char)2)))))); //C
  va(3526, "diimimL", ((double)(((_Bool)1) - ((unsigned long)((unsigned char)2)))), ((unsigned char)((unsigned char)32)), (s6_2.m < ((unsigned char)32)), (127 & b6_8.m), (((_Bool)1) * ((_Bool)1)), ((unsigned long)((unsigned char)2)), ((long double)g6_19)); //C
  PI(3627, cv278(((ps6_14->m ^ ((unsigned char)32)) * (b6_8.m << ((unsigned long)((unsigned char)2)))))); //C
  PI(3628, ((__int128)(((float)(*pa6_11)) == g6_19))); //C
  PI(3629, ((*pa6_17) != ar6_18[2])); //C
  va(3629, "QuQqdmiqmi", (-cv279(g6_19)), ((unsigned)g6_19), cv280(280, ((_Bool)1)), a6_4, cv282(cv281(281, (*pa6_11))), ((unsigned long)((unsigned char)2)), cv283(((unsigned char)32)), ((*pa6_11) ? a6_4 : s6_2.m), (ps6_14->m ? b6_8.m : ((unsigned char)32)), ((((unsigned char)32) != ((short)18446744073709551613UL)) <= ((*pa6_17) / g6_19))); //C
  PI(3730, (b6_8.m ^ 127)); //C
  PI(3731, cv284(284, (ps6_14->m % ((_Bool)1)))); //C
  va(3731, "iudmidiii", cv285(((unsigned char)32)), (*pa6_11), (*pa6_17), (+b6_8.m), (g6_19 <= (~((unsigned char)32))), g6_19, cv286(286, ((*pa6_11) && g6_6)), (g6_19 >= ps6_14->m), ((ps6_14->m / 127) != ar6_18[2])); //C
  PI(3832, ((long)(~ps6_14->m))); //C
  PI(3833, (cv287(287, ((_Bool)s6_2.m)) - ((*pa6_11) * (ar6_18[2] ? (*pa6_11) : ((_Bool)1))))); //C
  va(3833, "i", (((short)18446744073709551613UL) <= a6_4)); //C
}
struct S7_1 { char c; short d; int m; char e; };
struct S7_1 s7_2 = { 1, 1, 1048576, 3 };
static volatile unsigned long vg7_3 = 2147483647UL;
struct B7_6 { int m : 29; unsigned post : 1; };
static volatile float vg7_8 = 0x7fffffp-1f;
double ar7_11[4] = { 0x5p-1, 0xap0, 0x1p-1, 0x1000001p0 };
struct S7_12 { char c; short d; _Bool m; char e; };
struct S7_12 s7_13 = { 1, 1, ((_Bool)1), 3 };
short ar7_14[2] = { ((short)255), ((short)32766) };
struct S7_15 { long q; long m; char e; };
static unsigned char cv288(float x) { return x; }
static unsigned __int128 cv289(unsigned x) { unsigned __int128 y = x; return y; }
static long long cv290(int x) { long long y = x; return y; }
static double m291(unsigned a0) { PI(3937, a0); return a0; }
static long cv292(long long x) { long y = x; return y; }
static float cv293(float x) { float y = x; return y; }
static long double cv294(float x) { long double y = x; return y; }
static long cv295(__int128 x) { long y = x; return y; }
static long double (*volatile cv296_p)(int);
static long double cv296(int x) { return x; }
static long double (*volatile cv296_p)(int) = cv296;
static unsigned __int128 m297(unsigned __int128 a0, __int128 a1, float a2, _Bool a3, unsigned long a4, unsigned long a5, short a6) { PI(3940, a0); PI(3941, a1); PF(3942, a2); PI(3943, a3); PI(3944, a4); PI(3945, a5); PI(3946, a6); return a0; }
static unsigned cv298(unsigned long x) { return x; }
static long long m299(__int128 a0, long double a1) { PI(3950, a0); PF(3951, a1); return a1; }
static __int128 (*volatile cv300_p)(unsigned);
static __int128 cv300(unsigned x) { return x; }
static __int128 (*volatile cv300_p)(unsigned) = cv300;
static double cv301(int pad, long x) { (void)pad; return x; }
static unsigned long cv302(unsigned __int128 x) { unsigned long y = x; return y; }
static __int128 (*volatile cv303_p)(long long);
static __int128 cv303(long long x) { return x; }
static __int128 (*volatile cv303_p)(long long) = cv303;
static unsigned char (*volatile cv304_p)(unsigned);
static unsigned char cv304(unsigned x) { return x; }
static unsigned char (*volatile cv304_p)(unsigned) = cv304;
static unsigned m305(__int128 a0, int a1, short a2, unsigned long a3, __int128 a4, long long a5, long a6, _Bool a7, __int128 a8, float a9, long long a10, double a11) { PI(3953, a0); PI(3954, a1); PI(3955, a2); PI(3956, a3); PI(3957, a4); PI(3958, a5); PI(3959, a6); PI(3960, a7); PI(3961, a8); PF(3962, a9); PI(3963, a10); PF(3964, a11); return a8; }
static double cv306(int pad, long double x) { (void)pad; return x; }
static unsigned char cv307(long x) { unsigned char y = x; return y; }
static int cv308(float x) { int y = x; return y; }
static unsigned __int128 (*volatile cv309_p)(long);
static unsigned __int128 cv309(long x) { return x; }
static unsigned __int128 (*volatile cv309_p)(long) = cv309;
static int (*volatile cv310_p)(long double);
static int cv310(long double x) { return x; }
static int (*volatile cv310_p)(long double) = cv310;
static float (*volatile cv311_p)(long long);
static float cv311(long long x) { return x; }
static float (*volatile cv311_p)(long long) = cv311;
static short m312(_Bool a0, short a1, unsigned long a2, long a3, unsigned __int128 a4) { PI(4068, a0); PI(4069, a1); PI(4070, a2); PI(4071, a3); PI(4072, a4); return a1; }
static __int128 cv313(long x) { return x; }
static short cv314(int pad, _Bool x) { (void)pad; return x; }
static unsigned cv315(long x) { return x; }
static long double m316(double a0, long double a1, long a2, double a3, long long a4, double a5, int a6) { PF(4074, a0); PF(4075, a1); PI(4076, a2); PF(4077, a3); PI(4078, a4); PF(4079, a5); PI(4080, a6); return a1; }
static unsigned char cv317(int pad, unsigned __int128 x) { (void)pad; return x; }
static unsigned char cv318(float x) { unsigned char y = x; return y; }
static float (*volatile cv319_p)(float);
static float cv319(float x) { return x; }
static float (*volatile cv319_p)(float) = cv319;
static _Bool cv320(int x) { return x; }
static float cv321(unsigned char x) { float y = x; return y; }
static void f7(void) {
  unsigned long a7_4 = vg7_3; unsigned long *pa7_5 = &a7_4; sinkp(pa7_5);
  struct B7_6 b7_7 = { 32767, 1 };
  float a7_9 = vg7_8; float *pa7_10 = &a7_9; sinkp(pa7_10);
  struct S7_15 s7_16 = { 1, 32L, 3 };
  PI(3934, cv288((s7_16.m >= ar7_11[2]))); //C
  PI(3935, ((+(a7_4 <= 1681)) % b7_7.m)); //C
  PI(3936, (+cv289(s7_2.m))); //C
  PF(3938, m291(cv290(b7_7.m))); //C
  PI(3939, ((unsigned)(((long double)((short)128)) ? ((long double)((short)128)) : ((long double)((_Bool)1))))); //C
  PI(3947, m297(cv292((*pa7_10)), ((*pa7_10) != 1681), cv293((((long double)((_Bool)1)) <= s7_2.m)), (((long double)((short)128)) > (*pa7_10)), (((*pa7_10) < b7_7.m) % (((long double)((short)128)) >= s7_16.m)), ar7_14[1], cv296_p(cv295(s7_13.m)))); //C
  PI(3948, (~(b7_7.m && s7_13.m))); //C
  PI(3949, (0x0p0L > s7_16.m)); //C
  PI(3952, m299(((unsigned)((unsigned __int128)1681)), cv298(s7_13.m))); //C
  PI(3965, m305(cv300_p(((float)s7_16.m)), cv301(301, s7_16.m), cv302(b7_7.m), s7_2.m, cv303_p(ar7_14[1]), ((unsigned long)(ar7_14[1] * ar7_11[2])), (*pa7_10), 1681, 1681, (s7_13.m + a7_4), (((short)((unsigned __int128)2147483648LL)) <= 1681), cv304_p(1681))); //C
  va(3965, "didLi", cv306(306, (((long double)((_Bool)1)) > b7_7.m)), (!s7_13.m), (*pa7_10), 0x0p0L, cv308(cv307(a7_4))); //C
  PF(4066, (((long double)((_Bool)1)) / s7_2.m)); //C
  PI(4067, (ar7_14[1] % b7_7.m)); //C
  PI(4073, m312((b7_7.m / s7_2.m), (cv310_p(s7_2.m) & s7_13.m), (s7_13.m ^ b7_7.m), (0x0p0L || s7_13.m), s7_13.m)); //C
  PF(4081, m316(s7_2.m, 0x0p0L, cv314(314, ((_Bool)b7_7.m)), s7_13.m, ((short)(a7_4 > a7_4)), s7_16.m, ar7_14[1])); //C
  PF(4082, (ar7_11[2] - s7_13.m)); //C
  va(4082, "iLdiiLL", (~cv317(317, b7_7.m)), (s7_16.m ? 0x0p0L : ((long double)((_Bool)1))), ((double)cv318(((long double)((short)128)))), (+b7_7.m), cv320((s7_16.m / s7_2.m)), (((long double)((_Bool)1)) - ((long double)((short)128))), (((long double)((_Bool)1)) / cv321(s7_13.m))); //C
  PI(4183, ((((long double)((_Bool)1)) && (s7_13.m < b7_7.m)) != ((b7_7.m > s7_16.m) <= a7_4))); //C
}
static double g8_1 = 0x1p64;
static volatile double vg8_2 = 0x3p-1;
struct S8_5 { double dd; char c; _Bool m; char e; };
struct S8_7 { char c[3]; short m; char e; };
struct B8_9 { short m : 3; unsigned post : 5; };
static volatile float vg8_11 = 0xffffffp-149f;
struct S8_15 { long q; double m; char e; };
struct S8_15 s8_16 = { 1, (-0x7p-2), 3 };
static float g8_18 = (-0xffffffp104f);
static unsigned char (*volatile cv322_p)(unsigned __int128);
static unsigned char cv322(unsigned __int128 x) { return x; }
static unsigned char (*volatile cv322_p)(unsigned __int128) = cv322;
static _Bool cv323(float x) { _Bool y = x; return y; }
static unsigned char cv324(unsigned long x) { unsigned char y = x; return y; }
static long long cv325(short x) { return x; }
static short (*volatile cv326_p)(unsigned __int128);
static short cv326(unsigned __int128 x) { return x; }
static short (*volatile cv326_p)(unsigned __int128) = cv326;
static _Bool cv327(double x) { _Bool y = x; return y; }
static __int128 (*volatile cv328_p)(long);
static __int128 cv328(long x) { return x; }
static __int128 (*volatile cv328_p)(long) = cv328;
static int cv329(int pad, unsigned x) { (void)pad; return x; }
static unsigned long m330(long long a0, __int128 a1, unsigned char a2, unsigned __int128 a3, unsigned a4) { PI(4287, a0); PI(4288, a1); PI(4289, a2); PI(4290, a3); PI(4291, a4); return a4; }
static long (*volatile cv331_p)(long long);
static long cv331(long long x) { return x; }
static long (*volatile cv331_p)(long long) = cv331;
static long long (*volatile cv332_p)(long long);
static long long cv332(long long x) { return x; }
static long long (*volatile cv332_p)(long long) = cv332;
static int cv333(int pad, long double x) { (void)pad; return x; }
static short (*volatile cv334_p)(short);
static short cv334(short x) { return x; }
static short (*volatile cv334_p)(short) = cv334;
static int cv335(_Bool x) { int y = x; return y; }
static unsigned char (*volatile cv336_p)(_Bool);
static unsigned char cv336(_Bool x) { return x; }
static unsigned char (*volatile cv336_p)(_Bool) = cv336;
static unsigned __int128 cv337(__int128 x) { return x; }
static long (*volatile cv338_p)(float);
static long cv338(float x) { return x; }
static long (*volatile cv338_p)(float) = cv338;
static unsigned long (*volatile cv339_p)(int);
static unsigned long cv339(int x) { return x; }
static unsigned long (*volatile cv339_p)(int) = cv339;
static long long cv340(short x) { return x; }
static unsigned long cv341(short x) { return x; }
static double cv342(long double x) { double y = x; return y; }
static float cv343(float x) { float y = x; return y; }
static double cv344(int pad, unsigned x) { (void)pad; return x; }
static unsigned char cv345(int pad, unsigned char x) { (void)pad; return x; }
static __int128 cv346(__int128 x) { __int128 y = x; return y; }
static unsigned char cv347(int pad, long x) { (void)pad; return x; }
static long long cv348(int pad, float x) { (void)pad; return x; }
static unsigned cv349(long double x) { return x; }
static long double m350(unsigned a0, _Bool a1, unsigned long a2, unsigned long a3, long long a4, long double a5, unsigned long a6, short a7, unsigned char a8, float a9, double a10, double a11, __int128 a12, unsigned __int128 a13, long a14, double a15, float a16, unsigned a17) { PI(4397, a0); PI(4398, a1); PI(4399, a2); PI(4400, a3); PI(4401, a4); PF(4402, a5); PI(4403, a6); PI(4404, a7); PI(4405, a8); PF(4406, a9); PF(4407, a10); PF(4408, a11); PI(4409, a12); PI(4410, a13); PI(4411, a14); PF(4412, a15); PF(4413, a16); PI(4414, a17); return a2; }
static unsigned char (*volatile cv351_p)(unsigned __int128);
static unsigned char cv351(unsigned __int128 x) { return x; }
static unsigned char (*volatile cv351_p)(unsigned __int128) = cv351;
static long double cv352(double x) { long double y = x; return y; }
static double m353(double a0) { PF(4417, a0); return a0; }
static float cv354(int pad, int x) { (void)pad; return x; }
static double cv355(short x) { return x; }
static _Bool (*volatile cv356_p)(long long);
static _Bool cv356(long long x) { return x; }
static _Bool (*volatile cv356_p)(long long) = cv356;
static unsigned __int128 (*volatile cv357_p)(unsigned);
static unsigned __int128 cv357(unsigned x) { return x; }
static unsigned __int128 (*volatile cv357_p)(unsigned) = cv357;
static unsigned cv358(double x) { return x; }
static float cv359(float x) { return x; }
static unsigned char cv360(unsigned long x) { return x; }
static double cv361(unsigned long x) { double y = x; return y; }
static short cv362(int x) { return x; }
static float (*volatile cv363_p)(long long);
static float cv363(long long x) { return x; }
static float (*volatile cv363_p)(long long) = cv363;
static short cv364(unsigned x) { short y = x; return y; }
static short cv365(double x) { return x; }
static void f8(void) {
  double a8_3 = vg8_2; double *pa8_4 = &a8_3; sinkp(pa8_4);
  struct S8_5 s8_6 = { 1, 1, ((_Bool)1), 3 };
  struct S8_7 s8_8 = { { 1 }, ((short)(-32768)), 3 };
  struct B8_9 b8_10 = { ((short)2), 1 };
  float a8_12 = vg8_11; float *pa8_13 = &a8_12; sinkp(pa8_13);
  _Bool ar8_14[4] = { ((_Bool)0), ((_Bool)1), ((_Bool)1), ((_Bool)1) };
  struct S8_15 *ps8_17 = &s8_16;
  va(4183, "ii", (0x80u < 0x80u), (ps8_17->m != ar8_14[1])); //C
  PI(4284, (s8_6.m != cv322_p((((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffffdULL)))); //C
  PI(4285, cv325((cv323(s8_6.m) <= cv324((*pa8_13))))); //C
  PI(4286, (s8_6.m <= (-0x5p-1))); //C
  PI(4292, m330((-((*pa8_4) == b8_10.m)), (cv327((*pa8_13)) + (0x80u / ar8_14[1])), s8_8.m, cv328_p((*pa8_13)), cv329(329, (*pa8_13)))); //C
  PI(4293, (cv333(333, cv332_p(ps8_17->m)) ? cv334_p(((long)ar8_14[1])) : cv336_p(cv335(0x80u)))); //C
  va(4293, "QldiiiidQ", cv337((g8_18 > (*pa8_4))), (cv338_p(0x80u) - ((_Bool)(((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffffdULL))), ((((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffffdULL) ? s8_8.m : g8_1), ((short)cv339_p(s8_8.m)), s8_8.m, s8_6.m, s8_6.m, g8_18, (((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffffdULL)); //C
  PF(4394, ((double)(g8_1 >= b8_10.m))); //C
  PI(4395, cv340(s8_8.m)); //C
  PI(4396, (cv341(((-0x5p-1) - b8_10.m)) && ((s8_8.m != ar8_14[1]) ^ (((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffffdULL)))); //C
  PF(4415, m350((g8_18 || (s8_8.m ? g8_18 : s8_6.m)), (cv342(0x80u) / (s8_6.m < (*pa8_13))), (b8_10.m && (*pa8_13)), ((b8_10.m % s8_8.m) << ((short)ar8_14[1])), cv344(344, cv343((*pa8_4))), ((-0x5p-1) ? b8_10.m : g8_18), (!(ar8_14[1] ? g8_18 : 0x80u)), (b8_10.m + (-0x5p-1)), s8_6.m, cv345(345, ((long double)(*pa8_13))), ((g8_18 >= s8_6.m) ^ ((-0x5p-1) || (-0x5p-1))), cv347(347, (*pa8_4)), b8_10.m, cv348(348, ((-0x5p-1) <= (*pa8_4))), cv349(((*pa8_13) / g8_1)), s8_8.m, ((unsigned long)s8_6.m), ((-0x5p-1) && g8_1))); //C
  PI(4416, (ar8_14[1] > (((*pa8_4) == 0x80u) ^ cv351_p((((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffffdULL))))); //C
  PF(4418, m353(cv352((-0x5p-1)))); //C
  va(4418, "idQudddQ", s8_6.m, ((double)g8_1), (((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffffdULL), (0x80u | s8_8.m), cv354(354, (s8_8.m + (*pa8_13))), cv355((s8_6.m + (*pa8_4))), (*pa8_13), ((unsigned __int128)32LL)); //C
  va(4518, "uidu", (0x80u - s8_6.m), cv356_p((0x80u <= ps8_17->m)), (s8_8.m ? g8_18 : (*pa8_4)), (cv358((*pa8_4)) - (s8_6.m != ps8_17->m))); //C
  PI(4619, ((+(!g8_18)) - (cv360(0x80u) > s8_8.m))); //C
  PF(4620, cv361(b8_10.m)); //C
  va(4620, "QQliQdiQ", (((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffffdULL), ((unsigned __int128)32LL), ((long)cv362((*pa8_4))), s8_8.m, (((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffffdULL), cv363_p(s8_6.m), cv365(cv364(0x80u)), ((unsigned __int128)32LL)); //C
}
static volatile short vg9_2 = 1;
struct B9_4 { unsigned pre : 1; unsigned long m : 6; unsigned post : 17; };
struct B9_4 b9_5 = { 1, 33UL, 1 };
static volatile unsigned __int128 vg9_7 = ((unsigned __int128)10LL);
static unsigned __int128 id9_6(unsigned __int128 x) { return x; }
struct S9_8 { char c; short d; long double m; char e; };
struct S9_8 s9_9 = { 1, 1, (-0x5p-1L), 3 };
struct S9_11 { double dd; char c; unsigned char m; char e; };
struct S9_11 s9_12 = { 1, 1, ((unsigned char)255), 3 };
long double g9_13 = 0x1p-16445L;
static long long (*volatile cv366_p)(unsigned long);
static long long cv366(unsigned long x) { return x; }
static long long (*volatile cv366_p)(unsigned long) = cv366;
static float cv367(long x) { float y = x; return y; }
static unsigned char (*volatile cv368_p)(unsigned);
static unsigned char cv368(unsigned x) { return x; }
static unsigned char (*volatile cv368_p)(unsigned) = cv368;
static long long cv369(int pad, float x) { (void)pad; return x; }
static unsigned long (*volatile cv370_p)(float);
static unsigned long cv370(float x) { return x; }
static unsigned long (*volatile cv370_p)(float) = cv370;
static int cv371(int pad, short x) { (void)pad; return x; }
static unsigned __int128 cv372(int pad, _Bool x) { (void)pad; return x; }
static short cv373(int x) { short y = x; return y; }
static unsigned long cv374(_Bool x) { unsigned long y = x; return y; }
static unsigned char cv375(unsigned __int128 x) { return x; }
static long double (*volatile cv376_p)(float);
static long double cv376(float x) { return x; }
static long double (*volatile cv376_p)(float) = cv376;
static unsigned char cv377(long long x) { unsigned char y = x; return y; }
static short cv378(int pad, long x) { (void)pad; return x; }
static float (*volatile cv379_p)(int);
static float cv379(int x) { return x; }
static float (*volatile cv379_p)(int) = cv379;
static __int128 (*volatile cv380_p)(unsigned __int128);
static __int128 cv380(unsigned __int128 x) { return x; }
static __int128 (*volatile cv380_p)(unsigned __int128) = cv380;
static unsigned char cv381(unsigned x) { unsigned char y = x; return y; }
static short cv382(long long x) { return x; }
static short cv383(int pad, short x) { (void)pad; return x; }
static int (*volatile cv384_p)(long long);
static int cv384(long long x) { return x; }
static int (*volatile cv384_p)(long long) = cv384;
static unsigned __int128 (*volatile cv385_p)(unsigned __int128);
static unsigned __int128 cv385(unsigned __int128 x) { return x; }
static unsigned __int128 (*volatile cv385_p)(unsigned __int128) = cv385;
static long long cv386(long x) { long long y = x; return y; }
static long cv387(__int128 x) { return x; }
static long m388(double a0, __int128 a1, int a2) { PF(5031, a0); PI(5032, a1); PI(5033, a2); return a0; }
static float (*volatile cv389_p)(_Bool);
static float cv389(_Bool x) { return x; }
static float (*volatile cv389_p)(_Bool) = cv389;
static unsigned cv390(unsigned long x) { unsigned y = x; return y; }
static long long cv391(unsigned __int128 x) { long long y = x; return y; }
static int cv392(int pad, unsigned long x) { (void)pad; return x; }
static short cv393(unsigned char x) { short y = x; return y; }
static _Bool cv394(int pad, float x) { (void)pad; return x; }
static _Bool cv395(unsigned __int128 x) { return x; }
static long long m396(unsigned long a0, double a1, unsigned a2, unsigned __int128 a3, unsigned long a4) { PI(5137, a0); PF(5138, a1); PI(5139, a2); PI(5140, a3); PI(5141, a4); return a2; }
static void f9(void) {
  unsigned long ar9_1[4] = { 18446744073709551608UL, 1699146444319408947UL, 32767UL, 0UL };
  short i9_3 = vg9_2;
  struct S9_8 *ps9_10 = &s9_9;
  PI(4721, (cv369(369, (!0)) > ((short)cv370_p(0x1p32L)))); //C
  PI(4722, ((long long)cv371(371, g9_13))); //C
  PI(4723, (~b9_5.m)); //C
  va(4723, "imii", cv373((!0x1p32L)), cv374(g9_13), ((*(ar9_1 + i9_3)) <= s9_12.m), (+0)); //C
  PI(4824, cv375(((short)33))); //C
  PI(4825, ((*(ar9_1 + i9_3)) && id9_6(vg9_7))); //C
  va(4825, "dLQidiiLQim", 0x1fffffffffffffp-1074, ((long double)s9_12.m), id9_6(vg9_7), (id9_6(vg9_7) < ((short)33)), (0 + 0x1fffffffffffffp-1074), (0x1fffffffffffffp-1074 || 0x1fffffffffffffp-1074), cv378(378, (0 < id9_6(vg9_7))), ps9_10->m, id9_6(vg9_7), (0 | s9_12.m), (0 - (*(ar9_1 + i9_3)))); //C
  PI(4926, ((b9_5.m - b9_5.m) + (+b9_5.m))); //C
  PI(4927, (0x1p32L < (*(ar9_1 + i9_3)))); //C
  va(4927, "mLiiiqQiiL", (*(ar9_1 + i9_3)), ps9_10->m, 0, (0x1p32L < (s9_12.m >= s9_12.m)), (((short)33) > g9_13), cv380_p((0x1p32L || 0)), id9_6(vg9_7), (((*(ar9_1 + i9_3)) > ps9_10->m) >= s9_12.m), (g9_13 <= g9_13), ((0x1p32L + b9_5.m) - ((short)33))); //C
  PI(5028, cv382(cv381(s9_12.m))); //C
  PI(5029, (cv384_p(cv383(383, ((short)33))) && cv385_p((g9_13 != (*(ar9_1 + i9_3)))))); //C
  PF(5030, (0x1p32L - 0x1fffffffffffffp-1074)); //C
  PI(5034, m388((cv387(0) != ps9_10->m), ((short)33), ((_Bool)s9_12.m))); //C
  PF(5035, (-((((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffff8ULL) ? 0x1p32L : ps9_10->m))); //C
  PI(5036, (g9_13 != ((short)33))); //C
  va(5036, "Qdiliiii", ((((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffff8ULL) ^ ((short)33)), cv389_p((b9_5.m > 0x1p32L)), (+b9_5.m), cv391(cv390(s9_12.m)), cv393(cv392(392, 0)), cv394(394, b9_5.m), ((short)33), s9_12.m); //C
  PI(5142, m396(cv395(id9_6(vg9_7)), ((*(ar9_1 + i9_3)) - 0x1fffffffffffffp-1074), g9_13, (((unsigned __int128)0xffffffffffffffffULL << 64) | 0xfffffffffffffff8ULL), (0x1p32L && ps9_10->m))); //C
}
static volatile __int128 vg10_1 = ((__int128)255LL);
struct B10_3 { long m : 5; };
struct B10_3 b10_4 = { 8L };
struct S10_5 { char c; float m; char e; };
long long g10_7 = 0LL;
struct B10_8 { short m : 8; unsigned post : 5; };
struct B10_8 b10_9 = { ((short)63), 1 };
static volatile short vg10_10 = ((short)65);
static volatile short vg10_13 = ((short)(-2));
static volatile _Bool vg10_17 = ((_Bool)0);
static _Bool id10_16(_Bool x) { return x; }
short g10_18 = ((short)(-16));
struct B10_20 { unsigned pre : 7; unsigned long m : 64; unsigned post : 5; };
struct B10_20 b10_21 = { 1, 18446744073709027328UL, 1 };
volatile long g10_22 = (-6148914691236517206L);
struct S10_23 { long q; long double m; char e; };
struct B10_25 { long long m : 39; unsigned post : 5; };
struct B10_25 b10_26 = { 8LL, 1 };
struct S10_27 { long q; short m; char e; };
static short (*volatile cv397_p)(float);
static short cv397(float x) { return x; }
static short (*volatile cv397_p)(float) = cv397;
static short cv398(int pad, double x) { (void)pad; return x; }
static long long cv399(long long x) { long long y = x; return y; }
static __int128 (*volatile cv400_p)(short);
static __int128 cv400(short x) { return x; }
static __int128 (*volatile cv400_p)(short) = cv400;
static double cv401(unsigned char x) { return x; }
static short cv402(int pad, unsigned __int128 x) { (void)pad; return x; }
static float cv403(unsigned x) { float y = x; return y; }
static long long cv404(int pad, _Bool x) { (void)pad; return x; }
static float (*volatile cv405_p)(unsigned char);
static float cv405(unsigned char x) { return x; }
static float (*volatile cv405_p)(unsigned char) = cv405;
static unsigned __int128 cv406(int pad, long long x) { (void)pad; return x; }
static int cv407(float x) { return x; }
static unsigned __int128 cv408(unsigned __int128 x) { return x; }
static double m409(float a0, unsigned char a1, unsigned __int128 a2, double a3, int a4, unsigned a5) { PF(5545, a0); PI(5546, a1); PI(5547, a2); PF(5548, a3); PI(5549, a4); PI(5550, a5); return a3; }
static unsigned long cv410(unsigned char x) { unsigned long y = x; return y; }
static int cv411(int pad, _Bool x) { (void)pad; return x; }
static __int128 cv412(int x) { __int128 y = x; return y; }
static unsigned long (*volatile cv413_p)(float);
static unsigned long cv413(float x) { return x; }
static unsigned long (*volatile cv413_p)(float) = cv413;
static short cv414(int x) { short y = x; return y; }
static long double cv415(int pad, short x) { (void)pad; return x; }
static long double cv416(float x) { long double y = x; return y; }
static unsigned char cv417(__int128 x) { unsigned char y = x; return y; }
static long cv418(float x) { return x; }
static unsigned cv419(int pad, unsigned __int128 x) { (void)pad; return x; }
static unsigned char cv420(unsigned x) { unsigned char y = x; return y; }
static unsigned __int128 cv421(unsigned x) { unsigned __int128 y = x; return y; }
static long double cv422(unsigned char x) { return x; }
static unsigned char cv423(int pad, unsigned long x) { (void)pad; return x; }
static int cv424(int x) { int y = x; return y; }
static long long m425(unsigned char a0, float a1, unsigned char a2, __int128 a3, __int128 a4, float a5, __int128 a6, int a7, long long a8) { PI(5855, a0); PF(5856, a1); PI(5857, a2); PI(5858, a3); PI(5859, a4); PF(5860, a5); PI(5861, a6); PI(5862, a7); PI(5863, a8); return a1; }
static unsigned char (*volatile cv426_p)(unsigned char);
static unsigned char cv426(unsigned char x) { return x; }
static unsigned char (*volatile cv426_p)(unsigned char) = cv426;
static long long cv427(unsigned x) { return x; }
static __int128 (*volatile cv428_p)(__int128);
static __int128 cv428(__int128 x) { return x; }
static __int128 (*volatile cv428_p)(__int128) = cv428;
static __int128 cv429(int pad, unsigned x) { (void)pad; return x; }
static double (*volatile cv430_p)(int);
static double cv430(int x) { return x; }
static double (*volatile cv430_p)(int) = cv430;
static short cv431(unsigned char x) { return x; }
static double cv432(long long x) { double y = x; return y; }
static unsigned __int128 cv433(short x) { return x; }
static double (*volatile cv434_p)(int);
static double cv434(int x) { return x; }
static double (*volatile cv434_p)(int) = cv434;
static int cv435(unsigned char x) { int y = x; return y; }
static long long cv436(int pad, __int128 x) { (void)pad; return x; }
static unsigned __int128 m437(unsigned __int128 a0, long double a1, long double a2, short a3, short a4, long long a5, short a6, long a7, __int128 a8, short a9, int a10, unsigned __int128 a11, long long a12, long double a13, unsigned char a14, __int128 a15, unsigned long a16, __int128 a17) { PI(5967, a0); PF(5968, a1); PF(5969, a2); PI(5970, a3); PI(5971, a4); PI(5972, a5); PI(5973, a6); PI(5974, a7); PI(5975, a8); PI(5976, a9); PI(5977, a10); PI(5978, a11); PI(5979, a12); PF(5980, a13); PI(5981, a14); PI(5982, a15); PI(5983, a16); PI(5984, a17); return a10; }
static void f10(void) {
  __int128 h10_2 = vg10_1;
  struct S10_5 s10_6 = { 1, (-__builtin_inff()), 3 };
  short a10_11 = vg10_10; short *pa10_12 = &a10_11; sinkp(pa10_12);
  short a10_14 = vg10_13; short *pa10_15 = &a10_14; sinkp(pa10_15);
  long long ar10_19[3] = { 1LL, (-2LL), 32767LL };
  struct S10_23 s10_24 = { 1, __builtin_infl(), 3 };
  struct S10_27 s10_28 = { 1, ((short)(-2)), 3 };
  PI(5143, cv398(398, cv397_p(((short)0)))); //C
  va(5143, "iiqiilii", ((unsigned char)((unsigned)h10_2)), ((int)(((__int128)10LL) != a10_11)), ((-2) - (b10_26.m ? h10_2 : g10_7)), ((id10_16(vg10_17) * g10_7) < s10_24.m), (g10_22 != b10_9.m), g10_7, (~((-536870912LL) != (-2))), (a10_14 < b10_4.m)); //C
  va(5243, "qudiimdiilli", (g10_7 ? h10_2 : g10_22), ((unsigned)(-2)), cv401(b10_26.m), cv402(402, (ar10_19[2] * h10_2)), ((!g10_7) == id10_16(vg10_17)), (b10_21.m + b10_9.m), cv403(b10_21.m), a10_14, ((a10_14 ? s10_24.m : g10_22) < ((long double)a10_11)), cv404(404, (b10_26.m / s10_24.m)), (-536870912LL), ((unsigned char)cv405_p(b10_21.m))); //C
  va(5343, "qi", (((__int128)10LL) >> a10_11), a10_14); //C
  va(5443, "QqiqQ", (((unsigned __int128)b10_26.m) | ((__int128)10LL)), (g10_18 % h10_2), g10_18, ((b10_26.m ? ((short)0) : g10_22) ^ ((__int128)s10_28.m)), cv406(406, (s10_6.m ? g10_18 : ar10_19[2]))); //C
  PI(5544, (b10_26.m || s10_6.m)); //C
  PF(5551, m409(cv407(s10_28.m), a10_14, cv408(g10_22), b10_21.m, a10_11, (!s10_6.m))); //C
  va(5551, "lmqqqiL", (g10_18 ? ar10_19[2] : (-536870912LL)), ((-2) ^ cv410(g10_22)), (cv411(411, id10_16(vg10_17)) ? (h10_2 ^ s10_28.m) : (~b10_21.m)), ((-536870912LL) % ((__int128)10LL)), (cv412(b10_4.m) * cv413_p(b10_4.m)), cv414((b10_9.m ? b10_4.m : b10_26.m)), cv415(415, ((short)0))); //C
  va(5651, "miiqiim", (+b10_21.m), (-2), (b10_4.m >> (b10_4.m == b10_4.m)), (a10_14 & ((__int128)10LL)), ((-2) ^ (h10_2 || ar10_19[2])), (id10_16(vg10_17) <= id10_16(vg10_17)), (~(~b10_21.m))); //C
  PF(5752, cv416(g10_18)); //C
  PI(5753, cv418(cv417((a10_11 | ar10_19[2])))); //C
  PI(5754, ((g10_18 != (s10_6.m && s10_24.m)) / (b10_4.m != (id10_16(vg10_17) % b10_26.m)))); //C
  va(5754, "uqlilliidi", (cv419(419, g10_7) | (s10_6.m || b10_9.m)), h10_2, ar10_19[2], (+b10_9.m), (b10_26.m + ((short)0)), (+b10_26.m), (h10_2 && s10_28.m), a10_14, s10_6.m, (+b10_4.m)); //C
  PI(5864, m425(g10_18, cv420((b10_9.m == b10_4.m)), ((a10_14 < (-2)) >= (b10_9.m / b10_26.m)), g10_7, ((a10_11 * s10_24.m) >= ((-536870912LL) & (-536870912LL))), (s10_24.m - ar10_19[2]), (g10_22 >> g10_7), (b10_9.m ? ((short)0) : a10_11), cv424(cv423(423, g10_18)))); //C
  va(5864, "qiilllqiiiq", (h10_2 + ((long long)b10_26.m)), (s10_24.m && g10_18), ((-536870912LL) < (-536870912LL)), ar10_19[2], (g10_22 << (g10_22 && a10_14)), cv427(((long)g10_22)), cv428_p((s10_28.m >> g10_7)), ((int)h10_2), (b10_26.m <= s10_6.m), id10_16(vg10_17), cv429(429, id10_16(vg10_17))); //C
  PI(5965, cv431((+(b10_9.m == b10_26.m)))); //C
  PI(5966, (s10_28.m == h10_2)); //C
  PI(5985, m437((a10_14 == b10_4.m), (-536870912LL), id10_16(vg10_17), ((short)0), (b10_4.m + s10_28.m), id10_16(vg10_17), s10_28.m, (!(s10_28.m * ar10_19[2])), a10_11, id10_16(vg10_17), cv434_p((b10_21.m - g10_22)), ((unsigned char)(id10_16(vg10_17) ^ b10_4.m)), b10_9.m, (b10_26.m && ((short)0)), cv435((a10_14 / b10_21.m)), ((short)0), a10_11, cv436(436, g10_18))); //C
}
static volatile _Bool vg11_1 = ((_Bool)1);
static volatile long vg11_4 = 32L;
double g11_6 = 4294967295.0;
static unsigned g11_7 = 3u;
static volatile long double vg11_8 = (-0.0L);
static volatile short vg11_11 = ((short)(-1));
struct S11_15 { double dd; char c; float m; char e; };
struct S11_17 { char c[3]; __int128 m; char e; };
struct S11_17 s11_18 = { { 1 }, ((__int128)4294967296LL), 3 };
static unsigned (*volatile cv438_p)(unsigned char);
static unsigned cv438(unsigned char x) { return x; }
static unsigned (*volatile cv438_p)(unsigned char) = cv438;
static _Bool cv439(double x) { return x; }
static short cv440(__int128 x) { short y = x; return y; }
static double cv441(int pad, unsigned char x) { (void)pad; return x; }
static long cv442(long long x) { long y = x; return y; }
static unsigned long m443(unsigned a0) { PI(6087, a0); return a0; }
static long long m444(short a0, unsigned long a1, float a2) { PI(6189, a0); PI(6190, a1); PF(6191, a2); return a2; }
static long cv445(short x) { long y = x; return y; }
static float cv446(float x) { return x; }
static float (*volatile cv447_p)(int);
static float cv447(int x) { return x; }
static float (*volatile cv447_p)(int) = cv447;
static double cv448(long long x) { return x; }
static double (*volatile cv449_p)(unsigned long);
static double cv449(unsigned long x) { return x; }
static double (*volatile cv449_p)(unsigned long) = cv449;
static float cv450(long long x) { return x; }
static __int128 m451(unsigned a0, unsigned __int128 a1, short a2, short a3, double a4, unsigned a5, long a6, __int128 a7, unsigned a8, unsigned a9) { PI(6193, a0); PI(6194, a1); PI(6195, a2); PI(6196, a3); PF(6197, a4); PI(6198, a5); PI(6199, a6); PI(6200, a7); PI(6201, a8); PI(6202, a9); return a7; }
static double (*volatile cv452_p)(short);
static double cv452(short x) { return x; }
static double (*volatile cv452_p)(short) = cv452;
static unsigned cv453(_Bool x) { unsigned y = x; return y; }
static float cv454(unsigned x) { float y = x; return y; }
static double cv455(_Bool x) { double y = x; return y; }
static long double cv456(_Bool x) { return x; }
static long double (*volatile cv457_p)(float);
static long double cv457(float x) { return x; }
static long double (*volatile cv457_p)(float) = cv457;
static unsigned long cv458(short x) { unsigned long y = x; return y; }
static int cv459(float x) { return x; }
static unsigned char cv460(unsigned long x) { return x; }
static long double cv461(long x) { long double y = x; return y; }
static int cv462(__int128 x) { int y = x; return y; }
static long double cv463(unsigned long x) { long double y = x; return y; }
static long long (*volatile cv464_p)(long);
static long long cv464(long x) { return x; }
static long long (*volatile cv464_p)(long) = cv464;
static unsigned long (*volatile cv465_p)(_Bool);
static unsigned long cv465(_Bool x) { return x; }
static unsigned long (*volatile cv465_p)(_Bool) = cv465;
static __int128 cv466(int pad, __int128 x) { (void)pad; return x; }
static short cv467(unsigned x) { return x; }
static _Bool cv468(unsigned long x) { return x; }
static unsigned char m469(long long a0, long a1, long long a2) { PI(6508, a0); PI(6509, a1); PI(6510, a2); return a2; }
static double cv470(int pad, long double x) { (void)pad; return x; }
static double cv471(long double x) { double y = x; return y; }
static __int128 m472(long double a0, long a1, __int128 a2, long long a3, unsigned long a4, long long a5, float a6) { PF(6512, a0); PI(6513, a1); PI(6514, a2); PI(6515, a3); PI(6516, a4); PI(6517, a5); PF(6518, a6); return a1; }
static int cv473(int pad, short x) { (void)pad; return x; }
static short (*volatile cv474_p)(short);
static short cv474(short x) { return x; }
static short (*volatile cv474_p)(short) = cv474;
static unsigned long cv475(unsigned x) { return x; }
static short cv476(__int128 x) { return x; }
static unsigned (*volatile cv477_p)(__int128);
static unsigned cv477(__int128 x) { return x; }
static unsigned (*volatile cv477_p)(__int128) = cv477;
static int m478(long a0, long double a1, unsigned __int128 a2, unsigned char a3, unsigned long a4, short a5, int a6, unsigned a7, int a8) { PI(6522, a0); PF(6523, a1); PI(6524, a2); PI(6525, a3); PI(6526, a4); PI(6527, a5); PI(6528, a6); PI(6529, a7); PI(6530, a8); return a1; }
static void f11(void) {
  _Bool a11_2 = vg11_1; _Bool *pa11_3 = &a11_2; sinkp(pa11_3);
  long h11_5 = vg11_4;
  long double a11_9 = vg11_8; long double *pa11_10 = &a11_9; sinkp(pa11_10);
  short a11_12 = vg11_11; short *pa11_13 = &a11_12; sinkp(pa11_13);
  static float sl11_14 = 0xffffffp0f;
  struct S11_15 s11_16 = { 1, 1, 0x0p0f, 3 };
  PI(5986, cv438_p(((_Bool)a11_2))); //C
  va(5986, "dqidiiidl", s11_16.m, (s11_18.m * ((__int128)s11_16.m)), (sl11_14 > g11_7), s11_16.m, ((sl11_14 != h11_5) || cv439(s11_16.m)), cv440(((unsigned char)h11_5)), 63, cv441(441, (-s11_16.m)), cv442(63)); //C
  PI(6088, m443((*pa11_10))); //C
  va(6088, "id", a11_2, ((*pa11_13) + g11_6)); //C
  PI(6192, m444(((float)(63 << g11_7)), g11_7, (4294967295u >= 0x1000001p-1))); //C
  PI(6203, m451((*pa11_10), g11_7, ((sl11_14 && s11_18.m) || (sl11_14 > g11_7)), cv445(a11_2), cv447_p(cv446(a11_2)), h11_5, (*pa11_10), ((unsigned __int128)((float)g11_6)), cv450(cv449_p(sl11_14)), (*pa11_10))); //C
  va(6203, "iidduluddd", (*pa11_13), 63, 0x1000001p-1, cv452_p((*pa11_10)), (~g11_7), h11_5, cv453(63), 0x1000001p-1, s11_16.m, cv455(cv454(a11_2))); //C
  PI(6304, ((short)(!cv456(63)))); //C
  va(6304, "qLmiiiL", ((__int128)5LL), cv457_p((0x1000001p-1 && sl11_14)), cv458((-63)), (sl11_14 <= (*pa11_13)), cv459(((unsigned)s11_18.m)), ((s11_18.m * 63) != (s11_18.m && g11_7)), cv463(cv462(4294967295u))); //C
  PF(6405, (-(*pa11_10))); //C
  PI(6406, (((*pa11_13) / g11_6) <= a11_2)); //C
  PI(6407, (~((a11_2 + a11_2) ? (-((__int128)5LL)) : cv464_p(sl11_14)))); //C
  va(6407, "dmqiiu", 0x1000001p-1, cv465_p(((_Bool)sl11_14)), cv466(466, (*pa11_13)), cv468(cv467(h11_5)), (*pa11_13), (+g11_7)); //C
  PI(6511, m469(s11_16.m, (a11_2 - (a11_2 <= (*pa11_10))), h11_5)); //C
  PI(6519, m472(((-s11_18.m) ? (h11_5 > a11_2) : (g11_6 > 0x1000001p-1)), (sl11_14 + (*pa11_10)), ((int)((__int128)5LL)), cv470(470, a11_2), cv471(sl11_14), (-(+4294967295u)), h11_5)); //C
  PI(6520, cv473(473, 63)); //C
  PF(6521, (g11_6 * (*pa11_13))); //C
  PI(6531, m478(cv475(cv474_p(s11_16.m)), (((short)(*pa11_13)) <= (*pa11_10)), (((unsigned long)(*pa11_13)) - (0x1000001p-1 <= g11_7)), cv476(4294967295u), ((a11_2 >> g11_7) ^ g11_7), ((*pa11_10) > 63), ((unsigned char)((unsigned)4294967295u)), ((unsigned long)cv477_p(4294967295u)), ((+(*pa11_10)) >= h11_5))); //C
}
static volatile int vg12_2 = 0;
static int id12_1(int x) { return x; }
float ar12_3[1] = { 0xffffffp0f };
static volatile unsigned long vg12_4 = 0;
unsigned __int128 ar12_6[1] = { ((unsigned __int128)32767LL) };
struct S12_7 { long q; int m; char e; };
struct S12_7 s12_8 = { 1, 32768, 3 };
static double g12_9 = 0xap0;
static volatile double vg12_10 = 0x1p64;
struct S12_12 { long q; _Bool m; char e; };
struct S12_12 s12_13 = { 1, ((_Bool)0), 3 };
struct S12_15 { char c[3]; unsigned __int128 m; char e; };
struct S12_15 s12_16 = { { 1 }, ((unsigned __int128)31LL), 3 };
__int128 g12_18 = ((__int128)(-2LL));
unsigned char g12_19 = ((unsigned char)0);
static volatile unsigned vg12_20 = 2147483647u;
static volatile unsigned __int128 vg12_24 = ((unsigned __int128)31LL);
static __int128 g12_27 = ((__int128)(-1LL));
short ar12_28[3] = { ((short)256), ((short)(-2)), ((short)0) };
static volatile unsigned vg12_29 = 2;
static unsigned cv479(int pad, short x) { (void)pad; return x; }
static float cv480(double x) { float y = x; return y; }
static _Bool cv481(long double x) { _Bool y = x; return y; }
static float cv482(int pad, long double x) { (void)pad; return x; }
static unsigned __int128 m483(unsigned a0, unsigned long a1, double a2) { PI(6534, a0); PI(6535, a1); PF(6536, a2); return a1; }
static long long m484(short a0, unsigned a1, long double a2) { PI(6538, a0); PI(6539, a1); PF(6540, a2); return a2; }
static __int128 cv485(unsigned long x) { return x; }
static unsigned __int128 cv486(long long x) { return x; }
static unsigned long m487(float a0, unsigned a1) { PF(6543, a0); PI(6544, a1); return a0; }
static long (*volatile cv488_p)(long);
static long cv488(long x) { return x; }
static long (*volatile cv488_p)(long) = cv488;
static _Bool (*volatile cv489_p)(long);
static _Bool cv489(long x) { return x; }
static _Bool (*volatile cv489_p)(long) = cv489;
static long long cv490(int pad, long x) { (void)pad; return x; }
static int cv491(long double x) { int y = x; return y; }
static long long cv492(float x) { return x; }
static long long cv493(__int128 x) { return x; }
static _Bool cv494(float x) { return x; }
static unsigned (*volatile cv495_p)(unsigned);
static unsigned cv495(unsigned x) { return x; }
static unsigned (*volatile cv495_p)(unsigned) = cv495;
static _Bool m496(float a0, _Bool a1, unsigned long a2, unsigned long a3, long double a4, long a5, long a6, double a7, unsigned long a8) { PF(6747, a0); PI(6748, a1); PI(6749, a2); PI(6750, a3); PF(6751, a4); PI(6752, a5); PI(6753, a6); PF(6754, a7); PI(6755, a8); return a7; }
static long long cv497(unsigned x) { long long y = x; return y; }
static float (*volatile cv498_p)(float);
static float cv498(float x) { return x; }
static float (*volatile cv498_p)(float) = cv498;
static long cv499(long double x) { long y = x; return y; }
static unsigned char (*volatile cv500_p)(unsigned long);
static unsigned char cv500(unsigned long x) { return x; }
static unsigned char (*volatile cv500_p)(unsigned long) = cv500;
static unsigned char cv501(unsigned char x) { unsigned char y = x; return y; }
static unsigned long (*volatile cv502_p)(__int128);
static unsigned long cv502(__int128 x) { return x; }
static unsigned long (*volatile cv502_p)(__int128) = cv502;
static long double cv503(int pad, unsigned x) { (void)pad; return x; }
static unsigned __int128 (*volatile cv504_p)(long long);
static unsigned __int128 cv504(long long x) { return x; }
static unsigned __int128 (*volatile cv504_p)(long long) = cv504;
static unsigned char cv505(long long x) { unsigned char y = x; return y; }
static unsigned char m506(short a0, int a1, short a2, short a3, _Bool a4, unsigned char a5) { PI(6858, a0); PI(6859, a1); PI(6860, a2); PI(6861, a3); PI(6862, a4); PI(6863, a5); return a0; }
static double cv507(int x) { return x; }
static unsigned char cv508(int pad, unsigned __int128 x) { (void)pad; return x; }
static long cv509(int pad, unsigned __int128 x) { (void)pad; return x; }
static long double (*volatile cv510_p)(double);
static long double cv510(double x) { return x; }
static long double (*volatile cv510_p)(double) = cv510;
static long long cv511(long double x) { return x; }
static unsigned cv512(unsigned long x) { unsigned y = x; return y; }
static long double cv513(long long x) { long double y = x; return y; }
static _Bool cv514(float x) { return x; }
static double cv515(int pad, long double x) { (void)pad; return x; }
static int cv516(int pad, __int128 x) { (void)pad; return x; }
static unsigned m517(unsigned long a0, long a1, long a2, unsigned a3, short a4, unsigned char a5, long a6, short a7, unsigned long a8, _Bool a9, long a10, int a11) { PI(6869, a0); PI(6870, a1); PI(6871, a2); PI(6872, a3); PI(6873, a4); PI(6874, a5); PI(6875, a6); PI(6876, a7); PI(6877, a8); PI(6878, a9); PI(6879, a10); PI(6880, a11); return a8; }
static void f12(void) {
  unsigned long i12_5 = vg12_4;
  double h12_11 = vg12_10;
  struct S12_12 *ps12_14 = &s12_13;
  struct S12_15 *ps12_17 = &s12_16;
  unsigned a12_21 = vg12_20; unsigned *pa12_22 = &a12_21; sinkp(pa12_22);
  unsigned char ar12_23[1] = { ((unsigned char)0) };
  unsigned __int128 a12_25 = vg12_24; unsigned __int128 *pa12_26 = &a12_25; sinkp(pa12_26);
  unsigned i12_30 = vg12_29;
  PI(6532, (cv479(479, ps12_14->m) > cv480(940939444684UL))); //C
  PI(6533, (((short)cv481(ar12_3[i12_5])) == ((int)((__int128)ar12_28[i12_30])))); //C
  PI(6537, m483(ps12_14->m, cv482(482, id12_1(vg12_2)), id12_1(vg12_2))); //C
  PI(6541, m484(g12_9, (g12_19 >= h12_11), (g12_19 * ar12_3[i12_5]))); //C
  PI(6542, cv485(18446744073709547520UL)); //C
  PI(6545, m487(((short)ps12_17->m), (cv486(g12_9) <= a12_21))); //C
  va(6545, "l", (cv488_p(940939444684UL) - (ar12_23[0] & 63LL))); //C
  va(6645, "iliQdmQii", (cv489_p(ar12_23[0]) <= a12_21), ((long)cv490(490, 63LL)), (ps12_14->m >= ps12_17->m), (g12_27 ? g12_18 : ps12_17->m), (a12_21 / g12_9), (id12_1(vg12_2) ? g12_19 : 940939444684UL), (ar12_6[0] % g12_27), cv491(ar12_23[0]), ((ar12_28[i12_30] <= g12_19) != cv492(g12_19))); //C
  PI(6746, ((short)((long long)(!g12_18)))); //C
  PI(6756, m496((cv493(63LL) < (940939444684UL == ps12_17->m)), (s12_8.m << cv494(a12_21)), (ar12_3[i12_5] - 63LL), (id12_1(vg12_2) - 940939444684UL), cv495_p(ar12_23[0]), ps12_14->m, ps12_14->m, (((short)ps12_17->m) - h12_11), (id12_1(vg12_2) > ar12_28[i12_30]))); //C
  PI(6757, ((__int128)(63LL + g12_19))); //C
  va(6757, "liQliiliQ", cv497((ar12_28[i12_30] << ar12_23[0])), (a12_25 == a12_25), (id12_1(vg12_2) ? ps12_17->m : id12_1(vg12_2)), (cv498_p(a12_21) ? cv499(g12_9) : cv500_p(940939444684UL)), cv501(ps12_14->m), (ps12_14->m != s12_8.m), ((long)(ar12_28[i12_30] - ps12_17->m)), (!cv502_p(ar12_28[i12_30])), ((id12_1(vg12_2) % a12_25) - ar12_28[i12_30])); //C
  PI(6864, m506(cv503(503, (+g12_19)), g12_9, ((unsigned)s12_8.m), g12_19, ((short)ar12_6[0]), cv505((g12_9 || ar12_28[i12_30])))); //C
  PI(6865, ((int)cv507(ar12_28[i12_30]))); //C
  PI(6866, (cv508(508, (63LL != g12_9)) / (((long)a12_21) ^ ar12_6[0]))); //C
  PI(6867, cv509(509, (ps12_14->m / g12_18))); //C
  PI(6868, (a12_21 == g12_18)); //C
  PI(6881, m517(cv510_p(ar12_23[0]), (g12_19 / 940939444684UL), cv511((63LL != ar12_28[i12_30])), (63LL < s12_8.m), (cv512(g12_9) >> (63LL != ar12_23[0])), ((_Bool)a12_21), g12_9, ar12_28[i12_30], cv514((63LL >= ar12_23[0])), cv515(515, g12_9), cv516(516, (id12_1(vg12_2) & ar12_28[i12_30])), ps12_14->m)); //C
}
static volatile int vg13_1 = 65535;
struct S13_4 { double dd; char c; float m; char e; };
struct S13_4 s13_5 = { 1, 1, (-0x1p31f), 3 };
struct B13_7 { unsigned pre : 3; long long m : 33; };
struct B13_7 b13_8 = { 1, 4294967295LL };
struct S13_10 { char c; int m; char e; };
struct S13_10 s13_11 = { 1, 0, 3 };
volatile long long g13_12 = 0LL;
static volatile float vg13_14 = 0x0p0f;
static float id13_13(float x) { return x; }
static volatile _Bool vg13_15 = ((_Bool)1);
struct S13_17 { double dd; char c; __int128 m; char e; };
struct S13_17 s13_18 = { 1, 1, ((__int128)127LL), 3 };
static _Bool cv518(__int128 x) { _Bool y = x; return y; }
static long cv519(_Bool x) { long y = x; return y; }
static short cv520(int pad, float x) { (void)pad; return x; }
static __int128 (*volatile cv521_p)(long long);
static __int128 cv521(long long x) { return x; }
static __int128 (*volatile cv521_p)(long long) = cv521;
static long double cv522(unsigned char x) { return x; }
static long long cv523(_Bool x) { long long y = x; return y; }
static __int128 cv524(unsigned char x) { __int128 y = x; return y; }
static unsigned long cv525(int x) { return x; }
static __int128 cv526(unsigned __int128 x) { __int128 y = x; return y; }
static float m527(_Bool a0) { PI(6985, a0); return a0; }
static short cv528(float x) { return x; }
static _Bool cv529(long double x) { return x; }
static _Bool cv530(long long x) { _Bool y = x; return y; }
static int cv531(long x) { int y = x; return y; }
static float (*volatile cv532_p)(unsigned long);
static float cv532(unsigned long x) { return x; }
static float (*volatile cv532_p)(unsigned long) = cv532;
static __int128 cv533(int pad, long long x) { (void)pad; return x; }
static unsigned long cv534(float x) { unsigned long y = x; return y; }
static unsigned long cv535(double x) { return x; }
static short (*volatile cv536_p)(__int128);
static short cv536(__int128 x) { return x; }
static short (*volatile cv536_p)(__int128) = cv536;
static long cv537(long x) { return x; }
static long cv538(unsigned x) { long y = x; return y; }
static long double cv539(int x) { return x; }
static unsigned char cv540(_Bool x) { return x; }
static unsigned char (*volatile cv541_p)(int);
static unsigned char cv541(int x) { return x; }
static unsigned char (*volatile cv541_p)(int) = cv541;
static long double cv542(int pad, short x) { (void)pad; return x; }
static unsigned __int128 cv543(int x) { unsigned __int128 y = x; return y; }
static float m544(__int128 a0, int a1, unsigned long a2, unsigned long a3, unsigned char a4, unsigned a5, short a6, unsigned long a7, _Bool a8, double a9, unsigned a10, unsigned __int128 a11) { PI(7190, a0); PI(7191, a1); PI(7192, a2); PI(7193, a3); PI(7194, a4); PI(7195, a5); PI(7196, a6); PI(7197, a7); PI(7198, a8); PF(7199, a9); PI(7200, a10); PI(7201, a11); return a4; }
static unsigned char cv545(int pad, double x) { (void)pad; return x; }
static float cv546(int pad, _Bool x) { (void)pad; return x; }
static double (*volatile cv547_p)(short);
static double cv547(short x) { return x; }
static double (*volatile cv547_p)(short) = cv547;
static short cv548(int x) { short y = x; return y; }
static _Bool cv549(_Bool x) { return x; }
static int cv550(long double x) { return x; }
static unsigned char cv551(int pad, unsigned long x) { (void)pad; return x; }
static unsigned cv552(int pad, unsigned char x) { (void)pad; return x; }
static double cv553(double x) { double y = x; return y; }
static long (*volatile cv554_p)(long double);
static long cv554(long double x) { return x; }
static long (*volatile cv554_p)(long double) = cv554;
static __int128 cv555(int pad, unsigned long x) { (void)pad; return x; }
static short (*volatile cv556_p)(unsigned char);
static short cv556(unsigned char x) { return x; }
static short (*volatile cv556_p)(unsigned char) = cv556;
static unsigned cv557(int pad, unsigned char x) { (void)pad; return x; }
static int cv558(unsigned __int128 x) { return x; }
static double (*volatile cv559_p)(double);
static double cv559(double x) { return x; }
static double (*volatile cv559_p)(double) = cv559;
static long double m560(_Bool a0, __int128 a1, unsigned char a2, int a3, int a4, unsigned a5, unsigned __int128 a6, short a7, unsigned __int128 a8, long long a9, float a10, long double a11, unsigned a12, unsigned a13, unsigned long a14, short a15, float a16, _Bool a17) { PI(7307, a0); PI(7308, a1); PI(7309, a2); PI(7310, a3); PI(7311, a4); PI(7312, a5); PI(7313, a6); PI(7314, a7); PI(7315, a8); PI(7316, a9); PF(7317, a10); PF(7318, a11); PI(7319, a12); PI(7320, a13); PI(7321, a14); PI(7322, a15); PF(7323, a16); PI(7324, a17); return a13; }
static short m561(unsigned a0, unsigned long a1) { PI(7326, a0); PI(7327, a1); return a0; }
static void f13(void) {
  int a13_2 = vg13_1; int *pa13_3 = &a13_2; sinkp(pa13_3);
  struct S13_4 *ps13_6 = &s13_5;
  static double sl13_9 = (-0x7p-2);
  _Bool h13_16 = vg13_15;
  struct S13_17 *ps13_19 = &s13_18;
  PF(6882, (sl13_9 - cv518(((int)b13_8.m)))); //C
  PI(6883, (cv520(520, cv519(((short)(-2)))) >> ((unsigned)(31 - id13_13(vg13_14))))); //C
  PI(6884, ((ps13_6->m != 31) | (18446744073709551615UL * b13_8.m))); //C
  va(6884, "iqmqmq", (h13_16 >> h13_16), ps13_19->m, (h13_16 | (s13_11.m ^ 18446744073709551615UL)), (cv523((*pa13_3)) | cv524(h13_16)), 18446744073709551615UL, cv526(cv525(ps13_6->m))); //C
  PF(6986, m527(h13_16)); //C
  va(6986, "q", ps13_19->m); //C
  PI(7087, (((short)(g13_12 == h13_16)) || cv530(cv529(ps13_6->m)))); //C
  PI(7088, cv531(b13_8.m)); //C
  PF(7089, ((long double)s13_11.m)); //C
  va(7089, "iimdlimlqdii", ((h13_16 >= ps13_19->m) || h13_16), ((ps13_6->m == id13_13(vg13_14)) <= cv532_p(g13_12)), cv534((((short)(-2)) >= ps13_19->m)), ps13_6->m, g13_12, (b13_8.m <= 0x1p63f), cv535(g13_12), cv537(cv536_p((*pa13_3))), ((__int128)id13_13(vg13_14)), ps13_6->m, s13_11.m, s13_11.m); //C
  PF(7202, m544(cv538(((long long)ps13_6->m)), (g13_12 || ps13_19->m), b13_8.m, cv539(h13_16), cv540((s13_11.m >= 0x1p63f)), h13_16, (((short)(-2)) ? h13_16 : (*pa13_3)), (h13_16 + sl13_9), (s13_11.m + 0x1p63f), cv542(542, g13_12), (!((short)(-2))), ((int)cv543(b13_8.m)))); //C
  PI(7203, (ps13_19->m & ps13_19->m)); //C
  PI(7204, (((short)(-2)) == ((short)(-2)))); //C
  PI(7205, cv545(545, 31)); //C
  va(7205, "ilqdidqdi", (((long)id13_13(vg13_14)) || cv546(546, h13_16)), ((-g13_12) & (ps13_19->m > g13_12)), ((*pa13_3) + ps13_19->m), (cv547_p((*pa13_3)) - (31 - h13_16)), (b13_8.m <= sl13_9), 0x1p63f, (-ps13_19->m), ps13_6->m, (b13_8.m && b13_8.m)); //C
  PI(7306, (b13_8.m > h13_16)); //C
  PF(7325, m560(cv549(cv548(((short)(-2)))), cv550(((short)(-2))), ((unsigned long)cv551(551, (*pa13_3))), ((*pa13_3) != 0x1p63f), (b13_8.m ? h13_16 : ((short)(-2))), (s13_11.m != sl13_9), cv554_p(g13_12), (*pa13_3), (cv555(555, g13_12) ? cv556_p(h13_16) : (g13_12 < sl13_9)), (b13_8.m < (*pa13_3)), cv558(cv557(557, id13_13(vg13_14))), 0x1p63f, ((long double)g13_12), (s13_11.m >= h13_16), (18446744073709551615UL & (h13_16 != 0x1p63f)), sl13_9, ((s13_11.m ? s13_11.m : ((short)(-2))) / ((long double)sl13_9)), b13_8.m)); //C
  PI(7328, m561((31 == ps13_6->m), g13_12)); //C
}
struct S14_1 { char c; unsigned __int128 m; char e; };
struct S14_1 s14_2 = { 1, ((unsigned __int128)2147483647LL), 3 };
static _Bool g14_4 = ((_Bool)0);
static volatile long vg14_6 = 4611686018427387903L;
static volatile unsigned __int128 vg14_8 = ((unsigned __int128)0LL);
unsigned long g14_10 = 127UL;
static volatile unsigned long vg14_12 = 4294967296UL;
static unsigned long id14_11(unsigned long x) { return x; }
static volatile short vg14_14 = 1;
static _Bool cv562(int pad, short x) { (void)pad; return x; }
static unsigned (*volatile cv563_p)(unsigned long);
static unsigned cv563(unsigned long x) { return x; }
static unsigned (*volatile cv563_p)(unsigned long) = cv563;
static double cv564(int pad, long double x) { (void)pad; return x; }
static long double m565(long a0, unsigned long a1, float a2) { PI(7329, a0); PI(7330, a1); PF(7331, a2); return a1; }
static long cv566(float x) { long y = x; return y; }
static int cv567(int pad, _Bool x) { (void)pad; return x; }
static unsigned __int128 cv568(int pad, __int128 x) { (void)pad; return x; }
static short cv569(double x) { return x; }
static long cv570(__int128 x) { long y = x; return y; }
static short cv571(int pad, _Bool x) { (void)pad; return x; }
static unsigned __int128 (*volatile cv572_p)(unsigned);
static unsigned __int128 cv572(unsigned x) { return x; }
static unsigned __int128 (*volatile cv572_p)(unsigned) = cv572;
static long long cv573(long double x) { return x; }
static __int128 (*volatile cv574_p)(unsigned __int128);
static __int128 cv574(unsigned __int128 x) { return x; }
static __int128 (*volatile cv574_p)(unsigned __int128) = cv574;
static unsigned (*volatile cv575_p)(long long);
static unsigned cv575(long long x) { return x; }
static unsigned (*volatile cv575_p)(long long) = cv575;
static int m576(unsigned __int128 a0, long double a1, _Bool a2, double a3, _Bool a4, __int128 a5, double a6, __int128 a7, unsigned long a8, short a9, long a10, int a11) { PI(7434, a0); PF(7435, a1); PI(7436, a2); PF(7437, a3); PI(7438, a4); PI(7439, a5); PF(7440, a6); PI(7441, a7); PI(7442, a8); PI(7443, a9); PI(7444, a10); PI(7445, a11); return a1; }
static int cv577(_Bool x) { return x; }
static int cv578(double x) { int y = x; return y; }
static long cv579(int pad, float x) { (void)pad; return x; }
static unsigned cv580(float x) { return x; }
static unsigned char m581(int a0, long long a1, unsigned long a2, unsigned a3, long long a4, float a5, long long a6, unsigned char a7, unsigned a8, float a9) { PI(7447, a0); PI(7448, a1); PI(7449, a2); PI(7450, a3); PI(7451, a4); PF(7452, a5); PI(7453, a6); PI(7454, a7); PI(7455, a8); PF(7456, a9); return a0; }
static long double cv582(unsigned x) { return x; }
static long cv583(int pad, unsigned long x) { (void)pad; return x; }
static unsigned __int128 cv584(int pad, __int128 x) { (void)pad; return x; }
static short cv585(__int128 x) { return x; }
static long cv586(unsigned long x) { return x; }
static long double cv587(unsigned long x) { long double y = x; return y; }
static float cv588(unsigned long x) { return x; }
static unsigned cv589(int pad, unsigned __int128 x) { (void)pad; return x; }
static _Bool cv590(unsigned __int128 x) { _Bool y = x; return y; }
static unsigned long cv591(unsigned __int128 x) { return x; }
static short (*volatile cv592_p)(unsigned);
static short cv592(unsigned x) { return x; }
static short (*volatile cv592_p)(unsigned) = cv592;
static __int128 (*volatile cv593_p)(long);
static __int128 cv593(long x) { return x; }
static __int128 (*volatile cv593_p)(long) = cv593;
static long cv594(int pad, short x) { (void)pad; return x; }
static _Bool cv595(unsigned __int128 x) { _Bool y = x; return y; }
static int cv596(int x) { return x; }
static long long m597(unsigned long a0, int a1, double a2, unsigned a3, long double a4, double a5) { PI(7665, a0); PI(7666, a1); PF(7667, a2); PI(7668, a3); PF(7669, a4); PF(7670, a5); return a5; }
static short (*volatile cv598_p)(short);
static short cv598(short x) { return x; }
static short (*volatile cv598_p)(short) = cv598;
static _Bool cv599(int pad, long double x) { (void)pad; return x; }
static unsigned char cv600(int pad, short x) { (void)pad; return x; }
static long cv601(_Bool x) { long y = x; return y; }
static short m602(unsigned a0, unsigned a1, unsigned __int128 a2) { PI(7672, a0); PI(7673, a1); PI(7674, a2); return a0; }
static long long cv603(__int128 x) { long long y = x; return y; }
static long cv604(int x) { long y = x; return y; }
static long long m605(float a0, unsigned a1, unsigned a2, double a3, long long a4, unsigned long a5) { PF(7676, a0); PI(7677, a1); PI(7678, a2); PF(7679, a3); PI(7680, a4); PI(7681, a5); return a4; }
static _Bool (*volatile cv606_p)(long);
static _Bool cv606(long x) { return x; }
static _Bool (*volatile cv606_p)(long) = cv606;
static int cv607(long x) { return x; }
static void f14(double p0) {
  struct S14_1 *ps14_3 = &s14_2;
  short ar14_5[2] = { ((short)31), ((short)0) };
  long h14_7 = vg14_6;
  unsigned __int128 h14_9 = vg14_8;
  long ar14_13[3] = { 256L, 8388608L, (-1L) };
  short i14_15 = vg14_14;
  PF(7332, m565(cv563_p(cv562(562, id14_11(vg14_12))), ((-1LL) != ((unsigned char)255)), (cv564(564, g14_10) <= 65L))); //C
  PI(7333, (cv566((h14_7 || g14_4)) > ar14_13[i14_15])); //C
  va(7333, "Qiiidll", ((unsigned __int128)(65L ? g14_10 : (-1LL))), ((short)p0), (ar14_5[0] != h14_7), cv567(567, (-1LL)), ((float)h14_9), ar14_13[i14_15], h14_7); //C
  PI(7446, m576(((unsigned)id14_11(vg14_12)), ((65L == 65L) ^ 65L), cv569((g14_10 * g14_10)), (ar14_13[i14_15] & 65L), (-1LL), cv570((ar14_5[0] < (-1LL))), (ar14_13[i14_15] <= id14_11(vg14_12)), h14_7, cv571(571, g14_10), cv573((g14_10 + g14_10)), (g14_10 * (h14_7 > h14_7)), (cv575_p(g14_10) && (ps14_3->m || ps14_3->m)))); //C
  PI(7457, m581(65L, ar14_13[i14_15], cv578(cv577(ar14_5[0])), ((float)g14_4), cv579(579, (p0 + ar14_13[i14_15])), g14_4, p0, cv580(((_Bool)65L)), g14_4, ar14_13[i14_15])); //C
  va(7457, "iQLl", (ar14_5[0] / ((unsigned char)255)), h14_9, cv582(g14_10), cv583(583, ((unsigned char)255))); //C
  PF(7558, (65L - p0)); //C
  PI(7559, (h14_9 * g14_10)); //C
  PI(7560, ((cv584(584, g14_10) != ((_Bool)ar14_13[i14_15])) % ((ar14_13[i14_15] == h14_7) < (h14_9 ? g14_10 : 65L)))); //C
  PI(7561, ((unsigned __int128)((unsigned char)255))); //C
  va(7561, "iLldim", cv585(((unsigned char)255)), cv587(cv586(g14_10)), (-1LL), cv588(g14_10), (id14_11(vg14_12) != h14_7), cv591((p0 <= g14_10))); //C
  PI(7662, cv592_p(id14_11(vg14_12))); //C
  PI(7663, (h14_7 < (-1LL))); //C
  PI(7664, cv595((((unsigned char)g14_10) ? cv593_p(p0) : cv594(594, h14_7)))); //C
  PI(7671, m597(cv596((!ar14_5[0])), g14_4, (-1LL), (g14_4 <= ar14_13[i14_15]), (-((unsigned long)h14_9)), ar14_5[0])); //C
  PI(7675, m602(cv598_p(g14_4), ((!h14_9) * cv599(599, g14_10)), cv601(cv600(600, (-1LL))))); //C
  PI(7682, m605((+g14_4), cv603(h14_7), (cv604(g14_4) + (-1LL)), 65L, g14_10, ((long)(g14_4 && ps14_3->m)))); //C
  PI(7683, cv607(cv606_p(65L))); //C
}
static volatile long vg15_2 = 2;
struct B15_4 { unsigned pre : 1; unsigned long m : 32; unsigned post : 17; };
static volatile long vg15_6 = (-97L);
static volatile unsigned __int128 vg15_10 = (((unsigned __int128)0xffffffffffffff00ULL << 64) | 0x0ULL);
static volatile __int128 vg15_13 = ((__int128)8LL);
static __int128 id15_12(__int128 x) { return x; }
double g15_14 = 0x1p127;
long long g15_15 = 33LL;
struct B15_16 { unsigned pre : 7; unsigned char m : 8; unsigned post : 17; };
static unsigned long cv608(_Bool x) { unsigned long y = x; return y; }
static _Bool cv609(int pad, unsigned long x) { (void)pad; return x; }
static long long cv610(unsigned x) { return x; }
static long long cv611(__int128 x) { return x; }
static unsigned __int128 m612(float a0, unsigned long a1, unsigned a2, long a3, long double a4, short a5) { PF(7690, a0); PI(7691, a1); PI(7692, a2); PI(7693, a3); PF(7694, a4); PI(7695, a5); return a1; }
static short cv613(int x) { return x; }
static double (*volatile cv614_p)(long long);
static double cv614(long long x) { return x; }
static double (*volatile cv614_p)(long long) = cv614;
static long double m615(__int128 a0, long double a1) { PI(7701, a0); PF(7702, a1); return a1; }
static long cv616(double x) { long y = x; return y; }
static short cv617(int pad, long x) { (void)pad; return x; }
static short cv618(int x) { short y = x; return y; }
static _Bool (*volatile cv619_p)(long);
static _Bool cv619(long x) { return x; }
static _Bool (*volatile cv619_p)(long) = cv619;
static __int128 cv620(int pad, int x) { (void)pad; return x; }
static unsigned char cv621(long double x) { return x; }
static float cv622(unsigned char x) { return x; }
static long double cv623(int pad, long double x) { (void)pad; return x; }
static int cv624(unsigned long x) { int y = x; return y; }
static unsigned long cv625(long double x) { return x; }
static unsigned long (*volatile cv626_p)(int);
static unsigned long cv626(int x) { return x; }
static unsigned long (*volatile cv626_p)(int) = cv626;
static _Bool cv627(long long x) { _Bool y = x; return y; }
static _Bool m628(unsigned long a0, long double a1, short a2, float a3, float a4, unsigned long a5, unsigned char a6, short a7, float a8) { PI(7709, a0); PF(7710, a1); PI(7711, a2); PF(7712, a3); PF(7713, a4); PI(7714, a5); PI(7715, a6); PI(7716, a7); PF(7717, a8); return a0; }
static void f15(unsigned char p0) {
  _Bool ar15_1[4] = { ((_Bool)0), ((_Bool)0), ((_Bool)0), ((_Bool)0) };
  long i15_3 = vg15_2;
  struct B15_4 b15_5 = { 1, 5UL, 1 };
  long a15_7 = vg15_6; long *pa15_8 = &a15_7; sinkp(pa15_8);
  long double ar15_9[3] = { 0x1p127L, 0xap0L, (-0x7p-2L) };
  unsigned __int128 h15_11 = vg15_10;
  struct B15_16 b15_17 = { 1, ((unsigned char)248), 1 };
  static long long sl15_18 = 33LL;
  PI(7684, ((unsigned char)(1 != sl15_18))); //C
  PI(7685, cv608(((long long)(h15_11 / h15_11)))); //C
  PI(7686, (h15_11 - ((long)((short)100)))); //C
  PI(7687, (b15_5.m | ((unsigned char)253))); //C
  PI(7688, cv609(609, (ar15_1[i15_3] > g15_15))); //C
  PI(7689, (ar15_1[i15_3] & p0)); //C
  PI(7696, m612(cv610((1 % b15_5.m)), ((unsigned)ar15_9[1]), ((unsigned char)253), ((long double)cv611(((long)((short)100)))), p0, sl15_18)); //C
  PI(7697, (1 - ((unsigned char)253))); //C
  PI(7698, ((*pa15_8) / 18446744073709551615UL)); //C
  PI(7699, ((int)h15_11)); //C
  PI(7700, (((18446744073709551615UL % 18446744073709551615UL) - cv613(((unsigned char)253))) == h15_11)); //C
  PF(7703, m615(((unsigned long)b15_17.m), p0)); //C
  PI(7704, (p0 ^ cv616((g15_15 ^ 1)))); //C
  PI(7705, cv617(617, ((id15_12(vg15_13) || h15_11) / (g15_14 + ((unsigned char)253))))); //C
  PI(7706, cv618((b15_5.m >= p0))); //C
  PI(7707, (((ar15_9[1] < 0xffffffffffffffffp-1L) != (g15_15 ^ ar15_1[i15_3])) ^ cv621((((long)((short)100)) | ((unsigned char)253))))); //C
  PI(7708, (h15_11 < id15_12(vg15_13))); //C
  PI(7718, m628(cv624(cv623(623, 1)), (!(b15_17.m - 1)), (!sl15_18), cv625((+ar15_1[i15_3])), ((ar15_1[i15_3] - ar15_1[i15_3]) & (*pa15_8)), ((long)((short)100)), cv626_p((ar15_1[i15_3] >> 1)), (p0 != cv627((*pa15_8))), (1 ? sl15_18 : 1))); //C
}
struct S16_2 { long q; _Bool m; char e; };
struct S16_2 s16_3 = { 1, ((_Bool)1), 3 };
struct S16_5 { long q; unsigned char m; char e; };
static volatile _Bool vg16_7 = ((_Bool)1);
static volatile unsigned char vg16_9 = ((unsigned char)0);
static volatile double vg16_11 = (-0x1fffffffffffffp971);
struct S16_13 { char c; short d; __int128 m; char e; };
struct S16_13 s16_14 = { 1, 1, ((__int128)(-3LL)), 3 };
static _Bool cv629(int x) { return x; }
static long m630(unsigned long a0, long long a1, double a2, long long a3, int a4, int a5) { PI(7721, a0); PI(7722, a1); PF(7723, a2); PI(7724, a3); PI(7725, a4); PI(7726, a5); return a5; }
static __int128 cv631(unsigned __int128 x) { __int128 y = x; return y; }
static int cv632(float x) { return x; }
static _Bool cv633(double x) { return x; }
static long double cv634(long x) { return x; }
static short m635(float a0, short a1) { PF(7829, a0); PI(7830, a1); return a0; }
static unsigned __int128 (*volatile cv636_p)(int);
static unsigned __int128 cv636(int x) { return x; }
static unsigned __int128 (*volatile cv636_p)(int) = cv636;
static short cv637(int pad, __int128 x) { (void)pad; return x; }
static unsigned long m638(long double a0, unsigned char a1, unsigned __int128 a2, unsigned char a3, double a4) { PF(7832, a0); PI(7833, a1); PI(7834, a2); PI(7835, a3); PF(7836, a4); return a4; }
static _Bool cv639(unsigned __int128 x) { return x; }
static unsigned cv640(__int128 x) { unsigned y = x; return y; }
static unsigned long cv641(double x) { unsigned long y = x; return y; }
static unsigned long cv642(long double x) { return x; }
static long double cv643(long double x) { long double y = x; return y; }
static unsigned __int128 cv644(int pad, unsigned long x) { (void)pad; return x; }
static unsigned cv645(int pad, _Bool x) { (void)pad; return x; }
static short cv646(int pad, unsigned __int128 x) { (void)pad; return x; }
static unsigned char m647(unsigned long a0, int a1, __int128 a2, long double a3, unsigned __int128 a4, unsigned __int128 a5, unsigned a6, short a7, __int128 a8, double a9, long double a10, unsigned char a11, long long a12, _Bool a13) { PI(7939, a0); PI(7940, a1); PI(7941, a2); PF(7942, a3); PI(7943, a4); PI(7944, a5); PI(7945, a6); PI(7946, a7); PI(7947, a8); PF(7948, a9); PF(7949, a10); PI(7950, a11); PI(7951, a12); PI(7952, a13); return a3; }
static long long cv648(__int128 x) { long long y = x; return y; }
static unsigned char cv649(int pad, double x) { (void)pad; return x; }
static unsigned __int128 cv650(long x) { return x; }
static _Bool cv651(int pad, __int128 x) { (void)pad; return x; }
static long double (*volatile cv652_p)(int);
static long double cv652(int x) { return x; }
static long double (*volatile cv652_p)(int) = cv652;
static unsigned long cv653(__int128 x) { unsigned long y = x; return y; }
static unsigned m654(int a0, int a1, long long a2, long double a3, unsigned long a4, unsigned long a5, long long a6, double a7, long a8) { PI(8355, a0); PI(8356, a1); PI(8357, a2); PF(8358, a3); PI(8359, a4); PI(8360, a5); PI(8361, a6); PF(8362, a7); PI(8363, a8); return a0; }
static __int128 cv655(int pad, unsigned x) { (void)pad; return x; }
static long long (*volatile cv656_p)(unsigned long);
static long long cv656(unsigned long x) { return x; }
static long long (*volatile cv656_p)(unsigned long) = cv656;
static unsigned long cv657(int x) { unsigned long y = x; return y; }
static unsigned char cv658(int pad, _Bool x) { (void)pad; return x; }
static float cv659(int x) { float y = x; return y; }
static unsigned __int128 cv660(unsigned __int128 x) { unsigned __int128 y = x; return y; }
static float cv661(double x) { float y = x; return y; }
static short m662(unsigned __int128 a0, unsigned char a1, int a2, long a3, double a4, long a5, float a6, int a7, double a8, unsigned long a9, float a10, unsigned long a11, _Bool a12, long double a13) { PI(8366, a0); PI(8367, a1); PI(8368, a2); PI(8369, a3); PF(8370, a4); PI(8371, a5); PF(8372, a6); PI(8373, a7); PF(8374, a8); PI(8375, a9); PF(8376, a10); PI(8377, a11); PI(8378, a12); PF(8379, a13); return a12; }
static void f16(void) {
  static double sl16_1 = (-0x1fffffffffffffp971);
  static long double sl16_4 = 0x1p127L;
  struct S16_5 s16_6 = { 1, ((unsigned char)0), 3 };
  _Bool h16_8 = vg16_7;
  unsigned char h16_10 = vg16_9;
  double h16_12 = vg16_11;
  struct S16_13 *ps16_15 = &s16_14;
  static int sl16_16 = 2147483647;
  PI(7719, cv629((!ps16_15->m))); //C
  PI(7720, (0x1p0f >= (sl16_1 * 0x1p0f))); //C
  PI(7727, m630(s16_6.m, (s16_6.m - sl16_16), sl16_1, h16_10, (+(0x1p0f ? s16_6.m : ((_Bool)0))), ((short)(sl16_4 < s16_6.m)))); //C
  va(7727, "iidiqqLiiii", ((9223372036854775806LL << h16_8) < (sl16_4 ? h16_10 : 0xfffff000u)), s16_6.m, h16_12, (h16_10 == (h16_8 & ((_Bool)0))), ps16_15->m, ps16_15->m, sl16_4, (ps16_15->m <= (((_Bool)0) || 0x1p127f)), (!sl16_4), (cv631(s16_6.m) || 0x1p0f), sl16_16); //C
  PI(7828, (!cv632(s16_3.m))); //C
  PI(7831, m635(cv633(sl16_16), cv634(((int)s16_6.m)))); //C
  PI(7837, m638(s16_3.m, (9223372036854775806LL % 9223372036854775806LL), ((_Bool)0), (s16_3.m | (h16_8 >> ((_Bool)0))), (cv637(637, s16_3.m) == (ps16_15->m && ps16_15->m)))); //C
  PI(7838, (-cv639(0xfffff000u))); //C
  va(7838, "diiuiummLii", h16_12, s16_3.m, ((unsigned char)h16_10), cv640((sl16_16 > sl16_16)), ((_Bool)0), ((unsigned)ps16_15->m), cv641(((_Bool)0)), ((ps16_15->m != ps16_15->m) ? (0xfffff000u + s16_3.m) : cv642(9223372036854775806LL)), cv643((h16_10 & ((_Bool)0))), s16_6.m, (s16_6.m ? s16_3.m : h16_10)); //C
  PI(7953, m647(h16_8, (((_Bool)0) > (0x1p0f + sl16_4)), s16_6.m, cv645(645, sl16_4), (-ps16_15->m), ((unsigned)9223372036854775806LL), (0xfffff000u | ((_Bool)0)), (sl16_1 || h16_10), ((_Bool)0), (ps16_15->m ? h16_12 : h16_10), cv646(646, 9223372036854775806LL), (((unsigned char)s16_3.m) >> s16_3.m), ((sl16_16 + 0x1p0f) >= (~0xfffff000u)), (0x1p0f <= h16_12))); //C
  va(7953, "m", ((unsigned long)((_Bool)0))); //C
  va(8053, "liiQ", cv648((h16_8 % 0xfffff000u)), cv649(649, (0xfffff000u < ((_Bool)0))), h16_10, cv650((s16_3.m / sl16_1))); //C
  va(8153, "didd", 0x1p127f, ((_Bool)0), 0x1p127f, (0x1p127f * ((_Bool)0))); //C
  PI(8254, (cv651(651, (sl16_16 != ps16_15->m)) == s16_6.m)); //C
  va(8254, "Liqdd", cv652_p(h16_10), h16_10, ((__int128)h16_10), h16_12, (0x1p0f * h16_8)); //C
  PI(8364, m654(((double)(h16_10 << s16_6.m)), cv653(sl16_16), (s16_6.m ^ (!ps16_15->m)), ((_Bool)0), (((_Bool)9223372036854775806LL) > (0x1p0f + h16_12)), h16_8, h16_8, 0xfffff000u, (s16_3.m == h16_10))); //C
  PI(8365, cv656_p((0xfffff000u >= 0x1p0f))); //C
  PI(8380, m662((ps16_15->m < s16_6.m), s16_6.m, (s16_3.m <= s16_6.m), ((_Bool)0), (s16_3.m <= 0x1p127f), (cv657(s16_3.m) ? ((long)h16_10) : cv658(658, h16_8)), (((_Bool)0) >= ps16_15->m), cv659(s16_3.m), s16_6.m, (h16_10 != sl16_4), ((_Bool)((_Bool)0)), cv661((sl16_4 > 0x1p127f)), ((0x1p0f - sl16_4) != (s16_6.m - s16_3.m)), 0x1p127f)); //C
}
static volatile short vg17_1 = ((short)256);
static volatile unsigned char vg17_3 = ((unsigned char)254);
long ar17_5[5] = { 0L, (-1L), 0L, (-1L), (-379L) };
static volatile long long vg17_6 = 32LL;
static volatile _Bool vg17_8 = ((_Bool)0);
static volatile float vg17_10 = 0x1p127f;
static long double g17_13 = 0xffffffffffffffffp64L;
struct S17_14 { long q; unsigned char m; char e; };
static volatile __int128 vg17_16 = ((__int128)4294967296LL);
struct S17_18 { char c[3]; unsigned long m; char e; };
struct S17_18 s17_19 = { { 1 }, 4294967295UL, 3 };
static long double cv663(unsigned char x) { long double y = x; return y; }
static int cv664(short x) { int y = x; return y; }
static short cv665(float x) { return x; }
static unsigned long cv666(unsigned x) { unsigned long y = x; return y; }
static long long cv667(_Bool x) { return x; }
static long cv668(unsigned long x) { return x; }
static short cv669(int pad, long x) { (void)pad; return x; }
static long double cv670(double x) { return x; }
static unsigned (*volatile cv671_p)(long);
static unsigned cv671(long x) { return x; }
static unsigned (*volatile cv671_p)(long) = cv671;
static unsigned char (*volatile cv672_p)(long double);
static unsigned char cv672(long double x) { return x; }
static unsigned char (*volatile cv672_p)(long double) = cv672;
static float cv673(int pad, unsigned long x) { (void)pad; return x; }
static int cv674(_Bool x) { int y = x; return y; }
static float cv675(unsigned x) { float y = x; return y; }
static long long m676(long double a0, unsigned a1, unsigned __int128 a2, unsigned a3, int a4, int a5, unsigned __int128 a6, unsigned __int128 a7, int a8, unsigned __int128 a9, __int128 a10, short a11, long long a12, long double a13) { PF(8681, a0); PI(8682, a1); PI(8683, a2); PI(8684, a3); PI(8685, a4); PI(8686, a5); PI(8687, a6); PI(8688, a7); PI(8689, a8); PI(8690, a9); PI(8691, a10); PI(8692, a11); PI(8693, a12); PF(8694, a13); return a3; }
static long long cv677(int pad, short x) { (void)pad; return x; }
static long double cv678(double x) { long double y = x; return y; }
static unsigned cv679(unsigned char x) { unsigned y = x; return y; }
static long long cv680(int x) { return x; }
static double cv681(unsigned long x) { return x; }
static long double cv682(float x) { return x; }
static double cv683(int pad, double x) { (void)pad; return x; }
static short m684(unsigned a0, long a1) { PI(8801, a0); PI(8802, a1); return a1; }
static unsigned char cv685(int pad, short x) { (void)pad; return x; }
static float cv686(_Bool x) { return x; }
static float m687(unsigned a0, _Bool a1) { PI(8905, a0); PI(8906, a1); return a1; }
static short cv688(short x) { return x; }
static long double cv689(unsigned x) { return x; }
static unsigned long cv690(int pad, float x) { (void)pad; return x; }
static _Bool (*volatile cv691_p)(unsigned);
static _Bool cv691(unsigned x) { return x; }
static _Bool (*volatile cv691_p)(unsigned) = cv691;
static void f17(long double p0, unsigned __int128 p1, double p2) {
  short h17_2 = vg17_1;
  unsigned char h17_4 = vg17_3;
  long long h17_7 = vg17_6;
  _Bool h17_9 = vg17_8;
  float a17_11 = vg17_10; float *pa17_12 = &a17_11; sinkp(pa17_12);
  struct S17_14 s17_15 = { 1, ((unsigned char)5), 3 };
  __int128 h17_17 = vg17_16;
  struct S17_18 *ps17_20 = &s17_19;
  va(8380, "iLlii", h17_2, cv663(((double)p0)), ((-9223372036854775807LL - 1) + h17_4), h17_4, h17_9); //C
  va(8480, "miiLLdmliqL", cv666(cv665(ar17_5[2])), ((ar17_5[2] << h17_9) <= cv667(h17_9)), cv669(669, cv668(s17_15.m)), cv670(h17_9), p0, ((float)p0), ps17_20->m, ((long long)((_Bool)0)), (p1 < ((_Bool)1)), h17_17, ((-g17_13) - (h17_4 ^ h17_7))); //C
  va(8580, "i", ((_Bool)1)); //C
  PI(8695, m676(cv672_p((ar17_5[2] < h17_2)), h17_7, ((((_Bool)1) < ps17_20->m) < ((*pa17_12) + ((long long)((_Bool)0)))), ((long long)((long long)((_Bool)0))), ((long long)((_Bool)0)), (h17_7 && p2), (ps17_20->m > (+h17_2)), h17_7, ((unsigned long)p0), (ps17_20->m + ((long long)((_Bool)0))), (cv675(p2) != (((long long)((_Bool)0)) * g17_13)), ((h17_7 * h17_2) & (h17_2 + h17_9)), p2, h17_2)); //C
  PI(8696, (h17_4 > (-(h17_9 >= (*pa17_12))))); //C
  PI(8697, (h17_17 & (((long long)((_Bool)0)) % ps17_20->m))); //C
  PI(8698, (h17_9 < (*pa17_12))); //C
  PI(8699, (h17_2 >> ((_Bool)1))); //C
  va(8699, "iullLdLQLiQ", ((p2 > h17_9) == (h17_4 != ((long long)((_Bool)0)))), cv679((((_Bool)1) >= p2)), (((long long)((_Bool)0)) % (g17_13 || ar17_5[2])), ((((_Bool)1) >= s17_15.m) - cv680(p0)), g17_13, cv681(((short)s17_15.m)), p0, (p1 * h17_4), cv682(h17_2), (h17_2 | ((_Bool)1)), p1); //C
  PF(8800, ((double)(-9223372036854775807LL - 1))); //C
  PI(8803, m684((h17_4 * p2), cv683(683, (((_Bool)1) >= s17_15.m)))); //C
  va(8803, "LLl", g17_13, g17_13, (((long long)((_Bool)0)) ^ h17_4)); //C
  PI(8904, cv685(685, s17_15.m)); //C
  PF(8907, m687(p0, ((short)cv686((*pa17_12))))); //C
  PF(8908, (cv689(cv688(h17_4)) * ((_Bool)(h17_17 <= h17_17)))); //C
  PF(8909, (s17_15.m ? h17_4 : 0xffffffp-149f)); //C
  PI(8910, ((p0 > ((_Bool)1)) * ((long long)((_Bool)0)))); //C
  va(8910, "dmdiQid", (*pa17_12), cv690(690, (-0xffffffp-149f)), p2, ((((long long)((_Bool)0)) != ps17_20->m) << cv691_p(p0)), p1, (s17_15.m < h17_4), 0xffffffp-149f); //C
}
struct B18_1 { unsigned long pre : 13; _Bool m : 1; };
unsigned ar18_3[5] = { 4294967293u, 0x0u, 0xfffffff8u, 127u, 0x0u };
static volatile short vg18_4 = 0;
static volatile float vg18_6 = 0x1p-126f;
static volatile _Bool vg18_9 = ((_Bool)1);
static _Bool id18_8(_Bool x) { return x; }
static volatile double vg18_10 = 0x1p63;
static volatile _Bool vg18_12 = ((_Bool)1);
struct S18_15 { long q; __int128 m; char e; };
struct S18_15 s18_16 = { 1, ((__int128)8LL), 3 };
volatile __int128 g18_18 = ((__int128)(((unsigned __int128)0xfedcba987654321ULL << 64) | 0x0ULL));
static unsigned char cv692(long long x) { unsigned char y = x; return y; }
static short cv693(int pad, int x) { (void)pad; return x; }
static _Bool cv694(unsigned char x) { _Bool y = x; return y; }
static _Bool cv695(double x) { return x; }
static double cv696(long long x) { double y = x; return y; }
static long m697(double a0, unsigned __int128 a1, unsigned a2, unsigned long a3, unsigned char a4, unsigned __int128 a5, float a6, float a7, long long a8, long a9, long a10, _Bool a11) { PF(9012, a0); PI(9013, a1); PI(9014, a2); PI(9015, a3); PI(9016, a4); PI(9017, a5); PF(9018, a6); PF(9019, a7); PI(9020, a8); PI(9021, a9); PI(9022, a10); PI(9023, a11); return a11; }
static unsigned __int128 cv698(unsigned x) { unsigned __int128 y = x; return y; }
static unsigned long cv699(unsigned long x) { return x; }
static unsigned cv700(double x) { unsigned y = x; return y; }
static unsigned char cv701(unsigned x) { unsigned char y = x; return y; }
static double (*volatile cv702_p)(_Bool);
static double cv702(_Bool x) { return x; }
static double (*volatile cv702_p)(_Bool) = cv702;
static unsigned long cv703(short x) { return x; }
static float m704(long long a0, long long a1, unsigned a2, unsigned __int128 a3, long a4, long a5, unsigned __int128 a6, __int128 a7, unsigned long a8, float a9, _Bool a10, float a11) { PI(9027, a0); PI(9028, a1); PI(9029, a2); PI(9030, a3); PI(9031, a4); PI(9032, a5); PI(9033, a6); PI(9034, a7); PI(9035, a8); PF(9036, a9); PI(9037, a10); PF(9038, a11); return a9; }
static unsigned __int128 cv705(int pad, _Bool x) { (void)pad; return x; }
static short cv706(long long x) { return x; }
static long long cv707(int pad, int x) { (void)pad; return x; }
static unsigned long cv708(_Bool x) { return x; }
static short cv709(int pad, int x) { (void)pad; return x; }
static int (*volatile cv710_p)(float);
static int cv710(float x) { return x; }
static int (*volatile cv710_p)(float) = cv710;
static float cv711(float x) { return x; }
static long double cv712(int pad, _Bool x) { (void)pad; return x; }
static unsigned long m713(long double a0, long a1, long a2, short a3, unsigned __int128 a4, long long a5) { PF(9242, a0); PI(9243, a1); PI(9244, a2); PI(9245, a3); PI(9246, a4); PI(9247, a5); return a1; }
static long double cv714(int x) { return x; }
static long long cv715(unsigned x) { return x; }
static __int128 cv716(_Bool x) { __int128 y = x; return y; }
static float cv717(int pad, int x) { (void)pad; return x; }
static unsigned cv718(int x) { unsigned y = x; return y; }
static short m719(double a0, long a1, long long a2, short a3, _Bool a4, int a5, unsigned long a6, long a7) { PF(9251, a0); PI(9252, a1); PI(9253, a2); PI(9254, a3); PI(9255, a4); PI(9256, a5); PI(9257, a6); PI(9258, a7); return a5; }
static __int128 (*volatile cv720_p)(short);
static __int128 cv720(short x) { return x; }
static __int128 (*volatile cv720_p)(short) = cv720;
static unsigned char cv721(int pad, long double x) { (void)pad; return x; }
static double cv722(long long x) { return x; }
static unsigned char (*volatile cv723_p)(_Bool);
static unsigned char cv723(_Bool x) { return x; }
static unsigned char (*volatile cv723_p)(_Bool) = cv723;
static unsigned __int128 m724(int a0, _Bool a1, unsigned a2, long a3, unsigned char a4, _Bool a5) { PI(9261, a0); PI(9262, a1); PI(9263, a2); PI(9264, a3); PI(9265, a4); PI(9266, a5); return a1; }
static long long cv725(unsigned x) { return x; }
static float cv726(short x) { return x; }
static long cv727(int pad, unsigned __int128 x) { (void)pad; return x; }
static unsigned __int128 (*volatile cv728_p)(short);
static unsigned __int128 cv728(short x) { return x; }
static unsigned __int128 (*volatile cv728_p)(short) = cv728;
static _Bool (*volatile cv729_p)(_Bool);
static _Bool cv729(_Bool x) { return x; }
static _Bool (*volatile cv729_p)(_Bool) = cv729;
static double m730(float a0, unsigned __int128 a1, unsigned long a2, long double a3, unsigned char a4, unsigned char a5, double a6) { PF(9268, a0); PI(9269, a1); PI(9270, a2); PF(9271, a3); PI(9272, a4); PI(9273, a5); PF(9274, a6); return a5; }
static unsigned __int128 cv731(__int128 x) { unsigned __int128 y = x; return y; }
static long double (*volatile cv732_p)(unsigned long);
static long double cv732(unsigned long x) { return x; }
static long double (*volatile cv732_p)(unsigned long) = cv732;
static long double cv733(short x) { return x; }
static short cv734(unsigned char x) { return x; }
static __int128 cv735(unsigned char x) { return x; }
static void f18(void) {
  struct B18_1 b18_2 = { 1, ((_Bool)0) };
  short i18_5 = vg18_4;
  float h18_7 = vg18_6;
  double h18_11 = vg18_10;
  _Bool h18_13 = vg18_12;
  unsigned long ar18_14[5] = { 1431655765UL, 256UL, 18446744073709551615UL, 100UL, 1431655765UL };
  struct S18_15 *ps18_17 = &s18_16;
  static unsigned long sl18_19 = 31UL;
  PI(9011, (+(ar18_14[4] != ps18_17->m))); //C
  PI(9024, m697(cv692(256UL), ((unsigned __int128)ps18_17->m), sl18_19, h18_13, cv694(cv693(693, sl18_19)), (ar18_14[4] % (-1L)), ar18_14[4], (b18_2.m != g18_18), ((((unsigned char)0) & (-3LL)) % cv695((-3LL))), cv696(h18_7), (h18_7 < h18_7), ar18_14[4])); //C
  PI(9025, (((unsigned char)0) ? ps18_17->m : b18_2.m)); //C
  PI(9026, (ps18_17->m == ps18_17->m)); //C
  PF(9039, m704(cv700((256UL / ar18_14[4])), (-1L), ((256UL ^ (-1L)) / id18_8(vg18_9)), h18_13, (id18_8(vg18_9) && h18_11), (-3LL), ar18_14[4], cv701(256UL), (sl18_19 ^ ar18_14[4]), (((unsigned char)0) == ps18_17->m), cv703(cv702_p((-3LL))), ((h18_7 / h18_11) <= h18_11))); //C
  va(9039, "immdqquqiu", id18_8(vg18_9), ((-1L) % ar18_14[4]), (sl18_19 >> h18_13), (256UL - h18_7), (g18_18 ^ cv706(256UL)), (((unsigned char)0) / ps18_17->m), ((id18_8(vg18_9) & b18_2.m) & ((unsigned)g18_18)), ps18_17->m, (+b18_2.m), (*(ar18_3 + i18_5))); //C
  PI(9140, cv707(707, (b18_2.m != h18_7))); //C
  PI(9141, cv708((-3LL))); //C
  va(9141, "iiiiui", id18_8(vg18_9), cv709(709, (h18_7 <= (*(ar18_3 + i18_5)))), (((float)((unsigned char)0)) <= id18_8(vg18_9)), cv710_p(h18_13), (h18_13 | ((*(ar18_3 + i18_5)) + b18_2.m)), ((unsigned char)0)); //C
  PI(9248, m713(ar18_14[4], (((unsigned char)0) | ar18_14[4]), cv712(712, ((unsigned char)0)), ar18_14[4], (*(ar18_3 + i18_5)), 256UL)); //C
  PI(9249, (cv714((h18_13 || b18_2.m)) <= cv715(((long)ar18_14[4])))); //C
  PI(9250, ((unsigned)cv716((256UL << b18_2.m)))); //C
  PI(9259, m719((-((-3LL) % (-3LL))), cv717(717, id18_8(vg18_9)), cv718(sl18_19), ((-3LL) - sl18_19), h18_13, (ar18_14[4] >= 256UL), sl18_19, b18_2.m)); //C
  PI(9260, (h18_13 <= g18_18)); //C
  PI(9267, m724(ar18_14[4], ((*(ar18_3 + i18_5)) * cv721(721, sl18_19)), cv723_p(cv722(((unsigned char)0))), sl18_19, ((unsigned char)0), h18_11)); //C
  PF(9275, m730(cv725((((unsigned char)0) / id18_8(vg18_9))), g18_18, h18_13, cv726(h18_7), (sl18_19 != ar18_14[4]), cv727(727, sl18_19), ar18_14[4])); //C
  va(9275, "iidmiimii", (cv732_p(((unsigned char)0)) < cv733(ar18_14[4])), ((unsigned char)0), (h18_7 - (-3LL)), sl18_19, cv734((*(ar18_3 + i18_5))), ((unsigned char)0), (256UL + sl18_19), id18_8(vg18_9), ((short)((unsigned)h18_13))); //C
  PI(9376, cv735(h18_13)); //C
}
static volatile long double vg19_1 = (-0x1p127L);
long ar19_5[4] = { (-1L), (-9223372036854775807L - 1), 35184372088832L, 2147483647L };
static volatile float vg19_6 = 0x1p64f;
struct S19_9 { double dd; char c; double m; char e; };
struct S19_9 s19_10 = { 1, 1, 0x1fffffffffffffp0, 3 };
struct B19_11 { unsigned pre : 1; unsigned long m : 64; unsigned post : 17; };
struct S19_13 { char c; short d; __int128 m; char e; };
struct S19_15 { char c[3]; int m; char e; };
static unsigned long (*volatile cv736_p)(long);
static unsigned long cv736(long x) { return x; }
static unsigned long (*volatile cv736_p)(long) = cv736;
static _Bool m737(__int128 a0, _Bool a1, double a2, long long a3, float a4, _Bool a5, unsigned a6, long a7) { PI(9377, a0); PI(9378, a1); PF(9379, a2); PI(9380, a3); PF(9381, a4); PI(9382, a5); PI(9383, a6); PI(9384, a7); return a7; }
static __int128 cv738(unsigned long x) { return x; }
static long long (*volatile cv739_p)(_Bool);
static long long cv739(_Bool x) { return x; }
static long long (*volatile cv739_p)(_Bool) = cv739;
static short (*volatile cv740_p)(__int128);
static short cv740(__int128 x) { return x; }
static short (*volatile cv740_p)(__int128) = cv740;
static unsigned char cv741(_Bool x) { return x; }
static int cv742(_Bool x) { int y = x; return y; }
static short cv743(int pad, long double x) { (void)pad; return x; }
static double m744(float a0, unsigned char a1, float a2, unsigned a3, float a4, long a5, __int128 a6, unsigned a7) { PF(9389, a0); PI(9390, a1); PF(9391, a2); PI(9392, a3); PF(9393, a4); PI(9394, a5); PI(9395, a6); PI(9396, a7); return a0; }
static _Bool (*volatile cv745_p)(long long);
static _Bool cv745(long long x) { return x; }
static _Bool (*volatile cv745_p)(long long) = cv745;
static float (*volatile cv746_p)(long);
static float cv746(long x) { return x; }
static float (*volatile cv746_p)(long) = cv746;
static float (*volatile cv747_p)(long double);
static float cv747(long double x) { return x; }
static float (*volatile cv747_p)(long double) = cv747;
static long double m748(short a0, float a1, long long a2, unsigned a3, float a4) { PI(9398, a0); PF(9399, a1); PI(9400, a2); PI(9401, a3); PF(9402, a4); return a2; }
static short (*volatile cv749_p)(unsigned char);
static short cv749(unsigned char x) { return x; }
static short (*volatile cv749_p)(unsigned char) = cv749;
static _Bool cv750(long x) { _Bool y = x; return y; }
static unsigned long (*volatile cv751_p)(short);
static unsigned long cv751(short x) { return x; }
static unsigned long (*volatile cv751_p)(short) = cv751;
static _Bool cv752(int pad, unsigned __int128 x) { (void)pad; return x; }
static int m753(short a0, unsigned char a1) { PI(9607, a0); PI(9608, a1); return a1; }
static double (*volatile cv754_p)(unsigned char);
static double cv754(unsigned char x) { return x; }
static double (*volatile cv754_p)(unsigned char) = cv754;
static unsigned cv755(double x) { return x; }
static _Bool cv756(short x) { return x; }
static _Bool cv757(__int128 x) { _Bool y = x; return y; }
static unsigned __int128 cv758(int pad, __int128 x) { (void)pad; return x; }
static unsigned __int128 cv759(unsigned long x) { return x; }
static unsigned long (*volatile cv760_p)(_Bool);
static unsigned long cv760(_Bool x) { return x; }
static unsigned long (*volatile cv760_p)(_Bool) = cv760;
static unsigned cv761(unsigned x) { return x; }
static unsigned __int128 cv762(int pad, unsigned char x) { (void)pad; return x; }
static long long cv763(int pad, int x) { (void)pad; return x; }
static unsigned cv764(double x) { return x; }
static long cv765(int pad, unsigned long x) { (void)pad; return x; }
static int cv766(int pad, long double x) { (void)pad; return x; }
static double cv767(_Bool x) { double y = x; return y; }
static float (*volatile cv768_p)(unsigned char);
static float cv768(unsigned char x) { return x; }
static float (*volatile cv768_p)(unsigned char) = cv768;
static float m769(int a0, long a1, double a2, short a3, long a4, float a5, float a6) { PI(9710, a0); PI(9711, a1); PF(9712, a2); PI(9713, a3); PI(9714, a4); PF(9715, a5); PF(9716, a6); return a2; }
static long cv770(int pad, long long x) { (void)pad; return x; }
static _Bool m771(float a0, unsigned a1, unsigned __int128 a2, unsigned char a3, unsigned long a4, long long a5, float a6) { PF(9719, a0); PI(9720, a1); PI(9721, a2); PI(9722, a3); PI(9723, a4); PI(9724, a5); PF(9725, a6); return a6; }
static float cv772(long x) { float y = x; return y; }
static long double cv773(long x) { return x; }
static long long (*volatile cv774_p)(double);
static long long cv774(double x) { return x; }
static long long (*volatile cv774_p)(double) = cv774;
static unsigned __int128 cv775(int pad, long x) { (void)pad; return x; }
static long long cv776(long x) { return x; }
static long long cv777(int pad, long x) { (void)pad; return x; }
static _Bool (*volatile cv778_p)(double);
static _Bool cv778(double x) { return x; }
static _Bool (*volatile cv778_p)(double) = cv778;
static short cv779(unsigned __int128 x) { return x; }
static __int128 cv780(long long x) { return x; }
static unsigned cv781(long x) { unsigned y = x; return y; }
static unsigned char m782(unsigned a0, double a1, __int128 a2, _Bool a3, unsigned a4, long long a5, unsigned long a6, int a7, short a8, unsigned char a9, long double a10, _Bool a11, long a12, short a13, long long a14, __int128 a15, double a16, unsigned char a17) { PI(9727, a0); PF(9728, a1); PI(9729, a2); PI(9730, a3); PI(9731, a4); PI(9732, a5); PI(9733, a6); PI(9734, a7); PI(9735, a8); PI(9736, a9); PF(9737, a10); PI(9738, a11); PI(9739, a12); PI(9740, a13); PI(9741, a14); PI(9742, a15); PF(9743, a16); PI(9744, a17); return a11; }
static double cv783(int pad, short x) { (void)pad; return x; }
static unsigned long cv784(long long x) { return x; }
static void f19(void) {
  long double a19_2 = vg19_1; long double *pa19_3 = &a19_2; sinkp(pa19_3);
  static __int128 sl19_4 = ((__int128)127LL);
  float a19_7 = vg19_6; float *pa19_8 = &a19_7; sinkp(pa19_8);
  struct B19_11 b19_12 = { 1, 9223372036854775808UL, 1 };
  struct S19_13 s19_14 = { 1, 1, ((__int128)127LL), 3 };
  struct S19_15 s19_16 = { { 1 }, 2147483647, 3 };
  PI(9385, m737((sl19_4 <= ar19_5[0]), (0x1p-1L + b19_12.m), (*pa19_3), cv736_p(s19_10.m), ((!ar19_5[0]) <= (sl19_4 | ar19_5[0])), 0x40u, (0x40u | ar19_5[0]), (((_Bool)0) <= ar19_5[0]))); //C
  PF(9386, (ar19_5[0] - s19_10.m)); //C
  PI(9387, (cv738(((_Bool)0)) ? cv739_p(((_Bool)0)) : cv740_p(sl19_4))); //C
  PI(9388, (((a19_7 || sl19_4) < (*pa19_3)) ? (((_Bool)0) || s19_10.m) : (a19_7 == (0x1p-1L * 0x1p-1L)))); //C
  PF(9397, m744(s19_10.m, s19_16.m, cv741((0x40u != s19_10.m)), (-(~((_Bool)0))), s19_10.m, cv742(s19_16.m), (s19_14.m <= cv743(743, ar19_5[0])), (b19_12.m >= s19_16.m))); //C
  PF(9403, m748(cv745_p(((long long)((_Bool)0))), (((_Bool)0) || cv746_p(((_Bool)0))), cv747_p(((_Bool)0)), (sl19_4 <= s19_16.m), s19_10.m)); //C
  va(9403, "di", a19_7, (cv749_p(((_Bool)0)) || (s19_10.m <= ar19_5[0]))); //C
  va(9503, "qiidmiim", sl19_4, s19_16.m, cv750(b19_12.m), ((double)(s19_16.m * a19_7)), (+b19_12.m), (sl19_4 && s19_14.m), (ar19_5[0] >= s19_14.m), cv751_p((0x40u >= ar19_5[0]))); //C
  PF(9604, ((b19_12.m * ((long double)((_Bool)0))) * 0x40u)); //C
  PI(9605, cv752(752, (s19_14.m / (ar19_5[0] && 0x1p-1L)))); //C
  PI(9606, (b19_12.m >= 0x1p-1L)); //C
  PI(9609, m753((!0x40u), 0x40u)); //C
  va(9609, "LduiiuiLldQ", (*pa19_3), cv754_p(0x40u), cv755((ar19_5[0] != ar19_5[0])), (((_Bool)0) - ((_Bool)0)), (ar19_5[0] >= sl19_4), (cv756(((_Bool)0)) + 0x40u), cv757(s19_16.m), ((*pa19_3) - s19_10.m), ((long long)(a19_7 >= (*pa19_3))), ((float)cv760_p(ar19_5[0])), cv762(762, cv761(0x40u))); //C
  PF(9717, m769(ar19_5[0], cv763(763, 0x40u), cv764((b19_12.m != 0x40u)), cv765(765, ((unsigned long)sl19_4)), cv767(cv766(766, ar19_5[0])), cv768_p((+0x40u)), ((long long)(s19_10.m < a19_7)))); //C
  PI(9718, (sl19_4 + sl19_4)); //C
  PI(9726, m771(s19_10.m, (0x40u <= s19_10.m), (s19_16.m + b19_12.m), b19_12.m, cv770(770, s19_10.m), ((_Bool)0), ((double)s19_16.m))); //C
  PI(9745, m782((s19_16.m / s19_10.m), cv774_p(cv773(0x40u)), cv775(775, ((_Bool)0)), cv777(777, cv776(((_Bool)0))), (+((unsigned)b19_12.m)), s19_10.m, cv778_p((s19_16.m >= s19_16.m)), s19_16.m, b19_12.m, ((s19_14.m < 0x40u) >= a19_7), cv779((0x1p-1L ? ar19_5[0] : b19_12.m)), (!sl19_4), cv781((s19_14.m < ((_Bool)0))), (b19_12.m <= 0x40u), ((a19_7 && (*pa19_3)) && sl19_4), ((int)b19_12.m), ((((_Bool)0) || sl19_4) ^ (sl19_4 <= b19_12.m)), ((long)ar19_5[0]))); //C
  va(9745, "idlmLdu", ((s19_14.m <= b19_12.m) || (sl19_4 <= ((_Bool)0))), cv783(783, b19_12.m), (+((long long)0x1p-1L)), cv784(((_Bool)0)), 0x1p-1L, s19_10.m, 0x40u); //C
}
int main(void) {
  f0();
  f1(0x8000000000000001p0L, 255.0);
  f2(((unsigned char)7));
  f3(0x1p-126f);
  f4();
  f5();
  f6();
  f7();
  f8();
  f9();
  f10();
  f11();
  f12();
  f13();
  f14(0x1p-1022);
  f15(((unsigned char)128));
  f16();
  f17(0xaaaaaaaaaaaaaaabp-65L, (((unsigned __int128)0x0ULL << 64) | 0xffffffffffffffffULL), 0x1p-1022);
  f18();
  f19();
  return 0;
}
