#!/usr/bin/env python3
# chains.py SCRIPT.txt.gz...: `perf script -F period,ip,sym` call chains of kernel cycles. For each sample whose chain
# holds a compaction or migration frame, or a page clear, the frame that led there (the first caller frame matching a
# known entry point), summed in M cycles; and the total.
import gzip
import sys

TARGETS = {
    "compaction": ("isolate_migratepages", "isolate_freepages", "compact_zone", "compaction_alloc", "migrate_pages", "__reset_isolation", "set_pfnblock_bit", "clear_pfnblock_bit", "get_pfnblock", "copy_mc_enhanced", "folio_migrate"),
    "clear": ("clear_page_erms", "clear_huge_page", "folio_zero"),
}
ENTRIES = ("do_huge_pmd_anonymous_page", "__do_huge_pmd_anonymous_page", "vma_alloc_anon_folio_pmd", "alloc_anon_folio", "do_anonymous_page",
           "madvise_collapse", "hpage_collapse", "collapse_huge_page", "khugepaged", "filemap_alloc_folio", "page_cache_ra", "shmem_alloc", "shmem_get_folio",
           "__x64_sys_process_madvise", "__x64_sys_madvise", "__x64_sys_mmap", "__x64_sys_mprotect", "__x64_sys_munmap", "__x64_sys_write", "__x64_sys_read",
           "do_fault", "do_wp_page", "do_pte_missing", "__handle_mm_fault", "kcompactd", "exit_mmap", "do_exit")

for path in sys.argv[1:]:
    sums = {}
    total = 0
    sample = []
    period = 0
    def flush():
        global total
        if not sample:
            return
        total_add = period
        kind = None
        for _, sym in sample[:12]:
            for k, prefixes in TARGETS.items():
                if any(sym.startswith(p) for p in prefixes):
                    kind = kind or k
        entry = next((s for _, s in sample if any(s.startswith(e) for e in ENTRIES)), "(other)")
        if kind:
            sums[(kind, entry)] = sums.get((kind, entry), 0) + period
        return total_add
    for line in gzip.open(path, "rt", errors="replace"):
        if not line.strip():
            if sample:
                total += flush() or 0
            sample = []
            continue
        if not line.startswith("\t") and not line.startswith(" " * 8):
            parts = line.split()
            # header line: comm pid ... period:
            try:
                period = int(parts[-1]) if parts[-1].isdigit() else int(parts[-2])
            except (ValueError, IndexError):
                period = 0
            continue
        parts = line.split()
        if len(parts) >= 2:
            sample.append((parts[0], parts[1].split("+")[0]))
    if sample:
        total += flush() or 0
    print(f"== {path.split('/')[-1]}: kernel samples' cycles {total / 1e6:,.1f} M")
    for (kind, entry), v in sorted(sums.items(), key=lambda kv: -kv[1])[:14]:
        print(f"  {kind:10s} {entry:36s} {v / 1e6:8.1f} M ({v * 100 / max(total, 1):.1f}%)")
