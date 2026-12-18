#!/usr/bin/env python3
"""Generate disposable instrumented src_c for #5223 + #5304 (inl_data census, mincore THP map, tile retention)."""
import os, shutil, sys

src_root = sys.argv[1]
dst_root = sys.argv[2]
if os.path.exists(dst_root):
    shutil.rmtree(dst_root)
shutil.copytree(src_root, dst_root)

probe_h = r'''#ifndef BUSTER_WF_PROBE_C_H
#define BUSTER_WF_PROBE_C_H

typedef struct {
    uint64_t units;
    uint64_t unity_units;

    // Allocation & span counters (last/max for single TU; summed across batch TUs)
    uint64_t inl_tok_cap_max;
    uint64_t inl_tok_used_sum;
    uint64_t inl_tok_used_max;
    uint64_t first_tok_skip_sum;
    uint64_t madvise_huge_calls;
    uint64_t madvise_dontneed_calls;

    // Exact stored / emitted / written / memcpy bytes
    uint64_t defs_total;
    uint64_t defs_emitted;
    uint64_t defs_unemitted;
    uint64_t stored_toks;
    uint64_t emitted_toks;
    uint64_t unemitted_toks;
    uint64_t memset_pad_bytes;
    uint64_t memcpy_store_kind_bytes;
    uint64_t memcpy_store_data_bytes;
    uint64_t memcpy_copyback_kind_bytes;
    uint64_t memcpy_copyback_data_bytes;

    // #5304 packing histogram (computed over all deferred defs, unity and non-unity)
    uint64_t defs_le64;          // tok_count <= 64 (smaller than or equal to 64-token kind guard)
    uint64_t defs_mod64_nz;      // tok_count % 64 != 0 (incurs start alignment gap on next body)
    uint64_t defs_pad_ge_body;   // (align_gap + 64) >= tok_count (padding >= 100% of body)
    uint64_t bkt_toks[7];        // <=16, 17..32, 33..64, 65..128, 129..256, 257..512, >512
    uint64_t align_gap_slots;    // wasted slots from 64-aligning start of each body
    uint64_t guard64_slots;      // wasted slots from BUSTER_WF_TILE_PAD (64) after each body
    // Exact simulated high-water data bytes (per-TU max) under packing policies:
    uint64_t cur_data_dense_toks;
    uint64_t cur_data_align16_toks;      // 16-dword (64B) aligned start, 0 tail guard
    uint64_t cur_data_align16_g4_toks;   // 16-dword aligned start, +4-slot zero tail guard
    uint64_t cur_kind_align64_noguard_toks; // round up to 64 only, no extra +64 guard
    uint64_t max_data_dense_toks;
    uint64_t max_data_align16_toks;
    uint64_t max_data_align16_g4_toks;
    uint64_t max_kind_align64_noguard_toks;
    uint64_t max_stock_used_toks;

    // #5223 per-tile retention density census
    uint64_t tiles_total;
    uint64_t tile_toks_consumed_sum;
    uint64_t cur_tile_def_toks;
    uint64_t cur_tile_def_emitted_toks; // approximated via def range in tile
    uint32_t cur_tile_def_start_idx;
    // Tile density buckets: 0%, (0,25%), [25,50%), [50,75%), [75,100%]
    uint64_t tile_dens_cnt[5];
    uint64_t tile_dens_consumed_toks[5];
    uint64_t tile_dens_def_toks[5];
    // Per-TU peak retained bytes if retaining tiles above density threshold:
    uint64_t cur_ret_gt0_exact_bytes;
    uint64_t cur_ret_ge50_exact_bytes;
    uint64_t cur_ret_ge75_exact_bytes;
    uint64_t cur_ret_gt0_tiles;
    uint64_t cur_ret_ge50_tiles;
    uint64_t cur_ret_ge75_tiles;
    uint64_t cur_ret_ge50_def_toks;
    uint64_t cur_ret_ge75_def_toks;
    uint64_t max_ret_gt0_exact_bytes;
    uint64_t max_ret_ge50_exact_bytes;
    uint64_t max_ret_ge75_exact_bytes;
    uint64_t max_ret_gt0_tiles;
    uint64_t max_ret_ge50_tiles;
    uint64_t max_ret_ge75_tiles;
    uint64_t max_ret_ge50_def_toks;
    uint64_t max_ret_ge75_def_toks;

    // Live mincore() & /proc/self/smaps snapshot right before exit (pre-glibc!)
    uint32_t inl_slot_res_pages[16]; // up to 16 x 2 MiB slots = 32 MiB
    uint32_t inl_nslots;
    uint64_t inl_total_res_4k;
    uint64_t inl_data_res_4k;
    uint64_t inl_kind_res_4k;
    uint64_t inl_data_thp_slots_nz;
    uint64_t inl_kind_thp_slots_nz;
    uint64_t smaps_vma_rss_kb;
    uint64_t smaps_vma_anon_huge_kb;
    uint64_t smaps_total_rss_kb;
    uint64_t smaps_total_anon_huge_kb;
    uint64_t status_vmhwm_kb;
} WfProbeC;

static WfProbeC g_c;

static inline uint32_t c_bkt(uint32_t n) {
    if (n <= 16u) return 0u;
    if (n <= 32u) return 1u;
    if (n <= 64u) return 2u;
    if (n <= 128u) return 3u;
    if (n <= 256u) return 4u;
    if (n <= 512u) return 5u;
    return 6u;
}

static inline void c_on_store_body(bool lazy_static, uint32_t prev_used, uint32_t toff, uint32_t tok_count) {
    g_c.stored_toks += tok_count;
    g_c.memcpy_store_kind_bytes += tok_count;
    g_c.memcpy_store_data_bytes += (uint64_t)tok_count * 4u;
    g_c.bkt_toks[c_bkt(tok_count)] += 1u;
    if (tok_count <= 64u) g_c.defs_le64 += 1u;
    if ((tok_count & 63u) != 0u) g_c.defs_mod64_nz += 1u;
    if (lazy_static) {
        const uint32_t agap = toff - prev_used;
        g_c.align_gap_slots += agap;
        g_c.guard64_slots += 64u;
        g_c.memset_pad_bytes += 64u;
        if (agap + 64u >= tok_count) g_c.defs_pad_ge_body += 1u;
    }
    g_c.cur_data_dense_toks += tok_count;
    g_c.cur_data_align16_toks = ((g_c.cur_data_align16_toks + 15u) & ~UINT64_C(15)) + tok_count;
    g_c.cur_data_align16_g4_toks = ((g_c.cur_data_align16_g4_toks + 15u) & ~UINT64_C(15)) + tok_count + 4u;
    g_c.cur_kind_align64_noguard_toks = ((g_c.cur_kind_align64_noguard_toks + 63u) & ~UINT64_C(63)) + tok_count;
    g_c.cur_tile_def_toks += tok_count;
}

static inline void c_on_tile_done(uint32_t consumed) {
    if (consumed == 0u) return;
    g_c.tiles_total += 1u;
    g_c.tile_toks_consumed_sum += consumed;
    const uint64_t dt = g_c.cur_tile_def_toks > consumed ? consumed : g_c.cur_tile_def_toks;
    g_c.cur_tile_def_toks = 0u;
    uint32_t bi = 0u;
    if (dt == 0u) bi = 0u;
    else if (dt * 4u < consumed) bi = 1u;
    else if (dt * 2u < consumed) bi = 2u;
    else if (dt * 4u < (uint64_t)consumed * 3u) bi = 3u;
    else bi = 4u;
    g_c.tile_dens_cnt[bi] += 1u;
    g_c.tile_dens_consumed_toks[bi] += consumed;
    g_c.tile_dens_def_toks[bi] += dt;
    const uint64_t exact_b = (uint64_t)consumed * 5u;
    if (dt > 0u) {
        g_c.cur_ret_gt0_tiles += 1u;
        g_c.cur_ret_gt0_exact_bytes += exact_b;
    }
    if (dt * 2u >= consumed) {
        g_c.cur_ret_ge50_tiles += 1u;
        g_c.cur_ret_ge50_exact_bytes += exact_b;
        g_c.cur_ret_ge50_def_toks += dt;
    }
    if (dt * 4u >= (uint64_t)consumed * 3u) {
        g_c.cur_ret_ge75_tiles += 1u;
        g_c.cur_ret_ge75_exact_bytes += exact_b;
        g_c.cur_ret_ge75_def_toks += dt;
    }
}

static inline uint64_t c_parse_kb_line(const char* p) {
    while (*p && (*p < '0' || *p > '9')) p++;
    uint64_t v = 0u;
    while (*p >= '0' && *p <= '9') { v = v * 10u + (uint64_t)(*p - '0'); p++; }
    return v;
}

static inline uint64_t c_parse_hex(const char* p, const char** endp) {
    uint64_t v = 0u;
    while (1) {
        char ch = *p;
        if (ch >= '0' && ch <= '9') v = (v << 4) | (uint64_t)(ch - '0');
        else if (ch >= 'a' && ch <= 'f') v = (v << 4) | (uint64_t)(ch - 'a' + 10);
        else if (ch >= 'A' && ch <= 'F') v = (v << 4) | (uint64_t)(ch - 'A' + 10);
        else break;
        p++;
    }
    if (endp) *endp = p;
    return v;
}

static void c_snapshot_mem_pre_libc(const void* inl_data, uint32_t inl_tok_cap) {
    // 1. mincore on [inl_data, inl_data + inl_tok_cap*5) using raw syscall (no glibc yet!)
    if (inl_data != NULL && inl_tok_cap > 0u) {
        const uintptr_t base = (uintptr_t)inl_data;
        const size_t total_bytes = (size_t)inl_tok_cap * 5u;
        const size_t data_bytes = (size_t)inl_tok_cap * 4u;
        const uintptr_t pg_base = base & ~(uintptr_t)4095u;
        const size_t pg_len = ((base + total_bytes + 4095u) & ~(uintptr_t)4095u) - pg_base;
        const size_t npages = pg_len >> 12;
        static unsigned char mc_vec[8192]; // covers up to 32 MiB
        if (npages <= sizeof(mc_vec)) {
            if (wf_sys_call3(SYS_mincore, (long)pg_base, (long)pg_len, (long)mc_vec) == 0) {
                const uint32_t nslots = (uint32_t)((total_bytes + (2u << 20) - 1u) >> 21);
                g_c.inl_nslots = nslots < 16u ? nslots : 16u;
                for (size_t pi = 0u; pi < npages; pi += 1u) {
                    if ((mc_vec[pi] & 1u) == 0u) continue;
                    const uintptr_t addr = pg_base + (pi << 12);
                    if (addr < base || addr >= base + total_bytes) continue;
                    const size_t off = (size_t)(addr - base);
                    const uint32_t slot = (uint32_t)(off >> 21);
                    if (slot < 16u) g_c.inl_slot_res_pages[slot] += 1u;
                    g_c.inl_total_res_4k += 1u;
                    if (off < data_bytes) g_c.inl_data_res_4k += 1u;
                    else g_c.inl_kind_res_4k += 1u;
                }
                const uint32_t data_slots = (uint32_t)(data_bytes >> 21);
                for (uint32_t sl = 0u; sl < g_c.inl_nslots; sl += 1u) {
                    if (g_c.inl_slot_res_pages[sl] > 0u) {
                        if (sl < data_slots) g_c.inl_data_thp_slots_nz += 1u;
                        else g_c.inl_kind_thp_slots_nz += 1u;
                    }
                }
            }
        }
    }
    // 2. Read /proc/self/status for VmHWM via raw open/read
    {
        static char stbuf[8192];
        int fd = open("/proc/self/status", O_RDONLY);
        if (fd >= 0) {
            ssize_t n = read(fd, stbuf, sizeof(stbuf) - 1u);
            close(fd);
            if (n > 0) {
                stbuf[n] = '\0';
                const char* p = strstr(stbuf, "VmHWM:");
                if (p != NULL) g_c.status_vmhwm_kb = c_parse_kb_line(p + 6);
            }
        }
    }
    // 3. Read /proc/self/smaps via raw open/read to find total Rss/AnonHugePages & VMA covering inl_data
    {
        static char smbuf[262144];
        int fd = open("/proc/self/smaps", O_RDONLY);
        if (fd >= 0) {
            size_t tot = 0u;
            while (tot + 1u < sizeof(smbuf)) {
                ssize_t n = read(fd, smbuf + tot, sizeof(smbuf) - 1u - tot);
                if (n <= 0) break;
                tot += (size_t)n;
            }
            close(fd);
            smbuf[tot] = '\0';
            const uintptr_t target = (uintptr_t)inl_data;
            bool in_target = false;
            const char* p = smbuf;
            while (*p) {
                const char* nl = strchr(p, '\n');
                const size_t len = nl ? (size_t)(nl - p) : strlen(p);
                // VMA header lines start with hex address followed by '-'
                const char* ep = NULL;
                uint64_t lo = c_parse_hex(p, &ep);
                if (ep > p && *ep == '-') {
                    const char* ep2 = NULL;
                    uint64_t hi = c_parse_hex(ep + 1, &ep2);
                    in_target = (target != 0u && target >= lo && target < hi);
                } else if (len > 4u && strncmp(p, "Rss:", 4u) == 0) {
                    uint64_t kb = c_parse_kb_line(p + 4);
                    g_c.smaps_total_rss_kb += kb;
                    if (in_target) g_c.smaps_vma_rss_kb += kb;
                } else if (len > 14u && strncmp(p, "AnonHugePages:", 14u) == 0) {
                    uint64_t kb = c_parse_kb_line(p + 14);
                    g_c.smaps_total_anon_huge_kb += kb;
                    if (in_target) g_c.smaps_vma_anon_huge_kb += kb;
                }
                if (!nl) break;
                p = nl + 1;
            }
        }
    }
}

static inline void c_print_report(const void* inl_data, uint32_t inl_tok_cap) {
    c_snapshot_mem_pre_libc(inl_data, inl_tok_cap);
    wf_libc_need();
    fprintf(stderr,
        "C_PROBE"
        " units=%llu unity_units=%llu"
        " inl_tok_cap_max=%llu inl_tok_used_sum=%llu inl_tok_used_max=%llu first_tok_skip=%llu"
        " madv_huge=%llu madv_dontneed=%llu"
        " defs_total=%llu defs_emitted=%llu defs_unemitted=%llu"
        " stored_toks=%llu emitted_toks=%llu unemitted_toks=%llu"
        " memset_pad_b=%llu memcpy_st_k_b=%llu memcpy_st_d_b=%llu memcpy_cb_k_b=%llu memcpy_cb_d_b=%llu"
        " defs_le64=%llu defs_mod64_nz=%llu defs_pad_ge_body=%llu"
        " align_gap_slots=%llu guard64_slots=%llu"
        " bkt=%llu,%llu,%llu,%llu,%llu,%llu,%llu"
        " max_stock_toks=%llu max_dense_d_toks=%llu max_a16_d_toks=%llu max_a16g4_d_toks=%llu max_k_noguard_toks=%llu"
        " tiles_total=%llu tile_consumed_sum=%llu"
        " td_cnt=%llu,%llu,%llu,%llu,%llu"
        " td_cons=%llu,%llu,%llu,%llu,%llu"
        " td_def=%llu,%llu,%llu,%llu,%llu"
        " max_ret_gt0_t=%llu max_ret_gt0_b=%llu"
        " max_ret_ge50_t=%llu max_ret_ge50_b=%llu max_ret_ge50_dtok=%llu"
        " max_ret_ge75_t=%llu max_ret_ge75_b=%llu max_ret_ge75_dtok=%llu"
        " mc_tot_4k=%llu mc_data_4k=%llu mc_kind_4k=%llu mc_data_thp_nz=%llu mc_kind_thp_nz=%llu"
        " smaps_vma_rss_kb=%llu smaps_vma_thp_kb=%llu smaps_tot_rss_kb=%llu smaps_tot_thp_kb=%llu vmhwm_kb=%llu"
        " mc_slots=%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
        (unsigned long long)g_c.units, (unsigned long long)g_c.unity_units,
        (unsigned long long)g_c.inl_tok_cap_max, (unsigned long long)g_c.inl_tok_used_sum,
        (unsigned long long)g_c.inl_tok_used_max, (unsigned long long)g_c.first_tok_skip_sum,
        (unsigned long long)g_c.madvise_huge_calls, (unsigned long long)g_c.madvise_dontneed_calls,
        (unsigned long long)g_c.defs_total, (unsigned long long)g_c.defs_emitted, (unsigned long long)g_c.defs_unemitted,
        (unsigned long long)g_c.stored_toks, (unsigned long long)g_c.emitted_toks, (unsigned long long)g_c.unemitted_toks,
        (unsigned long long)g_c.memset_pad_bytes, (unsigned long long)g_c.memcpy_store_kind_bytes,
        (unsigned long long)g_c.memcpy_store_data_bytes, (unsigned long long)g_c.memcpy_copyback_kind_bytes,
        (unsigned long long)g_c.memcpy_copyback_data_bytes,
        (unsigned long long)g_c.defs_le64, (unsigned long long)g_c.defs_mod64_nz, (unsigned long long)g_c.defs_pad_ge_body,
        (unsigned long long)g_c.align_gap_slots, (unsigned long long)g_c.guard64_slots,
        (unsigned long long)g_c.bkt_toks[0], (unsigned long long)g_c.bkt_toks[1], (unsigned long long)g_c.bkt_toks[2],
        (unsigned long long)g_c.bkt_toks[3], (unsigned long long)g_c.bkt_toks[4], (unsigned long long)g_c.bkt_toks[5],
        (unsigned long long)g_c.bkt_toks[6],
        (unsigned long long)g_c.max_stock_used_toks, (unsigned long long)g_c.max_data_dense_toks,
        (unsigned long long)g_c.max_data_align16_toks, (unsigned long long)g_c.max_data_align16_g4_toks,
        (unsigned long long)g_c.max_kind_align64_noguard_toks,
        (unsigned long long)g_c.tiles_total, (unsigned long long)g_c.tile_toks_consumed_sum,
        (unsigned long long)g_c.tile_dens_cnt[0], (unsigned long long)g_c.tile_dens_cnt[1], (unsigned long long)g_c.tile_dens_cnt[2],
        (unsigned long long)g_c.tile_dens_cnt[3], (unsigned long long)g_c.tile_dens_cnt[4],
        (unsigned long long)g_c.tile_dens_consumed_toks[0], (unsigned long long)g_c.tile_dens_consumed_toks[1],
        (unsigned long long)g_c.tile_dens_consumed_toks[2], (unsigned long long)g_c.tile_dens_consumed_toks[3],
        (unsigned long long)g_c.tile_dens_consumed_toks[4],
        (unsigned long long)g_c.tile_dens_def_toks[0], (unsigned long long)g_c.tile_dens_def_toks[1],
        (unsigned long long)g_c.tile_dens_def_toks[2], (unsigned long long)g_c.tile_dens_def_toks[3],
        (unsigned long long)g_c.tile_dens_def_toks[4],
        (unsigned long long)g_c.max_ret_gt0_tiles, (unsigned long long)g_c.max_ret_gt0_exact_bytes,
        (unsigned long long)g_c.max_ret_ge50_tiles, (unsigned long long)g_c.max_ret_ge50_exact_bytes,
        (unsigned long long)g_c.max_ret_ge50_def_toks,
        (unsigned long long)g_c.max_ret_ge75_tiles, (unsigned long long)g_c.max_ret_ge75_exact_bytes,
        (unsigned long long)g_c.max_ret_ge75_def_toks,
        (unsigned long long)g_c.inl_total_res_4k, (unsigned long long)g_c.inl_data_res_4k, (unsigned long long)g_c.inl_kind_res_4k,
        (unsigned long long)g_c.inl_data_thp_slots_nz, (unsigned long long)g_c.inl_kind_thp_slots_nz,
        (unsigned long long)g_c.smaps_vma_rss_kb, (unsigned long long)g_c.smaps_vma_anon_huge_kb,
        (unsigned long long)g_c.smaps_total_rss_kb, (unsigned long long)g_c.smaps_total_anon_huge_kb,
        (unsigned long long)g_c.status_vmhwm_kb,
        g_c.inl_slot_res_pages[0], g_c.inl_slot_res_pages[1], g_c.inl_slot_res_pages[2], g_c.inl_slot_res_pages[3],
        g_c.inl_slot_res_pages[4], g_c.inl_slot_res_pages[5], g_c.inl_slot_res_pages[6], g_c.inl_slot_res_pages[7],
        g_c.inl_slot_res_pages[8], g_c.inl_slot_res_pages[9]);
}

#endif
'''
open(os.path.join(dst_root, "src/buster/compiler/wf_probe_c.h"), "w").write(probe_h)

