# Temporary measurement harness for buster#4812, applied identically to both A/B arms; never committed.
# With BUSTER_LINK_CHECK_REPEAT=N, every link_check call runs link_check_with_ranges N times in each of 15 rounds and
# prints each round's ns per call (sorted) plus the link's counts, then once more for the caller's result.
import sys
p = sys.argv[1] + '/src/buster/compiler/link.c'
s = open(p).read()
old = '''static LinkError link_check(Link* link)
{
    return link_check_with_ranges(link, NULL, 0);
}'''
new = '''#include <stdlib.h>
static int link_check_harness_compare(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return x < y ? -1 : x > y ? 1 : 0;
}

static LinkError link_check(Link* link)
{
    const char* repeat_text = getenv("BUSTER_LINK_CHECK_REPEAT");
    if (repeat_text != 0)
    {
        const uint64_t repeat = strtoull(repeat_text, 0, 10);
        uint64_t rounds[15];
        LinkError seen = LINK_ERROR_NONE;
        for (uint32_t round = 0; round < 15; round += 1)
        {
            struct timespec t0;
            struct timespec t1;
            clock_gettime(CLOCK_MONOTONIC, &t0);
            for (uint64_t i = 0; i < repeat; i += 1)
            {
                seen = link_check_with_ranges(link, NULL, 0);
                __asm__ volatile("" ::: "memory");
            }
            clock_gettime(CLOCK_MONOTONIC, &t1);
            rounds[round] = (uint64_t)(t1.tv_sec - t0.tv_sec) * 1000000000ull + (uint64_t)(t1.tv_nsec - t0.tv_nsec);
        }
        qsort(rounds, 15, sizeof(rounds[0]), link_check_harness_compare);
        uint32_t fixed_atoms = 0;
        for (AtomId atom = 1; atom < link->atoms.count; atom += 1)
        {
            fixed_atoms += link->atoms.fixup_count[atom] != 0;
        }
        fprintf(stderr, "link_check-harness: error %u atoms %u fixed_atoms %u symbols %u fixups %u repeat %llu min %.1f median %.1f max %.1f ns\\n", (unsigned)seen,
                link->atoms.count, fixed_atoms, link->symbols.count, link->fixups.count, (unsigned long long)repeat, (double)rounds[0] / (double)repeat,
                (double)rounds[7] / (double)repeat, (double)rounds[14] / (double)repeat);
    }
    return link_check_with_ranges(link, NULL, 0);
}'''
assert s.count(old) == 1
s = s.replace(old, new)
open(p, 'w').write(s)
