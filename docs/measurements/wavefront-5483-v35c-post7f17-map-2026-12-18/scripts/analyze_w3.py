#!/usr/bin/env python3
"""
Census V3.5-C Part 3 Analyzer: Post-#5304 + #5247 Cold KERNEL (cycles:k), THP,
smaps Arena Footprint, wf_grow_*_cold Overflows, and MEDIUM_UNIT vfs_slab Tail.
"""
import glob, json, os, re
from collections import Counter, defaultdict

WORK = os.path.expanduser("~/buster-fast-bench/census-5483-v35c-post7f17-map")
RAW_STAT = f"{WORK}/raw/w1_stat"
RAW_K = f"{WORK}/raw/w3_kprof"
RAW_P = f"{WORK}/raw/w3_probe"
OUT = f"{WORK}/out"
os.makedirs(OUT, exist_ok=True)

CORPORA = ["sqlite3", "shell", "raddbg", "radbin", "lnk", "lua33", "musl1336", "stdio_med"]

def parse_stat_json(path):
    ev = {}
    if not os.path.exists(path):
        return ev
    for line in open(path):
        line = line.strip()
        if not line: continue
        o = json.loads(line)
        if "event" in o and "counter-value" in o:
            try:
                ev[o["event"]] = float(o["counter-value"])
            except ValueError:
                pass
    return ev

def parse_wall(path):
    if not os.path.exists(path): return 0.0
    m = re.search(r"wall median ([0-9.]+) ms", open(path).read())
    return float(m.group(1)) if m else 0.0

def parse_vmstat_thp(path):
    if not os.path.exists(path): return 0.0
    txt = open(path).read()
    m = re.search(r"before=\[(.*?)\] after=\[(.*?)\]", txt)
    if not m: return 0.0
    b = dict(kv.split("=") for kv in m.group(1).split())
    a = dict(kv.split("=") for kv in m.group(2).split())
    return (int(a.get("thp_fault_alloc", 0)) - int(b.get("thp_fault_alloc", 0))) / 5.0

def parse_smaps_totals(path):
    rss = anon = ahp = 0
    if not os.path.exists(path): return 0.0, 0.0, 0.0, 0
    for line in open(path):
        if line.startswith("Rss:"):
            rss += int(line.split()[1])
        elif line.startswith("Anonymous:"):
            anon += int(line.split()[1])
        elif line.startswith("AnonHugePages:"):
            ahp += int(line.split()[1])
    return rss / 1024.0, anon / 1024.0, ahp / 1024.0, ahp // 2048

def classify_ksym(sym):
    s = sym.lower()
    if "clear_page" in s or "rep_stos" in s or "folio_zero" in s:
        return "1_clear_page_zeroing"
    if any(k in s for k in (
        "vfs_", "openat", "path_open", "lookup_", "link_path_walk", "d_alloc", "dput",
        "inode", "shmem_file", "shmem_write", "shmem_read", "shmem_get_folio", "shmem_alloc",
        "copy_page_to_iter", "copy_page_from_iter", "_copy_to_iter", "_copy_from_iter",
        "ksys_read", "ksys_write", "sys_read", "sys_write", "sys_openat", "sys_close",
        "sys_newfstat", "sys_fstat", "sys_stat", "fget", "fput", "filp_close", "__close_fd",
        "fd_install", "get_unused_fd", "utimensat", "ftruncate", "ext4", "xfs", "btrfs",
        "filemap_", "generic_file", "generic_perform_write", "iter_file_splice", "rw_verify",
        "filename_lookup", "getname", "putname", "security_file", "apparmor", "d_lookup",
        "step_into", "terminate_walk", "mntput", "nd_jump", "do_dentry_open", "path_init",
        "simple_lookup", "tmpfs", "truncate_inode",
    )):
        return "2_vfs_file_io"
    if any(k in s for k in (
        "mmap", "munmap", "madvise", "unmap_", "zap_", "tlb_", "free_pages", "release_pages",
        "free_unref", "free_pcp", "free_one_page", "vma_", "mas_", "mt_", "mmput", "exit_mmap",
        "vm_area", "do_vmi", "remove_vma", "unlink_anon_vmas", "anon_vma", "arch_get_unmapped",
        "pgd_", "p4d_", "pud_", "pmd_", "pte_", "flush_tlb", "native_flush_tlb",
        "folio_batch_move", "lru_add", "__folio_put",
    )):
        return "3_mmap_munmap_madvise_exit"
    if any(k in s for k in (
        "page_fault", "handle_mm_fault", "do_anonymous_page", "do_huge_pmd", "fault",
        "alloc_pages", "folio_alloc", "get_page_from_freelist", "rmqueue", "prep_new_page",
        "prep_compound", "post_alloc_hook", "memcg", "charge_memcg", "try_charge",
        "mod_lruvec", "lruvec", "__mod_node_page_state", "up_read", "down_read",
        "lock_vma", "vma_start_read", "find_vma", "mtree_load",
    )):
        return "4_fault_alloc_mm"
    if any(k in s for k in (
        "execve", "bprm", "load_elf", "begin_new_exec", "do_exit", "exit_mm", "exit_files",
        "copy_process", "schedule", "syscall_", "entry_SYSCALL", "do_syscall_64",
        "irqentry", "asm_exc",
    )):
        return "5_exec_exit_syscall"
    return "6_other_kernel"