# Patch c_wavefront_lower.c
low_p = os.path.join(dst_root, "src/buster/compiler/c_wavefront_lower.c")
s = open(low_p).read()

old_sb = """static inline uint32_t wf_inl_store_body(WfEngine* eng, const WfTile* tile, uint32_t body_start, uint32_t tok_count)
{
    uint32_t toff = eng->inl_tok_used;
    if (__builtin_expect(eng->lazy_static_fns, 0))
    {
        toff = (toff + 63u) & ~63u;
        memset(eng->inl_kind + toff + tok_count, 0, BUSTER_WF_TILE_PAD);
        eng->inl_tok_used = toff + tok_count + BUSTER_WF_TILE_PAD;
    }
    else
    {
        eng->inl_tok_used = toff + tok_count;
    }
    memcpy(eng->inl_kind + toff, tile->kind + body_start, tok_count);
    memcpy(eng->inl_data + toff, tile->data + body_start, (size_t)tok_count * sizeof(uint32_t));
    return toff;
}"""

new_sb = """#include "wf_probe_c.h"

static inline uint32_t wf_inl_store_body(WfEngine* eng, const WfTile* tile, uint32_t body_start, uint32_t tok_count)
{
    const uint32_t prev_used = eng->inl_tok_used;
    uint32_t toff = prev_used;
    if (__builtin_expect(eng->lazy_static_fns, 0))
    {
        toff = (toff + 63u) & ~63u;
        memset(eng->inl_kind + toff + tok_count, 0, BUSTER_WF_TILE_PAD);
        eng->inl_tok_used = toff + tok_count + BUSTER_WF_TILE_PAD;
    }
    else
    {
        eng->inl_tok_used = toff + tok_count;
    }
    c_on_store_body(eng->lazy_static_fns, prev_used, toff, tok_count);
    memcpy(eng->inl_kind + toff, tile->kind + body_start, tok_count);
    memcpy(eng->inl_data + toff, tile->data + body_start, (size_t)tok_count * sizeof(uint32_t));
    return toff;
}"""
assert old_sb in s, "old_sb not found"
s = s.replace(old_sb, new_sb, 1)

