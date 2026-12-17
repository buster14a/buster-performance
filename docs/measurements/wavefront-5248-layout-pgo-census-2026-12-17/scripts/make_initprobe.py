#!/usr/bin/env python3
import os, shutil, sys

WORK = os.path.expanduser("~/buster-fast-bench/census-5248-layout-pgo")
SRC = os.path.join(WORK, "src")
DST = os.path.join(WORK, "work", "initprobe")

if os.path.exists(DST):
    shutil.rmtree(DST)
os.makedirs(DST)
shutil.copytree(os.path.join(SRC, "src"), os.path.join(DST, "src"))
shutil.copytree(os.path.join(SRC, "tools", "wavefront"), os.path.join(DST, "tools", "wavefront"))

probe_h = r'''#ifndef WF_INITPROBE_5248_H
#define WF_INITPROBE_5248_H
#include <linux/perf_event.h>

typedef struct WfProbeRec {
    uint64_t tsc_total_start;
    uint64_t tsc_pre_init;
    uint64_t tsc_init_total;
    uint64_t tsc_mmap_src;
    uint64_t tsc_madv_src;
    uint64_t tsc_slab_hot_mmap;
    uint64_t tsc_slab_hot_madv;
    uint64_t tsc_slab_main_mmap;
    uint64_t tsc_slab_main_madv;
    uint64_t tsc_slab_work_mmap;
    uint64_t tsc_slab_work_madv;
    uint64_t tsc_slab_dense_mmap;
    uint64_t tsc_slab_dense_madv;
    uint64_t tsc_bump_and_tail;
    uint64_t tsc_madv_pop_init;
    uint64_t tsc_predefs_base;
    uint64_t tsc_predefs_mat_pp;
    uint64_t tsc_predefs_mat_pp_sync;
    uint64_t tsc_predefs_pop_t1_l2;
    uint64_t tsc_compile_write;
    uint64_t tsc_total_end;
    uint32_t init_flags;
    uint32_t mat_pp_calls;
    uint32_t pop_t1_calls;
    uint32_t pop_t1_max_id;
    uint32_t init_mmap_calls;
    uint32_t init_madv_calls;
    uint64_t ucyc_total;
    uint64_t kcyc_total;
    uint64_t ns_total;
    int fd_ucyc;
    int fd_kcyc;
} WfProbeRec;

static WfProbeRec g_wf_probe;

static inline uint64_t wf_p_rdtscp(void)
{
    uint32_t lo, hi, aux;
    __asm__ volatile("rdtscp" : "=a"(lo), "=d"(hi), "=c"(aux) :: "memory");
    return ((uint64_t)hi << 32) | (uint64_t)lo;
}

static inline uint64_t wf_p_mono_ns(void)
{
    struct timespec ts;
    (void)wf_sys_call3(SYS_clock_gettime, CLOCK_MONOTONIC_RAW, (long)&ts, 0);
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}

static inline int wf_p_open_cyc(int exclude_kernel, int exclude_user)
{
    struct perf_event_attr pe;
    uint8_t* p = (uint8_t*)&pe;
    for (size_t i = 0u; i < sizeof(pe); i += 1u) p[i] = 0u;
    pe.type = PERF_TYPE_HARDWARE;
    pe.size = (uint32_t)sizeof(pe);
    pe.config = PERF_COUNT_HW_CPU_CYCLES;
    pe.exclude_kernel = (uint64_t)exclude_kernel;
    pe.exclude_user = (uint64_t)exclude_user;
    pe.exclude_hv = 1u;
    return (int)wf_sys_call6(SYS_perf_event_open, (long)&pe, 0, -1, -1, 0, 0);
}

static inline void wf_p_begin(void)
{
    g_wf_probe.fd_ucyc = wf_p_open_cyc(1, 0);
    g_wf_probe.fd_kcyc = wf_p_open_cyc(0, 1);
    g_wf_probe.ns_total = wf_p_mono_ns();
    g_wf_probe.tsc_total_start = wf_p_rdtscp();
}

static inline char* wf_p_append_str(char* p, char* end, const char* s)
{
    while (*s != '\0' && p < end) *p++ = *s++;
    return p;
}

static inline char* wf_p_append_u64(char* p, char* end, uint64_t v)
{
    char tmp[32];
    int n = 0;
    if (v == 0u) { tmp[n++] = '0'; }
    else { while (v > 0u) { tmp[n++] = (char)('0' + (v % 10u)); v /= 10u; } }
    while (n > 0 && p < end) *p++ = tmp[--n];
    return p;
}

static inline uint32_t wf_p_count_mincore(const void* ptr, size_t bytes)
{
    uintptr_t lo = (uintptr_t)ptr & ~(uintptr_t)4095u;
    uintptr_t hi = ((uintptr_t)ptr + bytes + 4095u) & ~(uintptr_t)4095u;
    size_t npg = (size_t)((hi - lo) >> 12);
    uint32_t res = 0u;
    uint8_t vec[512];
    size_t off = 0u;
    while (off < npg)
    {
        size_t chunk = npg - off;
        if (chunk > sizeof(vec)) chunk = sizeof(vec);
        if (wf_sys_call3(SYS_mincore, (long)(lo + (off << 12)), (long)(chunk << 12), (long)vec) == 0)
        {
            for (size_t i = 0u; i < chunk; i += 1u) res += (uint32_t)(vec[i] & 1u);
        }
        off += chunk;
    }
    return res;
}

static inline uint32_t wf_p_count_nonzero_4k(const void* ptr, size_t bytes)
{
    const uint8_t* p = (const uint8_t*)ptr;
    size_t npg = (bytes + 4095u) >> 12;
    uint32_t nz = 0u;
    for (size_t i = 0u; i < npg; i += 1u)
    {
        size_t len = bytes - (i << 12);
        if (len > 4096u) len = 4096u;
        const uint64_t* q = (const uint64_t*)(p + (i << 12));
        size_t nw = len >> 3;
        uint64_t acc = 0u;
        for (size_t w = 0u; w < nw; w += 1u) acc |= q[w];
        if (acc != 0u) nz += 1u;
    }
    return nz;
}

static inline void wf_p_count_maps(uint32_t* total, uint32_t* anon, uint32_t* binf, uint32_t* otherf, uint32_t* spec)
{
    *total = *anon = *binf = *otherf = *spec = 0u;
    int fd = wf_sys_open2("/proc/self/maps", O_RDONLY);
    if (fd < 0) return;
    char buf[4096];
    char line[512];
    size_t llen = 0u;
    ssize_t r;
    while ((r = wf_sys_read(fd, buf, sizeof(buf))) > 0)
    {
        for (ssize_t i = 0; i < r; i += 1)
        {
            char c = buf[i];
            if (c == '\n')
            {
                line[llen] = '\0';
                *total += 1u;
                // Find 6th space-separated field (pathname)
                int col = 0;
                size_t j = 0u;
                while (j < llen && col < 5)
                {
                    while (j < llen && line[j] != ' ') j += 1u;
                    while (j < llen && line[j] == ' ') j += 1u;
                    col += 1;
                }
                if (j >= llen) { *anon += 1u; }
                else if (line[j] == '[') { *spec += 1u; }
                else
                {
                    // Check if buster-wf-cc appears in pathname
                    bool is_bin = false;
                    for (size_t k = j; k + 12u <= llen; k += 1u)
                    {
                        if (line[k] == 'b' && line[k+1] == 'u' && line[k+2] == 's' && line[k+3] == 't' &&
                            line[k+4] == 'e' && line[k+5] == 'r' && line[k+6] == '-' && line[k+7] == 'w' &&
                            line[k+8] == 'f') { is_bin = true; break; }
                    }
                    if (is_bin) *binf += 1u; else *otherf += 1u;
                }
                llen = 0u;
            }
            else if (llen + 1u < sizeof(line))
            {
                line[llen++] = c;
            }
        }
    }
    (void)wf_sys_close(fd);
}

static inline const char* wf_p_getenv_raw(uintptr_t* entry_sp, const char* key)
{
    if (entry_sp == NULL) return NULL;
    uintptr_t argc = entry_sp[0];
    char** envp = (char**)(entry_sp + 1u + argc + 1u);
    size_t klen = 0u;
    while (key[klen] != '\0') klen += 1u;
    for (size_t i = 0u; envp[i] != NULL; i += 1u)
    {
        bool match = true;
        for (size_t j = 0u; j < klen; j += 1u)
        {
            if (envp[i][j] != key[j]) { match = false; break; }
        }
        if (match && envp[i][klen] == '=') return envp[i] + klen + 1u;
    }
    return NULL;
}

static void wf_p_finish(const WfEngine* eng, const void* prebuf, size_t prebuf_sz, uintptr_t* entry_sp)
{
    g_wf_probe.tsc_total_end = wf_p_rdtscp();
    g_wf_probe.ns_total = wf_p_mono_ns() - g_wf_probe.ns_total;
    uint64_t uval = 0u, kval = 0u;
    if (g_wf_probe.fd_ucyc >= 0) { (void)wf_sys_read(g_wf_probe.fd_ucyc, &uval, sizeof(uval)); (void)wf_sys_close(g_wf_probe.fd_ucyc); }
    if (g_wf_probe.fd_kcyc >= 0) { (void)wf_sys_read(g_wf_probe.fd_kcyc, &kval, sizeof(kval)); (void)wf_sys_close(g_wf_probe.fd_kcyc); }
    g_wf_probe.ucyc_total = uval;
    g_wf_probe.kcyc_total = kval;

    uint32_t vma_tot = 0u, vma_anon = 0u, vma_bin = 0u, vma_oth = 0u, vma_spec = 0u;
    wf_p_count_maps(&vma_tot, &vma_anon, &vma_bin, &vma_oth, &vma_spec);

    uint32_t eng_res_4k = wf_p_count_mincore(eng, sizeof(*eng));
    uint32_t eng_nz_4k = wf_p_count_nonzero_4k(eng, sizeof(*eng));
    uint32_t prebuf_res_4k = wf_p_count_mincore(prebuf, prebuf_sz);

    uint64_t t1s_bytes = (uint64_t)(eng->t1s_mask + 1u) * sizeof(WfT1Set8);
    uint64_t t1_bytes = (uint64_t)(eng->t1_mask + 1u) * sizeof(WfT1Set);
    uint32_t t1s_nz_4k = eng->t1s_sets != NULL ? wf_p_count_nonzero_4k(eng->t1s_sets, (size_t)t1s_bytes) : 0u;
    uint32_t t1_nz_4k = eng->t1_sets != NULL ? wf_p_count_nonzero_4k(eng->t1_sets, (size_t)t1_bytes) : 0u;

    const char* out_path = wf_p_getenv_raw(entry_sp, "WF_PROBE_OUT");
    if (out_path == NULL) out_path = "/dev/shm/wf_initprobe_5248.tsv";
    int fd = wf_sys_open3(out_path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd >= 0)
    {
        char out[2048];
        char* p = out;
        char* end = out + sizeof(out) - 2u;
        uint64_t vals[] = {
            (uint64_t)g_wf_probe.init_flags,
            (uint64_t)(wf_libc_late ? 1u : 0u),
            g_wf_probe.tsc_total_end - g_wf_probe.tsc_total_start,
            g_wf_probe.ns_total,
            g_wf_probe.ucyc_total,
            g_wf_probe.kcyc_total,
            g_wf_probe.tsc_pre_init,
            g_wf_probe.tsc_init_total,
            g_wf_probe.tsc_mmap_src,
            g_wf_probe.tsc_madv_src,
            g_wf_probe.tsc_slab_hot_mmap,
            g_wf_probe.tsc_slab_hot_madv,
            g_wf_probe.tsc_slab_main_mmap,
            g_wf_probe.tsc_slab_main_madv,
            g_wf_probe.tsc_slab_work_mmap,
            g_wf_probe.tsc_slab_work_madv,
            g_wf_probe.tsc_slab_dense_mmap,
            g_wf_probe.tsc_slab_dense_madv,
            g_wf_probe.tsc_bump_and_tail,
            g_wf_probe.tsc_madv_pop_init,
            g_wf_probe.tsc_predefs_base,
            g_wf_probe.tsc_predefs_mat_pp,
            g_wf_probe.tsc_predefs_mat_pp_sync,
            g_wf_probe.tsc_predefs_pop_t1_l2,
            g_wf_probe.tsc_compile_write,
            (uint64_t)g_wf_probe.mat_pp_calls,
            (uint64_t)g_wf_probe.pop_t1_calls,
            (uint64_t)g_wf_probe.pop_t1_max_id,
            (uint64_t)sizeof(*eng),
            (uint64_t)eng_res_4k,
            (uint64_t)eng_nz_4k,
            (uint64_t)prebuf_res_4k,
            t1s_bytes,
            (uint64_t)t1s_nz_4k,
            t1_bytes,
            (uint64_t)t1_nz_4k,
            (uint64_t)vma_tot,
            (uint64_t)vma_anon,
            (uint64_t)vma_bin,
            (uint64_t)vma_oth,
            (uint64_t)vma_spec
        };
        size_t nv = sizeof(vals) / sizeof(vals[0]);
        for (size_t i = 0u; i < nv; i += 1u)
        {
            if (i > 0u) p = wf_p_append_str(p, end, "\t");
            p = wf_p_append_u64(p, end, vals[i]);
        }
        p = wf_p_append_str(p, end, "\n");
        (void)wf_sys_write(fd, out, (size_t)(p - out));
        (void)wf_sys_close(fd);
    }
}
#endif
'''

