#!/usr/bin/env python3
"""
Trial C (#7195) per-process correctness comparator for ctest220 (220 separate processes,
NEVER batched) and tiny_int_x.c (`int x;\n`), at BOTH default plain and explicit -O0.

Compares 5 drivers:
  1. frozen_cc  (A6_committed, unmodified frozen buster-cc, no prefix)
  2. fresh_cc   (A6, fresh same-day wf_layout buster-cc, no prefix)
  3. c0_a4r     (trial-a/bins/a4r/buster-cc, no prefix)
  4. c1         (trial-c/bins/c1/buster, with real extra argv[1] = "cc")
  5. c2         (trial-c/bins/c2/buster, with real extra argv[1] = "cc")

Preserves raw exit status, stdout, stderr (zero normalization), output object existence/size/SHA-256,
full 220-file input hash manifest, and exact argv arity / byte-length parity audit.
"""
import concurrent.futures
import hashlib
import os
import subprocess
import sys
import tempfile

ROOT = os.getcwd()
TA = os.path.join(ROOT, "build/evidence-7195/trial-a")
TC = os.path.join(ROOT, "build/evidence-7195/trial-c")
CTEST_DIR = "<INPUTS>/c-testsuite/tests/single-exec"

DRIVERS = [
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
    uid, src_path, mode_name, base_flags, td = args
    env = dict(os.environ)
    env["SOURCE_DATE_EPOCH"] = "1700000000"
    res = {}
    for dname, dbin, prefix in DRIVERS:
        out_o = os.path.join(td, f"{mode_name}_{uid}_{dname}.o")
        if os.path.exists(out_o):
            os.unlink(out_o)
        cmd = [dbin] + prefix + base_flags + [src_path, "-o", out_o]
        p = subprocess.run(cmd, env=env, capture_output=True)
        exists = os.path.exists(out_o)
        obj_sz = os.path.getsize(out_o) if exists else -1
        obj_sha = sha256_file(out_o) if exists else "-"
        if exists:
            os.unlink(out_o)
        res[dname] = {
            "rc": p.returncode,
            "stdout_sha": sha256_bytes(p.stdout),
            "stdout_len": len(p.stdout),
            "stderr_sha": sha256_bytes(p.stderr),
            "stderr_len": len(p.stderr),
            "stderr_raw": p.stderr.decode("utf-8", errors="replace"),
            "obj_exists": exists,
            "obj_sz": obj_sz,
            "obj_sha": obj_sha,
            "argc": len(cmd),
            "argv_bytes": sum(len(a) + 1 for a in cmd),
        }
    return uid, src_path, mode_name, res

def main():
    os.makedirs(os.path.join(TC, "matrices"), exist_ok=True)
    # Collect exact sorted 220 pinned c-testsuite files matching corpora.h
    ctest_files = sorted(
        os.path.join(CTEST_DIR, f)
        for f in os.listdir(CTEST_DIR)
        if f.endswith(".c") and os.path.isfile(os.path.join(CTEST_DIR, f))
    )
    assert len(ctest_files) == 220, f"Expected 220 ctest files, got {len(ctest_files)}"

    # Write tiny_int_x.c inside trial-c/matrices/ (reproducible input)
    tiny_c = os.path.join(TC, "matrices/tiny_int_x.c")
    open(tiny_c, "w", encoding="utf-8").write("int x;\n")

    # Save full input manifest (220 ctest files + tiny_int_x.c)
    manifest_path = os.path.join(TC, "matrices/ctest220-and-tiny-inputs.sha256")
    with open(manifest_path, "w", encoding="utf-8") as mf:
        mf.write(f"# Trial C pinned inputs: 220 c-testsuite single-exec files + tiny_int_x.c\n")
        mf.write(f"{sha256_file(tiny_c)}  {os.path.getsize(tiny_c):6d}  tiny_int_x.c\n")
        for f in ctest_files:
            mf.write(f"{sha256_file(f)}  {os.path.getsize(f):6d}  {os.path.basename(f)}\n")

    # Also compute exact ctest220 corpus hash check
    modes = [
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

    sl("# Trial C Per-Process Correctness Matrix (ctest220 separate-process + tiny_int_x.c)")
    sl("# Drivers: frozen_cc (A6_committed), fresh_cc (A6), c0_a4r (A4R), c1 (+argv[1]='cc'), c2 (+argv[1]='cc')")
    sl("# Environment: SOURCE_DATE_EPOCH=1700000000; ZERO normalization of stdout/stderr/exit/object bytes.")
    sl("# Execution model: 1 SEPARATE compiler process per file (NEVER batched).")
    sl("\n## Driver Binaries & SHA-256")
    for dname, dbin, prefix in DRIVERS:
        sl(f"  {dname:10s}: prefix={prefix!r:8s} size={os.path.getsize(dbin):7d} B  sha256={sha256_file(dbin)}  path={os.path.relpath(dbin, ROOT)}")

    overall_ok = True
    with tempfile.TemporaryDirectory(prefix="tc_perproc_") as td:
        for mode_name, files, base_flags in modes:
            tasks = [(f"{idx:03d}_{os.path.basename(fp)}", fp, mode_name, base_flags, td) for idx, fp in enumerate(files)]
            rows = []
            with concurrent.futures.ThreadPoolExecutor(max_workers=4) as ex:
                for row in ex.map(run_one_unit, tasks):
                    rows.append(row)

            tsv_path = os.path.join(TC, f"matrices/perproc-{mode_name}.tsv")
            exact_all5 = 0
            mismatches = []
            acc_count = 0
            rej_count = 0
            stderr_nonempty = 0
            with open(tsv_path, "w", encoding="utf-8") as tf:
                hdr = ["unit", "input_sha256", "all5_exact"]
                for dname, _, _ in DRIVERS:
                    hdr += [f"{dname}_rc", f"{dname}_obj_sz", f"{dname}_obj_sha", f"{dname}_out_sha", f"{dname}_err_sha"]
                tf.write("\t".join(hdr) + "\n")
                for uid, fp, _, res in rows:
                    ref = res["frozen_cc"]
                    if ref["rc"] == 0:
                        acc_count += 1
                    else:
                        rej_count += 1
                    if ref["stderr_len"] > 0:
                        stderr_nonempty += 1
                    eq = True
                    for dname, _, _ in DRIVERS[1:]:
                        r = res[dname]
                        if (r["rc"] != ref["rc"] or r["obj_exists"] != ref["obj_exists"] or
                            r["obj_sz"] != ref["obj_sz"] or r["obj_sha"] != ref["obj_sha"] or
                            r["stdout_sha"] != ref["stdout_sha"] or r["stderr_sha"] != ref["stderr_sha"]):
                            eq = False
                    if eq:
                        exact_all5 += 1
                    else:
                        mismatches.append((uid, res))
                    cols = [uid, sha256_file(fp), "1" if eq else "0"]
                    for dname, _, _ in DRIVERS:
                        r = res[dname]
                        cols += [str(r["rc"]), str(r["obj_sz"]), r["obj_sha"], r["stdout_sha"], r["stderr_sha"]]
                    tf.write("\t".join(cols) + "\n")

            ok = (len(mismatches) == 0)
            overall_ok = overall_ok and ok
            # Record sample arity/byte lengths from first unit
            r0 = rows[0][3]
            sl(f"\n## Mode: {mode_name} (flags={base_flags}, files={len(files)}, separate_processes={len(files)*len(DRIVERS)})")
            sl(f"  accepted={acc_count} rejected={rej_count} units_with_nonempty_stderr={stderr_nonempty}")
            sl(f"  ALL-5 EXACT MATCH: {exact_all5}/{len(files)} (mismatches={len(mismatches)}) -> {'PASS' if ok else 'FAIL'}")
            sl(f"  Sample arity (unit 0): frozen_cc argc={r0['frozen_cc']['argc']} | c0_a4r argc={r0['c0_a4r']['argc']} | c1 argc={r0['c1']['argc']} (+1 'cc') | c2 argc={r0['c2']['argc']} (+1 'cc')")
            if mode_name.startswith("tiny"):
                sl(f"  tiny_int_x.o exact size={r0['frozen_cc']['obj_sz']} B sha256={r0['frozen_cc']['obj_sha']}")
            for uid, res in mismatches[:10]:
                sl(f"  MISMATCH {uid}: " + ", ".join(f"{d}:rc={res[d]['rc']},obj={res[d]['obj_sha'][:12]},err={res[d]['stderr_sha'][:12]}" for d, _, _ in DRIVERS))

    sl("\n## Stack & Environment Parity Note for Future 9700X Measurements")
    sl("  - C1 and C2 pass one extra literal argv[1]='cc' (+1 pointer = +8 B in argv[], +3 B string 'cc\\0' = +11 B initial stack delta")
    sl("    before path-length differences). When paired via `wf_bench --pair --copies N --copy-dir /dev/shm/... --equalize-stack`,")
    sl("    all copies share identical basename length (`copy_dir/c00`..`cNN`) AND `wfb_pair_env_setup()` pads the shorter-stack arm's")
    sl("    environment (`BUSTER_STACK_PAD=...`) to equalize initial Linux stack footprint to the exact byte.")
    sl(f"\n=== TRIAL C PER-PROCESS MATRIX OVERALL: {'PASS' if overall_ok else 'FAIL'} ===")

    open(os.path.join(TC, "matrices/ctest220-and-tiny-summary.txt"), "w", encoding="utf-8").write("\n".join(summary_lines) + "\n")
    sys.exit(0 if overall_ok else 1)

if __name__ == "__main__":
    main()
