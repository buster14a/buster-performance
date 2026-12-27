// Measure complete calls. Runs one length many times before changing it, using
// eight independent windows for short lengths. Compare bytes before timing.
#define _GNU_SOURCE
#include <linux/perf_event.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <unistd.h>

#define DECL(P) \
extern void P##axpy(float*, const float*, float, size_t); \
extern void P##clamp(int32_t*, const int32_t*, int32_t, int32_t, size_t); \
extern float P##dot(float, const float*, const float*, size_t); \
extern float P##dot2(float, const float*, const float*, size_t); \
extern uint32_t P##sum(uint32_t, const uint8_t*, size_t)
DECL(cc_);
DECL(one_);
DECL(two_);
DECL(auto_);

typedef struct Arm
{
    const char* name;
    void (*axpy)(float*, const float*, float, size_t);
    void (*clamp)(int32_t*, const int32_t*, int32_t, int32_t, size_t);
    float (*dot)(float, const float*, const float*, size_t);
    float (*dot2)(float, const float*, const float*, size_t);
    uint32_t (*sum)(uint32_t, const uint8_t*, size_t);
} Arm;
#define ARM(P) { #P, P##axpy, P##clamp, P##dot, P##dot2, P##sum }
static const Arm arms[] = { ARM(cc_), ARM(one_), ARM(two_), ARM(auto_) };
static const char* const kernels[] = { "axpy", "clamp", "dot", "dot2", "sum" };
static _Alignas(4096) float xs[5120], ys[5120], ref[5120];
static _Alignas(4096) int32_t is[5120], to[5120], want[5120];
static _Alignas(4096) uint8_t bytes[5120];
static int fd;
static unsigned random_state = 1806126;
static unsigned draw(void)
{
    random_state = random_state * 1664525u + 1013904223u;
    return random_state;
}

static uint64_t cycles(void)
{
    uint64_t v;
    if (read(fd, &v, sizeof(v)) != sizeof(v))
    {
        perror("cycles");
        exit(1);
    }
    return v;
}

static int check(void)
{
    int bad = 0;
    for (unsigned j = 0; j < 5120; ++j)
    {
        xs[j] = (float)((int)(draw() % 127) - 63) / 64;
        ys[j] = (float)((int)(draw() % 127) - 63) / 64;
        is[j] = (int32_t)draw();
        bytes[j] = (uint8_t)(draw() >> 24);
    }
    for (size_t n = 0; n <= 300; ++n)
    {
        for (int id = 1; id <= 3; ++id)
        {
            const Arm* a = arms + id;
            memcpy(ref, ys, n * sizeof(float));
            cc_axpy(ref, xs, 0.125f, n);
            a->axpy(ys, xs, 0.125f, n);
            cc_clamp(want, is, -1234567, 7654321, n);
            a->clamp(to, is, -1234567, 7654321, n);
            bad |= memcmp(ref, ys, n * sizeof(float)) != 0 || memcmp(want, to, n * sizeof(int32_t)) != 0;
            bad |= a->sum(3, bytes, n) != cc_sum(3, bytes, n);
            // These inputs are binary fractions. The separate tree test covers cancellation.
            bad |= a->dot(0, xs, xs, n) != cc_dot(0, xs, xs, n);
            bad |= a->dot2(0, xs, xs, n) != cc_dot2(0, xs, xs, n);
        }
    }
    return bad;
}

static double run(const Arm* a, int k, int big)
{
    const unsigned calls = big ? 8192 : 2048;
    const unsigned lo = big ? 4096 : 1;
    const unsigned hi = big ? 4096 : 256;
    const unsigned mask = big ? 0 : 7;
    const uint64_t begin = cycles();
    for (unsigned n = lo; n <= hi; n++)
    {
#define CALL(expr) for (unsigned j = 0; j < calls; j++) { const unsigned at = 256 + ((j & mask) << 8); expr; }
        switch (k)
        {
            case 0: CALL(a->axpy(ys + at, xs + at, 0.125f, n)) break;
            case 1: CALL(a->clamp(to + at, is + at, -1234567, 7654321, n)) break;
            case 2: CALL(a->dot(0, xs + at, ys + at, n)) break;
            case 3: CALL(a->dot2(0, xs + at, ys + at, n)) break;
            case 4: CALL(a->sum(3, bytes + at, n)) break;
        }
    }
    return (double)(cycles() - begin) / (calls * (hi - lo + 1));
}

int main(int argc, char** argv)
{
    int status = check();
    if (status)
    {
        fprintf(stderr, "incorrect answers\n");
    }
    else if (argc > 1)
    {
        const struct perf_event_attr attr = {
            .type = PERF_TYPE_HARDWARE, .size = sizeof(attr), .config = PERF_COUNT_HW_CPU_CYCLES,
            .exclude_kernel = 1, .exclude_hv = 1, .pinned = 1
        };
        fd = (int)syscall(SYS_perf_event_open, &attr, 0, -1, -1, 0);
        if (fd < 0)
        {
            perror("perf_event_open");
            status = 1;
        }
        else
        {
            for (int k = 0; k < 5; k++)
            {
                for (int big = 0; big < 2; big++)
                {
                    int ids[] = { 0, 1, 2, 3 };
                    if (k >= 2)
                    {
                        ids[1] = 3;
                    }
                    const int count = k >= 2 ? 2 : 4;
                    for (int round = 0; round < 10; round++)
                    {
                        for (int i = count - 1; i > 0; --i)
                        {
                            const int j = (int)((draw() >> 8) % (unsigned)(i + 1));
                            const int t = ids[i];
                            ids[i] = ids[j];
                            ids[j] = t;
                        }
                        for (int i = 0; i < count; ++i)
                        {
                            const Arm* a = arms + ids[i];
                            const double c = run(a, k, big);
                            if (round)
                            {
                                printf("%s\t%s\t%s\t%s\t%d\t%.6f\n", argv[1], kernels[k], big ? "4096" : "short", a->name, round, c);
                            }
                        }
                    }
                }
            }
            close(fd);
        }
    }
    return status;
}
