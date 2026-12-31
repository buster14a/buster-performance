#!/usr/bin/env python3
"""
Step 3 Trial B (#7195) verifier & SQLite/shell encounter quantifier:
  1. Builds isolated probe copies probes/fire_bins/{b2p,b3p}_probe (timed bins/ untouched).
  2. Runs 7-arm distinctness, .text/function size, and live cold-call disassembly audit
     across B0, B1, B2p, B3p, B2, B3, B4 -> probes/b2p-b3p-disasm-and-live-guards.txt.
  3. Runs triggered per-site firing, untriggered zero-selection, and direct GDB memory-flip
     (checking real RIP-relative dispatch & caller frame) on timed bins/{b2p,b3p}/buster-cc
     -> probes/b2p-b3p-fire-and-gdb-probes.txt.
  4. Quantifies active scalar vs grouped/vector store vs walk vs 64B-block guard encounters
     on exact timed sqlite3.c and shell.c (SOURCE_DATE_EPOCH=1700000000) across ALL 6
     isolated probe copies (b1, b2p, b3p, b2, b3, b4) + static disassembly call counts
     -> probes/sqlite-shell-guard-encounters.txt.
"""
import hashlib
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.getcwd()
TB = os.path.join(ROOT, "build/evidence-7195/trial-b")
LLVM_BIN = "<TOOLCHAIN>/bin"
CLANG = os.path.join(LLVM_BIN, "clang")
SQ = "<INPUTS>/corpus/sqlite"

ARMS_ALL = ["b0", "b1", "b2p", "b3p", "b2", "b3", "b4"]
ARM_LABELS = {
    "b0":  "unmodified frozen buster-cc control",
    "b1":  "w   (faithful walk mode: 4 switch guards, 64-bit p)",
    "b2p": "p   (FAITHFUL scripts/proto.py replay: 4 scalar encode.c helpers ONLY)",
    "b3p": "wp  (FAITHFUL scripts/proto.py replay: B1 + B2p)",
    "b2":  "p+  (EXTENDED control: encode.c + lower.c wf_em_raw + 5 grouped/vector batch sites)",
    "b3":  "wp+ (EXTENDED control: B1 + B2)",
    "b4":  "lp  (64B SIMD block guard ONLY: lex, pp_read_body, inner pp_expand_raw_to_tile)",
}

SITE_META = {
    0:  ("walk",          "B1/B3p/B3", "wf_eval_expr atom switch"),
    1:  ("walk",          "B1/B3p/B3", "wf_eval_expr postfix switch"),
    2:  ("walk",          "B1/B3p/B3", "wf_eval_expr applied-op switch"),
    3:  ("walk",          "B1/B3p/B3", "wf_lower_function_body_fast direct stmt switch"),
    4:  ("scalar_mop",    "B2p/B3p/B2/B3", "encode.c wf_mop_put (1 guard / 1 scalar mop)"),
    5:  ("scalar_mop",    "B2p/B3p/B2/B3", "encode.c wf_store_mop32 (1 guard / 1 scalar mop)"),
    6:  ("scalar_mop",    "B2p/B3p/B2/B3", "encode.c wf_store_mop_at (1 guard / 1 scalar mop)"),
    7:  ("scalar_mop",    "B2p/B3p/B2/B3", "encode.c wf_emit_mop_fast (1 guard / 1 scalar mop)"),
    8:  ("unused_helper", "B2/B3_ext",     "encode.c wf_emit_mop (0 static callers in cc; unmeasurable)"),
    9:  ("scalar_mop",    "B2/B3_ext",     "lower.c wf_em_raw (1 guard / 1 scalar mop via wf_em_raw/rr/d/store/store_if)"),
    10: ("grouped_batch", "B2/B3_ext",     "lower.c wf_call_load_args_warm (1 guard / 512b masked compress batch, <=6 arg mops)"),
    11: ("grouped_batch", "B2/B3_ext",     "lower.c wf_emit_switch_table_cold (1 guard / entire switch jump table)"),
    12: ("grouped_batch", "B2/B3_ext",     "lower.c wf_realign_frame_cold (1 guard / direct stub-label+end store)"),
    13: ("grouped_batch", "B2/B3_ext",     "lower.c wf_lower_function prologue (1 guard / 128b 2-mop prologue SIMD store)"),
    14: ("grouped_batch", "B2/B3_ext",     "lower.c wf_lower_function epilogue (1 guard / 128b 2-mop epilogue SIMD store)"),
    15: ("simd_64B_blk",  "B4",            "lex.c wf_lex_tile_core (1 guard / 64B source block, short tail = 1)"),
    16: ("simd_64B_blk",  "B4",            "pp.c wf_pp_read_body (1 guard / 64B macro-body source block, short tail = 1)"),
    17: ("simd_64B_blk",  "B4",            "pp.c wf_pp_expand_raw_to_tile inner loop (1 guard / 64 token-kind bytes at src_k+win_base)"),
}

