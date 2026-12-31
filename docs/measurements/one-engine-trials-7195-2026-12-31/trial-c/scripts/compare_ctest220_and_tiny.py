#!/usr/bin/env python3
"""
Trial C (#7195) hardened per-process correctness comparator for ctest220 (220 separate processes,
NEVER batched) and tiny_int_x.c (`int x;\n`), at BOTH default plain and explicit -O0.

Compares 5 drivers:
  1. frozen_cc  (A6_committed, unmodified frozen buster-cc, no prefix)
  2. fresh_cc   (A6, fresh same-day wf_layout buster-cc, no prefix)
  3. c0_a4r     (trial-a/bins/a4r/buster-cc, no prefix)
  4. c1         (trial-c/bins/c1/buster, with real extra argv[1] = "cc")
  5. c2         (trial-c/bins/c2/buster, with real extra argv[1] = "cc")

Hardened fail-closed invariants:
  - Rejects duplicate paths/basenames or wrong unit count (!= 220 for ctest220).
  - Rejects ANY non-zero exit status (ALL 220 ctest220 units and tiny_int_x.c MUST be ACCEPTED
    with rc == 0 — two identically failing builds are REJECTED, never marked PASS).
  - Rejects missing, non-regular, empty (< 64 B), or non-ELF (\x7fELF) output objects (catches
    fake-success programs exiting 0 without writing a valid object).
  - Preserves raw exit status, stdout, stderr (zero normalization), output object size/SHA-256,
    full 220-file input hash manifest, and exact argv arity / byte-length parity audit.
"""
import argparse
import concurrent.futures
import hashlib
import os
import stat
import subprocess
import sys
import tempfile

ROOT = os.getcwd()
TA = os.path.join(ROOT, "build/evidence-7195/trial-a")
TC = os.path.join(ROOT, "build/evidence-7195/trial-c")
CTEST_DIR = "<INPUTS>/c-testsuite/tests/single-exec"

DEFAULT_DRIVERS = [
    ("frozen_cc", os.path.join(TA, "bins/a6_committed/buster-cc"), []),
    ("fresh_cc",  os.path.join(TA, "bins/a6/buster-cc"),           []),
    ("c0_a4r",    os.path.join(TA, "bins/a4r/buster-cc"),          []),
    ("c1",        os.path.join(TC, "bins/c1/buster"),              ["cc"]),
    ("c2",        os.path.join(TC, "bins/c2/buster"),              ["cc"]),
]

def sha256_bytes(b):
    return hashlib.sha256(b).hexdigest()

def sha256_file(p):
    return sha256_bytes(open(p, "rb").read())

def run_one_unit(args):
    uid, src_path, mode_name, base_flags, td, drivers = args
    env = dict(os.environ)
    env["SOURCE_DATE_EPOCH"] = "1700000000"
    res = {}
    for dname, dbin, prefix in drivers:
        out_o = os.path.join(td, f"{mode_name}_{uid}_{dname}.o")
        if os.path.lexists(out_o):
            os.unlink(out_o)
        cmd = [dbin] + prefix + base_flags + [src_path, "-o", out_o]
        p = subprocess.run(cmd, env=env, capture_output=True)
        exists = os.path.lexists(out_o)
        is_reg = False
        obj_sz = -1
        obj_sha = "-"
        is_elf = False
        if exists:
            st = os.lstat(out_o)
            is_reg = stat.S_ISREG(st.st_mode)
            if is_reg:
                raw = open(out_o, "rb").read()
                obj_sz = len(raw)
                obj_sha = sha256_bytes(raw)
                is_elf = (obj_sz >= 64 and raw[:4] == b"\x7fELF")
            os.unlink(out_o)
        valid_accept = (p.returncode == 0 and exists and is_reg and is_elf)
        res[dname] = {
            "rc": p.returncode,
            "stdout_sha": sha256_bytes(p.stdout),
            "stdout_len": len(p.stdout),
            "stderr_sha": sha256_bytes(p.stderr),
            "stderr_len": len(p.stderr),
            "obj_exists": exists,
            "obj_reg": is_reg,
            "obj_elf": is_elf,
            "obj_sz": obj_sz,
            "obj_sha": obj_sha,
            "valid_accept": valid_accept,
            "argc": len(cmd),
            "argv_bytes": sum(len(a) + 1 for a in cmd),
        }
    return uid, src_path, mode_name, res

