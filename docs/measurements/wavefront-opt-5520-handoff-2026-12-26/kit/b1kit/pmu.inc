// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Measure only b1_build_unit, including finalization. Run normal validation afterwards.
#include <linux/perf_event.h>
#include <sys/syscall.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <sched.h>
static void checked(int ok, const char* text) {
    if (!ok) { perror(text); exit(2); }
}
static int leader = -1;
static long long bodies, units, rows;
static void report(void) {
    unsigned long long vals[7];
    checked(read(leader,vals,sizeof(vals)) == sizeof(vals) && vals[0] == 4, "read counters");
    printf("B1PMU %lld %lld %lld",units,bodies,rows);
    for (unsigned i=1;i<7;i++) printf(" %llu",vals[i]);
    puts("");
    checked(vals[2] != 0 && vals[2]*1000 >= vals[1]*995,"scheduled time below 99.5%");
}
static void open_counters(void) {
    cpu_set_t set;
    checked(sched_getaffinity(0,sizeof(set),&set)==0 && CPU_COUNT(&set)==1 && CPU_ISSET(2,&set),"pin to cpu2");
    const unsigned ev[] = { PERF_COUNT_HW_CPU_CYCLES, PERF_COUNT_HW_INSTRUCTIONS,
                            PERF_COUNT_HW_BRANCH_INSTRUCTIONS, PERF_COUNT_HW_BRANCH_MISSES };
    for (int i=0;i<4;i++) {
        struct perf_event_attr a = { .type=PERF_TYPE_HARDWARE, .size=sizeof(a), .config=ev[i],
            .read_format=PERF_FORMAT_GROUP|PERF_FORMAT_TOTAL_TIME_ENABLED|PERF_FORMAT_TOTAL_TIME_RUNNING,
            .disabled=(i==0), .exclude_kernel=1, .exclude_hv=1 };
        int fd=(int)syscall(SYS_perf_event_open,&a,0,-1,leader,PERF_FLAG_FD_CLOEXEC);
        checked(fd>=0,"perf_event_open");
        if (i==0) leader=fd;
    }
    checked(atexit(report)==0,"report");
}
static __attribute__((noinline)) bool measured_build(WfEngine* eng, WfOptModule* mod, WfOptSsaBuilder* ssa, WfB1Stats* stats) {
    if (leader<0) open_counters();
    checked(ioctl(leader,PERF_EVENT_IOC_ENABLE,PERF_IOC_FLAG_GROUP)==0,"enable");
    const bool ok=b1_build_unit(eng,mod,ssa,stats);
    checked(ioctl(leader,PERF_EVENT_IOC_DISABLE,PERF_IOC_FLAG_GROUP)==0,"disable");
    units++;
    rows+=stats->total_ir_insts;
    bodies+=stats->covered_body_toks;
    return ok;
}
#define b1_build_unit measured_build
