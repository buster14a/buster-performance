#!/usr/bin/env python3
import subprocess, sys, re
from collections import defaultdict

if len(sys.argv) != 5:
    print("usage: parse_lbr.py <bin> <perf.data> <out_summary.tsv> <out_lex.tsv>", file=sys.stderr)
    sys.exit(2)

bin_path, pdata, out_all, out_lex = sys.argv[1:5]

# Parse brstack from perf script
p = subprocess.Popen(["perf", "script", "-F", "brstack", "-i", pdata],
                     stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
taken = defaultdict(int)
misp = defaultdict(int)
edges = defaultdict(lambda: [0, 0])  # (from, to) -> [taken, misp]
total_br = 0
total_misp = 0
for line in p.stdout:
    for tok in line.split():
        parts = tok.split("/")
        if len(parts) < 3:
            continue
        frm, to, mp = parts[0], parts[1], parts[2]
        if not frm.startswith("0x") or not to.startswith("0x"):
            continue
        # Only userspace binary addresses (< 0x100000000000)
        fv = int(frm, 16)
        if fv >= 0x700000000000:
            continue
        total_br += 1
        taken[frm] += 1
        edges[(frm, to)][0] += 1
        if mp == "M":
            total_misp += 1
            misp[frm] += 1
            edges[(frm, to)][1] += 1
p.wait()

# Symbolize all unique from_ips with llvm-symbolizer
addrs = sorted(taken.keys(), key=lambda x: int(x, 16))
sym_info = {}
if addrs:
    proc = subprocess.run(
        ["llvm-symbolizer", "--obj=" + bin_path, "--no-inlines", "--output-style=GNU"],
        input="\n".join(addrs) + "\n",
        capture_output=True, text=True, check=True
    )
    lines = proc.stdout.splitlines()
    # GNU style emits 2 lines per address: func\nfile:line
    idx = 0
    for a in addrs:
        if idx + 1 < len(lines):
            fn = lines[idx].strip()
            fl = lines[idx + 1].strip()
            idx += 2
            # skip blank lines if any
            while idx < len(lines) and lines[idx].strip() == "":
                idx += 1
            sym_info[a] = (fn, fl)
        else:
            sym_info[a] = ("??", "??:0")

# Also get inline stack for top 300 branches by misp
top_addrs = sorted(addrs, key=lambda a: (-misp[a], -taken[a]))[:400]
inline_info = {}
if top_addrs:
    proc = subprocess.run(
        ["llvm-symbolizer", "--obj=" + bin_path, "--inlines", "--output-style=JSON"],
        input="\n".join(top_addrs) + "\n",
        capture_output=True, text=True, check=True
    )
    import json
    for line in proc.stdout.splitlines():
        if not line.strip():
            continue
        try:
            obj = json.loads(line)
            addr = obj.get("Address", "")
            syms = obj.get("Symbol", [])
            chain = []
            for s in syms:
                fn = s.get("FunctionName", "?")
                f = s.get("FileName", "?").split("/")[-1]
                ln = s.get("Line", 0)
                chain.append(f"{fn}@{f}:{ln}")
            inline_info[addr.lower()] = " <- ".join(chain)
        except Exception:
            pass

# Disassemble instructions at top_addrs via objdump (quick single pass for addresses)
disasm = {}
if top_addrs:
    proc = subprocess.run(["objdump", "-d", "--no-show-raw-insn", bin_path],
                          capture_output=True, text=True, check=True)
    want = {int(a, 16) for a in top_addrs}
    pat = re.compile(r"^\s*([0-9a-f]+):\s+(.+)$")
    for line in proc.stdout.splitlines():
        m = pat.match(line)
        if m:
            v = int(m.group(1), 16)
            if v in want:
                disasm[f"0x{v:x}"] = " ".join(m.group(2).split())

# Function-level aggregation
fn_taken = defaultdict(int)
fn_misp = defaultdict(int)
for a in addrs:
    fn, fl = sym_info.get(a, ("??", "??:0"))
    fn_taken[fn] += taken[a]
    fn_misp[fn] += misp[a]

# Find top target per from_ip
top_to = {}
for (f, t), (tk, ms) in edges.items():
    cur = top_to.get(f)
    if cur is None or ms > cur[2] or (ms == cur[2] and tk > cur[1]):
        top_to[f] = (t, tk, ms)

LEX_FUNCS = {
    "wf_lex_tile", "wf_lex_tile_core", "wf_warp_inactive_if", "wf_handle_directive",
    "wf_handle_directive_slow_cold", "wf_consume_special_rare", "wf_lex_try_raw_bytes_cold",
    "wf_lex_hex_bytes", "wf_lex_decimal_bytes", "wf_lex_raw_context", "wf_lex_char_warm",
    "wf_lex_char_after_ident_cold", "wf_lex_char_neg_cold", "wf_scan_char_cold",
    "wf_warp_directive_line", "wf_warp_eval_elif_cold", "wf_lex_resume_elif_cold",
    "wf_lex_tile_end_cold", "wf_lex_tile_end_prefix_cold", "wf_lex_piece_joins",
    "wf_skip_hash_after_splice_cold", "wf_skip_else_deep_cold", "wf_splice_join_tokens_cold",
    "wf_splice_line_cold", "wf_splice_skip_name_cold", "wf_splice_char_cold",
    "wf_register_define", "wf_register_define_empty", "wf_pp_define_full_cold",
    "wf_prefetch_define_burst_leaf", "wf_unregister_define", "wf_pp_eval_if_cold",
    "wf_try_eval_if_flat", "wf_parse_int_slow", "wf_scan_ident_end", "wf_pp_handle_include_cold",
    "wf_pp_handle_include_impl_cold", "wf_hdr_guard_note_cold", "wf_pp_detect_guard_cold",
    "wf_define_intern_fast", "wf_is_macro_defined_src"
}

with open(out_all, "w") as f:
    f.write(f"# total_lbr_taken={total_br} total_lbr_misp={total_misp}\n")
    f.write("kind\tfunc\tfrom_ip\ttop_to_ip\ttaken\tmisp\tmisp_pct_of_all\tbranch_misp_rate\tfile_line\tinsn\tinline_chain\n")
    for fn, ms in sorted(fn_misp.items(), key=lambda kv: (-kv[1], -fn_taken[kv[0]])):
        tk = fn_taken[fn]
        if ms == 0 and tk < 50:
            continue
        pct = (100.0 * ms / total_misp) if total_misp else 0.0
        rate = (100.0 * ms / tk) if tk else 0.0
        f.write(f"FUNC\t{fn}\t-\t-\t{tk}\t{ms}\t{pct:.3f}\t{rate:.2f}\t-\t-\t-\n")
    for a in sorted(addrs, key=lambda x: (-misp[x], -taken[x]))[:200]:
        fn, fl = sym_info.get(a, ("??", "??:0"))
        fl_short = fl.split("/")[-1]
        tk = taken[a]
        ms = misp[a]
        pct = (100.0 * ms / total_misp) if total_misp else 0.0
        rate = (100.0 * ms / tk) if tk else 0.0
        t_ip = top_to[a][0] if a in top_to else "-"
        ins = disasm.get(a.lower(), "-")
        ich = inline_info.get(a.lower(), "-")
        f.write(f"BR\t{fn}\t{a}\t{t_ip}\t{tk}\t{ms}\t{pct:.3f}\t{rate:.2f}\t{fl_short}\t{ins}\t{ich}\n")

# Lex-filtered branch table (every branch in LEX_FUNCS or c_wavefront_lex.c)
lex_misp_sum = 0
lex_taken_sum = 0
lex_rows = []
for a in addrs:
    fn, fl = sym_info.get(a, ("??", "??:0"))
    if fn in LEX_FUNCS or "c_wavefront_lex.c" in fl:
        lex_misp_sum += misp[a]
        lex_taken_sum += taken[a]
        lex_rows.append(a)

# Re-symbolize inline + disasm for all lex branches with misp > 0
lex_hot = [a for a in sorted(lex_rows, key=lambda x: (-misp[x], -taken[x])) if misp[a] > 0 or taken[a] >= 20][:250]
missing_in = [a for a in lex_hot if a.lower() not in inline_info]
if missing_in:
    proc = subprocess.run(
        ["llvm-symbolizer", "--obj=" + bin_path, "--inlines", "--output-style=JSON"],
        input="\n".join(missing_in) + "\n",
        capture_output=True, text=True, check=True
    )
    import json
    for line in proc.stdout.splitlines():
        if not line.strip(): continue
        try:
            obj = json.loads(line)
            addr = obj.get("Address", "")
            syms = obj.get("Symbol", [])
            chain = [f"{s.get('FunctionName','?')}@{s.get('FileName','?').split('/')[-1]}:{s.get('Line',0)}" for s in syms]
            inline_info[addr.lower()] = " <- ".join(chain)
        except Exception:
            pass
missing_dis = {int(a, 16) for a in lex_hot if a.lower() not in disasm}
if missing_dis:
    proc = subprocess.run(["objdump", "-d", "--no-show-raw-insn", bin_path],
                          capture_output=True, text=True, check=True)
    pat = re.compile(r"^\s*([0-9a-f]+):\s+(.+)$")
    for line in proc.stdout.splitlines():
        m = pat.match(line)
        if m:
            v = int(m.group(1), 16)
            if v in missing_dis:
                disasm[f"0x{v:x}"] = " ".join(m.group(2).split())

with open(out_lex, "w") as f:
    lex_pct = (100.0 * lex_misp_sum / total_misp) if total_misp else 0.0
    f.write(f"# total_lbr_taken={total_br} total_lbr_misp={total_misp} lex_lbr_taken={lex_taken_sum} lex_lbr_misp={lex_misp_sum} lex_share_pct={lex_pct:.2f}\n")
    f.write("func\tfrom_ip\ttop_to_ip\ttaken\tmisp\tmisp_pct_of_all\tmisp_pct_of_lex\tbranch_misp_rate\tfile_line\tinsn\tinline_chain\n")
    for a in lex_hot:
        fn, fl = sym_info.get(a, ("??", "??:0"))
        fl_short = fl.split("/")[-1]
        tk = taken[a]
        ms = misp[a]
        pct_all = (100.0 * ms / total_misp) if total_misp else 0.0
        pct_lex = (100.0 * ms / lex_misp_sum) if lex_misp_sum else 0.0
        rate = (100.0 * ms / tk) if tk else 0.0
        t_ip = top_to[a][0] if a in top_to else "-"
        ins = disasm.get(a.lower(), "-")
        ich = inline_info.get(a.lower(), "-")
        f.write(f"{fn}\t{a}\t{t_ip}\t{tk}\t{ms}\t{pct_all:.3f}\t{pct_lex:.3f}\t{rate:.2f}\t{fl_short}\t{ins}\t{ich}\n")
