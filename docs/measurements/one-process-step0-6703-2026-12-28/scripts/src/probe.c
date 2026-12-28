// probe.c: measurement only (buster14a/buster#6703, step 0 of one-process builds). Included at the end of a copy of
// app/cc.c, whose wf_cc_main comes here for "--probe PLAN [KEY=VALUE]...".
//
// One process, one engine on each of its lanes, fed from a prepared list of units (plan.py writes it). For every unit it
// does what Ninja and buster-cc do together: look for the output's directory and make it, put a mark and later the real
// line into .ninja_log, compile, write the depfile and the object, read the depfile back, parse it, remove it, and record
// it in .ninja_deps. A lane's engine starts anew when a directory that the unit writes into is newer than its cache.
#include <pthread.h>
#include <stdatomic.h>
#include <sys/prctl.h>
#include <sys/ioctl.h>
#include <linux/fs.h>
#include <sched.h>

#ifndef F_DUPFD_CLOEXEC
#define F_DUPFD_CLOEXEC 1030
#endif
#ifndef F_OFD_SETLK
#define F_OFD_SETLK 37 // without _GNU_SOURCE
#endif
#define PB_MAX_LANES 16u
#define PB_UNKNOWN UINT64_MAX
#define PB_TABLE 16384u

typedef struct PbHead { char magic[8]; uint32_t units, dirs, sets, lanes, args, strings, pad[2]; } PbHead;
typedef struct PbUnit { uint32_t src, obj, dep, hash, nhash, dir, set, weight; } PbUnit; // strings by offset
typedef struct PbRange { uint32_t first, count; } PbRange;
typedef struct PbLaneStamp
{
    _Alignas(64) uint64_t start_ns, first_ns, last_obj_ns, end_ns, fresh_ns;
    uint32_t units, fresh, steals, cpu;
} PbLaneStamp;
typedef struct PbStamps { uint64_t main_ns, plan_ns, threads_ns, done_ns; uint32_t lanes; PbLaneStamp lane[PB_MAX_LANES]; } PbStamps;
typedef struct PbPath { uint32_t id, len; uint32_t hash; char text[]; } PbPath;
// What the engine has mapped, for reuse=1: see pb_hook_munmap.
#define PB_REGIONS 64u
typedef struct PbRegion
{
    uint8_t* base;
    size_t size;
    uint32_t nth;  // among the lane's regions of this size
    bool used;
    bool again;    // it was an earlier engine's
    bool files;    // a file was mapped over a part of it
    bool ready;    // its known pages can be written
} PbRegion;

typedef struct PbLane
{
    _Alignas(128) _Atomic uint64_t range; // its units in the order: first << 32 | end
    _Alignas(64) WfEngine* eng;
    bool has_engine;
    uint32_t set;
    uint64_t birth;    // the last number given when the engine started
    int64_t born_ns;   // the file system's time then
    uint32_t id;
    uint32_t log_used, dep_used, listed, finished_count;
    int log_fd, list_fd, deps_fd;
    uint32_t finished[64]; // units whose lines in the log are written or buffered, but not yet in the list
    int32_t* ids;
    char* arena;
    uint32_t arena_used;
    char log[1u << 16];
    char dep[1u << 16];
    char text[1u << 16];
    PbRegion region[PB_REGIONS];
    uint32_t region_count;
} PbLane;

static bool pb_threads; // there is a libc, and with it thread-local memory
static _Thread_local PbLane* pb_self;

static struct
{
    const PbHead* head;
    const PbUnit* units;
    const uint32_t* dirs;
    const PbRange* sets;
    const uint32_t* args;
    const uint32_t* order;
    const PbRange* shares;
    const char* strings;
    WfCli* cli;
    _Atomic uint64_t* dir_number;
    int32_t* obj_id;
    int32_t* src_id;
    PbPath** fresh_paths; // under the mutex
    _Atomic uint64_t number; // the last one given to a change
    _Atomic uint32_t next;   // queue mode
    int log_fd, deps_fd, list_fd, clock_fd, trace_fd, rank_fd;
    uint64_t t0_ns;
    pthread_mutex_t mutex; // path ids, in the order of .ninja_deps
    int32_t next_id;
    _Atomic(PbPath*) table[PB_TABLE];
    PbLane* lanes;
    PbStamps* stamps;
    uint32_t lane_count;
    // settings
    uint32_t pin, queue, fresh, deps, giveback, log_batch, steal_min, list_batch, run_min, run_max, logs, table_first, own_files, own_cred, own_logs, reuse, touch;
    struct iovec* ready; // prefault=FILE: which pages of which region an engine writes anyway
    struct { size_t size; uint32_t nth, first, count; } known[64];
    uint32_t known_count;
    int learn_fd, pagemap_fd;
    _Atomic bool failed;
} pb;

static uint64_t pb_now(void)
{
    struct timespec t = { 0 };
    (void)wf_sys_call3(SYS_clock_gettime, CLOCK_MONOTONIC, (long)&t, 0);
    return (uint64_t)t.tv_sec * UINT64_C(1000000000) + (uint64_t)t.tv_nsec;
}

__attribute__((noreturn, noinline, cold)) static void pb_die(const char* what, const char* name)
{
    fprintf(stderr, "probe: %s %s\n", what, name != NULL ? name : "");
    _exit(3);
}

static void* pb_map(size_t bytes)
{
    void* const p = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (p == MAP_FAILED)
    {
        pb_die("no memory", NULL);
    }
    return p;
}

static const char* pb_text(uint32_t offset) { return pb.strings + offset; }

static void pb_write(int fd, const char* data, uint32_t size)
{
    if (size != 0u && wf_sys_write_raw(fd, data, size) != (long)size)
    {
        pb_die("cannot write a log", NULL);
    }
}

