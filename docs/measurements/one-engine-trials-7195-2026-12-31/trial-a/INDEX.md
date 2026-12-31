# Trial A Preparation Review Index (`buster#7195`, Step 1 of `#7187`)

**Status:** Trial A preparation ONLY — **no timings, no experimental `perf` counts, no 9700X benchmark runs, no pushes to `buster`, no pushes to `buster-performance`, no PRs/issues touched.**
- Frozen `buster` commit: `f52284f6477a5f5e152c898d10e7bf29f80410f1` (tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`)
- Parent worktree branch: `neon/astra-7187-7195` (clean, 0 modified/untracked tracked files)
- Pinned toolchain: upstream Clang `23.1.4` + LLD `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), Zen 5 host flags (`BUSTER_HOST_ARCH=znver5`), pad-0 (`-DBUSTER_WF_HOT_PAD_BYTES=0` + `wf_text_pad.o` linked first)
- All paths below are relative to `build/evidence-7195/trial-a/`.

## Arms & Signed Disposable Branches (`repo/`, DCO-verified)

| Arm | Predecessor | Driver / Flags | Layout (`wf_layout_trial`, same-day batch) | 424×2 Plain `-O0` | 8 Corpora (1,594 units, `SOURCE_DATE_EPOCH`) | Source Patch | Layout Patch |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `A1` | frozen base | `opt.c` / `buster-opt` flags | none (unmodified) | vs `A6c`: `358 eq / 43 obj-diff / 23 rej` (exit 1) | `0/8` vs `A6c` (`8/8` vs `A2`) | *(none)* | *(none)* |
| `A1b` | `A1` | `opt.c` (`cfg.force_capture=false` ONLY) / `buster-opt` flags | none | vs `A6c`: **`848/848`** (`17/17` ctrl PASS, exit 0) | **`8/8`** vs `A6c` (`8/8` vs `A2b`) | `patches/a1b-source.patch` | *(none)* |
| `A2` | `A1` (real!) | `opt.c` / `buster-cc` flags + `cc.ld` | fresh `opt.layout` / `opt.order` | vs `A1`: **`848/848`** (exit 0) | **`8/8`** vs `A1` (`0/8` vs `A6c`) | `patches/a2-source.patch` | `patches/a2-layout.patch` |
| `A2b` | `A1b` | `opt.c` (`force_capture=false`) / `buster-cc` flags + `cc.ld` | fresh `opt.layout` / `opt.order` | vs `A1b` & `A6c`: **`848/848`** (exit 0) | **`8/8`** vs `A1b` & `A6c` | `patches/a2b-source.patch` (`a2b-from-a1b-source.patch`) | `patches/a2b-layout.patch` |
| `A3` | `A2b` | `opt.c` (`eng->opt=NULL` plain `-O0` + NULL guards) / `cc` flags | fresh `opt.layout` / `opt.order` | vs `A6c`: **`848/848`** (exit 0) | **`8/8`** vs `A6c` | `patches/a3-source.patch` (`a3-from-a2b-source.patch`) | `patches/a3-layout.patch` |
| `A4` | `A3` | `opt.c` + `cc` startup/static front/4 KiB read / `cc` flags | fresh `opt.layout` / `opt.order` | vs `A6c`: **`848/848`** (`17/17` ctrl PASS, exit 0) | **`8/8`** vs `A6c` | `patches/a4-source.patch` (`a4-from-a3-source.patch`) | `patches/a4-layout.patch` |
| `A4R` | frozen `cc.c` | `cc.c` + in-process optimizer behind `--wf-opt` (no `execve`) | fresh `cc.layout` / `cc.order` | vs `A6c`: **`848/848`** (`17/17` ctrl PASS, exit 0) | **`8/8`** vs `A6c` | `patches/a4r-source.patch` | `patches/a4r-layout.patch` |
| `A5` | frozen `cc.c` | `cc.c` + `BUSTER_WF_OPT_FIELDS_ONLY=1` (0 opt code/tests) | fresh `cc.layout` / `cc.order` | vs `A6c`: **`848/848`** (exit 0) | **`8/8`** vs `A6c` | `patches/a5-source.patch` | `patches/a5-layout.patch` |
| `A6` | frozen `cc.c` | unmodified `cc.c` / `buster-cc` flags | fresh `cc.layout` / `cc.order` | vs `A6c`: **`848/848`** (exit 0) | **`8/8`** vs `A6c` | `patches/a6-source.patch` (empty) | `patches/a6-layout.patch` |
| `A6_committed` | frozen `cc.c` | unmodified `cc.c` / `buster-cc` flags | untouched committed `cc.layout` / `cc.order` | reference baseline | reference baseline | *(none)* | *(none)* |

