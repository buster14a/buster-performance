#!/usr/bin/env python3
"""Generate Zen 5 microbenchmark comparing wavefront unrolled 8B zero stores vs rep stosq."""
import pathlib, sys

out_dir = pathlib.Path(sys.argv[1])
out_dir.mkdir(parents=True, exist_ok=True)

sizes = [32, 64, 96, 128, 160, 192, 256, 384, 512, 1024, 4096]
frame = 4096 + 64

asm_lines = [
    ".text",
    ".p2align 6",
    ".globl wf_bench_noop",
    ".type wf_bench_noop, @function",
    "wf_bench_noop:",
    "    pushq %rbp",
    "    movq %rsp, %rbp",
    f"    subq ${frame}, %rsp",
    "    movq -4096(%rbp), %rax",
    "    leave",
    "    ret",
    "",
]

for sz in sizes:
    qw = sz // 8
    # Unrolled wavefront sequence: xor %eax,%eax (3B: 40 31 c0) + qw * mov %rax, disp32(%rbp) (7B: 48 89 85 disp32)
    asm_lines += [
        ".p2align 6",
        f".globl wf_zero_unroll_{sz}",
        f".type wf_zero_unroll_{sz}, @function",
        f"wf_zero_unroll_{sz}:",
        "    pushq %rbp",
        "    movq %rsp, %rbp",
        f"    subq ${frame}, %rsp",
        "    .byte 0x40, 0x31, 0xc0",
    ]
    for i in range(qw):
        disp = -4096 + i * 8
        b = (disp & 0xFFFFFFFF).to_bytes(4, "little")
        asm_lines.append(f"    .byte 0x48, 0x89, 0x85, 0x{b[0]:02x}, 0x{b[1]:02x}, 0x{b[2]:02x}, 0x{b[3]:02x}")
    asm_lines += [
        "    movq -4096(%rbp), %rax",
        "    leave",
        "    ret",
        "",
    ]

    # rep stosq wavefront sequence (exact mops: lea -4096(%rbp),%rdi [7B] + mov $qw,%ecx [7B] + xor %eax,%eax [3B] + rep stosq [3B])
    d4 = (-4096 & 0xFFFFFFFF).to_bytes(4, "little")
    q4 = (qw & 0xFFFFFFFF).to_bytes(4, "little")
    asm_lines += [
        ".p2align 6",
        f".globl wf_zero_rep_{sz}",
        f".type wf_zero_rep_{sz}, @function",
        f"wf_zero_rep_{sz}:",
        "    pushq %rbp",
        "    movq %rsp, %rbp",
        f"    subq ${frame}, %rsp",
        f"    .byte 0x48, 0x8d, 0xbd, 0x{d4[0]:02x}, 0x{d4[1]:02x}, 0x{d4[2]:02x}, 0x{d4[3]:02x}",
        f"    .byte 0x40, 0xc7, 0xc1, 0x{q4[0]:02x}, 0x{q4[1]:02x}, 0x{q4[2]:02x}, 0x{q4[3]:02x}",
        "    .byte 0x40, 0x31, 0xc0",
        "    .byte 0xf3, 0x48, 0xab",
        "    movq -4096(%rbp), %rax",
        "    leave",
        "    ret",
        "",
    ]

    # Also test rep stosq with 5B `mov $qw, %ecx` (b9 imm32) + 2B `xor %eax,%eax` (31 c0) to verify no microarch diff
    asm_lines += [
        ".p2align 6",
        f".globl wf_zero_rep_compact_{sz}",
        f".type wf_zero_rep_compact_{sz}, @function",
        f"wf_zero_rep_compact_{sz}:",
        "    pushq %rbp",
        "    movq %rsp, %rbp",
        f"    subq ${frame}, %rsp",
        f"    .byte 0x48, 0x8d, 0xbd, 0x{d4[0]:02x}, 0x{d4[1]:02x}, 0x{d4[2]:02x}, 0x{d4[3]:02x}",
        f"    .byte 0xb9, 0x{q4[0]:02x}, 0x{q4[1]:02x}, 0x{q4[2]:02x}, 0x{q4[3]:02x}",
        "    .byte 0x31, 0xc0",
        "    .byte 0xf3, 0x48, 0xab",
        "    movq -4096(%rbp), %rax",
        "    leave",
        "    ret",
        "",
    ]

(out_dir / "kernels.S").write_text("\n".join(asm_lines) + "\n")

