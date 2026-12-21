#!/usr/bin/env python3
# ab.patch.py TREE: the measurement-only switches of this record, in a copy of buster main (c177a7a). Not a fix.
#  - c_wavefront.c: the anonymous remap of the header range (wf_prepare_unit_cold, on a new include hash) marks the
#    range MADV_NOHUGEPAGE again when BUSTER_WF_AB_REMARK is in the environment, and counts remaps and bytes.
#  - wf_driver.c --bench-warm: BUSTER_WF_AB_FLIP=DIR spells the first -I directory as DIR on odd repetitions (the same
#    directory written another way, so the include set's hash changes every repetition and nothing else does);
#    BUSTER_WF_AB_ALT=FILE compiles FILE on odd repetitions, writing OUT.alt.o; at the end it prints one "ab:" line with
#    the remaps and the source arena's pages from /proc/self/smaps.
import sys

tree = sys.argv[1]


def patch(path, old, new):
    text = open(path).read()
    assert text.count(old) == 1, (path, old[:60])
    open(path, "w").write(text.replace(old, new))


engine = tree + "/src/buster/compiler/c_wavefront.c"
patch(engine, """BUSTER_WF_COLD
static void wf_prepare_unit_cold(WfEngine* eng)
{
""", """static int wf_ab_remark = -1;
static uint64_t wf_ab_hdr_remaps;
static uint64_t wf_ab_hdr_remap_bytes;

BUSTER_WF_COLD
static void wf_prepare_unit_cold(WfEngine* eng)
{
""")
patch(engine, """                    (void)mmap(eng->src_arena + eng->src_map_limit, (size_t)(eng->src_arena_cap - eng->src_map_limit),
                               PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED | MAP_NORESERVE, -1, 0);
                    eng->src_map_limit = (uint32_t)eng->src_arena_cap;
""", """                    (void)mmap(eng->src_arena + eng->src_map_limit, (size_t)(eng->src_arena_cap - eng->src_map_limit),
                               PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED | MAP_NORESERVE, -1, 0);
                    if (wf_ab_remark < 0)
                    {
                        wf_ab_remark = getenv("BUSTER_WF_AB_REMARK") != NULL;
                    }
                    if (wf_ab_remark != 0)
                    {
                        (void)madvise(eng->src_arena + eng->src_map_limit, (size_t)(eng->src_arena_cap - eng->src_map_limit), MADV_NOHUGEPAGE);
                    }
                    wf_ab_hdr_remaps += 1u;
                    wf_ab_hdr_remap_bytes += eng->src_arena_cap - eng->src_map_limit;
                    eng->src_map_limit = (uint32_t)eng->src_arena_cap;
""")

