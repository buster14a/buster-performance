# Trial D (Statement Walk Only) Preparation Review Index (`buster#7195`, Step 1 of `#7187`)

**Status:** Trial D statement-walk preparation (`D1v2`, resolving all review & second-review items on `D1`/`D1v2`) on `minipc` ONLY — **no timings, no experimental `perf` counts, no 9700X (`benchpress`) access, no pushes to `buster`, no edits to the published `buster-performance` record (`a13b011b72`), no PRs/issues touched, no expression-walk (`lower_walk_expr.c`) changes.**
- Frozen `buster` commit: `f52284f6477a5f5e152c898d10e7bf29f80410f1` (tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`)
- Parent worktree branch: `neon/astra-7187-7195` (clean, `0` dirty entries, `build/dco audit` clean)
- Signed `D1v2` candidate (`trial-d/d1v2`): **`093640471bf59ec974a3bda66f748b122a667618`** (tree `95875abcd57f5a355dbfff0c0b2e4fb50a08de11`, pad-0 binary `784300c14a3b83daeff32d54735ea7ccd3e99417a66aba1d6bed90739ea8d27a`) — **UNCHANGED** across second review.
- **Hot-set gate result (preserved, NOT waived):** `27,668 B` vs `24,576 B` (`+3,092 B` over limit; `0` `vzeroupper`). All Trial D counts and sweeps are **diagnostic-only, never a shippable change**.
- Paired controls: unmodified frozen `buster-opt` (`D0 == Trial A A1` bit-for-bit: `2a9cb4e7a4b1749bac04509a4be14cb7dc50d90fb48129d4471b118dbcf82c34`) with its exact original `drivers.flags` (`-O3 -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Werror -fno-pie`, Zen 5 host flags `-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5`, static `-Wl,-e,wf_cc_start`) and default behavior at `-O0` (preserving forced capture & SPMD) and `-O2`.
- Toolchains verified:
  - Pinned upstream `clang version 23.1.4` + `LLD 23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`)
  - User-local cached `gcc (GCC) 16.2.1 20260810` (`gcc-20260810/bin/gcc`, from `<PKG_CACHE>/gcc-16.2.1+r23+gd564253eb6c8-3-x86_64_v4.pkg.tar.zst`) — distinct from host `/usr/bin/gcc` (`gcc (GCC) 16.2.1 20261122`).
- All paths below are relative to `build/evidence-7195/trial-d/`.

## 1. Signed Disposable Branches, Patches & Real Section/Helper Sizes (`repo/`, DCO + `git diff --check` Clean)

| Arm | Signed Commit (Tree) | Pad-0 Binary SHA-256 (`file` / `.text`) | `.text.wf_opt_b1` | `.text.wf_hot_be_walk` | Counted B1 Hot Total (`<= 24,576 B`?) | Mode-Specific Cold Helpers Outside Hot Budget | Patches |
| --- | --- | --- | ---: | ---: | --- | ---: | --- |
| `D0` (frozen control) | `f52284f6477a` (`ee0e46f44f47`) | `2a9cb4e7a4b1...` (`4,747,104 B` / `0x34e4fe`) | `24,145 B` | `4,212 B` (`wf_lower_function_body_base`) | `24,145 B` (PASS; `wf_sink_walk_body` `2,615 B` inside `.text.wf_opt_b1`) | `0 B` | *(none)* |
| `D1` (superseded) | `ccd8f31403b8` (`89f50db79ffc`) | `fbe83735ea6d...` (`4,743,064 B` / `0x34dc3e`) | `21,825 B` | `5,894 B` | `27,719 B` (**FAIL**, `+3,143 B`) — 2 extra mode branches in helpers & direct `wf_place_begin` | `258 B` (2 combined mode-branching helpers) | `patches/d1-source.patch` |
| **`D1v2` (final candidate)** | **`093640471bf5`** (`95875abcd57f`) | **`784300c14a3b...`** (`4,743,264 B` / `0x34dd0e`, `-2,032 B` vs `D0`) | **`21,777 B`** (`-2,368 B` vs `D0`) | **`5,891 B`** (`wf_lower_function_body_fast`) | **`27,668 B` (FAIL, `+3,092 B` OVER LIMIT, NOT WAIVED; `0` `vzeroupper`)** | **`259 B`** (`14 + 27 + 171 + 47 B`, `0` mode tests, `0` `vzeroupper`) | Frozen-vs-head: `patches/d1v2-source.patch`; Incremental `D1->D1v2`: `patches/d1-to-d1v2.patch` |

- **Exact breakdown of `D1v2` counted hot code vs outside-budget helpers (`nm -S` on `bins/d1v2/buster-opt`, `0` `vzeroupper` everywhere):**
  - **Counted inside 24 KiB B1 hot budget (`27,668 B` total = `21,777 + 5,891 B`):**
    - `.text.wf_opt_b1`: `21,777 B` (includes `wf_sink_stmt_expr_warm` `241 B`)
    - `wf_lower_function_body_fast` (`0x62eb00`, `.text.wf_hot_be_walk`): `5,891 B` — sole shared statement walker
  - **Mode-specific cold helpers OUTSIDE the 24 KiB hot budget (`259 B` total; zero mode tests, zero `vzeroupper`):**
    - `wf_walk_stmt_other_direct_warm` (`0x5c9910`, `.text.wf_warm_be`): `14 B`
    - `wf_walk_stmt_other_ir_warm` (`0x66f782`, `.text.wf_opt_b1_cold`): `27 B`
    - `wf_walk_close_single_direct_warm` (`0x5c9920`, `.text.wf_warm_be`): `171 B`
    - `wf_walk_close_single_ir_warm` (`0x66f79d`, `.text.wf_opt_b1_cold`): `47 B`
  - **Combined walk + helper code (`5,891 + 241 + 259 = 6,391 B`, `-471 B` vs `D0`'s `6,862 B`).** `lower_walk_expr.c` is untouched.
- **Documented remaining loop-body overheads in `D1v2` vs `D0`:**
  1. Direct `-O0` loads `*refused_ptr` (`wf_walk_never_refused == 0`, 1 always-predicted byte load+branch) at `0x62ec10`.
  2. IR `-O2` compares `eng->mop_count >= flush_limit` (`UINT32_MAX`, 1 never-taken compare+branch) at `0x62ec1e`.
  3. Both modes execute `cmpq $0x0, 0x13730(%r11)` + `setne/shl/lea` at `0x62ec2d` for `dispatch_key`.
  4. `default:` and unbraced single-statement close (`(uint8_t)ctrl_st == 255u`) invoke preselected `stmt_other_fn`/`close_single_fn` via indirect `call *%rax` (whereas `D0` inlined direct-mode single-statement close inside `wf_lower_function_body_base`).
  5. Direct `wf_stmt_expr_warm` calls untouched `wf_eval_expr` in `lower.c` (identical to `D0`; `lower_walk_expr.c` is out of scope).

## 2. Structural & Non-Timed GDB Single-Dispatch Proof (`probes/d1v2-preprocessed-and-disasm-proof.txt`, `probes/d1v2-runtime-single-dispatch-proof.txt`)

- **Initial false-negative history (recorded explicitly per second review):** An earlier version of `scripts/verify_single_walk.py` flagged `0x62f7e0: jmp 0x62ec2b` inside `wf_lower_function_body_fast` as a "second loop back-edge" (`multiple_backedges`). Inspection of `objdump -d` proved `0x62f7e0` immediately follows `0x62f7d7: call wf_flush_mops_cold` and returns control to the current iteration right after the cold mop-buffer flush check (`0x62ec1e..0x62ec2b`) — it is NOT a loop latch. After excluding unconditional `jmp` targets immediately following `call wf_flush_mops_cold`, `verify_single_walk.py` confirms **`0x62ef24: jb 62ec10`** is the sole outer loop latch (`entry_pc=0x62eb00`, `loop_hdr_pc=0x62ec10`, `switch_jmp_pc=0x62ec54`, `backedge_pc=0x62ef24`, `structural_ok=True`).
- **GDB runtime hit counts (`D1v2`, own symbol addresses):**
  - `-O0 (direct)`: `entry=1 loop_hdr=11 sw_dir=11 sw_ir=0 backedge=11 other_direct=1 other_ir=0 close_direct=2 close_ir=0 ir_expr=0`
  - `-O2 (B1 IR)` : `entry=1 loop_hdr=11 sw_dir=0  sw_ir=11 backedge=11 other_direct=0 other_ir=1 close_direct=0 close_ir=2 ir_expr=1` (`dispatch_probe optimized verified`)

## 3. Hardened Functional Equivalence (`D1v2` vs `D0`, Second-Review Comparator Fixes & Corroboration)

- **Pre-fix comparator bug & pre/post fault proof (`scripts/run_trial_d_checks_v2.py`, `scripts/test_corpora_comparator_faults.py`, `probes/d1v2-corpora-comparator-faults.txt`):**
  - **Pre-fix escape (preserved `scripts/run_trial_d_checks.py` untouched):** `compile_idx()` returned `(idx, 0, 0, "", "")` when a compiler exited `0` with missing or empty object, and `bad = [r for r in res if r[1] != 0]` missed it, reporting `ok=True, objs=1` and `pair_pass=True` on **`F1_both_exit0_no_object`**, **`F2_both_exit0_empty_0byte_object`**, and **`F3_both_exit0_non_elf_garbage`**.
  - **Post-fix fail-closed (`scripts/run_trial_d_checks_v2.py`):** Adds independent boolean `ok`, pre-spawn `ENOENT`, post-spawn `lstat` regular `st_size >= 64` + ELF64 `ET_REL` `EM_X86_64` header verification, expected unit counts, and source-set digests. **Rejects `F1..F5` (`pair_pass=False`) and passes honest control `P1`.**
- **Authoritative batched 8-corpora C verifier corroboration (`trial-a/tools/check_8_corpora`, exact `corpora.h` flags, `SOURCE_DATE_EPOCH=1700000000`):**
  - Earlier 937-byte `corpora8-d0-{o0,o2}.tsv` files were overwritten during v1->v2 refresh; regenerated verbatim on **unchanged `D0`** (`matrices/corpora8-d0-{o0,o2}.check8.regenerated.tsv`, explicitly labeled regenerated) and run on **unchanged `D1v2`** (`matrices/corpora8-d1v2-{o0,o2}.check8.tsv`).
  - **Exact bit-for-bit corroboration:**
    - `-O0` (`937 B`, SHA-256 `75018e2e1ef5c0fbcb3edd91ac080b90b94bd7beb75fea00aab63c018ddb5813`): regenerated `D0` == preserved v1 `D1` (`corpora8-d1-o0.tsv`) == `D1v2`.
    - `-O2` (`937 B`, SHA-256 `1d64bb65d82d91a27fccae10dee5678762e09c51571d3b90105656b5d7a30090`): regenerated `D0` == preserved v1 `D1` (`corpora8-d1-o2.tsv`) == `D1v2`.
  - *Honest note on verifier division of labor:* `trial-a/tools/check_8_corpora` uses `corpora.h` directly as the authoritative batched 8-corpora verifier (note `check_8_corpora.c:43` checks `st.st_size < 0`, so `run_trial_d_checks_v2.py` provides the independent `st_size >= 64` + ELF64 `ET_REL` `EM_X86_64` header guarantee).
- **Hardened v2 8-corpora equivalence (`matrices/corpora8-v2-d0-vs-d1v2-summary.txt`, `matrices/corpora8-v2-{d0,d1v2}-{o0,o2}.tsv`, `1,594` units × 2 levels):**
  - Explicitly distinguishes raw single-file `.o` SHA-256 (`raw_obj_sha256` on `sqlite3`, `shell`, `raddbg`, `radbin`, `lnk`) from multi-unit sorted manifest hashes (`agg_manifest_sha256` on `lua33`, `musl1336`, `ctest220`), and exact `corpora.h` sweep `-D` flags (`-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`) from plain default flags.
  - `-O0`: **8/8 corpora (`1,594/1,594` units) byte-identical.**
  - `-O2`: **5/5 genuinely optimized corpora byte-identical and distinct from `-O0`** (`sqlite3` `1,587,072 -> 1,331,864 B`, `shell` `626,576 -> 562,816 B`, `lua33`, `musl1336`, `ctest220`).
  - **Explicit RAD caveat:** `raddbg`, `radbin`, and `lnk` append `-O0` inside `BUSTER_WF_CORPUS_RAD_FLAGS` (`corpora.h:76`), so effective level is `-O0` even during outer `-O2` runs; NOT claimed as optimized equivalence.
  - **Cross-pad equality (`p0..p3696` vs `D0 p0`):** `sqlite3.c` (`-O0` `a65191f2b088ead8`, `-O2` `3e1be46848805052`) and `shell.c` (`-O0` `12f3626091be0cc1`, `-O2` `bf1036eee7813e81`) byte-identical across all 8 pads at exact sweep flags.
- **Fixed `--opt-capture-stats` parsing + SPMD + mixed fallback + runtime (`probes/d1v2-opt-list-verify-fallback-spmd-run-v2.txt`):**
  - Pre-fix `run_trial_d_checks.py` searched `"captured="` and printed `fb_or_cap=0` despite real capture; fixed in `run_trial_d_checks_v2.py` to parse `wf_opt_capture: fns=... fallback_fns=... body_toks=...`:
    - `sqlite3 -O0` (exact sweep `-D` flags): `cap_fns=2550, cap_fallback=2544, cap_toks=548022` (`deferred=7, fallback_refs=9719, total_bytes=3329249`).
    - `shell -O0` (exact sweep flags): `cap_fns=552, cap_fallback=546, cap_toks=150874` (`deferred=6, fallback_refs=2760, total_bytes=882290`).
  - `sqlite3 -O2 --opt-list --opt-verify`: `1,692` functions `optimized verified`; `shell -O2`: `434` functions `optimized verified`; SPMD (`lanes.c`, `reduce.c`, `bad.c` verified on disk with SHA-256s) and mixed-TU compile/link/run all PASS identically to `D0` and Clang.
- **Fresh 424×2 Plain Corpus (`scripts/compare_opt_v4.py`, `19/19` controls, NOT `--reaggregate`):**
  - `D0 -O0` vs `D1v2 -O0` (`logs/compare-d0-vs-d1v2-o0-fresh-19of19.log`): `401 acc / 23 rej`, `848/848 EXACT MATCH`, `19/19 controls PASS`, `0` diffs vs Stage 0 (`matrices/d1v2-stage0-opt-crosscheck.txt`).
  - `D0 -O2` vs `D1v2 -O2` (`logs/compare-d0-vs-d1v2-o2-fresh-19of19.log`): `401 acc / 23 rej`, `848/848 EXACT MATCH`, `381/401` accepted units distinct from `-O0`, `19/19 controls PASS`.
  - Preserved initial D1 control logs: `logs/compare-d0-vs-d1-o0-initial-18of19.log` and `logs/compare-d0-vs-d1-o2-initial-16of19.log`.

## 4. Native `wf_gates`, `mkdtemp()` Ownership Fix, Host vs Pinned GCC `[calls]`, & Invalidated Runner

- **EXPLICIT INVALIDATION OF PRIOR D1 RUNNER:** `patches/wf_gates_trial_d_hotset_only.patch` and `logs/wf-gates-trial-d-full16.log` are **INVALIDATED for acceptance** because `strncmp(bytes, "it has ", 7u) == 0` (see `patches/wf_gates_trial_d_hotset_only.patch`, patched into local `src/tests/compiler/gates.c` around line 2106; full `gates.c` copies are omitted from publication) falsely matches `"it has a vzeroupper\n"` and returns `true` (fake `ALL PASS`). **This pre-fix bug is proved analytically from its C diff/source** (not by adding a standalone hook to the invalidated binary). Both files are preserved strictly as historical diagnostic artifacts.
- **Updated `mkdtemp()` ownership & `vzeroupper`-before-size ordering (`patches/wf_gates_trial_d_strict.patch`, `patches/wf_gates_trial_d_diag_companion.patch`, `probes/d1v2-fault-iii-mkdtemp-recheck.txt`):**
  - Replaced unchecked fixed-dir `mkdir`/`rm -rf` in `--check-b1-hot-obj` with `mkdtemp("/tmp/wf_hot_probe.XXXXXX")`, removing the directory ONLY if `mkdtemp()` succeeded (`single_return: 0`).
  - **Explicit ordering note:** Both `wf_gates_trial_d_strict.patch` and `wf_gates_trial_d_diag_companion.patch` check `vzeroupper` **BEFORE** the `> 24,576` byte-size check so over-limit objects containing `vzeroupper` report `it has a vzeroupper` instead of masking it behind `it has N bytes`.
  - Re-ran all 4 Fault (iii) tiny assembly fixtures on both updated binaries (`probes/d1v2-fault-iii-mkdtemp-recheck.txt`): `exact_limit_24576_ok` (`0/0`), `over_limit_24577_outside_walk` (`1/1`), `vzeroupper_within_limit_outside_walk` (`1/2 HARD FAIL`), `vzeroupper_AND_over_limit_outside_walk` (`1/2 HARD FAIL`) — **4/4 PASS**.
- **Three valid `wf_gates` runs on `D1v2` (all 3 exit `1` — ZERO fake green):**
  1. Unmodified `wf_gates` (`logs/d1v2-wf-gates-unmodified.log`, `exit=1`): ISA + QEMU checks PASS; `wf_b1_hot_code` FAILS (`there is no wf_sink_walk_body`).
  2. Strict hard-failing hot-set gate (`logs/d1v2-wf-gates-strict.log`, `exit=1`): 9/9 probes PASS; real `D1v2` **HARD FAILS** (`it has 27668 bytes`, `+3,092 B`, `0` `vzeroupper`).
  3. Failing diagnostic companion (`logs/d1v2-wf-gates-diag.log`, `exit=1`): `14/14` non-`calls` suites PASS (`self`, `tile`, `ctest`, `sqlite`, `lua`, `musl`, `rad`, `libraries`, `skip`, `tokfuzz`, `objcheck`, `opt`, `san`, `cxx`).
- **Host GCC vs Pinned GCC `[calls]` results (kept strictly distinct, ZERO edit to `known.tsv`):**
  - **Host GCC run (`logs/d1v2-wf-gates-diag.log`, `exit=1`):** Putting `gcc-20260810/usr/bin` instead of `gcc-20260810/bin` on `PATH` invoked host `/usr/bin/gcc` **`gcc (GCC) 16.2.1 20261122`**, which fixed 6 `unnamed-wide-union` ABI cases listed in `src/samples/compiler/calls/known.tsv`: **`v3` case `150`** (`1 unexpected`) and **`v4` cases `53, 76, 113, 219, 346`** (`5 unexpected`), causing `GATE [calls]: FAIL` (`v3: 592 right, 8 as listed, 1 unexpected`; `v4: 596 right, 4 as listed, 5 unexpected`; `base: 1468 right, 32 as listed, 0 unexpected`).
  - **Pinned GCC recheck (`logs/d1v2-wf-gates-diag-calls-gcc20260810.log`, `exit=1`):** Explicitly prepending `gcc-20260810/bin` invoked **`gcc (GCC) 16.2.1 20260810`** (`2,700` signatures: `base 1468/32/0`, `v3 591/9/0`, `v4 591/9/0`): **`GATE [calls]: PASS (63.30s)`**, final status **`FAILED (TRIAL-D DIAGNOSTIC: hot-size 27668 > 24576 failed)` (`exit=1`)**.
- **Style, Single-Return, Inventory, Modules & DCO (`probes/d1v2-style-ownership-dco.txt`):** `git diff --check` PASS, `single_return` `0`, `style self-test` `18/18`, `style check` `0`, `inventory check` `0`, `modules check` `0` new problems vs `D0`, `dco audit` (`2 signed, 0 missing`).

## 5. Zero-Commit `wf_bench_trial_d_v2` Placement Glue & 8-Pad Verification

- **No temporary git commits (`scripts/build_trial_d_v2_wf_bench.py`):** Replaced temporary `Trial <trial@local>` commits with `git write-tree` + `git diff-tree -p` snapshots (ZERO commits created in temp repo). Verified bit-for-bit identical reproduction:
  - `patches/wf_bench_trial_d_v2_glue.patch`: `5b10f8bff5f32ab8a03cf78720ba75320d227068d68208079b5bee3450e0a56f`
  - `patches/wf_bench_trial_d_v2_from_a.patch`: `fb93a8eb27394bcebb739845416b19534e3bbe7cf863bb2f89f1cb65de8a2df1`
  - Local rebuilt `wf_bench_trial_d_v2` binary (not shipped; built from `patches/wf_bench_trial_d_v2_glue.patch`): `ee43867e19c84019b7469c9988caf97c38f62ede4ebb1f9e58b77738af25bdb3` (`single_return: 0`).
- **Placement proof (`probes/d1v2-wf-bench-glue-and-placements.txt`):** `--self-test` PASS; `--optimizer-10` on `D0` (`p0..p3696`) PASS `10/10`; `--optimizer-shared-body-9` on `D1v2` (`p0..p3696`) PASS `9/9`; `5/5` negative controls rejected.

## 6. Astra's Three Independent Throwaway Fault Probes (`probes/d1v2-independent-faults.txt`, `probes/d1v2-fault-iii-mkdtemp-recheck.txt`)

1. **Fault (i) — Split-loop `D0` substituted as `faults/fault-i/buster-opt`:** rejected by `verify_single_walk.py` (`exit=1`) on structural + GDB runtime checks using `D0`'s own addresses (`two_distinct_walkers`); honest `D1v2` passes (`exit=0`).
2. **Fault (ii) — Direct-only dangling `else` break (`faults/fault-ii/direct-dangling-else.patch`):** direct `-O0` diverges and prints WRONG `'2 2 0 1'` (vs `'0 0 2 1'` on Clang/`D0`/`D1v2`); untouched IR `-O2` still optimizes `nested_if_else`, matches `D0 -O2`, and prints `'0 0 2 1'`.
3. **Fault (iii) — Standalone tiny `as --64` fixtures for outside `wf_lower_function_body_fast`:** re-verified 4/4 PASS after `mkdtemp()` fix (`probes/d1v2-fault-iii-mkdtemp-recheck.txt`).

## 7. File Map (Relative Paths Shipped Inside `trial-d/`)

- **Manifests & Hashes:** `branch-manifest.tsv`, `bins-sha256sums.txt`, `sha256sums.txt`
- **Patches (all `git apply --check` clean on `f52284f6477a` or documented base):** `patches/d1v2-source.patch`, `patches/d1-to-d1v2.patch`, `patches/d1-source.patch`, `patches/wf_bench_trial_d_v2_glue.patch`, `patches/wf_bench_trial_d_v2_from_a.patch`, `patches/wf_bench_trial_d_glue.patch` (superseded v1), `patches/wf_bench_trial_d_from_a.patch` (superseded v1), `patches/wf_gates_trial_d_strict.patch`, `patches/wf_gates_trial_d_diag_companion.patch`, `patches/wf_gates_trial_d_hotset_only.patch` (**INVALIDATED**)
- **Fault Fixtures (text only; binaries omitted):** `faults/fault-i/sanity.c`, `faults/fault-ii/direct-dangling-else.patch`, `faults/fault-ii/nested_if_else.c`, `faults/fault-iii/{exact_limit_24576_ok,over_limit_24577_outside_walk,vzeroupper_within_limit_outside_walk,vzeroupper_AND_over_limit_outside_walk}.s`
- **Probes:** `probes/d1v2-preprocessed-and-disasm-proof.txt`, `probes/d1v2-runtime-single-dispatch-proof.txt`, `probes/d1v2-corpora-comparator-faults.txt`, `probes/d1v2-opt-list-verify-fallback-spmd-run-v2.txt` (v1 preserved), `probes/d1v2-style-ownership-dco.txt`, `probes/d1v2-wf-bench-glue-and-placements.txt`, `probes/d1v2-independent-faults.txt`, `probes/d1v2-fault-iii-mkdtemp-recheck.txt`, `probes/replay-verification.txt` (direct `minipc` rebuild & published-script replay receipt; superseded D1 proofs also preserved under `probes/`)
- **Matrices & Logs:** `matrices/corpora8-v2-d0-vs-d1v2-summary.txt`, `matrices/corpora8-v2-{d0,d1v2}-{o0,o2}.tsv`, `matrices/corpora8-d0-{o0,o2}.check8.regenerated.tsv`, `matrices/corpora8-d1v2-{o0,o2}.check8.tsv`, `matrices/corpora8-d1-{o0,o2}.tsv`, `matrices/d1v2-stage0-opt-crosscheck.txt`, `matrices/cmp-d0-vs-d1v2-{o0,o2}/`, `logs/compare-d0-vs-d1v2-{o0,o2}-fresh-19of19.log`, `logs/compare-d0-vs-d1-{o0,o2}-initial-{18,16}of19.log`, `logs/d1v2-wf-gates-{unmodified,strict,diag,diag-calls-gcc20260810}.log`, `logs/modules-{d0,d1,d1v2}.log`, `logs/wf-gates-trial-d-full16.log` (**INVALIDATED**)
- **Parameterized Scripts (clean text only; no binaries or full `gates.c` copies shipped):** `scripts/verify_single_walk.py`, `scripts/run_trial_d_checks_v2.py`, `scripts/run_trial_d_checks.py` (pre-fix preserved), `scripts/test_corpora_comparator_faults.py`, `scripts/run_trial_d_faults.py`, `scripts/build_trial_d_v2_wf_bench.py`, `scripts/compare_opt_v4.py`, `scripts/compare_opt_v3.py`

## 8. Verified Reproducible Build, Replay & Future 9700X Diagnostic Timing Recipes (No Timing Run Yet)

- **Path redactions applied to published logs, probes, matrices, and patch headers:** `<BUSTER_ROOT>` (clean frozen checkout at `f52284f6477a5f5e152c898d10e7bf29f80410f1`), `<TRIAL_D_REPO>` (disposable Trial D tree at `f52284f6477a` + `patches/d1v2-source.patch`), `<WORK>` (local scratch root), `<TOOLCHAIN>` (pinned upstream LLVM 23.1.4), `<GCC_20260810>` (pinned cached GCC `16.2.1 20260810`), `<INPUTS>` (verified pinned corpora root), `<PKG_CACHE>` (local package cache). No binaries, object files, executables, or full `gates.c` copies are published; `patches/wf_gates_trial_d_*.patch` and `faults/fault-ii/direct-dangling-else.patch` headers were normalized to `a/src/...` / `b/src/...` so `git apply --check` succeeds directly.
- **Exact recorded 3-step compile & link recipe for `D0` and `D1v2` (verified bit-for-bit on `minipc` in `probes/replay-verification.txt`; matches `src/buster/tools/dev/bench_sweep.c` and frozen `src/buster/app/drivers.flags`):**
  - Run from the root of each clean disposable export (`<D0_SRC_DIR>` = `f52284f6477a` untouched for `D0`; `<D1V2_SRC_DIR>` = `f52284f6477a` with `trial-d/patches/d1v2-source.patch` applied for `D1v2`), writing `D0` and `D1v2` into **separate** output directories (`$D0_PADS_DIR` and `$D1V2_PADS_DIR`) using the exact `p$P` binary filenames expected by `scripts/run_trial_d_checks_v2.py` (or stage `buster-opt-p$P` -> `p$P` explicitly).
  - Note: `./build.sh print-host-flags` prints NUL-separated arguments (`tr '\0' ' '` converts them cleanly to space-separated tokens); padding source is **`src/buster/tools/dev/pad.c`** compiled as ordinary C (`-DWF_PAD_BYTES=$P -c`), NOT an assembly `.S` file.
  ```sh
  # Documented equivalent build & replay setup (set CLANG, INPUTS, D0_SRC_DIR, D1V2_SRC_DIR, and RECORD):
  CLANG="<TOOLCHAIN>/bin/clang"
  INPUTS="<INPUTS>"
  D0_SRC_DIR="<D0_SRC_DIR>"         # clean export of frozen f52284f6477a5f5e152c898d10e7bf29f80410f1
  D1V2_SRC_DIR="<D1V2_SRC_DIR>"     # clean export of f52284f6477a + trial-d/patches/d1v2-source.patch
  D0_PADS_DIR="$(mktemp -d /tmp/d0-pads.XXXXXX)"
  D1V2_PADS_DIR="$(mktemp -d /tmp/d1v2-pads.XXXXXX)"
  TMP_OUT="$(mktemp -d /tmp/trial-d-replay-out.XXXXXX)"
  TMP_VSW="$TMP_OUT/verify-single-walk.txt"

  build_pads() {
    local src="$1" out="$2"; shift 2
    mkdir -p "$out"
    (
      cd "$src"
      HOST_FLAGS="$(BUSTER_HOST_ARCH=znver5 sh ./build.sh print-host-flags | tr '\0' ' ')"
      OPT_COMPILE="$(awk '$1=="buster-opt" && $2=="compile"{ $1=$2=""; sub(/^  /,""); print }' src/buster/app/drivers.flags)"
      OPT_LINK="$(awk '$1=="buster-opt" && $2=="link"{ $1=$2=""; sub(/^  /,""); print }' src/buster/app/drivers.flags)"
      for P in "$@"; do
        "$CLANG" $HOST_FLAGS $OPT_COMPILE -DBUSTER_WF_HOT_PAD_BYTES="$P" -Isrc -c src/buster/app/opt.c -o "$out/opt-p$P.o"
        "$CLANG" -DWF_PAD_BYTES="$P" -c src/buster/tools/dev/pad.c -o "$out/pad-p$P.o"
        "$CLANG" "$out/pad-p$P.o" "$out/opt-p$P.o" -o "$out/p$P" $OPT_LINK
      done
    )
  }

  # Build D0 p0 and all 8 pads of D1v2 (p0..p3696 directly named p$P as run_trial_d_checks_v2.py expects):
  build_pads "$D0_SRC_DIR"   "$D0_PADS_DIR"   0
  build_pads "$D1V2_SRC_DIR" "$D1V2_PADS_DIR" 0 528 1056 1584 2112 2640 3168 3696
  D0_P0="$D0_PADS_DIR/p0"
  D1V2_P0="$D1V2_PADS_DIR/p0"
  ```
  - **Direct bit-for-bit verification (`probes/replay-verification.txt`, `minipc`, pinned Clang `23.1.4`; actual recorded run rebuilt `D0 p0` and `D1v2 p0` into separate directories and verified `scripts/run_trial_d_checks_v2.py` against the verified `p0..p3696` pad set):**
    - Rebuilt `D0 p0`: `2a9cb4e7a4b1749bac04509a4be14cb7dc50d90fb48129d4471b118dbcf82c34` == recorded (`exact_match=True`).
    - Rebuilt `D1v2 p0`: `784300c14a3b83daeff32d54735ea7ccd3e99417a66aba1d6bed90739ea8d27a` == recorded (`exact_match=True`).
- **Exact verified replay commands for published `scripts/` (run from `<RECORD>/trial-d`; all three verified `rc=0` in `probes/replay-verification.txt` with consistent variables above; see also `../counts-prep/tools/wf_c_verify_ctest220.py` for the published `ctest220` verification script and `../counts-live/INDEX.md` for the verified Pad-0 Zen 5 counter pilot results — diagnostic only, NOT approval to land):**
  ```sh
  # 1. Single-loop structural + GDB runtime proof (positional binary + optional --probe-out):
  python3 scripts/verify_single_walk.py "$D1V2_P0" --probe-out "$TMP_VSW"

  # 2. Pre-fix vs post-fix corpus comparator fault proof:
  python3 scripts/test_corpora_comparator_faults.py --d0 "$D0_P0" --out "$TMP_OUT/cmp-faults.txt"

  # 3. Hardened v2 8-corpora, cross-pad, --opt-capture-stats, SPMD & mixed-fallback proof:
  #    ($D1V2_PADS_DIR holds p0, p528, p1056, p1584, p2112, p2640, p3168, p3696 built above)
  python3 scripts/run_trial_d_checks_v2.py \
    --d0 "$D0_P0" \
    --d1v2 "$D1V2_P0" \
    --d1v2-pads "$D1V2_PADS_DIR" \
    --clang "$CLANG" \
    --repo "$D1V2_SRC_DIR" \
    --inputs "$INPUTS" \
    --out-dir "$TMP_OUT" \
    --jobs 2
  ```
- **Future 9700X diagnostic-only sweeps (documented equivalent; ONLY after counts review & Astra clearance; NEVER shippable due to unwaived `27,668 B > 24,576 B` hot-set failure):**
  - Requires `wf_bench` patched with `patches/wf_bench_trial_d_v2_glue.patch` (`BUSTER_SWEEP_BASE_HOT_SET=optimizer-10`, `BUSTER_SWEEP_HEAD_HOT_SET=optimizer-shared-body-9`, `SOURCE_DATE_EPOCH=1700000000`), `EXCLUSIVE_OWNER=neon-7195 ~/buster-fast-bench/exclusive.sh` per short run, CPU 2, unmodified `D0` vs `D1v2` at `-O0` (`sqlite3`, `shell`, real forced capture preserved) and `-O2` (`sqlite3`, `shell`; `raddbg`/`radbin`/`lnk` append `-O0` in `corpora.h` and are NOT optimized equivalence). **No timings or speed claims exist in this record.**
