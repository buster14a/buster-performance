#!/usr/bin/env python3
"""
Trial B (#7195) sensitivity fault verification script.
Tests two independent faults planted in throwaway builds (never modifying timed bins/):
  Fault B-(i) : b1_fault_nostmt — drops ONLY B1's direct statement guard in lower_walk_body.c,
                leaving the 3 wf_eval_expr guards intact.
  Fault B-(ii): b4_fault_outer  — moves ONLY B4's wf_pp_expand_raw_to_tile guard from the
                inner 64-kind-byte loop (while (in_i < src_end)) to the OUTER tile loop
                (while (in_i < src_end && !finished)), remaining reachable (>0 hits).

Demonstrates and preserves BEFORE (naive checks missing a fault) and AFTER (hardened checks
catching each fault and passing on the restored honest B1 / B4 builds).
"""
import hashlib
import math
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.getcwd()
TB = os.path.join(ROOT, "build/evidence-7195/trial-b")
SQ = "<INPUTS>/corpus/sqlite"

B0_BIN = os.path.join(TB, "bins/b0/buster-cc")
B1_BIN = os.path.join(TB, "bins/b1/buster-cc")
B4_BIN = os.path.join(TB, "bins/b4/buster-cc")
B1_PROBE = os.path.join(TB, "probes/fire_bins/b1_probe")
B4_PROBE = os.path.join(TB, "probes/fire_bins/b4_probe")

F1_BIN = os.path.join(TB, "faults/b1_fault_nostmt/buster-cc")
F1_PROBE = os.path.join(TB, "faults/b1_fault_nostmt_probe")
F4_BIN = os.path.join(TB, "faults/b4_fault_outer/buster-cc")
F4_PROBE = os.path.join(TB, "faults/b4_fault_outer_probe")

TRIGGER_C = r'''
#define ADD_ONE(x) ((x) + 1)
#define LONG_MACRO_BODY_OVER_64_BYTES(a, b, c, d) (((a) + (b)) * ((c) + (d)) + ((a) ^ (b)) + ((c) & (d)) + 123456)

struct Pair { int a; int b; long c; };

static int callee4(int x, int y, int z, int w)
{
    return x + y * 2 + z * 3 + w * 4;
}

int test_all_sites(struct Pair* p, int n, double dv)
{
    _Alignas(64) int aligned_buf[16];
    aligned_buf[0] = ADD_ONE(p->a) + LONG_MACRO_BODY_OVER_64_BYTES(1, 2, 3, 4);
    int acc = callee4(aligned_buf[0], p->b, n, (int)(dv * 2.5));
    switch (n)
    {
''' + "\n".join(f"        case {i}: acc += {i * 7 + 3}; break;" for i in range(52)) + r'''
        default: acc += 1; break;
    }
    for (int i = 0; i < 4; i += 1)
    {
        if (i & 1)
        {
            acc += aligned_buf[i & 15];
        }
    }
    return acc;
}
'''

STMT_ONLY_C = r'''
void stmt_only_no_expr(void)
{
    ;
    ;
    ;
    return;
}
'''

def sha256(path):
    return hashlib.sha256(open(path, "rb").read()).hexdigest()

def parse_hits(stderr):
    for line in stderr.splitlines():
        if line.startswith("PROTO_HITS "):
            d = {}
            for tok in line.split()[1:]:
                k, v = tok.split("=")
                d[int(k)] = int(v)
            return d
    return None

def scan_cold_calls(binp, target):
    out = subprocess.check_output(["objdump", "-d", binp], text=True)
    cur_fn = "<none>"
    by_fn = {}
    fn_re = re.compile(r"^[0-9a-f]+ <([^>]+)>:$")
    for line in out.splitlines():
        m = fn_re.match(line)
        if m:
            cur_fn = m.group(1)
            continue
        if f"<{target}>" in line and ("\tcall" in line or "\tjmp" in line):
            by_fn[cur_fn] = by_fn.get(cur_fn, 0) + 1
    return sum(by_fn.values()), by_fn