def parse_kprof(path):
    """Parse perf report --no-children -n for kernel symbols."""
    buckets = Counter()
    syms = []
    tot_samples = 0
    if not os.path.exists(path):
        return buckets, syms, 0
    for line in open(path):
        # e.g. "    33.73%       512  [kernel.kallsyms]  [k] clear_page_erms"
        m = re.match(r'\s*([0-9.]+)%\s+(\d+)\s+\S+\s+\[[k.]\]\s+(\S+)', line)
        if m:
            pct = float(m.group(1))
            s = int(m.group(2))
            sym = m.group(3)
            tot_samples += s
            b = classify_ksym(sym)
            buckets[b] += pct
            syms.append((pct, s, sym, b))
    return buckets, syms, tot_samples

def parse_clear_page_callers(kcall_path):
    """Parse --call-graph folded under handle_mm_fault / top-level chains for clear_page_erms & filemap faults."""
    callers = Counter()
    if not os.path.exists(kcall_path):
        return callers
    in_hmmf = False
    for line in open(kcall_path):
        # Header line for a symbol block: "    51.35%     0.05%             4  [kernel.kallsyms]          [.] handle_mm_fault"
        mh = re.match(r'\s*[0-9.]+%\s+[0-9.]+%\s+\d+\s+\S+\s+\[[k.]\]\s+(\S+)', line)
        if mh:
            in_hmmf = (mh.group(1) == "handle_mm_fault")
            continue
        if not in_hmmf:
            continue
        m = re.match(r'^([0-9.]+)%\s+(\S+)', line.strip())
        if not m:
            continue
        pct = float(m.group(1))
        chain = m.group(2)
        if "clear_page" in chain or "folio_zero" in chain:
            if "do_huge_pmd_wp_page" in chain:
                callers["clear_page:do_huge_pmd_wp_page_5279_cow"] += pct
            elif "do_huge_pmd_anonymous_page" in chain or "vma_alloc_anon_folio_pmd" in chain:
                callers["clear_page:do_huge_pmd_anonymous_page_thp"] += pct
            elif "shmem_" in chain:
                callers["clear_page:shmem_tmpfs_zero"] += pct
            elif "do_anonymous_page" in chain or "do_wp_page" in chain:
                callers["clear_page:do_anonymous_page_4k"] += pct
            else:
                callers["clear_page:other"] += pct
        elif "filemap_map_pages" in chain or "do_fault" in chain or "shmem_fault" in chain:
            callers["fault:filemap_or_shared_map"] += pct
        elif "do_anonymous_page" in chain:
            callers["fault:anon_4k_plumbing"] += pct
        elif "do_huge_pmd" in chain:
            callers["fault:thp_plumbing"] += pct
    return callers

def decode_init_class(flags_str):
    try:
        fl = int(flags_str, 0)
    except Exception:
        return "?"
    # From c_wavefront_base.h:
    # ALREADY_ZERO=1, SMALL=2, MEDIUM=4, LARGE_SINGLE=8, UNITY=16, DIRECT_ELF=32, BATCH=64, DENSE_TILE=128, LARGE_4M=256
    tags = []
    if fl & 16: tags.append("unity")
    if fl & 64: tags.append("batch")
    if fl & 256: tags.append("large4m")
    if fl & 8: tags.append("large_single")
    if fl & 4: tags.append("medium")
    if fl & 2: tags.append("small")
    if fl & 128: tags.append("dense_tile")
    if fl & 32: tags.append("direct_elf")
    return "+".join(tags) if tags else f"flags_{fl}"

# ---------------------------------------------------------------------------
# 1. Master Part 3 Corpora Summary (THP=on vs THP=off + kprof buckets)
# ---------------------------------------------------------------------------
corp_rows = []
kbreak_rows = []
clr_caller_rows = []
thp_rows = []
grow_rows = []
med_rows = []

