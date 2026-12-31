/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
/* C90 function prototype and declaration visibility controls for #6919. */

#if BUSTER_CASE == 1
long f(long x);
long f(long y) { return y + 4294967296L; }
int main(void) {
    long v = f(3L);
    return v == 4294967299L ? 0 : 1;
}
#elif BUSTER_CASE == 2
int f(signed int);
int f(int x);
int f(signed int y) { return y + 2; }
int main(void) { return f(5) == 7 ? 0 : 1; }
#elif BUSTER_CASE == 3
long sum(long a[4]);
long sum(long a[]) { return a[0] + a[1] + a[2] + a[3]; }
int main(void) {
    long a[4] = { 1, 2, 3, 4 };
    return sum(a) == 10 ? 0 : 1;
}
#elif BUSTER_CASE == 4
int twice(int x) { return x * 2; }
int apply(int f(int), int x);
int apply(int (*f)(int), int x) { return f(x); }
int main(void) { return apply(twice, 7) == 14 ? 0 : 1; }
#elif BUSTER_CASE == 5
int bump(int *const p);
int bump(int *p) { *p = *p + 1; return *p; }
int main(void) {
    int x = 4;
    return bump(&x) == 5 && x == 5 ? 0 : 1;
}
#elif BUSTER_CASE == 6
int f(double);
int use(int x) {
    int r = f(x);
    { int f(const double y); r = r + f(x + 1); }
    return r + f(x + 2);
}
int f(double y) { return (int)(y * 2.0); }
int main(void) { return use(3) == 24 ? 0 : 1; }
#elif BUSTER_CASE == 7
int a(void) { int f(double); return f(3); }
int b(void) { int f(double x); return f(4.5); }
int f(double x) { return (int)(x * 2.0); }
int main(void) { return a() == 6 && b() == 9 ? 0 : 1; }
#elif BUSTER_CASE == 8
typedef int fn(double);
int f(double x) { return (int)(x * 2.0); }
int main(void) {
    int f = 3;
    int r;
    { fn f; r = f(3); }
    return r == 6 && f == 3 ? 0 : 1;
}
#elif BUSTER_CASE == 9
int x = 11;
int main(void) {
    int x = 4;
    int r;
    {
        extern int x;
        r = x;
    }
    return r == 11 && x == 4 ? 0 : 1;
}
#elif BUSTER_CASE == 10
int f(int x) { return x + 7; }
int main(void) {
    int f = 3;
    int r;
    {
        extern int f(int);
        r = f(2);
    }
    return r == 9 && f == 3 ? 0 : 1;
}
#elif BUSTER_CASE == 11
long bump(long x) { return x + 1; }
int main(void) {
    long r; long (*p)(long) = bump;
    {
        long (*bump)(long) = p;
        r = bump(4);
    }
    return r == 5 && bump(6) == 7 ? 0 : 1;
}
#elif BUSTER_CASE == 12
typedef long word;
typedef word fn(word);
typedef fn *fn_ptr;
fn add3;
fn_ptr call = add3;
word add3(word x) { return x + 3; }
int main(void) { return call(4) == 7 && add3(5) == 8 ? 0 : 1; }
#elif BUSTER_CASE == 13
typedef unsigned char byte;
typedef int fn(byte);
int f(byte b) { return b; }
int main(void) {
    { typedef double byte; fn f; double v = 44.0; if (f(v) != 44) return 1; }
    return f(44) == 44 ? 0 : 1;
}
#elif BUSTER_CASE == 14
int h(int T, int f);
typedef char T;
int f(int x) { return x + 1; }
int h(int a, int b) { return a + b + (int)sizeof(T); }
int main(void) { int y = f(4); return h(300, y) == 306 ? 0 : 1; }
#elif BUSTER_CASE == 15
int inc(int x) { return x + 1; }
int (*pick(void))(int);
int (*pick(void))(int) { return inc; }
int main(void) { int (*p)(int) = pick(); return p(4) == 5 ? 0 : 1; }
#elif BUSTER_CASE == 16
typedef long word;
long f(long);
int g(void) {
    typedef long alias;
    word f(alias x);
    return (int)f(4);
}
long f(long x) { return x * 3; }
int main(void) { return g() == 12 && f(5) == 15 ? 0 : 1; }
#else
#error "define BUSTER_CASE to a value from 1 to 16"
#endif
