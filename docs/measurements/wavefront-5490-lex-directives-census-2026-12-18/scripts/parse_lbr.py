#!/usr/bin/env python3
import subprocess, sys, re, json
from collections import defaultdict

if len(sys.argv) != 6:
    print("usage: parse_lbr.py <bin> <perf.data> <out_all.tsv> <out_lex.tsv> <out_dir.tsv>", file=sys.stderr)
    sys.exit(2)

bin_path, pdata, out_all, out_lex, out_dir = sys.argv[1:6]

p = subprocess.Popen(["perf", "script", "-F", "brstack", "-i", pdata],
                     stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
taken = defaultdict(int)
misp = defaultdict(int)
edges = defaultdict(lambda: [0, 0])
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

addrs = sorted(taken.keys(), key=lambda x: int(x, 16))
sym_info = {}
if addrs:
    proc = subprocess.run(
        ["llvm-symbolizer", "--obj=" + bin_path, "--no-inlines", "--output-style=GNU"],
        input="\n".join(addrs) + "\n",
        capture_output=True, text=True, check=True
    )
    lines = proc.stdout.splitlines()
    idx = 0
    for a in addrs:
        if idx + 1 < len(lines):
            fn = lines[idx].strip()
            fl = lines[idx + 1].strip()
            idx += 2
            while idx < len(lines) and lines[idx].strip() == "":
                idx += 1
            sym_info[a] = (fn, fl)
        else:
            sym_info[a] = ("??", "??:0")

DIR_FUNCS = {
    "wf_handle_directive", "wf_handle_directive_slow_cold",
    "wf_warp_directive_line", "wf_skip_dir_line_end_fast",
    "wf_pp_tail_is_ws_or_comment", "wf_cond_pop_endif_fast", "wf_cond_close",
    "wf_register_define", "wf_register_define_empty",
    "wf_pp_define_full_cold", "wf_prefetch_define_burst_leaf",
    "wf_unregister_define", "wf_define_intern_fast", "wf_define_tag_name_cold",
    "wf_def_note_mac_mut_cold", "wf_def_bump_mac_ver_cold",
    "wf_try_eval_if_flat", "wf_pp_eval_if_cold", "wf_pp_eval_if_lex",
    "wf_pp_eval_if_expanded", "wf_pp_eval_if_long_cold",
    "wf_pp_if_name_value", "wf_ifx_expand", "wf_ifx_tokenize", "wf_ifx_parse_unary",
    "wf_if_parse_val", "wf_if_parse_atom_val", "wf_if_skip_operand", "wf_if_skip_cmt_cold",
    "wf_try_get_macro_int_exact", "wf_is_macro_defined_src", "wf_is_macro_defined",
    "wf_pp_handle_include_impl_cold", "wf_pp_handle_include_cold", "wf_pp_pop_include_cold",
    "wf_pp_push_cached_hdr_cold", "wf_pp_push_fd_cold", "wf_pp_open_or_vfs_cold",
    "wf_vfs_ht_find_cold", "wf_vfs_ht_put_cold",
    "wf_hdr_guard_note_cold", "wf_pp_detect_guard_cold",
    "wf_cond_hdr_try_cold", "wf_hdr_try_match_cold",
    "wf_hdr_rec_start_cold", "wf_hdr_rec_note_include_cold", "wf_hdr_rec_resume_check",
    "wf_hdr_rec_mac_eff_cold", "wf_hdr_rec_dep_cold", "wf_pre_note_tested_cold",
    "wf_pp_handle_pragma_cold", "wf_pp_handle_line_cold",
    "wf_t1_intern_24_entry_cold", "wf_t1s_intern_8_cold",
    "wf_lookup_ident_bloom_hit_src", "wf_lookup_ident_bloom_hit",
    "wf_warp_eval_elif_cold", "wf_lex_resume_elif_cold",
    "wf_parse_int_3p_fast", "wf_parse_int_slow", "wf_scan_ident_end",
    "wf_splice_line_cold", "wf_splice_skip_name_cold",
}

LEX_FUNCS = DIR_FUNCS | {
    "wf_lex_tile", "wf_lex_tile_core", "wf_warp_inactive_if",
    "wf_consume_special_rare", "wf_lex_try_raw_bytes_cold",
    "wf_lex_hex_bytes", "wf_lex_decimal_bytes", "wf_lex_raw_context",
    "wf_lex_char_warm", "wf_lex_char_after_ident_cold", "wf_lex_char_neg_cold",
    "wf_scan_char_cold", "wf_lex_tile_end_cold", "wf_lex_tile_end_prefix_cold",
    "wf_lex_piece_joins", "wf_skip_hash_after_splice_cold", "wf_skip_else_deep_cold",
    "wf_splice_join_tokens_cold", "wf_splice_char_cold",
}

# Collect all addresses to get inline stacks + disassembly for
fn_taken = defaultdict(int)
fn_misp = defaultdict(int)
lex_rows = []
dir_rows = []
lex_misp_sum = 0
lex_taken_sum = 0
dir_misp_sum = 0
dir_taken_sum = 0

for a in addrs:
    fn, fl = sym_info.get(a, ("??", "??:0"))
    fn_taken[fn] += taken[a]
    fn_misp[fn] += misp[a]
    if fn in LEX_FUNCS or "c_wavefront_lex.c" in fl:
        lex_misp_sum += misp[a]
        lex_taken_sum += taken[a]
        lex_rows.append(a)
    if fn in DIR_FUNCS:
        dir_misp_sum += misp[a]
        dir_taken_sum += taken[a]
        dir_rows.append(a)

top_all = sorted(addrs, key=lambda a: (-misp[a], -taken[a]))[:250]
lex_hot = [a for a in sorted(lex_rows, key=lambda x: (-misp[x], -taken[x])) if misp[a] > 0 or taken[a] >= 20][:350]
dir_hot = [a for a in sorted(dir_rows, key=lambda x: (-misp[x], -taken[x])) if misp[a] > 0 or taken[a] >= 10][:400]

need_detail = sorted(set(top_all) | set(lex_hot) | set(dir_hot), key=lambda x: int(x, 16))
inline_info = {}
if need_detail:
    proc = subprocess.run(
        ["llvm-symbolizer", "--obj=" + bin_path, "--inlines", "--output-style=JSON"],
        input="\n".join(need_detail) + "\n",
        capture_output=True, text=True, check=True
    )
    for line in proc.stdout.splitlines():
        if not line.strip():
            continue
        try:
            obj = json.loads(line)
            addr = obj.get("Address", "")
            syms = obj.get("Symbol", [])
            chain = [f"{s.get('FunctionName','?')}@{s.get('FileName','?').split('/')[-1]}:{s.get('Line',0)}" for s in syms]
            inline_info[addr.lower()] = " <- ".join(chain)
        except Exception:
            pass

disasm = {}
if need_detail:
    proc = subprocess.run(["objdump", "-d", "--no-show-raw-insn", bin_path],
                          capture_output=True, text=True, check=True)
    want = {int(a, 16) for a in need_detail}
    pat = re.compile(r"^\s*([0-9a-f]+):\s+(.+)$")
    for line in proc.stdout.splitlines():
        m = pat.match(line)
        if m:
            v = int(m.group(1), 16)
            if v in want:
                disasm[f"0x{v:x}"] = " ".join(m.group(2).split())

top_to = {}
for (f, t), (tk, ms) in edges.items():
    cur = top_to.get(f)
    if cur is None or ms > cur[2] or (ms == cur[2] and tk > cur[1]):
        top_to[f] = (t, tk, ms)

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
    for a in top_all[:200]:
        fn, fl = sym_info.get(a, ("??", "??:0"))
        fl_short = fl.split("/")[-1]
        tk, ms = taken[a], misp[a]
        pct = (100.0 * ms / total_misp) if total_misp else 0.0
        rate = (100.0 * ms / tk) if tk else 0.0
        t_ip = top_to[a][0] if a in top_to else "-"
        f.write(f"BR\t{fn}\t{a}\t{t_ip}\t{tk}\t{ms}\t{pct:.3f}\t{rate:.2f}\t{fl_short}\t{disasm.get(a.lower(), '-')}\t{inline_info.get(a.lower(), '-')}\n")

with open(out_lex, "w") as f:
    lex_pct = (100.0 * lex_misp_sum / total_misp) if total_misp else 0.0
    f.write(f"# total_lbr_taken={total_br} total_lbr_misp={total_misp} lex_lbr_taken={lex_taken_sum} lex_lbr_misp={lex_misp_sum} lex_share_pct={lex_pct:.2f}\n")
    f.write("func\tfrom_ip\ttop_to_ip\ttaken\tmisp\tmisp_pct_of_all\tmisp_pct_of_lex\tbranch_misp_rate\tfile_line\tinsn\tinline_chain\n")
    for a in lex_hot:
        fn, fl = sym_info.get(a, ("??", "??:0"))
        fl_short = fl.split("/")[-1]
        tk, ms = taken[a], misp[a]
        pct_all = (100.0 * ms / total_misp) if total_misp else 0.0
        pct_lex = (100.0 * ms / lex_misp_sum) if lex_misp_sum else 0.0
        rate = (100.0 * ms / tk) if tk else 0.0
        t_ip = top_to[a][0] if a in top_to else "-"
        f.write(f"{fn}\t{a}\t{t_ip}\t{tk}\t{ms}\t{pct_all:.3f}\t{pct_lex:.3f}\t{rate:.2f}\t{fl_short}\t{disasm.get(a.lower(), '-')}\t{inline_info.get(a.lower(), '-')}\n")

with open(out_dir, "w") as f:
    dir_pct_all = (100.0 * dir_misp_sum / total_misp) if total_misp else 0.0
    dir_pct_lex = (100.0 * dir_misp_sum / lex_misp_sum) if lex_misp_sum else 0.0
    f.write(f"# total_lbr_misp={total_misp} lex_lbr_misp={lex_misp_sum} dir_lbr_taken={dir_taken_sum} dir_lbr_misp={dir_misp_sum} dir_pct_of_all={dir_pct_all:.2f} dir_pct_of_lex={dir_pct_lex:.2f}\n")
    f.write("func\tfrom_ip\ttop_to_ip\ttaken\tmisp\tmisp_pct_of_all\tmisp_pct_of_lex\tmisp_pct_of_dir\tbranch_misp_rate\tfile_line\tinsn\tinline_chain\n")
    for a in dir_hot:
        fn, fl = sym_info.get(a, ("??", "??:0"))
        fl_short = fl.split("/")[-1]
        tk, ms = taken[a], misp[a]
        pct_all = (100.0 * ms / total_misp) if total_misp else 0.0
        pct_lex = (100.0 * ms / lex_misp_sum) if lex_misp_sum else 0.0
        pct_dir = (100.0 * ms / dir_misp_sum) if dir_misp_sum else 0.0
        rate = (100.0 * ms / tk) if tk else 0.0
        t_ip = top_to[a][0] if a in top_to else "-"
        f.write(f"{fn}\t{a}\t{t_ip}\t{tk}\t{ms}\t{pct_all:.3f}\t{pct_lex:.3f}\t{pct_dir:.3f}\t{rate:.2f}\t{fl_short}\t{disasm.get(a.lower(), '-')}\t{inline_info.get(a.lower(), '-')}\n")
