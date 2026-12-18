#!/usr/bin/env python3
"""
Census V3.5-C Analyzer (Part 1 FUNC_BODY + Part 2 FILE_SCOPE) on buster@7f176179.
Processes uninstrumented buster-wf-cc-g perf/LBR/IBS/DWARF captures from raw_data/<corpus>/.
"""
import bisect, json, os, re, subprocess, sys
from collections import Counter, defaultdict

WORK = os.path.expanduser("~/buster-fast-bench/census-5483-v35c-post7f17-map")
BIN = f"{WORK}/bin/buster-wf-cc-g"
RAW = f"{WORK}/raw"
DATA_ROOT = f"{WORK}/raw_data"
OUT = f"{WORK}/out"
os.makedirs(OUT, exist_ok=True)

CORPORA_P1 = ["sqlite3", "raddbg", "lnk", "radbin", "lua33", "musl1336"]
CORPORA_P2 = ["raddbg", "lnk", "radbin", "sqlite3"]

# ---------------------------------------------------------------------------
# 1. Load exact cold perf stat totals from w1_stat JSONs (100.00% running share)
# ---------------------------------------------------------------------------
w1_stat = {}
for c in CORPORA_P1:
    ev = {}
    for p in ("passA", "passB", "passC"):
        fp = f"{RAW}/w1_stat/{c}_{p}.json"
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
    w1_stat[c] = ev

# ---------------------------------------------------------------------------
# 2. Load exact ELF input section map per symbol from wf_cc.o
# ---------------------------------------------------------------------------
sec_by_idx = {}
with open(f"{RAW}/wf_cc_o_sections.txt") as f:
    for line in f:
        m = re.match(r'\s*\[\s*(\d+)\]\s+(\S+)\s+', line)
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

# ---------------------------------------------------------------------------
# 3. Load linked symbol table (nm -nS) of buster-wf-cc-g
# ---------------------------------------------------------------------------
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
sym_size = {}
sym_range = {}
for a, e, name, sz in syms:
    sym_size[name] = sz
    sym_range[name] = (a, e)

TEXT_LO = syms[0][0]
TEXT_HI = syms[-1][1]

def addr_to_sym(a):
    i = bisect.bisect_right(starts, a) - 1
    if i >= 0 and syms[i][0] <= a < syms[i][1]:
        return syms[i][2], a - syms[i][0]
    return None, 0

# ---------------------------------------------------------------------------
# 4. Disassemble buster-wf-cc-g once (for fused-branch alignment + expr_io detection)
# ---------------------------------------------------------------------------
print("Disassembling buster-wf-cc-g...")
dis_txt = subprocess.check_output(["objdump", "-d", "--no-show-raw-insn", BIN], text=True)
asm_addrs = []
asm_by_addr = {}
for line in dis_txt.splitlines():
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
    i = bisect.bisect_right(asm_addrs, a)
    if i < len(asm_addrs) and asm_addrs[i] - a <= 12:
        nxt = asm_addrs[i]
        if BRANCH_RE.match(asm_by_addr.get(nxt, "")):
            return nxt
    return a

# Find exact virtual address range of global eng.expr_io[0..5] from wf_expr_spill_vtop_io_cold disassembly!
expr_io_va_base = None
if "wf_expr_spill_vtop_io_cold" in sym_range:
    lo, hi = sym_range["wf_expr_spill_vtop_io_cold"]
    i0 = bisect.bisect_left(asm_addrs, lo)
    vas = []
    for k in range(i0, len(asm_addrs)):
        a = asm_addrs[k]
        if a >= hi:
            break
        ins = asm_by_addr[a]
        m = re.search(r'#\s*([0-9a-f]+)\s+<eng\+', ins)
        if m:
            vas.append(int(m.group(1), 16))
    if vas:
        expr_io_va_base = min(vas)
print(f"Detected VA of eng.expr_io[0] = {hex(expr_io_va_base) if expr_io_va_base is not None else None}")

def insn_touches_expr_io(ins):
    if expr_io_va_base is None:
        return False
    m = re.search(r'#\s*([0-9a-f]+)\s+<eng\+', ins)
    if m:
        va = int(m.group(1), 16)
        if expr_io_va_base <= va < expr_io_va_base + 48:
            return True
    return False

def insn_touches_rsp(ins):
    return "(%rsp)" in ins

# ---------------------------------------------------------------------------
# 5. Map every symbol start to source file:line via llvm-symbolizer
# ---------------------------------------------------------------------------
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
        fn = re.sub(r'^.*/src/buster/compiler/', '', fr.get("FileName", ""))
        fn = re.sub(r'^.*/tools/wavefront/', '', fn)
        sym_src[s[2]] = f"{fn}:{fr.get('Line', 0)}"

# ---------------------------------------------------------------------------
# 6. Exact Stage Classification (audited against source files + function semantics)
# ---------------------------------------------------------------------------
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
}

STRUCT_STAGE_EXACT = {
    "wf_structure_tile", "wf_structure_tail_cold", "wf_structure_tile_cold",
}

ENCODE_EXACT = {
    "wf_encode_flush", "wf_encode_flush_sib_cold", "wf_flush_and_patch_tile",
    "wf_flush_mops_cold", "wf_patch_branches_cold",
}

ELF_OUT_EXACT = {
    "wf_build_elf", "wf_write_elf_file", "wf_fold_local_text_relocs",
    "wf_elf_map_open_cold", "wf_elf_map_finish_cold", "wf_elf_map_abort_cold",
}

MEM_STRING_SYMS = {
    "memcpy", "memmove", "memset", "memcmp", "bcmp", "strlen", "memchr",
    "strchr", "strrchr", "strcmp", "strncmp", "strstr",
}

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
        # Check residual file-scope naming patterns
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
        if "grow_" in sym or "slab" in sym or "init" in sym or "pre_pool" in sym or "reset" in sym:
            return "ENGINE_INIT_OR_POOL"
        return "DRIVER_OR_OTHER"
    return "DRIVER_OR_OTHER"

