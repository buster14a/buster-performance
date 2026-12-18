#!/usr/bin/env python3
import os, sys

BASE = os.path.expanduser("~/buster-fast-bench/census-5249-warm-stack")
SRC_DIR = os.path.join(BASE, "src/src/buster/compiler")
OUT_DIR = os.path.join(BASE, "proto/ldprof")
os.makedirs(OUT_DIR, exist_ok=True)

with open(os.path.join(SRC_DIR, "buster_ld.c"), "r") as f:
    ld_c = f.read()
assert '#include "buster/compiler/buster_ld_daemon.c"' in ld_c
ld_c = ld_c.replace(
    '#include "buster/compiler/buster_ld_daemon.c"',
    '#include "buster_ld_daemon_prof.c"'
)
with open(os.path.join(OUT_DIR, "buster_ld_prof.c"), "w") as f:
    f.write(ld_c)

with open(os.path.join(SRC_DIR, "buster_ld_daemon.c"), "r") as f:
    d_c = f.read()

helper = """
static uint64_t g_prof_t_stat_ns;
static uint64_t g_prof_t_read_cmp_ns;
static uint64_t g_prof_t_parse_plan_ns;
static uint64_t g_prof_t_patch_write_ns;
static uint64_t g_prof_t_patch_open;
static uint32_t g_prof_changed_cnt;
static uint32_t g_prof_real_cnt;
static uint32_t g_prof_sparse_flag;
static uint32_t g_prof_overlay_flag;

static inline uint64_t prof_now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static void prof_log_record(const char* kind, uint64_t total_ns, int rc)
{
    const char* lp = getenv("BUSTER_LD_PROF_LOG");
    if (lp != NULL && lp[0] != '\\0')
    {
        FILE* f = fopen(lp, "a");
        if (f != NULL)
        {
            fprintf(f, "LDPROF\\tkind=%s\\trc=%d\\ttotal_ns=%llu\\tstat_ns=%llu\\tread_cmp_ns=%llu\\tparse_plan_ns=%llu\\tpatch_write_ns=%llu\\tchanged=%u\\treal=%u\\tsparse=%u\\toverlay=%u\\n",
                    kind, rc,
                    (unsigned long long)total_ns,
                    (unsigned long long)g_prof_t_stat_ns,
                    (unsigned long long)g_prof_t_read_cmp_ns,
                    (unsigned long long)g_prof_t_parse_plan_ns,
                    (unsigned long long)g_prof_t_patch_write_ns,
                    g_prof_changed_cnt, g_prof_real_cnt, g_prof_sparse_flag, g_prof_overlay_flag);
            fclose(f);
        }
    }
}
"""

m0 = "static bool daemon_try_patch(DaemonState* daemon,"
assert m0 in d_c
d_c = d_c.replace(m0, helper + "\n" + m0, 1)

m1 = "    bool patched = false;\n    if (valid)\n    {\n        const int fd = open(entry->output_path, O_RDWR | O_CLOEXEC);"
assert m1 in d_c
d_c = d_c.replace(m1, "    g_prof_t_patch_open = prof_now_ns();\n" + m1, 1)

m2 = "static bool daemon_try_fast_entry(DaemonState* daemon, DaemonLinkEntry* entry, int* out_exit)\n{\n    bool handled = false;\n    *out_exit = 0;\n    if (entry->valid && entry->capture.captured && daemon_check_output_intact(entry))"
assert m2 in d_c
r2 = """static bool daemon_try_fast_entry(DaemonState* daemon, DaemonLinkEntry* entry, int* out_exit)
{
    bool handled = false;
    *out_exit = 0;
    const uint64_t prof_t0 = prof_now_ns();
    g_prof_t_stat_ns = 0;
    g_prof_t_read_cmp_ns = 0;
    g_prof_t_parse_plan_ns = 0;
    g_prof_t_patch_write_ns = 0;
    g_prof_t_patch_open = 0;
    g_prof_changed_cnt = 0;
    g_prof_real_cnt = 0;
    g_prof_sparse_flag = 0;
    g_prof_overlay_flag = 0;
    if (entry->valid && entry->capture.captured && daemon_check_output_intact(entry))"""
d_c = d_c.replace(m2, r2, 1)

m3 = "            uint32_t changed_count = 0;\n            uint32_t sparse_used = 0;"
assert m3 in d_c
r3 = "            const uint64_t prof_t1 = prof_now_ns();\n            g_prof_t_stat_ns = prof_t1 - prof_t0;\n" + m3
d_c = d_c.replace(m3, r3, 1)

m4 = "            if (!too_many && (changed_count == 0 || real_count == 0))"
assert m4 in d_c
r4 = """            const uint64_t prof_t2 = prof_now_ns();
            g_prof_t_read_cmp_ns = prof_t2 - prof_t1;
            g_prof_changed_cnt = changed_count;
            g_prof_real_cnt = real_count;
            if (real_count > 0) { g_prof_sparse_flag = real_changed[0].sparse_in_place ? 1u : 0u; g_prof_overlay_flag = real_changed[0].overlay_mode ? 1u : 0u; }
            if (!too_many && (changed_count == 0 || real_count == 0))"""
d_c = d_c.replace(m4, r4, 1)

m5 = "                if (daemon_try_patch(daemon, entry, real_changed, real_count))\n                {\n                    handled = true;\n                    *out_exit = 0;\n                }"
assert m5 in d_c
r5 = """                const uint64_t prof_tp0 = prof_now_ns();
                const bool pok = daemon_try_patch(daemon, entry, real_changed, real_count);
                const uint64_t prof_tp1 = prof_now_ns();
                if (g_prof_t_patch_open >= prof_tp0)
                {
                    g_prof_t_parse_plan_ns = g_prof_t_patch_open - prof_tp0;
                    g_prof_t_patch_write_ns = prof_tp1 - g_prof_t_patch_open;
                }
                else
                {
                    g_prof_t_parse_plan_ns = prof_tp1 - prof_tp0;
                    g_prof_t_patch_write_ns = 0;
                }
                if (pok)
                {
                    handled = true;
                    *out_exit = 0;
                }"""
d_c = d_c.replace(m5, r5, 1)

m6 = "static int daemon_execute_link(DaemonState* daemon, const char* req_cwd, uint32_t raw_argc, char** raw_argv)\n{\n    int exit_code = 1;"
assert m6 in d_c
r6 = """static int daemon_execute_link(DaemonState* daemon, const char* req_cwd, uint32_t raw_argc, char** raw_argv)
{
    const uint64_t prof_req_t0 = prof_now_ns();
    int exit_code = 1;"""
d_c = d_c.replace(m6, r6, 1)

m7 = "    scratch_end(req_scratch);\n    return exit_code;\n}"
assert m7 in d_c
r7 = """    const uint64_t prof_req_dt = prof_now_ns() - prof_req_t0;
    const char* pkind = !done ? "fallback_full" : (hit == 0 ? "seed_full" : (g_prof_changed_cnt == 0 ? "warm0" : (g_prof_real_cnt == 0 ? "touch1" : "patch1")));
    if (hit == 0) pkind = "seed_full";
    else if (!done) pkind = "fallback_full";
    prof_log_record(pkind, prof_req_dt, exit_code);
    scratch_end(req_scratch);
    return exit_code;
}"""
d_c = d_c.replace(m7, r7, 1)

with open(os.path.join(OUT_DIR, "buster_ld_daemon_prof.c"), "w") as f:
    f.write(d_c)

print("Generated instrumented buster-ld-prof sources cleanly")
