// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Read-only helper for preamble-grouping ceiling test (#5698 follow-up):
//   --dump <list.txt>        : emit exact wf_pre_block_scan canonical key & dir per unit
//   --bench-scan <reps> <list.txt> : measure in-memory wf_pre_block_scan + sort cost (zero extra I/O)
//   --bench-io-scan <reps> <list.txt> : measure open+read+close+wf_pre_block_scan+sort cost
#define BUSTER_WF_ENABLE_TRACE 0
#include <buster/compiler/c_wavefront.c>

typedef struct PreItem
{
    uint32_t orig_idx;
    uint32_t canon_off;
    uint32_t canon_len;
    uint32_t dir_off;
    uint32_t dir_len;
    uint64_t full_hash;
} PreItem;

static uint8_t g_key_arena[4u << 20];
static uint32_t g_key_used;
static uint8_t g_src_arena[8u << 20];
static uint32_t g_src_off[2048];
static uint32_t g_src_len[2048];
static char g_paths[2048][512];
static PreItem g_items[2048];

static int pre_item_cmp(const void* a, const void* b)
{
    const PreItem* const x = (const PreItem*)a;
    const PreItem* const y = (const PreItem*)b;
    const uint32_t m = x->canon_len < y->canon_len ? x->canon_len : y->canon_len;
    int c = m != 0u ? memcmp(g_key_arena + x->canon_off, g_key_arena + y->canon_off, m) : 0;
    if (c == 0)
    {
        if (x->canon_len != y->canon_len)
        {
            c = x->canon_len < y->canon_len ? -1 : 1;
        }
        else
        {
            const uint32_t md = x->dir_len < y->dir_len ? x->dir_len : y->dir_len;
            c = md != 0u ? memcmp(g_key_arena + x->dir_off, g_key_arena + y->dir_off, md) : 0;
            if (c == 0)
            {
                if (x->dir_len != y->dir_len)
                {
                    c = x->dir_len < y->dir_len ? -1 : 1;
                }
                else
                {
                    c = x->orig_idx < y->orig_idx ? -1 : (x->orig_idx > y->orig_idx ? 1 : 0);
                }
            }
        }
    }
    return c;
}

static uint32_t load_list(const char* list_path)
{
    uint32_t n = 0u;
    FILE* const f = fopen(list_path, "r");
    if (f != NULL)
    {
        while (n < 2048u && fgets(g_paths[n], (int)sizeof(g_paths[n]), f) != NULL)
        {
            size_t len = strlen(g_paths[n]);
            while (len > 0u && (g_paths[n][len - 1u] == '\n' || g_paths[n][len - 1u] == '\r'))
            {
                g_paths[n][--len] = '\0';
            }
            if (len > 0u)
            {
                n += 1u;
            }
        }
        fclose(f);
    }
    return n;
}

static uint64_t load_all_sources(uint32_t n)
{
    uint64_t used = 0u;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const int fd = open(g_paths[i], O_RDONLY);
        uint32_t got_tot = 0u;
        g_src_off[i] = (uint32_t)used;
        if (fd >= 0)
        {
            for (;;)
            {
                const ssize_t r = read(fd, g_src_arena + used + got_tot, (size_t)(sizeof(g_src_arena) - used - got_tot - 64u));
                if (r <= 0)
                {
                    break;
                }
                got_tot += (uint32_t)r;
            }
            (void)close(fd);
        }
        g_src_len[i] = got_tot;
        memset(g_src_arena + used + got_tot, 0, 64u);
        used += ((uint64_t)got_tot + 64u + 63u) & ~UINT64_C(63);
    }
    return used;
}

static void scan_and_sort_mem(uint32_t n)
{
    g_key_used = 0u;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        uint8_t canon[BUSTER_WF_PRE_MAX_BLOCK];
        uint32_t blen = 0u;
        bool quoted = false;
        WfPreBounds bounds;
        (void)wf_pre_block_scan(g_src_arena + g_src_off[i], g_src_len[i], canon, &blen, &quoted, &bounds);
        const char* const slash = strrchr(g_paths[i], '/');
        const uint32_t dlen = quoted && slash != NULL ? (uint32_t)(slash - g_paths[i]) : 0u;
        PreItem* const it = &g_items[i];
        it->orig_idx = i;
        it->canon_off = g_key_used;
        it->canon_len = blen;
        if (blen > 0u)
        {
            memcpy(g_key_arena + g_key_used, canon, blen);
            g_key_used += blen;
        }
        it->dir_off = g_key_used;
        it->dir_len = dlen;
        if (dlen > 0u)
        {
            memcpy(g_key_arena + g_key_used, g_paths[i], dlen);
            g_key_used += dlen;
        }
        const uint64_t h = bounds.count > 0u ? (uint64_t)bounds.lines[bounds.count - 1u].hash : 0u;
        const uint64_t dk = dlen == 0u ? 0u : (uint64_t)wf_hash_long((const uint8_t*)g_paths[i], dlen) * UINT64_C(0xc2b2ae3d27d4eb4f) + dlen;
        it->full_hash = h * UINT64_C(0x9e3779b97f4a7c15) ^ dk;
    }
    qsort(g_items, n, sizeof(g_items[0]), pre_item_cmp);
}

