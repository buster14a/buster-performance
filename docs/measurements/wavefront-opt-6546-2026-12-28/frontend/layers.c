// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
typedef int I __attribute__((may_alias));
typedef I *P __attribute__((may_alias));
typedef P *Q __attribute__((may_alias));
typedef I *R;
typedef int *S __attribute__((may_alias));
typedef S *T __attribute__((may_alias));
typedef R V __attribute__((may_alias));
struct A {P p;Q q;R r;S s;T t;V v;};
extern P p;
extern R r;
int f01(P *a) { return **a; }
int f02(Q *a) { return ***a; }
int f03(R *a) { return **a; }
int f04(S *a) { return **a; }
int f05(T *a) { return ***a; }
int f06(V *a) { return **a; }
int f07(struct A *a) { return *a->p; }
int f08(struct A *a) { return **a->q; }
int f09(struct A *a) { return *a->r; }
int f10(struct A *a) { return *a->s; }
int f11(struct A *a) { return **a->t; }
int f12(struct A *a) { return *a->v; }
int f13(__typeof__(p) *a) { return **a; }
int f14(__typeof__(r) *a) { return **a; }
int f15(void) { return *p; }
int f16(void) { return *r; }
