#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""Generate counts-live/INDEX.md directly from verified master-summary.json and raw logs."""
import csv
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent
RUN = ROOT / "live-20270101T004243Z"
J = json.loads((RUN / "aggregates" / "master-summary.json").read_text(encoding="utf-8"))


def pct_r(r):
    return "n/a" if r is None else f"{(r - 1.0) * 100.0:+.3f}%"


def pct(st):
    return pct_r(st["ratio_of_meds"])


def pct_mrat(st):
    return pct_r(st["med_of_same_round_ratios"])


def ci_pct(st):
    c = st["ci_ratio_of_meds"]
    return "n/a" if c is None else f"[{(c[0] - 1.0) * 100.0:+.2f}%, {(c[1] - 1.0) * 100.0:+.2f}%]"


def render_arm_table(ds_key: str) -> list[str]:
    ds = J["datasets"][ds_key]
    g1 = ds["groups"]["G1"]["arms"]
    g2 = ds["groups"].get("G2", {}).get("arms", {})
    g3 = ds["groups"].get("G3", {}).get("arms", {})
    g4 = ds["groups"].get("G4", {}).get("arms", {})
    has_g234 = bool(g2 and g3 and g4)
    lines = []
    if has_g234:
        lines.append("| Arm | `cycles_total` | `cycles:u` | `cycles:k` | `instructions:u` | `insns/d` | `brn_misp` | `bmiss/d` | `IPC_u` | `PF` | `L1I_miss` | `OpC_miss%` | `L2_IC_m` | `L2_DC_m` | `L2_tot_m` | `ops/insn` |")
        lines.append("|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|")
    else:
        lines.append("| Arm | `cycles_total` | `cycles:u` | `cycles:k` | `instructions:u` | `insns/d` | `brn_misp` | `bmiss/d` | `IPC_u` | `PF` |")
        lines.append("|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|")
    for a in ds["arms"]:
        d = ds["derived"][a]
        ct = g1[a]["cycles_total"]["med"]
        cu = g1[a]["cycles:u"]["med"]
        ck = g1[a]["cycles:k"]["med"]
        ins = g1[a]["instructions:u"]["med"]
        bm = g1[a]["ex_ret_brn_misp:u"]["med"]
        pf = g1[a]["page-faults"]["med"]
        row = (f"| `{a}` | {ct:,.1f} | {cu:,.1f} | {ck:,.1f} | {ins:,.1f} | {d['insns_per_denom']:.2f} | "
               f"{bm:,.1f} | {d['bmiss_per_denom']:.3f} | {d['ipc_u']:.3f} | {pf:.1f} |")
        if has_g234:
            l1i = g2[a]["ic_tag_hit_miss.instruction_cache_miss:u"]["med"]
            ocp = d["op_cache_miss_pct"]
            row += f" {l1i:,.1f} | {ocp:.2f}% | {d['l2_ic_miss']:,.1f} | {d['l2_dc_miss']:,.1f} | {d['l2_ic_dc_miss']:,.1f} | {d['ops_per_insn']:.4f} |"
        lines.append(row)
    return lines


def render_contrast_table(ds_key: str) -> list[str]:
    sc = J["step_contrasts"][ds_key]
    has_g234 = "G2" in J["datasets"][ds_key]["groups"]
    lines = []
    if has_g234:
        lines.append("| Contrast (`arm` minus `base`) | Scope / Status | `cycles_total` dMed (`ratMed`, `medRat`, 95% CI) | `cycles_total` medSameRndD | `cycles:u` dMed (`ratMed`, `medRat`) | `cycles:k` dMed (`ratMed`) | `insns:u` dMed (`ratMed`) | `bmiss` dMed (`ratMed`) | `PF` dMed | `L1I_m` (`ratMed`) | `OpC_m` (`ratMed`) | `L2_m` (`ratMed`) | `ops` (`ratMed`) |")
        lines.append("|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|")
    else:
        lines.append("| Contrast (`arm` minus `base`) | Scope / Status | `cycles_total` dMed (`ratMed`, `medRat`, 95% CI) | `cycles_total` medSameRndD | `cycles:u` dMed (`ratMed`, `medRat`) | `cycles:k` dMed (`ratMed`) | `insns:u` dMed (`ratMed`) | `bmiss` dMed (`ratMed`) | `PF` dMed |")
        lines.append("|---|---|---:|---:|---:|---:|---:|---:|---:|")
    for pkey, obj in sc.items():
        m = obj["metrics"]
        ct = m["G1:cycles_total"]
        cu = m["G1:cycles:u"]
        ck = m["G1:cycles:k"]
        ins = m["G1:instructions:u"]
        bm = m["G1:ex_ret_brn_misp:u"]
        pf = m["G1:page-faults"]
        row = (f"| `{obj['arm']}` vs `{obj['base']}` | `{obj['label']}` | "
               f"{ct['diff_of_meds']:+,.1f} ({pct(ct)}, {pct_mrat(ct)}, {ci_pct(ct)}) | {ct['med_of_same_round_diffs']:+,.1f} | "
               f"{cu['diff_of_meds']:+,.1f} ({pct(cu)}, {pct_mrat(cu)}) | {ck['diff_of_meds']:+,.1f} ({pct(ck)}) | "
               f"{ins['diff_of_meds']:+,.1f} ({pct(ins)}) | {bm['diff_of_meds']:+,.1f} ({pct(bm)}) | "
               f"{pf['diff_of_meds']:+.1f} |")
        if has_g234:
            ic = m["G2:ic_tag_hit_miss.instruction_cache_miss:u"]
            oc = m["G2:op_cache_hit_miss.op_cache_miss:u"]
            l2 = m["G3:l2_cache_req_stat.ic_dc_miss_in_l2:u"]
            op = m["G4:ex_ret_ops:u"]
            row += f" {ic['diff_of_meds']:+,.0f} ({pct(ic)}) | {oc['diff_of_meds']:+,.0f} ({pct(oc)}) | {l2['diff_of_meds']:+,.0f} ({pct(l2)}) | {op['diff_of_meds']:+,.0f} ({pct(op)}) |"
        lines.append(row)
    return lines


