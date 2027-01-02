// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Standalone 8-thread CLONE_VM cold Wavefront sqlite3.c VMA placement benchmark for buster#7272.
// Compares:
//   - worker-mmap:        stock wf_engine_init_ex() + source mmap inside 8 worker threads
//   - preclone-packed:    pre-clone() main-thread mmap(NULL) + madvise + source mmap (shared PUDs / VMA merges)
//   - preclone-1gib-2mib: pre-clone() main-thread 1 GiB-spaced, 2 MiB-aligned VMAs + madvise + source mmap
//   - preclone-1gib-nohuge: pre-clone() 1 GiB-spaced VMAs with MADV_NOHUGEPAGE (4 KiB control arm)

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <buster/compiler/os_names.h>
#include <fcntl.h>
#include <pthread.h>
#include <sched.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <time.h>

typedef enum WfVmaMode
{
    WF_VMA_WORKER_MMAP = 0,
    WF_VMA_PRECLONE_PACKED,
    WF_VMA_PRECLONE_1GIB_2MIB,
    WF_VMA_PRECLONE_1GIB_NOHUGE,
} WfVmaMode;

typedef struct WfPreSlot
{
    bool active;
    bool nohuge;
    uint32_t worker_id;
    void* src_raw;
    size_t src_raw_sz;
    void* src_aligned;
    uint64_t src_file_sz;
    void* hot_raw;
    size_t hot_raw_sz;
    void* slab_raw;
    size_t slab_raw_sz;
    void* extra0;
    size_t extra0_sz;
    void* extra1;
    size_t extra1_sz;
    uint32_t anon_index;
    uint32_t worker_mmap_calls;
    uint32_t worker_mmap_fallback_calls;
    uint32_t worker_madvise_vma_calls;
    uint32_t worker_madvise_pop_calls;
} WfPreSlot;

static _Thread_local WfPreSlot wf_tl_slot;
static WfVmaMode wf_global_mode = WF_VMA_WORKER_MMAP;

static void* wf_vma_hook_mmap(void* address, size_t length, int protection, int flags, int fd, off_t offset)
{
    if (!wf_tl_slot.active)
    {
        return wf_sys_mmap(address, length, protection, flags, fd, offset);
    }
    if (wf_global_mode == WF_VMA_WORKER_MMAP)
    {
        wf_tl_slot.worker_mmap_calls += 1u;
        return wf_sys_mmap(address, length, protection, flags, fd, offset);
    }
    // Pre-clone() modes: serve the 3 pre-reserved anonymous mappings and the pre-mapped source file with ZERO syscalls!
    if (fd >= 0 && address == wf_tl_slot.src_aligned && length == (size_t)wf_tl_slot.src_file_sz && (flags & MAP_FIXED) != 0)
    {
        return address;
    }
    if (address == NULL && (flags & MAP_ANONYMOUS) != 0)
    {
        if (wf_tl_slot.anon_index == 0u && length == wf_tl_slot.src_raw_sz)
        {
            wf_tl_slot.anon_index = 1u;
            return wf_tl_slot.src_raw;
        }
        if (wf_tl_slot.anon_index == 1u && length == wf_tl_slot.hot_raw_sz)
        {
            wf_tl_slot.anon_index = 2u;
            return wf_tl_slot.hot_raw;
        }
        if (wf_tl_slot.anon_index == 2u && length == wf_tl_slot.slab_raw_sz)
        {
            wf_tl_slot.anon_index = 3u;
            return wf_tl_slot.slab_raw;
        }
        if (wf_tl_slot.extra0 != NULL && length <= wf_tl_slot.extra0_sz)
        {
            void* const p = wf_tl_slot.extra0;
            wf_tl_slot.extra0 = NULL;
            return p;
        }
        if (wf_tl_slot.extra1 != NULL && length <= wf_tl_slot.extra1_sz)
        {
            void* const p = wf_tl_slot.extra1;
            wf_tl_slot.extra1 = NULL;
            return p;
        }
    }
    // Unexpected fallback mmap inside worker: execute and count it!
    wf_tl_slot.worker_mmap_calls += 1u;
    wf_tl_slot.worker_mmap_fallback_calls += 1u;
    void* const p = wf_sys_mmap(address, length, protection, flags, fd, offset);
    if (p != MAP_FAILED && wf_tl_slot.nohuge && (flags & MAP_ANONYMOUS) != 0)
    {
        (void)wf_sys_madvise(p, length, MADV_NOHUGEPAGE);
    }
    return p;
}

