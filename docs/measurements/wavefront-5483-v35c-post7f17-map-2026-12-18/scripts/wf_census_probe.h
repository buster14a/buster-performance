#ifndef WF_CENSUS_PROBE_H
#define WF_CENSUS_PROBE_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <fcntl.h>
#include <sys/syscall.h>

typedef struct WfCensusGrowRec WfCensusGrowRec;
struct WfCensusGrowRec
{
    const char* fn;
    uint32_t old_cap;
    uint32_t new_cap;
    uint32_t live;
    uint64_t alloc_bytes;
    uint64_t copy_bytes;
    uint64_t grow_used_after;
    uint8_t in_grow_slab;
};

static WfCensusGrowRec wf_c_grows[256];
static uint32_t wf_c_grow_cnt;

typedef struct WfCensusHwm WfCensusHwm;
struct WfCensusHwm
{
    uint32_t units;
    uint32_t max_elf_out_size;
    uint64_t max_src_len;
    uint32_t max_data_used;
    uint32_t max_rodata_used;
    uint32_t max_text_used;
    uint32_t max_ident_count;
    uint32_t max_macro_count;
    uint32_t max_str_pool_used;
    uint32_t max_pp_tok_used;
    uint32_t max_lazy_tok_used;
    uint32_t max_sym_count;
    uint32_t max_reloc_count;
    uint32_t max_data_reloc_count;
    uint32_t max_patch_count;
    uint32_t max_struct_count;
    uint32_t max_struct_field_count;
    uint32_t max_fn_sig_count;
    uint32_t max_lazy_proto_count;
    uint32_t max_inl_def_count;
    uint32_t max_inl_tok_used;
    uint32_t max_inl_data_used;
    uint32_t max_pp_tmpl_used;
    uint32_t max_pp_bc_used;
    uint32_t max_pp_plan_dep_used;
    uint32_t max_raw_byte_buf_used;
    uint32_t max_hdr_cache_count;
    uint32_t max_fn_sig_ext_used;
};

static WfCensusHwm wf_c_hwm;
static char** wf_c_envp;

static inline void wf_c_log_grow(const char* fn, uint32_t old_cap, uint32_t new_cap, uint32_t live,
                                 uint64_t alloc_bytes, uint64_t copy_bytes, uint64_t grow_used_after, uint8_t in_grow)
{
    if (wf_c_grow_cnt < 256u)
    {
        WfCensusGrowRec* const r = &wf_c_grows[wf_c_grow_cnt++];
        r->fn = fn;
        r->old_cap = old_cap;
        r->new_cap = new_cap;
        r->live = live;
        r->alloc_bytes = alloc_bytes;
        r->copy_bytes = copy_bytes;
        r->grow_used_after = grow_used_after;
        r->in_grow_slab = in_grow;
    }
}

static inline void wf_c_update_u32(uint32_t* dst, uint32_t val)
{
    if (val > *dst) { *dst = val; }
}

static inline void wf_c_update_u64(uint64_t* dst, uint64_t val)
{
    if (val > *dst) { *dst = val; }
}

static inline void wf_c_note_unit(const WfEngine* eng)
{
    wf_c_hwm.units += 1u;
    wf_c_update_u32(&wf_c_hwm.max_elf_out_size, eng->elf_out_size);
    wf_c_update_u64(&wf_c_hwm.max_src_len, eng->src_len);
    wf_c_update_u32(&wf_c_hwm.max_data_used, eng->data_used);
    wf_c_update_u32(&wf_c_hwm.max_rodata_used, eng->rodata_used);
    wf_c_update_u32(&wf_c_hwm.max_text_used, eng->text_used);
    wf_c_update_u32(&wf_c_hwm.max_ident_count, eng->ident_count);
    wf_c_update_u32(&wf_c_hwm.max_macro_count, eng->macro_count);
    wf_c_update_u32(&wf_c_hwm.max_str_pool_used, eng->str_pool_used);
    wf_c_update_u32(&wf_c_hwm.max_pp_tok_used, eng->pp_tok_used);
    wf_c_update_u32(&wf_c_hwm.max_lazy_tok_used, eng->lazy_tok_used);
    wf_c_update_u32(&wf_c_hwm.max_sym_count, eng->sym_count);
    wf_c_update_u32(&wf_c_hwm.max_reloc_count, eng->reloc_count);
    wf_c_update_u32(&wf_c_hwm.max_data_reloc_count, eng->data_reloc_count);
    wf_c_update_u32(&wf_c_hwm.max_patch_count, eng->patch_count);
    wf_c_update_u32(&wf_c_hwm.max_struct_count, eng->struct_count);
    wf_c_update_u32(&wf_c_hwm.max_struct_field_count, eng->struct_field_count);
    wf_c_update_u32(&wf_c_hwm.max_fn_sig_count, eng->fn_sig_count);
    wf_c_update_u32(&wf_c_hwm.max_lazy_proto_count, eng->lazy_proto_count);
    wf_c_update_u32(&wf_c_hwm.max_inl_def_count, eng->inl_def_count);
    wf_c_update_u32(&wf_c_hwm.max_inl_tok_used, eng->inl_tok_used);
    wf_c_update_u32(&wf_c_hwm.max_inl_data_used, eng->inl_data_used);
    wf_c_update_u32(&wf_c_hwm.max_pp_tmpl_used, eng->pp_tmpl_used);
    wf_c_update_u32(&wf_c_hwm.max_pp_bc_used, eng->pp_bc_used);
    wf_c_update_u32(&wf_c_hwm.max_pp_plan_dep_used, eng->pp_plan_dep_used);
    wf_c_update_u32(&wf_c_hwm.max_raw_byte_buf_used, eng->raw_byte_buf_used);
    wf_c_update_u32(&wf_c_hwm.max_hdr_cache_count, eng->hdr_cache_count);
    wf_c_update_u32(&wf_c_hwm.max_fn_sig_ext_used, eng->fn_sig_ext_used);
}

typedef struct WfCW WfCW;
struct WfCW
{
    int fd;
    char buf[4096];
    uint32_t len;
};

static inline void wfc_flush(WfCW* w)
{
    if (w->len > 0u && w->fd >= 0)
    {
        uint32_t off = 0u;
        while (off < w->len)
        {
            const ssize_t r = wf_sys_write(w->fd, w->buf + off, w->len - off);
            if (r <= 0) { break; }
            off += (uint32_t)r;
        }
        w->len = 0u;
    }
}

static inline void wfc_ch(WfCW* w, char c)
{
    if (w->len >= sizeof(w->buf)) { wfc_flush(w); }
    w->buf[w->len++] = c;
}

static inline void wfc_str(WfCW* w, const char* s)
{
    while (*s != '\0') { wfc_ch(w, *s++); }
}

static inline void wfc_u64(WfCW* w, uint64_t v)
{
    char tmp[32];
    uint32_t n = 0u;
    if (v == 0u) { tmp[n++] = '0'; }
    else
    {
        while (v != 0u) { tmp[n++] = (char)('0' + (v % 10u)); v /= 10u; }
    }
    while (n > 0u) { wfc_ch(w, tmp[--n]); }
}

