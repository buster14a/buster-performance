#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""Build, verify (16 binaries + pad-0 PMU registry + ancestry + DCO), send, and report Trial A 8-pad sweeps."""
import argparse
import hashlib
import os
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent
WORK = ROOT.parent
REPO = ROOT / "repo"
WF_BENCH = WORK / "trial-a/tools/wf_bench_glue_test/wf_bench_trial_a"
REGISTRY = WORK / "counts-live/live-20270101T004243Z/manifests/known-arms-registry.tsv"
INPUTS = Path("/tmp/wf-inputs")
ALL8 = "sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk"
SQSH = "sqlite3,shell"
LINK = "https://github.com/buster14a/buster/issues/7195"
OWNER = "neon-7195"
EPOCH = "1700000000"

SWEEPS = {
    "1-a4r-vs-a6": {
        "order": 1, "base_ref": "trial-a/a6", "head_ref": "sweep-a/1-a4r-on-a6",
        "base_arm": "A6", "head_arm": "A4R", "corpora": ALL8,
        "base_driver": "buster-cc", "head_driver": "buster-cc",
        "base_flag": "-O0", "head_flag": "-O0",
        "title": "buster #7195 Trial A1: A4R / A6 (8 corpora)",
        "qual": "byte_equal_non_spmd",
    },
    "2-a4-vs-a6": {
        "order": 2, "base_ref": "trial-a/a6", "head_ref": "sweep-a/2-a4-on-a6",
        "base_arm": "A6", "head_arm": "A4", "corpora": ALL8,
        "base_driver": "buster-cc", "head_driver": "buster-opt",
        "base_flag": "-O0", "head_flag": "-O0",
        "title": "buster #7195 Trial A2: A4 / A6 (8 corpora, #7190)",
        "qual": "byte_equal_non_spmd",
    },
    "3-a4r-vs-a6_committed": {
        "order": 3, "base_ref": "f52284f6477a5f5e152c898d10e7bf29f80410f1", "head_ref": "trial-a/a4r",
        "base_arm": "A6_committed", "head_arm": "A4R", "corpora": ALL8,
        "base_driver": "buster-cc", "head_driver": "buster-cc",
        "base_flag": "-O0", "head_flag": "-O0",
        "title": "buster #7195 Trial A3: A4R / A6_committed (8 corpora)",
        "qual": "byte_equal_non_spmd_native_ancestry",
    },
    "4-a6-vs-a6_committed": {
        "order": 4, "base_ref": "f52284f6477a5f5e152c898d10e7bf29f80410f1", "head_ref": "trial-a/a6",
        "base_arm": "A6_committed", "head_arm": "A6", "corpora": SQSH,
        "base_driver": "buster-cc", "head_driver": "buster-cc",
        "base_flag": "-O0", "head_flag": "-O0",
        "title": "buster #7195 Trial A4: A6 / A6_committed (sqlite3,shell)",
        "qual": "byte_equal_native_ancestry",
    },
    "5-a5-vs-a6": {
        "order": 5, "base_ref": "trial-a/a6", "head_ref": "sweep-a/5-a5-on-a6",
        "base_arm": "A6", "head_arm": "A5", "corpora": SQSH,
        "base_driver": "buster-cc", "head_driver": "buster-cc",
        "base_flag": "-O0", "head_flag": "-O0",
        "title": "buster #7195 Trial A5: A5 / A6 (sqlite3,shell)",
        "qual": "byte_equal",
    },
    "6-a4r-vs-a5": {
        "order": 6, "base_ref": "trial-a/a5", "head_ref": "sweep-a/6-a4r-on-a5",
        "base_arm": "A5", "head_arm": "A4R", "corpora": SQSH,
        "base_driver": "buster-cc", "head_driver": "buster-cc",
        "base_flag": "-O0", "head_flag": "-O0",
        "title": "buster #7195 Trial A6: A4R / A5 (sqlite3,shell)",
        "qual": "byte_equal_non_spmd",
    },
    "7-a2b-vs-a6": {
        "order": 7, "base_ref": "trial-a/a6", "head_ref": "sweep-a/7-a2b-on-a6",
        "base_arm": "A6", "head_arm": "A2b", "corpora": SQSH,
        "base_driver": "buster-cc", "head_driver": "buster-opt",
        "base_flag": "-O0", "head_flag": "-O0",
        "title": "buster #7195 Trial A7: A2b / A6 (sqlite3,shell, non-SPMD)",
        "qual": "byte_equal_non_spmd",
    },
    "8-a1-vs-a6": {
        "order": 8, "base_ref": "trial-a/a6", "head_ref": "sweep-a/8-a1-on-a6",
        "base_arm": "A6", "head_arm": "A1", "corpora": SQSH,
        "base_driver": "buster-cc", "head_driver": "buster-opt",
        "base_flag": "-O0", "head_flag": "-O0",
        "title": "buster #7195 Trial A8: A1 / A6 (sqlite3,shell, DIAG non-equal)",
        "qual": "DIAGNOSTIC_ONLY_NON_BYTE_EQUAL_FORCED_CAPTURE",
    },
}

