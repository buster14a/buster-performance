// usage: pv MODE  (0 = touch 60 scattered pages by faults, 1 = one process_madvise(POPULATE_WRITE) over 60 vectors then touch,
//                  2 = 60 madvise(POPULATE_WRITE) calls then touch, 3 = nothing touched)
#define _GNU_SOURCE
#include <stdint.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <unistd.h>
static long sc(long n, long a, long b, long c, long d, long e, long f)
{
    long r = n;
    register long r10 __asm__("r10") = d;
    register long r8 __asm__("r8") = e;
    register long r9 __asm__("r9") = f;
    __asm__ volatile("syscall" : "+a"(r) : "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory");
    return r;
}
#ifndef MODE
#define MODE 0
#endif
static const int mode = MODE;
static struct iovec iov[64];
void entry(void)
{
    __asm__("andq $-64, %rsp\n" "call body\n");
}
__attribute__((used)) void body(void)
{
    uint8_t* const base = (uint8_t*)sc(9, 0, 256l << 20, 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    sc(28, (long)base, 256l << 20, 15 /* NOHUGEPAGE */, 0, 0, 0);
    long rc = 0;
    for (int i = 0; i < 60; i += 1)
    {
        iov[i].iov_base = base + (size_t)(i / 3) * (4u << 20) + (size_t)(i % 3) * 300000u / 4096u * 4096u;
        iov[i].iov_len = 4096;
    }
    if (mode == 1) rc = sc(440, -10001, (long)iov, 60, 23, 0, 0);
    if (mode == 2) for (int i = 0; i < 60; i += 1) rc |= sc(28, (long)iov[i].iov_base, 4096, 23, 0, 0, 0);
    if (mode != 3) for (int i = 0; i < 60; i += 1) *(volatile uint8_t*)iov[i].iov_base = 1;
    sc(231, mode == 1 && rc != 60 * 4096 ? 3 : 0, 0, 0, 0, 0, 0);
}
