#!/usr/bin/env python3
import bisect, json, os, re, subprocess
from collections import Counter, defaultdict

DIR = os.path.expanduser("~/buster-fast-bench/5230-5250-agy")
BIN = f"{DIR}/base/buster-wf-nopie"
PROF = f"{DIR}/prof_partB"
OUT = f"{DIR}/results/partB_v2"
os.makedirs(OUT, exist_ok=True)

# 1. Symbols + sizes + section from readelf/nm
syms = []
with open(f"{PROF}/nm_nopie.txt") as f:
    for line in f:
        ps = line.split()
        if len(ps) >= 4 and ps[2] in ('t', 'T', 'w', 'W'):
            a = int(ps[0], 16)
            sz = int(ps[1], 16)
            syms.append((a, a + sz, ps[3], sz))
syms.sort()
starts = [s[0] for s in syms]
sym_size = {s[2]: s[3] for s in syms}

def addr_to_sym(a):
    i = bisect.bisect_right(starts, a) - 1
    if i >= 0 and syms[i][0] <= a < syms[i][1]:
        return syms[i][2], a - syms[i][0]
    return None, 0

# 2. Disassemble entire binary once -> ordered addr list + asm dict
print("Disassembling binary...")
dis_proc = subprocess.check_output(["objdump", "-d", "--no-show-raw-insn", BIN], text=True)
asm_addrs = []
asm_by_addr = {}
for line in dis_proc.splitlines():
    m = re.match(r'\s+([0-9a-f]+):\s+(.*)', line)
    if m:
        a = int(m.group(1), 16)
        asm_addrs.append(a)
        asm_by_addr[a] = m.group(2).strip()

BRANCH_RE = re.compile(r'^(j[a-z]+|call|ret|loop|bnd\s+j|notrack\s+j)')
def norm_ibs_brn_pc(a):
    ins = asm_by_addr.get(a, "")
    if BRANCH_RE.match(ins):
        return a
    # Macro-op fused cmp/test/alu + jcc: advance to immediate next instruction if it is a branch!
    i = bisect.bisect_right(asm_addrs, a)
    if i < len(asm_addrs) and asm_addrs[i] - a <= 12:
        nxt = asm_addrs[i]
        if BRANCH_RE.match(asm_by_addr.get(nxt, "")):
            return nxt
    return a

def prev_insn_of(a):
    i = bisect.bisect_left(asm_addrs, a)
    if i > 0:
        return asm_by_addr.get(asm_addrs[i-1], "")
    return ""

# 3. Map every function start to source file via llvm-symbolizer --output-style=JSON
fn_addrs = [s for s in syms if 0x402000 <= s[0] < 0x500000]
p = subprocess.run(["llvm-symbolizer", f"--obj={BIN}", "--output-style=JSON", "--no-inlines"],
                   input="\n".join(hex(s[0]) for s in fn_addrs) + "\n", text=True, capture_output=True, check=True)
sym_src = {}
for s, line in zip(fn_addrs, p.stdout.splitlines()):
    obj = json.loads(line)
    if obj.get("Symbol"):
        fr = obj["Symbol"][0]
        fn = re.sub(r'^.*/src/buster/compiler/', '', fr.get("FileName", ""))
        fn = re.sub(r'^.*/tools/wavefront/', '', fn)
        sym_src[s[2]] = f"{fn}:{fr.get('Line', 0)}"

# Exact non-FUNC_BODY symbols in c_wavefront_lower.c / c_wavefront_c17_cold.c
NON_FB_EXACT = {
    "wf_structure_tile", "wf_structure_tail_cold",
    "wf_lower_tile", "wf_lower_file_scope_item", "wf_lower_file_scope_cold",
    "wf_lower_global_var_cold", "wf_lower_typedef_cold", "wf_lower_enum_cold",
    "wf_lower_struct_def_cold", "wf_flush_queued_fns", "wf_emit_referenced_inlines_cold",
    "wf_parse_fn_params_cold", "wf_parse_func_header_cold", "wf_parse_struct_body_cold",
    "wf_init_global_mem_cold", "wf_eval_const_expr_cold", "wf_skip_attr_cold",
    "wf_record_decl_cold", "wf_define_struct_cold", "wf_register_fn_proto_cold",
    "wf_encode_flush", "wf_flush_and_patch_tile", "wf_flush_mops_cold",
    "wf_add_sym_id", "wf_add_reloc_cold",
    "wf_defer_static_inline_cold", "wf_member_insert", "wf_member_set_create_cold",
    "wf_make_array_type_cold", "wf_parse_enum_body_cold", "wf_parse_struct_fields_cold",
    "wf_unit_is_unity", "wf_mark_fn_used_cold",
}