def classify_fs_bucket(sym):
    if any(k in sym for k in (
        "flat_struct", "init_int_or_chain", "init_global", "eval_global",
        "stream_init", "flat_int", "static_data", "count_init_elems", "count_brace_elems",
        "elided_frame", "scalar_excess",
    )):
        return "1_static_init_5234"
    if sym in ("memcpy", "memmove", "memset"):
        return "2_flat_struct_memcpy_5371"
    if any(k in sym for k in (
        "struct", "enum", "typedef", "member", "array_type", "parse_type",
        "eval_const", "decl_specs", "declarator", "abstract_type", "attr", "sizeof",
    )):
        return "3_struct_enum_typedef"
    if any(k in sym for k in (
        "fn_params", "func_header", "fn_proto", "lazy_proto", "defer_static",
        "inl_store", "queued_fn", "referenced_inline", "lower_tile", "file_scope",
        "add_sym", "safe_limit", "mark_fn", "pragma_pack", "unity",
    )):
        return "4_proto_defer_scan"
    return "5_other_fs"

def section_bucket(sym):
    sec = sym_sec.get(sym, ".text")
    if sec == ".text.wf_hot_be":
        return "1_wf_hot_be"
    if sec == ".text.wf_warm_be":
        return "2_wf_warm_be"
    if sec.startswith(".text.unlikely"):
        return "3_unlikely_cold"
    if sec in (".text.wf_cold", ".text.wf_cold_tail"):
        return "4_wf_cold"
    return f"5_other({sec})"

def symbolize_pcs(pc_list):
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
            fp = re.sub(r'^.*/src/buster/compiler/', '', fr.get("FileName", ""))
            fp = re.sub(r'^.*/tools/wavefront/', '', fp)
            ln = fr.get("Line", 0)
            frames.append((fn, fp, ln))
        out[pc] = frames
    return out

def count_ip_samples(data_path):
    """Parse perf script -F ip for --comm buster-wf-cc-g."""
    pc_cnt = Counter()
    sym_cnt = Counter()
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
            pc_cnt[a] += 1
            sym, _ = addr_to_sym(a)
            if sym:
                sym_cnt[sym] += 1
    proc.wait()
    return pc_cnt, sym_cnt

def parse_lbr_bmiss(data_path):
    """Parse branch-misses:u with -j any,u LBR: attribute to top M branch in brstack (fallback to IP)."""
    pc_cnt = Counter()
    sym_cnt = Counter()
    proc = subprocess.Popen(
        ["perf", "script", "-i", data_path, "--comm", "buster-wf-cc-g", "-F", "ip,brstack"],
        stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True,
    )
    for line in proc.stdout:
        toks = line.split()
        if not toks:
            continue
        found = None
        for tok in toks[1:]:
            ps = tok.split("/")
            if len(ps) >= 3 and ps[0].startswith("0x") and ps[2] == "M":
                a = int(ps[0], 16)
                if TEXT_LO <= a < TEXT_HI:
                    found = a
                    break
        if found is None:
            try:
                a = int(toks[0], 16)
                if TEXT_LO <= a < TEXT_HI:
                    found = a
            except ValueError:
                pass
        if found is not None:
            pc_cnt[found] += 1
            sym, _ = addr_to_sym(found)
            if sym:
                sym_cnt[sym] += 1
    proc.wait()
    return pc_cnt, sym_cnt

def parse_ibs_fetch(data_path):
    """Parse zero-skid IBS Fetch (--raw-samples) strictly for buster-wf-cc-g."""
    tot = Counter()
    ic = Counter()
    oc = Counter()
    l2 = Counter()
    lat = Counter()
    pc_ic = Counter()
    pc_lat = Counter()
    proc = subprocess.Popen(
        ["perf", "report", "-D", "-i", data_path],
        stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True,
    )
    cur_ic = cur_oc = cur_l2 = cur_lat = 0
    cur_addr = None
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
            cur_addr = int(line.split()[1], 16)
        elif " ... thread: " in line:
            if "buster-wf-cc-g:" in line and cur_addr is not None and TEXT_LO <= cur_addr < TEXT_HI:
                sym, _ = addr_to_sym(cur_addr)
                if sym:
                    tot[sym] += 1
                    if cur_ic:
                        ic[sym] += 1
                        pc_ic[cur_addr] += 1
                    if cur_oc:
                        oc[sym] += 1
                    if cur_l2:
                        l2[sym] += 1
                    lat[sym] += cur_lat
                    pc_lat[cur_addr] += cur_lat
            cur_addr = None
    proc.wait()
    return tot, ic, oc, l2, lat, pc_ic, pc_lat

