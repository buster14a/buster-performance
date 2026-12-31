// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// A pointer to a may_alias typedef and a may_alias pointer are different.
// Keep one definition per line so the harness can extract matching declarations.
typedef int I __attribute__((may_alias));
typedef I I2;
typedef __typeof__((I){0}) It;
typedef __typeof__(*(I*)0) Id;
typedef int *P __attribute__((may_alias));
typedef int A[3] __attribute__((may_alias));
struct S { I member; I2 *p; It k; Id h; P q; };
int f01(I *p) { return *p; }
int f02(I2 *p) { return *p; }
int f03(It *p) { return *p; }
int f04(Id *p) { return *p; }
int f05(P *p) { return **p; }
int f06(A *p) { return (*p)[1]; }
int f07(I p[static 3]) { return p[1]; }
int f08(A p) { return p[1]; }
int f09(struct S *p) { return p->member; }
int f10(struct S *p) { return *p->p; }
int f11(struct S *p) { return p->k; }
int f12(struct S *p) { return p->h; }
int f13(struct S *p) { return *p->q; }
int f14(int *p) { return *p; }
extern I glob;
extern I *gptr;
int f15(void) { return glob; }
int f16(void) { return *gptr; }
int f17(__typeof__(glob) *p) { return *p; }
int f18(__typeof__(gptr) p) { return *p; }
I *get(void);
int f19(void) { return *get(); }
typedef I *(*CB)(void);
int f20(CB get) { return *get(); }
int f21(int *q) { return *(I*)q; }
int f22(I *q) { return *q; }
int f23(volatile I *q) { return *q; }
int f24(const volatile I *q) { return *q; }
int f25(_Atomic I *q) { return *q; }
int f26(I (*out)(int *)) { int a=0; return out(&a); }
extern struct S box;
int f27(__typeof__(box.member) *p) { return *p; }
int f28(__typeof__(box.p) p) { return *p; }
int f29(__typeof__(*gptr) *p) { return *p; }
int f30(__typeof__(&glob) p) { return *p; }
int f31(__typeof__(gptr[0]) *p) { return *p; }
int f32(__typeof__(0[gptr]) *p) { return *p; }
int f33(__typeof__(gptr+1) p) { return *p; }
int f34(__typeof__(1+gptr) p) { return *p; }
int f35(__typeof__(get()) p) { return *p; }
int f36(__typeof__(*get()) *p) { return *p; }
extern int *plain;
int f37(__typeof__(1 ? gptr : plain) p) { return *p; }
int f38(__typeof__(1 ? plain : gptr) p) { return *p; }
int f39(__typeof__(&box.member) p) { return *p; }
int f40(__typeof__(&*gptr) p) { return *p; }
int f41(__typeof__((*gptr)) *p) { return *p; }
int f42(__typeof__(I) *p) { return *p; }
int f43(__typeof__((I*)0) p) { return *p; }
int f44(__typeof__((I*)0+1) p) { return *p; }
int f45(__typeof__(1 ? (I*)0 : plain) p) { return *p; }
int f46(__typeof__(1 ? plain : (I*)0) p) { return *p; }
int f47(__typeof__((int*)gptr) p) { return *p; }
int f48(_Atomic(I) *p) { return *p; }
int f49(_Atomic(P) *p) { return **p; }
int f50(__typeof__(**&gptr) *p) { return *p; }
typedef __typeof__(*gptr) EI;
int f51(EI *p) { return *p; }
int f52(__typeof__(+glob) *p) { return *p; }
int f53(__typeof__(glob + 1) *p) { return *p; }
int f54(__typeof__(glob, glob) *p) { return *p; }
int f55(__typeof__(plain) p) { return *p; }
int f56(__typeof__(&*plain) p) { return *p; }
extern _Atomic I atomic_source;
int f57(__typeof__(atomic_source) *p) { return *p; }
int f58(__typeof__(*(I*)0) *p) { return *p; }
int f59(__typeof__(gptr) p) { return *p; }
int f60(__typeof__(0 ? (void*)0 : gptr) p) { return *p; }
extern I *twin;
extern I2 *twin2;
extern int c;
int f61(__typeof__(c ? gptr : twin) p) { return *p; }
int f62(__typeof__(c ? twin2 : twin) p) { return *p; }
int f63(__typeof__(c ? gptr : 0) p) { return *p; }
int f64(__typeof__(c ? 0 : twin) p) { return *p; }
int f65(__typeof__(c ? twin : plain) p) { return *p; }
int f66(__typeof__(c ? plain : twin) p) { return *p; }
int f67(__typeof__(c ? twin : (I*)plain) p) { return *p; }
int f68(__typeof__(c ? (I*)plain : twin) p) { return *p; }
int f69(__typeof__(c ? glob : glob) *p) { return *p; }
int f70(__typeof__(c ? gptr : gptr) p) { return *p; }
extern I *volatile ptr;
int f71(__typeof__(ptr) p) { return *p; }
int f72(__typeof__(+c) *p) { return *p; }
int f73(__typeof__(c ? ptr : 0) p) { return *p; }
int f74(__typeof__(c ? 0 : ptr) p) { return *p; }
extern _Atomic(P) ap;
int f75(__typeof__(ap) *p) { return **p; }
extern I array[5];
int f76(__typeof__(array[3]) *p) { return *p; }
int f77(__typeof__(&array[3]) p) { return *p; }
int f78(__typeof__(array) p) { return p[3]; }
int f79(__typeof__(array) *p) { return (*p)[3]; }
extern A aa;
int f80(__typeof__(aa[1]) *p) { return *p; }
int f81(__typeof__(aa) *p) { return (*p)[1]; }
int f82(__typeof__(&aa[1]) p) { return *p; }
int f83(__typeof__(&aa) p) { return (*p)[1]; }
typedef P PA[4];
int f84(PA *p) { return *(*p)[0]; }
typedef I IA[4];
int f85(IA *p) { return (*p)[0]; }
int f86(IA p) { return p[0]; }
int f87(PA p) { return *p[0]; }