def classify_stage(sym):
    if not sym: return "OTHER"
    if sym in ("wf_encode_flush", "wf_flush_and_patch_tile", "wf_flush_mops_cold"):
        return "ENCODE"
    if sym in NON_FB_EXACT:
        return "FILE_SCOPE_OR_STRUCT"
    src = sym_src.get(sym, "")
    if "c_wavefront_lex.c" in src: return "LEX"
    if "c_wavefront_intern.c" in src: return "INTERN"
    if "c_wavefront_pp.c" in src: return "PP"
    if "c_wavefront_encode.c" in src: return "ENCODE"
    if "c_wavefront_lower.c" in src or "c_wavefront_c17_cold.c" in src:
        if any(k in sym for k in ("global", "file_scope", "typedef", "enum_", "struct_def", "struct_body", "fn_params", "func_header", "queued_fn", "referenced_inline", "structure_t", "parse_attr", "asm_rename", "add_sym", "add_reloc", "intern_", "defer_static", "member_insert")):
            return "FILE_SCOPE_OR_STRUCT"
        return "FUNC_BODY"
    return "DRIVER_OR_OTHER"

def symbolize_pcs_json(pc_list):
    if not pc_list: return {}
    inp = "\n".join(hex(a) for a in pc_list) + "\n"
    p = subprocess.run(["llvm-symbolizer", f"--obj={BIN}", "--output-style=JSON", "--inlines"],
                       input=inp, text=True, capture_output=True, check=True)
    res = {}
    for pc, line in zip(pc_list, p.stdout.splitlines()):
        obj = json.loads(line)
        frames = []
        for fr in obj.get("Symbol", []):
            fn = fr.get("FunctionName", "?")
            fpath = fr.get("FileName", "")
            fpath = re.sub(r'^.*/src/buster/compiler/', '', fpath)
            fpath = re.sub(r'^.*/tools/wavefront/', '', fpath)
            ln = fr.get("Line", 0)
            frames.append(f"{fn}@{fpath}:{ln}")
        res[pc] = " <- ".join(frames)
    return res

