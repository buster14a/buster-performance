#!/usr/bin/env python3
"""
Trial D (#7195) single-statement-walk structural & non-timed GDB execution verifier.

Inspects ANY candidate buster-opt binary using ONLY that binary's own symbol table
and disassembly (no hardcoded PCs). Rejects split-loop binaries (such as unmodified D0),
wrapper-only dispatchers, cloned loops, mode branches inside cold helpers, or modes
that fail to execute the shared loop header, unified switch jump, and back-edge.

Exit codes:
  0: both structural AND GDB execution proofs PASS
  1: candidate REJECTED (explicit structural and/or runtime rejection reasons printed)
  2: invocation/tool error
"""
import argparse
import os
import re
import subprocess
import sys
import tempfile

PROBE_C = r"""
int dispatch_probe(int a, int b)
{
    int x = 0;
    if (a > 0)
        x = a + 1;
    else
        x = b + 2;
    for (int i = 0; i < 3; i++)
    {
        x += i;
    }
    ;
    ((void)(0));
    return x;
}
"""


def run_cmd(cmd, cwd=None):
    return subprocess.run(cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)


def parse_nm_symbols(binary):
    p = run_cmd(["nm", "-S", binary])
    if p.returncode != 0:
        raise RuntimeError(f"nm -S failed: {p.stderr}")
    syms = {}
    for line in p.stdout.splitlines():
        parts = line.split()
        if len(parts) == 4:
            addr, size, stype, name = parts
            syms[name] = (int(addr, 16), int(size, 16), stype)
        elif len(parts) == 3 and parts[1] != "U":
            addr, stype, name = parts
            syms[name] = (int(addr, 16), 0, stype)
    return syms


def disasm_fn(binary, fn_name):
    p = run_cmd(["objdump", "-d", "--no-show-raw-insn", f"--disassemble={fn_name}", binary])
    if p.returncode != 0:
        return []
    insns = []
    in_fn = False
    for line in p.stdout.splitlines():
        m_hdr = re.match(r"^[0-9a-f]+ <([^>]+)>:", line)
        if m_hdr:
            in_fn = (m_hdr.group(1) == fn_name)
            continue
        if in_fn:
            m = re.match(r"^\s*([0-9a-f]+):\s+(.*)$", line)
            if m:
                insns.append((int(m.group(1), 16), m.group(2).strip()))
    return insns


