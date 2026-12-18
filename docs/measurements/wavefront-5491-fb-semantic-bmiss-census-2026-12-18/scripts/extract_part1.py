#!/usr/bin/env python3
"""
Census #5491 Part 1 Extractor:
Parses baselines, --perf-stages, ELF sections, zero-skid LBR (-j any,u),
zero-skid IBS Op cnt_ctl=0 (cycles) and cnt_ctl=1 (dispatched ops),
and maps every FUNC_BODY mispredict PC via llvm-symbolizer --inlines + objdump disassembly.
"""
import bisect
import json
import os
import re
import subprocess
import sys
from collections import Counter, defaultdict

WORK = os.path.expanduser("~/buster-fast-bench/census-5491-fb-semantic-bmiss")
BIN = f"{WORK}/bin/buster-wf-cc-g"
SRC = f"{WORK}/src"
RAW = f"{WORK}/raw"
DATA = f"{WORK}/raw_data"
OUT = f"{WORK}/out"
os.makedirs(OUT, exist_ok=True)

CORPORA = ["sqlite3", "raddbg", "lnk", "lua33", "musl1336"]

# 1. Load cold perf stat baselines
baselines = {}
for c in CORPORA:
    ev = {}
    for p in ("passA", "passB", "passC"):
        fp = f"{RAW}/baselines/{c}_{p}.json"
        if not os.path.exists(fp):
            continue
        with open(fp) as f:
            for line in f:
                line = line.strip()
                if not line:
                    continue
                o = json.loads(line)
                if "event" in o and "counter-value" in o:
                    try:
                        ev[o["event"]] = float(o["counter-value"])
                    except ValueError:
                        pass
    wfp = f"{RAW}/baselines/{c}_wall.txt"
    wall_ms = 0.0
    if os.path.exists(wfp):
        m = re.search(r"wall median\s+([0-9.]+)\s+ms", open(wfp).read())
        if m:
            wall_ms = float(m.group(1))
    ev["wall_ms"] = wall_ms
    baselines[c] = ev

# 2. Load ELF input sections per symbol from wf_cc.o
sec_by_idx = {}
with open(f"{RAW}/wf_cc_o_sections.txt") as f:
    for line in f:
        m = re.match(r"\s*\[\s*(\d+)\]\s+(\S+)\s+", line)
        if m:
            sec_by_idx[m.group(1)] = m.group(2)

sym_sec = {}
with open(f"{RAW}/wf_cc_o_syms.txt") as f:
    for line in f:
        ps = line.split()
        if len(ps) >= 8 and ps[3] == "FUNC":
            ndx = ps[6]
            name = ps[7]
            sec = sec_by_idx.get(ndx, ".text")
            if name not in sym_sec or sec != ".text":
                sym_sec[name] = sec

# 3. Load linked symbol table (nm -nS)
syms = []
with open(f"{RAW}/nm_wf_cc_g.txt") as f:
    for line in f:
        ps = line.split()
        if len(ps) >= 4 and ps[2] in ("t", "T", "w", "W"):
            a = int(ps[0], 16)
            sz = int(ps[1], 16)
            if sz > 0:
                syms.append((a, a + sz, ps[3], sz))
syms.sort()
starts = [s[0] for s in syms]
sym_size = {s[2]: s[3] for s in syms}
sym_range = {s[2]: (s[0], s[1]) for s in syms}
TEXT_LO = syms[0][0]
TEXT_HI = syms[-1][1]

def addr_to_sym(a):
    i = bisect.bisect_right(starts, a) - 1
    if i >= 0 and syms[i][0] <= a < syms[i][1]:
        return syms[i][2], a - syms[i][0]
    return None, 0

# Section size summary
sec_sizes = Counter()
sec_counts = Counter()
for name, sz in sym_size.items():
    sec = sym_sec.get(name, ".text")
    sec_sizes[sec] += sz
    sec_counts[sec] += 1

with open(f"{OUT}/section_sizes.tsv", "w") as f:
    f.write("section\tfn_count\tbytes\n")
    for sec, sz in sec_sizes.most_common():
        f.write(f"{sec}\t{sec_counts[sec]}\t{sz}\n")

print(f"Section .text.wf_hot_be: {sec_counts['.text.wf_hot_be']} fns, {sec_sizes['.text.wf_hot_be']} B")
print(f"Section .text.wf_warm_be: {sec_counts['.text.wf_warm_be']} fns, {sec_sizes['.text.wf_warm_be']} B")

