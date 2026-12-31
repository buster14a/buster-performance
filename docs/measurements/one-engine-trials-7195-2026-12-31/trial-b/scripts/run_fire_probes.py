#!/usr/bin/env python3
"""
Non-timed per-site firing & zero-selection probe runner for Trial B (#7195).
1. Builds isolated probe copies (under probes/fire_bins/, NEVER modifying timed bins/)
   with per-site hit counters and env-triggered firing.
2. Proves EVERY active intended site fires (>=1 hit) when triggered on a real C unit.
3. Proves ZERO sites fire (0 hits) on timed inputs (sqlite3, shell, lua/c-testsuite sample)
   when untriggered.
4. Runs live GDB memory-flip checks directly on the UNMODIFIED timed pad-0 binaries
   bins/{b1,b2,b3,b4}/buster-cc to prove the actual timed machine-code guards jump into
   wf_proto_{action,pos,lp}_cold.
"""
import os
import subprocess
import sys
import tempfile

ROOT = os.getcwd()
TB = os.path.join(ROOT, "build/evidence-7195/trial-b")
LLVM_BIN = "<TOOLCHAIN>/bin"
CLANG = os.path.join(LLVM_BIN, "clang")
SQ = "<INPUTS>/corpus/sqlite"

SITE_NAMES = {
    0:  "B1/B3_expr_atom_switch",
    1:  "B1/B3_expr_postfix_switch",
    2:  "B1/B3_expr_applied_op_switch",
    3:  "B1/B3_body_direct_stmt_switch",
    4:  "B2/B3_wf_mop_put",
    5:  "B2/B3_wf_store_mop32",
    6:  "B2/B3_wf_store_mop_at",
    7:  "B2/B3_wf_emit_mop_fast",
    8:  "B2/B3_wf_emit_mop_unused_in_cc",
    9:  "B2/B3_wf_em_raw",
    10: "B2/B3_wf_call_load_args_warm",
    11: "B2/B3_wf_switch_emit_table",
    12: "B2/B3_wf_realign_frame_cold",
    13: "B2/B3_wf_lower_function_prologue",
    14: "B2/B3_wf_lower_function_epilogue",
    15: "B4_wf_lex_tile_core_64B",
    16: "B4_wf_pp_read_body_64B",
    17: "B4_wf_pp_expand_raw_to_tile_inner_64B",
}