## Review File Map (Relative Paths Inside `build/evidence-7195/trial-a/`)

- **Manifests & Hashes:**
  - `branch-manifest.tsv` — signed branch/commit/tree IDs for all 10 arms in `repo/`
  - `bins/sha256sums.txt` — pad-0 binary sizes and SHA-256 hashes for all 10 arms
  - `layouts/sha256sums.txt` — fresh same-day `*.layout` and `*.order` hashes (`A2`, `A2b`, `A3`, `A4`, `A4R`, `A5`, `A6`)
  - `sha256sums.txt` — SHA-256 hashes of all patches, layouts, C tools, matrices, and probes
- **Source & Layout Patches (strictly separated):**
  - `patches/wf_layout_trial.patch` — minimal `--source FILE` parameter patch to `src/buster/tools/dev/layout.c`
  - `patches/{a1b,a2,a2b,a3,a4,a4r,a5,a6}-source.patch` (plus incremental `a2b-from-a1b-source.patch`, `a3-from-a2b-source.patch`, `a4-from-a3-source.patch`)
  - `patches/{a2,a2b,a3,a4,a4r,a5,a6}-layout.patch`
- **Validity Matrices & Input Audits:**
  - `spmd-input-audit.txt` — proves `0/424` plain-corpus and `0/10,827` benchmark-tree `.c`/`.h` SPMD token hits
  - `matrices/all-424-summary.txt` — summary of all 424×2 plain `-O0` matrices (`no_w` + `with_w`); full per-pair logs in `logs/compare-*.log` and raw TSVs in `matrices/<pair>/results_{no_w,with_w}.tsv`
  - `matrices/all-8-corpora-summary.txt` — exact byte-equality across all 8 benchmark corpora (`1,594` units) with `SOURCE_DATE_EPOCH=1700000000`; per-arm tables in `matrices/corpora8-*.tsv`
- **Verification Probes & Proofs:**
  - `probes/a1-a1b-capture-mode-spmd.log` — raw `--opt-capture-stats` before/after (`2550 -> 0` fns on `sqlite3`, `552 -> 0` on `shell`), mode probe, SPMD limitation probe
  - `probes/struct-layout-verification.txt` — C `sizeof`/`offsetof` proof (`A5 == A4 == A4R`, exact deltas vs `A6`)
  - `probes/symbol-walk-and-layout-audit.txt` — real optimizer/walk symbol sizes (`594–631` opt syms in `A1..A4R`, `0` in `A5..A6c`), `A4` vs `A4R` convergence, `A5` vs `A6` sizes, committed vs fresh `cc.layout` drift
  - `probes/a5-vs-a6-disasm-diff.txt` — `objdump -d` proof that `A5` has exact same instruction count as `A6` (`580/580` in `wf_eval_expr`, `829/829` in `wf_lower_function_body_fast`), differing only in `+0x18`/`+0x40` `WfEngine` offsets & call targets
  - `probes/mode-dispatch-diag-matrix.txt` — `-O0`/`-O2`/`--opt-list` reachability, standalone isolated `A4R --wf-opt -O2` `strace` zero-child-`execve` proof, non-plain `-O0` preservation on `A3`/`A4`, SPMD limitation matrix, special CLI/usage/fatal/`@manifest`/error-recovery probes across all 10 arms
  - `probes/check-placements-verification.txt` — `wf_bench --check-placements` on `p0`/`p528` for `A6` (7 syms PASS), `A4` (10 syms PASS), `A4R` (10 syms auto-selected PASS), and honest cross-list refusal `A6 ::: A4R`
  - `probes/dco-and-hygiene.txt` — `build/dco audit` across all 10 disposable branches + clean parent `buster` worktree
- **C Helper Tools (one-off analysis, not committed to `buster`):**
  - `tools/layout_trial.c` (binary `tools/wf_layout_trial`)
  - `tools/check_struct_layout.c`
  - `tools/check_8_corpora.c`
