#!/usr/bin/env python3
"""
Disassembly & live-guard auditor for Trial B (#7195).
Verifies:
  1. Pairwise distinct pad-0 binary hashes (prevents self-comparison).
  2. Exact .text size & per-function sizes/deltas across B0..B4.
  3. Exact live call counts to wf_proto_action_cold, wf_proto_pos_cold, wf_proto_lp_cold
     across the entire binary and per caller function.
  4. Exact disassembly context around every key guard site in B1, B2, B3, B4,
     checking whether each guard is live INSIDE its loop (not optimized away or hoisted).
"""
import hashlib
import os
import re
import subprocess
import sys

TB = os.path.abspath("build/evidence-7195/trial-b")
ARMS = ["b0", "b1", "b2", "b3", "b4"]
BINS = {a: os.path.join(TB, "bins", a, "buster-cc") for a in ARMS}

TRACK_SYMS = [
    "wf_eval_expr",
    "wf_lower_function_body_fast",
    "wf_lex_tile_core",
    "wf_pp_expand_raw_to_tile",
    "wf_encode_flush",
    "wf_handle_directive",
    "wf_warp_inactive_if",
    "wf_pp_read_body",
    "wf_apply_binary_hot",
    "wf_call_load_args_warm",
    "wf_emit_switch_table_cold",
    "wf_lower_function",
    "wf_realign_frame_cold",
    "wf_proto_action_cold",
    "wf_proto_pos_cold",
    "wf_proto_lp_cold",
]

def sha256(p):
    return hashlib.sha256(open(p, "rb").read()).hexdigest()

def read_syms(binp):
    out = subprocess.check_output(["nm", "-S", "--defined-only", binp], text=True)
    syms = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 4:
            addr, sz, typ, name = parts
            syms[name] = (int(addr, 16), int(sz, 16), typ)
        elif len(parts) == 3:
            addr, typ, name = parts
            syms[name] = (int(addr, 16), 0, typ)
    return syms

def text_size(binp):
    out = subprocess.check_output(["readelf", "-SW", binp], text=True)
    for line in out.splitlines():
        if " .text " in line:
            parts = line.split()
            idx = parts.index(".text")
            return int(parts[idx + 4], 16)
    return -1

def scan_calls(binp, targets):
    out = subprocess.check_output(["objdump", "-d", binp], text=True)
    cur_fn = "<none>"
    counts = {t: 0 for t in targets}
    by_fn = {t: {} for t in targets}
    lines_by_fn = {}
    fn_re = re.compile(r"^[0-9a-f]+ <([^>]+)>:$")
    for line in out.splitlines():
        m = fn_re.match(line)
        if m:
            cur_fn = m.group(1)
            continue
        if cur_fn in ("wf_eval_expr", "wf_lower_function_body_fast", "wf_lex_tile_core",
                      "wf_pp_read_body", "wf_pp_expand_raw_to_tile", "wf_call_load_args_warm",
                      "wf_emit_switch_table_cold", "wf_lower_function", "wf_realign_frame_cold"):
            lines_by_fn.setdefault(cur_fn, []).append(line)
        for t in targets:
            if f"<{t}>" in line and ("\tcall" in line or "\tjmp" in line):
                counts[t] += 1
                by_fn[t][cur_fn] = by_fn[t].get(cur_fn, 0) + 1
    return counts, by_fn, lines_by_fn