# 4. Disassemble buster-wf-cc-g once
print("Disassembling buster-wf-cc-g...")
dis_txt = subprocess.check_output(["objdump", "-d", "--no-show-raw-insn", BIN], text=True)
asm_addrs = []
asm_by_addr = {}
for line in dis_txt.splitlines():
    m = re.match(r"\s+([0-9a-f]+):\s+(.*)", line)
    if m:
        a = int(m.group(1), 16)
        asm_addrs.append(a)
        asm_by_addr[a] = m.group(2).strip()

BRANCH_RE = re.compile(r"^(j[a-z]+|call|ret|loop|bnd\s+j|notrack\s+j)")

def norm_ibs_brn_pc(a):
    ins = asm_by_addr.get(a, "")
    if BRANCH_RE.match(ins):
        return a
    i = bisect.bisect_right(asm_addrs, a)
    if i < len(asm_addrs) and asm_addrs[i] - a <= 12:
        nxt = asm_addrs[i]
        if BRANCH_RE.match(asm_by_addr.get(nxt, "")):
            return nxt
    return a

# 5. Map every symbol start to source file:line
p = subprocess.run(
    ["llvm-symbolizer", f"--obj={BIN}", "--output-style=JSON", "--no-inlines"],
    input="\n".join(hex(s[0]) for s in syms) + "\n",
    text=True, capture_output=True, check=True,
)
sym_src = {}
for s, line in zip(syms, p.stdout.splitlines()):
    obj = json.loads(line)
    if obj.get("Symbol"):
        fr = obj["Symbol"][0]
        fn = re.sub(r"^.*/src/buster/compiler/", "", fr.get("FileName", ""))
        fn = re.sub(r"^.*/tools/wavefront/", "", fn)
        sym_src[s[2]] = f"{fn}:{fr.get('Line', 0)}"

# 6. Exact Stage Classification (matching #5483 + audited against a871854)
FILE_SCOPE_EXACT = {
    "wf_lower_tile", "wf_lower_tile_slow_decl_cold", "wf_lower_file_scope_item", "wf_lower_file_scope_cold",
    "wf_lower_global_var_cold", "wf_lower_global_decl", "wf_lower_global_decl_slow",
    "wf_lower_typedef_cold", "wf_lower_enum_cold",
    "wf_lower_struct_def_cold", "wf_flush_queued_fns", "wf_emit_referenced_inlines_cold",
    "wf_parse_fn_params_cold", "wf_parse_func_header_cold", "wf_parse_struct_body_cold",
    "wf_parse_struct_fields_cold", "wf_parse_struct_spec_cold", "wf_parse_enum_body_cold",
    "wf_ensure_struct_parsed", "wf_materialize_struct_cold",
    "wf_init_global_mem_cold", "wf_init_global_step_cold", "wf_init_global_raw_bytes_cold",
    "wf_init_flat_struct_array_avx512", "wf_init_flat_2d_struct_array_cold", "wf_init_flat_int_array_avx512",
    "wf_try_parse_init_int_or_chain", "wf_eval_global_scalar_cold", "wf_eval_global_addr_cold",
    "wf_eval_global_float_cold", "wf_float_init_cast_cold", "wf_const_cast_push_cold",
    "wf_eval_const_expr_cold", "wf_skip_attr_cold", "wf_record_decl_cold",
    "wf_define_struct_cold", "wf_register_fn_proto_cold", "wf_register_fn_sig_cold",
    "wf_bind_func_sig_cold", "wf_fn_sig_set_params_cold", "wf_add_sym_id",
    "wf_add_reloc_cold", "wf_defer_static_inline_cold", "wf_try_defer_inline_lazy_cold",
    "wf_lazy_prepare_tile_slice_cold", "wf_inl_store_body", "wf_inl_store_fits",
    "wf_member_insert", "wf_member_set_create_cold", "wf_make_array_type_cold",
    "wf_unit_is_unity", "wf_unit_resolve_unity_cold", "wf_mark_fn_used_cold",
    "wf_find_tile_safe_limit_cold", "wf_try_begin_stream_init_cold",
    "wf_stream_init_continue_cold", "wf_parse_decl_specs_cold", "wf_parse_declarator_cold",
    "wf_lower_file_scope_decl_cold", "wf_parse_abstract_type_cold",
    "wf_apply_pragma_pack", "wf_emit_static_data_cold", "wf_elided_frame_ok_cold",
    "wf_init_scalar_excess_end_cold", "wf_count_brace_elems_cold", "wf_count_init_elems_cold",
    "wf_eval_str_subscript_cold",
}