with open(os.path.join(DST, "src", "buster", "compiler", "wf_initprobe_5248.h"), "w") as f:
    f.write(probe_h)

def patch_file(path, replacements):
    with open(path) as f:
        s = f.read()
    for old, new in replacements:
        assert old in s, f"Missing anchor in {path}:\n{old}"
        assert s.count(old) == 1, f"Duplicate anchor in {path}:\n{old}"
        s = s.replace(old, new, 1)
    with open(path, "w") as f:
        f.write(s)

# 1. Patch c_wavefront_base.h: include probe header after c_wavefront_sys.h & instrument wf_slab_init_ex
base_h = os.path.join(DST, "src", "buster", "compiler", "c_wavefront_base.h")
patch_file(base_h, [
    (
'''static inline bool wf_slab_init_ex(WfSlab* slab, uint64_t bytes, bool use_hugepages)
{
    const uint64_t align_unit = use_hugepages ? BUSTER_WF_HUGE_PAGE : UINT64_C(4096);
    const uint64_t rounded = (bytes + align_unit - 1u) & ~(align_unit - 1u);
    const uint64_t map_sz = rounded + (use_hugepages ? BUSTER_WF_HUGE_PAGE : UINT64_C(0));
    void* const raw = mmap(NULL, map_sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    bool ok = raw != MAP_FAILED;
    if (ok)
    {
        const uintptr_t aligned = use_hugepages
                                      ? (((uintptr_t)raw + BUSTER_WF_HUGE_PAGE - 1u) & ~(uintptr_t)(BUSTER_WF_HUGE_PAGE - 1u))
                                      : (uintptr_t)raw;
        (void)madvise((void*)aligned, rounded, use_hugepages ? MADV_HUGEPAGE : MADV_NOHUGEPAGE);''',
'''static uint64_t wf_p_last_slab_mmap_tsc;
static uint64_t wf_p_last_slab_madv_tsc;
static inline uint64_t wf_p_rdtscp_early(void)
{
    uint32_t lo, hi, aux;
    __asm__ volatile("rdtscp" : "=a"(lo), "=d"(hi), "=c"(aux) :: "memory");
    return ((uint64_t)hi << 32) | (uint64_t)lo;
}
static inline bool wf_slab_init_ex(WfSlab* slab, uint64_t bytes, bool use_hugepages)
{
    const uint64_t align_unit = use_hugepages ? BUSTER_WF_HUGE_PAGE : UINT64_C(4096);
    const uint64_t rounded = (bytes + align_unit - 1u) & ~(align_unit - 1u);
    const uint64_t map_sz = rounded + (use_hugepages ? BUSTER_WF_HUGE_PAGE : UINT64_C(0));
    const uint64_t _pm0 = wf_p_rdtscp_early();
    void* const raw = mmap(NULL, map_sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    const uint64_t _pm1 = wf_p_rdtscp_early();
    wf_p_last_slab_mmap_tsc = _pm1 - _pm0;
    wf_p_last_slab_madv_tsc = 0u;
    bool ok = raw != MAP_FAILED;
    if (ok)
    {
        const uintptr_t aligned = use_hugepages
                                      ? (((uintptr_t)raw + BUSTER_WF_HUGE_PAGE - 1u) & ~(uintptr_t)(BUSTER_WF_HUGE_PAGE - 1u))
                                      : (uintptr_t)raw;
        const uint64_t _pa0 = wf_p_rdtscp_early();
        (void)madvise((void*)aligned, rounded, use_hugepages ? MADV_HUGEPAGE : MADV_NOHUGEPAGE);
        wf_p_last_slab_madv_tsc = wf_p_rdtscp_early() - _pa0;'''
    ),
])

