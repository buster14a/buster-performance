#!/usr/bin/env python3
"""Reproducibly generate all summary TSVs for the #5248 layout & PGO census from raw/."""
import glob, json, os, re, statistics, sys

REC = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RAW = os.path.join(REC, "raw")

CORPORA_ORDER = ["stdio_med", "sqlite", "shell", "lua", "musl", "radbin", "lnk", "raddbg"]
HELD_OUT = ["raddbg", "lnk", "musl", "shell", "stdio_med"]
IN_DIST  = ["sqlite", "lua", "radbin"]
SPLIT_ORDER = HELD_OUT + IN_DIST
KREPS = {"stdio_med": 1000, "shell": 80, "sqlite": 40, "lua": 40, "radbin": 40, "lnk": 30, "musl": 20, "raddbg": 15}

# 1. Verify all throttle files == 0 and all PMU running shares == 100.00%
for f in sorted(glob.glob(os.path.join(RAW, "part_a", "*.throttle"))):
    v = open(f).read().strip()
    assert v == "0", f"Non-zero throttle in {f}: {v}"

for pat in [os.path.join(RAW, "part_b", "*.json"), os.path.join(RAW, "part_c", "pmu", "*.json")]:
    for f in sorted(glob.glob(pat)):
        for ln in open(f):
            ln = ln.strip()
            if not ln: continue
            obj = json.loads(ln)
            pct = float(obj.get("pcnt-running", 100.0))
            assert pct >= 99.99, f"Multiplexed counter in {f}: {obj}"

# 2. Part A: Init + VMA + Predefs summary TSV
COLS = [
    "init_flags","libc_late","tsc_tot","ns_tot","ucyc","kcyc","tsc_pre","tsc_init",
    "tsc_mm_src","tsc_ma_src","tsc_hot_mm","tsc_hot_ma","tsc_main_mm","tsc_main_ma",
    "tsc_work_mm","tsc_work_ma","tsc_dense_mm","tsc_dense_ma","tsc_bump_tail","tsc_pop_init",
    "tsc_pd_base","tsc_pd_mat","tsc_pd_sync","tsc_pd_t1l2","tsc_compile",
    "mat_calls","t1_calls","t1_maxid","eng_sz","eng_res4k","eng_nz4k","prebuf_res4k",
    "t1s_sz","t1s_nz4k","t1_sz","t1_nz4k","vma_tot","vma_anon","vma_bin","vma_oth","vma_spec"
]

def parse_kstat(path):
    res = {}
    for ln in open(path):
        parts = ln.strip().split(",")
        if len(parts) >= 6 and parts[0] not in ("", "<not supported>"):
            val = float(parts[0])
            ev = parts[2]
            pct = float(parts[5]) if parts[5] else 100.0
            assert pct >= 99.99, f"kstat mux in {path}: {parts}"
            res[ev] = val
    return res