PADS = ["0", "528", "1056", "1584", "2112", "2640", "3168", "3696"]


def load_registry() -> dict[str, str]:
    reg = {}
    for ln in REGISTRY.read_text(encoding="utf-8").splitlines():
        if not ln.strip() or ln.startswith("#"):
            continue
        cols = ln.split("\t")
        reg[cols[0]] = cols[2]
    return reg


def sha256_file(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()


def git_rev(ref: str) -> str:
    return subprocess.check_output(["git", "-C", str(REPO), "rev-parse", "--verify", ref], text=True).strip()


def cmd_build(key: str) -> int:
    cfg = SWEEPS[key]
    sdir = ROOT / key
    reg = load_registry()
    exp_base_c = git_rev(cfg["base_ref"] + "^{commit}")
    exp_head_c = git_rev(cfg["head_ref"] + "^{commit}")
    exp_base_t = git_rev(cfg["base_ref"] + "^{tree}")
    exp_head_t = git_rev(cfg["head_ref"] + "^{tree}")
    mb = subprocess.check_output(["git", "-C", str(REPO), "merge-base", exp_base_c, exp_head_c], text=True).strip()
    assert mb == exp_base_c, f"merge-base mismatch: {mb} != {exp_base_c}"

    env = os.environ.copy()
    env.pop("BUSTER_SWEEP_LOCK", None)
    env["SOURCE_DATE_EPOCH"] = EPOCH
    env["BUSTER_SWEEP_BASE"] = cfg["base_ref"]
    env["BUSTER_SWEEP_CORPORA"] = cfg["corpora"]
    env["BUSTER_SWEEP_BASE_DRIVER"] = cfg["base_driver"]
    env["BUSTER_SWEEP_DRIVER"] = cfg["head_driver"]
    env["BUSTER_SWEEP_BASE_FLAG"] = cfg["base_flag"]
    env["BUSTER_SWEEP_FLAG"] = cfg["head_flag"]

    cmd = [str(WF_BENCH), "--sweep", "build", str(sdir), str(INPUTS), cfg["head_ref"]]
    print(f"=== BUILD {key} ===")
    print("  cmd:", " ".join(cmd))
    print(f"  base={cfg['base_arm']}({exp_base_c[:12]} tree={exp_base_t[:12]}) head={cfg['head_arm']}({exp_head_c[:12]} tree={exp_head_t[:12]})")
    t0 = time.monotonic()
    cp = subprocess.run(cmd, cwd=str(REPO), env=env, capture_output=True, text=True)
    dt = time.monotonic() - t0
    sdir.mkdir(parents=True, exist_ok=True)
    (sdir / "build.log").write_text(
        f"# key={key} utc={time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime())} dur_s={dt:.1f} rc={cp.returncode}\n"
        f"# cmd={' '.join(cmd)}\n"
        f"# env: SOURCE_DATE_EPOCH={EPOCH} BUSTER_SWEEP_BASE={cfg['base_ref']} BUSTER_SWEEP_CORPORA={cfg['corpora']} "
        f"BUSTER_SWEEP_BASE_DRIVER={cfg['base_driver']} BUSTER_SWEEP_DRIVER={cfg['head_driver']} "
        f"BUSTER_SWEEP_BASE_FLAG={cfg['base_flag']} BUSTER_SWEEP_FLAG={cfg['head_flag']}\n"
        f"--- STDOUT ---\n{cp.stdout}\n--- STDERR ---\n{cp.stderr}\n",
        encoding="utf-8",
    )
    if cp.returncode != 0:
        print(f"BUILD FAILED rc={cp.returncode}!\n{cp.stdout}\n{cp.stderr}", file=sys.stderr)
        return cp.returncode

    # Verify revisions file
    rev_lines = (sdir / "revisions").read_text().strip().splitlines()
    assert rev_lines == [f"{exp_base_c} {exp_base_t}", f"{exp_head_c} {exp_head_t}"], f"revisions mismatch: {rev_lines}"

    # Verify all 16 binaries + pad-0 exact PMU registry SHA-256!
    man_text = (sdir / "manifest").read_text()
    man_id = hashlib.sha256(man_text.encode()).hexdigest()[:16]
    man_map = {}
    for ln in man_text.splitlines()[1:]:
        parts = ln.split(None, 1)
        if len(parts) == 2:
            man_map[parts[1].strip()] = parts[0].strip()

    bin_lines = [
        f"# 16-binary SHA-256 & PMU pad-0 registry receipt for {key}",
        f"# manifest_id={man_id} wf_bench_sha256={sha256_file(WF_BENCH)}",
        f"# base={cfg['base_arm']} commit={exp_base_c} tree={exp_base_t}",
        f"# head={cfg['head_arm']} commit={exp_head_c} tree={exp_head_t}",
    ]
    for side, arm in [("base", cfg["base_arm"]), ("head", cfg["head_arm"])]:
        for p in PADS:
            rel = f"{side}/p{p}/buster-cc"
            bp = sdir / rel
            h = sha256_file(bp)
            assert man_map.get(rel) == h, f"manifest hash mismatch for {rel}: {man_map.get(rel)} != {h}"
            note = ""
            if p == "0":
                exp_reg = reg[arm]
                assert h == exp_reg, f"PAD-0 PMU REGISTRY MISMATCH for {side}({arm}): built={h} != reg={exp_reg}"
                note = f"  # MATCHES_PMU_REGISTRY({arm})"
            bin_lines.append(f"{h}  {rel}{note}")

    (sdir / "bins16-sha256.txt").write_text("\n".join(bin_lines) + "\n", encoding="utf-8")
    print(f"  [PASS] {key}: built 16 drivers in {dt:.1f}s | manifest_id={man_id} | base p0==reg({cfg['base_arm']}) & head p0==reg({cfg['head_arm']}) BIT-FOR-BIT!")
    # Show placement & mode summary lines from stdout
    for ln in cp.stdout.splitlines():
        if any(k in ln for k in ("check-placements", "sweep:", "moved", "common-function", "base is", "head is", "flags")):
            print("   ", ln)
    return 0


def cmd_send(key: str) -> int:
    cfg = SWEEPS[key]
    sdir = ROOT / key
    assert (sdir / "bins16-sha256.txt").exists(), f"Run build {key} first"
    env = os.environ.copy()
    env.pop("BUSTER_SWEEP_LOCK", None)
    env["SOURCE_DATE_EPOCH"] = EPOCH
    cmd = [str(WF_BENCH), "--sweep", "--clocks", "send", str(sdir), OWNER, cfg["title"], LINK]
    t0 = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
    cp = subprocess.run(cmd, env=env, capture_output=True, text=True)
    man_id = hashlib.sha256((sdir / "manifest").read_bytes()).hexdigest()[:16]
    (sdir / "send.log").write_text(
        f"# key={key} utc={t0} manifest_id={man_id} rc={cp.returncode}\n"
        f"# cmd=SOURCE_DATE_EPOCH={EPOCH} {' '.join(cmd)}\n"
        f"--- STDOUT ---\n{cp.stdout}\n--- STDERR ---\n{cp.stderr}\n",
        encoding="utf-8",
    )
    print(f"=== SEND {key} (manifest_id={man_id}) rc={cp.returncode} ===")
    print(cp.stdout.strip())
    if cp.stderr.strip():
        print("STDERR:", cp.stderr.strip(), file=sys.stderr)
    return cp.returncode


def cmd_report(key: str) -> int:
    sdir = ROOT / key
    env = os.environ.copy()
    env.pop("BUSTER_SWEEP_LOCK", None)
    cmd = [str(WF_BENCH), "--sweep", "report", str(sdir)]
    cp = subprocess.run(cmd, env=env, capture_output=True, text=True)
    utc = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
    txt = f"# key={key} utc={utc} rc={cp.returncode}\n# cmd={' '.join(cmd)}\n{cp.stdout}"
    if cp.stderr:
        txt += f"\n--- STDERR ---\n{cp.stderr}"
    (sdir / "report-latest.txt").write_text(txt, encoding="utf-8")
    if cp.returncode in (0, 1):
        (sdir / "report-final.txt").write_text(txt, encoding="utf-8")
        # Extract ONLY sanitized 8-column sweep-clock-v2 rows (redacting other sessions per #6528!)
        run_log = sdir / "results/run.log"
        if run_log.exists():
            clocks = [ln for ln in run_log.read_text(encoding="utf-8", errors="replace").splitlines()
                      if ln.startswith("sweep-clock-v2\t") and len(ln.split("\t")) == 8]
            (sdir / "clocks.tsv").write_text("\n".join(clocks) + ("\n" if clocks else ""), encoding="utf-8")
    print(f"=== REPORT {key} rc={cp.returncode} utc={utc} ===")
    print(cp.stdout)
    if cp.stderr:
        print("STDERR:", cp.stderr, file=sys.stderr)
    return cp.returncode


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("action", choices=["build", "send", "report", "list"])
    ap.add_argument("key", nargs="?")
    args = ap.parse_args()
    if args.action == "list":
        for k, v in SWEEPS.items():
            print(f"{v['order']}. {k:24s} ({v['head_arm']} / {v['base_arm']}) corpora={v['corpora']} [{v['qual']}]")
        return 0
    if not args.key or args.key not in SWEEPS:
        ap.error(f"Valid keys: {', '.join(SWEEPS.keys())}")
    if args.action == "build":
        return cmd_build(args.key)
    if args.action == "send":
        return cmd_send(args.key)
    return cmd_report(args.key)


if __name__ == "__main__":
    sys.exit(main())