# 2. Patch c_wavefront.c: include wf_initprobe_5248.h, instrument materialize/restore/init_ex
wf_c = os.path.join(DST, "src", "buster", "compiler", "c_wavefront.c")
patch_file(wf_c, [
    (
        '#include "buster/compiler/c_wavefront_lower.c"',
        '#include "buster/compiler/c_wavefront_lower.c"\n#include "buster/compiler/wf_initprobe_5248.h"'
    ),
    (
'''static void wf_materialize_baked_pp_cold(WfEngine* eng)
{
    if (eng->pp_baked_lazy)
    {
        eng->pp_baked_lazy = false;
        for (uint32_t i = 0u; i < BUSTER_WF_BAKED_BLOOM_COUNT; i += 1u)
        {
            eng->defined_bloom[wf_baked_bloom_idx[i]] = wf_baked_bloom_val[i];
        }
        memcpy(eng->macros, wf_baked_macros_raw, (size_t)(BUSTER_WF_BAKED_MACRO_COUNT + 1u) * sizeof(WfMacro));
        for (uint32_t i = 1u; i <= BUSTER_WF_BAKED_MACRO_COUNT; i += 1u)
        {
            eng->macro_ident_id[i] = eng->macros[i].ident_id;
            wf_pp_sync_mac_fast(eng, i, &eng->macros[i]);
        }''',
'''static void wf_materialize_baked_pp_cold(WfEngine* eng)
{
    if (eng->pp_baked_lazy)
    {
        const uint64_t _pt0 = wf_p_rdtscp();
        g_wf_probe.mat_pp_calls += 1u;
        eng->pp_baked_lazy = false;
        for (uint32_t i = 0u; i < BUSTER_WF_BAKED_BLOOM_COUNT; i += 1u)
        {
            eng->defined_bloom[wf_baked_bloom_idx[i]] = wf_baked_bloom_val[i];
        }
        memcpy(eng->macros, wf_baked_macros_raw, (size_t)(BUSTER_WF_BAKED_MACRO_COUNT + 1u) * sizeof(WfMacro));
        const uint64_t _ps0 = wf_p_rdtscp();
        for (uint32_t i = 1u; i <= BUSTER_WF_BAKED_MACRO_COUNT; i += 1u)
        {
            eng->macro_ident_id[i] = eng->macros[i].ident_id;
            wf_pp_sync_mac_fast(eng, i, &eng->macros[i]);
        }
        g_wf_probe.tsc_predefs_mat_pp_sync += wf_p_rdtscp() - _ps0;'''
    ),
    (
'''        if (BUSTER_WF_BAKED_F64_COUNT > 0u)
        {
            memcpy(eng->f64_pool, wf_baked_f64_pool, (size_t)BUSTER_WF_BAKED_F64_COUNT * sizeof(uint64_t));
            memcpy(eng->f64_is_f32, wf_baked_f64_is_f32, BUSTER_WF_BAKED_F64_COUNT);
        }
    }
}''',
'''        if (BUSTER_WF_BAKED_F64_COUNT > 0u)
        {
            memcpy(eng->f64_pool, wf_baked_f64_pool, (size_t)BUSTER_WF_BAKED_F64_COUNT * sizeof(uint64_t));
            memcpy(eng->f64_is_f32, wf_baked_f64_is_f32, BUSTER_WF_BAKED_F64_COUNT);
        }
        g_wf_probe.tsc_predefs_mat_pp += wf_p_rdtscp() - _pt0;
    }
}'''
    ),
    (
'''static void wf_restore_baked_small_cold(WfEngine* eng)
{
    // Small-unit zero-scatter restore: touches only ~7 4 KB pages; T1/L2 & PP tables resolve lazily via wf_baked_id_ht!
    memcpy(eng->str_pool, wf_baked_str_pool, BUSTER_WF_BAKED_STR_USED);
    memcpy(eng->ident_str_off, wf_baked_ident_str_off, (size_t)(BUSTER_WF_BAKED_IDENT_COUNT + 1u) * sizeof(uint32_t));
    memcpy(eng->ident_str_len, wf_baked_ident_str_len, (size_t)(BUSTER_WF_BAKED_IDENT_COUNT + 1u) * sizeof(uint16_t));
    memcpy(eng->binds, wf_baked_binds, (size_t)(BUSTER_WF_BAKED_IDENT_COUNT + 1u) * sizeof(WfBind));
    memcpy(eng->is_macro_bits, wf_baked_is_macro_bits, sizeof(wf_baked_is_macro_bits));
    memcpy(&eng->structs[1], wf_baked_struct1_raw, sizeof(WfStructInfo));
    memcpy(&eng->arr_info[1], wf_baked_arr1_raw, sizeof(WfArrayInfo));
    wf_restore_baked_scalars(eng);
    eng->id_lazy_mode = 1u;
    eng->pp_baked_lazy = true;
}

BUSTER_WF_COLD
static void wf_restore_baked_base_cold(WfEngine* eng)
{
    memcpy(eng->str_pool, wf_baked_str_pool, BUSTER_WF_BAKED_STR_USED);
    memcpy(eng->ident_str_off, wf_baked_ident_str_off, (size_t)(BUSTER_WF_BAKED_IDENT_COUNT + 1u) * sizeof(uint32_t));
    memcpy(eng->ident_str_len, wf_baked_ident_str_len, (size_t)(BUSTER_WF_BAKED_IDENT_COUNT + 1u) * sizeof(uint16_t));
    memcpy(eng->binds, wf_baked_binds, (size_t)(BUSTER_WF_BAKED_IDENT_COUNT + 1u) * sizeof(WfBind));
    memcpy(eng->is_macro_bits, wf_baked_is_macro_bits, sizeof(wf_baked_is_macro_bits));
    memcpy(&eng->structs[1], wf_baked_struct1_raw, sizeof(WfStructInfo));
    memcpy(&eng->arr_info[1], wf_baked_arr1_raw, sizeof(WfArrayInfo));
    wf_restore_baked_scalars(eng);
    eng->pp_baked_lazy = true;
    wf_materialize_baked_pp_cold(eng);
    wf_populate_t1_l2_from_pool_cold(eng, BUSTER_WF_BAKED_IDENT_COUNT);
}''',
'''static void wf_restore_baked_small_cold(WfEngine* eng)
{
    const uint64_t _pb0 = wf_p_rdtscp();
    memcpy(eng->str_pool, wf_baked_str_pool, BUSTER_WF_BAKED_STR_USED);
    memcpy(eng->ident_str_off, wf_baked_ident_str_off, (size_t)(BUSTER_WF_BAKED_IDENT_COUNT + 1u) * sizeof(uint32_t));
    memcpy(eng->ident_str_len, wf_baked_ident_str_len, (size_t)(BUSTER_WF_BAKED_IDENT_COUNT + 1u) * sizeof(uint16_t));
    memcpy(eng->binds, wf_baked_binds, (size_t)(BUSTER_WF_BAKED_IDENT_COUNT + 1u) * sizeof(WfBind));
    memcpy(eng->is_macro_bits, wf_baked_is_macro_bits, sizeof(wf_baked_is_macro_bits));
    memcpy(&eng->structs[1], wf_baked_struct1_raw, sizeof(WfStructInfo));
    memcpy(&eng->arr_info[1], wf_baked_arr1_raw, sizeof(WfArrayInfo));
    wf_restore_baked_scalars(eng);
    eng->id_lazy_mode = 1u;
    eng->pp_baked_lazy = true;
    g_wf_probe.tsc_predefs_base += wf_p_rdtscp() - _pb0;
}

BUSTER_WF_COLD
static void wf_restore_baked_base_cold(WfEngine* eng)
{
    const uint64_t _pb0 = wf_p_rdtscp();
    memcpy(eng->str_pool, wf_baked_str_pool, BUSTER_WF_BAKED_STR_USED);
    memcpy(eng->ident_str_off, wf_baked_ident_str_off, (size_t)(BUSTER_WF_BAKED_IDENT_COUNT + 1u) * sizeof(uint32_t));
    memcpy(eng->ident_str_len, wf_baked_ident_str_len, (size_t)(BUSTER_WF_BAKED_IDENT_COUNT + 1u) * sizeof(uint16_t));
    memcpy(eng->binds, wf_baked_binds, (size_t)(BUSTER_WF_BAKED_IDENT_COUNT + 1u) * sizeof(WfBind));
    memcpy(eng->is_macro_bits, wf_baked_is_macro_bits, sizeof(wf_baked_is_macro_bits));
    memcpy(&eng->structs[1], wf_baked_struct1_raw, sizeof(WfStructInfo));
    memcpy(&eng->arr_info[1], wf_baked_arr1_raw, sizeof(WfArrayInfo));
    wf_restore_baked_scalars(eng);
    g_wf_probe.tsc_predefs_base += wf_p_rdtscp() - _pb0;
    eng->pp_baked_lazy = true;
    wf_materialize_baked_pp_cold(eng);
    wf_populate_t1_l2_from_pool_cold(eng, BUSTER_WF_BAKED_IDENT_COUNT);
}'''
    ),
    (
'''static bool wf_engine_init_ex(WfEngine* eng, uint64_t slab_bytes, uint32_t init_flags)
{
    if ((init_flags & BUSTER_WF_INIT_ALREADY_ZERO) == 0u)''',
'''static bool wf_engine_init_ex(WfEngine* eng, uint64_t slab_bytes, uint32_t init_flags)
{
    const uint64_t _pi_start = wf_p_rdtscp();
    g_wf_probe.init_flags = init_flags;
    if ((init_flags & BUSTER_WF_INIT_ALREADY_ZERO) == 0u)'''
    ),
    (
'''    void* const sa = mmap(NULL, eng->src_arena_map_sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (sa != MAP_FAILED)
    {
        const uintptr_t aligned = ((uintptr_t)sa + BUSTER_WF_HUGE_PAGE - 1u) & ~(uintptr_t)(BUSTER_WF_HUGE_PAGE - 1u);
        eng->src_arena_raw = (uint8_t*)sa;
        eng->src_arena = (uint8_t*)aligned;
        eng->src_map_limit = (uint32_t)eng->src_arena_cap;
        (void)madvise(eng->src_arena, eng->src_arena_cap, MADV_NOHUGEPAGE);
        // A unity or large unit's header text lies in huge pages; any other's is mapped ahead of its reads where it
        // lies in 4 KiB pages (wf_vfs_arena_alloc_cold).
        eng->vfs_populate = !is_unity && !is_large_single;
        if (is_unity)
        {
            (void)madvise(eng->src_arena + BUSTER_WF_VFS_ARENA_BASE, UINT64_C(24) << 20, MADV_HUGEPAGE);
        }
    }''',
'''    const uint64_t _pms0 = wf_p_rdtscp();
    void* const sa = mmap(NULL, eng->src_arena_map_sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    g_wf_probe.tsc_mmap_src += wf_p_rdtscp() - _pms0;
    if (sa != MAP_FAILED)
    {
        const uintptr_t aligned = ((uintptr_t)sa + BUSTER_WF_HUGE_PAGE - 1u) & ~(uintptr_t)(BUSTER_WF_HUGE_PAGE - 1u);
        eng->src_arena_raw = (uint8_t*)sa;
        eng->src_arena = (uint8_t*)aligned;
        eng->src_map_limit = (uint32_t)eng->src_arena_cap;
        const uint64_t _pas0 = wf_p_rdtscp();
        (void)madvise(eng->src_arena, eng->src_arena_cap, MADV_NOHUGEPAGE);
        eng->vfs_populate = !is_unity && !is_large_single;
        if (is_unity)
        {
            (void)madvise(eng->src_arena + BUSTER_WF_VFS_ARENA_BASE, UINT64_C(24) << 20, MADV_HUGEPAGE);
        }
        g_wf_probe.tsc_madv_src += wf_p_rdtscp() - _pas0;
    }'''
    ),
    (
'''    if (shared_bytes != 0u && eng->src_arena != NULL)
    {
        vfs_slab.base = eng->src_arena + BUSTER_WF_VFS_ARENA_BASE;
        vfs_slab.size = shared_bytes - (is_batch ? (256u << 10) : 0u);
        (void)madvise(vfs_slab.base, is_batch ? eng->elf_out_cap : shared_bytes, MADV_HUGEPAGE);
    }
    if (is_batch && slab_bytes >= BUSTER_WF_SLAB_BYTES)
    {
        slab_bytes -= eng->elf_out_cap;
    }
    bool ok = eng->src_arena != NULL &&
              (is_medium || wf_slab_init_ex(&eng->hot_slab, hot_slab_bytes, !is_small)) &&
              wf_slab_init_ex(&eng->slab, slab_bytes, false) &&
              (!use_work_huge || wf_slab_init_ex(&eng->work_slab, BUSTER_WF_HUGE_PAGE * 3u, false)) &&
              (!use_dense_huge || wf_slab_init_ex(&eng->dense_slab, dense_slab_bytes, true));
    if (ok)
    {
        if (use_work_huge)
        {
            const uintptr_t wraw = (uintptr_t)eng->work_slab.base;
            const uintptr_t wal = (wraw + BUSTER_WF_HUGE_PAGE - 1u) & ~(uintptr_t)(BUSTER_WF_HUGE_PAGE - 1u);
            eng->work_slab.used = (uint64_t)(wal - wraw);
            (void)madvise((void*)wal, BUSTER_WF_HUGE_PAGE, MADV_HUGEPAGE);
        }''',
'''    if (shared_bytes != 0u && eng->src_arena != NULL)
    {
        vfs_slab.base = eng->src_arena + BUSTER_WF_VFS_ARENA_BASE;
        vfs_slab.size = shared_bytes - (is_batch ? (256u << 10) : 0u);
        const uint64_t _pav0 = wf_p_rdtscp();
        (void)madvise(vfs_slab.base, is_batch ? eng->elf_out_cap : shared_bytes, MADV_HUGEPAGE);
        g_wf_probe.tsc_madv_src += wf_p_rdtscp() - _pav0;
    }
    if (is_batch && slab_bytes >= BUSTER_WF_SLAB_BYTES)
    {
        slab_bytes -= eng->elf_out_cap;
    }
    bool ok = eng->src_arena != NULL;
    if (ok && !is_medium)
    {
        ok = wf_slab_init_ex(&eng->hot_slab, hot_slab_bytes, !is_small);
        g_wf_probe.tsc_slab_hot_mmap += wf_p_last_slab_mmap_tsc;
        g_wf_probe.tsc_slab_hot_madv += wf_p_last_slab_madv_tsc;
    }
    if (ok)
    {
        ok = wf_slab_init_ex(&eng->slab, slab_bytes, false);
        g_wf_probe.tsc_slab_main_mmap += wf_p_last_slab_mmap_tsc;
        g_wf_probe.tsc_slab_main_madv += wf_p_last_slab_madv_tsc;
    }
    if (ok && use_work_huge)
    {
        ok = wf_slab_init_ex(&eng->work_slab, BUSTER_WF_HUGE_PAGE * 3u, false);
        g_wf_probe.tsc_slab_work_mmap += wf_p_last_slab_mmap_tsc;
        g_wf_probe.tsc_slab_work_madv += wf_p_last_slab_madv_tsc;
    }
    if (ok && use_dense_huge)
    {
        ok = wf_slab_init_ex(&eng->dense_slab, dense_slab_bytes, true);
        g_wf_probe.tsc_slab_dense_mmap += wf_p_last_slab_mmap_tsc;
        g_wf_probe.tsc_slab_dense_madv += wf_p_last_slab_madv_tsc;
    }
    const uint64_t _pbump0 = wf_p_rdtscp();
    if (ok)
    {
        if (use_work_huge)
        {
            const uintptr_t wraw = (uintptr_t)eng->work_slab.base;
            const uintptr_t wal = (wraw + BUSTER_WF_HUGE_PAGE - 1u) & ~(uintptr_t)(BUSTER_WF_HUGE_PAGE - 1u);
            eng->work_slab.used = (uint64_t)(wal - wraw);
            const uint64_t _paw0 = wf_p_rdtscp();
            (void)madvise((void*)wal, BUSTER_WF_HUGE_PAGE, MADV_HUGEPAGE);
            g_wf_probe.tsc_slab_work_madv += wf_p_rdtscp() - _paw0;
        }'''
    ),
    (
'''        if (ok)
        {
#if BUSTER_WF_M21_MODE == 2 || BUSTER_WF_M21_MODE == 3''',
'''        g_wf_probe.tsc_bump_and_tail += wf_p_rdtscp() - _pbump0;
        if (ok)
        {
            const uint64_t _ppop0 = wf_p_rdtscp();
#if BUSTER_WF_M21_MODE == 2 || BUSTER_WF_M21_MODE == 3'''
    ),
    (
'''#endif
            eng->t1_gen = 1u;''',
'''#endif
            g_wf_probe.tsc_madv_pop_init += wf_p_rdtscp() - _ppop0;
            eng->t1_gen = 1u;'''
    ),
    (
'''    if (!ok && eng->src_arena_raw != NULL)''',
'''    g_wf_probe.tsc_init_total = wf_p_rdtscp() - _pi_start;
    if (!ok && eng->src_arena_raw != NULL)'''
    ),
])

