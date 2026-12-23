// The parts alone: spills at four offsets in a line, and scalar loops with clean and dirty upper halves. A row is cycles a loop turn.
#define _GNU_SOURCE
#include <linux/perf_event.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <unistd.h>
static int fd;
static uint64_t cycles(void) { uint64_t v = 0; (void)!read(fd, &v, 8); return v; }
static _Alignas(64) uint8_t area[4096];
static double mem[64];
#define TURNS 20000
#define LOOP(BODY, ...) __asm__ volatile("mov %[n], %%ecx\n .p2align 6\n1:\n" BODY "\n dec %%ecx\n jnz 1b" :: [n] "i"(TURNS), [p] "r"(p), [m] "r"(mem) __VA_ARGS__ : "ecx", "memory", "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "xmm16", "xmm17", "xmm18", "xmm19", "xmm20", "xmm21", "xmm22", "xmm23", "xmm24", "k1", "rax", "cc")
#define DIRTY_ONE(r) "vpternlogd $255, %%zmm" #r ", %%zmm" #r ", %%zmm" #r " %{%%k1%}\n"
#define DIRTY_LOW "kxnorw %%k1,%%k1,%%k1\n kshiftlw $4,%%k1,%%k1\n" DIRTY_ONE(0) DIRTY_ONE(1) DIRTY_ONE(2) DIRTY_ONE(3) DIRTY_ONE(4) DIRTY_ONE(5) DIRTY_ONE(6) DIRTY_ONE(7) DIRTY_ONE(8) DIRTY_ONE(9) DIRTY_ONE(10) DIRTY_ONE(11) DIRTY_ONE(12) DIRTY_ONE(13) DIRTY_ONE(14) DIRTY_ONE(15)
// ---- spills: P is the slots' start
static void sp_chain(uint8_t* p) { LOOP("vpaddd %%zmm1, %%zmm0, %%zmm0\n vmovdqu64 %%zmm0, (%[p])\n vmovdqu64 (%[p]), %%zmm0"); }
static void sp_borrow(uint8_t* p) { LOOP("vmovdqu64 %%zmm0, (%[p])\n vmovdqu64 64(%[p]), %%zmm0\n vpaddd %%zmm0, %%zmm1, %%zmm1\n vmovdqu64 (%[p]), %%zmm0\n vpaddd %%zmm2, %%zmm0, %%zmm0\n vpaddd %%zmm2, %%zmm3, %%zmm3\n vpaddd %%zmm2, %%zmm4, %%zmm4\n vpaddd %%zmm2, %%zmm5, %%zmm5"); }
static void sp_many(uint8_t* p) { LOOP("vmovdqu64 %%zmm0, (%[p])\n vmovdqu64 %%zmm1, 64(%[p])\n vmovdqu64 %%zmm2, 128(%[p])\n vmovdqu64 %%zmm3, 192(%[p])\n vmovdqu64 (%[p]), %%zmm4\n vmovdqu64 64(%[p]), %%zmm5\n vmovdqu64 128(%[p]), %%zmm6\n vmovdqu64 192(%[p]), %%zmm7"); }
static void sp_reload(uint8_t* p) { LOOP("vpaddd (%[p]), %%zmm0, %%zmm0\n vpaddd 64(%[p]), %%zmm1, %%zmm1\n vpaddd 128(%[p]), %%zmm2, %%zmm2\n vpaddd 192(%[p]), %%zmm3, %%zmm3"); }
// ---- upper halves: the state is made before the loop, or at each turn
#define ADDS "addsd %%xmm1, %%xmm0\n"
#define LOADS "movsd (%[m]), %%xmm2\n mulsd %%xmm1, %%xmm2\n movsd 8(%[m]), %%xmm3\n mulsd %%xmm1, %%xmm3\n movsd 16(%[m]), %%xmm4\n mulsd %%xmm1, %%xmm4\n movsd 24(%[m]), %%xmm5\n mulsd %%xmm1, %%xmm5\n"
#define COPIES "movaps %%xmm1, %%xmm2\n mulsd %%xmm1, %%xmm2\n movaps %%xmm1, %%xmm3\n mulsd %%xmm1, %%xmm3\n movaps %%xmm1, %%xmm4\n mulsd %%xmm1, %%xmm4\n movaps %%xmm1, %%xmm5\n mulsd %%xmm1, %%xmm5\n"
#define VLOADS "vmovsd (%[m]), %%xmm2\n vmulsd %%xmm1, %%xmm2, %%xmm2\n vmovsd 8(%[m]), %%xmm3\n vmulsd %%xmm1, %%xmm3, %%xmm3\n vmovsd 16(%[m]), %%xmm4\n vmulsd %%xmm1, %%xmm4, %%xmm4\n vmovsd 24(%[m]), %%xmm5\n vmulsd %%xmm1, %%xmm5, %%xmm5\n"
#define ZEROS "xorps %%xmm2, %%xmm2\n cvtsi2sd %%ecx, %%xmm2\n xorps %%xmm3, %%xmm3\n cvtsi2sd %%ecx, %%xmm3\n mulsd %%xmm1, %%xmm2\n mulsd %%xmm1, %%xmm3\n"
#define WIDE_LOW "vpaddd %%zmm8, %%zmm9, %%zmm2\n vpaddd %%zmm8, %%zmm10, %%zmm3\n vpaddd %%zmm8, %%zmm11, %%zmm4\n vpaddd %%zmm8, %%zmm12, %%zmm5\n"
#define WIDE_HIGH "vpaddd %%zmm16, %%zmm17, %%zmm18\n vpaddd %%zmm16, %%zmm17, %%zmm19\n vpaddd %%zmm16, %%zmm17, %%zmm20\n vpaddd %%zmm16, %%zmm17, %%zmm21\n"
static void clean(void) { __asm__ volatile("vzeroupper" ::: "xmm0"); }
static void dirty(void) { __asm__ volatile(DIRTY_LOW ::: "k1", "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15"); }
#define PAIR(name, body) static void name##_clean(uint8_t* p) { clean(); LOOP(body); } static void name##_dirty(uint8_t* p) { dirty(); LOOP(body); }
PAIR(adds, ADDS) PAIR(loads, LOADS) PAIR(copies, COPIES) PAIR(zeros, ZEROS) PAIR(vloads, VLOADS)
// A turn: four wide additions, then scalar work four times over, as in a loop that has both.
#define MIX(name, wide, after, scalar) static void name(uint8_t* p) { clean(); LOOP(wide after scalar scalar scalar scalar); }
MIX(mix_low_nothing, WIDE_LOW, "", LOADS) MIX(mix_low_vzeroupper, WIDE_LOW, "vzeroupper\n", LOADS) MIX(mix_high_nothing, WIDE_HIGH, "", LOADS) MIX(mix_low_vex, WIDE_LOW, "", VLOADS)
typedef struct Row { const char* name; void (*fn)(uint8_t*); int at; } Row;
int main(int argc, char** argv)
{
    static const Row rows[] = {
        { "spill.chain.0", sp_chain, 0 }, { "spill.chain.16", sp_chain, 16 }, { "spill.chain.32", sp_chain, 32 }, { "spill.chain.48", sp_chain, 48 },
        { "spill.borrow.0", sp_borrow, 0 }, { "spill.borrow.16", sp_borrow, 16 }, { "spill.borrow.32", sp_borrow, 32 }, { "spill.borrow.48", sp_borrow, 48 },
        { "spill.many.0", sp_many, 0 }, { "spill.many.16", sp_many, 16 }, { "spill.many.32", sp_many, 32 }, { "spill.many.48", sp_many, 48 },
        { "spill.reload.0", sp_reload, 0 }, { "spill.reload.16", sp_reload, 16 }, { "spill.reload.32", sp_reload, 32 }, { "spill.reload.48", sp_reload, 48 },
        { "upper.adds.clean", adds_clean, 0 }, { "upper.adds.dirty", adds_dirty, 0 }, { "upper.loads.clean", loads_clean, 0 }, { "upper.loads.dirty", loads_dirty, 0 },
        { "upper.copies.clean", copies_clean, 0 }, { "upper.copies.dirty", copies_dirty, 0 }, { "upper.zeros.clean", zeros_clean, 0 }, { "upper.zeros.dirty", zeros_dirty, 0 },
        { "upper.vloads.clean", vloads_clean, 0 }, { "upper.vloads.dirty", vloads_dirty, 0 },
        { "mix.low.nothing", mix_low_nothing, 0 }, { "mix.low.vzeroupper", mix_low_vzeroupper, 0 }, { "mix.high.nothing", mix_high_nothing, 0 }, { "mix.low.vex", mix_low_vex, 0 },
    };
    const int n = (int)(sizeof(rows) / sizeof(rows[0]));
    const int rounds = argc > 1 ? atoi(argv[1]) : 25;
    struct perf_event_attr a; memset(&a, 0, sizeof(a)); a.size = sizeof(a); a.type = PERF_TYPE_HARDWARE; a.config = PERF_COUNT_HW_CPU_CYCLES; a.exclude_kernel = 1; a.exclude_hv = 1;
    fd = (int)syscall(SYS_perf_event_open, &a, 0, -1, -1, 0);
    if (fd < 0) { perror("perf_event_open"); return 1; }
    for (int i = 0; i < 64; i++) { mem[i] = 1.0 + i; }
    for (int r = -2; r < rounds; r++)
    {
        for (int k = 0; k < n; k++)
        {
            const int i = (k * 7 + r + 2) % n; // another order each round
            __asm__ volatile("vpxord %%zmm0,%%zmm0,%%zmm0\n vpxord %%zmm8,%%zmm8,%%zmm8\n vpxord %%zmm16,%%zmm16,%%zmm16" ::: "xmm0", "xmm8", "xmm16");
            const uint64_t c0 = cycles(); rows[i].fn(area + 1024 + rows[i].at); const uint64_t c1 = cycles();
            __asm__ volatile("vzeroupper" ::: "memory");
            if (r >= 0) { printf("%d\t%s\t%.4f\n", r, rows[i].name, (double)(c1 - c0) / TURNS); }
        }
    }
    return 0;
}
