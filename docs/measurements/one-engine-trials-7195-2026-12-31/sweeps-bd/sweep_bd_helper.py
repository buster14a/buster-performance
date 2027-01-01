#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""Build, preflight (ancestry + DCO + 16-bin SHA + pad-0 PMU registry + ALL-16-pad object/mode check),
send, and report Trial B (6 sweeps) and Trial D (2 sweeps) on benchpress (#7195)."""
import argparse
import concurrent.futures
import hashlib
import os
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent
WORK = ROOT.parent
REPO_ROOT = WORK.parent.parent
DCO_BIN = REPO_ROOT / "build/dco"
WF_BENCH_A = WORK / "trial-a/tools/wf_bench_glue_test/wf_bench_trial_a"
WF_BENCH_D = WORK / "trial-d/tools/wf_bench_trial_d_v2"
CHECKER = WORK / "sweeps-a/check_sweep_corpora"
REGISTRY = WORK / "counts-live/live-20270101T004243Z/manifests/known-arms-registry.tsv"
INPUTS = Path("/tmp/wf-inputs")
FROZEN = "f52284f6477a5f5e152c898d10e7bf29f80410f1"
SQSH = "sqlite3,shell"
LINK = "https://github.com/buster14a/buster/issues/7195"
OWNER = "neon-7195"
EPOCH = "1700000000"
PADS = ["0", "528", "1056", "1584", "2112", "2640", "3168", "3696"]

EXPECTED_WF_A_SHA = "d8091db71a00da93607c36658aa93ccf81f8f2a838e15e2ce776bfb3dd8dd828"
EXPECTED_WF_D_SHA = "ee43867e19c84019b7469c9988caf97c38f62ede4ebb1f9e58b77738af25bdb3"

SWEEPS = {
    "1-b1-vs-b0": {
        "order": 1, "repo": WORK / "trial-b/repo", "wf_bench": WF_BENCH_A, "wf_sha": EXPECTED_WF_A_SHA,
        "base_ref": FROZEN, "head_ref": "trial-b/b1",
        "base_arm": "B0", "head_arm": "B1", "corpora": SQSH,
        "base_driver": "buster-cc", "head_driver": "buster-cc",
        "base_flag": "-O0", "head_flag": "-O0",
        "base_hot": None, "head_hot": None,
        "title": "buster #7195 Trial B1: B1 / B0 (sqlite3,shell -O0)",
        "qual": "byte_equal_non_spmd_native_ancestry",
        "desc": "walk mode guard ('w', 4 walk switches, faithful)",
    },
    "2-b2p-vs-b0": {
        "order": 2, "repo": WORK / "trial-b/repo", "wf_bench": WF_BENCH_A, "wf_sha": EXPECTED_WF_A_SHA,
        "base_ref": FROZEN, "head_ref": "trial-b/b2p",
        "base_arm": "B0", "head_arm": "B2p", "corpora": SQSH,
        "base_driver": "buster-cc", "head_driver": "buster-cc",
        "base_flag": "-O0", "head_flag": "-O0",
        "base_hot": None, "head_hot": None,
        "title": "buster #7195 Trial B2: B2p / B0 (sqlite3,shell -O0)",
        "qual": "byte_equal_non_spmd_native_ancestry",
        "desc": "PRIMARY scripts/proto.py replay: 4 scalar encode.c helpers ('p')",
    },
    "3-b3p-vs-b0": {
        "order": 3, "repo": WORK / "trial-b/repo", "wf_bench": WF_BENCH_A, "wf_sha": EXPECTED_WF_A_SHA,
        "base_ref": FROZEN, "head_ref": "trial-b/b3p",
        "base_arm": "B0", "head_arm": "B3p", "corpora": SQSH,
        "base_driver": "buster-cc", "head_driver": "buster-cc",
        "base_flag": "-O0", "head_flag": "-O0",
        "base_hot": None, "head_hot": None,
        "title": "buster #7195 Trial B3: B3p / B0 (sqlite3,shell -O0)",
        "qual": "byte_equal_non_spmd_native_ancestry",
        "desc": "PRIMARY scripts/proto.py replay: walk + 4 scalar encode.c helpers ('wp')",
    },
    "4-b4-vs-b0": {
        "order": 4, "repo": WORK / "trial-b/repo", "wf_bench": WF_BENCH_A, "wf_sha": EXPECTED_WF_A_SHA,
        "base_ref": FROZEN, "head_ref": "trial-b/b4",
        "base_arm": "B0", "head_arm": "B4", "corpora": SQSH,
        "base_driver": "buster-cc", "head_driver": "buster-cc",
        "base_flag": "-O0", "head_flag": "-O0",
        "base_hot": None, "head_hot": None,
        "title": "buster #7195 Trial B4: B4 / B0 (sqlite3,shell -O0)",
        "qual": "byte_equal_non_spmd_native_ancestry",
        "desc": "64B SIMD-block position guard in lex, pp_read_body, inner pp_expand ('lp')",
    },
    "5-b2-vs-b0": {
        "order": 5, "repo": WORK / "trial-b/repo", "wf_bench": WF_BENCH_A, "wf_sha": EXPECTED_WF_A_SHA,
        "base_ref": FROZEN, "head_ref": "trial-b/b2",
        "base_arm": "B0", "head_arm": "B2", "corpora": SQSH,
        "base_driver": "buster-cc", "head_driver": "buster-cc",
        "base_flag": "-O0", "head_flag": "-O0",
        "base_hot": None, "head_hot": None,
        "title": "buster #7195 Trial B5: B2 / B0 (sqlite3,shell -O0)",
        "qual": "byte_equal_non_spmd_native_ancestry",
        "desc": "EXTENDED all-store-sites ('p+'; 1 branch/batch on grouped sites, NOT per lane)",
    },
    "6-b3-vs-b0": {
        "order": 6, "repo": WORK / "trial-b/repo", "wf_bench": WF_BENCH_A, "wf_sha": EXPECTED_WF_A_SHA,
        "base_ref": FROZEN, "head_ref": "trial-b/b3",
        "base_arm": "B0", "head_arm": "B3", "corpora": SQSH,
        "base_driver": "buster-cc", "head_driver": "buster-cc",
        "base_flag": "-O0", "head_flag": "-O0",
        "base_hot": None, "head_hot": None,
        "title": "buster #7195 Trial B6: B3 / B0 (sqlite3,shell -O0)",
        "qual": "byte_equal_non_spmd_native_ancestry",
        "desc": "EXTENDED walk + all-store-sites ('wp+'; 1 branch/batch on grouped sites, NOT per lane)",
    },
    "7-d1v2-vs-d0-o0": {
        "order": 7, "repo": WORK / "trial-d/repo", "wf_bench": WF_BENCH_D, "wf_sha": EXPECTED_WF_D_SHA,
        "base_ref": FROZEN, "head_ref": "trial-d/d1v2",
        "base_arm": "D0", "head_arm": "D1v2", "corpora": SQSH,
        "base_driver": "buster-opt", "head_driver": "buster-opt",
        "base_flag": "-O0", "head_flag": "-O0",
        "base_hot": "optimizer-10", "head_hot": "optimizer-shared-body-9",
        "title": "buster #7195 Trial D1: D1v2 / D0 -O0 (DIAG 27668B > 24KiB)",
        "qual": "DIAGNOSTIC_ONLY_HOT_SET_FAIL_27668B_BYTE_EQUAL_O0",
        "desc": "shared statement walk vs real unmodified buster-opt -O0 (forced capture on both; 27,668B > 24,576B RED)",
    },
    "8-d1v2-vs-d0-o2": {
        "order": 8, "repo": WORK / "trial-d/repo", "wf_bench": WF_BENCH_D, "wf_sha": EXPECTED_WF_D_SHA,
        "base_ref": FROZEN, "head_ref": "trial-d/d1v2",
        "base_arm": "D0", "head_arm": "D1v2", "corpora": SQSH,
        "base_driver": "buster-opt", "head_driver": "buster-opt",
        "base_flag": "-O2", "head_flag": "-O2",
        "base_hot": "optimizer-10", "head_hot": "optimizer-shared-body-9",
        "title": "buster #7195 Trial D2: D1v2 / D0 -O2 (DIAG 27668B > 24KiB)",
        "qual": "DIAGNOSTIC_ONLY_HOT_SET_FAIL_27668B_BYTE_EQUAL_O2",
        "desc": "shared statement walk vs real unmodified buster-opt -O2 (27,668B > 24,576B RED)",
    },
}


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


def git_rev(repo: Path, ref: str) -> str:
    return subprocess.check_output(["git", "-C", str(repo), "rev-parse", "--verify", ref], text=True).strip()


def run_checker(bin_path: Path, only: str, flag: str) -> dict:
    with tempfile.TemporaryDirectory(prefix="preflight7195_") as td:
        env = os.environ.copy()
        env["SOURCE_DATE_EPOCH"] = EPOCH
        p = subprocess.run(
            [str(CHECKER.resolve()), str(INPUTS.resolve()), td, only, flag, str(bin_path.resolve()), "0"],
            env=env, text=True, capture_output=True,
        )
        rows = {}
        for ln in p.stdout.splitlines():
            if ln.startswith("# "):
                continue
            cols = ln.split("\t")
            if len(cols) >= 11:
                rows[cols[0]] = {
                    "status": cols[1], "rc": cols[2], "in": cols[3], "units": cols[5],
                    "objs": cols[6], "bytes": cols[7], "sha256": cols[8], "out": cols[9], "err": cols[10],
                }
        return {"rc": p.returncode, "rows": rows, "stderr": p.stderr.strip()}


def cmd_build(key: str, jobs: int) -> int:
    cfg = SWEEPS[key]
    repo = cfg["repo"]
    wf_bench = cfg["wf_bench"]
    assert sha256_file(wf_bench) == cfg["wf_sha"], f"wf_bench SHA mismatch for {key}: {sha256_file(wf_bench)}"
    sdir = ROOT / key
    reg = load_registry()

    exp_base_c = git_rev(repo, cfg["base_ref"] + "^{commit}")
    exp_head_c = git_rev(repo, cfg["head_ref"] + "^{commit}")
    exp_base_t = git_rev(repo, cfg["base_ref"] + "^{tree}")
    exp_head_t = git_rev(repo, cfg["head_ref"] + "^{tree}")
    mb = subprocess.check_output(["git", "-C", str(repo), "merge-base", exp_base_c, exp_head_c], text=True).strip()
    assert mb == exp_base_c == FROZEN, f"native ancestry mismatch: mb={mb} base={exp_base_c}"

    # Verify DCO audit directly on the native range!
    dco_cp = subprocess.run(
        [str(DCO_BIN), "audit", "--base", exp_base_c, "--head", exp_head_c],
        cwd=str(repo), capture_output=True, text=True,
    )
    assert dco_cp.returncode == 0, f"DCO audit failed for {key}:\n{dco_cp.stdout}\n{dco_cp.stderr}"

    env = os.environ.copy()
    env.pop("BUSTER_SWEEP_LOCK", None)
    env["SOURCE_DATE_EPOCH"] = EPOCH
    env["BUSTER_SWEEP_BASE"] = cfg["base_ref"]
    env["BUSTER_SWEEP_CORPORA"] = cfg["corpora"]
    env["BUSTER_SWEEP_BASE_DRIVER"] = cfg["base_driver"]
    env["BUSTER_SWEEP_DRIVER"] = cfg["head_driver"]
    env["BUSTER_SWEEP_BASE_FLAG"] = cfg["base_flag"]
    env["BUSTER_SWEEP_FLAG"] = cfg["head_flag"]
    if cfg["base_hot"]:
        env["BUSTER_SWEEP_BASE_HOT_SET"] = cfg["base_hot"]
    else:
        env.pop("BUSTER_SWEEP_BASE_HOT_SET", None)
    if cfg["head_hot"]:
        env["BUSTER_SWEEP_HEAD_HOT_SET"] = cfg["head_hot"]
    else:
        env.pop("BUSTER_SWEEP_HEAD_HOT_SET", None)

    cmd = [str(wf_bench), "--sweep", "build", str(sdir), str(INPUTS), cfg["head_ref"]]
    print(f"=== BUILD {key} ({cfg['head_arm']} / {cfg['base_arm']}, {cfg['head_flag']}) ===")
    print("  cmd:", " ".join(cmd))
    print(f"  base={cfg['base_arm']}({exp_base_c[:12]} tree={exp_base_t[:12]}) head={cfg['head_arm']}({exp_head_c[:12]} tree={exp_head_t[:12]})")
    t0 = time.monotonic()
    cp = subprocess.run(cmd, cwd=str(repo), env=env, capture_output=True, text=True)
    dt = time.monotonic() - t0
    sdir.mkdir(parents=True, exist_ok=True)
    (sdir / "build.log").write_text(
        f"# key={key} utc={time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime())} dur_s={dt:.1f} rc={cp.returncode}\n"
        f"# cmd={' '.join(cmd)}\n"
        f"# env: SOURCE_DATE_EPOCH={EPOCH} BUSTER_SWEEP_BASE={cfg['base_ref']} BUSTER_SWEEP_CORPORA={cfg['corpora']} "
        f"BUSTER_SWEEP_BASE_DRIVER={cfg['base_driver']} BUSTER_SWEEP_DRIVER={cfg['head_driver']} "
        f"BUSTER_SWEEP_BASE_FLAG={cfg['base_flag']} BUSTER_SWEEP_FLAG={cfg['head_flag']} "
        f"BUSTER_SWEEP_BASE_HOT_SET={cfg['base_hot'] or '-'} BUSTER_SWEEP_HEAD_HOT_SET={cfg['head_hot'] or '-'}\n"
        f"--- DCO AUDIT ---\n{dco_cp.stdout}\n--- STDOUT ---\n{cp.stdout}\n--- STDERR ---\n{cp.stderr}\n",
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
        f"# manifest_id={man_id} wf_bench={wf_bench.name} wf_bench_sha256={sha256_file(wf_bench)}",
        f"# base={cfg['base_arm']} commit={exp_base_c} tree={exp_base_t} hot_set={cfg['base_hot'] or 'default-cc-7'}",
        f"# head={cfg['head_arm']} commit={exp_head_c} tree={exp_head_t} hot_set={cfg['head_hot'] or 'default-cc-7'}",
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

    # Verify strict hot-set check lines in build.log for Trial D!
    if cfg["base_hot"] == "optimizer-10":
        assert "base/p0/buster-cc" in cp.stdout and "wf_lower_function_body_base" in cp.stdout and "wf_sink_walk_body" in cp.stdout, \
            "D base build.log missing strict 10-symbol optimizer hot set!"
        assert "head/p0/buster-cc" in cp.stdout and "wf_lower_function_body_fast" in cp.stdout, \
            "D head build.log missing strict 9-symbol shared-body hot set!"

    # Mandatory PRE-SEND ALL-16-PADDED-BINARIES object, status, stdout/stderr, and mode verification!
    pf_tasks = []
    for side, flag in [("base", cfg["base_flag"]), ("head", cfg["head_flag"])]:
        for p in PADS:
            pf_tasks.append((side, p, sdir / f"{side}/p{p}/buster-cc", flag))

    pf_res = {}
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as ex:
        futs = {ex.submit(run_checker, bp, cfg["corpora"], flg): (side, p) for side, p, bp, flg in pf_tasks}
        for fut in concurrent.futures.as_completed(futs):
            sp = futs[fut]
            r = fut.result()
            assert r["rc"] == 0, f"Preflight check_sweep_corpora FAILED on {key} {sp}: {r}"
            pf_res[sp] = r["rows"]

    pf_lines = [
        f"# PRE-SEND ALL-16-PADDED-BINARIES OBJECT & MODE PREFLIGHT for {key}",
        f"# utc={time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime())} manifest_id={man_id} SOURCE_DATE_EPOCH={EPOCH}",
        f"# corpora={cfg['corpora']} base_flag={cfg['base_flag']} head_flag={cfg['head_flag']}",
        "pad\tcorpus\tstatus\tbytes\tbase_sha256\thead_sha256\tout_err",
    ]
    corpora = cfg["corpora"].split(",")
    eq_count = 0
    for p in PADS:
        for c in corpora:
            br = pf_res[("base", p)][c]
            hr = pf_res[("head", p)][c]
            assert br["status"] == "OK" and hr["status"] == "OK"
            assert br["out"] == "out=0:e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
            assert hr["out"] == "out=0:e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
            assert br["err"] == "err=0:e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
            assert hr["err"] == "err=0:e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
            assert br["sha256"] == hr["sha256"] and br["bytes"] == hr["bytes"], \
                f"PREFLIGHT OBJECT MISMATCH on {key} p{p} {c}: base={br} head={hr}"
            eq_count += 1
            pf_lines.append(f"p{p}\t{c}\tEXACT_BYTE_EQUAL\t{br['bytes']}\t{br['sha256']}\t{hr['sha256']}\t0B/0B")

    # For D -O2, also verify genuine optimization via --opt-list AND confirm objects differ from -O0!
    if cfg["head_flag"] == "-O2":
        o0_base = run_checker(sdir / "base/p0/buster-cc", "sqlite3,shell", "-O0")["rows"]
        for c in ("sqlite3", "shell"):
            assert pf_res[("base", "0")][c]["sha256"] != o0_base[c]["sha256"], \
                f"D -O2 object unexpectedly identical to -O0 on {c}!"
        with tempfile.TemporaryDirectory(prefix="optlist_") as td:
            probe_c = Path(td) / "probe.c"
            probe_c.write_text("int f(int x){int s=0;for(int i=0;i<x;i++)s+=i;return s;}\n", encoding="utf-8")
            for side in ("base", "head"):
                p_ol = subprocess.run(
                    [str(sdir / f"{side}/p0/buster-cc"), "-w", "-c", str(probe_c), "-o", str(Path(td) / f"{side}.o"), "-O2", "--opt-list"],
                    capture_output=True, text=True,
                )
                assert p_ol.returncode == 0 and "wf_opt_fn: 0 f optimized" in (p_ol.stdout + p_ol.stderr), \
                    f"D -O2 --opt-list failed on {side}: rc={p_ol.returncode} out={p_ol.stdout} err={p_ol.stderr}"
                pf_lines.append(f"# opt_list_check {side}/p0: {(p_ol.stdout + p_ol.stderr).strip()}")
        pf_lines.append(f"# o2_distinct_from_o0: sqlite3={pf_res[('base','0')]['sqlite3']['sha256'][:16]}!={o0_base['sqlite3']['sha256'][:16]} shell={pf_res[('base','0')]['shell']['sha256'][:16]}!={o0_base['shell']['sha256'][:16]}")

    pf_lines.append(f"ALL_16_PADS_PREFLIGHT_PASS ({eq_count}/{len(PADS)*len(corpora)} pad x corpus exact byte-equal)")
    (sdir / "preflight-all-pads.txt").write_text("\n".join(pf_lines) + "\n", encoding="utf-8")
    print(f"  [PASS] {key}: built 16 drivers in {dt:.1f}s | manifest_id={man_id} | base p0==reg({cfg['base_arm']}) & head p0==reg({cfg['head_arm']}) | PREFLIGHT {eq_count}/{len(PADS)*len(corpora)} ALL-PADS BYTE-EQUAL!")
    return 0


def cmd_send(key: str) -> int:
    cfg = SWEEPS[key]
    wf_bench = cfg["wf_bench"]
    sdir = ROOT / key
    assert (sdir / "bins16-sha256.txt").exists(), f"Run build {key} first"
    pf = sdir / "preflight-all-pads.txt"
    assert pf.exists() and "ALL_16_PADS_PREFLIGHT_PASS" in pf.read_text(encoding="utf-8"), f"Missing preflight pass for {key}"
    env = os.environ.copy()
    env.pop("BUSTER_SWEEP_LOCK", None)
    env["SOURCE_DATE_EPOCH"] = EPOCH
    cmd = [str(wf_bench), "--sweep", "--clocks", "send", str(sdir), OWNER, cfg["title"], LINK]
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
    cfg = SWEEPS[key]
    wf_bench = cfg["wf_bench"]
    sdir = ROOT / key
    env = os.environ.copy()
    env.pop("BUSTER_SWEEP_LOCK", None)
    cmd = [str(wf_bench), "--sweep", "report", str(sdir)]
    cp = subprocess.run(cmd, env=env, capture_output=True, text=True)
    utc = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
    txt = f"# key={key} utc={utc} rc={cp.returncode}\n# cmd={' '.join(cmd)}\n{cp.stdout}"
    if cp.stderr:
        txt += f"\n--- STDERR ---\n{cp.stderr}"
    (sdir / "report-latest.txt").write_text(txt, encoding="utf-8")
    if cp.returncode in (0, 1):
        (sdir / "report-final.txt").write_text(txt, encoding="utf-8")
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
    ap.add_argument("--jobs", type=int, default=4)
    args = ap.parse_args()
    if args.action == "list":
        for k, v in SWEEPS.items():
            print(f"{v['order']}. {k:18s} ({v['head_arm']:4s} / {v['base_arm']:2s} {v['head_flag']}) wf={v['wf_bench'].name} [{v['qual']}]")
        return 0
    if not args.key or args.key not in SWEEPS:
        ap.error(f"Valid keys: {', '.join(SWEEPS.keys())}")
    if args.action == "build":
        return cmd_build(args.key, args.jobs)
    if args.action == "send":
        return cmd_send(args.key)
    return cmd_report(args.key)


if __name__ == "__main__":
    sys.exit(main())