# 3. Patch c_wavefront_intern.c: instrument wf_populate_t1_l2_from_pool_cold
intern_c = os.path.join(DST, "src", "buster", "compiler", "c_wavefront_intern.c")
patch_file(intern_c, [
    (
'''BUSTER_WF_COLD
static void wf_populate_t1_l2_from_pool_cold(WfEngine* eng, uint32_t max_id)
{
    eng->id_lazy_mode = 0u;''',
'''static uint64_t wf_p_pop_t1_tsc_acc;
static uint32_t wf_p_pop_t1_calls_acc;
static uint32_t wf_p_pop_t1_maxid_acc;
BUSTER_WF_COLD
static void wf_populate_t1_l2_from_pool_cold(WfEngine* eng, uint32_t max_id)
{
    const uint64_t _pt1_0 = wf_p_rdtscp_early();
    wf_p_pop_t1_calls_acc += 1u;
    if (max_id > wf_p_pop_t1_maxid_acc) wf_p_pop_t1_maxid_acc = max_id;
    eng->id_lazy_mode = 0u;'''
    ),
    (
'''                set_idx = (set_idx + 1u) & BUSTER_WF_L2_MASK;
            }
        }
    }
}''',
'''                set_idx = (set_idx + 1u) & BUSTER_WF_L2_MASK;
            }
        }
    }
    wf_p_pop_t1_tsc_acc += wf_p_rdtscp_early() - _pt1_0;
}'''
    ),
])

