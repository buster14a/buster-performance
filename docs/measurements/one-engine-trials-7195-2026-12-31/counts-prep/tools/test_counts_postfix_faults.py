#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""Complete offline AFTER-FIX fault-rejection proof for hardened v2 count tools (ZERO perf execution!).

Proves every pre-fix escape (F1a..F1e, F2a, F2b, F3a, F3b) plus offline aggregate faults (F2c..F2f) and
non-overwrite / registry / live-CPU guards (F3c..F3f) are REJECTED by the hardened tools while honest controls PASS.
"""
import hashlib
import importlib.util
import os
import subprocess
import sys
import tempfile
from pathlib import Path

CP = Path(__file__).resolve().parents[1]
V2 = CP / "tools/wf_count_driver"
AGG = CP / "tools/wf_count_aggregate.py"
PRE = CP / "tools/run_minipc_preflight.py"
REG = CP / "manifests/known-arms-registry.tsv"
MAN_C = CP / "manifests/series-c-tiny-tiny.manifest"
MAN_A_SH = CP / "manifests/series-a-shell.manifest"
TINY_C = CP.parent / "trial-c/matrices/tiny_int_x.c"
BIN_A6 = CP.parent / "trial-a/bins/a6/buster-cc"


def load_mod(name: str, path: Path):
    spec = importlib.util.spec_from_file_location(name, str(path))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def main() -> int:
    lines = [
        "# Offline AFTER-FIX Fault-Rejection Proof for Hardened v2 Count Tools (minipc, ZERO perf runs)",
        f"# Driver v2 : {V2} (sha256={hashlib.sha256(V2.read_bytes()).hexdigest()})",
        f"# Registry  : {REG} (sha256={hashlib.sha256(REG.read_bytes()).hexdigest()})",
        "",
        "## 1. Parser Faults F1a..F1e & Core JSON Negatives (12/12 via `wf_count_driver --self-test`)",
    ]
    st = subprocess.run([str(V2), "--self-test"], capture_output=True, text=True)
    assert st.returncode == 0, f"v2 --self-test failed:\n{st.stdout}\n{st.stderr}"
    for ln in st.stdout.splitlines():
        if "[neg " in ln or "SELF-TEST OVERALL" in ln or "HW brace" in ln or "valid G1..G4" in ln:
            lines.append("  " + ln)

    lines.append("")
    lines.append("## 2. Offline Aggregate Schedule Faults F2c..F2f (`wf_count_aggregate.py --self-test`)")
    ag = subprocess.run([sys.executable, str(AGG), "--self-test"], capture_output=True, text=True)
    assert ag.returncode == 0, f"aggregate --self-test failed:\n{ag.stdout}\n{ag.stderr}"
    for ln in ag.stdout.splitlines()[1:]:
        lines.append("  " + ln)

    lines.append("")
    lines.append("## 3. Driver & Preflight Faults F2a, F2b, F3a..F3f (Must ALL Reject) + Honest Control P1")
    with tempfile.TemporaryDirectory(prefix="wf_v2_postfix_") as td:
        td_p = Path(td)

        def check_cmd(label: str, cmd: list[str], expect_nonzero: bool):
            p = subprocess.run(cmd, capture_output=True, text=True)
            ok = (p.returncode != 0) if expect_nonzero else (p.returncode == 0)
            msg = (p.stderr.strip() or p.stdout.strip()).replace("\n", " | ")
            lines.append(f"  [{'PASS' if ok else 'FAIL'}] {label}: rc={p.returncode} (expect {'!=0' if expect_nonzero else '0'}) | {msg[:260]}")
            assert ok, f"Case {label} failed: rc={p.returncode} out={p.stdout} err={p.stderr}"

        # F2a: --cycle-start 10 (> M=4) without --cycle-count
        os.makedirs(td_p / "o2a", exist_ok=True)
        check_cmd("F2a_cycle_start_beyond_M(10>4)",
                  [str(V2), "--manifest", str(MAN_C), "--arm-registry", str(REG), "--group", "G1",
                   "--out-dir", str(td_p / "o2a"), "--work-base", "/tmp", "--cycle-start", "10", "--dry-run", "--skip-cpu-check"], True)

        # F2b: --cycle-start 4294967295 --cycle-count 2 (32-bit overflow!)
        os.makedirs(td_p / "o2b", exist_ok=True)
        check_cmd("F2b_cycle_overflow_4294967295+2",
                  [str(V2), "--manifest", str(MAN_C), "--arm-registry", str(REG), "--group", "G1",
                   "--out-dir", str(td_p / "o2b"), "--work-base", "/tmp", "--cycle-start", "4294967295", "--cycle-count", "2", "--dry-run", "--skip-cpu-check"], True)

        # F3a-driver: Swapped A6_fresh and C0_A4R binaries AND their manifest SHAs together (names unchanged!)
        mlines = MAN_C.read_text().splitlines()
        a6_i = [i for i, l in enumerate(mlines) if l.startswith("arm\tA6_fresh\t")][0]
        c0_i = [i for i, l in enumerate(mlines) if l.startswith("arm\tC0_A4R\t")][0]
        a6_c = mlines[a6_i].split("\t")
        c0_c = mlines[c0_i].split("\t")
        sw_lines = list(mlines)
        sw_lines[a6_i] = "\t".join([a6_c[0], a6_c[1], a6_c[2], c0_c[3], c0_c[4], a6_c[5]])
        sw_lines[c0_i] = "\t".join([c0_c[0], c0_c[1], c0_c[2], a6_c[3], a6_c[4], c0_c[5]])
        sw_man = td_p / "swapped_a6_c0.manifest"
        sw_man.write_text("\n".join(sw_lines) + "\n")
        os.makedirs(td_p / "o3a", exist_ok=True)
        check_cmd("F3a_driver_swapped_A6_fresh_and_C0_A4R",
                  [str(V2), "--manifest", str(sw_man), "--arm-registry", str(REG), "--group", "G1",
                   "--out-dir", str(td_p / "o3a"), "--work-base", "/tmp", "--dry-run", "--skip-cpu-check"], True)

        # F3a-preflight: Same swap rejected directly by run_minipc_preflight.py registry verification!
        pre_mod = load_mod("pre_v2", PRE)
        reg_map = pre_mod.load_registry(REG)
        swapped_bins = dict(pre_mod.BINS)
        swapped_bins["A6_fresh"], swapped_bins["C0_A4R"] = swapped_bins["C0_A4R"], swapped_bins["A6_fresh"]
        caught_pre_swap = False
        swap_err = ""
        try:
            pre_mod.verify_bins_against_registry(swapped_bins, reg_map)
        except ValueError as ex:
            caught_pre_swap = True
            swap_err = str(ex)
        assert caught_pre_swap, "run_minipc_preflight.py did NOT reject swapped A6_fresh/C0_A4R!"
        lines.append(f"  [PASS] F3a_preflight_swapped_A6_fresh_and_C0_A4R: rejected=True | {swap_err}")

        # F3b-1: Direct arm with expect_obj_sha='none' MUST be refused!
        none_lines = list(mlines)
        none_lines[a6_i] = "\t".join(a6_c[:5] + ["none"])
        none_man = td_p / "direct_none.manifest"
        none_man.write_text("\n".join(none_lines) + "\n")
        os.makedirs(td_p / "o3b1", exist_ok=True)
        check_cmd("F3b1_direct_arm_obj_sha_none_refused",
                  [str(V2), "--manifest", str(none_man), "--arm-registry", str(REG), "--group", "G1",
                   "--out-dir", str(td_p / "o3b1"), "--work-base", "/tmp", "--dry-run", "--skip-cpu-check"], True)

        # F3b-2: Compile exits 0 + valid ELF64 header + EXACT same size (1024B) + 1 flipped payload byte!
        real_o = td_p / "real_tiny.o"
        subprocess.run([str(BIN_A6), "-c", str(TINY_C), "-o", str(real_o)], check=True)
        real_sha = hashlib.sha256(real_o.read_bytes()).hexdigest()
        corrupt_b = bytearray(real_o.read_bytes())
        corrupt_b[-1] ^= 0x01
        corrupt_o = td_p / "corrupt_tiny.o"
        corrupt_o.write_bytes(corrupt_b)
        assert len(corrupt_b) == real_o.stat().st_size and hashlib.sha256(corrupt_b).hexdigest() != real_sha
        fake_comp = td_p / "fake_1byte_corrupt.sh"
        fake_comp.write_text(f'#!/bin/sh\nout=""\nwhile [ $# -gt 0 ]; do if [ "$1" = "-o" ]; then out="$2"; shift 2; else shift; fi; done\ncp "{corrupt_o}" "$out"\nexit 0\n')
        fake_comp.chmod(0o755)
        fake_sha = hashlib.sha256(fake_comp.read_bytes()).hexdigest()
        temp_reg = td_p / "fake.reg"
        temp_reg.write_text(f"FAKE_1B\tno\t{fake_sha}\tthrowaway_fault\n")
        man_1b = td_p / "fake_1b.manifest"
        man_1b.write_text("\n".join([
            "series=C-fault-1b", "workload=tiny", "out_state=new", "cycles=4", "copies=4",
            f"source_path={TINY_C}", f"source_sha256={hashlib.sha256(TINY_C.read_bytes()).hexdigest()}",
            "launcher=none", "launcher_sha256=none", "list_path=none", "list_sha256=none",
            f"args=-c {TINY_C}",
            f"arm\tFAKE_1B\tno\t{fake_comp}\t{fake_sha}\t{real_sha}",
        ]) + "\n")
        os.makedirs(td_p / "o3b2", exist_ok=True)
        check_cmd("F3b2_1byte_payload_flip_same_size_valid_ELF64",
                  [str(V2), "--manifest", str(man_1b), "--arm-registry", str(temp_reg), "--group", "G1",
                   "--out-dir", str(td_p / "o3b2"), "--work-base", "/tmp", "--dry-run", "--skip-cpu-check"], True)

        # P1 honest control + F3c O_EXCL non-overwrite check (running twice into same dir MUST refuse!)
        os.makedirs(td_p / "o_honest", exist_ok=True)
        check_cmd("P1_honest_C_tiny_dry_run_first",
                  [str(V2), "--manifest", str(MAN_C), "--arm-registry", str(REG), "--group", "G1",
                   "--out-dir", str(td_p / "o_honest"), "--work-base", "/tmp", "--dry-run", "--skip-cpu-check"], False)
        check_cmd("F3c_O_EXCL_refuses_overwrite_same_out_dir",
                  [str(V2), "--manifest", str(MAN_C), "--arm-registry", str(REG), "--group", "G1",
                   "--out-dir", str(td_p / "o_honest"), "--work-base", "/tmp", "--dry-run", "--skip-cpu-check"], True)

        # F3d: Missing --arm-registry MUST fail!
        os.makedirs(td_p / "o3d", exist_ok=True)
        check_cmd("F3d_missing_arm_registry_refused",
                  [str(V2), "--manifest", str(MAN_C), "--group", "G1",
                   "--out-dir", str(td_p / "o3d"), "--work-base", "/tmp", "--dry-run", "--skip-cpu-check"], True)

        # F3e: --skip-cpu-check in live mode (without --dry-run) MUST fail!
        os.makedirs(td_p / "o3e", exist_ok=True)
        check_cmd("F3e_skip_cpu_check_in_live_mode_refused",
                  [str(V2), "--manifest", str(MAN_A_SH), "--arm-registry", str(REG), "--group", "G1",
                   "--out-dir", str(td_p / "o3e"), "--work-base", "/tmp", "--skip-cpu-check"], True)

        # F3f: Forbidden 0x81 / L1-icache-load-misses MUST fail!
        os.makedirs(td_p / "o3f", exist_ok=True)
        check_cmd("F3f_forbidden_0x81_group_refused",
                  [str(V2), "--manifest", str(MAN_A_SH), "--arm-registry", str(REG), "--group", "L1-icache-load-misses",
                   "--out-dir", str(td_p / "o3f"), "--work-base", "/tmp", "--dry-run", "--skip-cpu-check"], True)

    lines.append("")
    lines.append("OVERALL AFTER-FIX OFFLINE FAULT SUITE: PASS (ALL planted faults rejected, honest controls pass)")
    out_p = CP / "probes/count-driver-postfix-rejections.txt"
    out_p.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("\n".join(lines))
    return 0


if __name__ == "__main__":
    sys.exit(main())
