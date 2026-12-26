// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Use the promotion test from the candidate in both checkers.
#define main wf_equiv_main
#include "wf_equiv.c"
#undef main

int main(void)
{
    static Eq q;
    eq_open(&q);
    const bool ok = eq_test_promotions(&q);
    printf("promotion questions %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