// Decimal digits of v, returns the end.
static char* pb_put_u64(char* at, uint64_t v)
{
    char digits[20];
    uint32_t n = 0u;
    do
    {
        digits[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v != 0u);
    while (n != 0u)
    {
        *at++ = digits[--n];
    }
    return at;
}

static char* pb_put(char* at, const char* s)
{
    const size_t n = strlen(s);
    memcpy(at, s, n);
    return at + n;
}

// As Ninja's MakeDirs: is the directory there, and if not, are its parents, then make it.
static bool pb_make_dirs(char* path)
{
    struct stat st;
    bool made = false;
    if (stat(path, &st) != 0)
    {
        char* const slash = strrchr(path, '/');
        if (slash != NULL && slash != path)
        {
            *slash = '\0';
            (void)pb_make_dirs(path);
            *slash = '/';
        }
        const long r = wf_sys_call3(SYS_mkdir, (long)path, 0777, 0);
        if (r != 0 && r != -EEXIST)
        {
            pb_die("cannot make", path);
        }
        made = r == 0;
    }
    return made;
}

// The directory's number, given when it is made or first found after the start.
static uint64_t pb_directory(uint32_t d)
{
    char path[1024];
    (void)wf_str_put(path, sizeof(path), 0u, pb_text(pb.dirs[d]), (uint32_t)strlen(pb_text(pb.dirs[d])));
    (void)pb_make_dirs(path);
    uint64_t known = atomic_load_explicit(&pb.dir_number[d], memory_order_acquire);
    if (known == PB_UNKNOWN)
    {
        const uint64_t mine = atomic_fetch_add_explicit(&pb.number, 1u, memory_order_acq_rel) + 1u;
        if (atomic_compare_exchange_strong(&pb.dir_number[d], &known, mine))
        {
            known = mine;
        }
    }
    return known;
}

// The file system's clock, as Ninja asks it: write to a file, then look at its time.
static int64_t pb_file_time(void)
{
    struct stat st;
    if (wf_sys_call6(SYS_pwrite64, pb.clock_fd, (long)"x", 1, 0, 0, 0) != 1 || fstat(pb.clock_fd, &st) != 0)
    {
        pb_die("cannot ask the file system's clock", NULL);
    }
    return (int64_t)st.st_mtim.tv_sec * INT64_C(1000000000) + st.st_mtim.tv_nsec;
}

// The engine's own mmap, munmap and madvise end here (make_probe.py). Without reuse=1 and prefault=FILE they go straight to the
// kernel.
//
// reuse=1: what an engine gives back stays with the lane, and its used pages are zeroed. The lane's next engine gets it instead
// of new memory. It can't tell the difference: anonymous memory begins as zeroes either way. But nothing is unmapped, which
// would interrupt all cores that run a lane, and nothing faults again.
//
// prefault=FILE: the first engine of a lane gets the pages that engines use (learn=FILE found them) in one call, ready to be
// written. If it reads such a page before it writes it, the kernel maps its shared page of zeroes first and has to replace it
// at the first write, and that interrupts all cores, too.
static long pb_raw_mmap(void* addr, size_t n, int prot, int flags, int fd, long off)
{
    return wf_sys_call6(SYS_mmap, (long)addr, (long)n, prot, flags, fd, off);
}

static PbRegion* pb_region_at(PbLane* l, const void* addr)
{
    PbRegion* found = NULL;
    for (uint32_t i = 0u; i < l->region_count && found == NULL; i += 1u)
    {
        PbRegion* const r = &l->region[i];
        found = r->size != 0u && (const uint8_t*)addr >= r->base && (const uint8_t*)addr < r->base + r->size ? r : NULL;
    }
    return found;
}

// touch=1: one store a page. That takes only the region's own lock, so nobody waits. touch=0: by the kernel, 32 pages a call,
// since the whole address space is locked during one and other lanes can't map anything.
static void pb_region_ready(PbRegion* r)
{
    r->ready = true;
    for (uint32_t k = 0u; k < pb.known_count; k += 1u)
    {
        const bool same = pb.known[k].size == r->size && pb.known[k].nth == r->nth;
        for (uint32_t i = 0u; same && i < pb.known[k].count; i += 1u)
        {
            uint8_t* const base = r->base + (uintptr_t)pb.ready[pb.known[k].first + i].iov_base;
            const size_t len = pb.ready[pb.known[k].first + i].iov_len;
            for (size_t at = 0u; at < len; at += pb.touch != 0u ? 4096u : 131072u)
            {
                if (pb.touch != 0u)
                {
                    __asm__ volatile("lock orb $0, %0" : "+m"(*(base + at))); // a compiler makes a read of fetch_or(0)
                }
                else
                {
                    (void)wf_sys_call3(SYS_madvise, (long)(base + at), (long)(len - at < 131072u ? len - at : 131072u), BUSTER_WF_MADV_POPULATE_WRITE);
                }
            }
        }
    }
}

static void pb_regions_ready(PbLane* l)
{
    for (uint32_t i = 0u; pb.known_count != 0u && i < l->region_count; i += 1u)
    {
        if (!l->region[i].ready && l->region[i].size != 0u)
        {
            pb_region_ready(&l->region[i]);
        }
    }
}

void* pb_hook_mmap(void* addr, size_t n, int prot, int flags, int fd, off_t off)
{
    PbLane* const l = pb_threads ? pb_self : NULL;
    const size_t size = (n + 4095u) & ~(size_t)4095u;
    const bool plain = l != NULL && addr == NULL && fd == -1 && prot == (PROT_READ | PROT_WRITE) && (flags & MAP_ANONYMOUS) != 0;
    PbRegion* taken = NULL;
    uint32_t nth = 0u;
    for (uint32_t i = 0u; plain && i < l->region_count && taken == NULL; i += 1u)
    {
        PbRegion* const r = &l->region[i];
        nth += r->size == size;
        taken = r->size == size && !r->used ? r : NULL;
    }
    long result;
    if (taken != NULL)
    {
        taken->used = true;
        taken->again = true;
        result = (long)taken->base;
    }
    else
    {
        result = pb_raw_mmap(addr, n, prot, flags, fd, off);
        if (plain && result > 0 && l->region_count < PB_REGIONS)
        {
            PbRegion* const r = &l->region[l->region_count++];
            *r = (PbRegion){ .base = (uint8_t*)result, .size = size, .nth = nth, .used = true };
        }
        else if (l != NULL && addr != NULL && fd >= 0)
        {
            PbRegion* const r = pb_region_at(l, addr);
            if (r != NULL)
            {
                r->files = true;
            }
        }
    }
    return result < 0 && result > -4096 ? MAP_FAILED : (void*)result;
}

// The runs of pages in the region that have been written, a few hundred at a time: count and *AT for the next call.
static uint32_t pb_region_used(const PbRegion* r, uint64_t* at, struct page_region* runs, uint32_t room)
{
    struct pm_scan_arg a = { .size = sizeof(a), .start = (uint64_t)(uintptr_t)r->base + *at, .end = (uint64_t)(uintptr_t)r->base + r->size,
                             .vec = (uint64_t)(uintptr_t)runs, .vec_len = room, .category_mask = PAGE_IS_PRESENT | PAGE_IS_PFNZERO,
                             .category_inverted = PAGE_IS_PFNZERO, .return_mask = PAGE_IS_PRESENT };
    const long n = *at >= r->size ? 0 : wf_sys_call3(SYS_ioctl, pb.pagemap_fd, PAGEMAP_SCAN, (long)&a);
    if (n < 0)
    {
        pb_die("PAGEMAP_SCAN", NULL);
    }
    *at = n == 0 && a.walk_end == 0u ? r->size : a.walk_end - (uint64_t)(uintptr_t)r->base;
    return (uint32_t)n;
}

int pb_hook_munmap(void* addr, size_t n)
{
    PbLane* const l = pb_threads ? pb_self : NULL;
    PbRegion* const r = l != NULL && l->region_count != 0u ? pb_region_at(l, addr) : NULL;
    long result = 0;
    if (pb.reuse != 0u && r != NULL && r->base == (uint8_t*)addr && r->size == ((n + 4095u) & ~(size_t)4095u) && r->used && !r->files)
    {
        struct page_region runs[256];
        for (uint64_t at = 0u; at < r->size;)
        {
            const uint32_t count = pb_region_used(r, &at, runs, 256u);
            for (uint32_t i = 0u; i < count; i += 1u)
            {
                memset((void*)(uintptr_t)runs[i].start, 0, (size_t)(runs[i].end - runs[i].start));
            }
        }
        r->used = false;
    }
    else
    {
        result = wf_sys_call3(SYS_munmap, (long)addr, (long)n, 0);
        if (r != NULL)
        {
            r->size = 0u;
        }
    }
    return result == 0 ? 0 : -1;
}

int pb_hook_madvise(void* addr, size_t n, int advice)
{
    PbLane* const l = pb_threads ? pb_self : NULL;
    PbRegion* const r = l != NULL && (advice == MADV_HUGEPAGE || advice == MADV_NOHUGEPAGE) ? pb_region_at(l, addr) : NULL;
    const bool done = (r != NULL && r->again) || wf_sys_call3(SYS_madvise, (long)addr, (long)n, advice) == 0;
    if (r != NULL && !r->ready && pb.known_count != 0u)
    {
        pb_region_ready(r); // after the advice on the size of its pages
    }
    return done ? 0 : -1;
}

// learn=FILE: which pages of each region at least half of the lanes have used, as "size nth first count".
static void pb_learn(void)
{
    static uint8_t votes[1u << 17];
    for (uint32_t i = 0u; i < pb.lanes[0].region_count; i += 1u)
    {
        const PbRegion* const model = &pb.lanes[0].region[i];
        const uint32_t pages = (uint32_t)(model->size >> 12);
        if (pages == 0u || pages > sizeof(votes))
        {
            continue;
        }
        memset(votes, 0, pages);
        for (uint32_t k = 0u; k < pb.lane_count; k += 1u)
        {
            for (uint32_t j = 0u; j < pb.lanes[k].region_count; j += 1u)
            {
                const PbRegion* const r = &pb.lanes[k].region[j];
                struct page_region runs[256];
                for (uint64_t at = 0u; r->size == model->size && r->nth == model->nth && !r->files && at < r->size;)
                {
                    const uint32_t count = pb_region_used(r, &at, runs, 256u);
                    for (uint32_t i = 0u; i < count; i += 1u)
                    {
                        for (uint64_t p = runs[i].start; p < runs[i].end; p += 4096u)
                        {
                            votes[(p - (uint64_t)(uintptr_t)r->base) >> 12] += 1u;
                        }
                    }
                }
            }
        }
        for (uint32_t p = 0u; p < pages; p += 1u)
        {
            const uint32_t begin = p;
            while (p < pages && votes[p] * 2u >= pb.lane_count)
            {
                p += 1u;
            }
            if (p != begin)
            {
                char line[96];
                char* at = pb_put_u64(line, model->size);
                *at++ = ' ';
                at = pb_put_u64(at, model->nth);
                *at++ = ' ';
                at = pb_put_u64(at, begin);
                *at++ = ' ';
                at = pb_put_u64(at, p - begin);
                *at++ = '\n';
                pb_write(pb.learn_fd, line, (uint32_t)(at - line));
            }
        }
    }
}

static uint32_t pb_number(const char* s);
static int pb_open(const char* path, int flags);

static void pb_known(const char* path)
{
    static char text[1u << 16];
    static struct iovec ranges[4096];
    const int fd = pb_open(path, O_RDONLY);
    const long got = wf_sys_read_raw(fd, text, sizeof(text) - 1u);
    (void)close(fd);
    uint32_t used = 0u;
    pb.ready = ranges;
    for (const char* at = text; got > 0 && at < text + got && used < 4096u; at += 1)
    {
        size_t v[4];
        for (uint32_t i = 0u; i < 4u; i += 1u)
        {
            v[i] = pb_number(at);
            at += strcspn(at, " \n") + (i < 3u);
        }
        uint32_t k = pb.known_count;
        if (k == 0u || pb.known[k - 1u].size != v[0] || pb.known[k - 1u].nth != v[1])
        {
            if (k == 64u)
            {
                pb_die("too many regions", path);
            }
            pb.known[k].size = v[0];
            pb.known[k].nth = (uint32_t)v[1];
            pb.known[k].first = used;
            pb.known[k].count = 0u;
            k = ++pb.known_count;
        }
        if (pb.known[k - 1u].count == 1024u)
        {
            pb_die("too many ranges", path);
        }
        pb.known[k - 1u].count += 1u;
        ranges[used].iov_base = (void*)(uintptr_t)(v[2] * 4096u);
        ranges[used++].iov_len = v[3] * 4096u;
    }
}

static void pb_engine_settings(PbLane* l, uint32_t set)
{
    WfEngine* const eng = l->eng;
    eng->elf_direct_data = true;
    wf_cli_apply(&pb.cli[set], eng);
    eng->hdr_compose = true;
    eng->batch_mode = true;
    eng->batch_large = pb.head->units / pb.lane_count >= BUSTER_WF_BATCH_MIN_UNITS;
    eng->pre_pool_off = false;
    l->set = set;
}

static void pb_engine_close_files(WfEngine* eng)
{
    for (uint32_t d = 0u; eng->pp_sys_dirs_inited && d < eng->inc_dir_count; d += 1u)
    {
        if (eng->inc_dir_fds[d] >= 0)
        {
            (void)close(eng->inc_dir_fds[d]);
            eng->inc_dir_fds[d] = -1;
        }
    }
    eng->pp_sys_dirs_inited = false;
    for (uint32_t i = 0u; i < 8u; i += 1u)
    {
        if (eng->src_dir_fd[i] > 0)
        {
            (void)close(eng->src_dir_fd[i]);
            eng->src_dir_fd[i] = 0;
        }
        if (eng->out_dir_fd[i] > 0)
        {
            (void)close(eng->out_dir_fd[i]);
            eng->out_dir_fd[i] = 0;
        }
    }
    for (uint32_t i = 0u; i < BUSTER_WF_CUR_DIR_SLOTS; i += 1u)
    {
        if (eng->cur_dir_blooms[i].state != 0u && eng->cur_dir_blooms[i].dfd >= 0)
        {
            (void)close(eng->cur_dir_blooms[i].dfd);
        }
    }
}

// Two huge pages' worth, aligned: the engine's own structure, which is under one, always on small pages as in buster-cc.
static WfEngine* pb_engine_memory(void)
{
    uint8_t* const raw = (uint8_t*)pb_map(2u * BUSTER_WF_HUGE_PAGE);
    uint8_t* const at = (uint8_t*)(((uintptr_t)raw + BUSTER_WF_HUGE_PAGE - 1u) & ~(uintptr_t)(BUSTER_WF_HUGE_PAGE - 1u));
    (void)wf_sys_madvise(at, BUSTER_WF_HUGE_PAGE, MADV_NOHUGEPAGE);
    return (WfEngine*)(void*)at;
}

// A new engine: everything the old one kept is gone.
static void pb_engine_new(PbLane* l, uint32_t set)
{
    if (l->has_engine && pb.fresh == 3u)
    {
        pb_engine_close_files(l->eng); // diagnostic: the old engine's memory stays mapped, so that nothing is unmapped
        l->eng = pb_engine_memory();
        l->has_engine = false;
    }
    if (l->has_engine)
    {
        wf_engine_destroy(l->eng);
    }
    l->birth = atomic_load_explicit(&pb.number, memory_order_acquire);
    l->born_ns = pb_file_time();
    if (!wf_engine_init_ex(l->eng, BUSTER_WF_SLAB_BYTES, BUSTER_WF_INIT_BATCH | (l->has_engine ? 0u : BUSTER_WF_INIT_ALREADY_ZERO)))
    {
        pb_die("cannot start an engine", NULL);
    }
    l->has_engine = true;
    pb_engine_settings(l, set);
}

// The same engine without anything it knows about files: descriptors, listings, header text, where names were found, recorded
// headers and preambles. Predefined macros and the tables' memory stay. Diagnostic only (fresh=cheap).
static void pb_engine_forget_files(PbLane* l, uint32_t set)
{
    WfEngine* const eng = l->eng;
    wf_engine_reset_warm(eng);
    l->birth = atomic_load_explicit(&pb.number, memory_order_acquire);
    l->born_ns = pb_file_time();
    pb_engine_close_files(eng);
    memset(eng->cur_dir_blooms, 0, (size_t)BUSTER_WF_CUR_DIR_SLOTS * sizeof(WfCurDirBloom));
    eng->cur_dir_has_dotdot = false;
    eng->vfs_count = 0u;
    eng->vfs_used = eng->vfs_floor;
    memset(eng->vfs_ht, 0, (size_t)BUSTER_WF_VFS_HT_SIZE * sizeof(uint16_t));
    memset(eng->vfs_ino_ht, 0, (size_t)BUSTER_WF_VFS_HT_SIZE * sizeof(uint16_t));
    wf_hdr_pool_reset_cold(eng);
    wf_pre_pool_clear_cold(eng->pre_pool);
    eng->last_pre_ent = NULL;
    pb_engine_settings(l, set);
}

// .ninja_deps: a path's record gives it the next id. Called with the mutex held.
static int32_t pb_path_record(PbLane* l, const char* text, uint32_t len)
{
    const int32_t id = pb.next_id++;
    const uint32_t pad = (4u - (len & 3u)) & 3u;
    const uint32_t size = len + pad + 4u;
    const uint32_t check = ~(uint32_t)id;
    if (l->dep_used + size + 4u > sizeof(l->dep))
    {
        pb_write(l->deps_fd, l->dep, l->dep_used);
        l->dep_used = 0u;
    }
    char* const at = l->dep + l->dep_used;
    memcpy(at, &size, 4u);
    memcpy(at + 4u, text, len);
    memset(at + 4u + len, 0, pad);
    memcpy(at + 4u + len + pad, &check, 4u);
    l->dep_used += size + 4u;
    return id;
}

static PbPath* pb_find(const char* text, uint32_t len, uint32_t hash, uint32_t* slot_out)
{
    PbPath* found = NULL;
    uint32_t slot = hash & (PB_TABLE - 1u);
    for (;; slot = (slot + 1u) & (PB_TABLE - 1u))
    {
        PbPath* const p = atomic_load_explicit(&pb.table[slot], memory_order_acquire);
        if (p == NULL || (p->hash == hash && p->len == len && memcmp(p->text, text, len) == 0))
        {
            found = p;
            break;
        }
    }
    *slot_out = slot;
    return found;
}

// A path gets one id, whatever it is: Ninja refuses a log that gives it two, and a source can be another unit's header
// (musl's malloc/calloc.c). Called with the mutex held, for a path that the table doesn't have. It isn't shown to the other
// lanes yet, because its record has to be in the file first.
static PbPath* pb_path_new(PbLane* l, const char* text, uint32_t len, uint32_t hash)
{
    PbPath* const p = (PbPath*)(void*)(l->arena + l->arena_used);
    l->arena_used += (uint32_t)((sizeof(PbPath) + len + 1u + 7u) & ~(size_t)7u);
    p->len = len;
    p->hash = hash;
    memcpy(p->text, text, len);
    p->text[len] = '\0';
    p->id = (uint32_t)pb_path_record(l, text, len);
    return p;
}

static void pb_path_show(PbPath* p)
{
    uint32_t slot = 0u;
    (void)pb_find(p->text, p->len, p->hash, &slot);
    atomic_store_explicit(&pb.table[slot], p, memory_order_release);
}

static int32_t pb_path_id(PbLane* l, const char* text, uint32_t len)
{
    const uint32_t hash = wf_cli_dep_hash(text, len);
    uint32_t slot = 0u;
    PbPath* p = pb_find(text, len, hash, &slot);
    if (p == NULL)
    {
        (void)pthread_mutex_lock(&pb.mutex);
        p = pb_find(text, len, hash, &slot);
        if (p == NULL)
        {
            p = pb_path_new(l, text, len, hash);
            pb_write(l->deps_fd, l->dep, l->dep_used);
            l->dep_used = 0u;
            pb_path_show(p);
        }
        (void)pthread_mutex_unlock(&pb.mutex);
    }
    return (int32_t)p->id;
}

// Ids for the objects and sources of a lane's units, in one write. A unit that has them already, from the lane it was taken
// from, keeps them.
static void pb_unit_ids(PbLane* l, uint32_t first, uint32_t end)
{
    (void)pthread_mutex_lock(&pb.mutex);
    uint32_t made = 0u;
    for (uint32_t i = first; i < end; i += 1u)
    {
        const uint32_t u = pb.order[i];
        if (__atomic_load_n(&pb.obj_id[u], __ATOMIC_ACQUIRE) < 0)
        {
            const char* const obj = pb_text(pb.units[u].obj);
            const char* const src = pb_text(pb.units[u].src);
            const uint32_t len = (uint32_t)strlen(src);
            const uint32_t hash = wf_cli_dep_hash(src, len);
            uint32_t slot = 0u;
            const PbPath* known = pb_find(src, len, hash, &slot);
            if (known == NULL)
            {
                pb.fresh_paths[made] = pb_path_new(l, src, len, hash);
                known = pb.fresh_paths[made++];
            }
            pb.src_id[u] = (int32_t)known->id;
            __atomic_store_n(&pb.obj_id[u], pb_path_record(l, obj, (uint32_t)strlen(obj)), __ATOMIC_RELEASE);
        }
    }
    pb_write(l->deps_fd, l->dep, l->dep_used);
    l->dep_used = 0u;
    for (uint32_t i = 0u; i < made; i += 1u)
    {
        pb_path_show(pb.fresh_paths[i]);
    }
    (void)pthread_mutex_unlock(&pb.mutex);
}

// "a/./b" and "a/../b" as Ninja's CanonicalizePath leaves them. In place, returns the length.
static uint32_t pb_canonical(char* path, uint32_t len)
{
    bool plain = path[0] != '.';
    for (uint32_t i = 0u; i + 1u < len && plain; i += 63u)
    {
        const uint32_t n = len - i < 64u ? len - i : 64u;
        const __m512i v = _mm512_maskz_loadu_epi8(_cvtu64_mask64(n == 64u ? ~UINT64_C(0) : (UINT64_C(1) << n) - 1u), path + i);
        const uint64_t slash = _cvtmask64_u64(_mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('/')));
        const uint64_t dot = _cvtmask64_u64(_mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('.')));
        plain = (slash & ((slash | dot) >> 1)) == 0u;
    }
    if (!plain)
    {
        uint32_t starts[128];
        uint32_t depth = 0u, out = 0u, i = 0u;
        if (path[0] == '/')
        {
            out = 1u;
            i = 1u;
        }
        while (i < len)
        {
            uint32_t e = i;
            while (e < len && path[e] != '/')
            {
                e += 1u;
            }
            const uint32_t n = e - i;
            if (n == 0u || (n == 1u && path[i] == '.'))
            {
            }
            else if (n == 2u && path[i] == '.' && path[i + 1u] == '.' && depth > 0u)
            {
                depth -= 1u;
                out = starts[depth];
            }
            else
            {
                if (depth == 128u)
                {
                    pb_die("path too deep", path);
                }
                starts[depth++] = out;
                memmove(path + out, path + i, n);
                out += n;
                if (e < len)
                {
                    path[out++] = '/';
                }
            }
            i = e + 1u;
        }
        while (out > 1u && path[out - 1u] == '/')
        {
            out -= 1u;
        }
        len = out;
    }
    return len;
}

