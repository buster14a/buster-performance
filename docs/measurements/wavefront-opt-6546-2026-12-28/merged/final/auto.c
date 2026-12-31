// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Follow a file-scope __auto_type binding into another declaration.
typedef int I __attribute__((may_alias));
typedef I More;
typedef int *P __attribute__((may_alias));
struct Record { I field; volatile More value; int plain; };
extern I ga;
extern int gi;
extern P gp;
extern volatile I gv;
extern _Atomic I at;
extern More a[4];
extern struct Record rec;
extern I *fetch(void);
__auto_type ga_p = &ga;
__auto_type gi_p = &gi;
__auto_type gp_p = &gp;
__auto_type gv_p = &gv;
__auto_type at_p = &at;
__auto_type a0_p = &a[0];
__auto_type a1_p = a + 1;
__auto_type a2_p = 2 + a;
__auto_type f_p = &rec.field;
__auto_type v_p = &rec.value;
__auto_type i_p = &rec.plain;
__auto_type cast_p = (I *)0;
__auto_type cast_i = (int *)&ga;
__auto_type call_p = &fetch;
typedef __typeof__(ga_p) G;
typedef __typeof__(*gv_p) V;
int f01(__typeof__(ga_p) p) { return *p; }
int f02(__typeof__(gi_p) p) { return *p; }
int f03(__typeof__(gp_p) p) { return **p; }
int f04(__typeof__(gv_p) p) { return *p; }
int f05(__typeof__(at_p) p) { return *p; }
int f06(__typeof__(a0_p) p) { return *p; }
int f07(__typeof__(a1_p) p) { return *p; }
int f08(__typeof__(a2_p) p) { return *p; }
int f09(__typeof__(f_p) p) { return *p; }
int f10(__typeof__(v_p) p) { return *p; }
int f11(__typeof__(i_p) p) { return *p; }
int f12(__typeof__(cast_p) p) { return *p; }
int f13(__typeof__(cast_i) p) { return *p; }
int f14(__typeof__(call_p()) p) { return *p; }
int f15(G p) { return *p; }
int f16(V *p) { return *p; }
