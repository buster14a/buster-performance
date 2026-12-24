// The cost of handing a 16-byte structure on: stored in two halves, copied, and read again in two halves. Each round depends on the last.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <x86intrin.h>
#include <linux/perf_event.h>
#include <sys/syscall.h>
#include <sys/ioctl.h>
#include <unistd.h>
static int counter(void) { struct perf_event_attr a; memset(&a, 0, sizeof(a)); a.type = PERF_TYPE_HARDWARE; a.size = sizeof(a); a.config = PERF_COUNT_HW_CPU_CYCLES; a.exclude_kernel = 1; a.disabled = 1; return (int)syscall(SYS_perf_event_open, &a, 0, -1, -1, 0); }
#define BODY(copy) __asm__ volatile("mov %0, 0(%2)\n mov %1, 8(%2)\n" copy "mov 64(%2), %0\n mov 72(%2), %1\n add $1, %0\n" : "+r"(a), "+r"(b) : "r"(p) : "rax", "rcx", "xmm0", "memory")
#define ROUND(name, copy) do { uint64_t a = 1, b = 2; ioctl(fd, PERF_EVENT_IOC_RESET, 0); ioctl(fd, PERF_EVENT_IOC_ENABLE, 0); for (long i = 0; i < n; i += 1) { BODY(copy); } ioctl(fd, PERF_EVENT_IOC_DISABLE, 0); long long c = 0; if (read(fd, &c, 8) != 8) { return 1; } printf("%-34s %6.2f cycles a round (%lu)\n", name, (double)c / (double)n, a + b); } while (0)
#define WIDE(name, copy) do { uint64_t a = 1, b = 2; ioctl(fd, PERF_EVENT_IOC_RESET, 0); ioctl(fd, PERF_EVENT_IOC_ENABLE, 0); for (long i = 0; i < n; i += 1) { __asm__ volatile("mov %0, 0(%2)\n mov %1, 8(%2)\n" copy : "+r"(a), "+r"(b) : "r"(p + (i & 7) * 128) : "rax", "rcx", "xmm0", "memory"); } ioctl(fd, PERF_EVENT_IOC_DISABLE, 0); long long c = 0; if (read(fd, &c, 8) != 8) { return 1; } printf("%-34s %6.2f cycles a round, independent (%lu)\n", name, (double)c / (double)n, a + b); } while (0)
int main(void)
{
    static uint8_t mem[4096] __attribute__((aligned(64)));
    uint8_t* const p = mem + 64;
    const int fd = counter();
    const long n = 20000000;
    if (fd < 0) { return 2; }
    for (int k = 0; k < 3; k += 1)
    {
        ROUND("16 at a time", "movups 0(%2), %%xmm0\n movups %%xmm0, 64(%2)\n");
        ROUND("8 at a time, general registers", "mov 0(%2), %%rax\n mov %%rax, 64(%2)\n mov 8(%2), %%rax\n mov %%rax, 72(%2)\n");
        ROUND("movq and movhps, one store", "movq 0(%2), %%xmm0\n movhps 8(%2), %%xmm0\n movups %%xmm0, 64(%2)\n");
        WIDE("16 at a time", "movups 0(%2), %%xmm0\n movups %%xmm0, 64(%2)\n");
        WIDE("8 at a time, general registers", "mov 0(%2), %%rax\n mov %%rax, 64(%2)\n mov 8(%2), %%rax\n mov %%rax, 72(%2)\n");
        WIDE("movq and movhps, one store", "movq 0(%2), %%xmm0\n movhps 8(%2), %%xmm0\n movups %%xmm0, 64(%2)\n");
    }
    return 0;
}
