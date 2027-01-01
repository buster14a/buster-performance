#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""Trial A (#7195) all-pad object, status, and stdout/stderr equivalence corroborator.

Deduplicates all 128 padded binaries (8 sweeps x 2 arms x 8 pads) by (sha256, corpora, flag),
verifies every binary SHA against each sweep's manifest, executes check_sweep_corpora with
SOURCE_DATE_EPOCH=1700000000 and the exact sweep flag (-O0) in parallel across granted cores,
and cross-checks all 8 comparisons across all 8 pads (plus negative controls).
"""
import argparse
import concurrent.futures
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ALL8 = "sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk"
SQSH = "sqlite3,shell"

SWEEP_SPECS = [
    ("1-a4r-vs-a6", "A6", "A4R", ALL8, "-O0", "-O0", True),
    ("2-a4-vs-a6", "A6", "A4", ALL8, "-O0", "-O0", True),
    ("3-a4r-vs-a6_committed", "A6_committed", "A4R", ALL8, "-O0", "-O0", True),
    ("4-a6-vs-a6_committed", "A6_committed", "A6", SQSH, "-O0", "-O0", True),
    ("5-a5-vs-a6", "A6", "A5", SQSH, "-O0", "-O0", True),
    ("6-a4r-vs-a5", "A5", "A4R", SQSH, "-O0", "-O0", True),
    ("7-a2b-vs-a6", "A6", "A2b", SQSH, "-O0", "-O0", True),
    ("8-a1-vs-a6", "A6", "A1", SQSH, "-O0", "-O0", False),
]
PADS = ["0", "528", "1056", "1584", "2112", "2640", "3168", "3696"]


def sha256_file(p: Path) -> str:
    h = hashlib.sha256()
    with p.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def parse_manifest_bins(mpath: Path) -> dict[str, str]:
    out = {}
    for ln in mpath.read_text(encoding="utf-8").splitlines()[1:]:
        parts = ln.split()
        if len(parts) == 2 and parts[1].startswith(("base/", "head/")):
            out[parts[1]] = parts[0]
    return out


def run_one_binary(checker: Path, inputs: Path, bin_path: Path, only: str, flag: str, epoch: str, check_machine: bool) -> dict:
    with tempfile.TemporaryDirectory(prefix="chk7195_") as td:
        env = os.environ.copy()
        env["SOURCE_DATE_EPOCH"] = epoch
        cmd = [str(checker.resolve()), str(inputs.resolve()), td, only, flag, str(bin_path.resolve()), "1" if check_machine else "0"]
        p = subprocess.run(cmd, env=env, text=True, capture_output=True)
        rows = {}
        header = ""
        for ln in p.stdout.splitlines():
            if ln.startswith("# "):
                header = ln
                continue
            cols = ln.split("\t")
            if len(cols) >= 11:
                c = cols[0]
                rows[c] = {
                    "status": cols[1],
                    "rc": cols[2],
                    "in": cols[3],
                    "mhdr": cols[4],
                    "units": cols[5],
                    "objs": cols[6],
                    "bytes": cols[7],
                    "sha256": cols[8],
                    "out": cols[9],
                    "err": cols[10],
                }
        return {"rc": p.returncode, "header": header, "rows": rows, "stderr": p.stderr.strip()}


def run_negative_controls(checker: Path, inputs: Path, ref_bin: Path, epoch: str) -> list[str]:
    """Prove check_sweep_corpora rejects (1) rc=0 with no object, (2) rc=0 with non-ELF/empty object, (3) nonzero exit."""
    logs = []
    with tempfile.TemporaryDirectory(prefix="chk7195_neg_") as td:
        tdp = Path(td)
        # Control 1: wrapper exits 0 without writing any object
        f1 = tdp / "fake_no_obj.sh"
        f1.write_text("#!/bin/sh\nexit 0\n", encoding="utf-8")
        f1.chmod(0o755)
        r1 = run_one_binary(checker, inputs, f1, "shell", "-O0", epoch, False)
        assert r1["rc"] != 0 and r1["rows"]["shell"]["status"] == "OBJ_INVALID", f"N1 escaped: {r1}"
        logs.append(f"[PASS] NEG1_rc0_no_object_REFUSED: rc={r1['rc']} row={r1['rows']['shell']['status']} objs={r1['rows']['shell']['objs']}")

        # Control 2: wrapper exits 0 writing non-ELF garbage to -o
        f2 = tdp / "fake_non_elf.sh"
        f2.write_text(
            "#!/bin/sh\n"
            "out=''\n"
            "while [ $# -gt 0 ]; do\n"
            "  if [ \"$1\" = '-o' ]; then shift; out=\"$1\"; fi\n"
            "  shift\n"
            "done\n"
            "printf 'NOT_AN_ELF_FILE_PADDING_PADDING_PADDING_PADDING_PADDING_PADDING_PADDING_1234' > \"$out\"\n"
            "exit 0\n",
            encoding="utf-8",
        )
        f2.chmod(0o755)
        r2 = run_one_binary(checker, inputs, f2, "shell", "-O0", epoch, False)
        assert r2["rc"] != 0 and r2["rows"]["shell"]["status"] == "OBJ_INVALID", f"N2 escaped: {r2}"
        logs.append(f"[PASS] NEG2_rc0_non_elf_REFUSED: rc={r2['rc']} row={r2['rows']['shell']['status']}")

        # Control 3: wrapper exits 1
        f3 = tdp / "fake_fail.sh"
        f3.write_text("#!/bin/sh\necho 'simulated error' >&2\nexit 1\n", encoding="utf-8")
        f3.chmod(0o755)
        r3 = run_one_binary(checker, inputs, f3, "shell", "-O0", epoch, False)
        assert r3["rc"] != 0 and r3["rows"]["shell"]["status"] == "FAIL", f"N3 escaped: {r3}"
        logs.append(f"[PASS] NEG3_rc1_fail_REFUSED: rc={r3['rc']} row={r3['rows']['shell']['status']} err={r3['rows']['shell']['err']}")

        # Control 4: positive honest reference
        r4 = run_one_binary(checker, inputs, ref_bin, "shell", "-O0", epoch, False)
        assert r4["rc"] == 0 and r4["rows"]["shell"]["status"] == "OK", f"POS4 failed: {r4}"
        logs.append(f"[PASS] POS4_honest_ref_OK: rc={r4['rc']} bytes={r4['rows']['shell']['bytes']} sha={r4['rows']['shell']['sha256'][:16]}...")
    return logs


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--sweeps-dir", type=Path, required=True)
    ap.add_argument("--checker", type=Path, required=True)
    ap.add_argument("--inputs", type=Path, required=True)
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--epoch", default="1700000000")
    ap.add_argument("--jobs", type=int, default=4)
    args = ap.parse_args()

    # 1. Inventory all 128 sweep binaries & verify against each sweep's manifest
    all_entries = []  # (sweep_key, side, arm, pad, rel_bin, sha, corpora, flag)
    unique_jobs = {}  # sha -> {"bin": Path, "arm": str, "pad": str, "corpora": set[str], "flag": str, "uses": list[str]}

    for key, base_arm, head_arm, corpora_csv, bflag, hflag, expect_eq in SWEEP_SPECS:
        sdir = args.sweeps_dir / key
        mbins = parse_manifest_bins(sdir / "manifest")
        assert len(mbins) == 16, f"{key}: expected 16 manifest binaries, got {len(mbins)}"
        cset = set(corpora_csv.split(","))
        for side, arm, flag in (("base", base_arm, bflag), ("head", head_arm, hflag)):
            for p in PADS:
                rel = f"{side}/p{p}/buster-cc"
                bpath = sdir / rel
                assert bpath.is_file(), f"missing {bpath}"
                sha = sha256_file(bpath)
                assert mbins.get(rel) == sha, f"{key}/{rel}: SHA mismatch vs manifest"
                all_entries.append((key, side, arm, p, rel, sha, corpora_csv, flag))
                if sha not in unique_jobs:
                    unique_jobs[sha] = {
                        "bin": bpath, "arm": arm, "pad": p, "corpora": set(cset), "flag": flag,
                        "uses": [f"{key}:{side}/p{p}({arm})"],
                    }
                else:
                    unique_jobs[sha]["corpora"] |= cset
                    unique_jobs[sha]["uses"].append(f"{key}:{side}/p{p}({arm})")

    assert len(all_entries) == 128
    # Sort unique jobs deterministically
    ordered_shas = sorted(unique_jobs.keys(), key=lambda s: (unique_jobs[s]["arm"], int(unique_jobs[s]["pad"])))

    # Check negative controls first
    first_bin = unique_jobs[ordered_shas[0]]["bin"]
    neg_logs = run_negative_controls(args.checker, args.inputs, first_bin, args.epoch)

    # Also capture machine headers once on the first 8-corpus binary
    mhdr_sha = next(s for s in ordered_shas if len(unique_jobs[s]["corpora"]) == 8)

    # 2. Execute all deduplicated padded binaries in parallel across granted cores
    results = {}
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as ex:
        futs = {}
        for sha in ordered_shas:
            job = unique_jobs[sha]
            # Preserve canonical order
            only_list = [c for c in ALL8.split(",") if c in job["corpora"]]
            only_csv = ",".join(only_list)
            futs[ex.submit(run_one_binary, args.checker, args.inputs, job["bin"], only_csv, job["flag"], args.epoch, sha == mhdr_sha)] = sha
        for fut in concurrent.futures.as_completed(futs):
            sha = futs[fut]
            res = fut.result()
            assert res["rc"] == 0, f"check_sweep_corpora failed on {unique_jobs[sha]['arm']}@p{unique_jobs[sha]['pad']}: {res}"
            results[sha] = res

    # 3. Cross-check all 8 sweeps across all 8 pads
    ref_rows = results[mhdr_sha]["rows"]
    # Verify A6@p0..p3696 are mutually identical across all 8 pads, and match reference
    pair_lines = []
    for key, base_arm, head_arm, corpora_csv, bflag, hflag, expect_eq in SWEEP_SPECS:
        corpora = corpora_csv.split(",")
        eq_cells = 0
        diff_cells = 0
        diff_details = []
        for p in PADS:
            bsha = next(e[5] for e in all_entries if e[0] == key and e[1] == "base" and e[3] == p)
            hsha = next(e[5] for e in all_entries if e[0] == key and e[1] == "head" and e[3] == p)
            brows = results[bsha]["rows"]
            hrows = results[hsha]["rows"]
            for c in corpora:
                br = brows[c]
                hr = hrows[c]
                assert br["status"] == "OK" and hr["status"] == "OK"
                assert br["out"] == "out=0:e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", br
                assert hr["out"] == "out=0:e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", hr
                assert br["err"] == "err=0:e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", br
                assert hr["err"] == "err=0:e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", hr
                same = (br["sha256"] == hr["sha256"] and br["bytes"] == hr["bytes"] and br["objs"] == hr["objs"])
                if same:
                    eq_cells += 1
                else:
                    diff_cells += 1
                    if p == "0":
                        diff_details.append(f"{c}: base={br['bytes']} {br['sha256'][:16]} vs head={hr['bytes']} {hr['sha256'][:16]}")
        total_cells = len(PADS) * len(corpora)
        if expect_eq:
            assert eq_cells == total_cells and diff_cells == 0, f"{key}: expected {total_cells} byte-equal cells, got eq={eq_cells} diff={diff_cells}"
            verdict = f"EXACT_BYTE_EQUAL ({eq_cells}/{total_cells} pad x corpus cells; rc=0, stdout=0B, stderr=0B)"
        else:
            assert diff_cells == total_cells and eq_cells == 0, f"{key}: expected {total_cells} forced-capture diffs, got eq={eq_cells} diff={diff_cells}"
            verdict = f"DIAGNOSTIC_NON_BYTE_EQUAL ({diff_cells}/{total_cells} differ as expected for real forced-capture A1; rc=0, stdout=0B, stderr=0B; {'; '.join(diff_details)})"
        pair_lines.append(f"{key}\t{head_arm}/{base_arm}\t{bflag}/{hflag}\t{verdict}")

    # 4. Write comprehensive report
    out_lines = [
        "# Trial A (#7195) All-Pad Object, Status, and Output Equivalence Corroboration (minipc)",
        "",
        "## Provenance & Timing Boundary (Honest Label)",
        "- **Known BEFORE timing (preflight):** Pad-0 (`p0`) binaries of every Trial A arm (`A6`, `A6_committed`, `A4R`, `A4`, `A5`, `A2b`, `A1`) were verified on `minipc` and `benchpress` during Trial A preparation and Pad-0 PMU preflight/postflight (`counts-live`), plus all `16` binary SHA-256s per sweep were locked in each sweep's `manifest` and checked against `p0` of `known-arms-registry.tsv` before `--sweep send`.",
        "- **Checked AFTER timing (this corroboration):** ALL `56` deduplicated padded binaries covering ALL `128` sweep binaries (`8` sweeps × `2` arms × `8` pads `p0..p3696`) were verified here using `check_sweep_corpora.c` (compiled directly against `src/buster/tools/dev/corpora.h`, matching `bench_corpora.c:wfb_corpora_side_command` argv order verbatim with trailing `-O0` and `SOURCE_DATE_EPOCH=1700000000`).",
        "- Separate target-host (`benchpress`) `p0` corroboration against the exact uploaded `wavefront-inputs` tarball (with target system/frozen headers) is appended in `object-equivalence-benchpress-p0.txt`.",
        "",
        "## Negative & Positive Controls for `check_sweep_corpora`",
        *neg_logs,
        "",
        "## Corpus Input Integrity & Machine Headers (`minipc`)",
    ]
    for c in ALL8.split(","):
        r = ref_rows[c]
        out_lines.append(f"  {c:10s}  {r['in']}  {r['mhdr']}  {r['units']}  {r['objs']}  {r['bytes']}  {r['sha256']}  out={r['out'].split(':')[0]}B  err={r['err'].split(':')[0]}B")

    out_lines += [
        "",
        "## Pairwise All-8-Pad Verdicts (All 8 Trial A Sweeps)",
        "sweep_key\tpair\tflags\tverdict",
        *pair_lines,
        "",
        f"## Deduplicated Padded Binary Coverage ({len(ordered_shas)} Unique Binaries Covering {len(all_entries)} Sweep Slots)",
        "arm\tpad\tflag\tbinary_sha256\tcorpora_checked\tsqlite3_sha256\tshell_sha256\tused_in",
    ]
    for sha in ordered_shas:
        job = unique_jobs[sha]
        rows = results[sha]["rows"]
        c_list = ",".join(c for c in ALL8.split(",") if c in job["corpora"])
        out_lines.append(
            f"{job['arm']}\tp{job['pad']}\t{job['flag']}\t{sha}\t{c_list}\t"
            f"{rows['sqlite3']['sha256']}\t{rows['shell']['sha256']}\t{';'.join(job['uses'])}"
        )

    out_lines += [
        "",
        "## Full 8-Corpus Object Manifests Across All 32 Eight-Corpus Padded Binaries (A6, A6_committed, A4R, A4)",
        "arm\tpad\tcorpus\tstatus\tunits\tobjs\tbytes\tobject_manifest_sha256",
    ]
    for sha in ordered_shas:
        job = unique_jobs[sha]
        if len(job["corpora"]) == 8:
            rows = results[sha]["rows"]
            for c in ALL8.split(","):
                r = rows[c]
                out_lines.append(f"{job['arm']}\tp{job['pad']}\t{c}\t{r['status']}\t{r['units']}\t{r['objs']}\t{r['bytes']}\t{r['sha256']}")

    args.out.write_text("\n".join(out_lines) + "\n", encoding="utf-8")
    print(f"VERIFIED ALL {len(ordered_shas)} DEDUPLICATED PADDED BINARIES ({len(all_entries)} sweep slots) -> {args.out}")
    for ln in pair_lines:
        print(" ", ln)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