# Track 19692 madvise + first_tok skip
old_19690 = """            if (!eng->inl_store_huge)
            {
                (void)madvise((void*)lo, (size_t)(hi - lo), MADV_HUGEPAGE);
                eng->inl_store_huge = true;
            }
            const uint32_t first_tok = (uint32_t)((lo - (uintptr_t)eng->inl_data + 3u) >> 2);
            if (eng->inl_tok_used < first_tok)
            {
                eng->inl_tok_used = first_tok;
            }"""
new_19690 = """            if (!eng->inl_store_huge)
            {
                (void)madvise((void*)lo, (size_t)(hi - lo), MADV_HUGEPAGE);
                g_c.madvise_huge_calls += 1u;
                eng->inl_store_huge = true;
            }
            const uint32_t first_tok = (uint32_t)((lo - (uintptr_t)eng->inl_data + 3u) >> 2);
            if (eng->inl_tok_used < first_tok)
            {
                g_c.first_tok_skip_sum += (first_tok - eng->inl_tok_used);
                eng->inl_tok_used = first_tok;
            }"""
assert old_19690 in s, "old_19690 not found"
s = s.replace(old_19690, new_19690, 1)

# Track 20560-20561 copyback memcpy
old_cb = """                if (!far_store)
                {
                    memcpy(own_kind + bpos, eng->inl_kind + d->tok_off, d->tok_count);
                    memcpy(own_data + bpos, eng->inl_data + d->tok_off, (size_t)d->tok_count * sizeof(uint32_t));
                }"""
