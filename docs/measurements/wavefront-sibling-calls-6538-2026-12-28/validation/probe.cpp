// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#include <cstdint>
#include <cstdio>
#include <cstdlib>

extern "C" {
using Cycle = long (*)(long, long, long, long, long, long, long, long);
using Ten = double (*)(double, double, double, double, double, double, double, double, double, double);
long left(long, long, long);
long around(long, long, long, long, long, long, long, long);
Cycle volatile step = around;
long drive(Cycle, long, long, long, long, long, long, long, long);
long transfer(long);
long outer(long (*)(long), long);
double floating(Ten, double, double, double, double, double, double, double, double, double, double);
long raise_from_cpp(long n) { throw n; }
std::uintptr_t high[4], low[4], visits[4];
unsigned bad;
// Record rsp on entry, before a compiler can push anything.
__asm__(".text\n"
        ".globl sample\n"
        "sample:\n"
        "mov %rsp,%rsi\n"
        "jmp record_rsp\n");

void record_rsp(unsigned k, std::uintptr_t sp)
{
    if (visits[k]++ == 0) low[k] = high[k] = sp;
    if (low[k] > sp) low[k] = sp;
    if (high[k] < sp) high[k] = sp;
    bad += (sp & 15) != 8;
}

double decimal(double a, double b, double c, double d, double e, double f, double g, double h, double i, double j)
{
    return ((((((((a*10+b)*10+c)*10+d)*10+e)*10+f)*10+g)*10+h)*10+i)*10+j;
}

// Cross the Win64 boundary in a compiler that implements it. This wrapper must call SysV drive.
__attribute__((ms_abi, noinline)) long bridge(long n, long a, long b, long c, long d, long e, long f, long g)
{
    return drive(step, n, a, b, c, d, e, f, g);
}
}

int main(int argc, char **argv)
{
    if (argc != 3) return 2;
    const long n = std::atol(argv[1]);
    const bool expect_flat = std::atoi(argv[2]) != 0;
    const long x = left(n, 2, 9);
    const long y = bridge(n, 1, 2, 3, 4, 5, 6, 7);
    const double z = floating(decimal, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9);
    long digits = 0;
    for (long i = 0; i != 7; ++i) digits = 10*digits + 1 + (n+i)%7;
    bool ok = x == (n & 1 ? 902 : 209) && y == digits && z == 9876543210.0 && bad == 0;
    const std::uintptr_t depth = n;
    ok = ok && visits[0] == depth/2 + 1 && visits[1] == (depth+1)/2 && visits[2] == depth+1 && visits[3] == 1;
    std::printf("depth %ld: direct %ld indirect %ld floating %.0f misaligned %u\n", n, x, y, z, bad);
    const char* names[] = { "left", "right", "around", "drive" };
    for (unsigned k = 0; k != 4; ++k)
    {
        std::printf("  %s visits %lu rsp span %lu bytes\n", names[k], visits[k], high[k]-low[k]);
        if (k != 3) ok = ok && (high[k] == low[k]) == expect_flat;
    }
    long caught = 0;
    try { outer(transfer, 271); } catch (long value) { caught = value; }
    ok = ok && caught == 271 && outer(transfer, 0) == 3;
    std::printf("C++ caught %ld through ordinary frame and both transfers. %s\n", caught, ok ? "PASS" : "FAIL");
    return !ok;
}