STRUCT_STAGE_EXACT = {"wf_structure_tile", "wf_structure_tail_cold", "wf_structure_tile_cold"}
ENCODE_EXACT = {"wf_encode_flush", "wf_encode_flush_sib_cold", "wf_flush_and_patch_tile", "wf_flush_mops_cold", "wf_patch_branches_cold"}
ELF_OUT_EXACT = {"wf_build_elf", "wf_write_elf_file", "wf_fold_local_text_relocs", "wf_elf_map_open_cold", "wf_elf_map_finish_cold", "wf_elf_map_abort_cold"}
MEM_STRING_SYMS = {"memcpy", "memmove", "memset", "memcmp", "bcmp", "strlen", "memchr", "strchr", "strrchr", "strcmp", "strncmp", "strstr"}

def classify_stage(sym):
    if not sym:
        return "OTHER"
    if sym in ENCODE_EXACT:
        return "ENCODE"
    if sym in STRUCT_STAGE_EXACT:
        return "STRUCT"
    if sym in ELF_OUT_EXACT:
        return "ELF_OUT"
    if sym in MEM_STRING_SYMS:
        return "MEM_STR"
    if sym in FILE_SCOPE_EXACT:
        return "FILE_SCOPE"
    src = sym_src.get(sym, "")
    if "c_wavefront_lex.c" in src:
        return "LEX"
    if "c_wavefront_intern.c" in src:
        return "INTERN"
    if "c_wavefront_pp.c" in src:
        return "PP"
    if "c_wavefront_encode.c" in src:
        return "ENCODE"
    if "c_wavefront_lower.c" in src or "c_wavefront_c17_cold.c" in src:
        if any(k in sym for k in (
            "global", "file_scope", "typedef", "enum_", "struct_def", "struct_body",
            "struct_fields", "fn_params", "func_header", "queued_fn", "referenced_inline",
            "structure_t", "parse_attr", "asm_rename", "add_sym", "add_reloc",
            "defer_static", "member_insert", "member_set", "stream_init", "safe_limit",
            "inl_store", "flat_struct", "flat_int", "init_int_or_chain", "pragma_pack",
            "unity_", "lazy_proto", "lazy_struct", "decl_specs", "parse_declarator",
        )):
            return "FILE_SCOPE"
        return "FUNC_BODY"
    if "c_wavefront.c" in src:
        if "elf" in sym or "build_elf" in sym:
            return "ELF_OUT"
        return "ENGINE_INIT_OR_OTHER"
    return "DRIVER_OR_OTHER"

def sec_bucket(sym):
    sec = sym_sec.get(sym, ".text")
    if sec == ".text.wf_hot_be":
        return "hot_be"
    if sec == ".text.wf_warm_be":
        return "warm_be"
    if sec.startswith(".text.unlikely"):
        return "unlikely"
    if sec in (".text.wf_cold", ".text.wf_cold_tail"):
        return "wf_cold"
    return sec

# Parsers
def parse_cyc_u(data_path):
    sym_cnt = Counter()
    stg_cnt = Counter()
    proc = subprocess.Popen(
        ["perf", "script", "-i", data_path, "--comm", "buster-wf-cc-g", "-F", "ip"],
        stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True,
    )
    for line in proc.stdout:
        s = line.strip()
        if not s:
            continue
        try:
            a = int(s, 16)
        except ValueError:
            continue
        if TEXT_LO <= a < TEXT_HI:
            sym, _ = addr_to_sym(a)
            if sym:
                sym_cnt[sym] += 1
                stg_cnt[classify_stage(sym)] += 1
    proc.wait()
    return sym_cnt, stg_cnt

def parse_lbr(data_path):
    """Parse -j any,u -e branch-misses:u. Tracks any_M (matching #5483), slot0_M, and fallback_ip."""
    any_m = Counter()
    slot0_m = Counter()
    fb_ip = Counter()
    targets = defaultdict(Counter)
    total_samples = 0
    had_slot0_m = 0
    had_later_m = 0
    had_no_m = 0
    proc = subprocess.Popen(
        ["perf", "script", "-i", data_path, "--comm", "buster-wf-cc-g", "-F", "ip,brstack"],
        stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True,
    )
    for line in proc.stdout:
        toks = line.split()
        if not toks:
            continue
        total_samples += 1
        found = None
        found_idx = -1
        found_to = None
        for idx, tok in enumerate(toks[1:]):
            ps = tok.split("/")
            if len(ps) >= 3 and ps[0].startswith("0x") and ps[2] == "M":
                a = int(ps[0], 16)
                if TEXT_LO <= a < TEXT_HI:
                    found = a
                    found_idx = idx
                    if ps[1].startswith("0x"):
                        found_to = int(ps[1], 16)
                    break
        if found is not None:
            any_m[found] += 1
            if found_idx == 0:
                slot0_m[found] += 1
                had_slot0_m += 1
            else:
                had_later_m += 1
            if found_to is not None:
                targets[found][found_to] += 1
        else:
            had_no_m += 1
            try:
                a = int(toks[0], 16)
                if TEXT_LO <= a < TEXT_HI:
                    any_m[a] += 1
                    fb_ip[a] += 1
            except ValueError:
                pass
    proc.wait()
    meta = {
        "total_samples": total_samples,
        "slot0_m": had_slot0_m,
        "later_m": had_later_m,
        "no_m_fallback": had_no_m,
    }
    return any_m, slot0_m, fb_ip, targets, meta

