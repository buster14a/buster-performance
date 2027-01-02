// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Standalone 8-lane cold-launch VMA placement benchmark for buster#7272.
// Tests src/buster/arena.c + src/buster/lane.c against pre-clone() 1 GiB-spaced, 2 MiB-aligned VMAs.

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wundefined-internal"

#include <buster/system.h>
#include <buster/base.h>
#include <buster/os.h>
#include <buster/os.c>
#include <buster/os_calls.c>

#pragma clang attribute push(__attribute__((internal_linkage)), apply_to = any(function, variable(is_global)))
#include <buster/string.h>
#include <buster/arena.h>
#include <buster/arena_internal.h>
#include <buster/lane.h>
#include <buster/lane_internal.h>
#pragma clang attribute pop

#pragma clang attribute push(__attribute__((internal_linkage)), apply_to = function)
#include <buster/arena.c>
#include <buster/lane.c>
#pragma clang attribute pop

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>

typedef enum BenchMode
{
    MODE_ARENA_WORKER_NOFIX = 0,
    MODE_ARENA_WORKER_REGIONS,
    MODE_LANE_SCRATCH_WORKER,
    MODE_WORKER_PACKED,
    MODE_PRECLONE_PACKED,
    MODE_PRECLONE_1GIB_2MIB,
    MODE_PRECLONE_1GIB_NOHUGE,
} BenchMode;

typedef struct BenchState
{
    BenchMode mode;
    uint32_t lanes;
    uint64_t touch_bytes;
    uint64_t map_bytes;
    bool dump_vma;
    uint8_t* pre_bases[64];
    uint8_t* observed_bases[64];
    uint64_t checksums[64];
} BenchState;

static uint64_t bench_now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static uint8_t* map_1gib_slot(uint32_t slot_index, uint64_t bytes, bool nohuge)
{
    const uint64_t base_start = UINT64_C(0x200000000000);
    const uint64_t stride = UINT64_C(1) << 30;
    uint8_t* result = 0;
    for (uint32_t attempt = 0; result == 0 && attempt < 64; attempt += 1)
    {
        const uintptr_t hint = (uintptr_t)(base_start + ((uint64_t)slot_index + (uint64_t)attempt * 64ull) * stride);
        void* const p = mmap((void*)hint, (size_t)bytes, PROT_READ | PROT_WRITE,
                             MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED_NOREPLACE, -1, 0);
        if (p == (void*)hint)
        {
            if (nohuge)
            {
                (void)madvise(p, (size_t)bytes, MADV_NOHUGEPAGE);
            }
            else
            {
                (void)madvise(p, (size_t)bytes, MADV_HUGEPAGE);
            }
            result = (uint8_t*)p;
        }
        else if (p != MAP_FAILED)
        {
            (void)munmap(p, (size_t)bytes);
        }
    }
    return result;
}

static void dump_worker_vmas(const BenchState* st)
{
    FILE* f = fopen("/proc/self/maps", "r");
    char lines[4096][256];
    uint32_t nlines = 0;
    while (f != 0 && nlines < 4096 && fgets(lines[nlines], sizeof(lines[0]), f) != 0)
    {
        nlines += 1;
    }
    if (f != 0)
    {
        fclose(f);
    }
    for (uint32_t i = 0; i < st->lanes; i += 1)
    {
        const uintptr_t addr = (uintptr_t)st->observed_bases[i];
        const char* found = "(not found)";
        for (uint32_t j = 0; j < nlines; j += 1)
        {
            unsigned long long lo = 0;
            unsigned long long hi = 0;
            if (sscanf(lines[j], "%llx-%llx", &lo, &hi) == 2 && (unsigned long long)addr >= lo && (unsigned long long)addr < hi)
            {
                found = lines[j];
                break;
            }
        }
        printf("worker %u: base=0x%012llx pud=%llu mod2M=0x%llx vma=%s",
               i, (unsigned long long)addr, (unsigned long long)(addr >> 30),
               (unsigned long long)(addr & ((1ull << 21) - 1)), found);
        if (found[0] == '(')
        {
            printf("\n");
        }
    }
}