driver = tree + "/tools/wavefront/wf_driver.c"
patch(driver, """static WfEngine eng;
""", """static WfEngine eng;

// ab (#5709): the header-range remaps this process made, and the source arena's pages from /proc/self/smaps.
static void wf_ab_report(const WfEngine* e)
{
    const uint64_t lo = (uint64_t)(uintptr_t)e->src_arena;
    const uint64_t hi = lo + e->src_arena_cap;
    uint64_t rss_kb = 0u;
    uint64_t anon_kb = 0u;
    uint64_t huge_kb = 0u;
    uint32_t vmas = 0u;
    uint32_t nh_vmas = 0u;
    bool in_arena = false;
    char line[512];
    FILE* const f = fopen("/proc/self/smaps", "r");
    while (f != NULL && fgets(line, (int)sizeof(line), f) != NULL)
    {
        unsigned long long a = 0u;
        unsigned long long b = 0u;
        unsigned long long kb = 0u;
        char perms[8];
        if (sscanf(line, "%llx-%llx %7s", &a, &b, perms) == 3)
        {
            in_arena = a < hi && b > lo;
            vmas += in_arena ? 1u : 0u;
        }
        else if (in_arena && sscanf(line, "Rss: %llu kB", &kb) == 1)
        {
            rss_kb += kb;
        }
        else if (in_arena && sscanf(line, "Anonymous: %llu kB", &kb) == 1)
        {
            anon_kb += kb;
        }
        else if (in_arena && sscanf(line, "AnonHugePages: %llu kB", &kb) == 1)
        {
            huge_kb += kb;
        }
        else if (in_arena && strncmp(line, "VmFlags:", 8u) == 0 && strstr(line, " nh") != NULL)
        {
            nh_vmas += 1u;
        }
    }
    if (f != NULL)
    {
        (void)fclose(f);
    }
    fprintf(stderr, "ab: header-remaps %llu remapped-kb %llu arena-vmas %u nohuge-vmas %u arena-rss-kb %llu arena-anon-kb %llu arena-thp-kb %llu\\n",
            (unsigned long long)wf_ab_hdr_remaps, (unsigned long long)(wf_ab_hdr_remap_bytes >> 10), vmas, nh_vmas,
            (unsigned long long)rss_kb, (unsigned long long)anon_kb, (unsigned long long)huge_kb);
}
""")
patch(driver, """                                                    // 1 warmup compile to pre-fault the huge-page slab.
                                                    if (!wf_read_source_into_slab(&eng, in_path) || !wf_compile_memory(&eng, false) || !wf_write_elf_file(&eng, out_path))
""", """                                                    // 1 warmup compile to pre-fault the huge-page slab.
                                                    const char* const ab_flip = getenv("BUSTER_WF_AB_FLIP");
                                                    const char* const ab_alt = getenv("BUSTER_WF_AB_ALT");
                                                    const char* const ab_dir0 = eng.inc_dir_count != 0u ? eng.inc_dirs[0] : NULL;
                                                    char ab_alt_out[PATH_MAX];
                                                    snprintf(ab_alt_out, sizeof(ab_alt_out), "%s.alt.o", out_path);
                                                    if (!wf_read_source_into_slab(&eng, in_path) || !wf_compile_memory(&eng, false) || !wf_write_elf_file(&eng, out_path))
""")
patch(driver, """                                                            wf_engine_reset_warm(&eng);
                                                            const uint64_t tr0 = wf_now_ns();
                                                            const bool rd = wf_read_source_into_slab(&eng, in_path);
                                                            const uint64_t tr1 = wf_now_ns();
                                                            const bool ok = rd && wf_compile_memory(&eng, true);
                                                            const uint64_t tw0 = wf_now_ns();
                                                            const bool wr = ok && wf_write_elf_file(&eng, out_path);
""", """                                                            wf_engine_reset_warm(&eng);
                                                            const bool ab_odd = (r & 1u) != 0u;
                                                            if (ab_flip != NULL && ab_dir0 != NULL)
                                                            {
                                                                eng.inc_dirs[0] = ab_odd ? ab_flip : ab_dir0;
                                                            }
                                                            const char* const ab_in = ab_alt != NULL && ab_odd ? ab_alt : in_path;
                                                            const char* const ab_out = ab_alt != NULL && ab_odd ? ab_alt_out : out_path;
                                                            const uint64_t tr0 = wf_now_ns();
                                                            const bool rd = wf_read_source_into_slab(&eng, ab_in);
                                                            const uint64_t tr1 = wf_now_ns();
                                                            const bool ok = rd && wf_compile_memory(&eng, true);
                                                            const uint64_t tw0 = wf_now_ns();
                                                            const bool wr = ok && wf_write_elf_file(&eng, ab_out);
""")
patch(driver, """                                                            wf_print_stage_report("bench-warm (End-to-End Stages 0-5)", eng.src_len, &sum, t1 - t0, reps);
                                                            fflush(stdout);
""", """                                                            wf_print_stage_report("bench-warm (End-to-End Stages 0-5)", eng.src_len, &sum, t1 - t0, reps);
                                                            fflush(stdout);
                                                            wf_ab_report(&eng);
""")