def parse_ibs_op(data_path):
    """Parse zero-skid IBS Op (--raw-samples) for buster-wf-cc-g."""
    br_ret = Counter()
    br_taken = Counter()
    br_nt = Counter()
    br_misp = Counter()
    br_misp_t = Counter()
    br_misp_nt = Counter()
    br_tag = Counter()
    br_comp = Counter()
    br_misp_tag = Counter()
    br_misp_comp = Counter()
    stg_misp = Counter()
    stg_ret = Counter()
    stg_tot = Counter()
    total_uops = 0

    proc = subprocess.Popen(
        ["perf", "report", "-D", "-i", data_path],
        stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True,
    )
    cur_rip = None
    cur_brn = cur_misp = cur_taken = 0
    cur_tag = cur_comp = 0
    for line in proc.stdout:
        if line.startswith("IbsOpRip:"):
            cur_rip = int(line.split()[1], 16)
            cur_brn = cur_misp = cur_taken = cur_tag = cur_comp = 0
        elif line.startswith("ibs_op_data:") and cur_rip is not None:
            mt = re.search(r"TagToRetCtr\s+(\d+)", line)
            mc = re.search(r"CompToRetCtr\s+(\d+)", line)
            cur_tag = int(mt.group(1)) if mt else 0
            cur_comp = int(mc.group(1)) if mc else 0
            cur_brn = 1 if "BrnRet 1" in line else 0
            cur_misp = 1 if "OpBrnMisp 1" in line else 0
            cur_taken = 1 if "OpBrnTaken 1" in line else 0
        elif " ... thread: " in line:
            if "buster-wf-cc-g:" in line and cur_rip is not None and TEXT_LO <= cur_rip < TEXT_HI:
                total_uops += 1
                sym, _ = addr_to_sym(cur_rip)
                if sym:
                    stg_tot[classify_stage(sym)] += 1
                if cur_brn:
                    npc = norm_ibs_brn_pc(cur_rip)
                    bsym, _ = addr_to_sym(npc)
                    bstg = classify_stage(bsym) if bsym else "OTHER"
                    br_ret[npc] += 1
                    stg_ret[bstg] += 1
                    br_tag[npc] += cur_tag
                    br_comp[npc] += cur_comp
                    if cur_taken:
                        br_taken[npc] += 1
                    else:
                        br_nt[npc] += 1
                    if cur_misp:
                        br_misp[npc] += 1
                        stg_misp[bstg] += 1
                        br_misp_tag[npc] += cur_tag
                        br_misp_comp[npc] += cur_comp
                        if cur_taken:
                            br_misp_t[npc] += 1
                        else:
                            br_misp_nt[npc] += 1
            cur_rip = None
    proc.wait()
    return {
        "total_uops": total_uops,
        "br_ret": br_ret,
        "br_taken": br_taken,
        "br_nt": br_nt,
        "br_misp": br_misp,
        "br_misp_t": br_misp_t,
        "br_misp_nt": br_misp_nt,
        "br_tag": br_tag,
        "br_comp": br_comp,
        "br_misp_tag": br_misp_tag,
        "br_misp_comp": br_misp_comp,
        "stg_misp": stg_misp,
        "stg_ret": stg_ret,
        "stg_tot": stg_tot,
    }

def symbolize_pcs_inlines(pc_list):
    if not pc_list:
        return {}
    p = subprocess.run(
        ["llvm-symbolizer", f"--obj={BIN}", "--output-style=JSON", "--inlines"],
        input="\n".join(hex(a) for a in pc_list) + "\n",
        text=True, capture_output=True, check=True,
    )
    out = {}
    for pc, line in zip(pc_list, p.stdout.splitlines()):
        obj = json.loads(line)
        frames = []
        for fr in obj.get("Symbol", []):
            fn = fr.get("FunctionName", "?")
            fp = re.sub(r"^.*/src/buster/compiler/", "", fr.get("FileName", ""))
            fp = re.sub(r"^.*/tools/wavefront/", "", fp)
            ln = fr.get("Line", 0)
            frames.append((fn, fp, ln))
        out[pc] = frames
    return out