// Reads the depfile back, parses it as Ninja does, removes it and records it.
static void pb_record_deps(PbLane* l, uint32_t u)
{
    const PbUnit* const unit = &pb.units[u];
    const char* const path = pb_text(unit->dep);
    const int fd = open(path, O_RDONLY | O_CLOEXEC);
    const long got = fd >= 0 ? wf_sys_read_raw(fd, l->text, sizeof(l->text) - 65u) : -1;
    if (got <= 0 || got == (long)sizeof(l->text) - 65)
    {
        pb_die("cannot read the depfile", path);
    }
    memset(l->text + got, '\n', 64u);
    (void)close(fd);
    if (__atomic_load_n(&pb.obj_id[u], __ATOMIC_ACQUIRE) < 0)
    {
        pb_die("a unit without an id", path);
    }
    uint32_t count = 0u;
    const char* at = l->text;
    const char* const end = l->text + got;
    bool target = true;
    char name[4096];
    while (at < end)
    {
        uint32_t n = 0u;
        while (at < end && (*at == ' ' || *at == '\n' || (*at == '\\' && at + 1 < end && at[1] == '\n')))
        {
            at += *at == '\\' ? 2 : 1;
        }
        for (;;)
        {
            // 64 bytes at a time up to the next byte that needs a look. The text's buffer is longer than its text.
            const __m512i v = _mm512_loadu_si512(at);
            const uint64_t stop = _cvtmask64_u64(_mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8(' ')) | _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('\n')) |
                                                 _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('\\')) | _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('$')));
            const uint32_t run = (uint32_t)_tzcnt_u64(stop);
            if (n + 64u > sizeof(name))
            {
                pb_die("a name in a depfile is too long", path);
            }
            _mm512_storeu_si512(name + n, v);
            n += run;
            at += run;
            if (run != 64u)
            {
                break;
            }
        }
        while (at < end && *at != ' ' && *at != '\n')
        {
            if (*at == '\\' && at + 1 < end && (at[1] == ' ' || at[1] == '#'))
            {
                at += 1;
            }
            else if (*at == '\\' && at + 1 < end && at[1] == '\n')
            {
                break;
            }
            else if (*at == '$' && at + 1 < end && at[1] == '$')
            {
                at += 1;
            }
            name[n++] = *at++;
        }
        if (n != 0u && target)
        {
            target = name[n - 1u] != ':';
        }
        else if (n != 0u)
        {
            const char* const src = pb_text(unit->src);
            if (count == 0u && strlen(src) == n && memcmp(src, name, n) == 0)
            {
                l->ids[count++] = pb.src_id[u];
            }
            else
            {
                n = pb_canonical(name, n);
                l->ids[count++] = pb_path_id(l, name, n);
            }
        }
    }
    if (unlink(path) != 0)
    {
        pb_die("cannot remove the depfile", path);
    }
    struct stat st;
    if (stat(pb_text(unit->obj), &st) != 0)
    {
        pb_die("no object", pb_text(unit->obj));
    }
    const uint64_t mtime = (uint64_t)((int64_t)st.st_mtim.tv_sec * INT64_C(1000000000) + st.st_mtim.tv_nsec);
    uint32_t* const r = (uint32_t*)(void*)l->dep;
    r[0] = (4u * (3u + count)) | UINT32_C(0x80000000);
    r[1] = (uint32_t)pb.obj_id[u];
    r[2] = (uint32_t)mtime;
    r[3] = (uint32_t)(mtime >> 32);
    memcpy(&r[4], l->ids, (size_t)count * 4u);
    pb_write(l->deps_fd, l->dep, 4u * (4u + count));
}