def parse_ibs_op(data_path):
    """Parse zero-skid IBS Op (--raw-samples) strictly for buster-wf-cc-g."""
    tot = Counter()
    brn = Counter()
    misp = Counter()
    misp_t = Counter()
    misp_nt = Counter()
    ld_cnt = Counter()
    st_cnt = Counter()
    dc_miss = Counter()
    dc_lat = Counter()
    tag_ret = Counter()
    pc_tot = Counter()
    pc_misp = Counter()
    pc_dc_miss = Counter()
    pc_dc_lat = Counter()
    pc_ldst = Counter()
    pc_tag = Counter()

    proc = subprocess.Popen(
        ["perf", "report", "-D", "-i", data_path],
        stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True,
    )
    cur_rip = None
    cur_brn = cur_misp = cur_taken = 0
    cur_tag = 0
    cur_ld = cur_st = cur_dcm = cur_dclat = 0
    for line in proc.stdout:
        if line.startswith("IbsOpRip:"):
            cur_rip = int(line.split()[1], 16)
            cur_brn = cur_misp = cur_taken = cur_tag = 0
            cur_ld = cur_st = cur_dcm = cur_dclat = 0
        elif line.startswith("ibs_op_data:") and cur_rip is not None:
            m_t = re.search(r'TagToRetCtr\s+(\d+)', line)
            cur_tag = int(m_t.group(1)) if m_t else 0
            cur_brn = 1 if "BrnRet 1" in line else 0
            cur_misp = 1 if "OpBrnMisp 1" in line else 0
            cur_taken = 1 if "OpBrnTaken 1" in line else 0
        elif line.startswith("ibs_op_data3:") and cur_rip is not None:
            cur_ld = 1 if "LdOp 1" in line else 0
            cur_st = 1 if "StOp 1" in line else 0
            cur_dcm = 1 if "DcMiss 1" in line else 0
            m_dl = re.search(r'DcMissLat\s+(\d+)', line)
            cur_dclat = int(m_dl.group(1)) if m_dl else 0
        elif " ... thread: " in line:
            if "buster-wf-cc-g:" in line and cur_rip is not None and TEXT_LO <= cur_rip < TEXT_HI:
                sym, _ = addr_to_sym(cur_rip)
                if sym:
                    tot[sym] += 1
                    tag_ret[sym] += cur_tag
                    pc_tot[cur_rip] += 1
                    pc_tag[cur_rip] += cur_tag
                    if cur_ld:
                        ld_cnt[sym] += 1
                        pc_ldst[cur_rip] += 1
                    if cur_st:
                        st_cnt[sym] += 1
                        pc_ldst[cur_rip] += 1
                    if cur_dcm:
                        dc_miss[sym] += 1
                        dc_lat[sym] += cur_dclat
                        pc_dc_miss[cur_rip] += 1
                        pc_dc_lat[cur_rip] += cur_dclat
                    if cur_brn:
                        npc = norm_ibs_brn_pc(cur_rip)
                        bsym, _ = addr_to_sym(npc)
                        bsym = bsym or sym
                        brn[bsym] += 1
                        if cur_misp:
                            misp[bsym] += 1
                            pc_misp[npc] += 1
                            if cur_taken:
                                misp_t[bsym] += 1
                            else:
                                misp_nt[bsym] += 1
            cur_rip = None
    proc.wait()
    return {
        "tot": tot, "brn": brn, "misp": misp, "misp_t": misp_t, "misp_nt": misp_nt,
        "ld": ld_cnt, "st": st_cnt, "dc_miss": dc_miss, "dc_lat": dc_lat, "tag_ret": tag_ret,
        "pc_tot": pc_tot, "pc_misp": pc_misp, "pc_dc_miss": pc_dc_miss, "pc_dc_lat": pc_dc_lat,
        "pc_ldst": pc_ldst, "pc_tag": pc_tag,
    }

def parse_dwarf_cg(data_path):
    """Parse DWARF call-graph samples for buster-wf-cc-g -> inclusive, self, and caller->callee attribution."""
    proc = subprocess.Popen(
        ["perf", "script", "-i", data_path, "--comm", "buster-wf-cc-g"],
        stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True,
    )
    total_samples = 0
    self_cnt = Counter()
    incl_cnt = Counter()
    caller_callee = Counter()  # (caller, leaf)
    fs_attr = Counter()        # attributed to FILE_SCOPE subcategories (incl shared helpers like memcpy!)
    fb_expr_io_incl = Counter()
    cur_stack = []

    def finish_stack(stk):
        nonlocal total_samples
        if not stk:
            return
        total_samples += 1
        leaf = stk[0]
        self_cnt[leaf] += 1
        seen = set()
        for fn in stk:
            if fn not in seen:
                incl_cnt[fn] += 1
                seen.add(fn)
        # Immediate caller
        if len(stk) >= 2:
            caller_callee[(stk[1], leaf)] += 1
        # Track expr_io inclusive
        for fn in seen:
            if "_io_cold" in fn:
                fb_expr_io_incl[fn] += 1
        # FILE_SCOPE attribution: a sample is in FILE_SCOPE if wf_lower_tile or wf_stream_init_continue_cold
        # is in the stack AND neither wf_lower_function_body_impl nor wf_encode_flush nor wf_structure_tile is below it!
        in_fb = any(x in seen for x in ("wf_lower_function_body_impl", "wf_lower_function", "wf_lower_function_body_fast", "wf_eval_expr", "wf_lower_expr_complex"))
        in_enc = any(x in seen for x in ("wf_encode_flush", "wf_encode_flush_sib_cold", "wf_flush_and_patch_tile"))
        in_str = any(x in seen for x in ("wf_structure_tile", "wf_structure_tail_cold"))
        in_fs = (not in_fb) and (not in_enc) and (not in_str) and any(
            x in seen for x in ("wf_lower_tile", "wf_stream_init_continue_cold", "wf_try_begin_stream_init_cold", "wf_emit_referenced_inlines_cold")
        )
        if in_fs:
            if leaf in ("memcpy", "memmove", "memset"):
                if "wf_init_flat_struct_array_avx512" in seen:
                    fs_attr["2a_flat_1d_memcpy_5371"] += 1
                elif "wf_init_flat_2d_struct_array_cold" in seen:
                    fs_attr["2b_flat_2d_memcpy_5371"] += 1
                elif any("init_global" in x or "stream_init" in x or "flat_int" in x or "lower_global_decl" in x for x in seen):
                    fs_attr["1c_other_global_init_mem"] += 1
                elif any("inl_store" in x or "defer" in x or "referenced_inlines" in x for x in seen):
                    fs_attr["4b_proto_defer_mem"] += 1
                else:
                    fs_attr[f"5_other_fs_mem({stk[1] if len(stk)>1 else '?'})"] += 1
            elif "wf_init_flat_struct_array_avx512" in seen:
                fs_attr["1a_flat_1d_struct_init_5234"] += 1
            elif "wf_init_flat_2d_struct_array_cold" in seen:
                fs_attr["1b_flat_2d_struct_init_5234"] += 1
            elif any(x in seen for x in ("wf_init_global_mem_cold", "wf_init_global_step_cold", "wf_init_global_raw_bytes_cold", "wf_stream_init_continue_cold", "wf_try_begin_stream_init_cold", "wf_eval_global_scalar_cold", "wf_init_flat_int_array_avx512")):
                fs_attr["1c_other_global_init"] += 1
            elif any(k in leaf for k in ("struct", "enum", "typedef", "member", "array_type", "vector_type", "parse_type", "decl_specs", "declarator", "eval_const", "skip_attr", "type_byte_size", "type_align")):
                fs_attr["3_struct_enum_typedef"] += 1
            elif any(k in leaf for k in ("fn_params", "func_header", "fn_proto", "fn_sig", "func_sig", "lazy_proto", "defer_", "inl_store", "queued_fn", "referenced_inline", "lower_tile", "file_scope", "add_sym", "safe_limit", "lazy_prepare", "lower_global_decl")):
                fs_attr["4a_proto_defer_scan"] += 1
            else:
                fs_attr[f"5_other_fs({leaf})"] += 1

    for line in proc.stdout:
        if not line.strip():
            finish_stack(cur_stack)
            cur_stack = []
            continue
        if line[0] != "\t" and not line.startswith(" "):
            finish_stack(cur_stack)
            cur_stack = []
            continue
        # Stack frame line: "\t  456789 sym+0x12 (/path)"
        m = re.match(r'\s+([0-9a-f]+)\s+(\S+)', line)
        if m:
            a = int(m.group(1), 16)
            if TEXT_LO <= a < TEXT_HI:
                sym, _ = addr_to_sym(a)
                if sym:
                    cur_stack.append(sym)
    finish_stack(cur_stack)
    proc.wait()
    return {
        "total": total_samples,
        "self": self_cnt,
        "incl": incl_cnt,
        "caller_callee": caller_callee,
        "fs_attr": fs_attr,
        "fb_expr_io_incl": fb_expr_io_incl,
    }