c_code = r"""#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <x86intrin.h>

typedef uint64_t (*Fn)(void);

extern uint64_t wf_bench_noop(void);
""" + "\n".join(
    f"extern uint64_t wf_zero_unroll_{sz}(void);\nextern uint64_t wf_zero_rep_{sz}(void);\nextern uint64_t wf_zero_rep_compact_{sz}(void);"
    for sz in sizes
) + r"""

typedef struct Case {
    uint32_t sz;
    Fn unroll;
    Fn rep;
    Fn rep_compact;
} Case;

static const Case cases[] = {
""" + "\n".join(
    f"    {{ {sz}u, wf_zero_unroll_{sz}, wf_zero_rep_{sz}, wf_zero_rep_compact_{sz} }},"
    for sz in sizes
) + r"""
};

static int cmp_double(const void* a, const void* b)
{
    const double da = *(const double*)a;
    const double db = *(const double*)b;
    return (da > db) - (da < db);
}

static double measure_ns_per_call(Fn fn, uint32_t iters)
{
    volatile uint64_t sink = 0u;
    for (uint32_t w = 0u; w < 20000u; w += 1u) sink += fn();
    double samples[15];
    for (int r = 0; r < 15; r += 1)
    {
        struct timespec t0, t1;
        clock_gettime(CLOCK_MONOTONIC_RAW, &t0);
        uint64_t acc = 0u;
        for (uint32_t i = 0u; i < iters; i += 1u)
        {
            acc += fn();
        }
        clock_gettime(CLOCK_MONOTONIC_RAW, &t1);
        sink += acc;
        double ns = (double)(t1.tv_sec - t0.tv_sec) * 1e9 + (double)(t1.tv_nsec - t0.tv_nsec);
        samples[r] = ns / (double)iters;
    }
    qsort(samples, 15, sizeof(double), cmp_double);
    return samples[7];
}

static double measure_tsc_per_call(Fn fn, uint32_t iters)
{
    volatile uint64_t sink = 0u;
    unsigned aux = 0u;
    for (uint32_t w = 0u; w < 20000u; w += 1u) sink += fn();
    double samples[15];
    for (int r = 0; r < 15; r += 1)
    {
        _mm_lfence();
        uint64_t t0 = __rdtscp(&aux);
        _mm_lfence();
        uint64_t acc = 0u;
        for (uint32_t i = 0u; i < iters; i += 1u)
        {
            acc += fn();
        }
        _mm_lfence();
        uint64_t t1 = __rdtscp(&aux);
        _mm_lfence();
        sink += acc;
        samples[r] = (double)(t1 - t0) / (double)iters;
    }
    qsort(samples, 15, sizeof(double), cmp_double);
    return samples[7];
}

int main(void)
{
    const uint32_t iters = 200000u;
    const double noop_ns = measure_ns_per_call(wf_bench_noop, iters);
    const double noop_tsc = measure_tsc_per_call(wf_bench_noop, iters);
    printf("noop_baseline: %.3f ns/call, %.2f tsc/call\n\n", noop_ns, noop_tsc);
    printf("%6s %6s | %10s %10s %10s | %10s %10s %10s | %8s %8s\n",
           "Bytes", "Qwords", "Unroll_ns", "Rep_ns", "RepCmp_ns", "Unroll_net", "Rep_net", "Ratio", "UnrollB", "RepB");
    printf("------------------------------------------------------------------------------------------------------------\n");
    const size_t n = sizeof(cases) / sizeof(cases[0]);
    for (size_t i = 0u; i < n; i += 1u)
    {
        const uint32_t sz = cases[i].sz;
        const uint32_t it = sz >= 1024u ? 100000u : iters;
        const double u_ns = measure_ns_per_call(cases[i].unroll, it);
        const double r_ns = measure_ns_per_call(cases[i].rep, it);
        const double rc_ns = measure_ns_per_call(cases[i].rep_compact, it);
        const double u_net = u_ns - noop_ns;
        const double r_net = r_ns - noop_ns;
        printf("%6u %6u | %10.3f %10.3f %10.3f | %10.3f %10.3f %9.2fx | %8u %8u\n",
               sz, sz / 8u, u_ns, r_ns, rc_ns, u_net, r_net,
               u_net > 0.0 ? r_net / u_net : 0.0,
               3u + 7u * (sz / 8u), 20u);
    }
    return 0;
}
"""
(out_dir / "bench_zerofill.c").write_text(c_code)
print("Generated kernels.S and bench_zerofill.c")