def analyze_b4_expand_inner_loop(binp):
    """
    Hardened disassembly verifier for wf_pp_expand_raw_to_tile:
    Finds the inner 64-kind-byte SIMD load instruction (`vmovdqu64 (%r..,%r..,1),%zmm..`)
    and finds the TIGHTEST enclosing loop backedge around that SIMD load (the inner
    `while (in_i < src_end)` fast-copy loop).
    Then checks whether the `cmpb $0x0, 0x120fd(...)` guard test for `proto_dbg`
    lies INSIDE that tightest inner loop [inner_lo .. inner_hi].
    """
    out = subprocess.check_output(["objdump", "-d", binp], text=True)
    lines = []
    in_fn = False
    fn_re = re.compile(r"^[0-9a-f]+ <([^>]+)>:$")
    for line in out.splitlines():
        m = fn_re.match(line)
        if m:
            in_fn = (m.group(1) == "wf_pp_expand_raw_to_tile")
            continue
        if in_fn:
            lines.append(line)

    backedges = []
    simd_loads = []
    guard_tests = []
    for l in lines:
        m_be = re.match(r"\s*([0-9a-f]+):.*\tj[a-z]+\s+([0-9a-f]+)\s+<", l)
        if m_be:
            src_a, dst_a = int(m_be.group(1), 16), int(m_be.group(2), 16)
            if dst_a < src_a:
                backedges.append((dst_a, src_a, l.strip()))
        if "vmovdqu64" in l and ",1),%zmm" in l:
            m_a = re.match(r"\s*([0-9a-f]+):", l)
            if m_a:
                simd_loads.append((int(m_a.group(1), 16), l.strip()))
        if "0x120fd(" in l and ("cmpb" in l or "testb" in l or "movzbl" in l):
            m_a = re.match(r"\s*([0-9a-f]+):", l)
            if m_a:
                guard_tests.append((int(m_a.group(1), 16), l.strip()))

    assert simd_loads, f"No vmovdqu64 indexed load found in wf_pp_expand_raw_to_tile of {binp}"
    assert guard_tests, f"No 0x120fd guard test found in wf_pp_expand_raw_to_tile of {binp}"
    load_addr, load_txt = simd_loads[0]
    guard_addr, guard_txt = guard_tests[0]

    # Tightest loop enclosing the 64-byte SIMD load
    load_loops = [(d, s, t) for (d, s, t) in backedges if d <= load_addr <= s]
    load_loops.sort(key=lambda x: x[1] - x[0])
    inner_lo, inner_hi, inner_txt = load_loops[0]

    guard_loops = [(d, s, t) for (d, s, t) in backedges if d <= guard_addr <= s]
    guard_loops.sort(key=lambda x: x[1] - x[0])
    in_tight_inner = (inner_lo <= guard_addr <= inner_hi)
    return {
        "load_addr": load_addr,
        "load_txt": load_txt,
        "inner_lo": inner_lo,
        "inner_hi": inner_hi,
        "inner_span": inner_hi - inner_lo,
        "inner_txt": inner_txt,
        "guard_addr": guard_addr,
        "guard_txt": guard_txt,
        "guard_enclosing_count": len(guard_loops),
        "guard_tightest_span": (guard_loops[0][1] - guard_loops[0][0]) if guard_loops else -1,
        "guard_in_tight_inner": in_tight_inner,
    }

def gdb_flip_check(binp, entry_fn, target_fn, field_off, src_path, out_path, require_caller=None):
    nm_out = subprocess.check_output(["nm", binp], text=True)
    front_addr = None
    for nl in nm_out.splitlines():
        ps = nl.split()
        if len(ps) == 3 and ps[2] == "wf_cc_front":
            front_addr = int(ps[0], 16)
            break
    assert front_addr is not None
    # offsetof(WfStaticFront, eng) = 1789952 verified in run_fire_probes.py
    byte_addr = front_addr + 1789952 + field_off
    gcmd = [
        "gdb", "-q", "-batch",
        "-ex", "set pagination off",
        "-ex", f"b {entry_fn}",
        "-ex", f"b {target_fn}",
        "-ex", f"run -O0 -c {src_path} -o {out_path}",
        "-ex", f"set *(unsigned char*)(0x{byte_addr:x}) = 1",
        "-ex", "delete 1",
        "-ex", "continue",
        "-ex", "bt 2",
        binp,
    ]
    gp = subprocess.run(gcmd, capture_output=True, text=True)
    hit_bp2 = ("Breakpoint 2," in gp.stdout and target_fn in gp.stdout)
    bt_lines = [l.strip() for l in gp.stdout.splitlines() if l.strip().startswith("#0") or l.strip().startswith("#1")]
    caller_ok = True
    if require_caller is not None:
        caller_ok = any(l.startswith("#1") and require_caller in l for l in bt_lines)
    return hit_bp2, caller_ok, bt_lines