# 4. Patch wf_cc.c: start probe at entry of wf_cc_main, mark pre_init / compile_write, finish before _exit(0)
wf_cc = os.path.join(DST, "tools", "wavefront", "wf_cc.c")
patch_file(wf_cc, [
    (
'''static int wf_cc_main(int argc, char** argv)
{
    int result;''',
'''static int wf_cc_main(int argc, char** argv)
{
    wf_p_begin();
    int result;'''
    ),
    (
'''            if (!wf_engine_init_ex(&eng, BUSTER_WF_SLAB_BYTES, init_flags))''',
'''            g_wf_probe.tsc_pre_init = wf_p_rdtscp() - g_wf_probe.tsc_total_start;
            if (!wf_engine_init_ex(&eng, BUSTER_WF_SLAB_BYTES, init_flags))'''
    ),
    (
'''            else
            {
                eng.elf_direct_data = true;''',
'''            else
            {
                const uint64_t _pcw0 = wf_p_rdtscp();
                eng.elf_direct_data = true;'''
    ),
    (
'''                    _exit(0);''',
'''                    g_wf_probe.tsc_compile_write = wf_p_rdtscp() - _pcw0;
                    g_wf_probe.tsc_predefs_pop_t1_l2 = wf_p_pop_t1_tsc_acc;
                    g_wf_probe.pop_t1_calls = wf_p_pop_t1_calls_acc;
                    g_wf_probe.pop_t1_max_id = wf_p_pop_t1_maxid_acc;
                    wf_p_finish(&eng, wf_cc_prebuf, sizeof(wf_cc_prebuf), wf_cc_entry_sp);
                    _exit(0);'''
    ),
])

print("Patched initprobe cleanly into", DST)