static inline void wfc_hex(WfCW* w, uint64_t v)
{
    static const char hex[] = "0123456789abcdef";
    char tmp[20];
    uint32_t n = 0u;
    wfc_str(w, "0x");
    if (v == 0u) { tmp[n++] = '0'; }
    else
    {
        while (v != 0u) { tmp[n++] = hex[v & 15u]; v >>= 4; }
    }
    while (n > 0u) { wfc_ch(w, tmp[--n]); }
}

static inline int wfc_open_out(const char* prefix, const char* suffix)
{
    char path[1024];
    uint32_t n = 0u;
    while (prefix[n] != '\0' && n < 900u) { path[n] = prefix[n]; n += 1u; }
    uint32_t k = 0u;
    while (suffix[k] != '\0' && n < 1020u) { path[n++] = suffix[k++]; }
    path[n] = '\0';
    return wf_sys_open3(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
}

static inline const char* wfc_getenv(char** envp, const char* key)
{
    const char* res = NULL;
    if (envp != NULL)
    {
        uint32_t klen = 0u;
        while (key[klen] != '\0') { klen += 1u; }
        for (uint32_t i = 0u; envp[i] != NULL; i += 1u)
        {
            const char* const e = envp[i];
            bool match = true;
            for (uint32_t j = 0u; j < klen; j += 1u)
            {
                if (e[j] != key[j]) { match = false; break; }
            }
            if (match && e[klen] == '=')
            {
                res = e + klen + 1u;
                break;
            }
        }
    }
    return res;
}

static inline bool wfc_page_nonzero(const uint8_t* p)
{
    const uint64_t* const q = (const uint64_t*)p;
    uint64_t acc = 0u;
    for (uint32_t i = 0u; i < 512u; i += 8u)
    {
        acc |= q[i] | q[i + 1u] | q[i + 2u] | q[i + 3u] | q[i + 4u] | q[i + 5u] | q[i + 6u] | q[i + 7u];
        if (acc != 0u) { return true; }
    }
    return false;
}

static inline long wfc_mincore_safe(uintptr_t addr, size_t len, uint8_t* vec)
{
    const long r = wf_sys_call3(SYS_mincore, (long)addr, (long)len, (long)vec);
    if (r >= 0) { return r; }
    const size_t np = len >> 12;
    for (size_t i = 0u; i < np; i += 1u)
    {
        uint8_t b = 0u;
        const long pr = wf_sys_call3(SYS_mincore, (long)(addr + (i << 12)), 4096L, (long)&b);
        vec[i] = (pr >= 0) ? b : 0u;
    }
    return 0;
}

static const char* wfc_subregion_label(const WfEngine* eng, const char* arena, uintptr_t slot_va, uint64_t* out_sub_base)
{
    *out_sub_base = 0u;
    if (arena[0] == 's' && arena[1] == 'l' && arena[2] == 'a' && arena[3] == 'b' && arena[4] == '\0')
    {
        const uintptr_t inl_lo = (uintptr_t)eng->inl_data;
        const uintptr_t inl_hi = inl_lo + (uint64_t)eng->inl_tok_cap * 5u;
        if (eng->inl_data != NULL && slot_va >= (inl_lo & ~(uintptr_t)0x1fffffu) && slot_va < inl_hi &&
            inl_lo >= (uintptr_t)eng->slab.base && inl_lo < (uintptr_t)eng->slab.base + eng->slab.size)
        {
            *out_sub_base = inl_lo;
            return "inl_data";
        }
        const uintptr_t rb_lo = (uintptr_t)eng->raw_byte_buf;
        const uintptr_t rb_hi = rb_lo + eng->raw_byte_buf_cap;
        if (eng->raw_byte_buf != NULL && slot_va >= rb_lo && slot_va < rb_hi)
        {
            *out_sub_base = rb_lo;
            return "raw_byte_buf";
        }
        const uintptr_t ds_lo = (uintptr_t)eng->data_sec;
        const uintptr_t ds_hi = ds_lo + eng->data_cap;
        if (eng->data_sec != NULL && slot_va >= ds_lo && slot_va < ds_hi)
        {
            *out_sub_base = ds_lo;
            return "data_sec";
        }
        const uintptr_t ro_lo = (uintptr_t)eng->rodata;
        const uintptr_t ro_hi = ro_lo + eng->rodata_cap;
        if (eng->rodata != NULL && slot_va + 0x200000u > ro_lo && slot_va < ro_hi)
        {
            *out_sub_base = ro_lo;
            return "rodata";
        }
        const uintptr_t eo_lo = (uintptr_t)eng->elf_slab_out;
        const uintptr_t eo_hi = eo_lo + eng->elf_out_cap;
        if (eng->elf_slab_out != NULL && eo_lo >= (uintptr_t)eng->slab.base &&
            eo_lo < (uintptr_t)eng->slab.base + eng->slab.size && slot_va >= eo_lo && slot_va < eo_hi)
        {
            *out_sub_base = eo_lo;
            return "elf_slab_out";
        }
        *out_sub_base = (uintptr_t)eng->slab.base;
        return "general";
    }
    if (arena[0] == 's' && arena[1] == 'r' && arena[2] == 'c' && arena[3] == '_' && arena[4] == 'a')
    {
        const uintptr_t sa = (uintptr_t)eng->src_arena;
        const uintptr_t vfs = sa + BUSTER_WF_VFS_ARENA_BASE;
        if (slot_va < vfs)
        {
            *out_sub_base = sa;
            return "main_src";
        }
        if (slot_va >= sa + eng->src_map_limit)
        {
            *out_sub_base = sa + eng->src_map_limit;
            return "mmap_hdrs";
        }
        if (eng->vfs_hole_end > eng->vfs_hole_start &&
            slot_va >= vfs + eng->vfs_hole_start && slot_va < vfs + eng->vfs_hole_end)
        {
            *out_sub_base = vfs + eng->vfs_hole_start;
            return "vfs_hole_elf_or_tile";
        }
        if (slot_va == vfs)
        {
            *out_sub_base = vfs;
            return "vfs_slab_2m";
        }
        *out_sub_base = vfs;
        return "vfs_text";
    }
    return "self";
}

static void wfc_scan_arena(WfCW* wa, WfCW* wt, const WfEngine* eng, const char* name,
                           uintptr_t raw_base, uintptr_t aligned_base, uint64_t mapped_bytes,
                           uint64_t hwm_bytes, bool can_read_nz, bool emit_thps)
{
    if (raw_base == 0u || mapped_bytes == 0u)
    {
        wfc_str(wa, name); wfc_str(wa, "\t0x0\t0x0\t0\t0\t0\t0\t0\t0\t0\t0\n");
        return;
    }
    const uintptr_t lo = raw_base & ~(uintptr_t)4095u;
    const uintptr_t hi = (raw_base + mapped_bytes + 4095u) & ~(uintptr_t)4095u;
    const uintptr_t first_2m = lo & ~(uintptr_t)0x1fffffu;
    uint64_t total_res_4k = 0u;
    uint64_t total_nz_4k = 0u;
    uint64_t full_2m_slots = 0u;
    uint64_t max_nz_off = 0u;
    uint8_t mc[512];

    for (uintptr_t s2 = first_2m; s2 < hi; s2 += 0x200000u)
    {
        const uintptr_t cl = s2 < lo ? lo : s2;
        const uintptr_t ch = (s2 + 0x200000u) > hi ? hi : (s2 + 0x200000u);
        const size_t slen = (size_t)(ch - cl);
        const uint32_t np = (uint32_t)(slen >> 12);
        if (np == 0u) { continue; }
        (void)wfc_mincore_safe(cl, slen, mc);
        uint32_t res = 0u;
        uint32_t nz = 0u;
        for (uint32_t i = 0u; i < np; i += 1u)
        {
            if ((mc[i] & 1u) != 0u)
            {
                res += 1u;
                if (can_read_nz && wfc_page_nonzero((const uint8_t*)(cl + ((uintptr_t)i << 12))))
                {
                    nz += 1u;
                    const uint64_t end_off = (uint64_t)(cl + ((uintptr_t)(i + 1u) << 12) - raw_base);
                    if (end_off > max_nz_off) { max_nz_off = end_off; }
                }
            }
        }
        total_res_4k += res;
        total_nz_4k += nz;
        if (res == 512u && np == 512u) { full_2m_slots += 1u; }
        if (emit_thps && wt != NULL && res > 0u)
        {
            uint64_t sub_base = 0u;
            const char* const sub = wfc_subregion_label(eng, name, s2, &sub_base);
            const int64_t rel_al = (int64_t)cl - (int64_t)aligned_base;
            const uint64_t rel_raw = (uint64_t)(cl - raw_base);
            const uint64_t sub_off = (sub_base != 0u && cl >= sub_base) ? (uint64_t)(cl - sub_base) : 0u;
            wfc_str(wt, name); wfc_ch(wt, '\t');
            wfc_str(wt, sub); wfc_ch(wt, '\t');
            wfc_hex(wt, s2); wfc_ch(wt, '\t');
            wfc_hex(wt, cl); wfc_ch(wt, '\t');
            if (rel_al < 0) { wfc_ch(wt, '-'); wfc_u64(wt, (uint64_t)(-rel_al)); }
            else { wfc_u64(wt, (uint64_t)rel_al); }
            wfc_ch(wt, '\t');
            wfc_u64(wt, rel_raw); wfc_ch(wt, '\t');
            wfc_u64(wt, sub_off); wfc_ch(wt, '\t');
            wfc_u64(wt, slen); wfc_ch(wt, '\t');
            wfc_u64(wt, np); wfc_ch(wt, '\t');
            wfc_u64(wt, res); wfc_ch(wt, '\t');
            wfc_u64(wt, nz); wfc_ch(wt, '\n');
        }
    }

    wfc_str(wa, name); wfc_ch(wa, '\t');
    wfc_hex(wa, raw_base); wfc_ch(wa, '\t');
    wfc_hex(wa, aligned_base); wfc_ch(wa, '\t');
    wfc_u64(wa, mapped_bytes); wfc_ch(wa, '\t');
    wfc_u64(wa, hwm_bytes); wfc_ch(wa, '\t');
    wfc_u64(wa, total_res_4k); wfc_ch(wa, '\t');
    wfc_u64(wa, total_res_4k * 4096u); wfc_ch(wa, '\t');
    wfc_u64(wa, total_nz_4k); wfc_ch(wa, '\t');
    wfc_u64(wa, total_nz_4k * 4096u); wfc_ch(wa, '\t');
    wfc_u64(wa, full_2m_slots); wfc_ch(wa, '\t');
    wfc_u64(wa, max_nz_off); wfc_ch(wa, '\n');
}

static void wfc_kv_u64(WfCW* w, const char* k, uint64_t v)
{
    wfc_str(w, k); wfc_ch(w, '\t'); wfc_u64(w, v); wfc_ch(w, '\n');
}

static void wfc_kv_hex(WfCW* w, const char* k, uint64_t v)
{
    wfc_str(w, k); wfc_ch(w, '\t'); wfc_hex(w, v); wfc_ch(w, '\n');
}

static void wfc_dump_vfs_table(WfCW* w, const char* name, const void* ptr, uint64_t bytes, uintptr_t vfs_base)
{
    const uintptr_t p = (uintptr_t)ptr;
    if (p >= vfs_base && p < vfs_base + BUSTER_WF_HUGE_PAGE)
    {
        wfc_str(w, "vfs_table:"); wfc_str(w, name); wfc_ch(w, '\t');
        wfc_u64(w, (uint64_t)(p - vfs_base)); wfc_ch(w, '\t');
        wfc_u64(w, bytes); wfc_ch(w, '\n');
    }
}

static void wfc_dump_slab_table(WfCW* w, const char* name, const void* ptr, uint64_t bytes)
{
    if (ptr == NULL || bytes == 0u) { return; }
    const uintptr_t lo = (uintptr_t)ptr & ~(uintptr_t)4095u;
    const uintptr_t hi = ((uintptr_t)ptr + bytes + 4095u) & ~(uintptr_t)4095u;
    uint64_t res = 0u;
    uint64_t nz = 0u;
    uint8_t mc[512];
    for (uintptr_t a = lo; a < hi; a += 0x200000u)
    {
        const uintptr_t ch = (a + 0x200000u) > hi ? hi : (a + 0x200000u);
        const size_t slen = (size_t)(ch - a);
        const uint32_t np = (uint32_t)(slen >> 12);
        (void)wfc_mincore_safe(a, slen, mc);
        for (uint32_t i = 0u; i < np; i += 1u)
        {
            if ((mc[i] & 1u) != 0u)
            {
                res += 1u;
                if (wfc_page_nonzero((const uint8_t*)(a + ((uintptr_t)i << 12)))) { nz += 1u; }
            }
        }
    }
    wfc_str(w, "med_slab:"); wfc_str(w, name); wfc_ch(w, '\t');
    wfc_u64(w, bytes); wfc_ch(w, '\t');
    wfc_u64(w, res); wfc_ch(w, '\t');
    wfc_u64(w, nz); wfc_ch(w, '\n');
}

static void wf_census_dump(const WfEngine* eng, const void* cli_ptr, uint64_t cli_sz, const uint8_t* prebuf, uint64_t prebuf_sz,
                           uint32_t init_flags, char** envp)
{
    const char* const prefix = wfc_getenv(envp, "WF_CENSUS_PREFIX");
    if (prefix == NULL || prefix[0] == '\0') { return; }

    // 1. Copy /proc/self/smaps immediately with zero heap/mmap/glibc side effects.
    {
        const int sfd = wf_sys_open2("/proc/self/smaps", O_RDONLY);
        const int ofd = wfc_open_out(prefix, ".smaps.txt");
        if (sfd >= 0 && ofd >= 0)
        {
            char buf[4096];
            for (;;)
            {
                const ssize_t n = wf_sys_read(sfd, buf, sizeof(buf));
                if (n <= 0) { break; }
                ssize_t off = 0;
                while (off < n)
                {
                    const ssize_t wr = wf_sys_write(ofd, buf + off, (size_t)(n - off));
                    if (wr <= 0) { break; }
                    off += wr;
                }
            }
        }
        if (sfd >= 0) { (void)wf_sys_close(sfd); }
        if (ofd >= 0) { (void)wf_sys_close(ofd); }
    }

    // 2. Scan every arena and 2 MiB slot via raw SYS_mincore.
    WfCW wa = { wfc_open_out(prefix, ".arenas.tsv"), { 0 }, 0u };
    WfCW wt = { wfc_open_out(prefix, ".thps.tsv"), { 0 }, 0u };
    wfc_str(&wa, "arena\traw_addr\taligned_addr\tmapped_bytes\thwm_bytes\tmincore_res_4k\tmincore_res_bytes\tnonzero_4k\tnonzero_bytes\tfull_2m_slots\tmax_nz_off\n");
    wfc_str(&wt, "arena\tsubregion\tslot_2m_va\tclip_va\trel_aligned_off\trel_raw_off\tsub_off\tslot_bytes\tslot_4k_pages\tmincore_res_4k\tnonzero_4k\n");

    wfc_scan_arena(&wa, &wt, eng, "static_eng_bss", (uintptr_t)eng, (uintptr_t)eng, sizeof(*eng), sizeof(*eng), true, true);
    wfc_scan_arena(&wa, &wt, eng, "static_cli_bss", (uintptr_t)cli_ptr, (uintptr_t)cli_ptr, cli_sz, cli_sz, true, true);
    wfc_scan_arena(&wa, &wt, eng, "static_prebuf_bss", (uintptr_t)prebuf, (uintptr_t)prebuf, prebuf_sz, prebuf_sz, true, true);

    const uintptr_t hot_raw = (uintptr_t)eng->hot_slab.base;
    const uintptr_t hot_al = (hot_raw != 0u && eng->hot_slab.size >= BUSTER_WF_HUGE_PAGE && !eng->small_unit)
                                 ? ((hot_raw + BUSTER_WF_HUGE_PAGE - 1u) & ~(uintptr_t)(BUSTER_WF_HUGE_PAGE - 1u))
                                 : hot_raw;
    const uint64_t hot_hwm = (hot_raw != 0u && eng->hot_slab.used >= (uint64_t)(hot_al - hot_raw))
                                 ? (eng->hot_slab.used - (uint64_t)(hot_al - hot_raw)) : 0u;
    wfc_scan_arena(&wa, &wt, eng, "hot_slab", hot_raw, hot_al, eng->hot_slab.size, hot_hwm, true, true);

    const uintptr_t work_raw = (uintptr_t)eng->work_slab.base;
    const uintptr_t work_al = (work_raw != 0u)
                                  ? ((work_raw + BUSTER_WF_HUGE_PAGE - 1u) & ~(uintptr_t)(BUSTER_WF_HUGE_PAGE - 1u))
                                  : 0u;
    const uint64_t work_hwm = (work_raw != 0u && eng->work_slab.used >= (uint64_t)(work_al - work_raw))
                                  ? (eng->work_slab.used - (uint64_t)(work_al - work_raw)) : 0u;
    wfc_scan_arena(&wa, &wt, eng, "work_slab", work_raw, work_al, eng->work_slab.size, work_hwm, true, true);

    const uintptr_t dense_raw = (uintptr_t)eng->dense_slab.base;
    const uintptr_t dense_al = (dense_raw != 0u)
                                   ? ((dense_raw + BUSTER_WF_HUGE_PAGE - 1u) & ~(uintptr_t)(BUSTER_WF_HUGE_PAGE - 1u))
                                   : 0u;
    const uint64_t dense_hwm = (dense_raw != 0u && eng->dense_slab.used >= (uint64_t)(dense_al - dense_raw))
                                   ? (eng->dense_slab.used - (uint64_t)(dense_al - dense_raw)) : 0u;
    wfc_scan_arena(&wa, &wt, eng, "dense_slab", dense_raw, dense_al, eng->dense_slab.size, dense_hwm, true, true);

    wfc_scan_arena(&wa, &wt, eng, "slab", (uintptr_t)eng->slab.base, (uintptr_t)eng->slab.base,
                   eng->slab.size, eng->slab.used, true, true);
    if (eng->inl_data != NULL)
    {
        wfc_scan_arena(&wa, NULL, eng, "sub.inl_data", (uintptr_t)eng->inl_data, (uintptr_t)eng->inl_data,
                       (uint64_t)eng->inl_tok_cap * 5u, (uint64_t)wf_c_hwm.max_inl_tok_used * 5u, true, false);
    }
    if (eng->raw_byte_buf != NULL)
    {
        wfc_scan_arena(&wa, NULL, eng, "sub.raw_byte_buf", (uintptr_t)eng->raw_byte_buf, (uintptr_t)eng->raw_byte_buf,
                       eng->raw_byte_buf_cap, wf_c_hwm.max_raw_byte_buf_used, true, false);
    }
    if (eng->data_sec != NULL)
    {
        wfc_scan_arena(&wa, NULL, eng, "sub.data_sec", (uintptr_t)eng->data_sec, (uintptr_t)eng->data_sec,
                       eng->data_cap, wf_c_hwm.max_data_used, true, false);
    }
    if (eng->rodata != NULL)
    {
        wfc_scan_arena(&wa, NULL, eng, "sub.rodata", (uintptr_t)eng->rodata, (uintptr_t)eng->rodata,
                       eng->rodata_cap, wf_c_hwm.max_rodata_used, true, false);
    }
    if (eng->elf_slab_out != NULL)
    {
        wfc_scan_arena(&wa, NULL, eng, "sub.elf_slab_out", (uintptr_t)eng->elf_slab_out, (uintptr_t)eng->elf_slab_out,
                       eng->elf_out_cap, wf_c_hwm.max_elf_out_size, true, false);
    }
    if (eng->tile != NULL)
    {
        wfc_scan_arena(&wa, NULL, eng, "sub.tile", (uintptr_t)eng->tile, (uintptr_t)eng->tile,
                       sizeof(WfTile), sizeof(WfTile), true, false);
    }
    if (eng->lazy_tile != NULL)
    {
        wfc_scan_arena(&wa, NULL, eng, "sub.lazy_tile", (uintptr_t)eng->lazy_tile, (uintptr_t)eng->lazy_tile,
                       sizeof(WfTile), sizeof(WfTile), true, false);
    }

    const uint64_t sa_hwm = (uint64_t)eng->vfs_used + (uint64_t)wf_c_hwm.max_src_len;
    wfc_scan_arena(&wa, &wt, eng, "src_arena", (uintptr_t)eng->src_arena_raw, (uintptr_t)eng->src_arena,
                   eng->src_arena_map_sz, sa_hwm, true, true);
    if (eng->src_arena != NULL)
    {
        const uintptr_t vfs_base = (uintptr_t)eng->src_arena + BUSTER_WF_VFS_ARENA_BASE;
        wfc_scan_arena(&wa, NULL, eng, "sub.src_main", (uintptr_t)eng->src_arena, (uintptr_t)eng->src_arena,
                       BUSTER_WF_VFS_ARENA_BASE, wf_c_hwm.max_src_len, true, false);
        wfc_scan_arena(&wa, NULL, eng, "sub.vfs_slab_2m", vfs_base, vfs_base,
                       BUSTER_WF_HUGE_PAGE, eng->vfs_used < BUSTER_WF_HUGE_PAGE ? eng->vfs_used : BUSTER_WF_HUGE_PAGE, true, false);
        wfc_scan_arena(&wa, NULL, eng, "sub.vfs_all", vfs_base, vfs_base,
                       eng->src_arena_cap - BUSTER_WF_VFS_ARENA_BASE, eng->vfs_used, true, false);
    }

    if (eng->elf_map != NULL)
    {
        wfc_scan_arena(&wa, &wt, eng, "elf_map", (uintptr_t)eng->elf_map, (uintptr_t)eng->elf_map,
                       eng->elf_map_cap, eng->elf_map_file_size, false, true);
    }
    else
    {
        wfc_scan_arena(&wa, &wt, eng, "elf_map", 0u, 0u, 0u, 0u, false, true);
    }

    const uintptr_t grow_raw = (uintptr_t)eng->grow_slab.base;
    const uintptr_t grow_al = (grow_raw != 0u)
                                  ? ((grow_raw + BUSTER_WF_HUGE_PAGE - 1u) & ~(uintptr_t)(BUSTER_WF_HUGE_PAGE - 1u))
                                  : 0u;
    const uint64_t grow_hwm = (grow_raw != 0u && eng->grow_slab.used >= (uint64_t)(grow_al - grow_raw))
                                  ? (eng->grow_slab.used - (uint64_t)(grow_al - grow_raw)) : 0u;
    wfc_scan_arena(&wa, &wt, eng, "grow_slab", grow_raw, grow_al, eng->grow_slab.size, grow_hwm, true, true);

    if (eng->pre_pool != NULL)
    {
        const uint64_t store_off = ((uint64_t)sizeof(WfPrePool) + 63u) & ~UINT64_C(63);
        wfc_scan_arena(&wa, &wt, eng, "pre_pool", (uintptr_t)eng->pre_pool->map_raw, (uintptr_t)eng->pre_pool,
                       eng->pre_pool->map_sz, store_off + eng->pre_pool->store_used, true, true);
        wfc_scan_arena(&wa, &wt, eng, "xm", (uintptr_t)eng->pre_pool->scratch, (uintptr_t)eng->pre_pool->scratch,
                       (uint64_t)BUSTER_WF_MAX_IDENTS * 40u, 0u, true, true);
    }
    else
    {
        wfc_scan_arena(&wa, &wt, eng, "pre_pool", 0u, 0u, 0u, 0u, true, true);
        wfc_scan_arena(&wa, &wt, eng, "xm", 0u, 0u, 0u, 0u, true, true);
    }

    if (eng->hdr_pool != NULL)
    {
        wfc_scan_arena(&wa, &wt, eng, "hdr_pool", (uintptr_t)eng->hdr_pool->map_raw, (uintptr_t)eng->hdr_pool,
                       eng->hdr_pool->map_sz, sizeof(WfHdrReplayPool), true, true);
    }
    else
    {
        wfc_scan_arena(&wa, &wt, eng, "hdr_pool", 0u, 0u, 0u, 0u, true, true);
    }

    wfc_scan_arena(&wa, &wt, eng, "fn_sig_ext", (uintptr_t)eng->fn_sig_ext_types, (uintptr_t)eng->fn_sig_ext_types,
                   eng->fn_sig_ext_types != NULL ? (uint64_t)BUSTER_WF_FN_SIG_EXT_CAP * sizeof(uint32_t) : 0u,
                   (uint64_t)wf_c_hwm.max_fn_sig_ext_used * sizeof(uint32_t), true, true);

    if (eng->t1s_heap)
    {
        wfc_scan_arena(&wa, &wt, eng, "t1s_heap", (uintptr_t)eng->t1s_sets, (uintptr_t)eng->t1s_sets,
                       eng->t1s_heap_bytes, eng->t1s_heap_bytes, true, true);
    }
    if (eng->t1_heap)
    {
        wfc_scan_arena(&wa, &wt, eng, "t1_heap", (uintptr_t)eng->t1_sets, (uintptr_t)eng->t1_sets,
                       eng->t1_heap_bytes, eng->t1_heap_bytes, true, true);
    }

    wfc_flush(&wa); if (wa.fd >= 0) { (void)wf_sys_close(wa.fd); }
    wfc_flush(&wt); if (wt.fd >= 0) { (void)wf_sys_close(wt.fd); }

    // 3. Write grows.tsv
    WfCW wg = { wfc_open_out(prefix, ".grows.tsv"), { 0 }, 0u };
    wfc_str(&wg, "idx\tfunc\told_cap\tnew_cap\tlive\talloc_bytes\tcopy_bytes\tgrow_slab_used_after\tin_grow_slab\n");
    for (uint32_t i = 0u; i < wf_c_grow_cnt; i += 1u)
    {
        const WfCensusGrowRec* const r = &wf_c_grows[i];
        wfc_u64(&wg, i); wfc_ch(&wg, '\t');
        wfc_str(&wg, r->fn); wfc_ch(&wg, '\t');
        wfc_u64(&wg, r->old_cap); wfc_ch(&wg, '\t');
        wfc_u64(&wg, r->new_cap); wfc_ch(&wg, '\t');
        wfc_u64(&wg, r->live); wfc_ch(&wg, '\t');
        wfc_u64(&wg, r->alloc_bytes); wfc_ch(&wg, '\t');
        wfc_u64(&wg, r->copy_bytes); wfc_ch(&wg, '\t');
        wfc_u64(&wg, r->grow_used_after); wfc_ch(&wg, '\t');
        wfc_u64(&wg, r->in_grow_slab); wfc_ch(&wg, '\n');
    }
    wfc_flush(&wg); if (wg.fd >= 0) { (void)wf_sys_close(wg.fd); }

    // 4. Write meta.tsv (including exact MEDIUM_UNIT vfs_slab table breakdown for #5349)
    WfCW wm = { wfc_open_out(prefix, ".meta.tsv"), { 0 }, 0u };
    wfc_str(&wm, "key\tvalue\n");
    wfc_kv_hex(&wm, "init_flags", init_flags);
    wfc_kv_u64(&wm, "is_small", (init_flags & BUSTER_WF_INIT_SMALL_UNIT) != 0u);
    wfc_kv_u64(&wm, "is_medium", (init_flags & BUSTER_WF_INIT_MEDIUM_UNIT) != 0u);
    wfc_kv_u64(&wm, "is_dense_tile", (init_flags & BUSTER_WF_INIT_DENSE_TILE) != 0u);
    wfc_kv_u64(&wm, "is_large_single", (init_flags & BUSTER_WF_INIT_LARGE_SINGLE) != 0u);
    wfc_kv_u64(&wm, "is_large_4m", (init_flags & BUSTER_WF_INIT_LARGE_4M) != 0u);
    wfc_kv_u64(&wm, "is_unity", (init_flags & BUSTER_WF_INIT_UNITY) != 0u);
    wfc_kv_u64(&wm, "is_batch", (init_flags & BUSTER_WF_INIT_BATCH) != 0u);
    wfc_kv_u64(&wm, "is_direct_elf", (init_flags & BUSTER_WF_INIT_DIRECT_ELF) != 0u);
    wfc_kv_u64(&wm, "wf_libc_late", wf_libc_late ? 1u : 0u);
    wfc_kv_u64(&wm, "units", wf_c_hwm.units);
    wfc_kv_u64(&wm, "sizeof_WfEngine", sizeof(WfEngine));
    wfc_kv_u64(&wm, "sizeof_WfCli", cli_sz);
    wfc_kv_u64(&wm, "sizeof_WfTile", sizeof(WfTile));
    wfc_kv_u64(&wm, "sizeof_WfPrePool", sizeof(WfPrePool));
    wfc_kv_u64(&wm, "sizeof_WfHdrReplayPool", sizeof(WfHdrReplayPool));
    wfc_kv_u64(&wm, "vfs_floor", eng->vfs_floor);
    wfc_kv_u64(&wm, "vfs_free_tail_after_init", eng->vfs_floor <= BUSTER_WF_HUGE_PAGE ? (BUSTER_WF_HUGE_PAGE - eng->vfs_floor) : 0u);
    wfc_kv_u64(&wm, "vfs_used", eng->vfs_used);
    wfc_kv_u64(&wm, "vfs_free_tail_after_compile", eng->vfs_used <= BUSTER_WF_HUGE_PAGE ? (BUSTER_WF_HUGE_PAGE - eng->vfs_used) : 0u);
    wfc_kv_u64(&wm, "vfs_hole_start", eng->vfs_hole_start);
    wfc_kv_u64(&wm, "vfs_hole_end", eng->vfs_hole_end);
    wfc_kv_u64(&wm, "vfs_populated", eng->vfs_populated);
    wfc_kv_u64(&wm, "vfs_count", eng->vfs_count);
    wfc_kv_u64(&wm, "src_arena_cap", eng->src_arena_cap);
    wfc_kv_u64(&wm, "src_arena_used", eng->src_arena_used);
    wfc_kv_u64(&wm, "src_map_limit", eng->src_map_limit);
    wfc_kv_u64(&wm, "mmap_hdr_bytes", eng->src_arena_cap - eng->src_map_limit);
    wfc_kv_u64(&wm, "t1s_shift", eng->t1s_shift);
    wfc_kv_u64(&wm, "t1_shift", eng->t1_shift);
    wfc_kv_u64(&wm, "t1l_mask_plus1", eng->t1l_mask + 1u);
    wfc_kv_u64(&wm, "t1s_used", eng->t1s_used);
    wfc_kv_u64(&wm, "t1_used", eng->t1_used);
    wfc_kv_u64(&wm, "ident_cap", eng->ident_cap);
    wfc_kv_u64(&wm, "max_ident_count", wf_c_hwm.max_ident_count);
    wfc_kv_u64(&wm, "macro_cap", eng->macro_cap);
    wfc_kv_u64(&wm, "max_macro_count", wf_c_hwm.max_macro_count);
    wfc_kv_u64(&wm, "str_pool_cap", eng->str_pool_cap);
    wfc_kv_u64(&wm, "max_str_pool_used", wf_c_hwm.max_str_pool_used);
    wfc_kv_u64(&wm, "pp_tok_cap", eng->pp_tok_cap);
    wfc_kv_u64(&wm, "max_pp_tok_used", wf_c_hwm.max_pp_tok_used);
    wfc_kv_u64(&wm, "lazy_tok_cap", eng->lazy_tok_cap);
    wfc_kv_u64(&wm, "max_lazy_tok_used", wf_c_hwm.max_lazy_tok_used);
    wfc_kv_u64(&wm, "sym_cap", eng->sym_cap);
    wfc_kv_u64(&wm, "max_sym_count", wf_c_hwm.max_sym_count);
    wfc_kv_u64(&wm, "reloc_cap", eng->reloc_cap);
    wfc_kv_u64(&wm, "max_reloc_count", wf_c_hwm.max_reloc_count);
    wfc_kv_u64(&wm, "data_reloc_cap", eng->data_reloc_cap);
    wfc_kv_u64(&wm, "max_data_reloc_count", wf_c_hwm.max_data_reloc_count);
    wfc_kv_u64(&wm, "patch_cap", eng->patch_cap);
    wfc_kv_u64(&wm, "max_patch_count", wf_c_hwm.max_patch_count);
    wfc_kv_u64(&wm, "struct_cap", eng->struct_cap);
    wfc_kv_u64(&wm, "max_struct_count", wf_c_hwm.max_struct_count);
    wfc_kv_u64(&wm, "struct_field_cap", eng->struct_field_cap);
    wfc_kv_u64(&wm, "max_struct_field_count", wf_c_hwm.max_struct_field_count);
    wfc_kv_u64(&wm, "fn_sig_cap", eng->fn_sig_cap);
    wfc_kv_u64(&wm, "max_fn_sig_count", wf_c_hwm.max_fn_sig_count);
    wfc_kv_u64(&wm, "lazy_proto_cap", eng->lazy_proto_cap);
    wfc_kv_u64(&wm, "max_lazy_proto_count", wf_c_hwm.max_lazy_proto_count);
    wfc_kv_u64(&wm, "inl_def_cap", eng->inl_def_cap);
    wfc_kv_u64(&wm, "max_inl_def_count", wf_c_hwm.max_inl_def_count);
    wfc_kv_u64(&wm, "inl_tok_cap", eng->inl_tok_cap);
    wfc_kv_u64(&wm, "max_inl_tok_used", wf_c_hwm.max_inl_tok_used);
    wfc_kv_u64(&wm, "max_inl_data_used", wf_c_hwm.max_inl_data_used);
    wfc_kv_u64(&wm, "pp_tmpl_cap", eng->pp_tmpl_cap);
    wfc_kv_u64(&wm, "max_pp_tmpl_used", wf_c_hwm.max_pp_tmpl_used);
    wfc_kv_u64(&wm, "pp_bc_cap", eng->pp_bc_cap);
    wfc_kv_u64(&wm, "max_pp_bc_used", wf_c_hwm.max_pp_bc_used);
    wfc_kv_u64(&wm, "pp_plan_dep_cap", eng->pp_plan_dep_cap);
    wfc_kv_u64(&wm, "max_pp_plan_dep_used", wf_c_hwm.max_pp_plan_dep_used);
    wfc_kv_u64(&wm, "max_data_used", wf_c_hwm.max_data_used);
    wfc_kv_u64(&wm, "max_rodata_used", wf_c_hwm.max_rodata_used);
    wfc_kv_u64(&wm, "max_text_used", wf_c_hwm.max_text_used);
    wfc_kv_u64(&wm, "max_elf_out_size", wf_c_hwm.max_elf_out_size);
    wfc_kv_u64(&wm, "max_raw_byte_buf_used", wf_c_hwm.max_raw_byte_buf_used);
    wfc_kv_u64(&wm, "max_hdr_cache_count", wf_c_hwm.max_hdr_cache_count);
    wfc_kv_u64(&wm, "max_src_len", wf_c_hwm.max_src_len);
    wfc_kv_u64(&wm, "grow_count", wf_c_grow_cnt);
    if (eng->pre_pool != NULL)
    {
        wfc_kv_u64(&wm, "pre_pool_entries", eng->pre_pool->entry_count);
        wfc_kv_u64(&wm, "pre_pool_store_used", eng->pre_pool->store_used);
        wfc_kv_u64(&wm, "pre_pool_captured", eng->pre_pool->captured);
        wfc_kv_u64(&wm, "pre_pool_restored", eng->pre_pool->restored);
    }
    if (eng->hdr_pool != NULL)
    {
        wfc_kv_u64(&wm, "hdr_pool_vars", eng->hdr_pool->var_count);
        wfc_kv_u64(&wm, "hdr_pool_tok_used", eng->hdr_pool->tok_used);
        wfc_kv_u64(&wm, "hdr_pool_str_used", eng->hdr_pool->str_used);
    }
    if ((init_flags & BUSTER_WF_INIT_MEDIUM_UNIT) != 0u && eng->src_arena != NULL)
    {
        const uintptr_t vb = (uintptr_t)eng->src_arena + BUSTER_WF_VFS_ARENA_BASE;
        wfc_dump_vfs_table(&wm, "t1s_sets", eng->t1s_sets, (uint64_t)(1u << eng->t1s_shift) * sizeof(WfT1Set8), vb);
        wfc_dump_vfs_table(&wm, "t1_sets", eng->t1_sets, (uint64_t)(1u << eng->t1_shift) * sizeof(WfT1Set), vb);
        wfc_dump_vfs_table(&wm, "member_l1", eng->member_l1, (uint64_t)BUSTER_WF_MEMB_L1_SIZE * sizeof(WfMemberCache), vb);
        wfc_dump_vfs_table(&wm, "l2_idents", eng->l2_idents, (uint64_t)BUSTER_WF_L2_SETS * sizeof(WfL2Set), vb);
        wfc_dump_vfs_table(&wm, "members", eng->members, (uint64_t)BUSTER_WF_MEMB_SETS * sizeof(WfMemberSet), vb);
        wfc_dump_vfs_table(&wm, "vfs_ht", eng->vfs_ht, (uint64_t)BUSTER_WF_VFS_HT_SIZE * sizeof(uint16_t), vb);
        wfc_dump_vfs_table(&wm, "label_off", eng->label_off, (uint64_t)(BUSTER_WF_MAX_LABELS + 1u) * sizeof(uint32_t), vb);
        wfc_dump_vfs_table(&wm, "t1_long", eng->t1_long, (uint64_t)(eng->t1l_mask + 1u) * sizeof(WfT1LongEntry), vb);
        wfc_dump_vfs_table(&wm, "hdr_cache", eng->hdr_cache, (uint64_t)BUSTER_WF_MAX_HDR_CACHE * sizeof(WfHdrCacheEntry), vb);
        wfc_dump_vfs_table(&wm, "hdr_ino_ht", eng->hdr_ino_ht, (uint64_t)BUSTER_WF_HDR_HT_SIZE * sizeof(uint16_t), vb);
        wfc_dump_vfs_table(&wm, "hdr_ino_slots", eng->hdr_ino_slots, (uint64_t)BUSTER_WF_MAX_HDR_CACHE * sizeof(uint16_t), vb);
        wfc_dump_vfs_table(&wm, "hdr_ang_ht", eng->hdr_ang_ht, (uint64_t)BUSTER_WF_HDR_HT_SIZE * sizeof(uint16_t), vb);
        wfc_dump_vfs_table(&wm, "hdr_ang_slots", eng->hdr_ang_slots, (uint64_t)BUSTER_WF_MAX_HDR_CACHE * sizeof(uint16_t), vb);
        wfc_dump_vfs_table(&wm, "vfs_ino_ht", eng->vfs_ino_ht, (uint64_t)BUSTER_WF_VFS_HT_SIZE * sizeof(uint16_t), vb);
        wfc_dump_vfs_table(&wm, "cur_dir_blooms", eng->cur_dir_blooms, (uint64_t)BUSTER_WF_CUR_DIR_SLOTS * sizeof(WfCurDirBloom), vb);
        wfc_dump_vfs_table(&wm, "cur_dir_paths", eng->cur_dir_paths, (uint64_t)BUSTER_WF_CUR_DIR_SLOTS * BUSTER_WF_CUR_DIR_PATH_MAX, vb);
        wfc_dump_vfs_table(&wm, "switch_cases", eng->switch_cases, 2048u * sizeof(WfSwitchCase), vb);
        wfc_dump_vfs_table(&wm, "arr_info", eng->arr_info, (uint64_t)BUSTER_WF_MAX_ARRAYS * sizeof(WfArrayInfo), vb);
        wfc_dump_vfs_table(&wm, "pp_plan_dep_bits", eng->pp_plan_dep_bits, (uint64_t)(BUSTER_WF_MAX_IDENTS / 64u) * sizeof(uint64_t), vb);
        wfc_dump_vfs_table(&wm, "pp_tmpl_buf", eng->pp_tmpl_buf, 2048u * sizeof(WfFlatTok), vb);
        wfc_dump_vfs_table(&wm, "arr_ht", eng->arr_ht, 4096u * sizeof(uint16_t), vb);
        wfc_dump_vfs_table(&wm, "arr_ht_slots", eng->arr_ht_slots, (uint64_t)BUSTER_WF_MAX_ARRAYS * sizeof(uint16_t), vb);
        wfc_dump_vfs_table(&wm, "sym_dirty_ids", eng->sym_dirty_ids, 2048u * sizeof(uint32_t), vb);
        wfc_dump_vfs_table(&wm, "tag_dirty_ids", eng->tag_dirty_ids, 1024u * sizeof(uint32_t), vb);
        wfc_dump_vfs_table(&wm, "bind_dirty_ids", eng->bind_dirty_ids, 4096u * sizeof(uint32_t), vb);
        wfc_dump_vfs_table(&wm, "ty_extra_dirty_ids", eng->ty_extra_dirty_ids, 4096u * sizeof(uint32_t), vb);
        wfc_dump_vfs_table(&wm, "asm_dirty_ids", eng->asm_dirty_ids, 1024u * sizeof(uint32_t), vb);
        // Breakdown of key MEDIUM_UNIT tables currently in eng->slab (for #5349):
        wfc_dump_slab_table(&wm, "tile", eng->tile, sizeof(WfTile));
        wfc_dump_slab_table(&wm, "binds", eng->binds, (uint64_t)eng->ident_cap * sizeof(WfBind));
        wfc_dump_slab_table(&wm, "ident_str_off", eng->ident_str_off, (uint64_t)eng->ident_cap * sizeof(uint32_t));
        wfc_dump_slab_table(&wm, "ident_str_len", eng->ident_str_len, (uint64_t)eng->ident_cap * sizeof(uint16_t));
        wfc_dump_slab_table(&wm, "ident_sym_idx", eng->ident_sym_idx, (uint64_t)eng->ident_cap * sizeof(uint32_t));
        wfc_dump_slab_table(&wm, "tag_struct_id", eng->tag_struct_id, (uint64_t)eng->ident_cap * sizeof(uint32_t));
        wfc_dump_slab_table(&wm, "macro_of_ident", eng->macro_of_ident, (uint64_t)eng->ident_cap * sizeof(uint16_t));
        wfc_dump_slab_table(&wm, "ident_mac_ver", eng->ident_mac_ver, (uint64_t)eng->ident_cap * sizeof(uint32_t));
        wfc_dump_slab_table(&wm, "ident_asm_off", eng->ident_asm_off, (uint64_t)eng->ident_cap * sizeof(uint32_t));
        wfc_dump_slab_table(&wm, "ident_ty_extra", eng->ident_ty_extra, (uint64_t)eng->ident_cap * sizeof(uint8_t));
        wfc_dump_slab_table(&wm, "mac_fast_id", eng->mac_fast_id, (uint64_t)eng->ident_cap * sizeof(WfMacFast));
        wfc_dump_slab_table(&wm, "fn_proto_idx", eng->fn_proto_idx, (uint64_t)eng->ident_cap * sizeof(uint16_t));
        wfc_dump_slab_table(&wm, "macros", eng->macros, (uint64_t)eng->macro_cap * sizeof(WfMacro));
        wfc_dump_slab_table(&wm, "mac_fast", eng->mac_fast, (uint64_t)eng->macro_cap * sizeof(WfMacFast));
        wfc_dump_slab_table(&wm, "macro_def_hash", eng->macro_def_hash, (uint64_t)eng->macro_cap * sizeof(uint64_t));
        wfc_dump_slab_table(&wm, "macro_ident_id", eng->macro_ident_id, (uint64_t)eng->macro_cap * sizeof(uint32_t));
        wfc_dump_slab_table(&wm, "macro_pdep", eng->macro_pdep, (uint64_t)eng->macro_cap * sizeof(uint32_t));
        wfc_dump_slab_table(&wm, "str_pool", eng->str_pool, UINT64_C(8) << 20);
        wfc_dump_slab_table(&wm, "pp_tok_kind", eng->pp_tok_kind, (uint64_t)(eng->pp_tok_cap + 64u));
        wfc_dump_slab_table(&wm, "pp_tok_len", eng->pp_tok_len, (uint64_t)(eng->pp_tok_cap + 64u));
        wfc_dump_slab_table(&wm, "pp_tok_flags", eng->pp_tok_flags, (uint64_t)(eng->pp_tok_cap + 64u));
        wfc_dump_slab_table(&wm, "pp_tok_data", eng->pp_tok_data, (uint64_t)(eng->pp_tok_cap + 64u) * 4u);
        wfc_dump_slab_table(&wm, "pp_param_ids", eng->pp_param_ids, (uint64_t)eng->pp_param_cap * 4u);
        wfc_dump_slab_table(&wm, "pp_hs_pool", eng->pp_hs_pool, (uint64_t)eng->pp_hs_cap * 4u);
        wfc_dump_slab_table(&wm, "pp_plan_deps", eng->pp_plan_deps, (uint64_t)eng->pp_plan_dep_cap * sizeof(WfPlanDep));
        wfc_dump_slab_table(&wm, "pp_tmpls", eng->pp_tmpls, (uint64_t)eng->pp_tmpl_cap * sizeof(WfPpTmpl));
        wfc_dump_slab_table(&wm, "pp_bc", eng->pp_bc, (uint64_t)eng->pp_bc_cap * 4u);
        wfc_dump_slab_table(&wm, "syms", eng->syms, (uint64_t)eng->sym_cap * sizeof(WfObjSym));
        wfc_dump_slab_table(&wm, "sym_remap", eng->sym_remap, (uint64_t)eng->sym_cap * 4u);
        wfc_dump_slab_table(&wm, "relocs", eng->relocs, (uint64_t)(eng->reloc_cap + 16u) * sizeof(WfObjReloc));
        wfc_dump_slab_table(&wm, "patches", eng->patches, (uint64_t)(eng->patch_cap + 16u) * sizeof(WfBranchPatch));
        wfc_dump_slab_table(&wm, "structs", eng->structs, (uint64_t)eng->struct_cap * sizeof(WfStructInfo));
        wfc_dump_slab_table(&wm, "struct_fields", eng->struct_fields, (uint64_t)eng->struct_field_cap * sizeof(WfStructField));
        wfc_dump_slab_table(&wm, "fn_sigs", eng->fn_sigs, (uint64_t)eng->fn_sig_cap * sizeof(WfFnSig));
        wfc_dump_slab_table(&wm, "lazy_protos", eng->lazy_protos, (uint64_t)eng->lazy_proto_cap * sizeof(WfLazyProto));
        wfc_dump_slab_table(&wm, "lazy_tok_k", eng->lazy_tok_k, (uint64_t)(eng->lazy_tok_cap + 64u));
        wfc_dump_slab_table(&wm, "lazy_tok_d", eng->lazy_tok_d, (uint64_t)(eng->lazy_tok_cap + 64u) * 4u);
        wfc_dump_slab_table(&wm, "lazy_tile", eng->lazy_tile, sizeof(WfTile));
        wfc_dump_slab_table(&wm, "qfn", eng->qfn, (uint64_t)BUSTER_WF_MAX_QFN * sizeof(WfFnJob));
        wfc_dump_slab_table(&wm, "f64_pool", eng->f64_pool, (uint64_t)BUSTER_WF_MAX_F64_POOL * 8u);
        wfc_dump_slab_table(&wm, "i64_pool", eng->i64_pool, (uint64_t)BUSTER_WF_MAX_I64_POOL * 8u);
        wfc_dump_slab_table(&wm, "vfs_entries", eng->vfs_entries, (uint64_t)BUSTER_WF_MAX_VFS_HDRS * sizeof(WfVfsEntry));
        wfc_dump_slab_table(&wm, "predef_snap", eng->predef_snap, sizeof(WfPredefSnap));
        wfc_dump_slab_table(&wm, "elf_out", eng->elf_slab_out, eng->elf_out_cap);
        wfc_dump_slab_table(&wm, "rodata", eng->rodata, eng->rodata_cap);
        wfc_dump_slab_table(&wm, "data_sec", eng->data_sec, eng->data_cap);
    }
    wfc_flush(&wm); if (wm.fd >= 0) { (void)wf_sys_close(wm.fd); }
}

#endif