static void pb_log_mark(PbLane* l, uint32_t u)
{
    char* at = l->log + l->log_used;
    at = pb_put(at, "1\t0\t-9223372036854775808\t");
    at = pb_put(at, pb_text(pb.units[u].obj));
    *at++ = '\t';
    at = pb_put(at, pb_text(pb.units[u].nhash));
    *at++ = '\n';
    l->log_used = (uint32_t)(at - l->log);
}

static void pb_log_real(PbLane* l, uint32_t u, uint64_t start_ns, uint64_t end_ns)
{
    char* at = l->log + l->log_used;
    at = pb_put_u64(at, (start_ns - pb.t0_ns) / 1000000u);
    *at++ = '\t';
    at = pb_put_u64(at, (end_ns - pb.t0_ns) / 1000000u);
    *at++ = '\t';
    at = pb_put_u64(at, (uint64_t)l->born_ns);
    *at++ = '\t';
    at = pb_put(at, pb_text(pb.units[u].obj));
    *at++ = '\t';
    at = pb_put(at, pb_text(pb.units[u].hash));
    *at++ = '\n';
    l->log_used = (uint32_t)(at - l->log);
}

// The list of unfinished outputs in .buster_lock: a lane notes its next units together, and in the same call which of the
// earlier ones have ended. Their lines are in the log by then.
static void pb_note_list(PbLane* l, uint32_t at, uint32_t end)
{
    char buffer[8192];
    uint32_t used = 0u;
    for (uint32_t i = 0u; i < l->finished_count; i += 1u)
    {
        char number[24];
        char* const last = pb_put_u64(number, l->finished[i]);
        used = wf_str_put(buffer, sizeof(buffer), used, "-", 1u);
        used = wf_str_put(buffer, sizeof(buffer), used, number, (uint32_t)(last - number));
        used = wf_str_put(buffer, sizeof(buffer), used, "\n", 1u);
    }
    l->finished_count = 0u;
    for (uint32_t i = at; i < end && i < at + pb.list_batch; i += 1u)
    {
        used = wf_str_put(buffer, sizeof(buffer), used, "+", 1u);
        const char* const obj = pb_text(pb.units[pb.order[i]].obj);
        used = wf_str_put(buffer, sizeof(buffer), used, obj, (uint32_t)strlen(obj));
        used = wf_str_put(buffer, sizeof(buffer), used, "\n", 1u);
    }
    pb_write(l->list_fd, buffer, used);
}