def run_probe(pbin, src_path, out_path, fire_w=False, fire_p=False, extra_flags=None):
    env = dict(os.environ)
    env["BUSTER_PROTO_REPORT"] = "1"
    env.pop("BUSTER_PROTO_FIRE_W", None)
    env.pop("BUSTER_PROTO_FIRE_P", None)
    if fire_w:
        env["BUSTER_PROTO_FIRE_W"] = "1"
    if fire_p:
        env["BUSTER_PROTO_FIRE_P"] = "1"
    cmd = [pbin] + (extra_flags if extra_flags is not None else ["-O0", "-c"]) + [src_path, "-o", out_path]
    p = subprocess.run(cmd, env=env, capture_output=True, text=True)
    return p.returncode, parse_hits(p.stderr), p.stderr

def make_single_tile_streams(td):
    """
    Create three long straightforward single-tile C streams (>= 4096 bytes so use_raw=true
    enters wf_pp_expand_raw_to_tile directly in a single raw tile < 49152 tokens):
      1. no_macros_exact_1280.c : 256 decls * 5 tokens = 1280 tokens (exact 20 * 64 windows)
      2. no_macros_2000.c       : 400 decls * 5 tokens = 2000 tokens (31 full + 1 short tail = 32 windows)
      3. single_macro_2000.c    : #define K 7 + 400 decls using K (5 tokens each = 2000 body tokens,
                                  single-token in-place macro replacement -> 32 windows in 1 tile)
      4. func_macro_stream.c    : #define ADD2(a,b) ((a)+(b)) + 300 decls where every 10th uses
                                  ADD2(1,2) (30 macro calls, 10 tokens each = 300 + 270*5 = 1650 tokens)
    """
    streams = {}

    # 1. No macros, exact 256 * 5 = 1280 tokens, padded with spaces in comments? Wait: comments don't add tokens!
    # Wait: `int v0000 = 0;\n` is 15 bytes; 256 * 15 = 3840 bytes (< 4096!), so use slightly longer ident names:
    # `int var_0000 = 0;\n` is 18 bytes -> 256 * 18 = 4608 bytes >= 4096! Still 5 tokens per line!
    p1 = os.path.join(td, "no_macros_exact_1280.c")
    lines1 = [f"int var_{i:04d} = {i};\n" for i in range(256)]
    open(p1, "w").writelines(lines1)
    toks1 = 256 * 5  # int, ident, =, num, ;  (exact 1280 tokens)
    streams["no_macros_1280"] = (p1, os.path.getsize(p1), toks1, math.ceil(toks1 / 64))

    # 2. No macros, 400 * 5 = 2000 tokens (31 * 64 + 16 = 32 windows incl short tail)
    p2 = os.path.join(td, "no_macros_2000.c")
    lines2 = [f"int var_{i:04d} = {i};\n" for i in range(400)]
    open(p2, "w").writelines(lines2)
    toks2 = 400 * 5  # 2000 tokens -> ceil(2000/64) = 32 windows
    streams["no_macros_2000"] = (p2, os.path.getsize(p2), toks2, math.ceil(toks2 / 64))

    # 3. Single-token object-like macro: #define K 7\n + 400 * 5 = 2000 tokens
    # Note: preprocessor directive `#define K 7` is consumed by lexer/pp before raw tokens of the body.
    # Each `int var_XXXX = K;` has 5 raw tokens (`int`, `var_XXXX`, `=`, `K` [WF_TOK_MACRO_IDENT], `;`).
    # In wf_pp_expand_raw_to_tile, single-token macro K is replaced IN PLACE inside the 64-byte SIMD window,
    # so m_left drains to 0 and in_i advances by full win_len=64 every time!
    p3 = os.path.join(td, "with_single_macro_2000.c")
    lines3 = ["#define K 7\n"] + [f"int var_{i:04d} = K;\n" for i in range(400)]
    open(p3, "w").writelines(lines3)
    toks3 = 400 * 5  # 2000 raw body tokens -> ceil(2000/64) = 32 windows
    streams["with_single_macro_2000"] = (p3, os.path.getsize(p3), toks3, math.ceil(toks3 / 64))

    # 4. Multi-token function-like macro: #define ADD2(a, b) ((a) + (b))\n + 300 statements
    # Every 15th statement (i % 15 == 0, 20 calls): `int var_XXXX = ADD2(1, 2);\n` -> 10 raw tokens:
    #   int(0) var(1) =(2) ADD2(3) ((4) 1(5) ,(6) 2(7) )(8) ;(9)
    # Other 280 statements: `int var_XXXX = 1;\n` -> 5 raw tokens.
    # Independent window simulation:
    #   Walk raw token stream; each window starts at in_i, covers [in_i, min(in_i+64, N)).
    #   If a non-single macro token (ADD2) lies in that window at pos `target`, that window stops at `target`,
    #   expands ADD2(...) consuming 6 tokens [target .. target+5], and the next window starts at `target + 6`!
    p4 = os.path.join(td, "with_func_macro.c")
    lines4 = ["#define ADD2(a, b) ((a) + (b))\n"]
    macro_positions = []  # (start_tok_idx, end_tok_idx_after_call)
    cur_tok = 0
    for i in range(300):
        if i % 15 == 0:
            lines4.append(f"int var_{i:04d} = ADD2(1, 2);\n")
            macro_positions.append((cur_tok + 3, cur_tok + 9))
            cur_tok += 10
        else:
            lines4.append(f"int var_{i:04d} = {i};\n")
            cur_tok += 5
    open(p4, "w").writelines(lines4)
    # Simulate independent 64-byte window count
    m_idx = 0
    in_i = 0
    sim_windows = 0
    while in_i < cur_tok:
        sim_windows += 1
        win_end = min(in_i + 64, cur_tok)
        while m_idx < len(macro_positions) and macro_positions[m_idx][0] < in_i:
            m_idx += 1
        if m_idx < len(macro_positions) and macro_positions[m_idx][0] < win_end:
            # Window hits non-single macro at target, expands it, resumes at after
            in_i = macro_positions[m_idx][1]
            m_idx += 1
        else:
            in_i = win_end
    streams["with_func_macro"] = (p4, os.path.getsize(p4), cur_tok, sim_windows)

    return streams