# ---------------------------------------------------------------------------
# 7. Run extraction (supports CLI args: corpus names and/or --merge)
# ---------------------------------------------------------------------------
req = sys.argv[1:] if len(sys.argv) > 1 else CORPORA_P1 + ["--merge"]
do_merge = "--merge" in req
run_corpora = [x for x in req if x != "--merge"]

for c in run_corpora:
    print(f"=== Analyzing {c} ===")
    d = f"{DATA_ROOT}/{c}"
    cyc_u_total_M = w1_stat[c].get("cycles:u", 0.0) / 1e6
    sec_rows = []
    expr_io_rows = []
    p2_summary_rows = []

    cyc_pc, cyc_sym = count_ip_samples(f"{d}/cyc_u.data")
    l1i_pc, l1i_sym = count_ip_samples(f"{d}/l1i_gen.data")
    icl2_pc, icl2_sym = count_ip_samples(f"{d}/ic_l2.data")
    oc_pc, oc_sym = count_ip_samples(f"{d}/oc_miss.data")
    bm_pc, bm_sym = parse_lbr_bmiss(f"{d}/bmiss_lbr.data")
    ibsf_tot, ibsf_ic, ibsf_oc, ibsf_l2, ibsf_lat, ibsf_pc_ic, ibsf_pc_lat = parse_ibs_fetch(f"{d}/ibs_fetch.data")
    ibso_c = parse_ibs_op(f"{d}/ibs_op_cyc.data")
    ibso_o = parse_ibs_op(f"{d}/ibs_op_ops.data") if os.path.exists(f"{d}/ibs_op_ops.data") else None
    dwarf = parse_dwarf_cg(f"{d}/dwarf_cyc.data") if os.path.exists(f"{d}/dwarf_cyc.data") else None

    tot_cyc_s = sum(cyc_sym.values()) or 1
    tot_l1i_s = sum(l1i_sym.values()) or 1
    tot_icl2_s = sum(icl2_sym.values()) or 1
    tot_oc_s = sum(oc_sym.values()) or 1
    tot_bm_s = sum(bm_sym.values()) or 1

    # Stage breakdown from cyc_u samples
    stg_cyc = Counter()
    for sym, cnt in cyc_sym.items():
        stg_cyc[classify_stage(sym)] += cnt
    print("  Stage cyc_u share (M cyc):", ", ".join(f"{k}={v/tot_cyc_s*cyc_u_total_M:.2f}M" for k, v in stg_cyc.most_common()))

    # Save all symbols table
    all_syms = sorted(
        set(cyc_sym) | set(l1i_sym) | set(icl2_sym) | set(oc_sym) | set(bm_sym) | set(ibsf_tot) | set(ibso_c["tot"]),
        key=lambda s: (cyc_sym[s], ibsf_lat[s], bm_sym[s]),
        reverse=True,
    )
    with open(f"{OUT}/part1_{c}_all_syms.tsv", "w") as f:
        f.write("sym\tstage\tsection\tsec_bucket\tsize_B\tcyc_s\tcyc_M\tcyc_pct\tl1i_s\tic_l2_s\toc_s\tbmiss_lbr\tibsf_tot\tibsf_ic\tibsf_oc\tibsf_l2\tibsf_lat\tibso_c_tot\tibso_c_brn\tibso_c_misp\tibso_c_misp_t\tibso_c_misp_nt\tibso_c_dcmiss\tibso_c_dclat\tibso_o_tot\tibso_o_misp\tsrc\n")
        for s in all_syms:
            cm = cyc_sym[s] / tot_cyc_s * cyc_u_total_M
            cp = 100.0 * cyc_sym[s] / tot_cyc_s
            oot = ibso_o["tot"][s] if ibso_o else 0
            oom = ibso_o["misp"][s] if ibso_o else 0
            f.write(
                f"{s}\t{classify_stage(s)}\t{sym_sec.get(s,'.text')}\t{section_bucket(s)}\t{sym_size.get(s,0)}\t"
                f"{cyc_sym[s]}\t{cm:.4f}\t{cp:.3f}\t{l1i_sym[s]}\t{icl2_sym[s]}\t{oc_sym[s]}\t{bm_sym[s]}\t"
                f"{ibsf_tot[s]}\t{ibsf_ic[s]}\t{ibsf_oc[s]}\t{ibsf_l2[s]}\t{ibsf_lat[s]}\t"
                f"{ibso_c['tot'][s]}\t{ibso_c['brn'][s]}\t{ibso_c['misp'][s]}\t{ibso_c['misp_t'][s]}\t{ibso_c['misp_nt'][s]}\t"
                f"{ibso_c['dc_miss'][s]}\t{ibso_c['dc_lat'][s]}\t{oot}\t{oom}\t{sym_src.get(s,'')}\n"
            )

    # Part 1.1: FUNC_BODY Top-25 by self cycles, IcMiss/fetch latency, and branch misses
    fb_syms = [s for s in all_syms if classify_stage(s) == "FUNC_BODY"]
    fb_tot_cyc = sum(cyc_sym[s] for s in fb_syms) or 1
    fb_tot_cyc_M = fb_tot_cyc / tot_cyc_s * cyc_u_total_M
    fb_tot_ibsf_ic = sum(ibsf_ic[s] for s in fb_syms) or 1
    fb_tot_ibsf_lat = sum(ibsf_lat[s] for s in fb_syms) or 1
    fb_tot_ibsf_oc = sum(ibsf_oc[s] for s in fb_syms) or 1
    fb_tot_l1i = sum(l1i_sym[s] for s in fb_syms) or 1
    fb_tot_icl2 = sum(icl2_sym[s] for s in fb_syms) or 1
    fb_tot_oc = sum(oc_sym[s] for s in fb_syms) or 1
    fb_tot_bm = sum(bm_sym[s] for s in fb_syms) or 1
    fb_tot_ibso_m = sum(ibso_c["misp"][s] for s in fb_syms) or 1

    with open(f"{OUT}/part1_{c}_fb_top25_by_cyc.tsv", "w") as f:
        f.write("rank\tsym\tsection\tsize_B\tcyc_M\tcyc_pct_fb\tibsf_ic\tibsf_ic_pct_fb\tibsf_lat\tibsf_lat_pct_fb\tic_l2_pct_fb\tbmiss_lbr\tbmiss_pct_fb\tibso_misp\tibso_misp_pct_fb\tsrc\n")
        for r, s in enumerate(sorted(fb_syms, key=lambda x: cyc_sym[x], reverse=True)[:25], 1):
            cm = cyc_sym[s] / tot_cyc_s * cyc_u_total_M
            f.write(
                f"{r}\t{s}\t{sym_sec.get(s,'.text')}\t{sym_size.get(s,0)}\t{cm:.4f}\t{100*cyc_sym[s]/fb_tot_cyc:.2f}\t"
                f"{ibsf_ic[s]}\t{100*ibsf_ic[s]/fb_tot_ibsf_ic:.2f}\t{ibsf_lat[s]}\t{100*ibsf_lat[s]/fb_tot_ibsf_lat:.2f}\t"
                f"{100*icl2_sym[s]/fb_tot_icl2:.2f}\t{bm_sym[s]}\t{100*bm_sym[s]/fb_tot_bm:.2f}\t"
                f"{ibso_c['misp'][s]}\t{100*ibso_c['misp'][s]/fb_tot_ibso_m:.2f}\t{sym_src.get(s,'')}\n"
            )

    with open(f"{OUT}/part1_{c}_fb_top25_by_fetchlat.tsv", "w") as f:
        f.write("rank\tsym\tsection\tsize_B\tibsf_lat\tibsf_lat_pct_fb\tibsf_ic\tibsf_ic_pct_fb\tibsf_oc\tibsf_l2\tic_l2_s\tl1i_s\tcyc_M\tsrc\n")
        for r, s in enumerate(sorted(fb_syms, key=lambda x: (ibsf_lat[x], ibsf_ic[x]), reverse=True)[:25], 1):
            cm = cyc_sym[s] / tot_cyc_s * cyc_u_total_M
            f.write(
                f"{r}\t{s}\t{sym_sec.get(s,'.text')}\t{sym_size.get(s,0)}\t{ibsf_lat[s]}\t{100*ibsf_lat[s]/fb_tot_ibsf_lat:.2f}\t"
                f"{ibsf_ic[s]}\t{100*ibsf_ic[s]/fb_tot_ibsf_ic:.2f}\t{ibsf_oc[s]}\t{ibsf_l2[s]}\t"
                f"{icl2_sym[s]}\t{l1i_sym[s]}\t{cm:.4f}\t{sym_src.get(s,'')}\n"
            )

    with open(f"{OUT}/part1_{c}_fb_top25_by_bmiss.tsv", "w") as f:
        f.write("rank\tsym\tsection\tsize_B\tbmiss_lbr\tbmiss_lbr_pct_fb\tibso_misp\tibso_misp_t\tibso_misp_nt\tibso_misp_pct_fb\tcyc_M\tsrc\n")
        for r, s in enumerate(sorted(fb_syms, key=lambda x: (bm_sym[x], ibso_c["misp"][x]), reverse=True)[:25], 1):
            cm = cyc_sym[s] / tot_cyc_s * cyc_u_total_M
            f.write(
                f"{r}\t{s}\t{sym_sec.get(s,'.text')}\t{sym_size.get(s,0)}\t{bm_sym[s]}\t{100*bm_sym[s]/fb_tot_bm:.2f}\t"
                f"{ibso_c['misp'][s]}\t{ibso_c['misp_t'][s]}\t{ibso_c['misp_nt'][s]}\t{100*ibso_c['misp'][s]/fb_tot_ibso_m:.2f}\t"
                f"{cm:.4f}\t{sym_src.get(s,'')}\n"
            )

    # Part 1.2: Section fetch-latency split inside FUNC_BODY
    by_sec = defaultdict(list)
    for s in fb_syms:
        by_sec[section_bucket(s)].append(s)
    for sb in sorted(by_sec.keys()):
        ss = by_sec[sb]
        n_f = len(ss)
        cb = sum(sym_size.get(x, 0) for x in ss)
        c_s = sum(cyc_sym[x] for x in ss)
        ic_s = sum(ibsf_ic[x] for x in ss)
        oc_s = sum(ibsf_oc[x] for x in ss)
        l2_s = sum(ibsf_l2[x] for x in ss)
        lt_s = sum(ibsf_lat[x] for x in ss)
        ft_s = sum(ibsf_tot[x] for x in ss)
        pmu_l1i = sum(l1i_sym[x] for x in ss)
        pmu_icl2 = sum(icl2_sym[x] for x in ss)
        pmu_oc = sum(oc_sym[x] for x in ss)
        lbr_b = sum(bm_sym[x] for x in ss)
        ibs_m = sum(ibso_c["misp"][x] for x in ss)
        sec_rows.append((
            c, sb, n_f, cb, c_s / tot_cyc_s * cyc_u_total_M, 100.0 * c_s / fb_tot_cyc,
            ft_s, ic_s, 100.0 * ic_s / fb_tot_ibsf_ic, oc_s, 100.0 * oc_s / fb_tot_ibsf_oc,
            l2_s, lt_s, 100.0 * lt_s / fb_tot_ibsf_lat,
            100.0 * pmu_l1i / fb_tot_l1i, 100.0 * pmu_icl2 / fb_tot_icl2,
            100.0 * pmu_oc / fb_tot_oc, 100.0 * lbr_b / fb_tot_bm, 100.0 * ibs_m / fb_tot_ibso_m,
        ))
    sec_rows.append((
        c, "TOTAL_FUNC_BODY", len(fb_syms), sum(sym_size.get(x, 0) for x in fb_syms),
        fb_tot_cyc_M, 100.0, sum(ibsf_tot[x] for x in fb_syms), fb_tot_ibsf_ic, 100.0,
        fb_tot_ibsf_oc, 100.0, sum(ibsf_l2[x] for x in fb_syms), fb_tot_ibsf_lat, 100.0,
        100.0, 100.0, 100.0, 100.0, 100.0,
    ))

    # Part 1.3: wf_expr_*_io_cold wrappers & expr_io[] memory traffic (#5217 Path A)
    io_syms = sorted(s for s in sym_range if "_io_cold" in s)
    # Instruction-level scan of expr_io[] instructions inside wf_eval_expr + all *_io_cold
    def scan_insns_in_fn(fn_name, pred):
        if fn_name not in sym_range:
            return (0, 0, 0, 0, 0, 0, 0, 0)
        lo, hi = sym_range[fn_name]
        i0 = bisect.bisect_left(asm_addrs, lo)
        n_insns = 0
        c_hit = ibs_hit = ldst_hit = dcm_hit = dclat_hit = tag_hit = 0
        fn_ibs_tot = ibso_c["tot"][fn_name]
        for k in range(i0, len(asm_addrs)):
            a = asm_addrs[k]
            if a >= hi:
                break
            if pred(asm_by_addr[a]):
                n_insns += 1
                c_hit += cyc_pc[a]
                ibs_hit += ibso_c["pc_tot"][a]
                ldst_hit += ibso_c["pc_ldst"][a]
                dcm_hit += ibso_c["pc_dc_miss"][a]
                dclat_hit += ibso_c["pc_dc_lat"][a]
                tag_hit += ibso_c["pc_tag"][a]
        return (n_insns, c_hit, ibs_hit, ldst_hit, dcm_hit, dclat_hit, tag_hit, fn_ibs_tot)

    tot_io_cyc_M = 0.0
    tot_io_incl_M = 0.0
    tot_io_ibsf_lat = 0
    tot_io_ibsf_ic = 0
    sum_w_io_ins = sum_w_io_c = sum_w_io_ibs = sum_w_io_ldst = sum_w_io_dcm = sum_w_io_dcl = 0
    for s in io_syms:
        cm = cyc_sym[s] / tot_cyc_s * cyc_u_total_M
        incl_M = (dwarf["fb_expr_io_incl"][s] / dwarf["total"] * cyc_u_total_M) if (dwarf and dwarf["total"]) else 0.0
        n_ins, c_hit, ibs_hit, ldst_hit, dcm_hit, dclat_hit, tag_hit, fn_ibs = scan_insns_in_fn(s, insn_touches_expr_io)
        c_hit_M = c_hit / tot_cyc_s * cyc_u_total_M
        tot_io_cyc_M += cm
        tot_io_incl_M += incl_M
        tot_io_ibsf_lat += ibsf_lat[s]
        tot_io_ibsf_ic += ibsf_ic[s]
        sum_w_io_ins += n_ins
        sum_w_io_c += c_hit
        sum_w_io_ibs += ibs_hit
        sum_w_io_ldst += ldst_hit
        sum_w_io_dcm += dcm_hit
        sum_w_io_dcl += dclat_hit
        expr_io_rows.append((
            c, s, sym_sec.get(s, ".text"), sym_size.get(s, 0), cm, incl_M,
            ibsf_ic[s], 100.0 * ibsf_ic[s] / fb_tot_ibsf_ic,
            ibsf_lat[s], 100.0 * ibsf_lat[s] / fb_tot_ibsf_lat,
            bm_sym[s], ibso_c["misp"][s], ibso_c["dc_miss"][s], ibso_c["dc_lat"][s],
            n_ins, c_hit_M, ibs_hit, ldst_hit, dcm_hit, dclat_hit,
        ))
    # Scan expr_io[] instructions AND %rsp spill instructions inside caller wf_eval_expr!
    n_ins, c_hit, ibs_hit, ldst_hit, dcm_hit, dclat_hit, tag_hit, fn_ibs = scan_insns_in_fn("wf_eval_expr", insn_touches_expr_io)
    expr_io_rows.append((
        c, "CALLER_wf_eval_expr_expr_io_insns", ".text.wf_hot_be", sym_size.get("wf_eval_expr", 0),
        c_hit / tot_cyc_s * cyc_u_total_M, 0.0,
        0, 0.0, 0, 0.0, 0, 0, dcm_hit, dclat_hit,
        n_ins, c_hit / tot_cyc_s * cyc_u_total_M, ibs_hit, ldst_hit, dcm_hit, dclat_hit,
    ))
    rn_ins, rc_hit, ribs_hit, rldst_hit, rdcm_hit, rdclat_hit, rtag_hit, rfn_ibs = scan_insns_in_fn("wf_eval_expr", insn_touches_rsp)
    expr_io_rows.append((
        c, "CALLER_wf_eval_expr_rsp_spill_insns", ".text.wf_hot_be", sym_size.get("wf_eval_expr", 0),
        rc_hit / tot_cyc_s * cyc_u_total_M, 0.0,
        0, 0.0, 0, 0.0, 0, 0, rdcm_hit, rdclat_hit,
        rn_ins, rc_hit / tot_cyc_s * cyc_u_total_M, ribs_hit, rldst_hit, rdcm_hit, rdclat_hit,
    ))
    expr_io_rows.append((
        c, "SUM_ALL_IO_WRAPPERS", "ALL", sum(sym_size.get(x, 0) for x in io_syms),
        tot_io_cyc_M, tot_io_incl_M,
        tot_io_ibsf_ic, 100.0 * tot_io_ibsf_ic / fb_tot_ibsf_ic,
        tot_io_ibsf_lat, 100.0 * tot_io_ibsf_lat / fb_tot_ibsf_lat,
        sum(bm_sym[x] for x in io_syms), sum(ibso_c["misp"][x] for x in io_syms),
        sum(ibso_c["dc_miss"][x] for x in io_syms), sum(ibso_c["dc_lat"][x] for x in io_syms),
        sum_w_io_ins + n_ins, (sum_w_io_c + c_hit) / tot_cyc_s * cyc_u_total_M,
        sum_w_io_ibs + ibs_hit, sum_w_io_ldst + ldst_hit, sum_w_io_dcm + dcm_hit, sum_w_io_dcl + dclat_hit,
    ))

    # -----------------------------------------------------------------------
    # Part 2: FILE_SCOPE Decomposition on raddbg, lnk, radbin, sqlite3
    # -----------------------------------------------------------------------
    if c in CORPORA_P2:
        fs_syms = [s for s in all_syms if classify_stage(s) == "FILE_SCOPE"]
        fs_tot_cyc = sum(cyc_sym[s] for s in fs_syms) or 1
        with open(f"{OUT}/part2_{c}_filescope_syms.tsv", "w") as f:
            f.write("sym\tfs_bucket\tsection\tsize_B\tself_cyc_M\tself_pct_all\tdwarf_self_M\tdwarf_incl_M\tibso_tot\tbmiss_lbr\tibso_misp\tibsf_ic\tibsf_lat\tsrc\n")
            for s in sorted(fs_syms, key=lambda x: cyc_sym[x], reverse=True):
                cm = cyc_sym[s] / tot_cyc_s * cyc_u_total_M
                ds_M = (dwarf["self"][s] / dwarf["total"] * cyc_u_total_M) if (dwarf and dwarf["total"]) else 0.0
                di_M = (dwarf["incl"][s] / dwarf["total"] * cyc_u_total_M) if (dwarf and dwarf["total"]) else 0.0
                f.write(
                    f"{s}\t{classify_fs_bucket(s)}\t{sym_sec.get(s,'.text')}\t{sym_size.get(s,0)}\t"
                    f"{cm:.4f}\t{100*cyc_sym[s]/tot_cyc_s:.3f}\t{ds_M:.4f}\t{di_M:.4f}\t"
                    f"{ibso_c['tot'][s]}\t{bm_sym[s]}\t{ibso_c['misp'][s]}\t{ibsf_ic[s]}\t{ibsf_lat[s]}\t{sym_src.get(s,'')}\n"
                )

        # DWARF CG FILE_SCOPE bucket attribution (captures memcpy/memset inside FILE_SCOPE accurately!)
        if dwarf and dwarf["total"]:
            with open(f"{OUT}/part2_{c}_dwarf_fs_buckets.tsv", "w") as f:
                f.write("bucket\tdwarf_samples\tcyc_M\tpct_of_fs\n")
                tot_fs_d = sum(dwarf["fs_attr"].values()) or 1
                for k, v in dwarf["fs_attr"].most_common():
                    cm = v / dwarf["total"] * cyc_u_total_M
                    f.write(f"{k}\t{v}\t{cm:.4f}\t{100.0*v/tot_fs_d:.2f}\n")
                    p2_summary_rows.append((c, k, v, cm, 100.0 * v / tot_fs_d))
            # Also dump top memcpy/memset/memmove callers across ENTIRE compile!
            with open(f"{OUT}/part2_{c}_dwarf_mem_callers.tsv", "w") as f:
                f.write("callee\tcaller\tdwarf_samples\tcyc_M\n")
                mc = [(k, v) for k, v in dwarf["caller_callee"].items() if k[1] in MEM_STRING_SYMS]
                mc.sort(key=lambda kv: kv[1], reverse=True)
                for (caller, callee), v in mc[:40]:
                    cm = v / dwarf["total"] * cyc_u_total_M
                    f.write(f"{callee}\t{caller}\t{v}\t{cm:.4f}\n")

        # Exact source-line-range decomposition of top FILE_SCOPE functions via llvm-symbolizer!
        top_fs_for_lines = [s for s in sorted(fs_syms, key=lambda x: cyc_sym[x], reverse=True)[:15] if cyc_sym[s] >= 10]
        fs_pcs = []
        for s in top_fs_for_lines:
            lo, hi = sym_range[s]
            for a in cyc_pc:
                if lo <= a < hi:
                    fs_pcs.append(a)
        for s in top_fs_for_lines:
            lo, hi = sym_range[s]
            for a in ibso_c["pc_tot"]:
                if lo <= a < hi:
                    fs_pcs.append(a)
        fs_pcs = sorted(set(fs_pcs))
        line_map = symbolize_pcs(fs_pcs)

        # Group by (outer_sym, file, line)
        line_cyc = Counter()
        line_ibs = Counter()
        line_misp = Counter()
        for a in fs_pcs:
            outer_sym, _ = addr_to_sym(a)
            frames = line_map.get(a, [])
            # Use innermost frame in c_wavefront_lower.c / c_wavefront_c17_cold.c if present
            chosen = frames[0] if frames else (outer_sym, "?", 0)
            for fr in frames:
                if "c_wavefront" in fr[1]:
                    chosen = fr
                    break
            key = (outer_sym, chosen[1], chosen[2], chosen[0])
            line_cyc[key] += cyc_pc[a]
            line_ibs[key] += ibso_c["pc_tot"][a]
            line_misp[key] += ibso_c["pc_misp"][a]

        with open(f"{OUT}/part2_{c}_filescope_lines.tsv", "w") as f:
            f.write("outer_sym\tfile\tline\tinlined_fn\tcyc_s\tcyc_M\tibso_s\tibso_misp\n")
            for k, v in sorted(line_cyc.items(), key=lambda kv: (kv[1], line_ibs[kv[0]]), reverse=True)[:200]:
                cm = v / tot_cyc_s * cyc_u_total_M
                f.write(f"{k[0]}\t{k[1]}\t{k[2]}\t{k[3]}\t{v}\t{cm:.4f}\t{line_ibs[k]}\t{line_misp[k]}\n")

        # Sub-region breakdown inside wf_init_flat_struct_array_avx512 (exact line ranges on 7f176179!)
        if "wf_init_flat_struct_array_avx512" in sym_range:
            flat_sub = Counter()
            flat_sub_ibs = Counter()
            for (osym, fp, ln, ifn), v in line_cyc.items():
                if osym != "wf_init_flat_struct_array_avx512":
                    continue
                if ln < 14345:
                    sub = "a_validate_fields_14184_14344"
                elif ln < 14423:
                    sub = "b_build_avx512_plan_14345_14422"
                elif ln <= 14449:
                    sub = "c_fast_1word_int_loop_14426_14448"
                elif ln <= 14613:
                    sub = "d_avx512_enum_bitfield_loop_14450_14613"
                elif ln <= 14737:
                    sub = "e_scalar_fallback_loop_14615_14736"
                elif ln <= 14783:
                    sub = "f_row_store_tail_14738_14782"
                else:
                    sub = "g_epilogue_other"
                flat_sub[sub] += v
                flat_sub_ibs[sub] += line_ibs[(osym, fp, ln, ifn)]
            with open(f"{OUT}/part2_{c}_flat_struct_ranges.tsv", "w") as f:
                f.write("subregion\tcyc_s\tcyc_M\tpct_of_fn\tibso_s\n")
                ft = sum(flat_sub.values()) or 1
                for sub in sorted(flat_sub.keys()):
                    v = flat_sub[sub]
                    f.write(f"{sub}\t{v}\t{v/tot_cyc_s*cyc_u_total_M:.4f}\t{100.0*v/ft:.2f}\t{flat_sub_ibs[sub]}\n")

    with open(f"{OUT}/frag_{c}.json", "w") as f:
        json.dump({"sec_rows": sec_rows, "expr_io_rows": expr_io_rows, "p2_summary_rows": p2_summary_rows}, f)
    print(f"  Wrote frag_{c}.json")

