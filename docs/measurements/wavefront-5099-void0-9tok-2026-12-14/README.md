# Wavefront #5099: 9-Token `((void)(0));` Fast Path Qualification (2026-12-14)

- **Issue:** [buster14a/buster#5099](https://github.com/buster14a/buster/issues/5099) (tracking [#4961](https://github.com/buster14a/buster/issues/4961))
- **Base (`wavefront-engine`):** `05b17d7e847c837cc717873a853509b14d57e257`
- **Head (`opencode/5099-wavefront-void0-9tok`):** `a44154c77eb12984acb66082c8d2fe218edf3c84`
- **Host / Toolchain:** Ryzen 7 9700X (`benchpress`, `taskset -c 2`, SMT sibling offline, under `exclusive.sh`), staged Clang 23.1.4 (`-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`)

## Summary of Findings

1. **Exact `LPAREN` breakdown across `sqlite3.c`:**
   - `lparen_void`: **`190 -> 5,619`** (`+5,429` inline matches for 9-token `((void)(0));` glibc `NDEBUG` `assert(...)` expansions).
   - `lparen_cold`: **`5,651 -> 222`** (**`-96.1%`**).
   - Note on #5099's cycle estimate: on `05b17d7e8`, `wf_lower_stmt_other_cold` already contained a fast-skip for `((void)(0));` (`c_wavefront_lower.c:10668-10708`), so those 5,429 statements did not descend into `wf_lower_expr_complex`/`wf_parse_type_name_cold`; they paid the ~100-instruction out-of-line call into `-Oz` `wf_lower_stmt_other_cold` (6 callee-saved pushes/pops, stack canary, pointer reloads, and byte-by-byte checks).
   - Loading `sig8` from `kinds + p + 1u` (always inside `tile->kind`'s 64-byte tail pad) matches `((void)(0));` in one unmasked 64-bit compare, turns `pat_v5` into a 32-bit compare, and shrinks both `wf_lower_function_body_fast` (`0x1925 -> 0x18f0`, `-53 B`) and `wf_lower_stmt_other_cold` (`0x13e3 -> 0x12cb`, `-280 B`).

2. **Non-multiplexed `--perf-stages` (100.00% running, `qual_stages_*.txt`):**
   - **`sqlite3.c` (5 reps):**
     - `uninstrumented_ref`: `9.270 -> 9.120 ms/iter` (`49.419 -> 48.965 M` cyc, **`-454 K` cyc**; `106.364 -> 105.813 M` insns, **`-551 K`**; `14.759 -> 14.652 M` branches, **`-107 K`**)
     - `FUNC_BODY`: `25.137 -> 24.910 M` cyc (**`-227 K`**, `-0.90%`), `44.472 -> 43.921 M` insns (**`-551 K`**, `-1.24%`), `7.304 -> 7.198 M` branches (**`-106 K`**, `-1.45%`), `OC_MISS` `7.170 -> 6.924 M` (**`-246 K`**, `-3.43%`), `FE_NOOP` `136.118 -> 135.078 M` (`-1.04 M`), `L1D_LD` `15.769 -> 15.557 M` (`-212 K`), `L1D_MS` `199.64 -> 194.62 K` (`-5.0 K`).
   - **`raddbg_main.c` (3 reps):**
     - `uninstrumented_ref`: `33.382 -> 33.187 ms/iter` (`179.197 -> 178.017 M` cyc), `FUNC_BODY` `67.941 -> 68.050 M` (neutral, `OC_MISS` `16.608 -> 16.518 M`).

3. **3-Placement Paired Cold `wf_bench` (`p0 / p1040 / p2096`, fresh `/dev/shm` copies, `qual_2_shm.log`, `qual_3_shm.log`, `raw_shm/*.raw`):**

   *(Note: an A/A test of two binaries with identical `.text` on btrfs showed a `+1.87%` file-cache bias on `p2096` alone; copying both arms fresh via `cp --reflink=never` into `/dev/shm` removed that bias.)*

   | Corpus | Reps | Base 3p mean (ms) | Head 3p mean (ms) | p0 / p1040 / p2096 median ratios |
   |---|---:|---:|---:|---|
   | `sqlite3.c` | 21 | 9.961 | **9.897** (`-0.65%`, `0.961 GB/s`) | `0.9993 / 0.9892 / 0.9942` |
   | `shell.c` | 15 | 3.722 | **3.722** (`0.00%`) | `1.0032 / 0.9970 / 0.9953` |
   | `raddbg_main.c` | 5 | 39.969 | **39.963** (`-0.02%`) | `1.0047 / 0.9972 / 0.9939` |
   | `radbin_main.c` | 7 | 13.200 | 13.236 (`+0.27%`) | `1.0032 / 1.0032 / 0.9985` |
   | `rad_lnk` | 7 | 15.866 | 15.890 (`+0.15%`) | `1.0034 / 0.9999 / 0.9958` |
   | `lua_batch` (33u) | 9 | 10.531 | 10.544 (`+0.12%`) | `1.0032 / 1.0015 / 1.0026` |
   | `musl_batch` (1,336u) | 5 | 30.455 | 30.506 (`+0.17%`) | `1.0021 / 0.9959 / 1.0093` |

4. **Correctness & Bit-Identical `.o` (`wf_gates.log`, `qual_1.log`):**
   - `wf_gates` 9/9 PASS in `41.42 s` (including new single-statement `void_noop_stmts` / `void_noop_end` tests, preamble & 65-target value fixtures, tile invariance `4k == 24k == 48k`, c-testsuite 220/220, SQLite sys0+cli14, Lua 33u × 3 link orders × 5 scripts, musl 1,336u + run set, RAD 5/5 + 8/8 official tests, and ASan+UBSan+`BUSTER_WF_CHECK_LABELS=1`).
   - Bit-identical `.o` vs `05b17d7e8` across all 1,596 units: SQLite (`sqlite3.c`, `shell.c`), RAD (5/5), Lua (33/33), musl (1,336/1,336), and c-testsuite (220/220).

## Refuted Variants Recorded Here

| Variant | Log | Result & Reason Refuted |
|---|---|---|
| `v2_lower_slim` (only `pat_vv0_9` + `pat_vv0` inline, `pat_v5`/`pat_vp7` in `other_cold`) | `v2_stages_sqlite3.txt` | Left `lparen_cold = 412` (vs `222` in `head`) and slightly worse on RAD (`1.0013-1.0017` vs `0.9992-1.0000`) |
| `v2b_reorder` (move `LPAREN`/`SEMI` before `INT` decl) | `v2b_stages_sqlite3.txt` | Pushed `wf_eval_reg`/`wf_eval_store` labels (targeted by `IDENT`) across a cache line (+42 K L1I misses vs `v2`) |
| `v3_pp_elide` (elide standalone `assert(...);` to 0 tokens in `PP` `tag == 5u`) | `v3_stages_sqlite3.txt` | Cut `FUNC_BODY` `-306 K` and `STRUCT` `-28 K`, but added `+181 K` cyc / `+4.15 K` bmiss in `PP` (net negative cold `1.0001 / 0.9967 / 1.0166`) and changed `body_len` callee-register heuristic (breaking bit-identical `.o` vs `base`) |
| `v4_pp_canon` (#5099 optional follow-up #2: canonicalize `((void)(0))` -> `(void)0` in `wf_pp_classify_plain_body_cold`) | `v4_stages_sqlite3.txt` | `STRUCT` only saved `-7 K` cyc, `PP` still runs unmasked 16-token `wf_soa_copy_unmasked_16` (`+55 K` cyc, `uninstr_ref` `49.333 M` vs `49.247 M`), and shortening `body_len` broke bit-identical `.o` vs `base` |