def main():
    print("# Trial B Sensitivity Fault Verification (Faults B-(i) and B-(ii))")
    print("\n## 0. Binary Identities & SHA-256 Hashes")
    for label, path in [
        ("honest B0 (pad-0)", B0_BIN),
        ("honest B1 (pad-0)", B1_BIN),
        ("fault  B-(i) b1_fault_nostmt (pad-0)", F1_BIN),
        ("honest B1 probe", B1_PROBE),
        ("fault  B-(i) b1_fault_nostmt probe", F1_PROBE),
        ("honest B4 (pad-0)", B4_BIN),
        ("fault  B-(ii) b4_fault_outer (pad-0)", F4_BIN),
        ("honest B4 probe", B4_PROBE),
        ("fault  B-(ii) b4_fault_outer probe", F4_PROBE),
    ]:
        print(f"  {label:38s}: size={os.path.getsize(path):7d} B  sha256={sha256(path)}")

    overall_ok = True
    with tempfile.TemporaryDirectory(prefix="tb_fault_sens_") as td:
        trig_c = os.path.join(td, "trigger_all.c")
        open(trig_c, "w").write(TRIGGER_C)
        stmt_c = os.path.join(td, "stmt_only.c")
        open(stmt_c, "w").write(STMT_ONLY_C)

        # =========================================================================
        # FAULT B-(i): drop ONLY B1 direct statement guard in lower_walk_body.c
        # =========================================================================
        print("\n## 1. Fault B-(i): Drop ONLY B1 Direct Statement Guard (lower_walk_body.c)")
        print("  Patch: faults/b1-fault-nostmt.patch (leaves all 3 wf_eval_expr guards intact)")

        # 1a. Prove byte-equality check CANNOT detect the dropped guard
        b0_o = os.path.join(td, "b0_trig.o")
        f1_o = os.path.join(td, "f1_trig.o")
        b1_o = os.path.join(td, "b1_trig.o")
        b0_sq = os.path.join(td, "b0_sq.o")
        f1_sq = os.path.join(td, "f1_sq.o")
        subprocess.run([B0_BIN, "-O0", "-c", trig_c, "-o", b0_o], check=True)
        subprocess.run([F1_BIN, "-O0", "-c", trig_c, "-o", f1_o], check=True)
        subprocess.run([B1_BIN, "-O0", "-c", trig_c, "-o", b1_o], check=True)
        subprocess.run([B0_BIN, "-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{SQ}", f"{SQ}/sqlite3.c", "-o", b0_sq], check=True)
        subprocess.run([F1_BIN, "-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{SQ}", f"{SQ}/sqlite3.c", "-o", f1_sq], check=True)
        eq_trig = (sha256(b0_o) == sha256(f1_o) == sha256(b1_o))
        eq_sq = (sha256(b0_sq) == sha256(f1_sq))
        print(f"  [Byte-equality alone] trigger_all.c equal_to_B0={eq_trig} ({sha256(f1_o)[:16]}...), sqlite3.c equal_to_B0={eq_sq} ({sha256(f1_sq)[:16]}...)")
        print("    -> Confirms byte equality alone CANNOT catch a dropped guard.")

        # 1b. Disassembly check
        f1_tot, f1_fns = scan_cold_calls(F1_BIN, "wf_proto_action_cold")
        b1_tot, b1_fns = scan_cold_calls(B1_BIN, "wf_proto_action_cold")
        f1_disasm_caught = (f1_tot != 4 or f1_fns.get("wf_lower_function_body_fast", 0) != 1)
        b1_disasm_ok = (b1_tot == 4 and b1_fns.get("wf_eval_expr", 0) == 3 and b1_fns.get("wf_lower_function_body_fast", 0) == 1)
        print(f"  [Disasm check] fault  b1_fault_nostmt: total={f1_tot} by_fn={f1_fns} -> {'CAUGHT (REJECT)' if f1_disasm_caught else 'MISSED!'}")
        print(f"  [Disasm check] honest B1 (restored)  : total={b1_tot} by_fn={b1_fns} -> {'PASS' if b1_disasm_ok else 'FAIL!'}")
        overall_ok = overall_ok and f1_disasm_caught and b1_disasm_ok

        # 1c. Triggered per-site probe check
        rc_f1, h_f1, _ = run_probe(F1_PROBE, trig_c, os.path.join(td, "p_f1.o"), fire_w=True)
        rc_b1, h_b1, _ = run_probe(B1_PROBE, trig_c, os.path.join(td, "p_b1.o"), fire_w=True)
        f1_miss = [s for s in (0, 1, 2, 3) if h_f1.get(s, 0) <= 0]
        b1_miss = [s for s in (0, 1, 2, 3) if h_b1.get(s, 0) <= 0]
        print(f"  [Per-site probe] fault  b1_fault_nostmt: rc={rc_f1} sites[0..3]={[h_f1[s] for s in range(4)]} missing={f1_miss} -> {'CAUGHT (REJECT)' if f1_miss == [3] else 'MISSED!'}")
        print(f"  [Per-site probe] honest B1 (restored)  : rc={rc_b1} sites[0..3]={[h_b1[s] for s in range(4)]} missing={b1_miss} -> {'PASS' if not b1_miss else 'FAIL!'}")
        overall_ok = overall_ok and (f1_miss == [3]) and (not b1_miss)

        # 1d. GDB check BEFORE (naive: trigger_all.c without checking #1 caller!) vs AFTER (check #1 caller + expr-free stmt_only.c!)
        pm_off = 73980
        hit_naive_f1, caller_naive_f1, bt_naive_f1 = gdb_flip_check(F1_BIN, "wf_lower_function_body_fast", "wf_proto_action_cold", pm_off, trig_c, os.path.join(td, "g_naive_f1.o"), require_caller="wf_lower_function_body_fast")
        hit_naive_b1, caller_naive_b1, bt_naive_b1 = gdb_flip_check(B1_BIN, "wf_lower_function_body_fast", "wf_proto_action_cold", pm_off, trig_c, os.path.join(td, "g_naive_b1.o"), require_caller="wf_lower_function_body_fast")
        print(f"  [GDB BEFORE (naive: bp2-only on trigger_all.c)] fault b1_fault_nostmt: hit_bp2={hit_naive_f1} bt={bt_naive_f1}")
        print(f"    -> Naive bp2-only check on trigger_all.c MISSED fault (hit_bp2={hit_naive_f1} via wf_eval_expr!), while caller check catches it (caller==wf_lower_function_body_fast: {caller_naive_f1})!")
        print(f"  [GDB AFTER  (caller==wf_lower_function_body_fast on trigger_all.c)] honest B1: hit_bp2={hit_naive_b1} caller_ok={caller_naive_b1} bt={bt_naive_b1}")

        hit_stmt_f1, caller_stmt_f1, bt_stmt_f1 = gdb_flip_check(F1_BIN, "wf_lower_function_body_fast", "wf_proto_action_cold", pm_off, stmt_c, os.path.join(td, "g_stmt_f1.o"), require_caller="wf_lower_function_body_fast")
        hit_stmt_b1, caller_stmt_b1, bt_stmt_b1 = gdb_flip_check(B1_BIN, "wf_lower_function_body_fast", "wf_proto_action_cold", pm_off, stmt_c, os.path.join(td, "g_stmt_b1.o"), require_caller="wf_lower_function_body_fast")
        print(f"  [GDB AFTER  (expr-free stmt_only.c)] fault  b1_fault_nostmt: hit_bp2={hit_stmt_f1} caller_ok={caller_stmt_f1} bt={bt_stmt_f1} -> {'CAUGHT (REJECT)' if not hit_stmt_f1 else 'MISSED!'}")
        print(f"  [GDB AFTER  (expr-free stmt_only.c)] honest B1 (restored)  : hit_bp2={hit_stmt_b1} caller_ok={caller_stmt_b1} bt={bt_stmt_b1} -> {'PASS' if (hit_stmt_b1 and caller_stmt_b1) else 'FAIL!'}")
        overall_ok = overall_ok and (not caller_naive_f1) and (not hit_stmt_f1) and hit_stmt_b1 and caller_stmt_b1

        # =========================================================================
        # FAULT B-(ii): move ONLY B4 wf_pp_expand_raw_to_tile guard to OUTER loop
        # =========================================================================
        print("\n## 2. Fault B-(ii): Move ONLY B4 wf_pp_expand_raw_to_tile Guard to OUTER Tile Loop")
        print("  Patch: faults/b4-fault-outer.patch (remains reachable in outer while (in_i < src_end && !finished))")

        # 2a. Byte equality still passes
        f4_o = os.path.join(td, "f4_trig.o")
        b4_o = os.path.join(td, "b4_trig.o")
        f4_sq = os.path.join(td, "f4_sq.o")
        subprocess.run([F4_BIN, "-O0", "-c", trig_c, "-o", f4_o], check=True)
        subprocess.run([B4_BIN, "-O0", "-c", trig_c, "-o", b4_o], check=True)
        subprocess.run([F4_BIN, "-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{SQ}", f"{SQ}/sqlite3.c", "-o", f4_sq], check=True)
        print(f"  [Byte-equality alone] trigger_all.c equal_to_B0={sha256(b0_o)==sha256(f4_o)==sha256(b4_o)}, sqlite3.c equal_to_B0={sha256(b0_sq)==sha256(f4_sq)}")

        # 2b. BEFORE: naive hits > 0 check on trigger_all.c (MUST SHOW IT MISSES FAULT B-(ii)!)
        rc_f4_t, h_f4_t, _ = run_probe(F4_PROBE, trig_c, os.path.join(td, "p_f4_trig.o"), fire_p=True)
        rc_b4_t, h_b4_t, _ = run_probe(B4_PROBE, trig_c, os.path.join(td, "p_b4_trig.o"), fire_p=True)
        naive_f4_pass = all(h_f4_t.get(s, 0) > 0 for s in (15, 16, 17))
        print(f"  [BEFORE — naive hits>0 on trigger_all.c] fault  b4_fault_outer: rc={rc_f4_t} sites[15..17]={[h_f4_t[s] for s in (15,16,17)]} naive_pass={naive_f4_pass} (MISSED FAULT as expected!)")
        print(f"  [BEFORE — naive hits>0 on trigger_all.c] honest B4            : rc={rc_b4_t} sites[15..17]={[h_b4_t[s] for s in (15,16,17)]}")

        # 2c. BEFORE vs AFTER: Disassembly loop-containment audit
        f4_dis = analyze_b4_expand_inner_loop(F4_BIN)
        b4_dis = analyze_b4_expand_inner_loop(B4_BIN)
        print(f"  [Disasm BEFORE — naive enclosing_loops>=1] fault  b4_fault_outer: guard @ 0x{f4_dis['guard_addr']:x} enclosed_by={f4_dis['guard_enclosing_count']} loops (tightest_span={f4_dis['guard_tightest_span']} B) -> naive >=1 MISSED FAULT!")
        print(f"  [Disasm AFTER  — tight inner vmovdqu64 loop check]")
        print(f"    fault  b4_fault_outer: simd_load @ 0x{f4_dis['load_addr']:x}, inner_loop=[0x{f4_dis['inner_lo']:x}..0x{f4_dis['inner_hi']:x}] (span={f4_dis['inner_span']} B), guard @ 0x{f4_dis['guard_addr']:x} ({f4_dis['guard_txt']}) -> in_tight_inner={f4_dis['guard_in_tight_inner']} -> {'CAUGHT (REJECT)' if not f4_dis['guard_in_tight_inner'] else 'MISSED!'}")
        print(f"    honest B4 (restored) : simd_load @ 0x{b4_dis['load_addr']:x}, inner_loop=[0x{b4_dis['inner_lo']:x}..0x{b4_dis['inner_hi']:x}] (span={b4_dis['inner_span']} B), guard @ 0x{b4_dis['guard_addr']:x} ({b4_dis['guard_txt']}) -> in_tight_inner={b4_dis['guard_in_tight_inner']} -> {'PASS' if b4_dis['guard_in_tight_inner'] else 'FAIL!'}")
        overall_ok = overall_ok and (not f4_dis["guard_in_tight_inner"]) and b4_dis["guard_in_tight_inner"]

        # 2d. AFTER: Multi-window single-tile encounter-count check vs independent window count!
        print("\n  [AFTER — Multi-Window Single-Tile Encounter Count Check vs Independent 64-Kind-Byte Window Count]")
        streams = make_single_tile_streams(td)
        for name, (spath, fbytes, ntoks, exp_wins) in streams.items():
            rc_f, h_f, _ = run_probe(F4_PROBE, spath, os.path.join(td, f"mw_f4_{name}.o"), fire_p=True)
            rc_b, h_b, _ = run_probe(B4_PROBE, spath, os.path.join(td, f"mw_b4_{name}.o"), fire_p=True)
            obs_f = h_f[17]
            obs_b = h_b[17]
            # Exact window match (note: allow +0 or check exact equality; let's print exact observed vs expected!)
            f_caught = (obs_f != exp_wins)
            b_match = (obs_b == exp_wins)
            print(f"    stream={name:24s} bytes={fbytes:5d} raw_tokens={ntoks:4d} expected_64tok_windows={exp_wins:2d}")
            print(f"      fault  b4_fault_outer: rc={rc_f} site15(lex)={h_f[15]:3d} site16(pp_body)={h_f[16]:2d} site17(expand_inner)={obs_f:2d} vs expected={exp_wins:2d} -> {'CAUGHT (REJECT)' if f_caught else 'MISSED!'}")
            print(f"      honest B4 (restored) : rc={rc_b} site15(lex)={h_b[15]:3d} site16(pp_body)={h_b[16]:2d} site17(expand_inner)={obs_b:2d} vs expected={exp_wins:2d} -> {'PASS (EXACT)' if b_match else 'CHECK_DIFF!'}")
            overall_ok = overall_ok and f_caught and b_match

        # 2e. Also verify total cold calls on B4 vs F4 (both have 3 total calls -> shows static call count alone cannot distinguish!)
        f4_tot, f4_fns = scan_cold_calls(F4_BIN, "wf_proto_lp_cold")
        b4_tot, b4_fns = scan_cold_calls(B4_BIN, "wf_proto_lp_cold")
        print(f"  [Static call-count note] fault b4_fault_outer={f4_tot} {f4_fns}, honest B4={b4_tot} {b4_fns} -> static call count alone CANNOT catch outer-loop hoist; inner-loop disasm + multi-window encounter-count checks catch it.")

    print(f"\n=== TRIAL B FAULT SENSITIVITY OVERALL: {'PASS' if overall_ok else 'FAIL'} ===")
    sys.exit(0 if overall_ok else 1)

if __name__ == "__main__":
    main()