def process_unit(unit, has_hi_ibs=True):
    print(f"Processing {unit}...")
    lbr_cyc_t = Counter()
    lbr_cyc_m = Counter()
    out = subprocess.check_output(["perf", "script", "-i", f"{PROF}/{unit}_lbr_cyc.data", "-F", "brstack"], text=True, stderr=subprocess.DEVNULL)
    for tok in out.split():
        ps = tok.split("/")
        if len(ps) >= 3 and ps[0].startswith("0x"):
            a = int(ps[0], 16)
            if 0x402000 <= a < 0x500000:
                lbr_cyc_t[a] += 1
                if ps[2] == "M": lbr_cyc_m[a] += 1

    lbr_misp_topM = Counter()
    out = subprocess.check_output(["perf", "script", "-i", f"{PROF}/{unit}_lbr_misp.data", "-F", "ip,brstack"], text=True, stderr=subprocess.DEVNULL)
    for line in out.splitlines():
        toks = line.split()
        if not toks: continue
        for tok in toks[1:]:
            ps = tok.split("/")
            if len(ps) >= 3 and ps[0].startswith("0x"):
                a = int(ps[0], 16)
                if 0x402000 <= a < 0x500000 and ps[2] == "M":
                    lbr_misp_topM[a] += 1
                    break

    ibs_file = f"{PROF}/{unit}_ibs_op_hi.data" if has_hi_ibs else f"{PROF}/{unit}_ibs_op.data"
    ibs_misp = Counter()
    ibs_misp_t = Counter()
    ibs_misp_nt = Counter()
    ibs_brn = Counter()
    ibs_uops = Counter()
    fused_fixed = 0
    proc = subprocess.Popen(["perf", "report", "-D", "-i", ibs_file], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
    cur_rip = None
    for line in proc.stdout:
        if line.startswith("IbsOpRip:"):
            cur_rip = int(line.split()[1], 16)
        elif line.startswith("ibs_op_data:") and cur_rip is not None:
            if 0x402000 <= cur_rip < 0x500000:
                ibs_uops[cur_rip] += 1
                if "BrnRet 1" in line:
                    npc = norm_ibs_brn_pc(cur_rip)
                    if npc != cur_rip: fused_fixed += 1
                    ibs_brn[npc] += 1
                    if "OpBrnMisp 1" in line:
                        ibs_misp[npc] += 1
                        if "OpBrnTaken 1" in line: ibs_misp_t[npc] += 1
                        else: ibs_misp_nt[npc] += 1
            cur_rip = None
    proc.wait()

    # IBS Fetch
    ibsf_tot = Counter()
    ibsf_ic = Counter()
    ibsf_oc = Counter()
    ibsf_l2 = Counter()
    ibsf_lat = Counter()
    proc = subprocess.Popen(["perf", "report", "-D", "-i", f"{PROF}/{unit}_ibs_fetch.data"], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
    cur_ic = cur_oc = cur_l2 = cur_lat = 0
    for line in proc.stdout:
        if line.startswith("ibs_fetch_ctl:"):
            m_ic = re.search(r'IcMiss (\d+)', line)
            m_oc = re.search(r'FetchOcMiss (\d+)', line)
            m_l2 = re.search(r'L2Miss (\d+)', line)
            m_lat = re.search(r'Lat\s+(\d+)', line)
            cur_ic = int(m_ic.group(1)) if m_ic else 0
            cur_oc = int(m_oc.group(1)) if m_oc else 0
            cur_l2 = int(m_l2.group(1)) if m_l2 else 0
            cur_lat = int(m_lat.group(1)) if m_lat else 0
        elif line.startswith("IbsFetchLinAd:"):
            a = int(line.split()[1], 16)
            if 0x402000 <= a < 0x500000:
                sym, _ = addr_to_sym(a)
                if sym:
                    ibsf_tot[sym] += 1
                    if cur_ic: ibsf_ic[sym] += 1
                    if cur_oc: ibsf_oc[sym] += 1
                    if cur_l2: ibsf_l2[sym] += 1
                    ibsf_lat[sym] += cur_lat
    proc.wait()

    # ic_l2 & oc_miss PMU
    pmu_ic = Counter()
    for line in subprocess.check_output(["perf", "script", "-i", f"{PROF}/{unit}_ic_l2.data", "-F", "ip"], text=True, stderr=subprocess.DEVNULL).splitlines():
        s = line.strip()
        if s:
            a = int(s, 16)
            if 0x402000 <= a < 0x500000:
                sym, _ = addr_to_sym(a)
                if sym: pmu_ic[sym] += 1
    pmu_oc = Counter()
    for line in subprocess.check_output(["perf", "script", "-i", f"{PROF}/{unit}_oc_miss.data", "-F", "ip"], text=True, stderr=subprocess.DEVNULL).splitlines():
        s = line.strip()
        if s:
            a = int(s, 16)
            if 0x402000 <= a < 0x500000:
                sym, _ = addr_to_sym(a)
                if sym: pmu_oc[sym] += 1

    all_pcs = set(ibs_misp.keys()) | set(lbr_misp_topM.keys()) | set(lbr_cyc_m.keys())
    fb_pcs = [a for a in all_pcs if classify_stage(addr_to_sym(a)[0]) == "FUNC_BODY"]
    sym_map = symbolize_pcs_json(fb_pcs)

    fn_stats = defaultdict(lambda: Counter())
    stage_ibs_m = Counter()
    stage_lbr_m = Counter()
    for a in all_pcs:
        sym, _ = addr_to_sym(a)
        stg = classify_stage(sym)
        stage_ibs_m[stg] += ibs_misp[a]
        stage_lbr_m[stg] += lbr_misp_topM[a]
        if sym:
            fn_stats[sym]["ibs_m"] += ibs_misp[a]
            fn_stats[sym]["ibs_t"] += ibs_misp_t[a]
            fn_stats[sym]["ibs_nt"] += ibs_misp_nt[a]
            fn_stats[sym]["lbr_m"] += lbr_misp_topM[a]
            fn_stats[sym]["lbr_c"] += lbr_cyc_m[a]
    for a, c in ibs_uops.items():
        sym, _ = addr_to_sym(a)
        if sym: fn_stats[sym]["ibs_uops"] += c

    summary = {
        "unit": unit,
        "fused_ibs_brn_aligned": fused_fixed,
        "stage_ibs_misp": dict(stage_ibs_m),
        "stage_lbr_misp": dict(stage_lbr_m),
        "fb_ibs_misp_total": sum(ibs_misp[a] for a in fb_pcs),
        "fb_ibs_misp_taken": sum(ibs_misp_t[a] for a in fb_pcs),
        "fb_ibs_misp_not_taken": sum(ibs_misp_nt[a] for a in fb_pcs),
        "fb_lbr_misp_topM_total": sum(lbr_misp_topM[a] for a in fb_pcs),
        "fb_lbr_cyc_M_total": sum(lbr_cyc_m[a] for a in fb_pcs),
        "fb_n_pcs": len(fb_pcs),
        "fb_ibsf_tot": sum(ibsf_tot[s] for s in ibsf_tot if classify_stage(s) == "FUNC_BODY"),
        "fb_ibsf_ic": sum(ibsf_ic[s] for s in ibsf_ic if classify_stage(s) == "FUNC_BODY"),
        "fb_ibsf_oc": sum(ibsf_oc[s] for s in ibsf_oc if classify_stage(s) == "FUNC_BODY"),
        "fb_pmu_ic": sum(pmu_ic[s] for s in pmu_ic if classify_stage(s) == "FUNC_BODY"),
        "fb_pmu_oc": sum(pmu_oc[s] for s in pmu_oc if classify_stage(s) == "FUNC_BODY"),
    }
    with open(f"{OUT}/{unit}_summary.json", "w") as f:
        json.dump(summary, f, indent=2)

    with open(f"{OUT}/{unit}_fb_funcs.tsv", "w") as f:
        f.write("sym\tsize_B\tibs_uops\tibs_misp\tibs_t\tibs_nt\tlbr_misp_topM\tlbr_cyc_M\tibsf_tot\tibsf_ic\tibsf_oc\tibsf_l2\tibsf_lat\tpmu_ic\tpmu_oc\tsrc\n")
        fb_syms = [s for s in set(list(fn_stats.keys()) + list(ibsf_tot.keys()) + list(pmu_ic.keys())) if classify_stage(s) == "FUNC_BODY"]
        fb_syms.sort(key=lambda s: (fn_stats[s]["ibs_m"], fn_stats[s]["lbr_m"]), reverse=True)
        for s in fb_syms:
            st = fn_stats[s]
            f.write(f"{s}\t{sym_size.get(s,0)}\t{st['ibs_uops']}\t{st['ibs_m']}\t{st['ibs_t']}\t{st['ibs_nt']}\t{st['lbr_m']}\t{st['lbr_c']}\t{ibsf_tot[s]}\t{ibsf_ic[s]}\t{ibsf_oc[s]}\t{ibsf_l2[s]}\t{ibsf_lat[s]}\t{pmu_ic[s]}\t{pmu_oc[s]}\t{sym_src.get(s,'')}\n")

    fb_pcs.sort(key=lambda a: (ibs_misp[a], lbr_misp_topM[a]), reverse=True)
    with open(f"{OUT}/{unit}_fb_all_pcs.tsv", "w") as f:
        f.write("pc\tsym\toff\tibs_m\tibs_t\tibs_nt\tibs_brn\tlbr_m_top\tlbr_c_m\tlbr_c_t\tprev_asm\tasm\tinline_stack\n")
        for a in fb_pcs:
            sym, off = addr_to_sym(a)
            f.write(f"0x{a:x}\t{sym}\t+0x{off:x}\t{ibs_misp[a]}\t{ibs_misp_t[a]}\t{ibs_misp_nt[a]}\t{ibs_brn[a]}\t{lbr_misp_topM[a]}\t{lbr_cyc_m[a]}\t{lbr_cyc_t[a]}\t{prev_insn_of(a)}\t{asm_by_addr.get(a,'')}\t{sym_map.get(a,'')}\n")

    print(f"  {unit}: fused_aligned={fused_fixed} | FB ibs_m={summary['fb_ibs_misp_total']} (T={summary['fb_ibs_misp_taken']}, NT={summary['fb_ibs_misp_not_taken']}) | lbr_m={summary['fb_lbr_misp_topM_total']} | n_pcs={len(fb_pcs)}")

process_unit("sqlite3", True)
process_unit("raddbg", True)
process_unit("lua33", False)
print("DONE v2")