static void bench_lane_entry(void* argument)
{
    BenchState* const st = (BenchState*)argument;
    const uint32_t idx = lane_index();
    uint8_t* ptr = 0;
    Arena owned = { 0 };

    // Synchronize start so all 8 lanes launch cold allocations/faults simultaneously.
    lane_sync();

    if (st->mode == MODE_ARENA_WORKER_NOFIX || st->mode == MODE_ARENA_WORKER_REGIONS)
    {
        owned = arena_reserve(BUSTER_SCRATCH_ARENA_CAPACITY);
        ptr = (uint8_t*)arena_push(&owned, st->touch_bytes, 4096);
    }
    else if (st->mode == MODE_LANE_SCRATCH_WORKER)
    {
        Scratch sc = scratch_begin(0);
        ptr = (uint8_t*)arena_push(sc.arena, st->touch_bytes, 4096);
        (void)sc;
    }
    else if (st->mode == MODE_WORKER_PACKED)
    {
        void* const p = mmap(0, (size_t)st->map_bytes, PROT_READ | PROT_WRITE,
                             MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
        ptr = p != MAP_FAILED ? (uint8_t*)p : 0;
    }
    else
    {
        ptr = st->pre_bases[idx];
    }

    st->observed_bases[idx] = ptr;

    uint64_t sum = 0;
    if (ptr != 0)
    {
        // Write-first touch every 4 KiB page (avoiding read-before-write huge zero page COW).
        for (uint64_t off = 0; off < st->touch_bytes; off += 4096)
        {
            ptr[off] = (uint8_t)((off >> 12) ^ idx ^ 0x5au);
            sum += ptr[off];
        }
    }
    st->checksums[idx] = sum;

    lane_sync();
    if (st->dump_vma && idx == 0)
    {
        dump_worker_vmas(st);
    }
    lane_sync();

    // Exit-only teardown discipline: leave mappings for exit_group() in timed runs, matching #7272 & buster-cc.
    (void)owned;
}

int main(int argc, char** argv)
{
    BenchState st = {
        .mode = MODE_ARENA_WORKER_NOFIX,
        .lanes = 8,
        .touch_bytes = 4ull << 20,
        .map_bytes = 64ull << 20,
        .dump_vma = false,
    };

    const char* mode_name = "arena-worker-nofix";
    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc)
        {
            mode_name = argv[++i];
            if (strcmp(mode_name, "arena-worker-nofix") == 0) st.mode = MODE_ARENA_WORKER_NOFIX;
            else if (strcmp(mode_name, "arena-worker-regions") == 0) st.mode = MODE_ARENA_WORKER_REGIONS;
            else if (strcmp(mode_name, "lane-scratch-worker") == 0) st.mode = MODE_LANE_SCRATCH_WORKER;
            else if (strcmp(mode_name, "worker-packed") == 0) st.mode = MODE_WORKER_PACKED;
            else if (strcmp(mode_name, "preclone-packed") == 0) st.mode = MODE_PRECLONE_PACKED;
            else if (strcmp(mode_name, "preclone-1gib-2mib") == 0) st.mode = MODE_PRECLONE_1GIB_2MIB;
            else if (strcmp(mode_name, "preclone-1gib-nohuge") == 0) st.mode = MODE_PRECLONE_1GIB_NOHUGE;
            else
            {
                fprintf(stderr, "unknown mode: %s\n", mode_name);
                return 2;
            }
        }
        else if (strcmp(argv[i], "--touch-kb") == 0 && i + 1 < argc)
        {
            st.touch_bytes = strtoull(argv[++i], 0, 10) << 10;
        }
        else if (strcmp(argv[i], "--lanes") == 0 && i + 1 < argc)
        {
            st.lanes = (uint32_t)strtoul(argv[++i], 0, 10);
        }
        else if (strcmp(argv[i], "--dump-vma") == 0)
        {
            st.dump_vma = true;
        }
    }

    const uint64_t t0 = bench_now_ns();
    arena_page_policy(getenv("BUSTER_HUGE_PAGES"), false);
    if (st.mode == MODE_ARENA_WORKER_REGIONS)
    {
        arena_limits_fix();
        // Prime arena_regions on main thread before clone(), as buster-ld does via run.arena = arena_reserve(...).
        Arena prime = arena_reserve(64ull << 10);
        (void)prime;
    }
    else if (st.mode == MODE_PRECLONE_PACKED)
    {
        for (uint32_t i = 0; i < st.lanes; i += 1)
        {
            void* const p = mmap(0, (size_t)st.map_bytes, PROT_READ | PROT_WRITE,
                                 MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
            if (p == MAP_FAILED)
            {
                fprintf(stderr, "preclone-packed mmap failed\n");
                return 1;
            }
            st.pre_bases[i] = (uint8_t*)p;
        }
    }
    else if (st.mode == MODE_PRECLONE_1GIB_2MIB || st.mode == MODE_PRECLONE_1GIB_NOHUGE)
    {
        const bool nohuge = st.mode == MODE_PRECLONE_1GIB_NOHUGE;
        for (uint32_t i = 0; i < st.lanes; i += 1)
        {
            st.pre_bases[i] = map_1gib_slot(i, st.map_bytes, nohuge);
            if (st.pre_bases[i] == 0)
            {
                fprintf(stderr, "preclone-1gib mmap failed for slot %u\n", i);
                return 1;
            }
        }
    }

    uint32_t cpus[64];
    for (uint32_t i = 0; i < st.lanes; i += 1)
    {
        cpus[i] = i;
    }
    const bool ok = lane_run(st.lanes, bench_lane_entry, &st, cpus);
    const uint64_t t1 = bench_now_ns();

    uint64_t total_check = 0;
    for (uint32_t i = 0; i < st.lanes; i += 1)
    {
        if (st.observed_bases[i] == 0)
        {
            fprintf(stderr, "worker %u failed to obtain memory\n", i);
            return 1;
        }
        total_check ^= st.checksums[i];
    }
    if (!ok)
    {
        fprintf(stderr, "lane_run failed\n");
        return 1;
    }
    printf("RESULT mode=%s lanes=%u touch_kb=%llu wall_us=%.2f check=%llu\n",
           mode_name, st.lanes, (unsigned long long)(st.touch_bytes >> 10),
           (double)(t1 - t0) / 1000.0, (unsigned long long)total_check);
    return 0;
}