static int wf_vma_hook_madvise(void* address, size_t length, int advice)
{
    if (!wf_tl_slot.active)
    {
        return wf_sys_madvise(address, length, advice);
    }
    if (wf_global_mode == WF_VMA_WORKER_MMAP)
    {
        if (advice == MADV_HUGEPAGE || advice == MADV_NOHUGEPAGE)
        {
            wf_tl_slot.worker_madvise_vma_calls += 1u;
        }
        else
        {
            wf_tl_slot.worker_madvise_pop_calls += 1u;
        }
        return wf_sys_madvise(address, length, advice);
    }
    // In pre-clone() modes, MADV_HUGEPAGE / MADV_NOHUGEPAGE were already applied on the main thread before clone().
    if (advice == MADV_HUGEPAGE || advice == MADV_NOHUGEPAGE)
    {
        return 0;
    }
    // MADV_POPULATE_WRITE takes mmap_read_lock only (parallel first-fault pre-population), keep identical!
    wf_tl_slot.worker_madvise_pop_calls += 1u;
    return wf_sys_madvise(address, length, advice);
}

#undef mmap
#undef madvise
#define mmap(address, length, protection, flags, fd, offset) wf_vma_hook_mmap(address, length, protection, flags, fd, offset)
#define madvise(address, length, advice) wf_vma_hook_madvise(address, length, advice)

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wpragma-clang-attribute"
#include <buster/compiler/unit.c>
#pragma clang diagnostic pop

#undef mmap
#undef madvise

typedef struct WfWorkerCtx
{
    uint32_t id;
    uint32_t cpu;
    const char* src_path;
    uint64_t src_size;
    char out_path[256];
    uint32_t init_flags;
    WfEngine* eng;
    WfPreSlot pre;
    pthread_barrier_t* start_barrier;
    pthread_barrier_t* dump_barrier;
    bool dump_vma;
    bool ok;
    const char* fail_reason;
    void* obs_eng;
    void* obs_src;
    void* obs_hot;
    void* obs_slab;
    uint32_t mmap_calls;
    uint32_t mmap_fallbacks;
    uint32_t madvise_vma_calls;
    uint32_t madvise_pop_calls;
} WfWorkerCtx;

static uint64_t bench_now_ns(void)
{
    struct timespec ts;
    (void)clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}

static bool pin_self_to_cpu(uint32_t cpu)
{
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    return sched_setaffinity(0, sizeof(set), &set) == 0;
}

static void* map_fixed_2m(uintptr_t addr, size_t len)
{
    void* const p = wf_sys_mmap((void*)addr, len, PROT_READ | PROT_WRITE,
                                MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED_NOREPLACE, -1, 0);
    if (p != (void*)addr)
    {
        if (p != MAP_FAILED)
        {
            (void)wf_sys_munmap(p, len);
        }
        return NULL;
    }
    return p;
}

static void dump_wf_vmas(const WfWorkerCtx* workers, uint32_t n)
{
    FILE* f = fopen("/proc/self/maps", "r");
    char lines[4096][256];
    uint32_t nlines = 0u;
    while (f != NULL && nlines < 4096u && fgets(lines[nlines], (int)sizeof(lines[0]), f) != NULL)
    {
        nlines += 1u;
    }
    if (f != NULL)
    {
        fclose(f);
    }
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uintptr_t addrs[4] = {
            (uintptr_t)workers[i].obs_eng,
            (uintptr_t)workers[i].obs_src,
            (uintptr_t)workers[i].obs_hot,
            (uintptr_t)workers[i].obs_slab,
        };
        const char* names[4] = { "eng", "src", "hot", "slab" };
        for (uint32_t k = 0u; k < 4u; k += 1u)
        {
            const uintptr_t a = addrs[k];
            const char* found = "(none)\n";
            for (uint32_t j = 0u; j < nlines; j += 1u)
            {
                unsigned long long lo = 0;
                unsigned long long hi = 0;
                if (sscanf(lines[j], "%llx-%llx", &lo, &hi) == 2 && (unsigned long long)a >= lo && (unsigned long long)a < hi)
                {
                    found = lines[j];
                    break;
                }
            }
            printf("w%u %-4s=0x%012llx pud=%llu mod2M=0x%llx vma=%s",
                   i, names[k], (unsigned long long)a, (unsigned long long)(a >> 30),
                   (unsigned long long)(a & ((UINT64_C(1) << 21) - 1u)), found);
        }
    }
}

