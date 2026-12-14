#!/usr/bin/env python3
# THROWAWAY measurement patch (#2831): counts the user instructions of each Tier 1 LICM call and, with LICM2831 set,
# prints one line per call that moved something: the function's instructions and blocks, the moved count and the
# call's instructions; at exit, the totals over every call and over the moving ones.
import sys
p = sys.argv[1] + '/src/buster/compiler/c_check_tier1.c'
s = open(p).read()
anchor = "// Tier 1's passes from SSA promotion to the optimizer's verified result"
helper = r'''#include <linux/perf_event.h>
#include <sys/syscall.h>
static _Thread_local int licm2831_fd = -2;
static uint64_t licm2831_calls, licm2831_total, licm2831_moving_calls, licm2831_moving_total;
static uint64_t licm2831_read(void)
{
    if (licm2831_fd == -2)
    {
        struct perf_event_attr attr = { 0 };
        attr.size = sizeof(attr);
        attr.type = PERF_TYPE_HARDWARE;
        attr.config = PERF_COUNT_HW_INSTRUCTIONS;
        attr.exclude_kernel = 1;
        attr.exclude_hv = 1;
        licm2831_fd = (int)syscall(SYS_perf_event_open, &attr, 0, -1, -1, 0);
    }
    uint64_t value = 0;
    if (licm2831_fd >= 0 && read(licm2831_fd, &value, sizeof(value)) != (ssize_t)sizeof(value))
    {
        value = 0;
    }
    return value;
}
__attribute__((destructor)) static void licm2831_report(void)
{
    if (getenv("LICM2831") != NULL)
    {
        fprintf(stderr, "licm2831-total\tcalls=%llu\tinstructions=%llu\tmoving_calls=%llu\tmoving_instructions=%llu\n", (unsigned long long)licm2831_calls,
                (unsigned long long)licm2831_total, (unsigned long long)licm2831_moving_calls, (unsigned long long)licm2831_moving_total);
    }
}

'''
assert s.count(anchor) == 1
s = s.replace(anchor, helper + anchor)
call = 'const IrCheck check = ir_optimize_licm(&wide.function, &lane->steps[9], scratch, options, &moved);'
assert s.count(call) == 1
s = s.replace(call, '''const uint64_t licm2831_before = licm2831_read();
            ''' + call + '''
            const uint64_t licm2831_spent = licm2831_read() - licm2831_before;
            const uint32_t licm2831_moved = check.error == IR_OK ? moved.moved : 0;
            __atomic_fetch_add(&licm2831_calls, 1, __ATOMIC_RELAXED);
            __atomic_fetch_add(&licm2831_total, licm2831_spent, __ATOMIC_RELAXED);
            __atomic_fetch_add(&licm2831_moving_calls, licm2831_moved != 0, __ATOMIC_RELAXED);
            __atomic_fetch_add(&licm2831_moving_total, licm2831_moved != 0 ? licm2831_spent : 0, __ATOMIC_RELAXED);
            if (licm2831_moved != 0 && getenv("LICM2831") != NULL)
            {
                fprintf(stderr, "licm2831\\t%u\\t%u\\t%u\\t%llu\\n", wide.function.instruction_count, wide.function.block_count, licm2831_moved, (unsigned long long)licm2831_spent);
            }''')
open(p, 'w').write(s)
print('patched', p)
q = sys.argv[1] + '/src/buster/compiler/ir_optimize_licm.c'
t = open(q).read()
rule = 'held = held && !(options.vectors && called);'
assert t.count(rule) == 1
t = t.replace(rule, 'held = held && !(options.vectors && called && getenv("LICM2831_CALLS") == NULL);')
open(q, 'w').write(t)
print('patched', q)
