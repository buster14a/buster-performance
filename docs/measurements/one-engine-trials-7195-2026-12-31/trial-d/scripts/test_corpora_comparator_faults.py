#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""
Pre-fix vs post-fix fault proof for Trial D's corpus comparator:
  - Pre-fix `run_trial_d_checks.py` ESCAPED when both arms exited 0 with no object or 0-byte empty object
    (`compile_idx` returned rc=0, so `bad = [r for r in res if r[1] != 0]` was empty and marked ok=True!).
  - Post-fix `run_trial_d_checks_v2.py` enforces explicit `ok` independent of `rc`, regular non-empty valid
    ELF64 ET_REL x86-64 headers, and exact unit counts, failing closed on EVERY planted fault.
"""
import argparse
import importlib.util
import os
import shutil
import sys
import tempfile


def load_mod(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def make_wrapper(path, body):
    with open(path, "w", encoding="utf-8") as f:
        f.write("#!/bin/sh\n" + body + "\n")
    os.chmod(path, 0o755)
    return path


def main():
    script_dir = os.path.dirname(os.path.abspath(__file__))
    default_td = os.path.dirname(script_dir)
    ap = argparse.ArgumentParser(description="Pre-fix vs post-fix fault proof for Trial D corpus comparator")
    ap.add_argument("--trial-d-dir", default=default_td, help="Trial D root directory (defaults to parent of this script)")
    ap.add_argument("--d0", default=None, help="Path to unmodified frozen D0 buster-opt binary")
    ap.add_argument("--pre", default=None, help="Path to pre-fix run_trial_d_checks.py")
    ap.add_argument("--post", default=None, help="Path to post-fix run_trial_d_checks_v2.py")
    ap.add_argument("--out", default=None, help="Output report path (default: <trial-d-dir>/probes/d1v2-corpora-comparator-faults.txt)")
    args = ap.parse_args()

    td = os.path.abspath(args.trial_d_dir)
    d0 = os.path.abspath(args.d0) if args.d0 else os.path.join(td, "bins/d0/buster-opt")
    pre_path = os.path.abspath(args.pre) if args.pre else os.path.join(script_dir, "run_trial_d_checks.py")
    post_path = os.path.abspath(args.post) if args.post else os.path.join(script_dir, "run_trial_d_checks_v2.py")
    out_p = os.path.abspath(args.out) if args.out else os.path.join(td, "probes/d1v2-corpora-comparator-faults.txt")

    if not os.path.isfile(d0):
        sys.stderr.write(f"error: D0 binary not found: {d0} (pass --d0)\n")
        sys.exit(2)

    pre = load_mod("pre_chk", pre_path)
    post = load_mod("post_chk", post_path)

    work = tempfile.mkdtemp(prefix="trial_d_cmp_faults_")
    try:
        src_c = os.path.join(work, "tiny.c")
        with open(src_c, "w", encoding="utf-8") as f:
            f.write("int f(void) { return 7; }\n")

        w_no_obj = make_wrapper(os.path.join(work, "exit0_no_obj.sh"), "exit 0")
        w_empty_obj = make_wrapper(
            os.path.join(work, "exit0_empty_obj.sh"),
            'out=""; while [ $# -gt 0 ]; do if [ "$1" = "-o" ]; then out="$2"; shift 2; else shift; fi; done; : > "$out"; exit 0',
        )
        w_bad_elf = make_wrapper(
            os.path.join(work, "exit0_non_elf.sh"),
            'out=""; while [ $# -gt 0 ]; do if [ "$1" = "-o" ]; then out="$2"; shift 2; else shift; fi; done; printf "NOT_AN_ELF_FILE_PADDING_TO_EXCEED_64_BYTES_012345678901234567890123456789" > "$out"; exit 0',
        )

        # Single-unit synthetic corpus named "sqlite3" (expected count == 1)
        corpus = {
            "name": "sqlite3",
            "appends_o0": False,
            "cwd": None,
            "flags": ["-w", "-c"],
            "units": [src_c],
            "src_set_sha256": "synthetic",
        }

        lines = ["# Trial D Corpus Comparator Pre-Fix Escape vs Post-Fix Fail-Closed Proof\n"]
        all_ok = True

        cases = [
            ("F1_both_exit0_no_object", w_no_obj, w_no_obj, True),
            ("F2_both_exit0_empty_0byte_object", w_empty_obj, w_empty_obj, True),
            ("F3_both_exit0_non_elf_garbage", w_bad_elf, w_bad_elf, True),
            ("F4_valid_vs_exit0_no_object", d0, w_no_obj, False),
            ("F5_valid_vs_exit0_empty_object", d0, w_empty_obj, False),
            ("P1_honest_d0_vs_d0_control", d0, d0, False),
        ]

        for cname, bin_a, bin_b, expect_pre_escape in cases:
            pre_a = pre.run_one_corpus(bin_a, corpus, "-O0", 1)
            pre_b = pre.run_one_corpus(bin_b, corpus, "-O0", 1)
            pre_eq = pre_a["ok"] and pre_b["ok"] and pre_a["sha256"] == pre_b["sha256"] and pre_a["bytes"] == pre_b["bytes"]

            post_a = post.run_one_corpus(bin_a, corpus, "-O0", 1)
            post_b = post.run_one_corpus(bin_b, corpus, "-O0", 1)
            post_eq = (
                post_a["ok"] and post_b["ok"]
                and post_a["objs"] == post_a["units"] and post_b["objs"] == post_b["units"]
                and post_a["bytes"] > 0 and post_a["bytes"] == post_b["bytes"]
                and post_a["sha256"] == post_b["sha256"]
            )

            is_positive = cname.startswith("P1_")
            if is_positive:
                ok_case = post_eq and post_a["ok"] and post_b["ok"]
            else:
                ok_case = (not post_eq) and ((not post_a["ok"]) or (not post_b["ok"]))
                if expect_pre_escape:
                    ok_case = ok_case and pre_eq

            all_ok = all_ok and ok_case
            lines.append(f"## {cname}")
            lines.append(f"  PRE-FIX  (run_trial_d_checks.py)   : armA_ok={pre_a['ok']} objs={pre_a['objs']} bytes={pre_a['bytes']} | armB_ok={pre_b['ok']} objs={pre_b['objs']} bytes={pre_b['bytes']} => pair_pass={pre_eq}" + ("  [PRE-FIX ESCAPE CONFIRMED]" if (not is_positive and pre_eq) else ""))
            lines.append(f"  POST-FIX (run_trial_d_checks_v2.py): armA_ok={post_a['ok']} objs={post_a['objs']} bytes={post_a['bytes']} err={post_a['err']!r} | armB_ok={post_b['ok']} objs={post_b['objs']} bytes={post_b['bytes']} err={post_b['err']!r} => pair_pass={post_eq}")
            lines.append(f"  VERDICT: {'PASS' if ok_case else 'FAIL'}\n")

        lines.append(f"=== CORPORA COMPARATOR PRE/POST FAULT PROOF: {'PASS' if all_ok else 'FAIL'} ===")
        os.makedirs(os.path.dirname(out_p), exist_ok=True)
        with open(out_p, "w", encoding="utf-8") as f:
            f.write("\n".join(lines) + "\n")
        print("\n".join(lines))
        sys.exit(0 if all_ok else 1)
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    main()
