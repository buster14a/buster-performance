// t4.c (written by a script): records of 1 to 24 bytes of char, short, int and float members, passed by value at
// each argument position, returned, and passed straight from a call; compared with clang's.
#include <stdio.h>
typedef struct { char b[1]; } C1;
static C1 make_c1(int seed) { C1 r; for (int i = 0; i < 1; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c1(C1 v) { long t = 0; for (int i = 0; i < 1; i++) t = t * 7 + v.b[i]; return t; }
static long late_c1(long a, long b, long c, long d, C1 v, long e, C1 w) { return a + b + c + d + e + sum_c1(v) * 3 + sum_c1(w); }
typedef struct { char b[2]; } C2;
static C2 make_c2(int seed) { C2 r; for (int i = 0; i < 2; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c2(C2 v) { long t = 0; for (int i = 0; i < 2; i++) t = t * 7 + v.b[i]; return t; }
static long late_c2(long a, long b, long c, long d, C2 v, long e, C2 w) { return a + b + c + d + e + sum_c2(v) * 3 + sum_c2(w); }
typedef struct { char b[3]; } C3;
static C3 make_c3(int seed) { C3 r; for (int i = 0; i < 3; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c3(C3 v) { long t = 0; for (int i = 0; i < 3; i++) t = t * 7 + v.b[i]; return t; }
static long late_c3(long a, long b, long c, long d, C3 v, long e, C3 w) { return a + b + c + d + e + sum_c3(v) * 3 + sum_c3(w); }
typedef struct { char b[4]; } C4;
static C4 make_c4(int seed) { C4 r; for (int i = 0; i < 4; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c4(C4 v) { long t = 0; for (int i = 0; i < 4; i++) t = t * 7 + v.b[i]; return t; }
static long late_c4(long a, long b, long c, long d, C4 v, long e, C4 w) { return a + b + c + d + e + sum_c4(v) * 3 + sum_c4(w); }
typedef struct { char b[5]; } C5;
static C5 make_c5(int seed) { C5 r; for (int i = 0; i < 5; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c5(C5 v) { long t = 0; for (int i = 0; i < 5; i++) t = t * 7 + v.b[i]; return t; }
static long late_c5(long a, long b, long c, long d, C5 v, long e, C5 w) { return a + b + c + d + e + sum_c5(v) * 3 + sum_c5(w); }
typedef struct { char b[6]; } C6;
static C6 make_c6(int seed) { C6 r; for (int i = 0; i < 6; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c6(C6 v) { long t = 0; for (int i = 0; i < 6; i++) t = t * 7 + v.b[i]; return t; }
static long late_c6(long a, long b, long c, long d, C6 v, long e, C6 w) { return a + b + c + d + e + sum_c6(v) * 3 + sum_c6(w); }
typedef struct { char b[7]; } C7;
static C7 make_c7(int seed) { C7 r; for (int i = 0; i < 7; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c7(C7 v) { long t = 0; for (int i = 0; i < 7; i++) t = t * 7 + v.b[i]; return t; }
static long late_c7(long a, long b, long c, long d, C7 v, long e, C7 w) { return a + b + c + d + e + sum_c7(v) * 3 + sum_c7(w); }
typedef struct { char b[8]; } C8;
static C8 make_c8(int seed) { C8 r; for (int i = 0; i < 8; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c8(C8 v) { long t = 0; for (int i = 0; i < 8; i++) t = t * 7 + v.b[i]; return t; }
static long late_c8(long a, long b, long c, long d, C8 v, long e, C8 w) { return a + b + c + d + e + sum_c8(v) * 3 + sum_c8(w); }
typedef struct { char b[9]; } C9;
static C9 make_c9(int seed) { C9 r; for (int i = 0; i < 9; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c9(C9 v) { long t = 0; for (int i = 0; i < 9; i++) t = t * 7 + v.b[i]; return t; }
static long late_c9(long a, long b, long c, long d, C9 v, long e, C9 w) { return a + b + c + d + e + sum_c9(v) * 3 + sum_c9(w); }
typedef struct { char b[10]; } C10;
static C10 make_c10(int seed) { C10 r; for (int i = 0; i < 10; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c10(C10 v) { long t = 0; for (int i = 0; i < 10; i++) t = t * 7 + v.b[i]; return t; }
static long late_c10(long a, long b, long c, long d, C10 v, long e, C10 w) { return a + b + c + d + e + sum_c10(v) * 3 + sum_c10(w); }
typedef struct { char b[11]; } C11;
static C11 make_c11(int seed) { C11 r; for (int i = 0; i < 11; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c11(C11 v) { long t = 0; for (int i = 0; i < 11; i++) t = t * 7 + v.b[i]; return t; }
static long late_c11(long a, long b, long c, long d, C11 v, long e, C11 w) { return a + b + c + d + e + sum_c11(v) * 3 + sum_c11(w); }
typedef struct { char b[12]; } C12;
static C12 make_c12(int seed) { C12 r; for (int i = 0; i < 12; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c12(C12 v) { long t = 0; for (int i = 0; i < 12; i++) t = t * 7 + v.b[i]; return t; }
static long late_c12(long a, long b, long c, long d, C12 v, long e, C12 w) { return a + b + c + d + e + sum_c12(v) * 3 + sum_c12(w); }
typedef struct { char b[13]; } C13;
static C13 make_c13(int seed) { C13 r; for (int i = 0; i < 13; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c13(C13 v) { long t = 0; for (int i = 0; i < 13; i++) t = t * 7 + v.b[i]; return t; }
static long late_c13(long a, long b, long c, long d, C13 v, long e, C13 w) { return a + b + c + d + e + sum_c13(v) * 3 + sum_c13(w); }
typedef struct { char b[14]; } C14;
static C14 make_c14(int seed) { C14 r; for (int i = 0; i < 14; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c14(C14 v) { long t = 0; for (int i = 0; i < 14; i++) t = t * 7 + v.b[i]; return t; }
static long late_c14(long a, long b, long c, long d, C14 v, long e, C14 w) { return a + b + c + d + e + sum_c14(v) * 3 + sum_c14(w); }
typedef struct { char b[15]; } C15;
static C15 make_c15(int seed) { C15 r; for (int i = 0; i < 15; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c15(C15 v) { long t = 0; for (int i = 0; i < 15; i++) t = t * 7 + v.b[i]; return t; }
static long late_c15(long a, long b, long c, long d, C15 v, long e, C15 w) { return a + b + c + d + e + sum_c15(v) * 3 + sum_c15(w); }
typedef struct { char b[16]; } C16;
static C16 make_c16(int seed) { C16 r; for (int i = 0; i < 16; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c16(C16 v) { long t = 0; for (int i = 0; i < 16; i++) t = t * 7 + v.b[i]; return t; }
static long late_c16(long a, long b, long c, long d, C16 v, long e, C16 w) { return a + b + c + d + e + sum_c16(v) * 3 + sum_c16(w); }
typedef struct { char b[17]; } C17;
static C17 make_c17(int seed) { C17 r; for (int i = 0; i < 17; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c17(C17 v) { long t = 0; for (int i = 0; i < 17; i++) t = t * 7 + v.b[i]; return t; }
static long late_c17(long a, long b, long c, long d, C17 v, long e, C17 w) { return a + b + c + d + e + sum_c17(v) * 3 + sum_c17(w); }
typedef struct { char b[18]; } C18;
static C18 make_c18(int seed) { C18 r; for (int i = 0; i < 18; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c18(C18 v) { long t = 0; for (int i = 0; i < 18; i++) t = t * 7 + v.b[i]; return t; }
static long late_c18(long a, long b, long c, long d, C18 v, long e, C18 w) { return a + b + c + d + e + sum_c18(v) * 3 + sum_c18(w); }
typedef struct { char b[19]; } C19;
static C19 make_c19(int seed) { C19 r; for (int i = 0; i < 19; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c19(C19 v) { long t = 0; for (int i = 0; i < 19; i++) t = t * 7 + v.b[i]; return t; }
static long late_c19(long a, long b, long c, long d, C19 v, long e, C19 w) { return a + b + c + d + e + sum_c19(v) * 3 + sum_c19(w); }
typedef struct { char b[20]; } C20;
static C20 make_c20(int seed) { C20 r; for (int i = 0; i < 20; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c20(C20 v) { long t = 0; for (int i = 0; i < 20; i++) t = t * 7 + v.b[i]; return t; }
static long late_c20(long a, long b, long c, long d, C20 v, long e, C20 w) { return a + b + c + d + e + sum_c20(v) * 3 + sum_c20(w); }
typedef struct { char b[21]; } C21;
static C21 make_c21(int seed) { C21 r; for (int i = 0; i < 21; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c21(C21 v) { long t = 0; for (int i = 0; i < 21; i++) t = t * 7 + v.b[i]; return t; }
static long late_c21(long a, long b, long c, long d, C21 v, long e, C21 w) { return a + b + c + d + e + sum_c21(v) * 3 + sum_c21(w); }
typedef struct { char b[22]; } C22;
static C22 make_c22(int seed) { C22 r; for (int i = 0; i < 22; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c22(C22 v) { long t = 0; for (int i = 0; i < 22; i++) t = t * 7 + v.b[i]; return t; }
static long late_c22(long a, long b, long c, long d, C22 v, long e, C22 w) { return a + b + c + d + e + sum_c22(v) * 3 + sum_c22(w); }
typedef struct { char b[23]; } C23;
static C23 make_c23(int seed) { C23 r; for (int i = 0; i < 23; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c23(C23 v) { long t = 0; for (int i = 0; i < 23; i++) t = t * 7 + v.b[i]; return t; }
static long late_c23(long a, long b, long c, long d, C23 v, long e, C23 w) { return a + b + c + d + e + sum_c23(v) * 3 + sum_c23(w); }
typedef struct { char b[24]; } C24;
static C24 make_c24(int seed) { C24 r; for (int i = 0; i < 24; i++) r.b[i] = (char)(seed + i * 3); return r; }
static long sum_c24(C24 v) { long t = 0; for (int i = 0; i < 24; i++) t = t * 7 + v.b[i]; return t; }
static long late_c24(long a, long b, long c, long d, C24 v, long e, C24 w) { return a + b + c + d + e + sum_c24(v) * 3 + sum_c24(w); }
typedef struct { short b[1]; } S1;
static S1 make_s1(int seed) { S1 r; for (int i = 0; i < 1; i++) r.b[i] = (short)(seed * 1000 + i * 3); return r; }
static long sum_s1(S1 v) { long t = 0; for (int i = 0; i < 1; i++) t = t * 7 + v.b[i]; return t; }
typedef struct { short b[2]; } S2;
static S2 make_s2(int seed) { S2 r; for (int i = 0; i < 2; i++) r.b[i] = (short)(seed * 1000 + i * 3); return r; }
static long sum_s2(S2 v) { long t = 0; for (int i = 0; i < 2; i++) t = t * 7 + v.b[i]; return t; }
typedef struct { short b[3]; } S3;
static S3 make_s3(int seed) { S3 r; for (int i = 0; i < 3; i++) r.b[i] = (short)(seed * 1000 + i * 3); return r; }
static long sum_s3(S3 v) { long t = 0; for (int i = 0; i < 3; i++) t = t * 7 + v.b[i]; return t; }
typedef struct { short b[4]; } S4;
static S4 make_s4(int seed) { S4 r; for (int i = 0; i < 4; i++) r.b[i] = (short)(seed * 1000 + i * 3); return r; }
static long sum_s4(S4 v) { long t = 0; for (int i = 0; i < 4; i++) t = t * 7 + v.b[i]; return t; }
typedef struct { short b[5]; } S5;
static S5 make_s5(int seed) { S5 r; for (int i = 0; i < 5; i++) r.b[i] = (short)(seed * 1000 + i * 3); return r; }
static long sum_s5(S5 v) { long t = 0; for (int i = 0; i < 5; i++) t = t * 7 + v.b[i]; return t; }
typedef struct { short b[6]; } S6;
static S6 make_s6(int seed) { S6 r; for (int i = 0; i < 6; i++) r.b[i] = (short)(seed * 1000 + i * 3); return r; }
static long sum_s6(S6 v) { long t = 0; for (int i = 0; i < 6; i++) t = t * 7 + v.b[i]; return t; }
typedef struct { short b[7]; } S7;
static S7 make_s7(int seed) { S7 r; for (int i = 0; i < 7; i++) r.b[i] = (short)(seed * 1000 + i * 3); return r; }
static long sum_s7(S7 v) { long t = 0; for (int i = 0; i < 7; i++) t = t * 7 + v.b[i]; return t; }
typedef struct { short b[8]; } S8;
static S8 make_s8(int seed) { S8 r; for (int i = 0; i < 8; i++) r.b[i] = (short)(seed * 1000 + i * 3); return r; }
static long sum_s8(S8 v) { long t = 0; for (int i = 0; i < 8; i++) t = t * 7 + v.b[i]; return t; }
typedef struct { float b[1]; } F1;
static F1 make_f1(int seed) { F1 r; for (int i = 0; i < 1; i++) r.b[i] = seed + i * 0.5f; return r; }
static double sum_f1(F1 v) { double t = 0; for (int i = 0; i < 1; i++) t = t * 7 + v.b[i]; return t; }
typedef struct { int i; float b[1]; } IF1;
static IF1 make_if1(int seed) { IF1 r; r.i = seed; for (int i = 0; i < 1; i++) r.b[i] = seed + i * 0.5f; return r; }
static double sum_if1(double before, IF1 v, int after) { double t = v.i + before + after; for (int i = 0; i < 1; i++) t = t * 7 + v.b[i]; return t; }
typedef struct { float b[2]; } F2;
static F2 make_f2(int seed) { F2 r; for (int i = 0; i < 2; i++) r.b[i] = seed + i * 0.5f; return r; }
static double sum_f2(F2 v) { double t = 0; for (int i = 0; i < 2; i++) t = t * 7 + v.b[i]; return t; }
typedef struct { int i; float b[2]; } IF2;
static IF2 make_if2(int seed) { IF2 r; r.i = seed; for (int i = 0; i < 2; i++) r.b[i] = seed + i * 0.5f; return r; }
static double sum_if2(double before, IF2 v, int after) { double t = v.i + before + after; for (int i = 0; i < 2; i++) t = t * 7 + v.b[i]; return t; }
typedef struct { float b[3]; } F3;
static F3 make_f3(int seed) { F3 r; for (int i = 0; i < 3; i++) r.b[i] = seed + i * 0.5f; return r; }
static double sum_f3(F3 v) { double t = 0; for (int i = 0; i < 3; i++) t = t * 7 + v.b[i]; return t; }
typedef struct { int i; float b[3]; } IF3;
static IF3 make_if3(int seed) { IF3 r; r.i = seed; for (int i = 0; i < 3; i++) r.b[i] = seed + i * 0.5f; return r; }
static double sum_if3(double before, IF3 v, int after) { double t = v.i + before + after; for (int i = 0; i < 3; i++) t = t * 7 + v.b[i]; return t; }
typedef struct { float b[4]; } F4;
static F4 make_f4(int seed) { F4 r; for (int i = 0; i < 4; i++) r.b[i] = seed + i * 0.5f; return r; }
static double sum_f4(F4 v) { double t = 0; for (int i = 0; i < 4; i++) t = t * 7 + v.b[i]; return t; }
typedef struct { int i; float b[4]; } IF4;
static IF4 make_if4(int seed) { IF4 r; r.i = seed; for (int i = 0; i < 4; i++) r.b[i] = seed + i * 0.5f; return r; }
static double sum_if4(double before, IF4 v, int after) { double t = v.i + before + after; for (int i = 0; i < 4; i++) t = t * 7 + v.b[i]; return t; }
typedef struct { float b[5]; } F5;
static F5 make_f5(int seed) { F5 r; for (int i = 0; i < 5; i++) r.b[i] = seed + i * 0.5f; return r; }
static double sum_f5(F5 v) { double t = 0; for (int i = 0; i < 5; i++) t = t * 7 + v.b[i]; return t; }
typedef struct { int i; float b[5]; } IF5;
static IF5 make_if5(int seed) { IF5 r; r.i = seed; for (int i = 0; i < 5; i++) r.b[i] = seed + i * 0.5f; return r; }
static double sum_if5(double before, IF5 v, int after) { double t = v.i + before + after; for (int i = 0; i < 5; i++) t = t * 7 + v.b[i]; return t; }
int main(void)
{
    { C1 v = make_c1(1); printf("c1 %ld %ld %ld %d\n", sum_c1(v), sum_c1(make_c1(2)), late_c1(1, 2, 3, 4, make_c1(5), 6, v), make_c1(9).b[0]); }
    { C2 v = make_c2(2); printf("c2 %ld %ld %ld %d\n", sum_c2(v), sum_c2(make_c2(3)), late_c2(1, 2, 3, 4, make_c2(5), 6, v), make_c2(9).b[1]); }
    { C3 v = make_c3(3); printf("c3 %ld %ld %ld %d\n", sum_c3(v), sum_c3(make_c3(4)), late_c3(1, 2, 3, 4, make_c3(5), 6, v), make_c3(9).b[2]); }
    { C4 v = make_c4(4); printf("c4 %ld %ld %ld %d\n", sum_c4(v), sum_c4(make_c4(5)), late_c4(1, 2, 3, 4, make_c4(5), 6, v), make_c4(9).b[3]); }
    { C5 v = make_c5(5); printf("c5 %ld %ld %ld %d\n", sum_c5(v), sum_c5(make_c5(6)), late_c5(1, 2, 3, 4, make_c5(5), 6, v), make_c5(9).b[4]); }
    { C6 v = make_c6(6); printf("c6 %ld %ld %ld %d\n", sum_c6(v), sum_c6(make_c6(7)), late_c6(1, 2, 3, 4, make_c6(5), 6, v), make_c6(9).b[5]); }
    { C7 v = make_c7(7); printf("c7 %ld %ld %ld %d\n", sum_c7(v), sum_c7(make_c7(8)), late_c7(1, 2, 3, 4, make_c7(5), 6, v), make_c7(9).b[6]); }
    { C8 v = make_c8(8); printf("c8 %ld %ld %ld %d\n", sum_c8(v), sum_c8(make_c8(9)), late_c8(1, 2, 3, 4, make_c8(5), 6, v), make_c8(9).b[7]); }
    { C9 v = make_c9(9); printf("c9 %ld %ld %ld %d\n", sum_c9(v), sum_c9(make_c9(10)), late_c9(1, 2, 3, 4, make_c9(5), 6, v), make_c9(9).b[8]); }
    { C10 v = make_c10(10); printf("c10 %ld %ld %ld %d\n", sum_c10(v), sum_c10(make_c10(11)), late_c10(1, 2, 3, 4, make_c10(5), 6, v), make_c10(9).b[9]); }
    { C11 v = make_c11(11); printf("c11 %ld %ld %ld %d\n", sum_c11(v), sum_c11(make_c11(12)), late_c11(1, 2, 3, 4, make_c11(5), 6, v), make_c11(9).b[10]); }
    { C12 v = make_c12(12); printf("c12 %ld %ld %ld %d\n", sum_c12(v), sum_c12(make_c12(13)), late_c12(1, 2, 3, 4, make_c12(5), 6, v), make_c12(9).b[11]); }
    { C13 v = make_c13(13); printf("c13 %ld %ld %ld %d\n", sum_c13(v), sum_c13(make_c13(14)), late_c13(1, 2, 3, 4, make_c13(5), 6, v), make_c13(9).b[12]); }
    { C14 v = make_c14(14); printf("c14 %ld %ld %ld %d\n", sum_c14(v), sum_c14(make_c14(15)), late_c14(1, 2, 3, 4, make_c14(5), 6, v), make_c14(9).b[13]); }
    { C15 v = make_c15(15); printf("c15 %ld %ld %ld %d\n", sum_c15(v), sum_c15(make_c15(16)), late_c15(1, 2, 3, 4, make_c15(5), 6, v), make_c15(9).b[14]); }
    { C16 v = make_c16(16); printf("c16 %ld %ld %ld %d\n", sum_c16(v), sum_c16(make_c16(17)), late_c16(1, 2, 3, 4, make_c16(5), 6, v), make_c16(9).b[15]); }
    { C17 v = make_c17(17); printf("c17 %ld %ld %ld %d\n", sum_c17(v), sum_c17(make_c17(18)), late_c17(1, 2, 3, 4, make_c17(5), 6, v), make_c17(9).b[16]); }
    { C18 v = make_c18(18); printf("c18 %ld %ld %ld %d\n", sum_c18(v), sum_c18(make_c18(19)), late_c18(1, 2, 3, 4, make_c18(5), 6, v), make_c18(9).b[17]); }
    { C19 v = make_c19(19); printf("c19 %ld %ld %ld %d\n", sum_c19(v), sum_c19(make_c19(20)), late_c19(1, 2, 3, 4, make_c19(5), 6, v), make_c19(9).b[18]); }
    { C20 v = make_c20(20); printf("c20 %ld %ld %ld %d\n", sum_c20(v), sum_c20(make_c20(21)), late_c20(1, 2, 3, 4, make_c20(5), 6, v), make_c20(9).b[19]); }
    { C21 v = make_c21(21); printf("c21 %ld %ld %ld %d\n", sum_c21(v), sum_c21(make_c21(22)), late_c21(1, 2, 3, 4, make_c21(5), 6, v), make_c21(9).b[20]); }
    { C22 v = make_c22(22); printf("c22 %ld %ld %ld %d\n", sum_c22(v), sum_c22(make_c22(23)), late_c22(1, 2, 3, 4, make_c22(5), 6, v), make_c22(9).b[21]); }
    { C23 v = make_c23(23); printf("c23 %ld %ld %ld %d\n", sum_c23(v), sum_c23(make_c23(24)), late_c23(1, 2, 3, 4, make_c23(5), 6, v), make_c23(9).b[22]); }
    { C24 v = make_c24(24); printf("c24 %ld %ld %ld %d\n", sum_c24(v), sum_c24(make_c24(25)), late_c24(1, 2, 3, 4, make_c24(5), 6, v), make_c24(9).b[23]); }
    { S1 v = make_s1(1); printf("s1 %ld %ld\n", sum_s1(v), sum_s1(make_s1(2))); }
    { S2 v = make_s2(2); printf("s2 %ld %ld\n", sum_s2(v), sum_s2(make_s2(3))); }
    { S3 v = make_s3(3); printf("s3 %ld %ld\n", sum_s3(v), sum_s3(make_s3(4))); }
    { S4 v = make_s4(4); printf("s4 %ld %ld\n", sum_s4(v), sum_s4(make_s4(5))); }
    { S5 v = make_s5(5); printf("s5 %ld %ld\n", sum_s5(v), sum_s5(make_s5(6))); }
    { S6 v = make_s6(6); printf("s6 %ld %ld\n", sum_s6(v), sum_s6(make_s6(7))); }
    { S7 v = make_s7(7); printf("s7 %ld %ld\n", sum_s7(v), sum_s7(make_s7(8))); }
    { S8 v = make_s8(8); printf("s8 %ld %ld\n", sum_s8(v), sum_s8(make_s8(9))); }
    { F1 v = make_f1(1); printf("f1 %g %g\n", sum_f1(v), sum_f1(make_f1(2))); }
    { IF1 v = make_if1(1); printf("if1 %g %g\n", sum_if1(0.5, v, 2), sum_if1(1.5, make_if1(2), 3)); }
    { F2 v = make_f2(2); printf("f2 %g %g\n", sum_f2(v), sum_f2(make_f2(3))); }
    { IF2 v = make_if2(2); printf("if2 %g %g\n", sum_if2(0.5, v, 2), sum_if2(1.5, make_if2(3), 3)); }
    { F3 v = make_f3(3); printf("f3 %g %g\n", sum_f3(v), sum_f3(make_f3(4))); }
    { IF3 v = make_if3(3); printf("if3 %g %g\n", sum_if3(0.5, v, 2), sum_if3(1.5, make_if3(4), 3)); }
    { F4 v = make_f4(4); printf("f4 %g %g\n", sum_f4(v), sum_f4(make_f4(5))); }
    { IF4 v = make_if4(4); printf("if4 %g %g\n", sum_if4(0.5, v, 2), sum_if4(1.5, make_if4(5), 3)); }
    { F5 v = make_f5(5); printf("f5 %g %g\n", sum_f5(v), sum_f5(make_f5(6))); }
    { IF5 v = make_if5(5); printf("if5 %g %g\n", sum_if5(0.5, v, 2), sum_if5(1.5, make_if5(6), 3)); }
    return 0;
}