EXPECTED_SITES = {
    "b1":  [0, 1, 2, 3],
    "b2p": [4, 5, 6, 7],
    "b3p": [0, 1, 2, 3, 4, 5, 6, 7],
    "b2":  [4, 5, 6, 7, 9, 10, 11, 12, 13, 14],
    "b3":  [0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 13, 14],
    "b4":  [15, 16, 17],
}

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

def sub(path, old, new, count=1):
    s = open(path, encoding="utf-8").read()
    got = s.count(old)
    assert got == count, f"{path}: expected {count} of {old[:70]!r}, got {got}"
    open(path, "w", encoding="utf-8").write(s.replace(old, new, count))

def instrument_probe_tree_faithful(srcdir, arm):
    assert arm in ("b2p", "b3p")
    sub(
        os.path.join(srcdir, "src/buster/compiler/engine.h"),
        "    uint8_t proto_mode;\n    uint8_t proto_dbg;\n",
        "    uint8_t proto_mode;\n    uint8_t proto_dbg;\n    uint64_t proto_hits[20];\n",
    )
    sub(
        os.path.join(srcdir, "src/buster/compiler/cli.c"),
        "    eng->proto_mode = cli->in_count == 77777u;\n    eng->proto_dbg = cli->in_count == 77778u;\n",
        "    bool fire_w = false;\n"
        "    bool fire_p = false;\n"
        "    if (eng->envp != NULL)\n"
        "    {\n"
        "        for (uint32_t ei = 0u; eng->envp[ei] != NULL; ei += 1u)\n"
        "        {\n"
        "            if (strncmp(eng->envp[ei], \"BUSTER_PROTO_FIRE_W=\", 20u) == 0) { fire_w = true; }\n"
        "            if (strncmp(eng->envp[ei], \"BUSTER_PROTO_FIRE_P=\", 20u) == 0) { fire_p = true; }\n"
        "        }\n"
        "    }\n"
        "    eng->proto_mode = (cli->in_count == 77777u) || fire_w;\n"
        "    eng->proto_dbg = (cli->in_count == 77778u) || fire_p;\n",
    )
    sub(
        os.path.join(srcdir, "src/buster/app/cc.c"),
        "            if (run->demand_stats)\n            {\n                wf_dm_report_cold(eng->dm);\n            }\n            _exit(0);\n",
        "            if (run->demand_stats)\n            {\n                wf_dm_report_cold(eng->dm);\n            }\n"
        "            bool do_rep = false;\n"
        "            if (eng->envp != NULL)\n"
        "            {\n"
        "                for (uint32_t ei = 0u; eng->envp[ei] != NULL; ei += 1u)\n"
        "                {\n"
        "                    if (strncmp(eng->envp[ei], \"BUSTER_PROTO_REPORT=\", 20u) == 0) { do_rep = true; }\n"
        "                }\n"
        "            }\n"
        "            if (do_rep)\n"
        "            {\n"
        "                char rbuf[1024];\n"
        "                uint32_t rpos = wf_str_put(rbuf, (uint32_t)sizeof(rbuf), 0u, \"PROTO_HITS\", 10u);\n"
        "                for (uint32_t pi = 0u; pi < 18u; pi += 1u)\n"
        "                {\n"
        "                    char tmp[64];\n"
        "                    uint32_t tlen = 0u;\n"
        "                    tmp[tlen++] = ' ';\n"
        "                    if (pi >= 10u) { tmp[tlen++] = (char)('0' + (pi / 10u)); }\n"
        "                    tmp[tlen++] = (char)('0' + (pi % 10u));\n"
        "                    tmp[tlen++] = '=';\n"
        "                    uint64_t v = eng->proto_hits[pi];\n"
        "                    char digs[24];\n"
        "                    uint32_t nd = 0u;\n"
        "                    do { digs[nd++] = (char)('0' + (v % 10u)); v /= 10u; } while (v != 0u);\n"
        "                    while (nd > 0u) { tmp[tlen++] = digs[--nd]; }\n"
        "                    rpos = wf_str_put(rbuf, (uint32_t)sizeof(rbuf), rpos, tmp, tlen);\n"
        "                }\n"
        "                rpos = wf_str_put(rbuf, (uint32_t)sizeof(rbuf), rpos, \"\\n\", 1u);\n"
        "                (void)wf_sys_write(2, rbuf, rpos);\n"
        "            }\n"
        "            _exit(0);\n",
    )

    if arm == "b3p":
        sub(
            os.path.join(srcdir, "src/buster/compiler/lower.c"),
            "static void wf_proto_action_cold(WfEngine* eng)\n{\n    __asm__ volatile(\"\" : : \"r\"(eng) : \"memory\");\n}",
            "static void wf_proto_action_cold(WfEngine* eng, uint32_t site)\n{\n    eng->proto_hits[site] += 1u;\n}",
        )
        expr_p = os.path.join(srcdir, "src/buster/compiler/lower_walk_expr.c")
        s = open(expr_p).read()
        s = s.replace("wf_proto_action_cold(eng); p = eng->expr_io[0]; vtop = eng->expr_io[1]; d_osp = (uint32_t)eng->expr_io[2]; slot = (uint32_t)eng->expr_io[3]; otop = (uint32_t)eng->expr_io[4]; os = eng->expr_os; ik = kinds[p]; break;",
                      "wf_proto_action_cold(eng, 0u);", 1)
        s = s.replace("wf_proto_action_cold(eng); p = eng->expr_io[0]; vtop = eng->expr_io[1]; d_osp = (uint32_t)eng->expr_io[2]; slot = (uint32_t)eng->expr_io[3]; otop = (uint32_t)eng->expr_io[4]; os = eng->expr_os; ik = kinds[p]; next_op = wf_op_lut32[ik]; more = (int32_t)next_op < 0; continue;",
                      "wf_proto_action_cold(eng, 1u);", 1)
        s = s.replace("wf_proto_action_cold(eng); p = eng->expr_io[0]; vtop = eng->expr_io[1]; d_osp = (uint32_t)eng->expr_io[2]; slot = (uint32_t)eng->expr_io[3]; otop = (uint32_t)eng->expr_io[4]; os = eng->expr_os; continue;",
                      "wf_proto_action_cold(eng, 2u);", 1)
        assert "wf_proto_action_cold(eng);" not in s
        open(expr_p, "w").write(s)
        sub(
            os.path.join(srcdir, "src/buster/compiler/lower_walk_body.c"),
            "wf_proto_action_cold(eng); p = (uint32_t)eng->expr_io[0]; ctrl_st = (uint32_t)eng->expr_io[1]; continue;",
            "wf_proto_action_cold(eng, 3u);",
        )

    sub(
        os.path.join(srcdir, "src/buster/compiler/encode.c"),
        "static void wf_proto_pos_cold(WfEngine* eng, uint64_t c)\n{\n    __asm__ volatile(\"\" : : \"r\"(eng), \"r\"(c) : \"memory\");\n}",
        "static void wf_proto_pos_cold(WfEngine* eng, uint64_t c, uint32_t site)\n{\n    (void)c;\n    eng->proto_hits[site] += 1u;\n}",
    )
    enc_p = os.path.join(srcdir, "src/buster/compiler/encode.c")
    se = open(enc_p).read()
    for sid, arg in ((4, "idx"), (5, "mc"), (6, "(uint64_t)mc"), (7, "(uint64_t)c")):
        old = f"wf_proto_pos_cold(eng, {arg});"
        assert old in se, (sid, old)
        se = se.replace(old, f"wf_proto_pos_cold(eng, {arg}, {sid}u);", 1)
    assert "wf_proto_pos_cold(eng, " not in se.replace("wf_proto_pos_cold(eng, idx, 4u)", "").replace("wf_proto_pos_cold(eng, mc, 5u)", "").replace("wf_proto_pos_cold(eng, (uint64_t)mc, 6u)", "").replace("wf_proto_pos_cold(eng, (uint64_t)c, 7u)", "")
    open(enc_p, "w").write(se)