# Load source files for snippet extraction
src_lines_cache = {}
def get_src_line(rel_file, lineno):
    if rel_file not in src_lines_cache:
        full = os.path.join(SRC, "src/buster/compiler", rel_file)
        if not os.path.exists(full):
            full = os.path.join(SRC, "tools/wavefront", rel_file)
        if os.path.exists(full):
            src_lines_cache[rel_file] = open(full).read().splitlines()
        else:
            src_lines_cache[rel_file] = []
    lines = src_lines_cache[rel_file]
    if 1 <= lineno <= len(lines):
        return lines[lineno - 1].strip()
    return ""

# Parse all 5 corpora
results = {}
union_top_pcs = set()

for c in CORPORA:
    print(f"=== Analyzing {c} ===")
    cyc_sym, cyc_stg = parse_cyc_u(f"{DATA}/{c}/cyc_u.data")
    lbr_any, lbr_s0, lbr_fb, lbr_tgt, lbr_meta = parse_lbr(f"{DATA}/{c}/bmiss_lbr.data")
    ibs_cyc = parse_ibs_op(f"{DATA}/{c}/ibs_op_cyc.data")
    ibs_ops = parse_ibs_op(f"{DATA}/{c}/ibs_op_ops.data")

    # Stage breakdown of LBR
    lbr_stg = Counter()
    for pc, cnt in lbr_any.items():
        sym, _ = addr_to_sym(pc)
        lbr_stg[classify_stage(sym)] += cnt

    total_bmiss_u = baselines[c].get("branch-misses:u", 0.0)
    total_cyc_u = baselines[c].get("cycles:u", 0.0)
    total_lbr = sum(lbr_any.values())
    fb_lbr = lbr_stg["FUNC_BODY"]
    total_ibs_ops_misp = sum(ibs_ops["br_misp"].values())
    fb_ibs_ops_misp = ibs_ops["stg_misp"]["FUNC_BODY"]
    total_ibs_cyc_misp = sum(ibs_cyc["br_misp"].values())
    fb_ibs_cyc_misp = ibs_cyc["stg_misp"]["FUNC_BODY"]
    total_cyc_s = sum(cyc_stg.values())
    fb_cyc_s = cyc_stg["FUNC_BODY"]

    print(
        f"  {c}: total_bmiss={total_bmiss_u/1e3:.1f}K | "
        f"LBR total={total_lbr} (slot0_M={lbr_meta['slot0_m']} later_M={lbr_meta['later_m']} fb={lbr_meta['no_m_fallback']}) FB%={100*fb_lbr/max(1,total_lbr):.2f}% | "
        f"IBS_ops misp={total_ibs_ops_misp} FB%={100*fb_ibs_ops_misp/max(1,total_ibs_ops_misp):.2f}% | "
        f"IBS_cyc misp={total_ibs_cyc_misp} FB%={100*fb_ibs_cyc_misp/max(1,total_ibs_cyc_misp):.2f}% | "
        f"cyc_u FB%={100*fb_cyc_s/max(1,total_cyc_s):.2f}%"
    )

    # Filter FUNC_BODY PCs
    fb_pcs = set()
    for pc in set(lbr_any.keys()) | set(ibs_ops["br_misp"].keys()) | set(ibs_cyc["br_misp"].keys()):
        sym, _ = addr_to_sym(pc)
        if classify_stage(sym) == "FUNC_BODY":
            fb_pcs.add(pc)

    # Top-100 by LBR, Top-100 by IBS_ops, Top-100 by IBS_cyc
    fb_by_lbr = sorted(fb_pcs, key=lambda p: (-lbr_any[p], -ibs_ops["br_misp"][p], -ibs_cyc["br_misp"][p], p))
    fb_by_ibs_ops = sorted(fb_pcs, key=lambda p: (-ibs_ops["br_misp"][p], -ibs_cyc["br_misp"][p], -lbr_any[p], p))
    fb_by_ibs_cyc = sorted(fb_pcs, key=lambda p: (-ibs_cyc["br_misp"][p], -ibs_ops["br_misp"][p], -lbr_any[p], p))

    for p in fb_by_lbr[:100]:
        union_top_pcs.add(p)
    for p in fb_by_ibs_ops[:100]:
        union_top_pcs.add(p)
    for p in fb_by_ibs_cyc[:60]:
        union_top_pcs.add(p)

    results[c] = {
        "cyc_sym": cyc_sym,
        "cyc_stg": cyc_stg,
        "lbr_any": lbr_any,
        "lbr_s0": lbr_s0,
        "lbr_fb": lbr_fb,
        "lbr_tgt": lbr_tgt,
        "lbr_meta": lbr_meta,
        "lbr_stg": lbr_stg,
        "ibs_cyc": ibs_cyc,
        "ibs_ops": ibs_ops,
        "fb_pcs": fb_pcs,
        "fb_by_lbr": fb_by_lbr,
        "fb_by_ibs_ops": fb_by_ibs_ops,
        "fb_by_ibs_cyc": fb_by_ibs_cyc,
    }