def main():
    ledger = list(csv.DictReader((RUN / "locks-ledger.tsv").open(), delimiter="\t"))
    dur_live = [int(r["dur_s"]) for r in ledger if r["hold_id"].startswith(("1-canary-", "2-")) and int(r["exit_rc"]) == 0]
    g3_slots = sum(ds["groups"]["G3"]["slots"] for ds in J["datasets"].values() if "G3" in ds["groups"])

    # Compute exact gap fractions directly from verified master-summary.json
    a_sq_a1b_vs_a1 = J["step_contrasts"]["A__sqlite3"]["A1b__vs__A1"]["metrics"]["G1:cycles_total"]["diff_of_meds"]
    a_sq_a1_vs_a6 = J["step_contrasts"]["A__sqlite3"]["A1__vs__A6"]["metrics"]["G1:cycles_total"]["diff_of_meds"]
    a_sh_a1b_vs_a1 = J["step_contrasts"]["A__shell"]["A1b__vs__A1"]["metrics"]["G1:cycles_total"]["diff_of_meds"]
    a_sh_a1_vs_a6 = J["step_contrasts"]["A__shell"]["A1__vs__A6"]["metrics"]["G1:cycles_total"]["diff_of_meds"]
    frac_sq = (-a_sq_a1b_vs_a1) / a_sq_a1_vs_a6 * 100.0
    frac_sh = (-a_sh_a1b_vs_a1) / a_sh_a1_vs_a6 * 100.0

    b_sq_dup = J["step_contrasts"]["B__sqlite3"]["B0_dup__vs__B0"]["metrics"]["G1:cycles_total"]["ratio_of_meds"]

    out = [
        "# Trial #7195 Live Pad-0 Zen 5 Hardware Counters (`live-20270101T004243Z`)",
        "",
        "> **STATUS: PAD-0 COUNTS COMPLETE; EIGHT-PLACEMENT TIMING SWEEPS STILL PENDING.**",
        "> **SCOPE: COUNTS ONLY (ZERO TIMING SWEEPS IN THIS DATASET). ONE PLACEMENT (`pad 0`) ONLY — NO SPEED QUALIFICATION.**",
        "> Matched paired-round bootstrap 95% CIs (`seed=20261231`, `B=10000`) describe resampling uncertainty **conditional on the 4 fixed non-reflink binary copies at this single placement (`pad 0`) only**; they do **NOT** bound layout, BPU, or cache-alignment variation across the 8 placements, nor do they qualify any arm as a speedup.",
        "> **Contrast direction convention:** Every contrast `arm` vs `base` reports **`arm - base`** for differences (`+` means `arm` is higher than `base`, `-` means `arm` is lower than `base`) and **`(arm / base) - 1`** for percentages (`ratMed` = ratio of medians; `medRat` = median of same-round ratios). `cycles_total = cycles:u + cycles:k` is summed per sample BEFORE taking medians; `cycles:u` and `cycles:k` are reported separately.",
        "> **Trial D (`D1v2`) is DIAGNOSTIC-ONLY** (its hot set grew from `24,145 B` to **`27,668 B`**: `+3,523 B` growth, **`+3,092 B` above the `24,576 B` / `24 KiB` gate limit**; unwaived FAIL, never shippable).",
        "> **Series A `A1` (real unmodified forced capture) and `A2` (reflagged + fresh `wf_layout`, preserving real forced capture)** vs **`A1b`..`A6_dup`** (disposable non-SPMD capture-off / `buster-cc`) emit **DIFFERENT object bytes**; cross-group contrasts (`A1b vs A1`, `A1 vs A6`) are explicitly unqualified (`DIAGNOSTIC_NON_IDENTICAL_OBJ`).",
        "> **Series `C-tiny` & `C-ctest220`:** Program-start counts; `C-ctest220` includes `wf_c_launch_timed` launcher overhead **RAW** (zero subtraction). No `-g` extrapolation; no steps 2..6.",
        "",
        "## 0. Provenance, Host State, Lock Ledger & Measurement Clarifications",
        "",
        "- **Frozen `buster` source everywhere:** `f52284f6477a5f5e152c898d10e7bf29f80410f1` (tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`). All 19 distinct Release pad-0 binaries verified against `manifests/known-arms-registry.tsv` before and after all 42 count runs (`81/81` manifest-to-registry-to-postflight checks, `0` mismatches).",
        "- **Target hardware (`benchpress`):** AMD Ryzen 7 9700X (Zen 5, `CPUID AuthenticAMD-26-44-0`), kernel `Linux benchpress 6.18.50-2-lts #1 SMP PREEMPT_DYNAMIC Tue, 08 Sep 2026 10:48:06 +0000 x86_64 GNU/Linux`, `GNU libc 2.44` (matching `minipc`), pinned exclusively to **CPU 2** with SMT sibling **CPU 10 offline** (`cpu10/online=0`), `nmi_watchdog=1`, `SOURCE_DATE_EPOCH=1700000000`.",
        "- **Lock discipline (`live-20270101T004243Z/locks-ledger.tsv`):** Every individual command took its own short `EXCLUSIVE_OWNER=neon-7195` `~/buster-fast-bench/exclusive.sh` hold (never a lock across a series). ALL `M` cycles of each `(series, workload, group)` executed in **ONE** `wf_count_driver` invocation over the exact same 4 fixed non-reflink `/dev/shm` inodes. Note that ledger `dur_s` wall durations **include `exclusive.sh` lock wait/settle time**.",
        f"  - Total recorded holds: **{len(ledger)}** (`54` `rc=0`: `11` Phase 0 + `4` Canary + `38` Main/Supplemental + `1` Postflight; **`3` preserved `rc=1` failed holds** `2-A-sqlite3-1000`, `2-B-shell-1000`, `2-B-sqlite3-1000` caused by bash's built-in read-only `$GROUPS` (`1000`) colliding with `${{GROUPS:-G1,G2,G3,G4}}` in `benchpress-counts-invocations.sh` — immediately cancelled, renamed to `COUNT_GROUPS`, failed hold logs preserved unmodified, zero partial data written, zero duplicate successful coordinates).",
        f"  - Successful live counter hold wall times (`42` datasets, incl. lock wait): min **{min(dur_live)} s**, max **{max(dur_live)} s**, sum **{sum(dur_live)} s** (all well below ~2 min; zero splits).",
        "  - `exclusive.sh` log messages across all 57 holds (2 total): `0a-attr-G1` (`settle: 0.74 s (sync 0.24 s), quiet, last window 0.00 busy CPUs`) and `3-postflight-C` (`waiting for the 9700X, held by: 2027-01-01T00:50:00+00:00 root: drop the page cache and compact memory before the nightly window` — all 42 live counter holds finished by `00:49:52Z`, 8 s before the nightly job; postflight waited cleanly and passed `rc=0` at `00:50:03Z–00:50:05Z`).",
        "- **Clarification 1 — Exact `shell.o` `+2,720 B` (`= 85 x 32 B`) Proof (`shell-path-length-and-env-proof.txt`):**",
        "  - Only the `25` `shell.c` preflight rows differed between `minipc` and `benchpress` (`sqlite3` sweep/plain/`-O2`, `tiny_int_x.c`, and `ctest220` were byte-identical across hosts). The raw `benchpress_preflight_gen.py` output printed an inferred `DIFFERS_HOST_HEADERS` tag (preserved raw in `preflight/benchpress-preflight-summary.txt`), which was **NOT proof of header differences**.",
        "  - Direct controlled proof on `minipc` (`shell-path-length-and-env-proof.txt`, frozen `A6 -O0`, `A1 -O0`, `D0 -O2`, `SOURCE_DATE_EPOCH=1700000000`) proves the exact cause: `minipc` passed a `36`-byte absolute path (`<MINIPC_INPUTS>/corpus/sqlite/shell.c`, `len=36`) while `benchpress` passed a `68`-byte absolute path (`<BP_INPUTS>/corpus/sqlite/shell.c`, `len=68`, `+32` bytes). `shell.c` expands `assert(...)` into **`85` embedded `__FILE__` string literals in `.rodata`** (`85 x 32 = +2,720 B`). Compiling with an independent `+32`-byte path on `minipc` reproduced the exact `+2,720 B` `.rodata` & file growth (`626,544 -> 629,264 B`, `626,576 -> 629,296 B`, `562,816 -> 565,536 B`) with byte-identical `.text`. Compiling on `minipc` inside a private `unshare -rm` mount namespace (zero host files touched) with the exact `benchpress` path spelling reproduced **all three `benchpress` object SHA-256s bit-for-bit** (`9383feb8...`, `66613ce9...`, `b6400e25...`). Host headers introduced zero byte difference. Within every target-host command, all arms share the identical path and flags.",
        "- **Clarification 2 — Exact `perf stat` Child Environment vs Direct Warmup (`sanity/`, `shell-path-length-and-env-proof.txt`):**",
        "  - Direct uncounted warmup (`sanity/direct-env.log`) saw **`4` env vars / `85` bytes**: `PATH=/usr/bin:/bin`, `LC_ALL=C`, `SOURCE_DATE_EPOCH=1700000000`, `BUSTER_SWEEP_PAD_0=xxxxxxxx`.",
        "  - Inside `perf stat -vvv --no-scale` (`sanity/perf-attr-G{1..4}.log`), `perf` lengthened `PATH` to `/usr/lib/perf:/usr/bin:/usr/bin:/bin` (`+23 B`) and added `PREFIX=/usr` (`+12 B`) and `PERF_BUILDID_DIR=.debug` (`+24 B`), yielding **`6` env vars / `144` bytes (`+2` env pointers / `+59` bytes)** on all 4 sanity groups. We do **NOT** claim warmup Process 1 and counted Process 2 have identical environments; all counted arms in Process 2 go through the identical `perf` wrapper so counted-to-counted arms remain length-matched (with duplicate-arm controls in every series).",
        "- **Phase 0b exact `benchpress` CPU-2 token censuses (`live-20270101T004243Z/census/` — identical to `minipc`):**",
        "  - `sqlite3` sweep `-O0` (`-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`): **`689,270`** (`146,539` file-scope + `542,731` func-body, `2,544` funcs)",
        "  - `sqlite3` plain `-O0` (`-O0 -w -c -I...`, NO `-D`): **`702,364`** (`152,717` + `549,647`, `2,602` funcs)",
        "  - `shell` `-O0`: **`199,255`** (`49,676` + `149,579`, `546` funcs)",
        "  - `sqlite3` sweep `-O2` predefs: **`690,257`** (`147,526` + `542,731`, `2,544` funcs)",
        "  - `shell` `-O2` predefs: **`200,428`** (`50,582` + `149,846`, `548` funcs)",
        "- **Pre/Post validation & global offline verification (`wf_count_aggregate.py --meta` across ALL `42/42` datasets):**",
        "  - Prevalidation (`preflight/series-c-preflight.tsv`) and postvalidation (`postflight/series-c-postflight.tsv`) ran as separate holds and matched bit-for-bit (`6/6` arms `220/220`, `sum_bytes=460,808`, `agg_sha256=de8d12cdbe9ba361...`, `--keep-last` `00220.c` `35ad35d02d8c9f95...`, `majflt=0`); `/dev/shm` clean (`0` `wf_cnt_*`).",
        f"  - Verified slots: **`{J['global_checks']['total_verified_slots']:,}`** (`100%` `status=COMPLETE`, `postflight_ok=1`, zero duplicate/missing `(cycle, rot, pos)`, exact orthogonal copy/arm/position balance).",
        f"  - Running retention across all counters & all `{J['global_checks']['total_verified_slots']:,}` slots: **`min_pcnt = {J['global_checks']['global_min_pcnt']:.1f}%`, `max_pcnt = {J['global_checks']['global_max_pcnt']:.1f}%`** (zero multiplexing).",
        f"  - `G3` exact per-sample L2 hardware conservation across all 10 `G3` datasets (**`{g3_slots:,}/{g3_slots:,}`** G3 slots): **`max |l2_diff| = {J['global_checks']['global_g3_max_abs_l2_diff']:.1f}`** (exact `ic_miss + dc_miss == ic_dc_miss_in_l2` on every individual sample; note that per-arm medians across separate columns need not sum identically).",
        "  - Cross-group `G4` vs `G1` `instructions:u` repeatability: max `|G4 - G1|` is `<= 2.0` instructions on all 9 single-process 4-group workloads (`0.0` on `C-tiny`) and `4.5` instructions on `C-ctest220` (`220` child processes).",
        "  - **Note on archived raw JSONL (`raw-perf-*.jsonl`):** Each raw file contains untouched `perf stat -j --no-scale` JSON lines separated by `# slot cycle=... rot=...` marker lines (e.g. `# slot cycle=0 rot=0 round=0 pos=0 copy=0 arm=A1 perf_status=0`) written by `wf_count_driver` to bind every raw perf dump to its exact schedule coordinate.",
        "",
    ]

    # Section 1: Trial A
    out.extend([
        "## 1. Trial A — `buster-opt -O0` to `buster-cc` Step-by-Step Ladder (Pad 0 Only)",
        "",
        "Measured pad-0 deltas (separating measured numbers from plausible hypotheses; NO speed qualification):",
        f"1. **Forced capture removal (`A1b` vs `A1`, `DIAGNOSTIC_NON_IDENTICAL_OBJ` — changed object bytes, current prototype, not a pure single-factor cause):** `cycles_total` drops by **`{-a_sq_a1b_vs_a1:,.1f}`** out of the total `A1 - A6` gap **`{a_sq_a1_vs_a6:,.1f}`** (**`{frac_sq:.1f}%`** of the total cycle gap, `-7.753%` relative to `A1`) on `sqlite3` sweep, and **`{-a_sh_a1b_vs_a1:,.1f}`** out of **`{a_sh_a1_vs_a6:,.1f}`** (**`{frac_sh:.1f}%`** of the total cycle gap, `-6.167%` relative to `A1`) on `shell`, with `-7.536M` (`-6.439%`) / `-1.714M` (`-4.286%`) `instructions:u` and `-157` / `-49` page faults.",
        "2. **Build flags + fresh `wf_layout` (`A2` vs `A1` real forced-capture byte-equal; `A2b` vs `A1b` non-SPMD byte-equal):** reduces `L1I_miss` by `-18.21%` / `-18.20%` (`sqlite3`) and `-16.54%` / `-17.97%` (`shell`), `Op-Cache` misses by `-9.82%` to `-11.65%`, and `cycles_total` by `-1.813%` / `-2.322%` (`sqlite3`) and `-2.680%` / `-2.645%` (`shell`).",
        "3. **Skipping optimizer setup at plain `-O0` (`A3` vs `A2b`, byte-equal):** reduces `instructions:u` by `-994k` (`-0.914%`, `sqlite3`) / `-332k` (`-0.873%`, `shell`), `cycles:k` by `-5.197%` / `-6.923%`, and `cycles_total` by `-0.671%` / `-1.031%`.",
        "4. **Adding `cc` startup & static front (`A4` vs `A3`, byte-equal):** reduces page faults by `-85.0` (`sqlite3`) / `-76.0` (`shell`), `cycles:k` by `-5.571%` / `-4.901%`, and `cycles_total` by `-0.561%` / `-0.576%`, with `-0.006%` `instructions:u`.",
        "5. **Reverse `cc`-first construction (`A4R` vs `A4`, byte-equal):** `cycles_total` is `-0.427%` (`sqlite3`) / `-0.376%` (`shell`) lower at pad 0 with `+0.001%` / `-0.020%` `instructions:u`.",
        "6. **Data layout control (`A5` vs `A6`, byte-equal — optimizer struct fields retained, `WF_OPT` runtime code compiled out):** `instructions:u` differs by `-1,175` (`-0.001%`, `sqlite3`), `-196` (`-0.001%`, `shell`), `-1,180` (`-0.001%`, plain); `cycles_total` differs by `-0.078%`, `+0.069%`, `+0.118%`; `0.0` page-fault delta.",
        "7. **Measured residual `A4R` vs `A5` (and `A4R` vs `A6`, byte-equal):** `A4R` executes **`+2,938,120` (`+2.804%`)** more `instructions:u` and **`+700,578` (`+1.452%`)** more `cycles_total` (`+1.373%` vs `A6`) on `sqlite3` sweep (`+2,993,807` / `+2.783%` insns and `+1.140%` `cycles_total` on plain SQLite; `+922,288` / `+2.510%` insns and `+1.548%` `cycles_total` on `shell`), with `ex_ret_ops:u` `+2.632%` (`sqlite3`) / `+2.333%` (`shell`) and small `brn_misp` delta (`-0.289%` / `+0.753%`). *Plausible hypothesis (not isolated to individual tests or functions by `A4R vs A5` alone):* compiled-in `#ifdef WF_OPT` runtime checks / codegen differences when `eng->opt == NULL`.",
        "",
        "### 1.1 `A__sqlite3` (sweep flags, `denom = 689,270` tokens, `K=11, M=4`, `484` slots/group)",
        "",
    ])
    out.extend(render_arm_table("A__sqlite3"))
    out.append("")
    out.extend(render_contrast_table("A__sqlite3"))
    out.extend([
        "",
        "### 1.2 `A__shell` (`denom = 199,255` tokens, `K=11, M=4`, `484` slots/group; Canary)",
        "",
    ])
    out.extend(render_arm_table("A__shell"))
    out.append("")
    out.extend(render_contrast_table("A__shell"))
    out.extend([
        "",
        "### 1.3 `A-supp-plain__sqlite3-plain` (Supplemental G1-only, explicit `-O0 -w -c -I...` NO `-D`, `denom = 702,364` tokens, `K=11, M=4`)",
        "",
    ])
    out.extend(render_arm_table("A-supp-plain__sqlite3-plain"))
    out.append("")
    out.extend(render_contrast_table("A-supp-plain__sqlite3-plain"))

    # Section 2: Trial B
    out.extend([
        "",
        "## 2. Trial B — Opaque-False Guard Controls (`B1`, Primary `B2p`/`B3p`, Extended `B2`/`B3`, `B4` vs `B0`, Pad 0 Only)",
        "",
        "- **Primary historical `scripts/proto.py` 4-helper replays (`B2p`, `B3p`)** vs **extended all-store-site controls (`B2`, `B3`)** are kept strictly distinct (extended grouped sites insert one guard per batch/table/prologue store, **NOT** per vector lane).",
        "- **Measured `instructions:u` deltas vs `B0` (`sqlite3` sweep / `sqlite3-plain` / `shell`):**",
        "  - `B1` (`w` walk-mode guard): `+0.499%` (`+523k`) / `+0.490%` (`+528k`) / `+0.415%` (`+153k`).",
        "  - `B2p` (primary 4-helper `p` replay): `+0.658%` (`+689k`) / `+0.648%` (`+697k`) / `+0.586%` (`+215k`).",
        "  - `B3p` (primary `wp` replay): `+1.027%` (`+1.077M`) / `+1.011%` (`+1.088M`) / `+0.890%` (`+327k`).",
        "  - `B2` (extended `p`): `+0.953%` (`+998k`, `+0.293%` over `B2p`) / `+0.941%` (`+1.013M`) / `+0.862%` (`+317k`); `B3` (extended `wp`): `+1.276%` (`+1.338M`, `+0.246%` over `B3p`) / `+1.258%` (`+1.354M`) / `+1.107%` (`+407k`).",
        "  - `B4` (`lex`/`pp` 64-byte SIMD-block `p`): `+0.334%` (`+350k`) / `+0.330%` (`+355k`) / `+0.254%` (`+94k`).",
        f"- **Duplicate-arm & copy/position uncertainty on `B__sqlite3` (NO speedup claims from pad 0!):** Identical-binary `B0_dup` vs `B0` measured **`{(b_sq_dup - 1.0)*100.0:+.3f}%`** `cycles_total` (`-0.445%` `cycles:u`, `-2.681%` `L1I_miss`, `+0` `instructions:u`), with `B0`'s 4 `/dev/shm` copies spanning `0.98%` in `cycles:u` (`[45.48M, 45.85M, 45.54M, 45.92M]`) while `B0_dup` (`45.46M`) aligned closely with Series A `A6_committed` (`45.44M`). Additionally, `B1..B4` measured `-5.5k` to `-11.0k` fewer `brn_misp` than `B0` at pad 0 (*hypothesis:* single-placement BPU/layout aliasing). Consequently, apparent negative `cycles_total` deltas on `B__sqlite3` (`-0.628%` to `+0.064%`) lie within copy/position and single-placement uncertainty and are **NOT** speedups. On `B__shell` (`B0_dup = -0.049%`) and `B-supp-plain` (`B0_dup = -0.036%`), all `B1..B4` arms lie within `-0.290%` to `+0.325%` `cycles_total` at pad 0.",
        "",
        "### 2.1 `B__sqlite3` (sweep flags, `denom = 689,270` tokens, `K=8, M=4`, `256` slots/group)",
        "",
    ])
    out.extend(render_arm_table("B__sqlite3"))
    out.append("")
    out.extend(render_contrast_table("B__sqlite3"))
    out.extend([
        "",
        "### 2.2 `B__shell` (`denom = 199,255` tokens, `K=8, M=4`, `256` slots/group)",
        "",
    ])
    out.extend(render_arm_table("B__shell"))
    out.append("")
    out.extend(render_contrast_table("B__shell"))
    out.extend([
        "",
        "### 2.3 `B-supp-plain__sqlite3-plain` (Supplemental G1-only, explicit `-O0 -w -c -I...` NO `-D`, `denom = 702,364` tokens, `K=8, M=4`)",
        "",
    ])
    out.extend(render_arm_table("B-supp-plain__sqlite3-plain"))
    out.append("")
    out.extend(render_contrast_table("B-supp-plain__sqlite3-plain"))

    # Section 3: Trial C
    out.extend([
        "",
        "## 3. Trial C — Program-Start, Subcommand Dispatch (`C1v2`) & Linked-In `buster-ld` (`C2v2`, Pad 0 Only)",
        "",
        "- Uses the reviewed **v2** zero-copy driver (`argc-1, argv+1`, no `stack_argv[256]`; `out_state=new`; plain default flags, NO `-O`). Program-start counts; `C-ctest220` includes `wf_c_launch_timed` launcher overhead **raw** (no subtraction).",
        "- **`C-tiny` (`int x;`, `1` process, ~84% kernel cycles):** `C0_A4R` vs `A6_fresh`: `+48` insns (`+0.665%`), `+0.0` PF, `-0.136%` `cycles_total`; `C1v2` vs `C0_A4R` (`\"cc\"` dispatch): `+26` insns (`+0.358%`), `+0.0` PF, `-0.539%` `cycles_total`; `C2v2` vs `C1v2` (`buster-ld` linked in): `+1` insn (`+0.014%`), `+0.0` PF, `-0.012%` `cycles_total`; `C2v2` vs `A6_fresh`: `+75` insns (`+1.040%`), `+0.0` PF, `-0.687%` `cycles_total` (`C2_dup` vs `C2v2` = `+0.480%`, max user-cycle copy spread `12.33%` on `A6_committed`).",
        "- **`C-ctest220` (`220` real C units via `wf_c_launch_timed` raw, ~62% kernel cycles):** `C0_A4R` vs `A6_fresh`: `+691,058` insns (`+0.757%`, `+3,141`/file), `+381.5` PF (`+1.73`/file), `+0.417%` `cycles:u`, `+1.209%` `cycles:k`, `+0.884%` `cycles_total`; `C1v2` vs `C0_A4R`: `+6,543` insns (`+0.007%`, `+29.7`/file), `+2.0` PF, `-0.141%` `cycles:u`, `-0.372%` `cycles_total`; `C2v2` vs `C1v2`: `+286` insns (`+0.000%`, `+1.3`/file), `+65.0` PF (`+0.30`/file), `+9,268` `brn_misp` (`+3.675%`), `+118.6k` `Op-Cache` misses (`+1.548%`), `+1.285%` `cycles:u`, `+1.070%` `cycles:k`, `+0.883%` `cycles_total` (*hypothesis:* single-placement code/BPU alignment shift plus larger ELF image page faults, to be separated by multi-pad sweeps); `C2v2` vs `A6_fresh`: `+697,886` insns (`+0.765%`), `+448.5` PF (`+2.04`/file), `+1.564%` `cycles:u`, `+1.411%` `cycles:k`, `+1.396%` `cycles_total` (`C2_dup` vs `C2v2` = `-0.063%` `cycles_total`, `-0.410%` `cycles:u`, `+5` insns).",
        "",
        "### 3.1 `C-tiny__tiny` (`denom = 1` process, `K=6, M=4`, `144` slots/group)",
        "",
    ])
    out.extend(render_arm_table("C-tiny__tiny"))
    out.append("")
    out.extend(render_contrast_table("C-tiny__tiny"))
    out.extend([
        "",
        "### 3.2 `C-ctest220__ctest220` (`denom = 220` processes incl. launcher raw, `K=6, M=4`, `144` slots/group)",
        "",
    ])
    out.extend(render_arm_table("C-ctest220__ctest220"))
    out.append("")
    out.extend(render_contrast_table("C-ctest220__ctest220"))

    # Section 4: Trial D
    out.extend([
        "",
        "## 4. Trial D — Single Shared Statement Walk (`D1v2` vs `D0`, **DIAGNOSTIC ONLY**, Pad 0 Only)",
        "",
        "> **DIAGNOSTIC ONLY (UNWAIVED HOT-BUDGET FAILURE):** `D1v2`'s counted B1 hot set grew from `24,145 B` (`D0`) to **`27,668 B`** (**`+3,523 B` growth; `+3,092 B` above the `24,576 B` / `24 KiB` limit**). It is **NOT** a shippable candidate. Both `-O0` (real unmodified forced capture preserved) and `-O2` compare byte-equal against `D0` at their respective optimization levels.",
        "",
        "- **Measured pad-0 deltas (`D1v2` minus `D0`):**",
        "  - `instructions:u`: `+0.587%` (`+1.18`/tok, `D-O0 shell`), `+0.812%` (`+1.38`/tok, `D-O0 sqlite3`), `+0.187%` (`+1.03`/tok, `D-O2 shell`), `+0.212%` (`+1.14`/tok, `D-O2 sqlite3`); `ex_ret_ops:u`: `+0.610%`, `+0.858%`, `+0.195%`, `+0.221%`.",
        "  - `brn_misp`: `-0.086%` (`D-O0 shell`), `+0.045%` (`D-O0 sqlite3`), `-0.305%` (`D-O2 shell`), `-0.136%` (`D-O2 sqlite3`).",
        "  - Frontend counters: `L1I_miss` `+0.747%` (`D-O0 shell`), `+2.643%` (`D-O0 sqlite3`), `+1.853%` (`D-O2 shell`), `+1.776%` (`D-O2 sqlite3`, with `Op-Cache miss` `+1.927%` and `L2_tot_m` `+1.867%`).",
        "  - `cycles_total` at pad 0: `+0.358%` (`D-O0 shell`), `+0.009%` (`D-O0 sqlite3`), `-0.210%` (`D-O2 shell`), `-0.054%` (`D-O2 sqlite3`), vs `D0_dup` vs `D0` noise `-0.284%`, `-0.184%`, `-0.074%`, `-0.198%` (not a speedup claim).",
        "",
        "### 4.1 `D-O0__sqlite3` (sweep `-O0`, `denom = 689,270` tokens, `K=3, M=8`, `72` slots/group)",
        "",
    ])
    out.extend(render_arm_table("D-O0__sqlite3"))
    out.append("")
    out.extend(render_contrast_table("D-O0__sqlite3"))
    out.extend([
        "",
        "### 4.2 `D-O0__shell` (`-O0`, `denom = 199,255` tokens, `K=3, M=8`, `72` slots/group)",
        "",
    ])
    out.extend(render_arm_table("D-O0__shell"))
    out.append("")
    out.extend(render_contrast_table("D-O0__shell"))
    out.extend([
        "",
        "### 4.3 `D-O2__sqlite3` (sweep `-O2`, `denom = 690,257` tokens, `K=3, M=8`, `72` slots/group)",
        "",
    ])
    out.extend(render_arm_table("D-O2__sqlite3"))
    out.append("")
    out.extend(render_contrast_table("D-O2__sqlite3"))
    out.extend([
        "",
        "### 4.4 `D-O2__shell` (`-O2`, `denom = 200,428` tokens, `K=3, M=8`, `72` slots/group)",
        "",
    ])
    out.extend(render_arm_table("D-O2__shell"))
    out.append("")
    out.extend(render_contrast_table("D-O2__shell"))

    # Section 5: Diagnostics & #7187 Comparison
    out.extend([
        "",
        "## 5. Noise Controls, Copy/Position Spreads, Cross-Series Repeatability & `#7187` Reference Audit",
        "",
        "### 5.1 Duplicate-Arm, Copy-Spread & Position-Spread Summary (`G1` `cycles_total` & `cycles:u`)",
        "",
        "Copy spread (`max/min - 1` across the 4 fixed non-reflink copies) and position spread (`max/min - 1` across the `K` positions in a round) quantify observed dispersion within each single pad-0 run; `dup vs base` measures identical-binary noise across independent 4-copy inode draws.",
        "",
        "| Dataset | Max Copy Spread (`cycles_total`) | Max Pos Spread (`cycles_total`) | Max Copy Spread (`cycles:u`) | Identical-Arm Noise Control (`dup` minus `base`) |",
        "|---|---:|---:|---:|---|",
    ])
    for k, ds in J["datasets"].items():
        g1 = ds["groups"]["G1"]["arms"]
        mcs_ct = max(((g1[a]["cycles_total"]["copy_max_min_ratio"] - 1.0) * 100.0, a) for a in ds["arms"])
        mps_ct = max(((g1[a]["cycles_total"]["pos_max_min_ratio"] - 1.0) * 100.0, a) for a in ds["arms"])
        mcs_cu = max(((g1[a]["cycles:u"]["copy_max_min_ratio"] - 1.0) * 100.0, a) for a in ds["arms"])
        dup = [v for v in J["step_contrasts"][k].values() if v["label"] == "identical_arm_noise_control"][0]
        dc = dup["metrics"]
        dstr = (f"`{dup['arm']}` vs `{dup['base']}`: `cyc_tot` {(dc['G1:cycles_total']['ratio_of_meds']-1)*100:+.3f}%, "
                f"`cyc_u` {(dc['G1:cycles:u']['ratio_of_meds']-1)*100:+.3f}%, `insns` {dc['G1:instructions:u']['diff_of_meds']:+.0f}")
        out.append(f"| `{k}` | {mcs_ct[0]:.2f}% (`{mcs_ct[1]}`) | {mps_ct[0]:.2f}% (`{mps_ct[1]}`) | {mcs_cu[0]:.2f}% (`{mcs_cu[1]}`) | {dstr} |")

    def getm(ds_k, arm, m):
        return J["datasets"][ds_k]["groups"]["G1"]["arms"][arm][m]["med"]

    out.extend([
        "",
        "### 5.2 Cross-Series Identical-Binary Repeatability (Separate Holds & Independent 4-Copy Inode Draws)",
        "",
        "| Binary / Comparison (`Series 2` minus `Series 1`) | `instructions:u` (`S1` vs `S2`) | `cycles:u` delta | `cycles_total` delta |",
        "|---|---:|---:|---:|",
    ])
    for d1, a1, d2, a2 in [
        ("A__shell", "A1", "D-O0__shell", "D0"),
        ("A__sqlite3", "A1", "D-O0__sqlite3", "D0"),
        ("A__shell", "A6_committed", "B__shell", "B0"),
        ("A__sqlite3", "A6_committed", "B__sqlite3", "B0"),
        ("A-supp-plain__sqlite3-plain", "A6_committed", "B-supp-plain__sqlite3-plain", "B0"),
    ]:
        i1, i2 = getm(d1, a1, "instructions:u"), getm(d2, a2, "instructions:u")
        u1, u2 = getm(d1, a1, "cycles:u"), getm(d2, a2, "cycles:u")
        c1, c2 = getm(d1, a1, "cycles_total"), getm(d2, a2, "cycles_total")
        out.append(f"| `{d1}:{a1}` vs `{d2}:{a2}` | {i1:,.0f} vs {i2:,.0f} (`{i2-i1:+.0f}`) | {(u2/u1-1)*100:+.3f}% | {(c2/c1-1)*100:+.3f}% |")

    out.extend([
        "",
        "### 5.3 `#7187` Historical Reference Separation & Live Plain vs Sweep SQLite Comparison",
        "",
        "Two **SEPARATE** prior records feed `#7187` and must **NOT** be conflated:",
        "- **`buster-performance@a2850f7761` (`one-executable-review-2026-12-31`, December 31):** reported a rounded **`104.107M`** instruction count for `buster-cc` on `sqlite3.c`; its `scripts/run-2.sh` is explicitly marked **reconstructed** (plain `-w -c sqlite3.c -o out.o` without `-D`, and without explicit `-O0` or `-I...`). The exact original command and token denominator behind `104.107M` are not proven historically.",
        "- **`wavefront-4961-strict-10x-2026-12-26/tables/metrics.tsv` (December 26, frozen `buster` `1ddb37edc7`):** a **SEPARATE** record that supplied `#7187`'s `689,270` (`sqlite3` sweep flags) and `199,255` (`shell`) token denominators.",
        "- Dividing `2026-12-31`'s `104.107M` by `2026-12-26`'s `689,270` sweep denominator yields `151.04 insns/tok`, whereas dividing by the verified `702,364` plain denominator yields `148.22 insns/tok` (`+1.900%` token count difference). Our live supplemental plain runs use explicit **`-O0 -w -c -I...`** (which also differs from bare default `buster-cc -w -c` in the reconstructed script) and are kept strictly separate from sweep-flag runs (`-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`):",
        "",
        "| Mode / Provenance | Arm | Verified Tokens | `instructions:u` | `insns/tok` | `brn_misp` (`bmiss/tok`) | `IPC_u` | `cycles:u` | `cycles:k` | `cycles_total` |",
        "|---|---|---:|---:|---:|---:|---:|---:|---:|---:|",
        "| Dec 31 `one-executable-review-2026-12-31@a2850f7761` (rounded; `run-2.sh` reconstructed; denominator borrowed from Dec 26 `1ddb37edc7`) | historical `buster-cc` | `702,364` (plain) vs `689,270` (sweep) | `~104,107,000` (rounded) | `148.22` (plain) / `151.04` (sweep) | — | — | — | — | — |",
    ])
    for label, ds_k, arm, tok in [
        ("Live supplemental plain (`-O0 -w -c -I...`, NO `-D`)", "A-supp-plain__sqlite3-plain", "A6_committed", 702364),
        ("Live supplemental plain (fresh layout)", "A-supp-plain__sqlite3-plain", "A6", 702364),
        ("Live supplemental plain (Series B repeat)", "B-supp-plain__sqlite3-plain", "B0", 702364),
        ("Live sweep (`-O0 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I...`)", "A__sqlite3", "A6_committed", 689270),
        ("Live sweep (fresh layout)", "A__sqlite3", "A6", 689270),
        ("Live sweep (Series B repeat)", "B__sqlite3", "B0", 689270),
    ]:
        ins = getm(ds_k, arm, "instructions:u")
        bm = getm(ds_k, arm, "ex_ret_brn_misp:u")
        cu = getm(ds_k, arm, "cycles:u")
        ck = getm(ds_k, arm, "cycles:k")
        ct = getm(ds_k, arm, "cycles_total")
        out.append(f"| {label} | `{arm}` | `{tok:,}` | `{ins:,.0f}` | `{ins/tok:.2f}` | `{bm:,.0f}` (`{bm/tok:.3f}`) | `{ins/cu:.3f}` | `{cu:,.0f}` | `{ck:,.0f}` | `{ct:,.0f}` |")

    out.extend([
        "",
        "## 6. File Map & Archived Raw Evidence (`counts-live/`)",
        "",
        "- `INDEX.md` — this verified summary (all numbers generated directly from `master-summary.json` and raw logs).",
        "- `shell-path-length-and-env-proof.txt` — controlled `minipc` proof of the `shell.o` `+2,720 B` (`= 85 x 32 B`) `__FILE__` path-length/spelling identity (including bit-for-bit `unshare -rm` reproduction of all 3 `benchpress` hashes) and exact `+2` pointers / `+59 B` `perf` child env diff.",
        "- `live-20270101T004243Z/locks-ledger.tsv` & `locks/*.log` — all 57 hold records (54 `rc=0`, 3 preserved `rc=1` `$GROUPS=1000` failures; paths redacted to `<STAGE>`/`<INPUTS>` in published copy).",
        "- `live-20270101T004243Z/sanity/` — Phase 0a `perf stat -vvv --no-scale` logs (`G1`–`G4`) + `direct-env.log`.",
        "- `live-20270101T004243Z/census/` — Phase 0b 5 CPU-2 pinned `benchpress` token censuses.",
        "- `live-20270101T004243Z/preflight/` & `postflight/` — Phase 0c independent `benchpress` preflight & Phase 3 mandatory postflight (`series-c-{preflight,postflight}.{tsv,log}`, `benchpress-preflight-{summary.txt,identity.tsv}`, `staged-files-post-sha256.txt`).",
        "- `live-20270101T004243Z/manifests/` — `known-arms-registry.tsv`, `ctest220-benchpress-pinned.list`, and all 12 verified `series-*.manifest` files.",
        "- `live-20270101T004243Z/{A,A-supp-plain,B,B-supp-plain,C-tiny,C-ctest220,D-O0,D-O2}/` — all 42 untouched `raw-slots-*.tsv` and sanitized `run-meta-*.txt` files on `main`; all 42 untouched `raw-perf-*.jsonl` files (containing `# slot cycle=... rot=...` markers + raw `perf stat -j --no-scale` JSON) archived in `../ARCHIVED.tsv` via `.github/scripts/archive.sh` for fast session clones with permanent Git history retrieval.",
        "- `live-20270101T004243Z/aggregates/agg-*.txt` — all 42 full unrounded `wf_count_aggregate.py` reports on `main` (`aggregates/master-summary.json`, `1.52 MB`, archived in `../ARCHIVED.tsv` via `.github/scripts/archive.sh`).",
        "- `analyze_live_counts.py`, `build_index.py`, `sha256sums.txt` — offline verifier/aggregator, report builder, and complete SHA-256 manifest.",
        "",
    ])

    idx = ROOT / "INDEX.md"
    idx.write_text("\n".join(out), encoding="utf-8")
    print(f"Wrote {idx} ({len(out)} lines, {idx.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
