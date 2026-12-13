# Temporary measurement harness for buster#4812 (second part), applied identically to both A/B arms; never committed.
# With BUSTER_LINK_CHECK_COLD set, the caller's own link_check call (the one a compile makes, once, cold) is measured
# with perf_event_open counters (user cycles, instructions, branches, branch misses) and CLOCK_MONOTONIC, and printed.
import sys
p = sys.argv[1] + '/src/buster/compiler/link.c'
s = open(p).read()
old = '''    return link_check_with_ranges(link, NULL, 0);
}'''
assert s.count(old) == 1
new = '''    LinkError cold_result;
    if (getenv("BUSTER_LINK_CHECK_COLD") != 0)
    {
        static const uint64_t configs[4] = { PERF_COUNT_HW_CPU_CYCLES, PERF_COUNT_HW_INSTRUCTIONS, PERF_COUNT_HW_BRANCH_INSTRUCTIONS, PERF_COUNT_HW_BRANCH_MISSES };
        int fds[4];
        for (uint32_t i = 0; i < 4; i += 1)
        {
            struct perf_event_attr attr;
            memset(&attr, 0, sizeof(attr));
            attr.type = PERF_TYPE_HARDWARE;
            attr.size = sizeof(attr);
            attr.config = configs[i];
            attr.exclude_kernel = 1;
            attr.exclude_hv = 1;
            fds[i] = (int)syscall(SYS_perf_event_open, &attr, 0, -1, -1, 0);
        }
        uint64_t before[4];
        uint64_t after[4];
        for (uint32_t i = 0; i < 4; i += 1)
        {
            before[i] = 0;
            after[i] = 0;
            if (fds[i] >= 0 && read(fds[i], &before[i], sizeof(before[i])) != sizeof(before[i]))
            {
                before[i] = 0;
            }
        }
        struct timespec t0;
        struct timespec t1;
        clock_gettime(CLOCK_MONOTONIC, &t0);
        cold_result = link_check_with_ranges(link, NULL, 0);
        clock_gettime(CLOCK_MONOTONIC, &t1);
        for (uint32_t i = 0; i < 4; i += 1)
        {
            if (fds[i] >= 0 && read(fds[i], &after[i], sizeof(after[i])) != sizeof(after[i]))
            {
                after[i] = 0;
            }
        }
        fprintf(stderr, "link_check-cold: error %u atoms %u symbols %u fixups %u ns %llu cycles %llu instructions %llu branches %llu misses %llu\\n", (unsigned)cold_result,
                link->atoms.count, link->symbols.count, link->fixups.count,
                (unsigned long long)((uint64_t)(t1.tv_sec - t0.tv_sec) * 1000000000ull + (uint64_t)(t1.tv_nsec - t0.tv_nsec)),
                (unsigned long long)(after[0] - before[0]), (unsigned long long)(after[1] - before[1]), (unsigned long long)(after[2] - before[2]),
                (unsigned long long)(after[3] - before[3]));
    }
    else
    {
        cold_result = link_check_with_ranges(link, NULL, 0);
    }
    return cold_result;
}'''
s = s.replace(old, new)
s = s.replace('#include <stdlib.h>\nstatic int link_check_harness_compare', '#include <stdlib.h>\n#include <linux/perf_event.h>\n#include <sys/syscall.h>\nstatic int link_check_harness_compare', 1)
assert '#include <linux/perf_event.h>' in s
open(p, 'w').write(s)
