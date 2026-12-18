#!/usr/bin/env python3
import os, re, json

ROOT = os.path.expanduser("~/buster-fast-bench/census-5483-v35a-lex/results/part1")
CORPORA = ["sqlite3", "shell", "lua", "musl", "radbin", "lnk", "raddbg"]

def load_stat1(c):
    s = {}
    for line in open(os.path.join(ROOT, c, "stat1.json")):
        line = line.strip()
        if line.startswith("{"):
            d = json.loads(line); s[d["event"]] = float(d["counter-value"])
    return s

def sym_map(report_path):
    ut = 0; m = {}
    for line in open(report_path):
        mo = re.match(r"^\s*([0-9.]+)%\s+(\d+)\s+(\S+)\s+\[([.k])\]\s+(\S+)", line)
        if mo and mo.group(4) == ".":
            n = int(mo.group(2)); ut += n
            m[mo.group(5)] = m.get(mo.group(5), 0) + n
    return m, ut

SYMS = [
    "wf_lex_tile_core", "wf_lex_tile", "wf_warp_inactive_if",
    "wf_consume_special_rare", "wf_lex_char_warm",
    "wf_lex_hex_bytes", "wf_lex_decimal_bytes", "wf_lex_try_raw_bytes_cold",
    "wf_handle_directive", "wf_handle_directive_slow_cold", "wf_warp_directive_line",
    "wf_register_define", "wf_register_define_empty", "wf_pp_define_full_cold", "wf_pp_parse_macro_body_cold",
    "wf_prefetch_define_burst_leaf", "wf_try_eval_if_flat", "wf_pp_eval_if_cold",
    "wf_pp_handle_include_impl_cold", "wf_pp_handle_include_cold", "wf_hdr_guard_note_cold", "wf_pp_detect_guard_cold",
    "wf_t1_intern_24_entry_cold", "wf_t1s_intern_8_cold"
]
print("=== PER-FUNCTION CYCLES (M) ACROSS ALL 7 CORPORA ===")
print(f"{'symbol':32s} " + " ".join(f"{c:>8s}" for c in CORPORA))
maps = {c: (load_stat1(c)["cycles:u"]/1e6, *sym_map(os.path.join(ROOT, c, "report_cycles.txt"))) for c in CORPORA}
for sym in SYMS:
    vals = [maps[c][0] * maps[c][1].get(sym, 0) / maps[c][2] for c in CORPORA]
    if max(vals) >= 0.005:
        print(f"{sym:32s} " + " ".join(f"{v:8.3f}" for v in vals))

print("\n=== PER-FUNCTION BMISS (K) ACROSS ALL 7 CORPORA ===")
print(f"{'symbol':32s} " + " ".join(f"{c:>8s}" for c in CORPORA))
bmaps = {c: (load_stat1(c)["branch-misses:u"]/1e3, *sym_map(os.path.join(ROOT, c, "report_bmiss.txt"))) for c in CORPORA}
for sym in SYMS:
    vals = [bmaps[c][0] * bmaps[c][1].get(sym, 0) / bmaps[c][2] for c in CORPORA]
    if max(vals) >= 0.1:
        print(f"{sym:32s} " + " ".join(f"{v:8.2f}" for v in vals))