print(f"Symbolizing {len(union_top_pcs)} unique Top FUNC_BODY PCs with --inlines...")
sym_map = symbolize_pcs_inlines(sorted(union_top_pcs))

# Also symbolize ALL FB PCs (no-inlines fast or inlines) — actually how many total unique FB PCs exist?
all_fb_pcs = set()
for c in CORPORA:
    all_fb_pcs |= results[c]["fb_pcs"]
print(f"Total unique FUNC_BODY branch-miss PCs across all 5 corpora: {len(all_fb_pcs)}")
full_sym_map = symbolize_pcs_inlines(sorted(all_fb_pcs))

# Write per-corpus baseline summary
with open(f"{OUT}/baselines_summary.tsv", "w") as f:
    f.write(
        "corpus\twall_ms\tcyc_u_M\tcyc_k_M\tins_u_M\tipc\tbmiss_u_K\tbranches_u_M\tcond_br_M\t"
        "l1i_ms_K\tic_l2_K\toc_miss_M\tl1d_ms_K\tfe_noop_M\tbe_stal_M\tminflt\t"
        "fb_cyc_share\tfb_lbr_share\tfb_ibs_ops_share\tfb_ibs_cyc_share\t"
        "fb_bmiss_est_ibs_ops_K\tfb_bmiss_est_lbr_K\tlbr_total_samples\tibs_ops_misp_samples\tibs_cyc_misp_samples\n"
    )
    for c in CORPORA:
        b = baselines[c]
        r = results[c]
        tot_cyc_s = max(1, sum(r["cyc_stg"].values()))
        tot_lbr = max(1, sum(r["lbr_any"].values()))
        tot_ops = max(1, sum(r["ibs_ops"]["br_misp"].values()))
        tot_ibs_c = max(1, sum(r["ibs_cyc"]["br_misp"].values()))
        fb_cyc_sh = r["cyc_stg"]["FUNC_BODY"] / tot_cyc_s
        fb_lbr_sh = r["lbr_stg"]["FUNC_BODY"] / tot_lbr
        fb_ops_sh = r["ibs_ops"]["stg_misp"]["FUNC_BODY"] / tot_ops
        fb_ic_sh = r["ibs_cyc"]["stg_misp"]["FUNC_BODY"] / tot_ibs_c
        bmiss_k = b.get("branch-misses:u", 0.0) / 1e3
        cyc_u_m = b.get("cycles:u", 0.0) / 1e6
        ins_u_m = b.get("instructions:u", 0.0) / 1e6
        ipc = ins_u_m / cyc_u_m if cyc_u_m > 0 else 0.0
        f.write(
            f"{c}\t{b['wall_ms']:.3f}\t{cyc_u_m:.3f}\t{b.get('cycles:k',0)/1e6:.3f}\t{ins_u_m:.3f}\t{ipc:.3f}\t"
            f"{bmiss_k:.2f}\t{b.get('branches:u',0)/1e6:.3f}\t{b.get('ex_ret_cond:u',0)/1e6:.3f}\t"
            f"{b.get('L1-icache-load-misses:u',0)/1e3:.2f}\t{b.get('ic_cache_fill_l2:u',0)/1e3:.2f}\t"
            f"{b.get('op_cache_hit_miss.op_cache_miss:u',0)/1e6:.3f}\t{b.get('L1-dcache-load-misses:u',0)/1e3:.2f}\t"
            f"{b.get('r1000001a0:u',0)/1e6:.3f}\t{b.get('r100001ea0:u',0)/1e6:.3f}\t{b.get('minor-faults',0):.0f}\t"
            f"{100*fb_cyc_sh:.2f}\t{100*fb_lbr_sh:.2f}\t{100*fb_ops_sh:.2f}\t{100*fb_ic_sh:.2f}\t"
            f"{bmiss_k*fb_ops_sh:.2f}\t{bmiss_k*fb_lbr_sh:.2f}\t{sum(r['lbr_any'].values())}\t"
            f"{sum(r['ibs_ops']['br_misp'].values())}\t{sum(r['ibs_cyc']['br_misp'].values())}\n"
        )