def evaluate_unit_row(res, drivers):
    """Fail-closed per-unit evaluator: requires ALL drivers accepted with valid ELF AND byte-equal."""
    ref_name = drivers[0][0]
    ref = res[ref_name]
    all_accepted_elf = all(res[d][ "valid_accept" ] for d, _, _ in drivers)
    all_equal = True
    for dname, _, _ in drivers[1:]:
        r = res[dname]
        if (r["rc"] != ref["rc"] or r["obj_exists"] != ref["obj_exists"] or
            r["obj_elf"] != ref["obj_elf"] or r["obj_sz"] != ref["obj_sz"] or
            r["obj_sha"] != ref["obj_sha"] or r["stdout_sha"] != ref["stdout_sha"] or
            r["stderr_sha"] != ref["stderr_sha"]):
            all_equal = False
    return all_accepted_elf, (all_accepted_elf and all_equal)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out-dir", default=os.path.join(TC, "matrices"))
    ap.add_argument("--c1", default=os.path.join(TC, "bins/c1/buster"))
    ap.add_argument("--c2", default=os.path.join(TC, "bins/c2/buster"))
    ap.add_argument("--list-file", default="")
    ap.add_argument("--override-all-drivers", default="", help="Fault-test only: replace all 5 drivers with this path")
    ap.add_argument("--only-tiny", action="store_true", help="Fault-test only: run tiny_default only")
    args = ap.parse_args()

    out_dir = os.path.abspath(args.out_dir)
    os.makedirs(out_dir, exist_ok=True)

    if args.override_all_drivers:
        ov = os.path.abspath(args.override_all_drivers)
        drivers = [(n, ov, pfx) for (n, _, pfx) in DEFAULT_DRIVERS]
    else:
        drivers = [
            ("frozen_cc", os.path.abspath(os.path.join(TA, "bins/a6_committed/buster-cc")), []),
            ("fresh_cc",  os.path.abspath(os.path.join(TA, "bins/a6/buster-cc")),           []),
            ("c0_a4r",    os.path.abspath(os.path.join(TA, "bins/a4r/buster-cc")),          []),
            ("c1",        os.path.abspath(args.c1),                                         ["cc"]),
            ("c2",        os.path.abspath(args.c2),                                         ["cc"]),
        ]

    if args.list_file:
        ctest_files = [l.strip() for l in open(args.list_file, encoding="utf-8") if l.strip() and not l.startswith("#")]
    else:
        ctest_files = sorted(
            os.path.join(CTEST_DIR, f)
            for f in os.listdir(CTEST_DIR)
            if f.endswith(".c") and os.path.isfile(os.path.join(CTEST_DIR, f))
        )

    # Strict uniqueness & count enforcement (fail closed on duplicates or wrong count!)
    if len(ctest_files) != 220:
        print(f"HARNESS_ERROR: expected 220 ctest220 files, got {len(ctest_files)}", file=sys.stderr)
        sys.exit(2)
    seen_paths = set()
    seen_bases = set()
    for fp in ctest_files:
        bn = os.path.basename(fp)
        if fp in seen_paths or bn in seen_bases:
            print(f"HARNESS_ERROR: duplicate ctest220 input detected: {fp}", file=sys.stderr)
            sys.exit(2)
        if not os.path.isabs(fp) or not os.path.isfile(fp) or os.path.getsize(fp) <= 0:
            print(f"HARNESS_ERROR: missing, relative, or empty input: {fp}", file=sys.stderr)
            sys.exit(2)
        seen_paths.add(fp)
        seen_bases.add(bn)

    tiny_c = os.path.join(out_dir, "tiny_int_x.c")
    open(tiny_c, "w", encoding="utf-8").write("int x;\n")

    manifest_path = os.path.join(out_dir, "ctest220-and-tiny-inputs.sha256")
    with open(manifest_path, "w", encoding="utf-8") as mf:
        mf.write("# Trial C pinned inputs: 220 unique c-testsuite single-exec files + tiny_int_x.c\n")
        mf.write(f"{sha256_file(tiny_c)}  {os.path.getsize(tiny_c):6d}  tiny_int_x.c\n")
        for f in ctest_files:
            mf.write(f"{sha256_file(f)}  {os.path.getsize(f):6d}  {os.path.basename(f)}\n")

    modes = [("tiny_default", [tiny_c], ["-c"])] if args.only_tiny else [
        ("ctest220_default",  ctest_files, ["-w", "-c"]),
        ("ctest220_O0",       ctest_files, ["-w", "-O0", "-c"]),
        ("ctest220_now_def",  ctest_files, ["-c"]),
        ("tiny_default",      [tiny_c],    ["-c"]),
        ("tiny_O0",           [tiny_c],    ["-O0", "-c"]),
    ]

    summary_lines = []
    def sl(s=""):
        summary_lines.append(s)
        print(s)

    sl("# Trial C Hardened Per-Process Correctness Matrix (ctest220 separate-process + tiny_int_x.c)")
    sl("# Drivers: frozen_cc (A6_committed), fresh_cc (A6), c0_a4r (A4R), c1 (+argv[1]='cc'), c2 (+argv[1]='cc')")
    sl("# Environment: SOURCE_DATE_EPOCH=1700000000; ZERO normalization; ALL units MUST be accepted (rc==0, regular ELF >= 64 B).")
    sl("# Execution model: 1 SEPARATE compiler process per file (NEVER batched); strict 220-file uniqueness enforced.")
    sl("\n## Driver Binaries & SHA-256")
    for dname, dbin, prefix in drivers:
        sl(f"  {dname:10s}: prefix={prefix!r:8s} size={os.path.getsize(dbin):7d} B  sha256={sha256_file(dbin)}  path={os.path.relpath(dbin, ROOT)}")

    overall_ok = True
    harness_fault = False
    with tempfile.TemporaryDirectory(prefix="tc_perproc_v2_") as td:
        for mode_name, files, base_flags in modes:
            tasks = [(f"{idx:03d}_{os.path.basename(fp)}", fp, mode_name, base_flags, td, drivers) for idx, fp in enumerate(files)]
            rows = []
            with concurrent.futures.ThreadPoolExecutor(max_workers=4) as ex:
                for row in ex.map(run_one_unit, tasks):
                    rows.append(row)

            tsv_path = os.path.join(out_dir, f"perproc-{mode_name}.tsv")
            exact_all5 = 0
            all5_valid_acc = 0
            mismatches = []
            invalid_or_rejected = []
            stderr_nonempty = 0
            with open(tsv_path, "w", encoding="utf-8") as tf:
                hdr = ["unit", "input_sha256", "all5_valid_accept_elf", "all5_exact"]
                for dname, _, _ in drivers:
                    hdr += [f"{dname}_rc", f"{dname}_elf", f"{dname}_obj_sz", f"{dname}_obj_sha", f"{dname}_out_sha", f"{dname}_err_sha"]
                tf.write("\t".join(hdr) + "\n")
                for uid, fp, _, res in rows:
                    ref = res[drivers[0][0]]
                    if ref["stderr_len"] > 0:
                        stderr_nonempty += 1
                    valid_acc, eq = evaluate_unit_row(res, drivers)
                    if valid_acc:
                        all5_valid_acc += 1
                    else:
                        invalid_or_rejected.append((uid, res))
                    if eq:
                        exact_all5 += 1
                    else:
                        mismatches.append((uid, res))
                    cols = [uid, sha256_file(fp), "1" if valid_acc else "0", "1" if eq else "0"]
                    for dname, _, _ in drivers:
                        r = res[dname]
                        cols += [str(r["rc"]), "1" if r["obj_elf"] else "0", str(r["obj_sz"]), r["obj_sha"], r["stdout_sha"], r["stderr_sha"]]
                    tf.write("\t".join(cols) + "\n")

            ok = (all5_valid_acc == len(files) and exact_all5 == len(files) and len(mismatches) == 0)
            if invalid_or_rejected:
                harness_fault = True
            overall_ok = overall_ok and ok
            r0 = rows[0][3]
            sl(f"\n## Mode: {mode_name} (flags={base_flags}, files={len(files)}, separate_processes={len(files)*len(drivers)})")
            sl(f"  all5_valid_accept_elf={all5_valid_acc}/{len(files)} rejected_or_invalid={len(invalid_or_rejected)} units_with_nonempty_stderr={stderr_nonempty}")
            sl(f"  ALL-5 ACCEPTED & EXACT MATCH: {exact_all5}/{len(files)} (mismatches={len(mismatches)}) -> {'PASS' if ok else 'FAIL'}")
            sl(f"  Sample arity (unit 0): frozen_cc argc={r0['frozen_cc']['argc']} | c0_a4r argc={r0['c0_a4r']['argc']} | c1 argc={r0['c1']['argc']} (+1 'cc') | c2 argc={r0['c2']['argc']} (+1 'cc')")
            if mode_name.startswith("tiny"):
                sl(f"  tiny_int_x.o exact size={r0['frozen_cc']['obj_sz']} B elf={r0['frozen_cc']['obj_elf']} sha256={r0['frozen_cc']['obj_sha']}")
            for uid, res in (invalid_or_rejected + mismatches)[:10]:
                sl(f"  FAIL {uid}: " + ", ".join(f"{d}:rc={res[d]['rc']},elf={res[d]['obj_elf']},sz={res[d]['obj_sz']},obj={res[d]['obj_sha'][:12]}" for d, _, _ in drivers))

    verdict = "PASS" if overall_ok else ("HARNESS_FAIL_INVALID_OR_REJECTED" if harness_fault else "MISMATCH_FAIL")
    sl(f"\n=== TRIAL C PER-PROCESS MATRIX OVERALL: {verdict} ===")
    open(os.path.join(out_dir, "ctest220-and-tiny-summary.txt"), "w", encoding="utf-8").write("\n".join(summary_lines) + "\n")
    sys.exit(0 if overall_ok else (2 if harness_fault else 1))

if __name__ == "__main__":
    main()
