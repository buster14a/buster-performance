// perf_k_sum.c: Classify `perf report --stdio --sort symbol -n --no-children` kernel symbols
// into mutually exclusive buckets (anon faults, file mmap faults, open/path/close, fstat,
// read copy, readdir, write output, syscall entry, other) and scale by perf stat cycles:k.
//
// Usage: perf_k_sum <syms.txt> <perf_stat_cycles_k> <runs_n> <label>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum Bucket
{
    B_ANON_FAULT = 0,
    B_FILE_MMAP,
    B_VFS_OPEN_CLOSE,
    B_VFS_FSTAT,
    B_VFS_READ,
    B_VFS_READDIR,
    B_VFS_WRITE,
    B_SYSCALL_ENTRY,
    B_OTHER,
    B_COUNT
} Bucket;

static const char* const BUCKET_NAMES[B_COUNT] = {
    "anon_zero_faults",
    "file_mmap_faults",
    "vfs_open_path_close",
    "vfs_fstat",
    "vfs_read_copy",
    "vfs_readdir",
    "vfs_write_out",
    "syscall_entry",
    "locks_exec_other",
};

static int has_any(const char* s, const char* const* list)
{
    for (int i = 0; list[i] != NULL; i += 1)
    {
        if (strstr(s, list[i]) != NULL)
        {
            return 1;
        }
    }
    return 0;
}

static Bucket classify_sym(const char* sym)
{
    static const char* const k_readdir[] = {
        "getdents", "filldir", "readdir", "iterate_dir", "verify_dirent", "btrfs_search_slot",
        "btrfs_next_old_leaf", "read_extent_buffer", "btrfs_bin_search", NULL
    };
    static const char* const k_fstat[] = {
        "fstat", "newstat", "statx", "getattr", "fill_mg_cmtime", "fillattr", "cp_new_stat", NULL
    };
    static const char* const k_write[] = {
        "vfs_write", "ksys_write", "writev", "file_write_iter", "buffered_write", "perform_write",
        "copy_from_iter", "copy_folio_from_iter", "copyin", "shmem_write", "truncate", "setattr",
        "dirty_folio", "balance_dirty", "btrfs_dirty", "btrfs_reserve_data", "btrfs_delalloc",
        "btrfs_get_extent", "extent_io", "set_extent", "clear_extent", "btrfs_set_inode",
        "btrfs_free_extent_state", "lookup_extent_mapping", "btrfs_find_new_delalloc",
        "btrfs_folio_clamp_clear_checked", "inode_set_ctime", "__mark_inode_dirty",
        "mnt_get_write_access", "wf_write_elf_file", NULL
    };
    static const char* const k_read[] = {
        "copy_to_iter", "copyout", "copy_page_to_iter", "copy_mc_enhanced_fast_string",
        "filemap_read", "filemap_get_pages", "filemap_get_read_batch", "filemap_get_entry",
        "vfs_read", "ksys_read", "sys_read", "sys_pread",
        "file_read_iter", "touch_atime", "atime_needs_update", "rw_verify_area", "folio_mark_accessed", NULL
    };
    static const char* const k_open[] = {
        "d_lookup", "legitimize_mnt", "legitimize_path", "dentry_open", "open_last_lookups",
        "path_openat", "filp_open", "sys_openat", "link_path_walk", "walk_component",
        "lookup_fast", "step_into", "may_open", "inode_permission", "generic_permission",
        "acl_permission", "btrfs_permission", "btrfs_release_file", "lockref_", "dput", "__fput", "fput",
        "filp_close", "close_fd", "sys_close", "alloc_empty_file", "init_file",
        "unused_fd", "alloc_fd", "fd_install", "getname", "putname", "strncpy_from_user", "strnlen_user",
        "complete_walk", "terminate_walk", "nd_jump", "set_root", "security_file",
        "apparmor_file", "path_init", "path_lookupat", "filename_lookup", "mntput", "mntget",
        "fdget", "fget", "__fdget", "expand_files", "dup_fd", "file_free", "d_path", NULL
    };
    static const char* const k_file_mmap[] = {
        "filemap_map_pages", "next_uptodate_folio", "folio_add_file_rmap", "do_read_fault",
        "do_fault", "filemap_fault", "shmem_fault", "shmem_get_folio", "shmem_alloc",
        "shmem_add_to_page_cache", "xas_load", "xas_next", "xas_start", "xas_find",
        "do_mmap", "mmap_region", "vm_mmap", "vma_merge", "mas_", "__mmap", "ksys_mmap",
        "sys_mmap", "unmapped_area", "arch_get_unmapped_area", NULL
    };
    static const char* const k_anon[] = {
        "clear_page", "clear_huge_page", "folio_zero", "anonymous_page", "alloc_pages",
        "alloc_frozen_pages", "page_from_freelist", "rmqueue", "prep_new_page", "post_alloc_hook",
        "anon_rmap", "anon_folio", "handle_mm_fault", "exc_page_fault", "user_addr_fault",
        "vma_alloc_folio", "charge_memcg", "mem_cgroup", "obj_cgroup", "zap_pte", "zap_pmd",
        "unmap_page_range", "free_unref_page", "release_pages", "folios_put", "madvise",
        "populate_vma", "get_user_pages", "faultin_page", "folio_batch", "lru_add",
        "folio_add_lru", "lru_gen_add_folio", "lock_vma_under_rcu", "folio_unlock",
        "free_pages", "free_one_page", "page_fault", "pte_alloc", "pmd_alloc", "do_wp_page",
        "wp_page_copy", "copy_page", "tlb_flush", "flush_tlb", "native_flush_tlb", "vma_prepare",
        "anon_vma", "uncharge", "mod_node_page_state", "zone_watermark", "free_pcppages", NULL
    };
    static const char* const k_syscall[] = {
        "entry_SYSCALL", "do_syscall_64", "syscall_exit", "exit_to_user_mode", "x64_sys_call",
        "syscall_return_via_sysret", "srso_return", "srso_alias", "native_irq_return",
        "error_entry", "error_return", "swapgs", NULL
    };

    if (has_any(sym, k_readdir)) return B_VFS_READDIR;
    if (has_any(sym, k_fstat)) return B_VFS_FSTAT;
    if (has_any(sym, k_write)) return B_VFS_WRITE;
    if (has_any(sym, k_read)) return B_VFS_READ;
    if (has_any(sym, k_open)) return B_VFS_OPEN_CLOSE;
    if (has_any(sym, k_file_mmap)) return B_FILE_MMAP;
    if (has_any(sym, k_anon)) return B_ANON_FAULT;
    if (has_any(sym, k_syscall)) return B_SYSCALL_ENTRY;
    return B_OTHER;
}