if do_merge:
    all_sec = []
    all_io = []
    all_p2 = []
    for c in CORPORA_P1:
        fp = f"{OUT}/frag_{c}.json"
        if not os.path.exists(fp):
            continue
        obj = json.load(open(fp))
        all_sec.extend(obj["sec_rows"])
        all_io.extend(obj["expr_io_rows"])
        all_p2.extend(obj["p2_summary_rows"])

    with open(f"{OUT}/part1_section_fetch_summary.tsv", "w") as f:
        f.write("corpus\tsec_bucket\tn_funcs\tcode_B\tcyc_M\tcyc_pct_fb\tibsf_tot\tibsf_ic\tibsf_ic_pct_fb\tibsf_oc\tibsf_oc_pct_fb\tibsf_l2\tibsf_lat\tibsf_lat_pct_fb\tl1i_pct_fb\tic_l2_pct_fb\toc_pct_fb\tlbr_bm_pct_fb\tibso_m_pct_fb\n")
        for r in all_sec:
            f.write(
                f"{r[0]}\t{r[1]}\t{r[2]}\t{r[3]}\t{r[4]:.4f}\t{r[5]:.2f}\t"
                f"{r[6]}\t{r[7]}\t{r[8]:.2f}\t{r[9]}\t{r[10]:.2f}\t{r[11]}\t{r[12]}\t{r[13]:.2f}\t"
                f"{r[14]:.2f}\t{r[15]:.2f}\t{r[16]:.2f}\t{r[17]:.2f}\t{r[18]:.2f}\n"
            )

    with open(f"{OUT}/part1_expr_io_5217.tsv", "w") as f:
        f.write("corpus\tsym\tsection\tsize_B\tself_cyc_M\tdwarf_incl_M\tibsf_ic\tibsf_ic_pct_fb\tibsf_lat\tibsf_lat_pct_fb\tbmiss_lbr\tibso_misp\tdc_miss\tdc_lat\tio_insns\tio_insn_cyc_M\tio_ibs_s\tio_ldst_s\tio_dcmiss\tio_dclat\n")
        for r in all_io:
            f.write(
                f"{r[0]}\t{r[1]}\t{r[2]}\t{r[3]}\t{r[4]:.4f}\t{r[5]:.4f}\t"
                f"{r[6]}\t{r[7]:.2f}\t{r[8]}\t{r[9]:.2f}\t{r[10]}\t{r[11]}\t{r[12]}\t{r[13]}\t"
                f"{r[14]}\t{r[15]:.4f}\t{r[16]}\t{r[17]}\t{r[18]}\t{r[19]}\n"
            )

    with open(f"{OUT}/part2_dwarf_fs_summary.tsv", "w") as f:
        f.write("corpus\tbucket\tdwarf_samples\tcyc_M\tpct_of_fs\n")
        for r in all_p2:
            f.write(f"{r[0]}\t{r[1]}\t{r[2]}\t{r[3]:.4f}\t{r[4]:.2f}\n")

    print("ALL PART 1 + PART 2 MERGED COMPLETE!")