- **Item 7 Zen 5 Counter Research (No Measured Workloads Run):**
  - `benchpress-config-and-perf-list.txt` — raw single short read-only `exclusive.sh` capture of `README-9700x.md`, host knobs, and Zen 5 `perf list --details`
  - `counter-plan-zen5.md` — verified non-multiplexed 5-HW-event groups (`G1`–`G4`, zero `0x81`, real L2 IC & DC requests/hits) and orthogonal rotated balanced schedule (`K=9` incl. genuine duplicate control `A6_dup`, `36` counted runs/arm; `A6` vs `A6_committed` explicitly marked profile-staleness)

## Trial A Follow-Up Verification & Disposable Sweep Glue (Added After Astra Review)

- **Independent Sensitivity Faults (`faults/`, kept separate from timed `bins/` and `repo/`):**
  - `faults/a3-fault-setup.patch`, `faults/a4r-fault-execve.patch`, `faults/sha256sums.txt`
  - `tools/probe_sym_hits.c` — C `ptrace` ELF64 symbol-hit & `execve` verifier operating directly on unmodified pad-0 binaries
  - `probes/fault-sensitivity-proofs.txt` — Fault 1 (`A3` forced `needs_opt=true` at `-O0`: byte check passes, `probe_sym_hits` + GDB reject `hits=1`, restored `A3`/`A4`/`A4R` pass `hits=0` at `-O0` and `hits=1` on `-O2`/`--wf-opt -O2`), Fault 2 (`A4R` `execve` delegation: succeeds with identical `44d349ea...` object when sibling present, fails `strace execve_count=2`, `probe_sym_hits execs=2/hits=0`, and isolated run; restored honest `A4R` passes isolated `execve_count=1/hits=1`), and bare `-o --wf-opt` output operand assertion (`hits=0`, `wf_opt_no`, byte-equal to `A6_committed`)
- **Exact `cli14` Capture Stats & Clock Sensitivity Proof:**
  - `probes/cli14-exact-matrix-capture-stats.log` — exact 424-matrix 14-flag `cli14` stats matching `baseline/capture-stats.log` (`A1`: `3,759` fns / `5acb0afb...` on `sqlite3`, `666` / `169,085` / `19879d6c...` on `shell`; `A1b`: `0` fns / byte-equal to `A6_committed`), preserving `probes/a1-a1b-capture-mode-spmd.log` untouched with discrepancy explanation
  - `probes/clock-epoch-proof-all8.txt` — same-driver `SOURCE_DATE_EPOCH` proof across all 8 corpora (`1700000000` vs `1700000061` and `1700086461`): proves `raddbg`, `radbin`, `lnk` all embed `__DATE__` (and `lnk` also `__TIME__`, exact 2-byte `.rodata` diff at `0x14216d`/`0x142170`: `22:13:20` vs `22:14:21`), preserving `matrices/lnk-same-time-check.txt`
- **Boundary, Batch, and Comparator Verdict Checks:**
  - `probes/a4-a4r-boundary-and-batch-tests.txt` — `4095/4096/4097` & `65535/65536/65537` byte boundary tests (`plain`, `inc_early`, `inc_after_4k`) + `valid+valid`, `valid+bad`, `bad+valid` batch tests across `A3`, `A4`, `A4R`, `A6`, `A6_committed` (100% PASS, zero crashes on `eng->opt=NULL`)
  - `tools/compare_o0_v2.py` & `matrices/all-424-v2-reaggregate.txt` — fixes `--skip-controls` verdict reporting (never emits `controls_ok=True` when skipped; confirmed `0` `.tsv` files contain `controls_ok`)
- **Approved Disposable Sweep Glue Patches (Astra Approved for Later Timings; No Timing Executed Yet):**
  - `patches/wf_bench_epoch_upload.patch` — minimal controller-prefix patch forwarding ONLY digit-validated `SOURCE_DATE_EPOCH` in `wfs_upload`
  - `patches/wf_bench_a4r_hotset.patch` — minimal per-side hot-set selection (`A6` 7-sym direct vs `A4R` 10-sym opt+direct), isolated `--wf-opt` verification while keeping honest `WFS_MODE_CC`, and common-function `(addr & 0xfff)` offset-shift reporting
  - `patches/wf_bench_trial_a_glue.patch` & `probes/wf-bench-glue-selftest.txt` — combined patch + full `wf_bench --self-test` PASS + `--check-placements` on `A6`/`A4R`
- **Baseline Record Typo Fixed:** `baseline/build-and-inputs.md` corrected from `V1..V5` to `V1..V3` in the published `buster-performance` record.
