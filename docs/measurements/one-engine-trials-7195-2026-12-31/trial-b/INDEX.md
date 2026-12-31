# Trial B Preparation & Follow-Up Review Index (`buster#7195`, Step 1 of `#7187`)

**Status:** Trial B preparation & follow-up verification ONLY — **no timings, no 9700X runs, no `benchpress` access, no pushes to `buster`, no pushes to `buster-performance`, no PRs/issues touched, no Trial D code.**
- Frozen `buster` commit: `f52284f6477a5f5e152c898d10e7bf29f80410f1` (tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`)
- Parent worktree branch: `neon/astra-7187-7195` (clean, `0` dirty entries, `build/dco audit` clean)
- Build settings: **unchanged `buster-cc` Release flags + untouched frozen committed `cc.layout` (`2cd5a2a1...`) and `cc.order` (`dd8e3573...`) on both sides** (`B0 == Trial A A6_committed` bit-for-bit: `7693163a6a7c51645e712012e6a7846181f6f0b1546032808bc1906dada477e5`), pinned upstream Clang `23.1.4` + LLD `23.1.4`, `BUSTER_HOST_ARCH=znver5`, pad-0 (`-DWF_PAD_BYTES=0 -DBUSTER_WF_HOT_PAD_BYTES=0` + `wf_text_pad.o` first), zero `-Wall -Wextra -Werror` warnings.
- `WfEngine` size delta: **`+0 B`** (`506,624 B` in `B0` and all Trial B arms; `uint8_t proto_mode` @ `+73980` and `uint8_t proto_dbg` @ `+73981` fit in existing 4-byte padding between `expr_cond_false_lbl` and `lane_checks`).
- Opaque always-false runtime condition: `eng->proto_mode = cli->in_count == 77777u; eng->proto_dbg = cli->in_count == 77778u;` (adapted from `one-executable-review-2026-12-31@f3f56df70b` `scripts/proto.py` with `#6998` 64-bit `p`).
- **Important distinction preserved:** `B2p` / `B3p` are the **faithful** replays of `scripts/proto.py` (ONLY the 4 scalar helper insertions in `encode.c`: `wf_mop_put`, `wf_store_mop32`, `wf_store_mop_at`, `wf_emit_mop_fast`; plus `B1`'s 4 walk switches for `B3p`). `B2` / `B3` are **extended controls** adding `lower.c` `wf_em_raw` (scalar) plus 5 grouped/vector batch store guards (1 branch per batch store, NOT 1 branch per individual vector lane/micro-op inside the batch). No further variants beyond these.
- All paths below are relative to `build/evidence-7195/trial-b/`.

## Guard Controls & Signed Disposable Branches (`repo/`, DCO + `git diff --check` Verified)

| Arm | Variant | Signed Commit (Tree) | Pad-0 `.text` (Delta vs `B0`) | Live Cold Call Sites (`w / p / lp`) | `p0`/`p528` Placements | 424×2 Plain `-O0` | 8 Corpora (`1,594` units, `SDE=1700000000`) | Source Patch |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `B0` | unmodified frozen `buster-cc` control | `f52284f6477a` (`ee0e46f44f47`) | `2,404,918 B` (`+0 B`) | `0 / 0 / 0` | `7/7` PASS | reference | reference | *(none)* |
| `B1` | `'w'` (faithful): walk mode test before atom, postfix, applied-op, direct stmt switches (64-bit `p`) | `fcd4c87d1baa` (`3ea215bb8d17`) | `2,404,278 B` (`-640 B`) | `4 / 0 / 0` (2 fns) | `7/7` PASS | **`848/848`** (`17/17` inline PASS) | **`8/8`** | `patches/b1-source.patch` |
| `B2p` | `'p'` (**FAITHFUL** `scripts/proto.py`): 4 scalar helpers in `encode.c` ONLY | `0ef4bf5bcfd0` (`b86a55be7ca1`) | `2,444,470 B` (`+39,552 B`) | `0 / 1,518 / 0` (207 fns) | `7/7` PASS | **`848/848`** (`401/23`, `19/19` inline `v3` PASS; prior invalid `399/25` preserved) | **`8/8`** | `patches/b2p-source.patch` |
| `B3p` | `'wp'` (**FAITHFUL** `scripts/proto.py`): `B1 + B2p` | `202d96185ef6` (`daca2a088240`) | `2,443,766 B` (`+38,848 B`) | `4 / 1,518 / 0` | `7/7` PASS | **`848/848`** (`401/23`, ext `19/19` `v3` PASS; prior invalid `399/25` preserved) | **`8/8`** | `patches/b3p-source.patch` |
| `B2` | `'p+'` (**EXTENDED**): `encode.c` helpers + `lower.c` `wf_em_raw` (scalar) + 5 grouped/vector batch sites | `040085b964e1` (`b93383a31596`) | `2,448,950 B` (`+44,032 B`) | `0 / 1,723 / 0` (263 fns) | `7/7` PASS | **`848/848`** (ext `17/17`) | **`8/8`** | `patches/b2-source.patch` |
| `B3` | `'wp+'` (**EXTENDED**): `B1 + B2` | `fd632c3af7f2` (`7108d889466b`) | `2,449,270 B` (`+44,352 B`) | `4 / 1,723 / 0` | `7/7` PASS | **`848/848`** (ext `17/17`) | **`8/8`** | `patches/b3-source.patch` |
| `B4` | `'lp'`: 64-byte SIMD block guard ONLY in `wf_lex_tile_core`, `wf_pp_read_body`, inner `wf_pp_expand_raw_to_tile` (`src_k + win_base`, 64 token-kind bytes) | `7f3a08ade1cc` (`4eb09292472e`) | `2,405,174 B` (`+256 B`) | `0 / 0 / 3` (3 fns) | `7/7` PASS | **`848/848`** (ext `17/17`) | **`8/8`** | `patches/b4-source.patch` |

## Active Runtime Guard Encounters on Exact Timed `sqlite3.c` & `shell.c` (Isolated Non-Timed Probes)

| Arm | Static Sites (`w / p / lp`) | `sqlite3.c` Walk | `sqlite3.c` Scalar 4 (`encode.c`) | `sqlite3.c` Scalar `wf_em_raw` | `sqlite3.c` Grouped Batch (1/batch) | `sqlite3.c` 64B SIMD Blk | `shell.c` Walk | `shell.c` Scalar 4 (`encode.c`) | `shell.c` Scalar `wf_em_raw` | `shell.c` Grouped Batch (1/batch) | `shell.c` 64B SIMD Blk |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `B1` | `4 / 0 / 0` | `265,559` | `0` | `0` | `0` | `0` | `76,843` | `0` | `0` | `0` | `0` |
| `B2p` | `0 / 1,518 / 0` | `0` | `236,102` | `0` | `0` | `0` | `0` | `70,914` | `0` | `0` | `0` |
| `B3p` | `4 / 1,518 / 0` | `265,559` | `236,102` | `0` | `0` | `0` | `76,843` | `70,914` | `0` | `0` | `0` |
| `B2` | `0 / 1,723 / 0` | `0` | `236,102` | `74,697` | `16,406` | `0` | `0` | `70,914` | `24,840` | `3,949` | `0` |
| `B3` | `4 / 1,723 / 0` | `265,559` | `236,102` | `74,697` | `16,406` | `0` | `76,843` | `70,914` | `24,840` | `3,949` | `0` |
| `B4` | `0 / 0 / 3` | `0` | `0` | `0` | `0` | `84,061` | `0` | `0` | `0` | `0` | `22,208` |

*Explicitly unmeasured:* `encode.c` `wf_emit_mop` (site 8) has `0` static callers in `buster-cc` (unexercisable); individual vector-lane / logical micro-op counts inside grouped batch stores (`sites 10..14`: `wf_call_load_args_warm`, `wf_emit_switch_table_cold`, `wf_realign_frame_cold`, prologue/epilogue 128-bit stores) are not separately instrumented (each count above is 1 branch per batch store); SPMD inputs are excluded.

## Sensitivity Fault Verification (`faults/`, `probes/fault-sensitivity-proofs.txt`)

- **Fault B-(i) (`faults/b1-fault-nostmt.patch`):** Dropped ONLY `B1`'s direct statement guard (`lower_walk_body.c`), leaving all 3 `wf_eval_expr` guards intact. Byte equality vs `B0` still passes (`trigger_all.c`, `sqlite3.c`). **BEFORE:** naive GDB `bp2-only` check on `trigger_all.c` missed the fault (`hit_bp2=True` via `#1 wf_eval_expr`). **AFTER:** disassembly count (`3` vs `4`, `wf_lower_function_body_fast: 0`), per-site probe (`missing=[3]`), caller-checked GDB (`#1 wf_lower_function_body_fast`), and expression-free `stmt_only.c` GDB (`hit_bp2=False`) all REJECT `b1_fault_nostmt` and PASS on restored honest `B1`.
- **Fault B-(ii) (`faults/b4-fault-outer.patch`):** Moved ONLY `B4`'s `wf_pp_expand_raw_to_tile` guard from the inner 64-kind-byte loop to the outer tile loop. Byte equality and static call count (`3`) still pass. **BEFORE:** naive `hits > 0` on `trigger_all.c` (`sites=[39, 3, 1]`, `naive_pass=True`) AND naive `enclosing_loops >= 1` (`enclosed_by=2 loops`, `tightest_span=1133 B`) both MISSED the fault! **AFTER:** tight inner `vmovdqu64` loop containment (`in_tight_inner=False` @ `0x4cf6c6` outside `[0x4cf6f5..0x4cf962]` vs `True` @ `0x4cf985` inside `[0x4cf96e..0x4cfa0a]`) AND multi-window single-tile encounter counts vs independent 64-kind-byte window counts (`no_macros_1280`: `1` vs `20`; `no_macros_2000`: `1` vs `32`; `with_single_macro_2000`: `1` vs `32`; `with_func_macro`: `1` vs `41`) REJECT `b4_fault_outer` and PASS EXACTLY (`20/20`, `32/32`, `32/32`, `41/41`) on restored honest `B4`.

## Earlier Probe / Invocation Failure History (Preserved per Review Request)

1. `run_fire_probes.py` initially anchored on `#if !__has_feature(address_sanitizer)\n _exit(0);` (from `opt.c`); `cc.c` has bare `_exit(0);`. Fixed anchor.
2. `run_fire_probes.py` initially used `getenv()` + `fprintf(stderr, ...)`; `buster-cc` enters via `wf_cc_start` before glibc initializes `environ`. Fixed by scanning `eng->envp` and writing via `wf_sys_write(2, ...)`.
3. `TRIGGER_C` initially had 10 (then 20) switch cases; `wf_emit_switch_table_cold` requires `BUSTER_WF_SWITCH_TABLE_MIN_CASES = 48u`. Expanded to 52 cases -> `site 11` fired.
4. `audit_trial_b_disasm.py` initially named `wf_switch_emit_table`; real symbol is `wf_emit_switch_table_cold`. Fixed.
5. Direct GDB flip initially patched `$rdi + field_off`; failed on `B1`/`B2`/`B3` because `-mllvm -enable-ipra` constant-propagated `&wf_cc_front.eng` into RIP-relative accesses (`wf_cc_front + 1789952 + offset`). Fixed by resolving `wf_cc_front` from `nm` + `offsetof(WfStaticFront, eng)` and verifying `#1` caller frame.
6. First `b2p` GDB check expected `#1 wf_eval_expr` on `trigger_all.c`'s `callee4` (`x + y * 2`), which emits its first micro-op inside `#1 wf_apply_binary_hot`; fixed by checking `wf_apply_binary_hot` explicitly and checking `wf_eval_expr` directly on `p->b` (`mem_only.c`) -> `7/7` PASS.

## Harness Miss & Corrected 424×2 Verification (`compare_o0_v3.py`, Preserving Prior Invalid Tables)

- **Prior invalid tables preserved (`matrices/cmp-b0-vs-b2p`, `matrices/cmp-b0-vs-b3p`, `logs/compare-b0-vs-{b2p,b3p}.log`):** The initial `B2p`/`B3p` runs passed relative `--repo .` to `compare_o0_v2.py`. After `chdir` into a temporary work directory, `./src/samples/compiler/libraries/png_pixels.c` (`libpng__@png_pixels_c`) and `./src/samples/compiler/libraries/zlib_round_trip.c` (`zlib__@zlib_round_trip_c`) failed identically on both drivers with `cannot open source file`, producing `399 acc / 25 rej` while reporting `exact_match=True` (a harness miss).
- **Fix & hardening (`tools/compare_o0_v3.py`, `logs/controls-v3-19of19.log`):** Resolves `--repo`, `--inputs`, `--cc`, `--opt`, `--out`, `--reaggregate`, and `--stage0-ref` with `os.path.abspath()` before any `chdir`; flags missing/relative corpus source paths OR `"cannot open source file"` in stderr as `harness_error` (`exit=2`); adds controls `I13_missing_or_relative_corpus_source_is_harness_err` and `I14_whole_run_missing_corpus_source_exits_2` (**`19/19` controls PASS**); adds `--stage0-ref` cross-checking all 424 IDs, `401 acc / 23 rej`, `src_sha256`, and Stage 0 reference `buster-cc` `rc`, `obj_sha256`, `stdout_sha256`, `stderr_sha256`.
- **Cross-check of all 16 Trial A/B matrices (`matrices/all-16-matrices-stage0-crosscheck.txt`):** `compare_o0_v3.py --reaggregate --stage0-ref` REJECTS the preserved broken `cmp-b0-vs-b2p` & `cmp-b0-vs-b3p` (`exit=2`, `harness_errors=4`, `population 399/25 != 401/23`), and independently verifies all 14 other Trial A & Trial B matrices are 100% unaffected (`401/23`, `848/848` Stage 0 hash match; `a6_committed_vs_a1` `rc=1` with `86` expected forced-capture unit mismatches and `PASS` on Stage 0 reference).
- **Corrected `B2p`/`B3p` verification (`matrices/b2p-b3p-corrected-424-summary.txt`):**
  - Targeted 2-ID reruns (`matrices/cmp-b0-vs-{b2p,b3p}-2id-fix`, `logs/compare-b0-vs-{b2p,b3p}-2id-fix.log`) + explicit merged `422+2` check + fresh full `424×2` runs (`matrices/cmp-b0-vs-{b2p,b3p}-v3`, `logs/compare-b0-vs-{b2p,b3p}-v3.log`, `19/19` inline controls on `b2p-v3`) with absolute `--repo <BUSTER_ROOT>`: **`401 acc / 23 rej`, `848/848 EXACT MATCH`, `0` diffs between merged `422+2` and fresh `v3`, `0` diffs vs Stage 0** (`libpng__@png_pixels_c` `12a71bcff5cb37f7...`, `zlib__@zlib_round_trip_c` `a1a0d480f8a02050...`).
  - Corrected command template (absolute paths required):
    ```sh
    python3 <WORK>/trial-b/tools/compare_o0_v3.py \
      --cc <WORK>/trial-b/bins/b0/buster-cc --opt <WORK>/trial-b/bins/b2p/buster-cc \
      --inputs <INPUTS> --repo <BUSTER_ROOT> --stage0-ref <WORK>/compare_o0 \
      --out <WORK>/trial-b/matrices/cmp-b0-vs-b2p-v3
    ```

## Review File Map (Relative Paths Inside `build/evidence-7195/trial-b/`)

- **Manifests & Hashes:** `branch-manifest.tsv`, `bins/sha256sums.txt`, `faults/sha256sums.txt`, `sha256sums.txt`
- **Source Diffs (all `git diff --check` clean):** `patches/b1-source.patch`, `patches/b2p-source.patch`, `patches/b3p-source.patch`, `patches/b2-source.patch`, `patches/b3-source.patch`, `patches/b4-source.patch`
- **Fault Diffs:** `faults/b1-fault-nostmt.patch`, `faults/b4-fault-outer.patch`
- **Disassembly, Fault, Placement, Firing, and Encounter Proofs:**
  - `probes/disasm-and-live-guards.txt` (original B0..B4), `probes/b2p-b3p-disasm-and-live-guards.txt` (complete 7-arm table)
  - `probes/b1-b4-loop-containment-proof.txt`
  - `probes/fire-and-zero-selection-probes.txt` (B1..B4), `probes/b2p-b3p-fire-and-gdb-probes.txt` (B2p/B3p)
  - `probes/fault-sensitivity-proofs.txt` (Faults B-(i) & B-(ii) BEFORE/AFTER + multi-window counts)
  - `probes/sqlite-shell-guard-encounters.txt` (exact scalar vs grouped vs walk vs 64B encounters on `sqlite3.c` & `shell.c`)
  - `probes/check-placements-verification.txt` (B0..B4), `probes/b2p-b3p-placements.txt` (B2p/B3p)
  - `probes/dco-and-hygiene.txt` (all 7 branches)
- **Validity Matrices:**
  - `matrices/all-424-summary.txt`, `matrices/b2p-b3p-424-summary.txt` (prior invalid `399/25` preserved)
  - `matrices/all-16-matrices-stage0-crosscheck.txt`, `matrices/b2p-b3p-corrected-424-summary.txt` (corrected `401/23` `848/848`)
  - `matrices/all-8-corpora-and-mode-summary.txt`, `matrices/b2p-b3p-8-corpora-and-mode.txt`
  - `logs/controls-v3-19of19.log`, `logs/compare-b0-vs-{b2p,b3p}-2id-fix.log`, `logs/compare-b0-vs-{b2p,b3p}-v3.log`
- **Scripts:** `tools/apply_trial_b.py`, `tools/audit_trial_b_disasm.py`, `tools/run_fire_probes.py`, `tools/run_fault_sensitivity.py`, `tools/verify_b2p_b3p_and_quantify.py`, `tools/compare_o0_v3.py`