// The next unit of a lane: from its own share, else half of what the fullest other lane has left, or from the queue.
static bool pb_take(PbLane* l, uint32_t* at, uint32_t* left)
{
    bool taken = false;
    for (;;)
    {
        uint64_t r = atomic_load_explicit(&l->range, memory_order_acquire);
        while ((uint32_t)(r >> 32) < (uint32_t)r && !taken)
        {
            if (atomic_compare_exchange_weak(&l->range, &r, r + (UINT64_C(1) << 32)))
            {
                *at = (uint32_t)(r >> 32);
                *left = (uint32_t)r - *at;
                taken = true;
            }
        }
        if (taken)
        {
            break;
        }
        uint32_t first = 0u, end = 0u;
        if (pb.queue != 0u)
        {
            uint32_t next = atomic_load_explicit(&pb.next, memory_order_relaxed);
            while (next < pb.head->units && end == 0u)
            {
                const uint32_t rest = pb.head->units - next;
                uint32_t run = rest / (2u * pb.lane_count);
                run = run > pb.run_max ? pb.run_max : run;
                run = run < pb.run_min ? pb.run_min : run;
                run = run > rest ? rest : run;
                if (atomic_compare_exchange_weak(&pb.next, &next, next + run))
                {
                    first = next;
                    end = next + run;
                }
            }
        }
        else
        {
            bool again = true;
            while (again && end == 0u)
            {
                again = false;
                uint32_t best = 0u, best_left = 0u;
                for (uint32_t v = 0u; v < pb.lane_count; v += 1u)
                {
                    const uint64_t o = atomic_load_explicit(&pb.lanes[v].range, memory_order_relaxed);
                    const uint32_t n = (uint32_t)(o >> 32) < (uint32_t)o ? (uint32_t)o - (uint32_t)(o >> 32) : 0u;
                    if (n > best_left)
                    {
                        best = v;
                        best_left = n;
                    }
                }
                if (best_left >= pb.steal_min)
                {
                    uint64_t o = atomic_load_explicit(&pb.lanes[best].range, memory_order_acquire);
                    const uint32_t n = (uint32_t)(o >> 32) < (uint32_t)o ? (uint32_t)o - (uint32_t)(o >> 32) : 0u;
                    const uint32_t k = n / 2u;
                    again = true;
                    if (k != 0u && atomic_compare_exchange_strong(&pb.lanes[best].range, &o, o - k))
                    {
                        end = (uint32_t)o;
                        first = end - k;
                        pb.stamps->lane[l->id].steals += 1u;
                    }
                }
            }
        }
        if (end == 0u)
        {
            break;
        }
        if (pb.deps != 0u && pb.logs != 0u)
        {
            pb_unit_ids(l, first, end);
        }
        l->listed = first;
        atomic_store_explicit(&l->range, (uint64_t)first << 32 | end, memory_order_release);
    }
    return taken;
}