def structural_check(binary, syms):
    reasons = []
    info = {}

    has_base = "wf_lower_function_body_base" in syms
    has_sink = "wf_sink_walk_body" in syms
    has_fast = "wf_lower_function_body_fast" in syms

    info["has_wf_lower_function_body_base"] = has_base
    info["has_wf_sink_walk_body"] = has_sink
    info["has_wf_lower_function_body_fast"] = has_fast

    if has_base:
        addr, sz, _ = syms["wf_lower_function_body_base"]
        reasons.append(f"split_walker_present:wf_lower_function_body_base(0x{addr:x},{sz}B)")
    if has_sink:
        addr, sz, _ = syms["wf_sink_walk_body"]
        reasons.append(f"split_walker_present:wf_sink_walk_body(0x{addr:x},{sz}B)")
    if not has_fast:
        reasons.append("missing_symbol:wf_lower_function_body_fast")
        return False, reasons, info

    fast_addr, fast_sz, _ = syms["wf_lower_function_body_fast"]
    info["entry_pc"] = fast_addr
    info["fast_size"] = fast_sz
    if fast_sz < 512:
        reasons.append(f"thin_wrapper_not_shared_walk:wf_lower_function_body_fast_size={fast_sz}B")

    insns = disasm_fn(binary, "wf_lower_function_body_fast")
    if not insns:
        reasons.append("empty_disassembly:wf_lower_function_body_fast")
        return False, reasons, info

    # Check if wf_lower_function_body_fast delegates to split walkers
    for pc, text in insns:
        if "wf_lower_function_body_base" in text or "wf_sink_walk_body" in text:
            reasons.append(f"delegates_to_split_walker@0x{pc:x}:{text}")

    # Find indirect switch jumps (`jmp *...`) and classify unified mode+token switch vs inner return switch
    switch_jmps = []
    unified_sw = []
    return_sw = []
    for idx, (pc, text) in enumerate(insns):
        if re.match(r"^jmp\s+\*", text):
            window = insns[max(0, idx - 12):idx]
            win_txt = " ; ".join(t for _, t in window)
            if "0x13730(" in win_txt and re.search(r"shl\s+\$0x8", win_txt):
                unified_sw.append((pc, text, idx))
            elif "cmp    $0x15" in win_txt or "cmp $0x15" in win_txt:
                return_sw.append((pc, text, idx))
            else:
                switch_jmps.append((pc, text, idx))

    info["unified_switch_count"] = len(unified_sw)
    info["inner_return_switch_count"] = len(return_sw)
    info["other_indirect_jmp_count"] = len(switch_jmps)

    if len(unified_sw) != 1:
        reasons.append(f"expected_1_unified_mode_token_switch_got_{len(unified_sw)}")
    if len(switch_jmps) != 0:
        reasons.append(f"unexpected_extra_indirect_jmps:{[hex(x[0]) for x in switch_jmps]}")

    # Locate outer loop header and outer loop back-edges:
    # A backward conditional jump whose target precedes the unified switch and has cmpb $0x0,(%reg)
    # (the *refused_ptr == 0u check).
    if len(unified_sw) == 1:
        sw_pc, sw_text, sw_idx = unified_sw[0]
        info["switch_jmp_pc"] = sw_pc
        # Find the switch index register (`jmp *disp(,%reg,8)`)
        m_reg = re.search(r"\(,%([a-z0-9]+),8\)", sw_text)
        info["switch_reg"] = m_reg.group(1) if m_reg else "rax"

        # Find backward jumps to addresses < sw_pc within the loop header window,
        # excluding unconditional cold-stub return jumps immediately after `call <wf_flush_mops_cold>`.
        backedges = []
        cold_returns = []
        for idx, (pc, text) in enumerate(insns):
            m_br = re.match(r"^(j[a-z]+)\s+([0-9a-f]+)\b", text)
            if m_br:
                mnem = m_br.group(1)
                tgt = int(m_br.group(2), 16)
                if tgt < sw_pc and pc > sw_pc and (sw_pc - tgt) <= 0x80:
                    prev_win = " ; ".join(t for _, t in insns[max(0, idx - 3):idx])
                    if mnem == "jmp" and "wf_flush_mops_cold" in prev_win:
                        cold_returns.append((hex(pc), hex(tgt), text))
                    else:
                        backedges.append((pc, tgt, text))
        info["cold_flush_returns"] = cold_returns
        info["outer_backedges"] = [(hex(p), hex(t), tx) for p, t, tx in backedges]
        unique_hdrs = sorted({t for _, t, _ in backedges})
        if len(unique_hdrs) != 1 or len(backedges) != 1:
            reasons.append(f"expected_1_outer_loop_backedge_got_{len(backedges)}_hdrs_{[hex(h) for h in unique_hdrs]}")
        else:
            hdr_pc = unique_hdrs[0]
            be_pc = backedges[0][0]
            info["loop_hdr_pc"] = hdr_pc
            info["backedge_pc"] = be_pc

            # Verify ZERO wf_place_begin (0x799a0 -> 0x7999c) between loop_hdr_pc and sw_pc
            hdr_slice = [(p, t) for p, t in insns if hdr_pc <= p < sw_pc]
            place_in_hdr = [(hex(p), t) for p, t in hdr_slice if "0x799a0(" in t or "0x7999c(" in t]
            info["place_begin_in_loop_header"] = place_in_hdr
            if place_in_hdr:
                reasons.append(f"wf_place_begin_in_shared_loop_header:{place_in_hdr}")

    # Verify ZERO mode checks inside all 4 cold helpers (if present)
    helper_names = [
        "wf_walk_stmt_other_direct_warm",
        "wf_walk_stmt_other_ir_warm",
        "wf_walk_close_single_direct_warm",
        "wf_walk_close_single_ir_warm",
    ]
    # Also reject old D1 combined helpers if present
    for old_h in ("wf_walk_stmt_other_warm", "wf_walk_close_single_warm"):
        if old_h in syms:
            reasons.append(f"combined_mode_branch_helper_present:{old_h}")

    helper_checks = {}
    for hname in helper_names:
        if hname not in syms:
            reasons.append(f"missing_preselected_helper:{hname}")
            continue
        h_insns = disasm_fn(binary, hname)
        mode_hits = []
        vzu_hits = []
        for pc, text in h_insns:
            if "0x13730(" in text or "0x13728(" in text or "0x260(" in text:
                mode_hits.append((hex(pc), text))
            if re.search(r"\btest\s+%rsi,%rsi\b|\bcmpq?\s+\$0x0,%rsi\b", text):
                mode_hits.append((hex(pc), text))
            if text.startswith("vzeroupper"):
                vzu_hits.append((hex(pc), text))
        helper_checks[hname] = {
            "addr": hex(syms[hname][0]),
            "size": syms[hname][1],
            "mode_hits": mode_hits,
            "vzeroupper_hits": vzu_hits,
        }
        if mode_hits:
            reasons.append(f"mode_branch_inside_helper:{hname}:{mode_hits}")
        if vzu_hits:
            reasons.append(f"vzeroupper_inside_helper:{hname}:{vzu_hits}")
    info["helpers"] = helper_checks

    # Check vzeroupper inside wf_lower_function_body_fast
    fast_vzu = [hex(pc) for pc, text in insns if text.startswith("vzeroupper")]
    if fast_vzu:
        reasons.append(f"vzeroupper_in_shared_walk:{fast_vzu}")

    return len(reasons) == 0, reasons, info