# Write per-corpus ALL FB PCs and Top-100 LBR + Top-100 IBS_ops TSVs
for c in CORPORA:
    r = results[c]
    b = baselines[c]
    bmiss_k = b.get("branch-misses:u", 0.0) / 1e3
    tot_lbr = max(1, sum(r["lbr_any"].values()))
    tot_ops = max(1, sum(r["ibs_ops"]["br_misp"].values()))
    tot_ic = max(1, sum(r["ibs_cyc"]["br_misp"].values()))
    fb_lbr = max(1, r["lbr_stg"]["FUNC_BODY"])
    fb_ops = max(1, r["ibs_ops"]["stg_misp"]["FUNC_BODY"])
    fb_ic = max(1, r["ibs_cyc"]["stg_misp"]["FUNC_BODY"])

    def write_pc_table(path, pc_list):
        with open(path, "w") as f:
            f.write(
                "rank\tpc\tsym\tsec\tinlines\tinner_src\tasm\t"
                "lbr_M\tlbr_s0_M\tlbr_fb_ip\tlbr_bmiss_K\tlbr_fb_pct\t"
                "ibs_ops_ret\tibs_ops_taken\tibs_ops_nt\tibs_ops_taken_pct\t"
                "ibs_ops_misp\tibs_ops_misp_t\tibs_ops_misp_nt\tibs_ops_bmiss_K\tibs_ops_fb_pct\t"
                "ibs_cyc_misp\tibs_cyc_misp_t\tibs_cyc_misp_nt\tibs_cyc_bmiss_K\tibs_cyc_avg_tag\t"
                "src_code\n"
            )
            for idx, pc in enumerate(pc_list, 1):
                sym, off = addr_to_sym(pc)
                sec = sec_bucket(sym)
                frames = full_sym_map.get(pc, [])
                inl_str = " <- ".join(f"{fn}@{fp}:{ln}" for fn, fp, ln in frames)
                if frames:
                    inner_fn, inner_fp, inner_ln = frames[0]
                    inner_src = f"{inner_fp}:{inner_ln}"
                    src_code = get_src_line(inner_fp, inner_ln).replace("\t", " ")
                else:
                    inner_src = "?"
                    src_code = ""
                asm = asm_by_addr.get(pc, "?").replace("\t", " ")
                lm = r["lbr_any"][pc]
                ls0 = r["lbr_s0"][pc]
                lfb = r["lbr_fb"][pc]
                lbr_bk = bmiss_k * (lm / tot_lbr)
                lbr_fpct = 100.0 * lm / fb_lbr

                oret = r["ibs_ops"]["br_ret"][pc]
                otak = r["ibs_ops"]["br_taken"][pc]
                ont = r["ibs_ops"]["br_nt"][pc]
                otak_pct = 100.0 * otak / oret if oret > 0 else -1.0
                omisp = r["ibs_ops"]["br_misp"][pc]
                omisp_t = r["ibs_ops"]["br_misp_t"][pc]
                omisp_nt = r["ibs_ops"]["br_misp_nt"][pc]
                ops_bk = bmiss_k * (omisp / tot_ops)
                ops_fpct = 100.0 * omisp / fb_ops

                cmisp = r["ibs_cyc"]["br_misp"][pc]
                cmisp_t = r["ibs_cyc"]["br_misp_t"][pc]
                cmisp_nt = r["ibs_cyc"]["br_misp_nt"][pc]
                cyc_bk = bmiss_k * (cmisp / tot_ic)
                avg_tag = r["ibs_cyc"]["br_misp_tag"][pc] / cmisp if cmisp > 0 else 0.0

                f.write(
                    f"{idx}\t0x{pc:x}\t{sym}\t{sec}\t{inl_str}\t{inner_src}\t{asm}\t"
                    f"{lm}\t{ls0}\t{lfb}\t{lbr_bk:.3f}\t{lbr_fpct:.3f}\t"
                    f"{oret}\t{otak}\t{ont}\t{otak_pct:.1f}\t"
                    f"{omisp}\t{omisp_t}\t{omisp_nt}\t{ops_bk:.3f}\t{ops_fpct:.3f}\t"
                    f"{cmisp}\t{cmisp_t}\t{cmisp_nt}\t{cyc_bk:.3f}\t{avg_tag:.1f}\t"
                    f"{src_code}\n"
                )

    write_pc_table(f"{OUT}/all_fb_pcs_{c}.tsv", r["fb_by_lbr"])
    write_pc_table(f"{OUT}/top100_lbr_{c}.tsv", r["fb_by_lbr"][:100])
    write_pc_table(f"{OUT}/top100_ibs_ops_{c}.tsv", r["fb_by_ibs_ops"][:100])

    # Long-tail summary
    top100_lbr_set = set(r["fb_by_lbr"][:100])
    top100_ops_set = set(r["fb_by_ibs_ops"][:100])
    top100_lbr_sum = sum(r["lbr_any"][p] for p in top100_lbr_set)
    top100_ops_sum = sum(r["ibs_ops"]["br_misp"][p] for p in top100_ops_set)
    print(
        f"  {c} FB concentration: unique_FB_PCs={len(r['fb_pcs'])} | "
        f"Top-100 LBR={100*top100_lbr_sum/fb_lbr:.2f}% (tail={100*(fb_lbr-top100_lbr_sum)/fb_lbr:.2f}%) | "
        f"Top-100 IBS_ops={100*top100_ops_sum/fb_ops:.2f}% (tail={100*(fb_ops-top100_ops_sum)/fb_ops:.2f}%)"
    )