static void* pb_lane_main(void* argument)
{
    PbLane* const l = (PbLane*)argument;
    PbLaneStamp* const stamp = &pb.stamps->lane[l->id];
    stamp->start_ns = pb_now();
    pb_self = pb.reuse != 0u || pb.known_count != 0u || pb.learn_fd >= 0 ? l : NULL;
    if (pb.own_files != 0u)
    {
        (void)wf_sys_call3(SYS_unshare, 0x600, 0, 0); // CLONE_FILES | CLONE_FS, diagnostic: a table of descriptors for each lane
    }
    if (pb.own_cred != 0u)
    {
        (void)wf_sys_call3(SYS_prctl, PR_SET_KEEPCAPS, 0, 0); // changes nothing, but gives the thread its own struct cred
    }
    l->log_fd = pb.log_fd;
    l->list_fd = pb.list_fd;
    l->deps_fd = pb.deps_fd;
    if (pb.own_logs != 0u && pb.logs != 0u)
    {
        l->log_fd = open(".ninja_log", O_WRONLY | O_APPEND | O_CLOEXEC);
        l->list_fd = open(".buster_lock", O_WRONLY | O_APPEND | O_CLOEXEC);
        l->deps_fd = pb.deps != 0u ? open(".ninja_deps", O_WRONLY | O_APPEND | O_CLOEXEC) : -1;
    }
    if (pb.pin != 0u)
    {
        uint64_t mask[16] = { UINT64_C(1) << l->id };
        (void)wf_sys_call3(SYS_sched_setaffinity, 0, sizeof(mask), (long)mask);
    }
    {
        const uint64_t r = atomic_load_explicit(&l->range, memory_order_relaxed);
        l->listed = (uint32_t)(r >> 32);
        if (pb.deps != 0u && pb.logs != 0u && (uint32_t)(r >> 32) < (uint32_t)r)
        {
            pb_unit_ids(l, (uint32_t)(r >> 32), (uint32_t)r);
        }
    }
    uint32_t at = 0u, left = 0u, done = 0u;
    while (!atomic_load_explicit(&pb.failed, memory_order_relaxed) && pb_take(l, &at, &left))
    {
        const uint32_t u = pb.order[at];
        const PbUnit* const unit = &pb.units[u];
        const uint64_t t0 = pb_now();
        const uint64_t need = pb_directory(unit->dir);
        if (pb.logs != 0u)
        {
            const bool note = pb.list_batch != 0u && at >= l->listed;
            pb_log_mark(l, u);
            if (done % pb.log_batch == 0u || note)
            {
                pb_write(l->log_fd, l->log, l->log_used);
                l->log_used = 0u;
            }
            if (note)
            {
                pb_note_list(l, at, at + left);
                l->listed = at + pb.list_batch;
            }
        }
        const bool other_set = l->has_engine && l->set != unit->set;
        const bool stale = l->has_engine && pb.fresh != 0u && l->birth < need;
        if (!l->has_engine || other_set || (stale && pb.fresh != 2u))
        {
            pb_engine_new(l, unit->set);
            stamp->fresh += 1u;
            stamp->fresh_ns += pb_now() - t0;
        }
        else if (stale)
        {
            pb_engine_forget_files(l, unit->set);
            stamp->fresh += 1u;
            stamp->fresh_ns += pb_now() - t0;
        }
        else if (wf_pre_pool_active(l->eng))
        {
            l->eng->deferred_warm_reset = true;
        }
        else
        {
            wf_engine_reset_warm(l->eng);
        }
        pb_regions_ready(l);
        WfEngine* const eng = l->eng;
        const WfCli* const cli = &pb.cli[unit->set];
        eng->batch_rem_plus1 = left;
        const char* const src = pb_text(unit->src);
        const char* const obj = pb_text(unit->obj);
        if (done == 0u)
        {
            stamp->first_ns = pb_now();
        }
        if (!wf_compile_unit_pooled(eng, src, false) ||
            (pb.deps != 0u && !wf_cli_write_depfile_ex(cli, eng, src, obj, pb_text(unit->dep), NULL)) || !wf_write_elf_file(eng, obj))
        {
            wf_cli_report_failure(eng, src, eng->fail_reason, NULL);
            pb_die("cannot compile", src);
        }
        const uint64_t t1 = pb_now();
        stamp->last_obj_ns = t1;
        if (pb.logs != 0u)
        {
            if (pb.deps != 0u)
            {
                pb_record_deps(l, u);
            }
            pb_log_real(l, u, t0, t1);
            l->finished[l->finished_count % 64u] = u;
            l->finished_count += pb.list_batch != 0u && l->finished_count < 64u;
        }
        (void)atomic_fetch_add_explicit(&pb.number, 1u, memory_order_acq_rel);
        done += 1u;
        if (pb.trace_fd >= 0)
        {
            const uint32_t line[4] = { u, l->id, (uint32_t)(t1 - t0), (uint32_t)(pb_now() - t1) };
            pb_write(pb.trace_fd, (const char*)line, sizeof(line));
        }
    }
    if (pb.logs != 0u)
    {
        pb_write(l->log_fd, l->log, l->log_used);
    }
    if (pb.giveback != 0u && l->has_engine)
    {
        wf_engine_destroy(l->eng);
        (void)munmap(l->eng, BUSTER_WF_HUGE_PAGE);
    }
    stamp->units = done;
    stamp->end_ns = pb_now();
    return NULL;
}

