// What one branch mispredict costs on this core, by how late the branch resolves (#4961).
// A loop takes a branch on a random bit. The bit is ready at once (depth 0) or only after a chain of `depth` dependent
// L1 loads that starts fresh each iteration. Cycles and mispredicts are read with perf_event_open; the same loop with
// an always-taken pattern gives the base cost, so (random - predictable) / mispredicts is the penalty.
#define _GNU_SOURCE
#include <linux/perf_event.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <unistd.h>

static int perf_open(uint32_t type, uint64_t config)
{
    struct perf_event_attr a;
    memset(&a, 0, sizeof(a));
    a.type = type;
    a.size = sizeof(a);
    a.config = config;
    a.exclude_kernel = 1;
    a.exclude_hv = 1;
    return (int)syscall(SYS_perf_event_open, &a, 0, -1, -1, 0);
}

static uint64_t rd(int fd)
{
    uint64_t v = 0;
    if (read(fd, &v, sizeof(v)) != (ssize_t)sizeof(v)) v = 0;
    return v;
}

#define N 4096u
static uint32_t chain[64][N] __attribute__((aligned(64)));
static volatile uint64_t sink;
static volatile uint64_t arm_a;
static volatile uint64_t arm_b;

// The branch condition is bit 0 of x. x is random (mask 0xfff) or always zero (mask 0), and passes through `depth`
// dependent L1 loads of identity tables first, so the branch resolves that many load latencies after x is known.
// The two arms do different amounts of volatile work so that the compiler keeps a real branch.
static volatile uint64_t arm_c;
static inline __attribute__((always_inline)) uint64_t run_impl(const uint32_t depth, uint32_t iters, uint32_t mask)
{
    uint64_t s = 0x9e3779b97f4a7c15ull;
    uint64_t acc = 0;
    for (uint32_t it = 0; it < iters; it += 1u)
    {
        s ^= s << 13;
        s ^= s >> 7;
        s ^= s << 17;
        uint32_t x = (uint32_t)(s >> 20) & mask;
        for (uint32_t d = 0; d < depth; d += 1u) x = chain[d][x];
        if ((x & 1u) != 0u)
        {
            arm_a += 1u;
            arm_c = it;
        }
        else
        {
            arm_b += 3u;
        }
        acc += x;
    }
    return acc;
}
#define RUN(D) __attribute__((noinline)) static uint64_t run_##D(uint32_t iters, uint32_t mask) { return run_impl(D##u, iters, mask); }
RUN(0) RUN(1) RUN(2) RUN(3) RUN(4) RUN(6) RUN(8) RUN(12) RUN(16)
static uint64_t run(uint32_t depth, uint32_t iters, uint32_t mask)
{
    switch (depth)
    {
        case 0: return run_0(iters, mask);
        case 1: return run_1(iters, mask);
        case 2: return run_2(iters, mask);
        case 3: return run_3(iters, mask);
        case 4: return run_4(iters, mask);
        case 6: return run_6(iters, mask);
        case 8: return run_8(iters, mask);
        case 12: return run_12(iters, mask);
        default: return run_16(iters, mask);
    }
}

int main(void)
{
    const int fc = perf_open(PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES);
    const int fm = perf_open(PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_MISSES);
    const int fi = perf_open(PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS);
    if (fc < 0 || fm < 0 || fi < 0) { perror("perf_event_open"); return 1; }
    for (uint32_t d = 0; d < 64u; d += 1u) for (uint32_t i = 0; i < N; i += 1u) chain[d][i] = i; // identity: the value is the index
    const uint32_t iters = 4u << 20;
    printf("%5s %12s %12s %10s %10s %9s\n", "depth", "cyc/iter_pred", "cyc/iter_rnd", "miss/iter", "insn/iter", "penalty");
    static const uint32_t depths[] = { 0, 1, 2, 3, 4, 6, 8, 12, 16 };
    for (uint32_t di = 0; di < sizeof(depths) / sizeof(depths[0]); di += 1u)
    {
        const uint32_t depth = depths[di];
        double cyc[2] = { 0, 0 }, mis[2] = { 0, 0 }, ins[2] = { 0, 0 };
        for (uint32_t mode = 0; mode < 2u; mode += 1u)
        {
            const uint32_t mask = mode == 0u ? 0u : (N - 1u);
            sink += run(depth, iters / 8u, mask); // warm
            const uint64_t c0 = rd(fc), m0 = rd(fm), i0 = rd(fi);
            sink += run(depth, iters, mask);
            const uint64_t c1 = rd(fc), m1 = rd(fm), i1 = rd(fi);
            cyc[mode] = (double)(c1 - c0) / iters;
            mis[mode] = (double)(m1 - m0) / iters;
            ins[mode] = (double)(i1 - i0) / iters;
        }
        printf("%5u %12.2f %12.2f %10.3f %10.1f %9.1f\n", depth, cyc[0], cyc[1], mis[1], ins[1], (cyc[1] - cyc[0]) / (mis[1] - mis[0] > 1e-9 ? mis[1] - mis[0] : 1.0));
    }
    return 0;
}
