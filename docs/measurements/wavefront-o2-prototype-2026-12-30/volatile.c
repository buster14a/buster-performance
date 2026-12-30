typedef int V4 __attribute__((vector_size(16)));
struct P { int x, y; }; struct VP { volatile int x; int y; }; struct N { struct P p; volatile struct P q; int z; }; struct A { volatile char s[8]; int k[3]; };
struct B { unsigned a : 3; volatile unsigned b : 5; int c; }; struct AN { int a; volatile struct { int b, c; }; int d; }; struct U { union { volatile int i; float f; }; int k; };
struct VV { volatile V4 v; int k; };
void use(const volatile void*);
void v01(int a, int b) { struct VP s = { a, b }; use(&s); }
void v02(int a, int b) { volatile struct P s = { a, b }; use(&s); }
void v03(int a, int b) { struct N s = { { a, b }, { b, a }, 3 }; use(&s); }
void v04(int a, int b) { struct N s = { a, b, b, a, a }; use(&s); }
void v05(int a, int b) { struct N s = { .q = { a, b }, .q.y = 4 }; use(&s); }
void v06(int a, int b) { volatile int s[4] = { a, b }; use(s); }
void v07(int a, int b) { volatile int s[4] = { [0 ... 2] = a, b }; use(s); }
void v08(int a, int b) { struct VP s[3] = { [0 ... 2] = { a, b } }; use(s); }
void v09(int a, int b) { struct A s = { "abc", { a, b } }; use(&s); }
void v10(int a, int b) { struct A s = { .k = { a }, .s = { a, 'b' } }; use(&s); }
void v11(int a, int b) { struct B s = { a, b, 3 }; use(&s); }
void v12(int a, int b) { struct AN s = { a, { b, a }, b }; use(&s); }
void v13(int a, int b) { struct AN s = { .b = a, .d = b }; use(&s); }
void v14(int a, int b) { struct U s = { a, b }; use(&s); }
void v15(int a, int b) { struct U s = { .f = 1.5f, .k = b }; use(&s); }
void v16(int a, int b) { struct VV s = { { a, b }, 3 }; use(&s); }
void v17(int a, int b) { struct VV s = { a, b, 1, 2, 3 }; use(&s); }
void v18(int a, int b) { volatile char s[6] = "ab"; use(s); }
void v19(int a, int b) { use(&(volatile struct P){ a, b }); }
void v20(int a, int b) { volatile int s = { a }; use(&s); }
void v21(int a, int b) { struct P t = { a, b }; struct N s = { t, t, 3 }; use(&s); }
void v22(int a, int b) { volatile struct { struct P p[2]; } s = { { { a, b }, { b, 1 } } }; use(&s); }
void v23(int a, int b) { struct VP s = { 1, 2 }; use(&s); }
void v24(int a, int b) { struct { volatile int x[6]; } s = { { 1, 2, 3, 4, 5, 6 } }; use(&s); }