def parse_hits(stderr):
    for line in stderr.splitlines():
        if line.startswith("PROTO_HITS "):
            d = {}
            for tok in line.split()[1:]:
                k, v = tok.split("=")
                d[int(k)] = int(v)
            return d
    return None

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
    fn_re = re.compile(r"^[0-9a-f]+ <([^>]+)>:$")
    for line in out.splitlines():
        m = fn_re.match(line)
        if m:
            cur_fn = m.group(1)
            continue
        for t in targets:
            if f"<{t}>" in line and ("\tcall" in line or "\tjmp" in line):
                counts[t] += 1
                by_fn[t][cur_fn] = by_fn[t].get(cur_fn, 0) + 1
    return counts, by_fn

def main():
    host_flags = subprocess.check_output(["bash", "-c", "BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags | tr '\\0' ' '"], text=True).strip()
    fire_root = os.path.join(TB, "probes/fire_bins")
    os.makedirs(fire_root, exist_ok=True)

    # 1. Build isolated probe binaries for b2p and b3p
    for arm in ("b2p", "b3p"):
        pbin = os.path.join(fire_root, f"{arm}_probe")
        sdir = os.path.join(fire_root, f"src-{arm}")
        if os.path.exists(sdir):
            subprocess.run(["rm", "-rf", sdir], check=True)
        os.makedirs(sdir)
        subprocess.run(f"git -C '{TB}/repo' archive trial-b/{arm} | tar -x -C '{sdir}'", shell=True, check=True)
        instrument_probe_tree_faithful(sdir, arm)
        env = dict(os.environ)
        env["PATH"] = f"{LLVM_BIN}:{env['PATH']}"
        cmd = f"{CLANG} -O2 -fno-pie -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Werror {host_flags} -Isrc src/buster/app/cc.c -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -o '{pbin}'"
        subprocess.run(cmd, shell=True, cwd=sdir, env=env, check=True)

    # 2. Full 7-arm distinctness, .text size, per-function size, and live call-site audit
    dis_lines = []
    def dl(s=""):
        dis_lines.append(s)

    dl("# Trial B Complete 7-Arm Live Disassembly, Guard-Count, Code-Size & Distinctness Audit")
    dl("# Arms: B0 (control), B1 (w), B2p/B3p (faithful scripts/proto.py replays), B2/B3 (extended controls), B4 (lp)")
    dl("\n## 1. Distinct Binary Verification (7/7 Pairwise Distinct Pad-0 Binaries)")
    hashes = {}
    tsizes = {}
    all_syms = {}
    bins = {a: os.path.join(TB, "bins", a, "buster-cc") for a in ARMS_ALL}
    for a in ARMS_ALL:
        h = sha256(bins[a])
        ts = text_size(bins[a])
        hashes[a] = h
        tsizes[a] = ts
        all_syms[a] = read_syms(bins[a])
        delta = ts - tsizes["b0"]
        dl(f"  {a:4s}: file_bytes={os.path.getsize(bins[a]):7d}  .text={ts:7d} B ({delta:+7d} B vs b0)  sha256={h}  # {ARM_LABELS[a]}")
    assert len(set(hashes.values())) == len(ARMS_ALL), "DUPLICATE HASH!"
    dl("  DISTINCTNESS: PASS (7/7 pairwise distinct pad-0 SHA-256 hashes)")

    dl("\n## 2. Per-Function Code Size Comparison (bytes, delta vs B0)")
    dl(f"  {'symbol':30s} " + " ".join(f"{a:>14s}" for a in ARMS_ALL))
    for sym in TRACK_SYMS:
        b0sz = all_syms["b0"].get(sym, (0, -1, "-"))[1]
        cells = []
        for a in ARMS_ALL:
            info = all_syms[a].get(sym)
            if info is None:
                cells.append(f"{'-':>14s}")
            else:
                sz = info[1]
                if a == "b0" or b0sz < 0:
                    cells.append(f"{sz:>6d}B       ")
                else:
                    cells.append(f"{sz:>6d}B({sz-b0sz:+5d})")
        dl(f"  {sym:30s} " + " ".join(cells))

    targets = ["wf_proto_action_cold", "wf_proto_pos_cold", "wf_proto_lp_cold"]
    dl("\n## 3. Live Guard Call/Jump Counts Across Entire Binary (objdump -d)")
    static_call_totals = {}
    for a in ARMS_ALL:
        counts, by_fn = scan_calls(bins[a], targets)
        static_call_totals[a] = (counts, by_fn)
        dl(f"\n  === {a} ({ARM_LABELS[a]}) ===")
        for t in targets:
            dl(f"    {t:22s}: total_sites={counts[t]:4d} across {len(by_fn[t]):3d} functions")
            if a in ("b2p", "b3p") and by_fn[t]:
                top = sorted(by_fn[t].items(), key=lambda kv: (-kv[1], kv[0]))
                for fn, c in top[:20]:
                    dl(f"      {fn:40s}: {c}")
                if len(top) > 20:
                    dl(f"      ... ({len(top) - 20} more functions, total={counts[t]})")

    dl("\n## 4. Static Comparison: Faithful B2p/B3p vs Extended B2/B3")
    dl(f"  B2p (4 encode.c scalar helpers ONLY) : {static_call_totals['b2p'][0]['wf_proto_pos_cold']} live wf_proto_pos_cold sites across {len(static_call_totals['b2p'][1]['wf_proto_pos_cold'])} functions (+{tsizes['b2p']-tsizes['b0']} B .text)")
    dl(f"  B2  (extended: +wf_em_raw +5 grouped): {static_call_totals['b2'][0]['wf_proto_pos_cold']} live wf_proto_pos_cold sites across {len(static_call_totals['b2'][1]['wf_proto_pos_cold'])} functions (+{tsizes['b2']-tsizes['b0']} B .text)")
    dl(f"  Delta B2 - B2p                       : +{static_call_totals['b2'][0]['wf_proto_pos_cold'] - static_call_totals['b2p'][0]['wf_proto_pos_cold']} live sites (+{tsizes['b2']-tsizes['b2p']} B .text)")
    dl(f"  B3p (B1 + B2p faithful)              : {static_call_totals['b3p'][0]['wf_proto_action_cold']} w + {static_call_totals['b3p'][0]['wf_proto_pos_cold']} p sites (+{tsizes['b3p']-tsizes['b0']} B .text)")
    dl(f"  B3  (B1 + B2  extended)              : {static_call_totals['b3'][0]['wf_proto_action_cold']} w + {static_call_totals['b3'][0]['wf_proto_pos_cold']} p sites (+{tsizes['b3']-tsizes['b0']} B .text)")
    open(os.path.join(TB, "probes/b2p-b3p-disasm-and-live-guards.txt"), "w").write("\n".join(dis_lines) + "\n")
    print("Wrote probes/b2p-b3p-disasm-and-live-guards.txt")

    # 3. Fire, zero-selection, and direct GDB memory-flip probes for B2p and B3p
    fire_lines = []
    def fl(s=""):
        fire_lines.append(s)

    fl("# Trial B Faithful Replays (B2p, B3p) Firing, Zero-Selection, and Direct GDB Probes")
    all_ok = True
    with tempfile.TemporaryDirectory(prefix="tb_b2p_b3p_") as td:
        trig_c = os.path.join(td, "trigger_all.c")
        open(trig_c, "w").write(TRIGGER_C)

        fl("\n## 1. Triggered Per-Site Firing Proof (Isolated Probe Copies)")
        for arm in ("b2p", "b3p"):
            pbin = os.path.join(fire_root, f"{arm}_probe")
            out = os.path.join(td, f"{arm}_trig.o")
            env = dict(os.environ)
            env["BUSTER_PROTO_REPORT"] = "1"
            if arm == "b3p":
                env["BUSTER_PROTO_FIRE_W"] = "1"
            env["BUSTER_PROTO_FIRE_P"] = "1"
            p = subprocess.run([pbin, "-O0", "-c", trig_c, "-o", out], env=env, capture_output=True, text=True)
            hits = parse_hits(p.stderr)
            assert p.returncode == 0 and hits is not None
            exp = EXPECTED_SITES[arm]
            missing = [s for s in exp if hits.get(s, 0) <= 0]
            unexpected = [s for s, v in hits.items() if v > 0 and s not in exp]
            ok = (not missing) and (not unexpected)
            all_ok = all_ok and ok
            fl(f"  [{arm}] TRIGGERED rc={p.returncode} status={'PASS' if ok else 'FAIL'} missing={missing} unexpected={unexpected}")
            for s in exp:
                fl(f"    site {s:2d} ({SITE_META[s][2]}): hits={hits[s]}")

        fl("\n## 2. Untriggered Zero-Selection Proof on Real Timed Workloads")
        for arm in ("b2p", "b3p"):
            pbin = os.path.join(fire_root, f"{arm}_probe")
            env = dict(os.environ)
            env["BUSTER_PROTO_REPORT"] = "1"
            env["SOURCE_DATE_EPOCH"] = "1700000000"
            env.pop("BUSTER_PROTO_FIRE_W", None)
            env.pop("BUSTER_PROTO_FIRE_P", None)
            for label, flags, src in [
                ("sqlite3_sys0", ["-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{SQ}"], f"{SQ}/sqlite3.c"),
                ("shell_sys0",   ["-w", "-c", f"-I{SQ}"], f"{SQ}/shell.c"),
                ("trigger_all",  ["-O0", "-c"], trig_c),
            ]:
                out = os.path.join(td, f"{arm}_{label}.o")
                p = subprocess.run([pbin] + flags + [src, "-o", out], env=env, capture_output=True, text=True)
                hits = parse_hits(p.stderr)
                tot = sum(hits.values()) if hits else -1
                ok = (p.returncode == 0 and tot == 0)
                all_ok = all_ok and ok
                fl(f"  [{arm}] UNTRIGGERED {label:12s}: rc={p.returncode} total_hits={tot} ({'PASS' if ok else 'FAIL'})")

        fl("\n## 3. Direct GDB Memory-Flip Proof on UNMODIFIED TIMED Pad-0 Binaries (bins/{b2p,b3p}/buster-cc)")
        fl("  (Uses exact RIP-relative static address wf_cc_front + 1789952 + field_off, verifying #1 caller frame under IPRA)")
        pm_off, pd_off = 73980, 73981
        stmt_c = os.path.join(td, "stmt_only.c")
        open(stmt_c, "w").write("void stmt_only(void) { ; ; return; }\n")
        mem_c = os.path.join(td, "mem_only.c")
        open(mem_c, "w").write("struct S { int a; int b; }; int get_b(struct S* p) { return p->b; }\n")
        gdb_checks = [
            ("b2p", "wf_lower_function",           pd_off, "wf_proto_pos_cold",    trig_c, "wf_lower_function"),
            ("b2p", "wf_apply_binary_hot",         pd_off, "wf_proto_pos_cold",    trig_c, "wf_apply_binary_hot"),
            ("b2p", "wf_eval_expr",                pd_off, "wf_proto_pos_cold",    mem_c,  "wf_eval_expr"),
            ("b3p", "wf_eval_expr",                pm_off, "wf_proto_action_cold", trig_c, "wf_eval_expr"),
            ("b3p", "wf_lower_function_body_fast", pm_off, "wf_proto_action_cold", stmt_c, "wf_lower_function_body_fast"),
            ("b3p", "wf_lower_function",           pd_off, "wf_proto_pos_cold",    trig_c, "wf_lower_function"),
            ("b3p", "wf_apply_binary_hot",         pd_off, "wf_proto_pos_cold",    trig_c, "wf_apply_binary_hot"),
        ]
        for arm, entry_fn, field_off, target_fn, src_f, req_caller in gdb_checks:
            tbin = bins[arm]
            front_addr = all_syms[arm]["wf_cc_front"][0]
            byte_addr = front_addr + 1789952 + field_off
            out = os.path.join(td, f"gdb_{arm}_{entry_fn}_{target_fn}.o")
            gcmd = [
                "gdb", "-q", "-batch",
                "-ex", "set pagination off",
                "-ex", f"b {entry_fn}",
                "-ex", f"b {target_fn}",
                "-ex", f"run -O0 -c {src_f} -o {out}",
                "-ex", f"set *(unsigned char*)(0x{byte_addr:x}) = 1",
                "-ex", "delete 1",
                "-ex", "continue",
                "-ex", "bt 2",
                tbin,
            ]
            gp = subprocess.run(gcmd, capture_output=True, text=True)
            hit = "Breakpoint 2," in gp.stdout and target_fn in gp.stdout
            bt = [l.strip() for l in gp.stdout.splitlines() if l.strip().startswith("#0") or l.strip().startswith("#1")]
            caller_ok = any(l.startswith("#1") and req_caller in l for l in bt)
            ok = hit and caller_ok
            all_ok = all_ok and ok
            fl(f"  [timed {arm}] flip *(0x{byte_addr:x})=1 @ {entry_fn:28s} -> {target_fn:21s} caller={req_caller:28s}: {'PASS' if ok else 'FAIL'} bt={bt}")

        fl(f"\n=== B2P/B3P FIRE & GDB PROBES OVERALL: {'PASS' if all_ok else 'FAIL'} ===")
        open(os.path.join(TB, "probes/b2p-b3p-fire-and-gdb-probes.txt"), "w").write("\n".join(fire_lines) + "\n")
        print("Wrote probes/b2p-b3p-fire-and-gdb-probes.txt")

        # 4. Quantify SQLite3 & Shell Guard Encounters across ALL 6 isolated probe copies
        q_lines = []
        def ql(s=""):
            q_lines.append(s)

        ql("# Trial B SQLite3 & Shell Active Guard Encounter Quantification (Non-Timed Instrumentation + Static Disassembly)")
        ql("# Exact timed commands with SOURCE_DATE_EPOCH=1700000000:")
        ql(f"#   sqlite3: -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I{SQ} {SQ}/sqlite3.c -o <out>")
        ql(f"#   shell  : -w -c -I{SQ} {SQ}/shell.c -o <out>")
        ql("# NOTE: Isolated probe copies ONLY (probes/fire_bins/*_probe); timed bins/ are untouched.")
        ql("# NOTE: One encounter of a grouped/vector batch guard (sites 10..14) is ONE branch before the whole")
        ql("#       batch store, NOT one branch per individual vector lane or logical micro-op inside that batch.")
        ql("#       Per-lane counts inside sites 10..14 and unused helper site 8 (wf_emit_mop, 0 static callers in cc)")
        ql("#       are NOT measured here and marked explicitly.")

        # Reference B0 hashes on exact commands
        env_sde = dict(os.environ)
        env_sde["SOURCE_DATE_EPOCH"] = "1700000000"
        b0_sq = os.path.join(td, "b0_sqlite3.o")
        b0_sh = os.path.join(td, "b0_shell.o")
        subprocess.run([bins["b0"], "-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{SQ}", f"{SQ}/sqlite3.c", "-o", b0_sq], env=env_sde, check=True)
        subprocess.run([bins["b0"], "-w", "-c", f"-I{SQ}", f"{SQ}/shell.c", "-o", b0_sh], env=env_sde, check=True)
        ql(f"\n  Reference B0 sqlite3.o: size={os.path.getsize(b0_sq)} B sha256={sha256(b0_sq)}")
        ql(f"  Reference B0 shell.o  : size={os.path.getsize(b0_sh)} B sha256={sha256(b0_sh)}")

        workloads = [
            ("sqlite3", ["-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{SQ}", f"{SQ}/sqlite3.c"], sha256(b0_sq)),
            ("shell",   ["-w", "-c", f"-I{SQ}", f"{SQ}/shell.c"], sha256(b0_sh)),
        ]

        # Collect counts for all 6 active arms
        results = {}  # (wl, arm) -> hits dict
        for wl_name, wl_args, ref_h in workloads:
            ql(f"\n## Workload: {wl_name}")
            for arm in ("b1", "b2p", "b3p", "b2", "b3", "b4"):
                pbin = os.path.join(fire_root, f"{arm}_probe")
                out = os.path.join(td, f"q_{wl_name}_{arm}.o")
                env = dict(os.environ)
                env["SOURCE_DATE_EPOCH"] = "1700000000"
                env["BUSTER_PROTO_REPORT"] = "1"
                if arm in ("b1", "b3p", "b3"):
                    env["BUSTER_PROTO_FIRE_W"] = "1"
                if arm in ("b2p", "b3p", "b2", "b3", "b4"):
                    env["BUSTER_PROTO_FIRE_P"] = "1"
                p = subprocess.run([pbin] + wl_args + ["-o", out], env=env, capture_output=True, text=True)
                hits = parse_hits(p.stderr)
                assert p.returncode == 0 and hits is not None, (wl_name, arm, p.returncode, p.stderr)
                # Note: in probe build, triggered guards increment counters and fall through, so object matches B0!
                obj_eq = (sha256(out) == ref_h)
                results[(wl_name, arm)] = hits

                walk_tot = sum(hits[s] for s in (0, 1, 2, 3))
                scal_enc = sum(hits[s] for s in (4, 5, 6, 7))
                scal_low = hits[9]
                grp_tot  = sum(hits[s] for s in (10, 11, 12, 13, 14))
                blk_tot  = sum(hits[s] for s in (15, 16, 17))
                all_tot  = sum(hits.values())
                ql(f"\n  ### [{arm}] {ARM_LABELS[arm]}")
                ql(f"    rc={p.returncode} probe_obj_eq_B0={obj_eq} | total_guard_encounters={all_tot:,}")
                ql(f"    category_sums: walk={walk_tot:,} | scalar_encode_4={scal_enc:,} | scalar_wf_em_raw={scal_low:,} | grouped_batch={grp_tot:,} | simd_64B_blk={blk_tot:,}")
                for s in range(18):
                    cat, scope, desc = SITE_META[s]
                    if s in EXPECTED_SITES[arm] or hits[s] != 0 or (s == 8 and arm in ("b2", "b3")):
                        note = " [0 static callers in cc; not exercisable]" if s == 8 else ""
                        ql(f"      site {s:2d} [{cat:13s}] {hits[s]:12,d}  {desc}{note}")

        ql("\n## Summary Comparison Table (Observed Runtime Guard Encounters & Static Disassembly Call Sites)")
        ql(f"  {'arm':4s} {'static_w':>8s} {'static_p':>8s} {'static_lp':>9s} | {'sq_walk':>10s} {'sq_scal_4':>10s} {'sq_em_raw':>10s} {'sq_group':>9s} {'sq_64B':>9s} | {'sh_walk':>9s} {'sh_scal_4':>9s} {'sh_em_raw':>9s} {'sh_group':>8s} {'sh_64B':>8s}")
        for arm in ("b1", "b2p", "b3p", "b2", "b3", "b4"):
            sc = static_call_totals[arm][0]
            sqh = results[("sqlite3", arm)]
            shh = results[("shell", arm)]
            ql(f"  {arm:4s} {sc['wf_proto_action_cold']:8d} {sc['wf_proto_pos_cold']:8d} {sc['wf_proto_lp_cold']:9d} | "
               f"{sum(sqh[s] for s in (0,1,2,3)):10,d} {sum(sqh[s] for s in (4,5,6,7)):10,d} {sqh[9]:10,d} {sum(sqh[s] for s in (10,11,12,13,14)):9,d} {sum(sqh[s] for s in (15,16,17)):9,d} | "
               f"{sum(shh[s] for s in (0,1,2,3)):9,d} {sum(shh[s] for s in (4,5,6,7)):9,d} {shh[9]:9,d} {sum(shh[s] for s in (10,11,12,13,14)):8,d} {sum(shh[s] for s in (15,16,17)):8,d}")

        ql("\n## Explicit Unmeasured / Non-Claimed Items")
        ql("  - site 8 (encode.c wf_emit_mop): 0 static callers in buster-cc (not measurable at runtime).")
        ql("  - Individual vector lane / logical micro-op counts inside grouped batch stores (sites 10..14): NOT separately instrumented;")
        ql("    each grouped encounter above is strictly ONE guard branch execution before the batch store.")
        ql("  - SPMD inputs: NOT exercised or claimed.")
        ql("  - Real debug/hook payload execution cost: NOT measured; these are opaque always-false guard controls only.")
        open(os.path.join(TB, "probes/sqlite-shell-guard-encounters.txt"), "w").write("\n".join(q_lines) + "\n")
        print("Wrote probes/sqlite-shell-guard-encounters.txt")

    assert all_ok, "One or more B2p/B3p fire/GDB checks failed!"

if __name__ == "__main__":
    main()