int main(int argc, char** argv)
{
    int result = 0;
    // Reference unused static functions from c_wavefront.c
    (void)wf_engine_init;
    (void)wf_engine_init_ex;
    (void)wf_engine_reset_warm;
    (void)wf_compile_unit_pooled;
    (void)wf_write_elf_file;
    (void)wf_pre_pool_report;
    (void)wf_read_source_fd_into_slab_ex;
    (void)wf_load_source_buf_into_slab;
    (void)wf_elf_map_begin_cold;
    (void)wf_elf_map_abort_cold;
    (void)wf_unit_is_unity;

    if (argc == 3 && strcmp(argv[1], "--dump") == 0)
    {
        const uint32_t n = load_list(argv[2]);
        (void)load_all_sources(n);
        scan_and_sort_mem(n);
        // Dump in original order AND sorted order: print orig_idx, sorted_rank, full_hash, canon_len, dir_len, path, canon_escaped
        printf("rank\torig_idx\tfull_hash\tcanon_len\tdir_len\tpath\tcanon\n");
        for (uint32_t r = 0u; r < n; r += 1u)
        {
            const PreItem* const it = &g_items[r];
            printf("%u\t%u\t%016llx\t%u\t%u\t%s\t",
                   r, it->orig_idx, (unsigned long long)it->full_hash,
                   it->canon_len, it->dir_len, g_paths[it->orig_idx]);
            for (uint32_t k = 0u; k < it->canon_len; k += 1u)
            {
                const uint8_t ch = g_key_arena[it->canon_off + k];
                if (ch == '\n')
                {
                    fputs("\\n", stdout);
                }
                else if (ch == '\t')
                {
                    fputs("\\t", stdout);
                }
                else if (ch >= 32u && ch < 127u)
                {
                    fputc((int)ch, stdout);
                }
                else
                {
                    printf("\\x%02x", ch);
                }
            }
            fputc('\n', stdout);
        }
    }
    else if (argc == 4 && strcmp(argv[1], "--bench-scan") == 0)
    {
        const uint32_t reps = (uint32_t)strtoul(argv[2], NULL, 10);
        const uint32_t n = load_list(argv[3]);
        const uint64_t bytes = load_all_sources(n);
        uint64_t sink = 0u;
        const uint64_t t0 = wf_now_ns();
        for (uint32_t r = 0u; r < reps; r += 1u)
        {
            scan_and_sort_mem(n);
            sink ^= g_items[0].full_hash ^ g_items[n - 1u].full_hash;
        }
        const uint64_t t1 = wf_now_ns();
        printf("bench-scan: n=%u bytes=%llu reps=%u wall=%.3f ms/rep sink=%016llx\n",
               n, (unsigned long long)bytes, reps, (double)(t1 - t0) / (double)reps / 1e6, (unsigned long long)sink);
    }
    else if (argc == 4 && strcmp(argv[1], "--bench-io-scan") == 0)
    {
        const uint32_t reps = (uint32_t)strtoul(argv[2], NULL, 10);
        const uint32_t n = load_list(argv[3]);
        uint64_t sink = 0u;
        uint64_t bytes = 0u;
        const uint64_t t0 = wf_now_ns();
        for (uint32_t r = 0u; r < reps; r += 1u)
        {
            bytes = load_all_sources(n);
            scan_and_sort_mem(n);
            sink ^= g_items[0].full_hash ^ g_items[n - 1u].full_hash;
        }
        const uint64_t t1 = wf_now_ns();
        printf("bench-io-scan: n=%u bytes=%llu reps=%u wall=%.3f ms/rep sink=%016llx\n",
               n, (unsigned long long)bytes, reps, (double)(t1 - t0) / (double)reps / 1e6, (unsigned long long)sink);
    }
    else
    {
        fprintf(stderr, "usage: pre_key_dump --dump LIST | --bench-scan REPS LIST | --bench-io-scan REPS LIST\n");
        result = 1;
    }
    return result;
}