typedef struct OtherSym
{
    double pct;
    unsigned long long samples;
    char name[128];
} OtherSym;

int main(int argc, char** argv)
{
    if (argc != 5)
    {
        fprintf(stderr, "usage: %s <syms.txt> <perf_stat_cycles_k> <runs_n> <label>\n", argv[0]);
        return 2;
    }
    FILE* const f = fopen(argv[1], "r");
    if (f == NULL)
    {
        perror("open syms");
        return 1;
    }
    const double stat_k = atof(argv[2]);
    const double runs_n = atof(argv[3]);
    const char* const label = argv[4];

    unsigned long long total_samples = 0u;
    unsigned long long approx_events = 0u;
    double pct_sum[B_COUNT];
    unsigned long long smp_sum[B_COUNT];
    memset(pct_sum, 0, sizeof(pct_sum));
    memset(smp_sum, 0, sizeof(smp_sum));

    OtherSym top_other[32];
    int n_other = 0;

    char line[4096];
    while (fgets(line, (int)sizeof(line), f) != NULL)
    {
        if (strstr(line, "# Samples:") != NULL)
        {
            const char* p = strstr(line, "Samples:");
            if (p != NULL)
            {
                total_samples = strtoull(p + 8, NULL, 10);
            }
            continue;
        }
        if (strstr(line, "# Event count (approx.):") != NULL)
        {
            const char* p = strstr(line, "approx.):");
            if (p != NULL)
            {
                approx_events = strtoull(p + 9, NULL, 10);
            }
            continue;
        }
        char* s = line;
        while (*s == ' ' || *s == '\t')
        {
            s += 1;
        }
        if (!isdigit((unsigned char)*s))
        {
            continue;
        }
        char* pct_end = NULL;
        const double pct = strtod(s, &pct_end);
        if (pct_end == s || *pct_end != '%')
        {
            continue;
        }
        s = pct_end + 1;
        while (*s == ' ' || *s == '\t')
        {
            s += 1;
        }
        char* smp_end = NULL;
        const unsigned long long smp = strtoull(s, &smp_end, 10);
        s = smp_end;
        while (*s == ' ' || *s == '\t')
        {
            s += 1;
        }
        // Skip "[k] " or "[.] "
        if (s[0] == '[' && s[2] == ']')
        {
            s += 3;
            while (*s == ' ' || *s == '\t')
            {
                s += 1;
            }
        }
        size_t l = strlen(s);
        while (l > 0u && (s[l - 1u] == '\n' || s[l - 1u] == '\r' || s[l - 1u] == ' '))
        {
            s[--l] = '\0';
        }
        const Bucket b = classify_sym(s);
        pct_sum[b] += pct;
        smp_sum[b] += smp;
        if (b == B_OTHER && n_other < 32 && pct >= 0.30)
        {
            top_other[n_other].pct = pct;
            top_other[n_other].samples = smp;
            snprintf(top_other[n_other].name, sizeof(top_other[n_other].name), "%s", s);
            n_other += 1;
        }
    }
    fclose(f);

    const double expected_ev = stat_k * runs_n;
    const double capture_ratio = expected_ev > 0.0 ? (double)approx_events / expected_ev : 0.0;
    printf("# %s | perf_stat_cycles_k=%.3fM | runs=%g | samples=%llu | approx_ev=%.2fM | capture=%.3f\n",
           label, stat_k / 1e6, runs_n, total_samples, (double)approx_events / 1e6, capture_ratio);
    printf("bucket\tpct\tsamples\tM_cycles_k\n");
    unsigned long long grand_smp = 0u;
    for (int i = 0; i < B_COUNT; i += 1)
    {
        grand_smp += smp_sum[i];
    }
    for (int i = 0; i < B_COUNT; i += 1)
    {
        const double share = grand_smp > 0u ? (double)smp_sum[i] / (double)grand_smp : 0.0;
        printf("%s\t%.2f%%\t%llu\t%.3f\n", BUCKET_NAMES[i], share * 100.0, smp_sum[i], (stat_k * share) / 1e6);
    }
    if (n_other > 0)
    {
        printf("# top_other (>=0.30%%):");
        for (int i = 0; i < n_other && i < 12; i += 1)
        {
            printf(" %s(%.2f%%)", top_other[i].name, top_other[i].pct);
        }
        printf("\n");
    }
    return 0;
}