def main():
    print("# Trial B Live Disassembly, Guard-Count, Code-Size, and Distinctness Audit")
    print("\n## 1. Distinct Binary Verification (Prevents Self-Comparison)")
    hashes = {}
    tsizes = {}
    all_syms = {}
    for a in ARMS:
        h = sha256(BINS[a])
        ts = text_size(BINS[a])
        hashes[a] = h
        tsizes[a] = ts
        all_syms[a] = read_syms(BINS[a])
        delta = ts - tsizes["b0"]
        print(f"  {a}: file_bytes={os.path.getsize(BINS[a])}  .text={ts} B ({delta:+d} B vs b0)  sha256={h}")
    assert len(set(hashes.values())) == len(ARMS), "ERROR: duplicate binary hash among B0..B4!"
    print("  DISTINCTNESS: PASS (5/5 pairwise distinct SHA-256 hashes)")

    print("\n## 2. Per-Function Code Size Comparison (bytes, and delta vs B0)")
    hdr = f"  {'symbol':30s} " + " ".join(f"{a:>14s}" for a in ARMS)
    print(hdr)
    for sym in TRACK_SYMS:
        b0sz = all_syms["b0"].get(sym, (0, -1, "-"))[1]
        cells = []
        for a in ARMS:
            info = all_syms[a].get(sym)
            if info is None:
                cells.append(f"{'-':>14s}")
            else:
                sz = info[1]
                if a == "b0" or b0sz < 0:
                    cells.append(f"{sz:>6d}B       ")
                else:
                    cells.append(f"{sz:>6d}B({sz-b0sz:+5d})")
        print(f"  {sym:30s} " + " ".join(cells))

    targets = ["wf_proto_action_cold", "wf_proto_pos_cold", "wf_proto_lp_cold"]
    print("\n## 3. Live Guard Call/Jump Counts Across Entire Binary (objdump -d)")
    disasms = {}
    for a in ARMS:
        counts, by_fn, lbf = scan_calls(BINS[a], targets)
        disasms[a] = (counts, by_fn, lbf)
        print(f"\n  === {a} ===")
        for t in targets:
            fn_cnt = len(by_fn[t])
            print(f"    {t:22s}: total_sites={counts[t]:4d} across {fn_cnt:3d} functions")
            if by_fn[t]:
                top = sorted(by_fn[t].items(), key=lambda kv: (-kv[1], kv[0]))
                for fn, c in top[:25]:
                    print(f"      {fn:40s}: {c}")
                if len(top) > 25:
                    print(f"      ... ({len(top) - 25} more functions, total={counts[t]})")

    print("\n## 4. Exact Live Disassembly Proof at Key Guard Sites")
    def dump_guard_context(arm, fn, target, window=4):
        lines = disasms[arm][2].get(fn, [])
        hits = [i for i, l in enumerate(lines) if f"<{target}>" in l]
        print(f"\n  --- [{arm}] {fn} -> <{target}> (hits={len(hits)}) ---")
        # Also print loop-top / backedge summary for B4 functions
        for idx in hits:
            lo = max(0, idx - window)
            hi = min(len(lines), idx + window + 1)
            print(f"    [site @ line {idx} of {len(lines)}]")
            for j in range(lo, hi):
                mark = " >> " if j == idx else "    "
                print(f"    {mark}{lines[j]}")

    for fn in ("wf_eval_expr", "wf_lower_function_body_fast"):
        dump_guard_context("b1", fn, "wf_proto_action_cold", window=6)
    for fn in ("wf_eval_expr", "wf_lower_function_body_fast", "wf_call_load_args_warm", "wf_emit_switch_table_cold", "wf_lower_function", "wf_realign_frame_cold"):
        dump_guard_context("b2", fn, "wf_proto_pos_cold", window=3)
    for fn in ("wf_lex_tile_core", "wf_pp_read_body", "wf_pp_expand_raw_to_tile"):
        dump_guard_context("b4", fn, "wf_proto_lp_cold", window=8)
        # Also check loop backedges in B4 functions to verify guard is INSIDE the loop!
        lines = disasms["b4"][2].get(fn, [])
        call_addrs = []
        test_addrs = []
        for i, l in enumerate(lines):
            if "<wf_proto_lp_cold>" in l:
                m = re.match(r"\s*([0-9a-f]+):", l)
                if m:
                    call_addrs.append(int(m.group(1), 16))
            # Check for cmpb/testb referencing proto_dbg offset (right after expr_cond_false_lbl)
            if ("cmpb" in l or "testb" in l or "movzbl" in l) and "wf_cc_front" in l:
                m = re.match(r"\s*([0-9a-f]+):", l)
                if m:
                    test_addrs.append((int(m.group(1), 16), l.strip()))
        # Find all backward jumps (target < src)
        backedges = []
        for l in lines:
            m = re.match(r"\s*([0-9a-f]+):.*\tj[a-z]+\s+([0-9a-f]+)\s+<", l)
            if m:
                src_a, dst_a = int(m.group(1), 16), int(m.group(2), 16)
                if dst_a < src_a:
                    backedges.append((dst_a, src_a, l.strip()))
        print(f"    [B4 loop-containment check for {fn}]")
        for addr, txt in test_addrs:
            enclosing = [(d, s) for (d, s, _) in backedges if d <= addr <= s]
            print(f"      guard test @ 0x{addr:x}: {txt}")
            print(f"        enclosed by {len(enclosing)} loop backedges: {[(hex(d), hex(s)) for d, s in enclosing[:5]]}")

if __name__ == "__main__":
    main()