def gdb_trace_mode(binary, syms, struct_info, src_path, obj_path, opt_flag, mode_label):
    if os.path.exists(obj_path):
        os.unlink(obj_path)

    # Breakpoints dynamically derived from candidate binary's OWN symbols & discovered PCs
    bp_spec = {}
    for sym in (
        "wf_lower_function_body_fast",
        "wf_lower_function_body_base",
        "wf_sink_walk_body",
        "wf_walk_stmt_other_direct_warm",
        "wf_walk_stmt_other_ir_warm",
        "wf_walk_close_single_direct_warm",
        "wf_walk_close_single_ir_warm",
        "wf_walk_stmt_other_warm",
        "wf_walk_close_single_warm",
        "wf_sink_stmt_expr_warm",
    ):
        if sym in syms:
            bp_spec[sym] = syms[sym][0]

    loop_hdr_pc = struct_info.get("loop_hdr_pc")
    switch_jmp_pc = struct_info.get("switch_jmp_pc")
    backedge_pc = struct_info.get("backedge_pc")
    switch_reg = struct_info.get("switch_reg", "rax")

    py_script = f"""
import gdb

counts = {{
    "wf_lower_function_body_fast": 0,
    "wf_lower_function_body_base": 0,
    "wf_sink_walk_body": 0,
    "loop_hdr": 0,
    "sw_dir": 0,
    "sw_ir": 0,
    "backedge": 0,
    "other_direct": 0,
    "other_ir": 0,
    "close_direct": 0,
    "close_ir": 0,
    "other_combined": 0,
    "close_combined": 0,
    "ir_expr": 0,
}}

class CounterBP(gdb.Breakpoint):
    def __init__(self, spec, key):
        super().__init__(spec, gdb.BP_BREAKPOINT, internal=True)
        self.key = key
        self.silent = True
    def stop(self):
        counts[self.key] += 1
        return False

class SwitchBP(gdb.Breakpoint):
    def __init__(self, spec, reg):
        super().__init__(spec, gdb.BP_BREAKPOINT, internal=True)
        self.reg = reg
        self.silent = True
    def stop(self):
        # dispatch_key - 1 is in switch_reg (0..254 => direct, 255..510 => IR)
        val = int(gdb.parse_and_eval("$" + self.reg)) & 0xffffffff
        if val >= 255:
            counts["sw_ir"] += 1
        else:
            counts["sw_dir"] += 1
        return False

bp_map = {bp_spec!r}
key_map = {{
    "wf_lower_function_body_fast": "wf_lower_function_body_fast",
    "wf_lower_function_body_base": "wf_lower_function_body_base",
    "wf_sink_walk_body": "wf_sink_walk_body",
    "wf_walk_stmt_other_direct_warm": "other_direct",
    "wf_walk_stmt_other_ir_warm": "other_ir",
    "wf_walk_close_single_direct_warm": "close_direct",
    "wf_walk_close_single_ir_warm": "close_ir",
    "wf_walk_stmt_other_warm": "other_combined",
    "wf_walk_close_single_warm": "close_combined",
    "wf_sink_stmt_expr_warm": "ir_expr",
}}
bps = []
for sym, addr in bp_map.items():
    bps.append(CounterBP(f"*0x{{addr:x}}", key_map[sym]))

if {loop_hdr_pc!r} is not None:
    bps.append(CounterBP("*0x{loop_hdr_pc or 0:x}", "loop_hdr"))
if {switch_jmp_pc!r} is not None:
    bps.append(SwitchBP("*0x{switch_jmp_pc or 0:x}", {switch_reg!r}))
if {backedge_pc!r} is not None:
    bps.append(CounterBP("*0x{backedge_pc or 0:x}", "backedge"))

gdb.execute("run")
parts = " ".join(f"{{k}}={{v}}" for k, v in counts.items())
print("GDB_RESULT mode={mode_label} " + parts)
"""
    with tempfile.NamedTemporaryFile("w", suffix=".py", delete=False) as tf:
        tf.write(py_script)
        py_path = tf.name

    try:
        extra = ["--opt-list", "--opt-verify"] if opt_flag == "-O2" else []
        gdb_cmd = [
            "gdb", "-q", "-batch",
            "-ex", "set pagination off",
            "-ex", "set confirm off",
            "-ex", f"source {py_path}",
            "--args", binary, opt_flag, *extra, "-c", src_path, "-o", obj_path,
        ]
        p = run_cmd(gdb_cmd)
    finally:
        os.unlink(py_path)

    counts = {}
    for line in p.stdout.splitlines():
        if line.startswith("GDB_RESULT "):
            for tok in line.split()[2:]:
                k, v = tok.split("=", 1)
                counts[k] = int(v)
    obj_ok = os.path.isfile(obj_path) and os.path.getsize(obj_path) > 0
    return p.returncode, obj_ok, counts, p.stdout, p.stderr


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("binary", help="Path to candidate buster-opt executable")
    ap.add_argument("--probe-out", default="", help="Optional temp dir for probe files")
    args = ap.parse_args()

    binary = os.path.abspath(args.binary)
    if not os.path.isfile(binary):
        print(f"ERROR: missing binary {binary}", file=sys.stderr)
        sys.exit(2)

    syms = parse_nm_symbols(binary)
    struct_ok, struct_reasons, struct_info = structural_check(binary, syms)

    work = args.probe_out if args.probe_out else tempfile.mkdtemp(prefix="verify_single_walk_")
    os.makedirs(work, exist_ok=True)
    src_path = os.path.join(work, "dispatch_probe.c")
    with open(src_path, "w", encoding="utf-8") as f:
        f.write(PROBE_C)

    o0_path = os.path.join(work, "probe_o0.o")
    o2_path = os.path.join(work, "probe_o2.o")
    rc0, ok0, c0, out0, err0 = gdb_trace_mode(binary, syms, struct_info, src_path, o0_path, "-O0", "O0_direct")
    rc2, ok2, c2, out2, err2 = gdb_trace_mode(binary, syms, struct_info, src_path, o2_path, "-O2", "O2_ir")

    opt_verified = ("dispatch_probe optimized verified" in out2) or ("dispatch_probe optimized verified" in err2)
    exec_reasons = []
    if rc0 != 0 or not ok0:
        exec_reasons.append(f"o0_compile_failed:rc={rc0},obj={ok0}")
    if rc2 != 0 or not ok2:
        exec_reasons.append(f"o2_compile_failed:rc={rc2},obj={ok2}")
    if not opt_verified:
        exec_reasons.append("o2_did_not_optimize_and_verify_dispatch_probe")

    if c0.get("wf_lower_function_body_base", 0) > 0:
        exec_reasons.append(f"o0_executed_separate_direct_walker:wf_lower_function_body_base={c0['wf_lower_function_body_base']}")
    if c2.get("wf_sink_walk_body", 0) > 0:
        exec_reasons.append(f"o2_executed_separate_ir_walker:wf_sink_walk_body={c2['wf_sink_walk_body']}")
    if c0.get("wf_lower_function_body_base", 0) > 0 and c2.get("wf_sink_walk_body", 0) > 0:
        exec_reasons.append("runtime_two_distinct_walkers:direct_hit_base_ir_hit_sink")

    if c0.get("wf_lower_function_body_fast", 0) < 1 or c2.get("wf_lower_function_body_fast", 0) < 1:
        exec_reasons.append(f"shared_entry_not_hit_both_modes:o0={c0.get('wf_lower_function_body_fast',0)},o2={c2.get('wf_lower_function_body_fast',0)}")
    if c0.get("loop_hdr", 0) < 5 or c2.get("loop_hdr", 0) < 5:
        exec_reasons.append(f"shared_loop_hdr_not_hit_both_modes:o0={c0.get('loop_hdr',0)},o2={c2.get('loop_hdr',0)}")
    if c0.get("backedge", 0) < 5 or c2.get("backedge", 0) < 5:
        exec_reasons.append(f"shared_backedge_not_hit_both_modes:o0={c0.get('backedge',0)},o2={c2.get('backedge',0)}")
    if c0.get("sw_dir", 0) < 5 or c0.get("sw_ir", 0) != 0:
        exec_reasons.append(f"o0_switch_dispatch_wrong:sw_dir={c0.get('sw_dir',0)},sw_ir={c0.get('sw_ir',0)}")
    if c2.get("sw_ir", 0) < 5 or c2.get("sw_dir", 0) != 0:
        exec_reasons.append(f"o2_switch_dispatch_wrong:sw_dir={c2.get('sw_dir',0)},sw_ir={c2.get('sw_ir',0)}")

    # Mode-exclusive preselected cold helpers
    if c0.get("other_direct", 0) < 1 or c0.get("other_ir", 0) != 0:
        exec_reasons.append(f"o0_stmt_other_helper_wrong:direct={c0.get('other_direct',0)},ir={c0.get('other_ir',0)}")
    if c2.get("other_ir", 0) < 1 or c2.get("other_direct", 0) != 0:
        exec_reasons.append(f"o2_stmt_other_helper_wrong:direct={c2.get('other_direct',0)},ir={c2.get('other_ir',0)}")
    if c0.get("close_direct", 0) < 1 or c0.get("close_ir", 0) != 0:
        exec_reasons.append(f"o0_close_single_helper_wrong:direct={c0.get('close_direct',0)},ir={c0.get('close_ir',0)}")
    if c2.get("close_ir", 0) < 1 or c2.get("close_direct", 0) != 0:
        exec_reasons.append(f"o2_close_single_helper_wrong:direct={c2.get('close_direct',0)},ir={c2.get('close_ir',0)}")
    if c0.get("other_combined", 0) > 0 or c2.get("other_combined", 0) > 0 or c0.get("close_combined", 0) > 0 or c2.get("close_combined", 0) > 0:
        exec_reasons.append("hit_combined_mode_branch_helper")
    if c0.get("ir_expr", 0) != 0 or c2.get("ir_expr", 0) < 1:
        exec_reasons.append(f"ir_expr_helper_wrong:o0={c0.get('ir_expr',0)},o2={c2.get('ir_expr',0)}")

    exec_ok = len(exec_reasons) == 0

    print(f"# Single-Statement-Walk Structural & Runtime Verification")
    print(f"binary={binary}")
    print(f"entry_pc={hex(struct_info['entry_pc']) if 'entry_pc' in struct_info else 'N/A'} fast_size={struct_info.get('fast_size', 0)}B")
    print(f"loop_hdr_pc={hex(struct_info['loop_hdr_pc']) if 'loop_hdr_pc' in struct_info else 'N/A'} "
          f"switch_jmp_pc={hex(struct_info['switch_jmp_pc']) if 'switch_jmp_pc' in struct_info else 'N/A'} "
          f"backedge_pc={hex(struct_info['backedge_pc']) if 'backedge_pc' in struct_info else 'N/A'} "
          f"switch_reg={struct_info.get('switch_reg', 'N/A')}")
    print(f"structural_ok={struct_ok} reasons={struct_reasons}")
    print(f"helpers={struct_info.get('helpers', {})}")
    print(f"gdb_o0: rc={rc0} obj_ok={ok0} counts={c0}")
    print(f"gdb_o2: rc={rc2} obj_ok={ok2} opt_verified={opt_verified} counts={c2}")
    print(f"execution_ok={exec_ok} reasons={exec_reasons}")
    overall = struct_ok and exec_ok
    print(f"VERDICT: {'PASS' if overall else 'REJECTED'}")

    if not args.probe_out:
        import shutil
        shutil.rmtree(work, ignore_errors=True)
    sys.exit(0 if overall else 1)


if __name__ == "__main__":
    main()