static void* wf_worker_main(void* arg)
{
    WfWorkerCtx* const w = (WfWorkerCtx*)arg;
    (void)pin_self_to_cpu(w->cpu);
    wf_tl_slot = w->pre;
    wf_tl_slot.active = true;

    pthread_barrier_wait(w->start_barrier);

    WfEngine* eng = w->eng;
    if (eng == NULL)
    {
        const size_t eng_sz = (sizeof(WfEngine) + BUSTER_WF_HUGE_PAGE - 1u) & ~(size_t)(BUSTER_WF_HUGE_PAGE - 1u);
        void* const p = wf_vma_hook_mmap(NULL, eng_sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
        eng = p != MAP_FAILED ? (WfEngine*)p : NULL;
    }
    bool ok = eng != NULL && wf_engine_init_ex(eng, BUSTER_WF_SLAB_BYTES, w->init_flags);
    if (ok)
    {
        eng->elf_direct_data = true;
        eng->cli_defines[0] = "SQLITE_THREADSAFE=0";
        eng->cli_defines[1] = "SQLITE_OMIT_LOAD_EXTENSION";
        eng->cli_define_count = 2u;
        const int fd = wf_sys_open2(w->src_path, O_RDONLY);
        ok = fd >= 0 && wf_read_source_fd_into_slab_ex(eng, w->src_path, fd, w->src_size, NULL, 0u) &&
             wf_compile_memory(eng, false) && wf_write_elf_file(eng, w->out_path);
    }
    w->ok = ok;
    w->fail_reason = eng != NULL ? eng->fail_reason : "engine alloc failed";
    w->obs_eng = eng;
    w->obs_src = eng != NULL ? eng->src_arena : NULL;
    w->obs_hot = eng != NULL ? eng->hot_slab.base : NULL;
    w->obs_slab = eng != NULL ? eng->slab.base : NULL;
    w->mmap_calls = wf_tl_slot.worker_mmap_calls;
    w->mmap_fallbacks = wf_tl_slot.worker_mmap_fallback_calls;
    w->madvise_vma_calls = wf_tl_slot.worker_madvise_vma_calls;
    w->madvise_pop_calls = wf_tl_slot.worker_madvise_pop_calls;

    if (w->dump_vma)
    {
        pthread_barrier_wait(w->dump_barrier);
        pthread_barrier_wait(w->dump_barrier);
    }
    return NULL;
}

static bool preclone_reserve_workers(WfWorkerCtx* workers, uint32_t n, WfVmaMode mode, const char* src_path, uint64_t src_size)
{
    const WfPlan plan = WF_PLAN_LARGE_4M;
    const uint64_t hot_slab_bytes = (wf_region_bytes(plan, WF_REGION_FIRST) + 4096u + BUSTER_WF_HUGE_PAGE - 1u) & ~(BUSTER_WF_HUGE_PAGE - 1u);
    const uint64_t hot_map_sz = hot_slab_bytes + BUSTER_WF_HUGE_PAGE;
    const uint32_t raw_tokens = BUSTER_WF_PP_SUBTILE_CAP + 1024u;
    const uint64_t raw_bytes = (raw_tokens + BUSTER_WF_TILE_SLACK) * sizeof(uint32_t);
    const uint64_t tables = wf_region_bytes(plan, WF_REGION_SHARED) + 8192u + raw_bytes + sizeof(WfTileWork);
    const uint64_t shared_bytes = (tables + BUSTER_WF_HUGE_PAGE - 1u) & ~(BUSTER_WF_HUGE_PAGE - 1u);
    const uint64_t src_arena_cap = BUSTER_WF_SRC_ARENA_BYTES + shared_bytes;
    const uint64_t src_map_sz = src_arena_cap + BUSTER_WF_HUGE_PAGE;
    const uint64_t slab_map_sz = BUSTER_WF_SLAB_BYTES;
    const uint64_t eng_sz = (sizeof(WfEngine) + BUSTER_WF_HUGE_PAGE - 1u) & ~(uint64_t)(BUSTER_WF_HUGE_PAGE - 1u);
    const uint64_t extra0_sz = 1572864u;
    const uint64_t extra1_sz = 1101824u;
    const bool nohuge = mode == WF_VMA_PRECLONE_1GIB_NOHUGE;

    const int src_fd = wf_sys_open2(src_path, O_RDONLY);
    if (src_fd < 0)
    {
        return false;
    }

    bool ok = true;
    for (uint32_t i = 0u; ok && i < n; i += 1u)
    {
        void* eng_p = NULL;
        void* src_p = NULL;
        void* hot_p = NULL;
        void* slab_p = NULL;
        void* extra0_p = NULL;
        void* extra1_p = NULL;
        if (mode == WF_VMA_PRECLONE_PACKED)
        {
            eng_p = wf_sys_mmap(NULL, (size_t)eng_sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
            src_p = wf_sys_mmap(NULL, (size_t)src_map_sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
            hot_p = wf_sys_mmap(NULL, (size_t)hot_map_sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
            slab_p = wf_sys_mmap(NULL, (size_t)slab_map_sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
            extra0_p = wf_sys_mmap(NULL, (size_t)extra0_sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
            extra1_p = wf_sys_mmap(NULL, (size_t)extra1_sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
            ok = eng_p != MAP_FAILED && src_p != MAP_FAILED && hot_p != MAP_FAILED && slab_p != MAP_FAILED &&
                 extra0_p != MAP_FAILED && extra1_p != MAP_FAILED;
        }
        else
        {
            // Exclusive 1 GiB PUD window per worker, explicit 2 MiB-aligned addresses, separated by 2 MiB unmapped guards.
            // Total used inside each 1 GiB PUD: eng (~2 MiB) + src (~200 MiB) + hot (~6 MiB) + slab (256 MiB) + extras (4 MiB) < 512 MiB.
            const uintptr_t pud_base = (uintptr_t)(UINT64_C(0x200000000000) + (uint64_t)i * (UINT64_C(1) << 30));
            const uintptr_t off_eng = 0u;
            const uintptr_t off_src = (uintptr_t)((eng_sz + BUSTER_WF_HUGE_PAGE) & ~(BUSTER_WF_HUGE_PAGE - 1u));
            const uintptr_t off_hot = (uintptr_t)((off_src + src_map_sz + BUSTER_WF_HUGE_PAGE) & ~(BUSTER_WF_HUGE_PAGE - 1u));
            const uintptr_t off_slab = (uintptr_t)((off_hot + hot_map_sz + BUSTER_WF_HUGE_PAGE) & ~(BUSTER_WF_HUGE_PAGE - 1u));
            const uintptr_t off_e0 = (uintptr_t)((off_slab + slab_map_sz + BUSTER_WF_HUGE_PAGE) & ~(BUSTER_WF_HUGE_PAGE - 1u));
            const uintptr_t off_e1 = (uintptr_t)((off_e0 + extra0_sz + BUSTER_WF_HUGE_PAGE) & ~(BUSTER_WF_HUGE_PAGE - 1u));
            eng_p = map_fixed_2m(pud_base + off_eng, (size_t)eng_sz);
            src_p = map_fixed_2m(pud_base + off_src, (size_t)src_map_sz);
            hot_p = map_fixed_2m(pud_base + off_hot, (size_t)hot_map_sz);
            slab_p = map_fixed_2m(pud_base + off_slab, (size_t)slab_map_sz);
            extra0_p = map_fixed_2m(pud_base + off_e0, (size_t)extra0_sz);
            extra1_p = map_fixed_2m(pud_base + off_e1, (size_t)extra1_sz);
            ok = eng_p != NULL && src_p != NULL && hot_p != NULL && slab_p != NULL && extra0_p != NULL && extra1_p != NULL;
        }
        if (ok)
        {
            const uintptr_t src_aligned = ((uintptr_t)src_p + BUSTER_WF_HUGE_PAGE) & ~(uintptr_t)(BUSTER_WF_HUGE_PAGE - 1u);
            const uintptr_t hot_aligned = ((uintptr_t)hot_p + BUSTER_WF_HUGE_PAGE - 1u) & ~(uintptr_t)(BUSTER_WF_HUGE_PAGE - 1u);
            // Apply all VMA page-size madvise calls strictly pre-clone() on the main thread!
            if (nohuge)
            {
                (void)wf_sys_madvise(eng_p, (size_t)eng_sz, MADV_NOHUGEPAGE);
                (void)wf_sys_madvise(src_p, (size_t)src_map_sz, MADV_NOHUGEPAGE);
                (void)wf_sys_madvise(hot_p, (size_t)hot_map_sz, MADV_NOHUGEPAGE);
                (void)wf_sys_madvise(slab_p, (size_t)slab_map_sz, MADV_NOHUGEPAGE);
                (void)wf_sys_madvise(extra0_p, (size_t)extra0_sz, MADV_NOHUGEPAGE);
                (void)wf_sys_madvise(extra1_p, (size_t)extra1_sz, MADV_NOHUGEPAGE);
            }
            else
            {
                (void)wf_sys_madvise((void*)src_aligned, (size_t)src_arena_cap, MADV_NOHUGEPAGE);
                uint8_t* const shared_base = (uint8_t*)src_aligned + BUSTER_WF_VFS_ARENA_BASE;
                (void)wf_sys_madvise(shared_base, (size_t)shared_bytes, MADV_HUGEPAGE);
                (void)wf_sys_madvise(shared_base + shared_bytes + BUSTER_WF_HUGE_PAGE, UINT64_C(32) << 20, MADV_HUGEPAGE);
                (void)wf_sys_madvise((void*)hot_aligned, (size_t)hot_slab_bytes, MADV_HUGEPAGE);
                (void)wf_sys_madvise(slab_p, (size_t)slab_map_sz, MADV_NOHUGEPAGE);
                // Match unit.c:495 elf_slab_out MADV_HUGEPAGE (at +64 MiB inside slab_p for WF_PLAN_LARGE_4M).
                (void)wf_sys_madvise((uint8_t*)slab_p + (UINT64_C(64) << 20), BUSTER_WF_HUGE_PAGE, MADV_HUGEPAGE);
            }
            // Pre-map the read-only input source file into src_aligned before clone(), avoiding worker-thread MAP_FIXED mmap_lock!
            void* const fm = wf_sys_mmap((void*)src_aligned, (size_t)src_size, PROT_READ, MAP_PRIVATE | MAP_FIXED, src_fd, 0);
            ok = fm == (void*)src_aligned;

            workers[i].eng = (WfEngine*)eng_p;
            workers[i].pre = (WfPreSlot){
                .active = false,
                .nohuge = nohuge,
                .worker_id = i,
                .src_raw = src_p,
                .src_raw_sz = (size_t)src_map_sz,
                .src_aligned = (void*)src_aligned,
                .src_file_sz = src_size,
                .hot_raw = hot_p,
                .hot_raw_sz = (size_t)hot_map_sz,
                .slab_raw = slab_p,
                .slab_raw_sz = (size_t)slab_map_sz,
                .extra0 = extra0_p,
                .extra0_sz = (size_t)extra0_sz,
                .extra1 = extra1_p,
                .extra1_sz = (size_t)extra1_sz,
            };
        }
    }
    (void)wf_sys_close(src_fd);
    return ok;
}

int main(int argc, char** argv)
{
    const char* mode_name = "worker-mmap";
    const char* src_path = NULL;
    const char* out_prefix = "/dev/shm/wf7272_w";
    uint32_t nthreads = 8u;
    bool dump_vma = false;

    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc)
        {
            mode_name = argv[++i];
            if (strcmp(mode_name, "worker-mmap") == 0) wf_global_mode = WF_VMA_WORKER_MMAP;
            else if (strcmp(mode_name, "preclone-packed") == 0) wf_global_mode = WF_VMA_PRECLONE_PACKED;
            else if (strcmp(mode_name, "preclone-1gib-2mib") == 0) wf_global_mode = WF_VMA_PRECLONE_1GIB_2MIB;
            else if (strcmp(mode_name, "preclone-1gib-nohuge") == 0) wf_global_mode = WF_VMA_PRECLONE_1GIB_NOHUGE;
            else
            {
                fprintf(stderr, "unknown mode: %s\n", mode_name);
                return 2;
            }
        }
        else if (strcmp(argv[i], "--src") == 0 && i + 1 < argc)
        {
            src_path = argv[++i];
        }
        else if (strcmp(argv[i], "--out-prefix") == 0 && i + 1 < argc)
        {
            out_prefix = argv[++i];
        }
        else if (strcmp(argv[i], "--threads") == 0 && i + 1 < argc)
        {
            nthreads = (uint32_t)strtoul(argv[++i], NULL, 10);
        }
        else if (strcmp(argv[i], "--dump-vma") == 0)
        {
            dump_vma = true;
        }
    }
    if (src_path == NULL || nthreads == 0u || nthreads > 16u)
    {
        fprintf(stderr, "usage: wf_vma_bench --src PATH [--mode ...] [--threads N] [--out-prefix PATH] [--dump-vma]\n");
        return 2;
    }

    // 8 concurrent single-TU WfEngines each keep ~130 header FDs open until exit (wf_hdr_fd_done); raise soft RLIMIT_NOFILE above 1024
    // and pre-expand fdtable while single-threaded (files->count == 1) to avoid 5x ~30 ms expand_fdtable() synchronize_rcu() stalls!
    {
        struct rlimit rl;
        if (getrlimit(RLIMIT_NOFILE, &rl) == 0 && rl.rlim_cur < 65536u)
        {
            rl.rlim_cur = rl.rlim_max < 65536u ? rl.rlim_max : 65536u;
            (void)setrlimit(RLIMIT_NOFILE, &rl);
        }
        const int probe = dup2(0, 2047);
        if (probe >= 0)
        {
            (void)wf_sys_close(probe);
        }
    }

    struct stat st;
    if (wf_sys_stat(src_path, &st) != 0 || st.st_size <= 0)
    {
        fprintf(stderr, "cannot stat %s\n", src_path);
        return 1;
    }
    const uint64_t src_size = (uint64_t)st.st_size;
    const uint32_t init_flags = BUSTER_WF_INIT_ALREADY_ZERO | BUSTER_WF_INIT_LARGE_SINGLE | BUSTER_WF_INIT_LARGE_4M;

    WfWorkerCtx workers[16];
    memset(workers, 0, sizeof(workers));
    pthread_barrier_t start_barrier;
    pthread_barrier_t dump_barrier;
    pthread_barrier_init(&start_barrier, NULL, nthreads);
    pthread_barrier_init(&dump_barrier, NULL, nthreads);

    const uint64_t t0 = bench_now_ns();

    for (uint32_t i = 0u; i < nthreads; i += 1u)
    {
        workers[i].id = i;
        workers[i].cpu = i;
        workers[i].src_path = src_path;
        workers[i].src_size = src_size;
        snprintf(workers[i].out_path, sizeof(workers[i].out_path), "%s%u.o", out_prefix, i);
        workers[i].init_flags = init_flags;
        workers[i].start_barrier = &start_barrier;
        workers[i].dump_barrier = &dump_barrier;
        workers[i].dump_vma = dump_vma;
    }

    if (wf_global_mode != WF_VMA_WORKER_MMAP)
    {
        if (!preclone_reserve_workers(workers, nthreads, wf_global_mode, src_path, src_size))
        {
            fprintf(stderr, "preclone_reserve_workers failed\n");
            return 1;
        }
    }

    pthread_t tids[16];
    for (uint32_t i = 1u; i < nthreads; i += 1u)
    {
        if (pthread_create(&tids[i], NULL, wf_worker_main, &workers[i]) != 0)
        {
            fprintf(stderr, "pthread_create failed\n");
            return 1;
        }
    }

    // Main thread runs worker 0.
    if (dump_vma)
    {
        // Let worker 0 also participate in barriers; dump inside worker 0 right after first dump_barrier.
        (void)pin_self_to_cpu(workers[0].cpu);
        wf_tl_slot = workers[0].pre;
        wf_tl_slot.active = true;
        pthread_barrier_wait(&start_barrier);
        WfEngine* eng = workers[0].eng;
        if (eng == NULL)
        {
            const size_t eng_sz = (sizeof(WfEngine) + BUSTER_WF_HUGE_PAGE - 1u) & ~(size_t)(BUSTER_WF_HUGE_PAGE - 1u);
            void* const p = wf_vma_hook_mmap(NULL, eng_sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
            eng = p != MAP_FAILED ? (WfEngine*)p : NULL;
        }
        bool ok = eng != NULL && wf_engine_init_ex(eng, BUSTER_WF_SLAB_BYTES, init_flags);
        if (ok)
        {
            eng->elf_direct_data = true;
            eng->cli_defines[0] = "SQLITE_THREADSAFE=0";
            eng->cli_defines[1] = "SQLITE_OMIT_LOAD_EXTENSION";
            eng->cli_define_count = 2u;
            const int fd = wf_sys_open2(src_path, O_RDONLY);
            ok = fd >= 0 && wf_read_source_fd_into_slab_ex(eng, src_path, fd, src_size, NULL, 0u) &&
                 wf_compile_memory(eng, false) && wf_write_elf_file(eng, workers[0].out_path);
        }
        workers[0].ok = ok;
        workers[0].fail_reason = eng != NULL ? eng->fail_reason : "engine alloc failed";
        workers[0].obs_eng = eng;
        workers[0].obs_src = eng != NULL ? eng->src_arena : NULL;
        workers[0].obs_hot = eng != NULL ? eng->hot_slab.base : NULL;
        workers[0].obs_slab = eng != NULL ? eng->slab.base : NULL;
        workers[0].mmap_calls = wf_tl_slot.worker_mmap_calls;
        workers[0].mmap_fallbacks = wf_tl_slot.worker_mmap_fallback_calls;
        workers[0].madvise_vma_calls = wf_tl_slot.worker_madvise_vma_calls;
        workers[0].madvise_pop_calls = wf_tl_slot.worker_madvise_pop_calls;
        pthread_barrier_wait(&dump_barrier);
        dump_wf_vmas(workers, nthreads);
        pthread_barrier_wait(&dump_barrier);
    }
    else
    {
        (void)wf_worker_main(&workers[0]);
    }

    for (uint32_t i = 1u; i < nthreads; i += 1u)
    {
        (void)pthread_join(tids[i], NULL);
    }
    const uint64_t t1 = bench_now_ns();

    uint32_t total_mmap = 0u;
    uint32_t total_fb = 0u;
    uint32_t total_madv_vma = 0u;
    uint32_t total_madv_pop = 0u;
    for (uint32_t i = 0u; i < nthreads; i += 1u)
    {
        if (!workers[i].ok)
        {
            fprintf(stderr, "worker %u FAILED: %s\n", i, workers[i].fail_reason ? workers[i].fail_reason : "(unknown)");
            return 1;
        }
        total_mmap += workers[i].mmap_calls;
        total_fb += workers[i].mmap_fallbacks;
        total_madv_vma += workers[i].madvise_vma_calls;
        total_madv_pop += workers[i].madvise_pop_calls;
    }

    printf("RESULT mode=%s threads=%u wall_ms=%.3f worker_mmap=%u fallback=%u madv_vma=%u madv_pop=%u\n",
           mode_name, nthreads, (double)(t1 - t0) / 1e6,
           total_mmap, total_fb, total_madv_vma, total_madv_pop);
    fflush(stdout);
    wf_sys_exit(0);
    return 0;
}