# Dump disassembly windows (-10..+4 insns) for every PC in union_top_pcs
with open(f"{OUT}/union_top_pcs_context.json", "w") as f:
    ctx = {}
    for pc in sorted(union_top_pcs):
        sym, off = addr_to_sym(pc)
        sec = sec_bucket(sym)
        frames = full_sym_map.get(pc, [])
        idx = bisect.bisect_left(asm_addrs, pc)
        lo = max(0, idx - 10)
        hi = min(len(asm_addrs), idx + 5)
        dis_win = []
        for k in range(lo, hi):
            a = asm_addrs[k]
            mark = ">>>" if a == pc else "   "
            dis_win.append(f"{mark} 0x{a:x}: {asm_by_addr[a]}")
        src_win = []
        if frames:
            _, fp, ln = frames[0]
            for d in range(-3, 4):
                s = get_src_line(fp, ln + d)
                if s:
                    m = ">>>" if d == 0 else "   "
                    src_win.append(f"{m} {fp}:{ln+d}: {s}")
        per_c = {}
        for c in CORPORA:
            r = results[c]
            b = baselines[c]
            bmiss_k = b.get("branch-misses:u", 0.0) / 1e3
            tot_lbr = max(1, sum(r["lbr_any"].values()))
            tot_ops = max(1, sum(r["ibs_ops"]["br_misp"].values()))
            tot_ic = max(1, sum(r["ibs_cyc"]["br_misp"].values()))
            oret = r["ibs_ops"]["br_ret"][pc]
            otak = r["ibs_ops"]["br_taken"][pc]
            omisp = r["ibs_ops"]["br_misp"][pc]
            cmisp = r["ibs_cyc"]["br_misp"][pc]
            per_c[c] = {
                "lbr_M": r["lbr_any"][pc],
                "lbr_bmiss_K": round(bmiss_k * r["lbr_any"][pc] / tot_lbr, 3),
                "ibs_ops_ret": oret,
                "ibs_ops_taken": otak,
                "ibs_ops_misp": omisp,
                "ibs_ops_misp_t": r["ibs_ops"]["br_misp_t"][pc],
                "ibs_ops_misp_nt": r["ibs_ops"]["br_misp_nt"][pc],
                "ibs_ops_bmiss_K": round(bmiss_k * omisp / tot_ops, 3),
                "ibs_cyc_misp": cmisp,
                "ibs_cyc_bmiss_K": round(bmiss_k * cmisp / tot_ic, 3),
                "ibs_cyc_avg_tag": round(r["ibs_cyc"]["br_misp_tag"][pc] / cmisp, 1) if cmisp > 0 else 0.0,
            }
        ctx[f"0x{pc:x}"] = {
            "pc": f"0x{pc:x}",
            "sym": sym,
            "off": off,
            "sec": sec,
            "inlines": [{"fn": fn, "file": fp, "line": ln} for fn, fp, ln in frames],
            "asm": asm_by_addr.get(pc, "?"),
            "dis_win": dis_win,
            "src_win": src_win,
            "corpora": per_c,
        }
    json.dump(ctx, f, indent=2)

print("EXTRACT_PART1_DONE")
