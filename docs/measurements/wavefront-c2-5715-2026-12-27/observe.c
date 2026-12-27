// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// C2, #5715. Link exactly one values object. No checking code or expected output from wf_gates.
// 0 = expected behavior, 1 = an observed difference, 2 = invalid observation.
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#if defined(BUSTER_C2_cond)
unsigned long r1(int c);
int main(void)
{
    const unsigned long x = r1(1);
    printf("r1(1)=%lu\n", x);
    return x != ULONG_MAX;
}
#elif defined(BUSTER_C2_case_range)
int cr_int(int v);
int main(void)
{
    const int a = cr_int(3);
    const int b = cr_int(4);
    printf("cr_int(3,4)=%d,%d\n", a, b);
    return a != 10 || b != 10;
}
#elif defined(BUSTER_C2_value_type)
#include "value_type.h"
void vt_keep(void* object)
{
    (void)object;
}
int main(void)
{
    int status = 2;
    int count = 0;
    for (int i = 0; i < vt_case_count; i += 1)
    {
        if (strcmp(vt_cases[i].name, "int_name switch") == 0)
        {
            count += 1;
            const long a = vt_cases[i].run(0);
            const long b = vt_cases[i].run(129);
            const long c = vt_cases[i].run(-127);
            printf("int_name_switch(0,129,-127)=%ld,%ld,%ld\n", a, b, c);
            status = a != 1 || b != 3 || c != 4;
        }
    }
    return count == 1 ? status : 2;
}
#elif defined(BUSTER_C2_label_table)
int lt_early(int i);
int lt_changed(int i, int change);
int main(void)
{
    const int a = lt_changed(1, 0);
    const int b = lt_early(3);
    printf("lt_changed(1,0)=%d lt_early(3)=%d\n", a, b);
    return a != 2 || b != 95;
}
#elif defined(BUSTER_C2_array_param)
uint32_t ap_unnamed_caller(int32_t a, const uint8_t* t, size_t i, uint32_t b);
volatile unsigned c2_entry = 16u;
// Sample before a C prologue could realign. No stack access is needed by these integer callees.
__asm__(".text\n"
        ".globl ap_unnamed_callee,ap_star_callee,ap_const_star_callee\n"
        "ap_unnamed_callee:\n"
        "mov %rsp,%rax\n"
        "and $15,%eax\n"
        "mov %eax,c2_entry(%rip)\n"
        "ap_star_callee:\n"
        "ap_const_star_callee:\n"
        "mov $7,%eax\n"
        "ret\n");
int main(void)
{
    const uint8_t t[16] = { 0 };
    const uint32_t value = ap_unnamed_caller(1, t, 3u, 2u);
    printf("entry_mod16=%u value=%u\n", c2_entry, value);
    return c2_entry > 15u || value != 16u ? 2 : c2_entry != 8u;
}
#elif defined(BUSTER_C2_stmt_expr_goto)
int sg_operand(int n);
int sg_data[4];
long double sg_long_double;
volatile uintptr_t c2_sp[4];
volatile unsigned c2_turns;
int sg_id(int x)
{
    return x;
}
// Supply the unused dependencies too. Count and bound observations at all four actual entries.
__asm__(".text\n"
        ".globl sg_turn,sg_add,sg_eight,sg_note\n"
        "sg_turn:\n"
        "mov c2_turns(%rip),%eax\n"
        "cmp $4,%eax\n"
        "jae 1f\n"
        "lea c2_sp(%rip),%rdx\n"
        "mov %rsp,(%rdx,%rax,8)\n"
        "1: incl c2_turns(%rip)\n"
        "mov %edi,%eax\n"
        "ret\n"
        "sg_add:\nsg_eight:\nsg_note:\nud2\n");
int main(void)
{
    const int value = sg_operand(4);
    const long b = (long)c2_sp[0] - (long)c2_sp[1];
    const long c = (long)c2_sp[0] - (long)c2_sp[2];
    const long d = (long)c2_sp[0] - (long)c2_sp[3];
    printf("calls=%u drift=0,%ld,%ld,%ld sum=%d\n", c2_turns, b, c, d, value);
    return c2_turns != 4u || value != 11 ? 2 : (b != 0 || c != 0 || d != 0);
}
#elif defined(BUSTER_C2_request_align)
void ra_locals(void (*emit)(const char*, unsigned long));
static unsigned seen;
static unsigned long args, mod, big;
static void observe(const char* name, unsigned long value)
{
    if (strcmp(name, "stack args") == 0)
    {
        args = value;
        seen |= 1u;
    }
    if (strcmp(name, "mod buf") == 0)
    {
        mod = value;
        seen |= 2u;
    }
    if (strcmp(name, "big return") == 0)
    {
        big = value;
        seen |= 4u;
    }
}
int main(void)
{
    ra_locals(observe);
    printf("stack_args=%lu buf_mod128=%lu big_return=%lu\n", args, mod, big);
    return seen != 7u || mod != 0u || big != 409u ? 2 : args != 89u;
}
#elif defined(BUSTER_C2_stmt_expr_live)
int sl_realigned(int x);
__attribute__((noinline)) int sl_id(int x)
{
    volatile int pad[64];
    for (int i = 0; i < 64; i += 1)
    {
        pad[i] = 19;
    }
    (void)pad[0];
    return x;
}
int sl_add(int x, int y)
{
    return x + y;
}
int main(void)
{
    const int x = sl_realigned(6);
    printf("sl_realigned(6)=%d\n", x);
    return x != 6;
}
#elif defined(BUSTER_C2_init_addr)
int ia_check(int which);
int main(void)
{
    const int a = ia_check(0);
    const int b = ia_check(1);
    printf("ia_check(0,1)=%d,%d\n", a, b);
    return a != 1 || b != 1;
}
#elif defined(BUSTER_C2_case_conditional)
int cc_second(int i);
int cc_places(int i);
int main(void)
{
    const int a = cc_second(2);
    const int b = cc_places(0);
    printf("cc_second(2)=%d cc_places(0)=%d\n", a, b);
    return a != 9 || b != 211;
}
#elif defined(BUSTER_C2_addr_const)
extern int ac_arr[10];
int main(void)
{
    printf("declared_bytes=%zu last=%d\n", sizeof(ac_arr), ac_arr[9]);
    return sizeof(ac_arr) != 40u || ac_arr[9] != 0;
}
#elif defined(BUSTER_C2_function_truth)
int ft_absent_not(void);
int ft_absent_called(int x);
int ft_weak_called(int x);
int ft_own_weak_called(int x);
int ft_there(int x)
{
    return x + 1;
}
int ft_weak(int x)
{
    return x + 2;
}
int ft_takes(_Bool b)
{
    return b ? 10 : 20;
}
#if defined(BUSTER_C2_STRONG)
int ft_own_weak(int x)
{
    return x + 100;
}
#endif
int main(void)
{
    const int a = ft_absent_not();
    const int b = ft_absent_called(1);
    const int c = ft_weak_called(1);
    const int d = ft_own_weak_called(3);
    printf("absent=%d,%d weak=%d own=%d\n", a, b, c, d);
#if defined(BUSTER_C2_STRONG)
    const int expected = 103;
#else
    const int expected = 7;
#endif
    return a != 1 || b != -1 || c != 3 ? 2 : d != expected;
}
#else
#error "Choose one BUSTER_C2_<unit>"
#endif