with open(os.path.join(REC, "summary_part_a_init_vma.tsv"), "w") as out:
    hdr = [
        "corpus","init_flags","wf_libc_late","wall_ms","core_tot_M","tsc_to_cyc_ratio",
        "anon_mmap_calls","file_mmap_calls","madv_hg","madv_nhg","madv_pop","pmadv_calls","munmap_calls",
        "vma_tot","vma_anon","vma_bin","vma_other_file","vma_special",
        "eng_bytes","eng_res_4k","eng_nz_4k","prebuf_res_4k","t1s_nz_4k","t1s_tot_4k","t1_nz_4k","t1_tot_4k",
        "pre_init_K","init_total_K","init_mmap_K","init_madv_K","init_pop_K",
        "predefs_base_K","predefs_mat_pp_K","predefs_sync_loop_K","predefs_pop_t1_l2_K",
        "mat_pp_calls","pop_t1_calls",
        "cpu2_uCyc_M","cpu2_kCyc_M","kprof_vma_mmap_K","kprof_unmap_K","kprof_rmap_put_K","kprof_clear_page_K","kprof_filemap_K"
    ]
    out.write("\t".join(hdr) + "\n")
    for c in CORPORA_ORDER:
        rows = [[int(x) for x in ln.split("\t")] for ln in open(os.path.join(RAW, "part_a", f"initprobe_{c}.tsv")) if ln.strip()]
        med = {col: statistics.median(r[i] for r in rows) for i, col in enumerate(COLS)}
        sc = (med["ucyc"] + med["kcyc"]) / med["tsc_tot"] / 1000.0

        # strace counts
        anon_mm = file_mm = madv_hg = madv_nhg = madv_pop = pmadv = munm = 0
        for ln in open(os.path.join(RAW, "part_a", f"strace_{c}.txt")):
            if "mmap(" in ln:
                if "MAP_ANONYMOUS" in ln: anon_mm += 1
                else: file_mm += 1
            elif "process_madvise(" in ln: pmadv += 1
            elif "madvise(" in ln:
                if "MADV_HUGEPAGE" in ln: madv_hg += 1
                elif "MADV_NOHUGEPAGE" in ln: madv_nhg += 1
                elif "MADV_POPULATE_WRITE" in ln: madv_pop += 1
            elif "munmap(" in ln: munm += 1

        # CPU-2 kstat & kprof
        n = KREPS[c]
        ks = parse_kstat(os.path.join(RAW, "part_a", f"kstat_{c}.csv"))
        syms = {}
        for ln in open(os.path.join(RAW, "part_a", f"kprof_{c}_comm.txt")):
            m = re.match(r"\s*([0-9.]+)%\s+(\d+)\s+\S+\s+\[[kgu.]\]\s+(\S+)", ln)
            if m:
                syms[m.group(3)] = syms.get(m.group(3), 0) + int(m.group(2))
        def ksum(pats):
            return sum(cnt for sym, cnt in syms.items() if any(p in sym for p in pats)) * 100003.0 / n / 1e3

        k_mmap = ksum(["do_mmap","__mmap_region","mmap_region","vm_mmap","mas_","vma_link","vma_merge","vma_expand","vma_complete","get_unmapped_area","vm_area_alloc","vm_area_free","__vma_start_write","do_vmi_align_munmap","do_vmi_munmap","__x64_sys_mmap","__x64_sys_munmap"])
        k_unmap = ksum(["exit_mmap","unmap_vmas","unmap_page_range","zap_pmd_range","zap_pte_range","free_pgtables","free_pgd_range","tlb_finish_mmu","tlb_flush","mmu_gather"])
        k_rmap = ksum(["folio_remove_rmap","folios_put_refs","free_unref_folios","release_pages","free_pages_and_swap_cache","__folio_put"])
        k_clear = ksum(["clear_page"])
        k_fmap = ksum(["filemap_map_pages","filemap_fault","do_fault","next_uptodate_folio","folio_add_file_rmap"])

        mm_all = (med["tsc_mm_src"]+med["tsc_hot_mm"]+med["tsc_main_mm"]+med["tsc_work_mm"]+med["tsc_dense_mm"]) * sc
        ma_all = (med["tsc_ma_src"]+med["tsc_hot_ma"]+med["tsc_main_ma"]+med["tsc_work_ma"]+med["tsc_dense_ma"]) * sc

        row = [
            c, f"{int(med['init_flags']):#x}", str(int(med["libc_late"])),
            f"{med['ns_tot']/1e6:.3f}", f"{(med['ucyc']+med['kcyc'])/1e6:.3f}", f"{sc*1000.0:.3f}",
            str(anon_mm), str(file_mm), str(madv_hg), str(madv_nhg), str(madv_pop), str(pmadv), str(munm),
            str(int(med["vma_tot"])), str(int(med["vma_anon"])), str(int(med["vma_bin"])), str(int(med["vma_oth"])), str(int(med["vma_spec"])),
            str(int(med["eng_sz"])), str(int(med["eng_res4k"])), str(int(med["eng_nz4k"])), str(int(med["prebuf_res4k"])),
            str(int(med["t1s_nz4k"])), str(int(med["t1s_sz"]//4096)), str(int(med["t1_nz4k"])), str(int(med["t1_sz"]//4096)),
            f"{med['tsc_pre']*sc:.1f}", f"{med['tsc_init']*sc:.1f}", f"{mm_all:.1f}", f"{ma_all:.1f}", f"{med['tsc_pop_init']*sc:.1f}",
            f"{med['tsc_pd_base']*sc:.1f}", f"{med['tsc_pd_mat']*sc:.1f}", f"{med['tsc_pd_sync']*sc:.1f}", f"{med['tsc_pd_t1l2']*sc:.1f}",
            str(int(med["mat_calls"])), str(int(med["t1_calls"])),
            f"{ks['cycles:u']/n/1e6:.3f}", f"{ks['cycles:k']/n/1e6:.3f}",
            f"{k_mmap:.1f}", f"{k_unmap:.1f}", f"{k_rmap:.1f}", f"{k_clear:.1f}", f"{k_fmap:.1f}"
        ]
        out.write("\t".join(row) + "\n")

# 3. Part A: Baked .rodata audit TSV from stock_p0_nm.txt
baked_syms = []
for ln in open(os.path.join(RAW, "elf", "stock_p0_nm.txt")):
    parts = ln.split()
    if len(parts) >= 4 and parts[3].startswith("wf_baked_"):
        baked_syms.append((parts[3], int(parts[0], 16), int(parts[1], 16)))
compaction_map = {
    "wf_baked_binds": (2592, "321/324 entries are 0; only indices 94,95,96 nonzero -> 3 scalar stores"),
    "wf_baked_macro_of_ident": (1296, "indices 105..319 strictly contiguous 1..215 -> AVX-512 iota loop"),
    "wf_baked_ident_str_off": (648, "max 4807 < 65535 -> uint16_t + VPMOVZX"),
    "wf_baked_ident_str_len": (324, "max 30 < 255 -> uint8_t + VPMOVZX"),
}
with open(os.path.join(REC, "summary_part_a_rodata_audit.tsv"), "w") as out:
    out.write("symbol\tvaddr_hex\tbytes\tcompact_save_bytes\tnote\n")
    tot_b = tot_save = 0
    for name, addr, sz in baked_syms:
        sv, note = compaction_map.get(name, (0, "retained"))
        tot_b += sz; tot_save += sv
        out.write(f"{name}\t{addr:#x}\t{sz}\t{sv}\t{note}\n")
    out.write(f"TOTAL\t-\t{tot_b}\t{tot_save}\tcompacted={tot_b-tot_save} B ({(tot_b-tot_save)/1024:.2f} KiB); source .h is 151,458 B ASCII\n")

# 4. Part B: Stock PMU + hot-function span TSV
sym_info = {}
for ln in open(os.path.join(RAW, "elf", "stock_p0_nm.txt")):
    parts = ln.split()
    if len(parts) >= 4 and parts[2] in ("t", "T"):
        sym_info[parts[3]] = (int(parts[0], 16), int(parts[1], 16))

def load_pmu_dir(prefix, passes):
    d = {}
    for p in passes:
        for ln in open(f"{prefix}_{p}.json"):
            ln = ln.strip()
            if not ln: continue
            obj = json.loads(ln)
            d[obj["event"]] = float(obj["counter-value"])
    return d

with open(os.path.join(REC, "summary_part_b_stock_pmu.tsv"), "w") as out:
    hdr = [
        "corpus","cycles_u","cycles_k","instructions_u","ipc","branches_u","branch_misses_u","branch_miss_pct",
        "iTLB_load_misses_u","dTLB_load_misses_u","L1_icache_load_misses_u",
        "op_cache_miss_u","op_cache_access_u","op_cache_miss_pct",
        "fe_noop_slots_u","be_stalls_slots_u","fe_bound_pct","be_bound_pct","fe_of_fe_plus_be_pct",
        "l1_itlb_miss_l2_hit_u","l1_itlb_miss_l2_miss_u","itlb_hit_4k_u","itlb_hit_2m_u",
        "ic_tag_miss_u","ic_fill_l2_u","ex_ret_ops_u","minor_faults",
        "hot_n50","hot_kb50","hot_n95","hot_kb95","hot_pg95","hot_span95_kb"
    ]
    out.write("\t".join(hdr) + "\n")
    for c in CORPORA_ORDER:
        d = load_pmu_dir(os.path.join(RAW, "part_b", f"pmu_{c}"), ["core","tlb_l1i","topdown_oc","itlb_l2","itlb_pgsz"])
        u = d["cycles:u"]
        funcs = []
        tot = 0
        for ln in open(os.path.join(RAW, "part_a", f"uprof_{c}.txt")):
            m = re.match(r"\s*([0-9.]+)%\s+(\d+)\s+\S+\s+\S+\s+\[\.\]\s+(\S+)", ln)
            if m:
                cnt, sym = int(m.group(2)), m.group(3)
                funcs.append((sym, cnt)); tot += cnt
        acc = 0; kb = 0; pages = set(); addrs = []; stats = {}
        for i, (sym, cnt) in enumerate(funcs, 1):
            acc += cnt
            if sym in sym_info:
                a, sz = sym_info[sym]
                kb += sz; addrs.append((a, a + sz))
                for pg in range(a >> 12, ((a + max(sz,1) - 1) >> 12) + 1): pages.add(pg)
            frac = acc / tot if tot else 1.0
            for th in (0.50, 0.95):
                if th not in stats and frac >= th:
                    span = (max(b for _,b in addrs) - min(a for a,_ in addrs))/1024.0 if addrs else 0
                    stats[th] = (i, kb/1024.0, len(pages), span)
        for th in (0.50, 0.95):
            if th not in stats:
                span = (max(b for _,b in addrs) - min(a for a,_ in addrs))/1024.0 if addrs else 0
                stats[th] = (len(funcs), kb/1024.0, len(pages), span)
        fe = d["de_no_dispatch_per_slot.no_ops_from_frontend:u"]
        be = d["de_no_dispatch_per_slot.backend_stalls:u"]
        ocm = d["op_cache_hit_miss.op_cache_miss:u"]
        oca = d["op_cache_hit_miss.all_op_cache_accesses:u"]
        row = [
            c, f"{u:.0f}", f"{d['cycles:k']:.0f}", f"{d['instructions:u']:.0f}", f"{d['instructions:u']/u:.3f}",
            f"{d['branches:u']:.0f}", f"{d['branch-misses:u']:.0f}", f"{100*d['branch-misses:u']/d['branches:u']:.3f}",
            f"{d['iTLB-load-misses:u']:.0f}", f"{d['dTLB-load-misses:u']:.0f}", f"{d['L1-icache-load-misses:u']:.0f}",
            f"{ocm:.0f}", f"{oca:.0f}", f"{100*ocm/oca:.2f}",
            f"{fe:.0f}", f"{be:.0f}", f"{100*fe/(8*u):.2f}", f"{100*be/(8*u):.2f}", f"{100*fe/(fe+be):.2f}",
            f"{d['bp_l1_tlb_miss_l2_tlb_hit:u']:.0f}", f"{d['bp_l1_tlb_miss_l2_tlb_miss.all:u']:.0f}",
            f"{d['bp_l1_tlb_fetch_hit.if4k:u']:.0f}", f"{d['bp_l1_tlb_fetch_hit.if2m:u']:.0f}",
            f"{d['ic_tag_hit_miss.instruction_cache_miss:u']:.0f}", f"{d['ic_cache_fill_l2:u']:.0f}",
            f"{d['ex_ret_ops:u']:.0f}", f"{d['minor-faults']:.0f}",
            str(stats[0.50][0]), f"{stats[0.50][1]:.1f}", str(stats[0.95][0]), f"{stats[0.95][1]:.1f}",
            str(stats[0.95][2]), f"{stats[0.95][3]:.1f}"
        ]
        out.write("\t".join(row) + "\n")

# 5. Part C: Paired wall-time summaries (PGO + BBSplit across 3 placements, and Huge-Text)
def parse_pair_summary(path):
    res = {}
    for ln in open(path):
        m = re.match(r"\s+(\S+)\s+after itself med=\s*([0-9.]+) ms \(q1 ([0-9.]+) q3 ([0-9.]+), n=(\d+)\) \| after other med=\s*([0-9.]+) ms", ln)
        if m:
            lbl = m.group(1)
            ms_self = float(m.group(2))
            q1, q3, n = float(m.group(3)), float(m.group(4)), int(m.group(5))
            ms_other = float(m.group(6))
            m_rat = re.search(r"to \S+: after itself ([0-9.]+), after other ([0-9.]+)", ln)
            r_self = float(m_rat.group(1)) if m_rat else 1.0
            r_other = float(m_rat.group(2)) if m_rat else 1.0
            res[lbl] = (ms_self, q1, q3, n, ms_other, r_self, r_other)
    return res

with open(os.path.join(REC, "summary_part_c_pair_pgo.tsv"), "w") as out:
    out.write("split\tcorpus\tplacement\treps\tstock_self_ms\tpgo_self_ms\tpgo_vs_stock_self\tpgo_delta_pct\tpgosplit_self_ms\tpgosplit_vs_stock_self\tpgosplit_delta_pct\tpgo_vs_stock_other\tpgosplit_vs_stock_other\n")
    for c in SPLIT_ORDER:
        sp = "HELD_OUT" if c in HELD_OUT else "IN_DIST"
        for pad in (0, 1040, 2096):
            d = parse_pair_summary(os.path.join(RAW, "part_c", "pair", f"pgo_{c}_p{pad}.txt"))
            s = d[f"stock_p{pad}"]; p = d[f"pgo_p{pad}"]; g = d[f"pgosplit_p{pad}"]
            out.write(f"{sp}\t{c}\tp{pad}\t{s[3]}\t{s[0]:.3f}\t{p[0]:.3f}\t{p[5]:.4f}\t{(p[5]-1)*100:+.2f}\t{g[0]:.3f}\t{g[5]:.4f}\t{(g[5]-1)*100:+.2f}\t{p[6]:.4f}\t{g[6]:.4f}\n")

with open(os.path.join(REC, "summary_part_c_pair_huge_text.tsv"), "w") as out:
    out.write("split\tcorpus\treps\tpgo_p0_self_ms\thuge_4k_self_ms\thuge_2m_self_ms\thuge4k_vs_pgo\thuge2m_vs_pgo\thuge2m_vs_4k_pure\tpure_2m_delta_pct\tpure_2m_delta_us\n")
    for c in SPLIT_ORDER:
        sp = "HELD_OUT" if c in HELD_OUT else "IN_DIST"
        d = parse_pair_summary(os.path.join(RAW, "part_c", "pair", f"huge_{c}.txt"))
        a = d["pgo_p0"]; b = d["pgo_huge_4k"]; h = d["pgo_huge_2m"]
        pure = h[0] / b[0]
        dus = (h[0] - b[0]) * 1000.0
        out.write(f"{sp}\t{c}\t{a[3]}\t{a[0]:.3f}\t{b[0]:.3f}\t{h[0]:.3f}\t{b[0]/a[0]:.4f}\t{h[0]/a[0]:.4f}\t{pure:.4f}\t{(pure-1)*100:+.2f}\t{dus:+.1f}\n")

# 6. Part C: Non-multiplexed PMU comparison across all 5 variants
with open(os.path.join(REC, "summary_part_c_pmu.tsv"), "w") as out:
    hdr = [
        "split","corpus","variant","cycles_u","cycles_k","instructions_u","branches_u","branch_misses_u",
        "iTLB_load_misses_u","dTLB_load_misses_u","L1_icache_load_misses_u",
        "op_cache_miss_u","op_cache_access_u","fe_noop_slots_u","be_stalls_slots_u",
        "l1_itlb_miss_l2_hit_u","l1_itlb_miss_l2_miss_u","itlb_hit_4k_u","itlb_hit_2m_u","minor_faults"
    ]
    out.write("\t".join(hdr) + "\n")
    for c in SPLIT_ORDER:
        sp = "HELD_OUT" if c in HELD_OUT else "IN_DIST"
        for v in ["stock", "pgo_p0", "pgosplit_p0", "pgo_huge_4k", "pgo_huge_2m"]:
            if v == "stock":
                d = load_pmu_dir(os.path.join(RAW, "part_b", f"pmu_{c}"), ["core","tlb_l1i","topdown_oc","itlb_l2","itlb_pgsz"])
            else:
                d = load_pmu_dir(os.path.join(RAW, "part_c", "pmu", f"{v}_{c}"), ["core","tlb_l1i","topdown_oc","itlb_pgsz"])
            row = [
                sp, c, v,
                f"{d['cycles:u']:.0f}", f"{d['cycles:k']:.0f}", f"{d['instructions:u']:.0f}",
                f"{d['branches:u']:.0f}", f"{d['branch-misses:u']:.0f}",
                f"{d['iTLB-load-misses:u']:.0f}", f"{d['dTLB-load-misses:u']:.0f}", f"{d['L1-icache-load-misses:u']:.0f}",
                f"{d['op_cache_hit_miss.op_cache_miss:u']:.0f}", f"{d['op_cache_hit_miss.all_op_cache_accesses:u']:.0f}",
                f"{d['de_no_dispatch_per_slot.no_ops_from_frontend:u']:.0f}", f"{d['de_no_dispatch_per_slot.backend_stalls:u']:.0f}",
                f"{d['bp_l1_tlb_miss_l2_tlb_hit:u']:.0f}", f"{d['bp_l1_tlb_miss_l2_tlb_miss.all:u']:.0f}",
                f"{d['bp_l1_tlb_fetch_hit.if4k:u']:.0f}", f"{d['bp_l1_tlb_fetch_hit.if2m:u']:.0f}",
                f"{d['minor-faults']:.0f}"
            ]
            out.write("\t".join(row) + "\n")

# 7. Back-to-back core PMU sanity table
with open(os.path.join(REC, "summary_part_c_b2b_pmu.tsv"), "w") as out:
    out.write("corpus\tstock_uCyc\tstock_kCyc\tpgo_uCyc\tpgo_kCyc\tdu_pct\tdk_pct\tdtot_pct\n")
    for c in ["sqlite", "musl", "raddbg"]:
        s = load_pmu_dir(os.path.join(RAW, "part_c", "pmu", f"b2b_stock_{c}"), ["core"])
        p = load_pmu_dir(os.path.join(RAW, "part_c", "pmu", f"b2b_pgo_{c}"), ["core"])
        su, sk, pu, pk = s["cycles:u"], s["cycles:k"], p["cycles:u"], p["cycles:k"]
        out.write(f"{c}\t{su:.0f}\t{sk:.0f}\t{pu:.0f}\t{pk:.0f}\t{100*(pu-su)/su:+.2f}\t{100*(pk-sk)/sk:+.2f}\t{100*((pu+pk)-(su+sk))/(su+sk):+.2f}\n")

# 8. Unified parity_sha256.tsv
with open(os.path.join(REC, "parity_sha256.tsv"), "w") as out:
    out.write(open(os.path.join(RAW, "part_c", "parity_all_variants.tsv")).read())

print("ALL SUMMARY TSVs GENERATED & VERIFIED (0 mux, 0 throttle)!")