static uint32_t pb_number(const char* s)
{
    uint32_t v = 0u;
    for (; *s >= '0' && *s <= '9'; s += 1)
    {
        v = v * 10u + (uint32_t)(*s - '0');
    }
    return v;
}

static int pb_open(const char* path, int flags)
{
    const int fd = open(path, flags | O_CLOEXEC, 0666);
    if (fd < 0)
    {
        pb_die("cannot open", path);
    }
    return fd;
}

static int wf_probe_main(int argc, char** argv)
{
    const uint64_t main_ns = pb_now();
    wf_libc_need(); // threads, and the thread-local buffers of the depfile writer
    pb_threads = true;
    static PbStamps own_stamps;
    pb.stamps = &own_stamps;
    pb.fresh = 1u;
    pb.deps = 1u;
    pb.logs = 1u;
    pb.table_first = 1u;
    pb.log_batch = 1u;
    pb.steal_min = 4u;
    pb.list_batch = 16u;
    pb.own_logs = 1u;
    pb.run_min = 4u;
    pb.run_max = 32u;
    pb.trace_fd = -1;
    pb.rank_fd = -1;
    pb.learn_fd = -1;
    pb.touch = 1u;
    bool report = false;
    uint32_t lanes_wanted = 0u;
    for (int i = 3; i < argc; i += 1)
    {
        const char* const eq = strchr(argv[i], '=');
        const size_t n = eq != NULL ? (size_t)(eq - argv[i]) : 0u;
        const struct { const char* name; uint32_t* value; } keys[] = {
            { "pin", &pb.pin }, { "queue", &pb.queue }, { "fresh", &pb.fresh }, { "deps", &pb.deps }, { "giveback", &pb.giveback },
            { "logbatch", &pb.log_batch }, { "stealmin", &pb.steal_min }, { "list", &pb.list_batch }, { "runmin", &pb.run_min },
            { "runmax", &pb.run_max }, { "logs", &pb.logs }, { "table", &pb.table_first }, { "files", &pb.own_files }, { "cred", &pb.own_cred }, { "ownlogs", &pb.own_logs }, { "reuse", &pb.reuse }, { "touch", &pb.touch }, { "lanes", &lanes_wanted }, { "maplimit", &wf_probe_map_limit },
        };
        bool known = false;
        for (uint32_t k = 0u; k < sizeof(keys) / sizeof(keys[0]); k += 1u)
        {
            if (eq != NULL && strlen(keys[k].name) == n && memcmp(keys[k].name, argv[i], n) == 0)
            {
                *keys[k].value = pb_number(eq + 1);
                known = true;
            }
        }
        if (!known && strcmp(argv[i], "report") == 0)
        {
            known = report = true;
        }
        if (!known && n == 5u && memcmp(argv[i], "trace", 5u) == 0)
        {
            pb.trace_fd = pb_open(eq + 1, O_WRONLY | O_CREAT | O_TRUNC | O_APPEND);
            known = true;
        }
        if (!known && n == 4u && memcmp(argv[i], "rank", 4u) == 0)
        {
            pb.rank_fd = pb_open(eq + 1, O_WRONLY | O_CREAT | O_TRUNC);
            known = true;
        }
        if (!known && n == 5u && memcmp(argv[i], "learn", 5u) == 0)
        {
            pb.learn_fd = pb_open(eq + 1, O_WRONLY | O_CREAT | O_TRUNC);
            known = true;
        }
        if (!known && n == 8u && memcmp(argv[i], "prefault", 8u) == 0)
        {
            pb_known(eq + 1);
            known = true;
        }
        if (!known && n == 6u && memcmp(argv[i], "stamps", 6u) == 0)
        {
            pb.stamps = (PbStamps*)mmap(NULL, sizeof(PbStamps), PROT_READ | PROT_WRITE, MAP_SHARED, (int)pb_number(eq + 1), 0);
            known = pb.stamps != MAP_FAILED;
        }
        if (!known)
        {
            pb_die("unknown setting", argv[i]);
        }
    }
    pb.stamps->main_ns = main_ns;
    pb.t0_ns = main_ns;

    // The plan stands for what buster-ninja knows after it has read build.ninja and the logs.
    static uint8_t plan[4u << 20] __attribute__((aligned(4096)));
    {
        const int fd = pb_open(argv[2], O_RDONLY);
        const long got = wf_sys_read_raw(fd, plan, sizeof(plan));
        (void)close(fd);
        pb.head = (const PbHead*)(const void*)plan;
        if (got < (long)sizeof(PbHead) || got == (long)sizeof(plan) || memcmp(pb.head->magic, "STEP0PL1", 8u) != 0)
        {
            pb_die("no plan", argv[2]);
        }
        const uint8_t* at = plan + sizeof(PbHead);
        pb.units = (const PbUnit*)(const void*)at;
        at += sizeof(PbUnit) * pb.head->units;
        pb.dirs = (const uint32_t*)(const void*)at;
        at += 4u * pb.head->dirs;
        pb.sets = (const PbRange*)(const void*)at;
        at += sizeof(PbRange) * pb.head->sets;
        pb.args = (const uint32_t*)(const void*)at;
        at += 4u * pb.head->args;
        pb.order = (const uint32_t*)(const void*)at;
        at += 4u * pb.head->units;
        pb.shares = (const PbRange*)(const void*)at;
        at += sizeof(PbRange) * pb.head->lanes;
        pb.strings = (const char*)at;
        at += pb.head->strings;
        if (at != plan + got)
        {
            pb_die("a plan of another size", argv[2]);
        }
    }
    pb.lane_count = lanes_wanted != 0u ? lanes_wanted : pb.head->lanes;
    if (pb.lane_count > PB_MAX_LANES || (pb.queue == 0u && pb.lane_count != pb.head->lanes))
    {
        pb_die("a plan for another number of lanes", argv[2]);
    }
    pb.stamps->lanes = pb.lane_count;
    pb.cli = (WfCli*)pb_map(sizeof(WfCli) * pb.head->sets);
    for (uint32_t s = 0u; s < pb.head->sets; s += 1u)
    {
        WfCli* const cli = &pb.cli[s];
        char* args[256];
        int n = 0;
        args[n++] = argv[0];
        for (uint32_t a = 0u; a < pb.sets[s].count && n < 255; a += 1u)
        {
            args[n++] = (char*)(uintptr_t)pb_text(pb.args[pb.sets[s].first + a]);
        }
        args[n] = NULL;
        cli->tool = "buster-cc";
        for (int i = 1; i < n; i += 1)
        {
            wf_cli_take(cli, n, args, &i);
        }
        cli->dep_write = pb.deps != 0u;
        if (cli->error_count != 0u)
        {
            pb_die("options that buster-cc refuses", NULL);
        }
    }

    if (pb.rank_fd >= 0)
    {
        // Diagnostic: the order in which buster-cc's own batch would compile the units, by their first includes (#6333).
        PbLane* const l = (PbLane*)pb_map(sizeof(PbLane));
        l->eng = pb_engine_memory();
        pb.lane_count = 1u;
        pb.clock_fd = pb_open(".ninja_lock", O_RDWR | O_CREAT);
        pb_engine_new(l, 0u);
        char** const files = (char**)pb_map(sizeof(char*) * pb.head->units);
        for (uint32_t u = 0u; u < pb.head->units; u += 1u)
        {
            files[u] = (char*)(uintptr_t)pb_text(pb.units[u].src);
        }
        WfBatchPlan batch;
        const bool grouped = wf_batch_preread_cold(l->eng, pb.head->units, files, &batch);
        for (uint32_t i = 0u; i < pb.head->units; i += 1u)
        {
            char line[16];
            char* at = pb_put_u64(line, grouped ? batch.order[i] : i);
            *at++ = '\n';
            pb_write(pb.rank_fd, line, (uint32_t)(at - line));
        }
        (void)unlink(".ninja_lock");
        _exit(0);
    }

    // One build at a time: the first lock, held to the end. The second one is asked for once.
    pb.log_fd = pb.deps_fd = pb.list_fd = -1;
    pb.clock_fd = pb_open(".ninja_lock", O_RDWR | O_CREAT);
    if (pb.logs != 0u)
    {
        const int lock = pb_open(".buster_lock", O_RDWR | O_CREAT);
        struct flock first = { .l_type = F_WRLCK, .l_whence = SEEK_SET, .l_start = 0, .l_len = 1 };
        struct flock second = { .l_type = F_WRLCK, .l_whence = SEEK_SET, .l_start = 1, .l_len = 1 };
        if (wf_sys_call3(SYS_fcntl, lock, F_OFD_SETLK, (long)&first) != 0 || wf_sys_call3(SYS_fcntl, lock, F_OFD_SETLK, (long)&second) != 0)
        {
            pb_die("another build has the directory", NULL);
        }
        second.l_type = F_UNLCK;
        (void)wf_sys_call3(SYS_fcntl, lock, F_OFD_SETLK, (long)&second);
        pb.list_fd = pb_open(".buster_lock", O_WRONLY | O_APPEND);
        pb_write(pb.list_fd, "buster lock v1\n", 15u);
        pb.log_fd = pb_open(".ninja_log", O_WRONLY | O_CREAT | O_APPEND);
        pb_write(pb.log_fd, "# ninja log v7\n", 15u);
        if (pb.deps != 0u)
        {
            pb.deps_fd = pb_open(".ninja_deps", O_WRONLY | O_CREAT | O_APPEND);
            pb_write(pb.deps_fd, "# ninjadeps\n\4\0\0\0", 16u);
        }
    }
    pb.dir_number = (_Atomic uint64_t*)pb_map(8u * pb.head->dirs + 4096u);
    for (uint32_t d = 0u; d < pb.head->dirs; d += 1u)
    {
        struct stat st;
        atomic_store_explicit(&pb.dir_number[d], stat(pb_text(pb.dirs[d]), &st) == 0 ? 0u : PB_UNKNOWN, memory_order_relaxed);
    }
    pb.obj_id = (int32_t*)pb_map(8u * pb.head->units);
    pb.src_id = pb.obj_id + pb.head->units;
    memset(pb.obj_id, 0xff, 8u * pb.head->units);
    pb.fresh_paths = (PbPath**)pb_map(8u * pb.head->units);
    (void)pthread_mutex_init(&pb.mutex, NULL);
    pb.lanes = (PbLane*)pb_map(sizeof(PbLane) * pb.lane_count);
    for (uint32_t i = 0u; i < pb.lane_count; i += 1u)
    {
        PbLane* const l = &pb.lanes[i];
        l->id = i;
        l->ids = (int32_t*)pb_map(65536u);
        l->arena = (char*)pb_map(4u << 20);
        const PbRange share = pb.queue != 0u ? (PbRange){ 0u, 0u } : pb.shares[i];
        atomic_store_explicit(&l->range, (uint64_t)share.first << 32 | (share.first + share.count), memory_order_relaxed);
        l->eng = pb_engine_memory();
    }
    // The descriptor table is enlarged while there is one thread. Once it is shared, the kernel waits for an RCU grace period
    // whenever it has to grow (expand_fdtable), and eight engines pass 64, 128 and 256 descriptors.
    if (pb.table_first != 0u)
    {
        const long high = wf_sys_call3(SYS_fcntl, pb.clock_fd, F_DUPFD_CLOEXEC, 1000);
        if (high >= 0)
        {
            (void)close((int)high);
        }
    }
    pb.pagemap_fd = pb.reuse != 0u || pb.learn_fd >= 0 ? pb_open("/proc/self/pagemap", O_RDONLY) : -1;
    pb.stamps->plan_ns = pb_now();
    pthread_t threads[PB_MAX_LANES];
    pthread_attr_t attributes;
    (void)pthread_attr_init(&attributes);
    (void)pthread_attr_setstacksize(&attributes, (size_t)64u << 20);
    for (uint32_t i = 1u; i < pb.lane_count; i += 1u)
    {
        if (pthread_create(&threads[i], &attributes, pb_lane_main, &pb.lanes[i]) != 0)
        {
            pb_die("no thread", NULL);
        }
    }
    pb.stamps->threads_ns = pb_now();
    (void)pb_lane_main(&pb.lanes[0]);
    for (uint32_t i = 1u; i < pb.lane_count; i += 1u)
    {
        (void)pthread_join(threads[i], NULL);
    }
    if (pb.logs != 0u)
    {
        (void)wf_sys_ftruncate(pb.list_fd, 15); // nothing is unfinished
    }
    (void)unlink(".ninja_lock");
    pb.stamps->done_ns = pb_now();
    if (pb.learn_fd >= 0)
    {
        pb_learn();
    }
    if (report)
    {
        const PbStamps* const s = pb.stamps;
        fprintf(stderr, "plan %.3f threads %.3f done %.3f ms;", (double)(s->plan_ns - s->main_ns) / 1e6, (double)(s->threads_ns - s->main_ns) / 1e6, (double)(s->done_ns - s->main_ns) / 1e6);
        for (uint32_t i = 0u; i < s->lanes; i += 1u)
        {
            const PbLaneStamp* const t = &s->lane[i];
            fprintf(stderr, " [%u] %.3f..%.3f..%.3f u%u f%u(%.3f) s%u", i, (double)(t->start_ns - s->main_ns) / 1e6, (double)(t->last_obj_ns - s->main_ns) / 1e6,
                    (double)(t->end_ns - s->main_ns) / 1e6, t->units, t->fresh, (double)t->fresh_ns / 1e6, t->steals);
        }
        fprintf(stderr, "\n");
        for (uint32_t i = 0u; pb.learn_fd >= 0 && i < pb.lane_count; i += 1u)
        {
            for (uint32_t k = 0u; k < pb.lanes[i].region_count; k += 1u)
            {
                const PbRegion* const r = &pb.lanes[i].region[k];
                fprintf(stderr, "region %u %lx %zu %u\n", i, (unsigned long)(uintptr_t)r->base, r->size, r->nth);
            }
        }
    }
    _exit(0);
}