EXPECTED_SITES = {
    "b1": [0, 1, 2, 3],
    "b2": [4, 5, 6, 7, 9, 10, 11, 12, 13, 14],  # site 8 (wf_emit_mop) has 0 callers in cc
    "b3": [0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 13, 14],
    "b4": [15, 16, 17],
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

def sub(path, old, new, count=1):
    s = open(path, encoding="utf-8").read()
    got = s.count(old)
    assert got == count, f"{path}: expected {count} of {old[:70]!r}, got {got}"
    open(path, "w", encoding="utf-8").write(s.replace(old, new, count))

def instrument_probe_tree(srcdir, arm):
    # Add hit array to WfEngine
    sub(
        os.path.join(srcdir, "src/buster/compiler/engine.h"),
        "    uint8_t proto_mode;\n    uint8_t proto_dbg;\n",
        "    uint8_t proto_mode;\n    uint8_t proto_dbg;\n    uint64_t proto_hits[20];\n",
    )
    # Trigger on eng->envp (ONLY in isolated probe build; timed binaries use cli->in_count == 77777u/77778u ONLY)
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
    # Report hit counts before _exit(0) in cc.c using raw write(2, ...) so no glibc init is required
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

    if arm in ("b1", "b3"):
        sub(
            os.path.join(srcdir, "src/buster/compiler/lower.c"),
            "static void wf_proto_action_cold(WfEngine* eng)\n{\n    __asm__ volatile(\"\" : : \"r\"(eng) : \"memory\");\n}",
            "static void wf_proto_action_cold(WfEngine* eng, uint32_t site)\n{\n    eng->proto_hits[site] += 1u;\n}",
        )
        # Replace each of the 4 walk sites to pass distinct site_id 0..3 and fall through in probe build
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

        body_p = os.path.join(srcdir, "src/buster/compiler/lower_walk_body.c")
        sub(
            body_p,
            "wf_proto_action_cold(eng); p = (uint32_t)eng->expr_io[0]; ctrl_st = (uint32_t)eng->expr_io[1]; continue;",
            "wf_proto_action_cold(eng, 3u);",
        )

    if arm in ("b2", "b3"):
        sub(
            os.path.join(srcdir, "src/buster/compiler/encode.c"),
            "static void wf_proto_pos_cold(WfEngine* eng, uint64_t c)\n{\n    __asm__ volatile(\"\" : : \"r\"(eng), \"r\"(c) : \"memory\");\n}",
            "static void wf_proto_pos_cold(WfEngine* eng, uint64_t c, uint32_t site)\n{\n    (void)c;\n    eng->proto_hits[site] += 1u;\n}",
        )
        # 5 sites in encode.c -> site 4..8
        enc_p = os.path.join(srcdir, "src/buster/compiler/encode.c")
        se = open(enc_p).read()
        for sid, arg in ((4, "idx"), (5, "mc"), (6, "(uint64_t)mc"), (7, "(uint64_t)c"), (8, "(uint64_t)c")):
            old = f"wf_proto_pos_cold(eng, {arg});"
            assert old in se, (sid, old)
            se = se.replace(old, f"wf_proto_pos_cold(eng, {arg}, {sid}u);", 1)
        open(enc_p, "w").write(se)
        # 6 sites in lower.c -> site 9..14
        low_p = os.path.join(srcdir, "src/buster/compiler/lower.c")
        sl = open(low_p).read()
        for sid, arg in ((9, "(uint64_t)c"), (10, "(uint64_t)mc"), (11, "(uint64_t)eng->mop_count"),
                         (12, "(uint64_t)mc"), (13, "(uint64_t)mc"), (14, "(uint64_t)emc")):
            old = f"wf_proto_pos_cold(eng, {arg});"
            assert old in sl, (sid, old)
            sl = sl.replace(old, f"wf_proto_pos_cold(eng, {arg}, {sid}u);", 1)
        open(low_p, "w").write(sl)

    if arm == "b4":
        sub(
            os.path.join(srcdir, "src/buster/compiler/lex.c"),
            "static void wf_proto_lp_cold(WfEngine* eng, uint64_t pos)\n{\n    __asm__ volatile(\"\" : : \"r\"(eng), \"r\"(pos) : \"memory\");\n}",
            "static void wf_proto_lp_cold(WfEngine* eng, uint64_t pos, uint32_t site)\n{\n    (void)pos;\n    eng->proto_hits[site] += 1u;\n}",
        )
        sub(os.path.join(srcdir, "src/buster/compiler/lex.c"), "wf_proto_lp_cold(eng, pos);", "wf_proto_lp_cold(eng, pos, 15u);")
        sub(os.path.join(srcdir, "src/buster/compiler/pp.c"), "wf_proto_lp_cold(eng, (uint64_t)(r->place + p));", "wf_proto_lp_cold(eng, (uint64_t)(r->place + p), 16u);")
        sub(os.path.join(srcdir, "src/buster/compiler/pp.c"), "wf_proto_lp_cold(eng, (uint64_t)win_base);", "wf_proto_lp_cold(eng, (uint64_t)win_base, 17u);")

def parse_hits(stderr):
    for line in stderr.splitlines():
        if line.startswith("PROTO_HITS "):
            d = {}
            for tok in line.split()[1:]:
                k, v = tok.split("=")
                d[int(k)] = int(v)
            return d
    return None

def main():
    host_flags = subprocess.check_output(["bash", "-c", "BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags | tr '\\0' ' '"], text=True).strip()
    fire_root = os.path.join(TB, "probes/fire_bins")
    os.makedirs(fire_root, exist_ok=True)
    probe_bins = {}

    for arm in ("b1", "b2", "b3", "b4"):
        pbin = os.path.join(fire_root, f"{arm}_probe")
        if not os.path.exists(pbin):
            sdir = os.path.join(fire_root, f"src-{arm}")
            if os.path.exists(sdir):
                subprocess.run(["rm", "-rf", sdir], check=True)
            os.makedirs(sdir)
            subprocess.run(f"git -C '{TB}/repo' archive trial-b/{arm} | tar -x -C '{sdir}'", shell=True, check=True)
            instrument_probe_tree(sdir, arm)
            env = dict(os.environ)
            env["PATH"] = f"{LLVM_BIN}:{env['PATH']}"
            cmd = f"{CLANG} -O2 -fno-pie -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Werror {host_flags} -Isrc src/buster/app/cc.c -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -o '{pbin}'"
            subprocess.run(cmd, shell=True, cwd=sdir, env=env, check=True)
        probe_bins[arm] = pbin

    print("# Trial B Non-Timed Per-Site Firing & Zero-Selection Probe Results")
    all_ok = True
    with tempfile.TemporaryDirectory(prefix="tb_fire_") as td:
        trig_c = os.path.join(td, "trigger_all.c")
        open(trig_c, "w").write(TRIGGER_C)

        print("\n## 1. Triggered Per-Site Firing Proof (Isolated Probe Copies)")
        for arm in ("b1", "b2", "b3", "b4"):
            out = os.path.join(td, f"{arm}_trig.o")
            env = dict(os.environ)
            env["BUSTER_PROTO_REPORT"] = "1"
            if arm in ("b1", "b3"):
                env["BUSTER_PROTO_FIRE_W"] = "1"
            if arm in ("b2", "b3", "b4"):
                env["BUSTER_PROTO_FIRE_P"] = "1"
            p = subprocess.run([probe_bins[arm], "-O0", "-c", trig_c, "-o", out], env=env, capture_output=True, text=True)
            hits = parse_hits(p.stderr)
            assert p.returncode == 0 and hits is not None, (arm, p.returncode, p.stderr)
            exp = EXPECTED_SITES[arm]
            missing = [s for s in exp if hits.get(s, 0) <= 0]
            unexpected = [s for s, v in hits.items() if v > 0 and s not in exp]
            ok = (not missing) and (not unexpected)
            if not ok:
                all_ok = False
            print(f"  [{arm}] TRIGGERED rc={p.returncode} status={'PASS' if ok else 'FAIL'} missing={missing} unexpected={unexpected}")
            for s in exp:
                print(f"    site {s:2d} ({SITE_NAMES[s]:38s}): hits={hits[s]}")

        print("\n## 2. Untriggered Zero-Selection Proof on Real Timed Workloads (sqlite3, shell, trigger_all)")
        for arm in ("b1", "b2", "b3", "b4"):
            env = dict(os.environ)
            env["BUSTER_PROTO_REPORT"] = "1"
            env.pop("BUSTER_PROTO_FIRE_W", None)
            env.pop("BUSTER_PROTO_FIRE_P", None)
            for label, flags, src in [
                ("sqlite3_sys0", ["-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{SQ}"], f"{SQ}/sqlite3.c"),
                ("shell_sys0",   ["-w", "-c", f"-I{SQ}"], f"{SQ}/shell.c"),
                ("trigger_all",  ["-O0", "-c"], trig_c),
            ]:
                out = os.path.join(td, f"{arm}_{label}.o")
                p = subprocess.run([probe_bins[arm]] + flags + [src, "-o", out], env=env, capture_output=True, text=True)
                hits = parse_hits(p.stderr)
                tot = sum(hits.values()) if hits else -1
                ok = (p.returncode == 0 and tot == 0)
                if not ok:
                    all_ok = False
                print(f"  [{arm}] UNTRIGGERED {label:12s}: rc={p.returncode} total_hits={tot} ({'PASS' if ok else 'FAIL'})")

        print("\n## 3. Direct GDB Memory-Flip Proof on UNMODIFIED TIMED Pad-0 Binaries (bins/b1..b4/buster-cc)")
        # For each timed binary, break on a hot function, flip proto_mode / proto_dbg in wf_cc_front.eng in memory,
        # and verify the REAL timed binary hits a breakpoint on wf_proto_{action,pos,lp}_cold!
        # Find exact offsets of proto_mode and proto_dbg in wf_cc_front.eng via gdb or probe binary?
        # Even simpler: break on wf_lex_tile_core / wf_eval_expr / wf_lower_function_body_fast (1st arg rdi == eng!),
        # and flip the exact byte at (uint8_t*)$rdi + offsetof(WfEngine, proto_mode/proto_dbg)!
        # Compute exact offsets cleanly via a 1-line C compile from b1's engine.h!
        off_c = os.path.join(td, "offs.c")
        open(off_c, "w").write(
            '#define BUSTER_WF_ENABLE_TRACE 0\n#include <buster/compiler/unit.c>\n'
            'int main(void){ printf("%zu %zu %zu %zu\\n", offsetof(WfEngine, proto_mode), offsetof(WfEngine, proto_dbg), sizeof(WfEngine), offsetof(WfStaticFront, eng)); return 0; }\n'
        )
        off_bin = os.path.join(td, "offs")
        subprocess.run(f"{CLANG} -O0 -Wno-unused-function {host_flags} -I'{TB}/src-export/b1-p0/src' '{off_c}' -o '{off_bin}'", shell=True, check=True)
        pm_off, pd_off, eng_sz, front_eng_off = map(int, subprocess.check_output([off_bin], text=True).split())
        # Also verify B0 sizeof(WfEngine)!
        off0_c = os.path.join(td, "offs0.c")
        open(off0_c, "w").write('#include <stdio.h>\n#include <buster/compiler/engine.h>\nint main(void){ printf("%zu\\n", sizeof(WfEngine)); return 0; }\n')
        off0_bin = os.path.join(td, "offs0")
        subprocess.run(f"{CLANG} -O1 -Wno-undefined-internal {host_flags} -I'{TB}/src-export/b0-p0/src' '{off0_c}' -o '{off0_bin}'", shell=True, check=True)
        eng_sz_b0 = int(subprocess.check_output([off0_bin], text=True).strip())
        print(f"  WfEngine layout check: B0 sizeof={eng_sz_b0}, B1..B4 sizeof={eng_sz} (delta={eng_sz - eng_sz_b0:+d} B), proto_mode@+{pm_off}, proto_dbg@+{pd_off}, WfStaticFront.eng@+{front_eng_off}")

        gdb_checks = [
            ("b1", "wf_eval_expr",                pm_off, "wf_proto_action_cold"),
            ("b1", "wf_lower_function_body_fast", pm_off, "wf_proto_action_cold"),
            ("b2", "wf_lower_function",           pd_off, "wf_proto_pos_cold"),
            ("b2", "wf_eval_expr",                pd_off, "wf_proto_pos_cold"),
            ("b3", "wf_eval_expr",                pm_off, "wf_proto_action_cold"),
            ("b3", "wf_lower_function",           pd_off, "wf_proto_pos_cold"),
            ("b4", "wf_lex_tile_core",            pd_off, "wf_proto_lp_cold"),
            ("b4", "wf_pp_read_body",             pd_off, "wf_proto_lp_cold"),
            ("b4", "wf_pp_expand_raw_to_tile",    pd_off, "wf_proto_lp_cold"),
        ]
        for arm, entry_fn, field_off, target_fn in gdb_checks:
            tbin = os.path.join(TB, "bins", arm, "buster-cc")
            # Resolve exact static address of wf_cc_front in this binary via nm (so IPRA RIP-relative accesses are flipped cleanly!)
            nm_out = subprocess.check_output(["nm", tbin], text=True)
            front_addr = None
            for nl in nm_out.splitlines():
                ps = nl.split()
                if len(ps) == 3 and ps[2] == "wf_cc_front":
                    front_addr = int(ps[0], 16)
                    break
            assert front_addr is not None
            byte_addr = front_addr + front_eng_off + field_off
            out = os.path.join(td, f"gdb_{arm}_{entry_fn}_{target_fn}.o")
            gcmd = [
                "gdb", "-q", "-batch",
                "-ex", "set pagination off",
                "-ex", f"b {entry_fn}",
                "-ex", f"b {target_fn}",
                "-ex", f"run -O0 -c {trig_c} -o {out}",
                "-ex", f"set *(unsigned char*)(0x{byte_addr:x}) = 1",
                "-ex", "delete 1",
                "-ex", "continue",
                "-ex", "bt 2",
                tbin,
            ]
            gp = subprocess.run(gcmd, cwd=td, capture_output=True, text=True)
            hit = "Breakpoint 2," in gp.stdout and target_fn in gp.stdout
            if not hit:
                all_ok = False
            print(f"  [timed {arm}] flip *(0x{byte_addr:x})=1 @ {entry_fn:28s} -> hits {target_fn:22s}: {'PASS' if hit else 'FAIL'}")

    print(f"\n=== FIRE PROBES OVERALL: {'PASS' if all_ok else 'FAIL'} ===")
    sys.exit(0 if all_ok else 1)

if __name__ == "__main__":
    main()