new_cb = """                if (!far_store)
                {
                    g_c.memcpy_copyback_kind_bytes += d->tok_count;
                    g_c.memcpy_copyback_data_bytes += (uint64_t)d->tok_count * 4u;
                    memcpy(own_kind + bpos, eng->inl_kind + d->tok_off, d->tok_count);
                    memcpy(own_data + bpos, eng->inl_data + d->tok_off, (size_t)d->tok_count * sizeof(uint32_t));
                }"""
assert old_cb in s, "old_cb not found"
s = s.replace(old_cb, new_cb, 1)

open(low_p, "w").write(s)

# Patch c_wavefront.c: madvise at 1136, tile completion at 3988, TU end accounting
wf_p = os.path.join(dst_root, "src/buster/compiler/c_wavefront.c")
sw = open(wf_p).read()

old_1136 = """            if (eng->inl_data != NULL)
            {
                (void)madvise(eng->inl_data, (uint64_t)eng->inl_tok_cap * 5u, MADV_HUGEPAGE);
            }"""
new_1136 = """            if (eng->inl_data != NULL)
            {
                (void)madvise(eng->inl_data, (uint64_t)eng->inl_tok_cap * 5u, MADV_HUGEPAGE);
                g_c.madvise_huge_calls += 1u;
            }"""
