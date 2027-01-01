#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""Full-precision #7192 verifier & index generator for Trial B (6 sweeps) and Trial D (2 sweeps)."""
import argparse
import hashlib
import importlib.util
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
BSI_PATH = HERE.parent / "sweeps-a/build_sweeps_index.py"
spec = importlib.util.spec_from_file_location("build_sweeps_index", str(BSI_PATH))
bsi = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bsi)

SQSH = ["sqlite3", "shell"]

TRIAL_BD_META = [
    ("1-b1-vs-b0", "B1 / B0",
     "walk mode guard ('w', 4 walk switches, faithful `scripts/proto.py` replay; byte-equal, `-O0`)", SQSH, False),
    ("2-b2p-vs-b0", "B2p / B0",
     "PRIMARY `scripts/proto.py` replay: 4 scalar `encode.c` helpers ('p'; byte-equal, `-O0`)", SQSH, False),
    ("3-b3p-vs-b0", "B3p / B0",
     "PRIMARY `scripts/proto.py` replay: walk + 4 scalar `encode.c` helpers ('wp'; byte-equal, `-O0`)", SQSH, False),
    ("4-b4-vs-b0", "B4 / B0",
     "64B SIMD-block position guard in `wf_lex_tile_core`, `wf_pp_read_body`, inner `wf_pp_expand_raw_to_tile` ('lp'; byte-equal, `-O0`)", SQSH, False),
    ("5-b2-vs-b0", "B2 / B0",
     "EXTENDED all-store-sites ('p+': adds `wf_em_raw` + 5 grouped/batch sites — 1 branch/batch, NOT per vector lane; byte-equal, `-O0`)", SQSH, False),
    ("6-b3-vs-b0", "B3 / B0",
     "EXTENDED walk + all-store-sites ('wp+': 1 branch/batch on grouped sites, NOT per vector lane; byte-equal, `-O0`)", SQSH, False),
    ("7-d1v2-vs-d0-o0", "D1v2 / D0 (-O0)",
     "DIAGNOSTIC ONLY (`27,668 B > 24,576 B` RED): shared statement walk `093640471bf5` vs frozen `f52284f6477a` `buster-opt -O0` (real forced capture on both; strict `optimizer-10` vs `optimizer-shared-body-9`)", SQSH, False),
    ("8-d1v2-vs-d0-o2", "D1v2 / D0 (-O2)",
     "DIAGNOSTIC ONLY (`27,668 B > 24,576 B` RED): shared statement walk `093640471bf5` vs frozen `f52284f6477a` `buster-opt -O2` (genuinely optimized; strict `optimizer-10` vs `optimizer-shared-body-9`)", SQSH, False),
]


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", type=Path, default=HERE)
    args = ap.parse_args()
    root = args.root

    scope = (
        "> **STATUS:** Eight ordered Trial B (6 comparisons) and Trial D (2 comparisons) eight-placement sweeps on `benchpress` "
        "(AMD Ryzen 7 9700X, CPU 2, standard `.wf-turns` comparison line, CI first, `BUSTER_SWEEP_LOCK` unset, `SOURCE_DATE_EPOCH=1700000000`, `#7192` `order=alternating-sets`).\n"
        "> **No PR speed qualification:** All eight comparisons are diagnostic research trials for `#7195` (not PR merge-queue speed evidence, even where `rc=0`).\n"
        "> **Interpretation scope:** Near-one ratios do **NOT** prove zero overhead; activated hook costs are **unknown** (Trial B tests always-false guards only); **`B2p` and `B3p`** are the primary faithful 4-helper `scripts/proto.py` position-check replays, while **`B2` and `B3`** are extended controls with grouped/batch placements (1 branch per batch/table/prologue, NOT per individual vector lane), and **`B4`** tests 64B SIMD-block guards in lexer + preprocessor; do **NOT** extrapolate beyond these measured corpora (`sqlite3`, `shell`).\n"
        "> **Trial D (`7..8`, `D1v2` = `093640471bf59ec974a3bda66f748b122a667618` vs native ancestor `D0` = `f52284f6477a5f5e152c898d10e7bf29f80410f1`):** **byte-equal within each level, hot-set size gate FAILED (`27,668 B > 24,576 B`, `+3,092 B` over the `24 KiB` B1 limit — raw failures preserved in `../trial-d/logs/`), DIAGNOSTIC ONLY (never a full pass, never shippable, even though speed ratios pass)**. Sweeps `7` (`-O0`, real unmodified forced capture on both sides) and `8` (`-O2`, genuinely optimized on both sides; compared strictly at matching flags) used the separate reviewed `wf_bench_trial_d_v2` (`ee43867e...`) with explicit `BUSTER_SWEEP_BASE_HOT_SET=optimizer-10` and `BUSTER_SWEEP_HEAD_HOT_SET=optimizer-shared-body-9`. No `lower_walk_expr.c` work started."
    )
    bsi.write_outputs(root, TRIAL_BD_META, "Trial #7195 — Phase B (6 Sweeps) & Phase D (2 Sweeps) Eight-Placement Results (`sweeps-bd/`)", scope)

    # Append Section 3: Provenance, Pre-Send All-16-Pad Preflight, Hot-Set & Epoch Proof Summary
    extra = [
        "",
        "---",
        "",
        "## 3. Pre-Send Preflight, Ancestry, Hot-Set & Epoch Provenance",
        "",
        "| # | Key | Manifest ID | Native Base (`merge-base`) | Head Commit (Tree) | `wf_bench` | Hot Sets (`base / head`) | Pre-Send All-16-Pad Preflight | `SOURCE_DATE_EPOCH=1700000000` Chain |",
        "|---|---|---|---|---|---|---|---|---|",
    ]
    for i, (k, pair, desc, corpora, _is_diag) in enumerate(TRIAL_BD_META, 1):
        sdir = root / k
        man_id = hashlib.sha256((sdir / "manifest").read_bytes()).hexdigest()[:16]
        revs = (sdir / "revisions").read_text(encoding="utf-8").strip().splitlines()
        bc, bt = revs[0].split()
        hc, ht = revs[1].split()
        bins_txt = (sdir / "bins16-sha256.txt").read_text(encoding="utf-8")
        wf_name = "wf_bench_trial_d_v2" if k.startswith(("7-", "8-")) else "wf_bench_trial_a"
        hot_str = "`optimizer-10` / `optimizer-shared-body-9`" if k.startswith(("7-", "8-")) else "default `buster-cc` (7/7)"
        pf_txt = (sdir / "preflight-all-pads.txt").read_text(encoding="utf-8")
        pf_last = [ln for ln in pf_txt.splitlines() if ln.startswith("ALL_16_PADS_PREFLIGHT_PASS")][-1]
        ep_lines = (sdir / "epoch-controller-receipt.txt").read_text(encoding="utf-8").strip().splitlines()
        ep_ok = sum(1 for ln in ep_lines if "whitelist_epoch=SOURCE_DATE_EPOCH=1700000000" in ln)
        extra.append(
            f"| {i} | `{k}` | `{man_id}` | `{bc[:12]}` (`{bt[:12]}`) | `{hc[:12]}` (`{ht[:12]}`) | `{wf_name}` | {hot_str} | `{pf_last}` | `{ep_ok}` live PIDs incl. `--sweep time` / child |"
        )

    extra.extend([
        "",
        "- **All 8 sweeps used native ancestry directly over frozen `f52284f6477a5f5e152c898d10e7bf29f80410f1`** (`git merge-base == f52284f6477a`, full `build/dco audit` transcripts preserved inside each `<sweep>/build.log`).",
        "- **Digest & binary identity distinction:** Pre-send `sweep_bd_helper.py build` hashed all 16 compiled binaries on disk against `manifest`, matched `base/p0` and `head/p0` bit-for-bit against `known-arms-registry.tsv` (whose pad-0 binaries were verified on `benchpress` against target-host headers and `SOURCE_DATE_EPOCH=1700000000` in `../counts-live/live-20270101T004243Z/preflight/benchpress-preflight-summary.txt`), and wrote `bins16-sha256.txt`. Offline `build_sweeps_bd_index.py` (via `../sweeps-a/build_sweeps_index.py`) binds all 16 64-hex digests in `bins16-sha256.txt` directly against `manifest` verbatim (validated by fault control `F3d`).",
        "- **Side-specific 8-pad placement proofs (`<sweep>/build.log`):** Every build ran `wf_bench`'s strict `--check-placements` across all 8 pads (`p0..p3696`): Trial B (`1..6`) verified all 7 `buster-cc` direct hot symbols on both sides; Trial D (`7..8`) verified all 10 optimizer symbols (`optimizer-10`, incl. `wf_lower_function_body_base` + `wf_sink_walk_body`) on `D0` base and all 9 shared-body symbols (`optimizer-shared-body-9`, incl. `wf_lower_function_body_fast`) on `D1v2` head.",
        "- **Pre-send all-16-pad object equality & `-O2` mode proofs (`<sweep>/preflight-all-pads.txt`):** Every sweep verified all 16 padded binaries (`base/p0..p3696` and `head/p0..p3696`) on `sqlite3` and `shell` at exact sweep flags (`-O0` for `1..7`; `-O2` for `8`) with `SOURCE_DATE_EPOCH=1700000000` BEFORE `--sweep send` (`16/16` byte-equal valid ELF objects, `rc=0`, `0B/0B` stdout/stderr). `7-d1v2-vs-d0-o0` preserves unmodified real forced capture on both `D0` and `D1v2`; `8-d1v2-vs-d0-o2` verified `wf_opt_fn: 0 f optimized` via `--opt-list` on both `base/p0` and `head/p0` and confirmed `-O2` object SHA-256s are strictly distinct from `-O0` on both `sqlite3` and `shell`.",
        "- **Trial D hot-set gate status (unwaived FAIL — diagnostic only):** `D1v2` (`093640471bf5`) has real B1 hot total `27,668 B` (`+3,092 B` over `24,576 B`, raw failing logs in `../trial-d/logs/d1v2-wf-gates-unmodified.log`, `d1v2-wf-gates-strict.log`, `d1v2-wf-gates-diag.log`). Even though both `-O0` (`slowest 1.0092`) and `-O2` (`slowest 1.0060`) speed sweeps returned `rc=0`, Trial D is strictly **byte-equal, size-failed, diagnostic only** (never a full pass, never shippable).",
        "- **Offline fault controls (`fault-controls-proof.txt`):** Reuses `../sweeps-a/test_sweeps_index_faults.py` (`F1a`, `F1b`, `F2`, `F3a`, `F3b`, `F3c`, `F3d`), proving boundary `1.01004` vs exact `1.010000000`, missing-retest refusal, predecessor-chain refusal, invalid short-stop refusal, wrong-manifest receipt refusal, and corrupted `bins16-sha256.txt` digest refusal.",
        "- **Parameterized replay commands (equivalent replay after restoring archived `results/raw/*.raw` from `../ARCHIVED.tsv`):**",
        "  ```sh",
        "  python3 \"<RECORD>/sweeps-a/test_sweeps_index_faults.py\" --sweeps-dir \"<RECORD>/sweeps-a\" --out /tmp/faults-check.txt",
        "  python3 \"<RECORD>/sweeps-bd/build_sweeps_bd_index.py\" --root \"<RECORD>/sweeps-bd\"",
        "  ```",
    ])

    idx = root / "INDEX.md"
    txt = idx.read_text(encoding="utf-8")
    # Explicitly tag Trial D rows in the top summary table with their unwaived hot-set gate FAIL (never mask!)
    for dk in ("7-d1v2-vs-d0-o0", "8-d1v2-vs-d0-o2"):
        lines = []
        for ln in txt.splitlines():
            if f"`{dk}`" in ln and "byte-equal (`WITHIN 1%`; NOT PR speed evidence)" in ln:
                ln = ln.replace(
                    "byte-equal (`WITHIN 1%`; NOT PR speed evidence)",
                    "**byte-equal; hot-set size FAILED (`27,668 B > 24,576 B`); DIAGNOSTIC ONLY (speed WITHIN 1%, NOT a full pass)**",
                )
            lines.append(ln)
        txt = "\n".join(lines) + "\n"
    idx.write_text(txt + "\n".join(extra) + "\n", encoding="utf-8")
    print(f"APPENDED SECTION 3 TO {idx}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