for c in CORPORA:
    ev_on = parse_stat_json(f"{RAW_STAT}/{c}_passA.json")
    ev_off = parse_stat_json(f"{RAW_K}/{c}_stat_off.json")
    w_on = parse_wall(f"{RAW_STAT}/{c}_wall_on.txt")
    w_off = parse_wall(f"{RAW_K}/{c}_wall_off.txt")
    thp_fa = parse_vmstat_thp(f"{RAW_STAT}/{c}_vmstat.txt")

    rss_on, anon_on, ahp_on, thp_smaps = parse_smaps_totals(f"{RAW_P}/{c}.thp_on.smaps.txt")
    rss_off, anon_off, _, _ = parse_smaps_totals(f"{RAW_P}/{c}.thp_off.smaps.txt")

    cu_on = ev_on.get("cycles:u", 0.0) / 1e6
    ck_on = ev_on.get("cycles:k", 0.0) / 1e6
    mf_on = ev_on.get("minor-faults", 0.0)
    cu_off = ev_off.get("cycles:u", 0.0) / 1e6
    ck_off = ev_off.get("cycles:k", 0.0) / 1e6
    mf_off = ev_off.get("minor-faults", 0.0)

    kb_on, ksyms_on, _ = parse_kprof(f"{RAW_K}/{c}_kprof_on.txt")
    clr_pct = kb_on.get("1_clear_page_zeroing", 0.0)
    vfs_pct = kb_on.get("2_vfs_file_io", 0.0)
    mm_pct = kb_on.get("3_mmap_munmap_madvise_exit", 0.0)
    flt_pct = kb_on.get("4_fault_alloc_mm", 0.0)
    ex_pct = kb_on.get("5_exec_exit_syscall", 0.0)
    oth_pct = max(0.0, 100.0 - (clr_pct + vfs_pct + mm_pct + flt_pct + ex_pct))

    clr_callers = parse_clear_page_callers(f"{RAW_K}/{c}_kcall_on.txt")
    for ck_name, pct in sorted(clr_callers.items(), key=lambda kv: kv[1], reverse=True):
        clr_caller_rows.append((c, ck_name, pct, ck_on * pct / 100.0))

    # Count grows from probe
    gfile = f"{RAW_P}/{c}.thp_on.grows.tsv"
    g_cnt = 0
    if os.path.exists(gfile):
        for line in open(gfile):
            if line.startswith("idx\t") or not line.strip(): continue
            ps = line.strip().split("\t")
            g_cnt += 1
            grow_rows.append((c,) + tuple(ps))

    # Parse smaps VMA advice + AnonHugePages to identify actual 2 MiB THPs accurately!
    smap_vmas = []
    smf = f"{RAW_P}/{c}.thp_on.smaps.txt"
    if os.path.exists(smf):
        cur_v = None
        for line in open(smf):
            mv = re.match(r'^([0-9a-f]+)-([0-9a-f]+)\s+', line)
            if mv:
                cur_v = [int(mv.group(1), 16), int(mv.group(2), 16), 0, ""]
                smap_vmas.append(cur_v)
            elif cur_v is not None:
                if line.startswith("AnonHugePages:"):
                    cur_v[2] = int(line.split()[1])
                elif line.startswith("VmFlags:"):
                    fl = line.split()
                    if "hg" in fl: cur_v[3] = "hg"
                    elif "nh" in fl: cur_v[3] = "nh"
                    else: cur_v[3] = "UNADVISED"

    def vma_info(va):
        for lo, hi, ahp, adv in smap_vmas:
            if lo <= va < hi:
                return ahp, adv
        return 0, "?"

    # Read probe thps.tsv (filter to 2 MiB slots where resident_4k == 512 AND VMA has AnonHugePages > 0!)
    tfile = f"{RAW_P}/{c}.thp_on.thps.tsv"
    if os.path.exists(tfile):
        for line in open(tfile):
            if line.startswith("arena\t") or not line.strip(): continue
            ps = line.strip().split("\t")
            # arena subregion slot_va start_va rel_off rel_al sub_off len_b n4k res_4k nz_4k
            if len(ps) >= 11:
                arena, sub, slot_va_s, _, rel_off_s, rel_al_s, sub_off_s, len_b, n4k, res_4k, nz_4k = ps[:11]
                va = int(slot_va_s, 16)
                ahp_kb, adv = vma_info(va)
                if int(res_4k) == 512 and int(len_b) == 2097152 and ahp_kb >= 2048:
                    fill_pct = 100.0 * int(nz_4k) / 512.0
                    flag = "OK"
                    if adv == "UNADVISED":
                        flag = "UNADVISED_WASTE"
                    elif int(nz_4k) < 120:
                        flag = "LOW_FILL_<23%"
                    thp_rows.append((
                        c, arena, sub, str(int(rel_al_s)//1024), str(int(sub_off_s)//1024),
                        adv, res_4k, nz_4k, f"{int(nz_4k)*4}", f"{fill_pct:.1f}", flag,
                    ))

    # Read MEDIUM_UNIT meta
    if c == "stdio_med":
        mfile = f"{RAW_P}/{c}.thp_on.meta.tsv"
        if os.path.exists(mfile):
            for line in open(mfile):
                if line.strip():
                    med_rows.append(line.strip())

    # Read meta for post-#5304 inl_data_used vs inl_tok_used
    meta = {}
    mfile = f"{RAW_P}/{c}.thp_on.meta.tsv"
    if os.path.exists(mfile):
        for line in open(mfile):
            ps = line.strip().split("\t")
            if len(ps) >= 2:
                meta[ps[0]] = ps[1]

    corp_rows.append((
        c, decode_init_class(meta.get("init_flags", "0")), rss_on, anon_on, ahp_on, thp_smaps, thp_fa,
        rss_off, anon_off, w_on, cu_on, ck_on, mf_on,
        clr_pct, ck_on * clr_pct / 100.0, vfs_pct, ck_on * vfs_pct / 100.0,
        mm_pct, ck_on * mm_pct / 100.0, flt_pct, ck_on * flt_pct / 100.0,
        w_off, cu_off, ck_off, mf_off, g_cnt,
        meta.get("max_inl_tok_used", "0"), meta.get("max_inl_data_used", "0"),
    ))
    kbreak_rows.append((c, ck_on, clr_pct, vfs_pct, mm_pct, flt_pct, ex_pct, oth_pct,
                        ck_on*clr_pct/100, ck_on*vfs_pct/100, ck_on*mm_pct/100, ck_on*flt_pct/100, ck_on*ex_pct/100, ck_on*oth_pct/100))

with open(f"{OUT}/part3_corpora_kernel_7f17.tsv", "w") as f:
    f.write("corpus\tinit_class\trss_on_mb\tanon_on_mb\tahp_mb\tthp_smaps\tthp_vmstat\trss_off_mb\tanon_off_mb\twall_on_ms\tcyc_u_on_M\tcyc_k_on_M\tminflt_on\tclr_pct_k\tclr_M\tvfs_pct_k\tvfs_M\tmmap_pct_k\tmmap_M\tflt_pct_k\tflt_M\twall_off_ms\tcyc_u_off_M\tcyc_k_off_M\tminflt_off\tgrow_cnt\tinl_tok_used\tinl_data_used\n")
    for r in corp_rows:
        f.write(
            f"{r[0]}\t{r[1]}\t{r[2]:.2f}\t{r[3]:.2f}\t{r[4]:.1f}\t{r[5]}\t{r[6]:.1f}\t"
            f"{r[7]:.2f}\t{r[8]:.2f}\t{r[9]:.3f}\t{r[10]:.3f}\t{r[11]:.3f}\t{r[12]:.0f}\t"
            f"{r[13]:.2f}\t{r[14]:.3f}\t{r[15]:.2f}\t{r[16]:.3f}\t{r[17]:.2f}\t{r[18]:.3f}\t{r[19]:.2f}\t{r[20]:.3f}\t"
            f"{r[21]:.3f}\t{r[22]:.3f}\t{r[23]:.3f}\t{r[24]:.0f}\t{r[25]}\t{r[26]}\t{r[27]}\n"
        )

with open(f"{OUT}/part3_clear_page_callers_7f17.tsv", "w") as f:
    f.write("corpus\tcaller_path\tpct_of_k\tcyc_M\n")
    for r in clr_caller_rows:
        f.write(f"{r[0]}\t{r[1]}\t{r[2]:.2f}\t{r[3]:.3f}\n")

with open(f"{OUT}/part3_thps_7f17.tsv", "w") as f:
    f.write("corpus\tarena\tsubregion\trel_aligned_kb\tsub_off_kb\tadvice\tres_4k\tnonzero_4k\tnonzero_kb\tfill_pct\tflag\n")
    for r in thp_rows:
        f.write("\t".join(r) + "\n")

with open(f"{OUT}/part3_grows_7f17.tsv", "w") as f:
    f.write("corpus\tidx\tfunc\told_cap\tnew_cap\tlive\talloc_bytes\tcopy_bytes\tgrow_slab_used_after\tin_grow_slab\n")
    for r in grow_rows:
        f.write("\t".join(r) + "\n")

with open(f"{OUT}/part3_medium_unit_meta_7f17.tsv", "w") as f:
    for line in med_rows:
        f.write(line + "\n")

print("PART 3 ANALYSIS COMPLETE!")