assert old_1136 in sw, "old_1136 not found"
sw = sw.replace(old_1136, new_1136, 1)

old_t = "        const uint32_t consumed = wf_lower_tile(eng, true_eof && !has_defer);\n"
new_t = "        const uint32_t consumed = wf_lower_tile(eng, true_eof && !has_defer);\n        c_on_tile_done(consumed);\n"
assert old_t in sw, "old_t not found"
sw = sw.replace(old_t, new_t, 1)

old_end = """    if (!eng->failed && eng->inl_def_count > 0u)
    {
        const uint64_t ti0 = timed ? wf_now_ns() : 0u;
        wf_emit_referenced_inlines_cold(eng);
        if (timed)
        {
            eng->stats.lower_ns += wf_now_ns() - ti0;
        }
    }"""

new_end = """    if (!eng->failed && eng->inl_def_count > 0u)
    {
        const uint64_t ti0 = timed ? wf_now_ns() : 0u;
        wf_emit_referenced_inlines_cold(eng);
        if (timed)
        {
            eng->stats.lower_ns += wf_now_ns() - ti0;
        }
    }
    if (!eng->failed)
    {
        g_c.units += 1u;
        if (eng->lazy_static_fns) g_c.unity_units += 1u;
        if (eng->inl_tok_cap > g_c.inl_tok_cap_max) g_c.inl_tok_cap_max = eng->inl_tok_cap;
        g_c.inl_tok_used_sum += eng->inl_tok_used;
        if (eng->inl_tok_used > g_c.inl_tok_used_max) g_c.inl_tok_used_max = eng->inl_tok_used;
        if (eng->inl_tok_used > g_c.max_stock_used_toks) g_c.max_stock_used_toks = eng->inl_tok_used;
        if (g_c.cur_data_dense_toks > g_c.max_data_dense_toks) g_c.max_data_dense_toks = g_c.cur_data_dense_toks;
        if (g_c.cur_data_align16_toks > g_c.max_data_align16_toks) g_c.max_data_align16_toks = g_c.cur_data_align16_toks;
        if (g_c.cur_data_align16_g4_toks > g_c.max_data_align16_g4_toks) g_c.max_data_align16_g4_toks = g_c.cur_data_align16_g4_toks;
        if (g_c.cur_kind_align64_noguard_toks > g_c.max_kind_align64_noguard_toks) g_c.max_kind_align64_noguard_toks = g_c.cur_kind_align64_noguard_toks;
        if (g_c.cur_ret_gt0_exact_bytes > g_c.max_ret_gt0_exact_bytes) { g_c.max_ret_gt0_exact_bytes = g_c.cur_ret_gt0_exact_bytes; g_c.max_ret_gt0_tiles = g_c.cur_ret_gt0_tiles; }
        if (g_c.cur_ret_ge50_exact_bytes > g_c.max_ret_ge50_exact_bytes) { g_c.max_ret_ge50_exact_bytes = g_c.cur_ret_ge50_exact_bytes; g_c.max_ret_ge50_tiles = g_c.cur_ret_ge50_tiles; g_c.max_ret_ge50_def_toks = g_c.cur_ret_ge50_def_toks; }
        if (g_c.cur_ret_ge75_exact_bytes > g_c.max_ret_ge75_exact_bytes) { g_c.max_ret_ge75_exact_bytes = g_c.cur_ret_ge75_exact_bytes; g_c.max_ret_ge75_tiles = g_c.cur_ret_ge75_tiles; g_c.max_ret_ge75_def_toks = g_c.cur_ret_ge75_def_toks; }
        g_c.cur_data_dense_toks = 0u;
        g_c.cur_data_align16_toks = 0u;
        g_c.cur_data_align16_g4_toks = 0u;
        g_c.cur_kind_align64_noguard_toks = 0u;
        g_c.cur_ret_gt0_exact_bytes = 0u; g_c.cur_ret_gt0_tiles = 0u;
        g_c.cur_ret_ge50_exact_bytes = 0u; g_c.cur_ret_ge50_tiles = 0u; g_c.cur_ret_ge50_def_toks = 0u;
        g_c.cur_ret_ge75_exact_bytes = 0u; g_c.cur_ret_ge75_tiles = 0u; g_c.cur_ret_ge75_def_toks = 0u;
        const WfDeferredInline* const cdefs = (const WfDeferredInline*)eng->inl_defs;
        if (cdefs != NULL)
        {
            for (uint32_t di = 0u; di < eng->inl_def_count; di += 1u)
            {
                g_c.defs_total += 1u;
                if (cdefs[di].emitted)
                {
                    g_c.defs_emitted += 1u;
                    g_c.emitted_toks += cdefs[di].tok_count;
                }
                else
                {
                    g_c.defs_unemitted += 1u;
                    g_c.unemitted_toks += cdefs[di].tok_count;
                }
            }
        }
    }"""
assert old_end in sw, "old_end not found"
sw = sw.replace(old_end, new_end, 1)
open(wf_p, "w").write(sw)

# Patch wf_cc.c to call c_print_report before _exit(0)
cc_p = os.path.join(dst_root, "tools/wavefront/wf_cc.c")
scc = open(cc_p).read()
scc = scc.replace("                    _exit(0);\n", "                    c_print_report(eng.inl_data, eng.inl_tok_cap);\n                    _exit(0);\n", 1)
open(cc_p, "w").write(scc)
print("src_c generated OK")
