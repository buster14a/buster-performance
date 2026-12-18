// Standalone 9700X microbenchmark for wf_structure_tile per-call fixed setup & per-token cost (#5244 Part 2).
// Compiles the exact production wf_structure_tile + wf_structure_tail_cold from c_wavefront_lower.c.
#define _GNU_SOURCE
#include <linux/perf_event.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <unistd.h>

#define BUSTER_WF_ENABLE_TRACE 0
#include "buster/compiler/c_wavefront.c"

static int open_hw_ev(uint64_t config) {
    struct perf_event_attr pe;
    memset(&pe, 0, sizeof(pe));
    pe.type = PERF_TYPE_HARDWARE;
    pe.size = sizeof(pe);
    pe.config = config;
    pe.disabled = 1;
    pe.exclude_kernel = 1;
    pe.exclude_hv = 1;
    return (int)syscall(SYS_perf_event_open, &pe, 0, -1, -1, 0);
}

static WfEngine g_eng;
// 64 distinct token buffers (64 x 64 KiB = 4 MiB > L1D & L2) to measure cold-input streaming calls too
static uint8_t g_cold_kinds[64][65536 + 64] __attribute__((aligned(64)));

static void fill_realistic_kinds(uint8_t* dst, uint32_t n, uint32_t seed) {
    static const uint8_t pat[16] = {
        WF_TOK_IDENT, WF_TOK_LPAREN, WF_TOK_IDENT, WF_TOK_COMMA,
        WF_TOK_AMP, WF_TOK_IDENT, WF_TOK_RPAREN, WF_TOK_SEMI,
        WF_TOK_LBRACE, WF_TOK_IDENT, WF_TOK_INT, WF_TOK_SEMI,
        WF_TOK_IDENT, WF_TOK_RBRACKET, WF_TOK_SEMI, WF_TOK_RBRACE
    };
    for (uint32_t i = 0; i < n; i++) {
        dst[i] = pat[(i + seed) & 15u];
    }
    memset(dst + n, 0, BUSTER_WF_TILE_PAD);
}

int main(void) {
    if (!wf_engine_init(&g_eng, BUSTER_WF_SLAB_BYTES)) {
        fprintf(stderr, "wf_engine_init failed\n");
        return 1;
    }
    for (uint32_t b = 0; b < 64u; b++) {
        fill_realistic_kinds(g_cold_kinds[b], 65536u, b);
    }

    int fd_cyc = open_hw_ev(PERF_COUNT_HW_CPU_CYCLES);
    int fd_ins = open_hw_ev(PERF_COUNT_HW_INSTRUCTIONS);
    if (fd_cyc < 0 || fd_ins < 0) {
        fprintf(stderr, "perf_event_open failed\n");
        return 1;
    }

    static const uint32_t sizes[] = { 8, 16, 32, 64, 100, 128, 192, 256, 384, 512, 1024, 2048, 4096, 16384, 49152 };
    const uint32_t nsizes = (uint32_t)(sizeof(sizes) / sizeof(sizes[0]));
    printf("mode\ttokens\treps\tcyc_per_call\tins_per_call\tcyc_per_tok\n");

    for (int mode = 0; mode < 3; mode++) {
        // mode 0: hot_no_memset (L1-resident input, same tile, no pad memset - models 20612 far_store)
        // mode 1: hot_with_memset (L1-resident + memset 64B pad - models 20570 / tier-2)
        // mode 2: cold_stream_no_memset (rotates across 64 64KB buffers = 4 MiB > L2 - models far_store from L3/DRAM)
        const char* mname = mode == 0 ? "hot_no_memset" : (mode == 1 ? "hot_with_memset" : "cold_stream_4mb");
        for (uint32_t si = 0; si < nsizes; si++) {
            const uint32_t N = sizes[si];
            uint32_t reps = N <= 256 ? 200000u : (N <= 2048 ? 50000u : (N <= 16384 ? 10000u : 4000u));
            if (mode == 2 && reps > 50000u) reps = 50000u;

            // Warmup
            for (uint32_t r = 0; r < 512u; r++) {
                g_eng.tile->kind = (mode == 2) ? g_cold_kinds[r & 63u] : g_cold_kinds[0];
                g_eng.tile->count = N;
                if (mode == 1) memset(g_eng.tile->kind + N, 0, BUSTER_WF_TILE_PAD);
                g_eng.carry_brace = 0u;
                g_eng.carry_paren = 0u;
                wf_structure_tile(&g_eng);
            }

            ioctl(fd_cyc, PERF_EVENT_IOC_RESET, 0);
            ioctl(fd_ins, PERF_EVENT_IOC_RESET, 0);
            ioctl(fd_cyc, PERF_EVENT_IOC_ENABLE, 0);
            ioctl(fd_ins, PERF_EVENT_IOC_ENABLE, 0);
            uint64_t sink = 0;
            for (uint32_t r = 0; r < reps; r++) {
                g_eng.tile->kind = (mode == 2) ? g_cold_kinds[r & 63u] : g_cold_kinds[0];
                g_eng.tile->count = N;
                if (mode == 1) memset(g_eng.tile->kind + N, 0, BUSTER_WF_TILE_PAD);
                g_eng.carry_brace = 0u;
                g_eng.carry_paren = 0u;
                wf_structure_tile(&g_eng);
                sink += g_eng.tile->has_amp;
            }
            ioctl(fd_cyc, PERF_EVENT_IOC_DISABLE, 0);
            ioctl(fd_ins, PERF_EVENT_IOC_DISABLE, 0);
            if (sink == UINT64_MAX) fprintf(stderr, "never\n");

            uint64_t cyc = 0, ins = 0;
            if (read(fd_cyc, &cyc, sizeof(cyc)) != (ssize_t)sizeof(cyc) ||
                read(fd_ins, &ins, sizeof(ins)) != (ssize_t)sizeof(ins)) {
                fprintf(stderr, "read perf failed\n");
                return 1;
            }
            printf("%s\t%u\t%u\t%.2f\t%.2f\t%.4f\n",
                   mname, N, reps, (double)cyc / (double)reps, (double)ins / (double)reps,
                   (double)cyc / ((double)reps * (double)N));
        }
    }
    close(fd_cyc);
    close(fd_ins);
    return 0;
}
