// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Spell all types directly in the caller. Check static pointer initializers as well as loads.
#include <stdio.h>
typedef int I __attribute__((may_alias));
typedef I More;
typedef int *P __attribute__((may_alias));
struct Record { I field; volatile More value; int plain; };
I ga;
int gi;
P gp = &gi;
volatile I gv;
_Atomic I at;
More a[4];
struct Record rec;

I* fetch(void)
{
    return &ga;
}

extern I *ga_p, *a0_p, *a1_p, *a2_p, *f_p, *cast_p;
extern int *gi_p, *i_p, *cast_i;
extern P *gp_p;
extern volatile I *gv_p, *v_p;
extern _Atomic I *at_p;
extern I *(*call_p)(void);
int f01(I*);
int f02(int*);
int f03(P*);
int f04(volatile I*);
int f05(_Atomic I*);
int f06(More*);
int f07(More*);
int f08(More*);
int f09(I*);
int f10(volatile More*);
int f11(int*);
int f12(I*);
int f13(int*);
int f14(I*);
int f15(I*);
int f16(volatile I*);

int main(void)
{
    int ok = ga_p == &ga && gi_p == &gi && gp_p == &gp && gv_p == &gv && at_p == &at &&
             a0_p == a && a1_p == a + 1 && a2_p == a + 2 && f_p == &rec.field && v_p == &rec.value &&
             i_p == &rec.plain && cast_p == NULL && cast_i == &ga && call_p == fetch;
    for (int i = -2048; i < 2048 && ok; ++i)
    {
        ga = i;
        gi = 1 - i;
        gv = i + 2;
        at = 3 - i;
        a[0] = i + 4;
        a[1] = i - 5;
        a[2] = i + 6;
        rec.field = i - 7;
        rec.value = 8 - i;
        rec.plain = i + 9;
        ok = f01(ga_p) == i && f02(gi_p) == 1 - i && f03(gp_p) == 1 - i &&
             f04(gv_p) == i + 2 && f05(at_p) == 3 - i && f06(a0_p) == i + 4 &&
             f07(a1_p) == i - 5 && f08(a2_p) == i + 6 && f09(f_p) == i - 7 &&
             f10(v_p) == 8 - i && f11(i_p) == i + 9 && f12(a0_p) == i + 4 &&
             f13(cast_i) == i && f14(call_p()) == i && f15(f_p) == i - 7 && f16(v_p) == 8 - i;
    }
    puts(ok ? "PASS 14 initializers and 16 functions x 4096 cases" : "FAIL auto");
    return ok ? 0 : 1;
}
