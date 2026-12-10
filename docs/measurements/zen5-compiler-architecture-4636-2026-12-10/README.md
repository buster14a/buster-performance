# Zen 5 Compiler Architecture (#4636–#4641) — 9700X Measurement Record

End-to-end Ryzen 7 9700X qualification receipts for branch `zen5_compiler_architecture`
(issues [#4636](https://github.com/buster14a/buster/issues/4636),
[#4637](https://github.com/buster14a/buster/issues/4637),
[#4638](https://github.com/buster14a/buster/issues/4638),
[#4639](https://github.com/buster14a/buster/issues/4639),
[#4640](https://github.com/buster14a/buster/issues/4640),
[#4641](https://github.com/buster14a/buster/issues/4641)).

## Environment & Revisions

- **Host:** `benchpress` — AMD Ryzen 7 9700X (8C/16T Zen 5), `Linux 6.18.50-2-lts`, `taskset -c 2` under `~/buster-fast-bench/exclusive.sh`.
- **Toolchain:** Pinned CI Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `ld.lld`, `BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release`.
- **Base (`main_head`):** `0ad475deaed22b6fb22f9cff327f00562fd7fd56`
  - `compiler-main-head` SHA-256: `de7e74332a76d1013f267f616715004bd276cb44f3ac47aaee4d3d32674c58af`
- **Branch (`final`):** `bd32089a10980e3fd0d345273caaa0ac50ed98fc` (24 commits above `0ad475dea`)
  - `compiler-final` SHA-256: `68c5b7a2d2155cdedf25d56270d7db35e3ee5d64bcc265c911f29e70380a6b7e`
- **Corpora:** `/var/lib/buster-9700x/corpora/preprocessor-391e729af658` (`sqlite3.c`, `musl 1.2.5` 1,336 deduplicated x86-64 C units), RAD Debugger 5 unity builds (`raddebugger-tape-5b0d5f6`), Lua 5.4.8 (32 library C units).

## 1. Final 4-Corpus Interleaved A/B (`final` vs `main_head`)

Source: `raw/results/final_v2_vs_main_head/runs.tsv` and `raw/results/final_v2_vs_main_head/lanes4.tsv` (5 interleaved rounds on `taskset -c 2`).

| Workload | `main_head` TotCyc (M) | `final` TotCyc (M) | Delta | `main_head` ms | `final` ms | `main_head` Ins (M) | `final` Ins (M) | BrMisp (K) | Page Faults | SHA-256 Parity |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| `sqlite3.c` | 82.17 | 80.49 | **-2.05%** | 14.80 | 14.52 | 176.96 | 174.53 | 816.0 → 811.7 | 949 → 823 | YES (`784acb90e1b24b2b`) |
| `rad/metagen_main` | 52.87 | 51.46 | **-2.65%** | 9.56 | 9.30 | 118.32 | 116.83 | 418.6 → 406.9 | 878 → 643 | YES (`a403355a4931304c`) |
| `rad/raddbg_server_main` | 60.30 | 58.29 | **-3.33%** | 10.89 | 10.53 | 134.47 | 132.79 | 478.0 → 465.6 | 1,055 → 739 | YES (`8354a28fa70a5ab7`) |
| `rad/radbin_main` | 95.42 | 92.50 | **-3.06%** | 17.23 | 16.70 | 231.33 | 228.53 | 723.5 → 692.7 | 1,564 → 1,033 | YES (`33b7afd78f629601`) |
| `rad/lnk` | 116.95 | 115.01 | **-1.66%** | 21.11 | 20.76 | 274.95 | 272.65 | 973.4 → 973.7 | 1,593 → 1,300 | YES (`7d18bd15f04e9701`) |
| `rad/raddbg_main` | 311.13 | 284.02 | **-8.71%** | 56.17 | 51.28 | 893.86 | 799.06 | 1,890.9 → 1,765.4 | 3,993 → 3,143 | YES (`330a64cad4beb07d`) |
| **`RAD_5_SUM`** | **636.67** | **601.29** | **-5.56%** | **114.96** | **108.57** | — | — | — | **9,083 → 6,858** | **5/5 YES** |
| `lua(32)` `--lanes 1` | 91.87 | 76.85 | **-16.36%** | 16.61 | 13.87 | 190.71 | 161.07 | 1,001.6 → 815.6 | 1,425 → 967 | YES (`3a74db81f07eb57f`) |
| `musl(1,336)` `--lanes 1` | 632.63 | 369.33 | **-41.62%** | 114.14 | 66.65 | 1,449.83 | 932.30 | 4,750.3 → 2,607.6 | 4,096 → 1,445 | 1,329/1,329 identical + 7 unlocked = **1,336/1,336 tape** |
| `lua(32)` `--lanes 4` (wall) | — | — | +0.66% | 8.88 | 8.94 | — | — | — | — | 32/32 identical |
| `musl(1,336)` `--lanes 4` (wall) | — | — | **-35.42%** | 46.78 | 30.21 | — | — | — | — | 1,336/1,336 identical |

## 2. 3-Placement Code Shift Sweep (`0 / 16 / 32` Bytes on `c_tape.c`)

Built via `./build.sh shifts DIR c_tape.c 0 16 32` for both `main_head` and `final`; 3 interleaved rounds across all 6 binaries (`raw/results/final_v2_vs_main_head/shifts_0_16_32.tsv`). Every workload beats `main_head` even in the worst-case placement pair (`max(final)` vs `min(main)`).

| Workload | `main_head` s0 / s16 / s32 (M cyc) | `final` s0 / s16 / s32 (M cyc) | Med-of-3 Delta | Worst-Case Delta |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 84.20 / 84.15 / 84.55 | 83.47 / 82.97 / 82.84 | **-1.46%** | **-0.81%** |
| `rad/metagen_main` | 54.81 / 54.83 / 54.85 | 54.68 / 54.48 / 54.32 | **-0.65%** | **-0.24%** |
| `rad/raddbg_server_main` | 59.33 / 59.54 / 59.77 | 57.96 / 58.12 / 57.86 | **-2.66%** | **-2.05%** |
| `rad/radbin_main` | 93.56 / 93.98 / 94.50 | 91.54 / 91.09 / 91.91 | **-2.59%** | **-1.76%** |
| `rad/lnk` | 115.55 / 115.49 / 116.28 | 114.33 / 114.18 / 114.52 | **-1.06%** | **-0.84%** |
| `rad/raddbg_main` | 311.18 / 309.69 / 311.86 | 281.96 / 283.33 / 281.80 | **-9.39%** | **-8.51%** |
| **`RAD_5_SUM`** | **634.42 / 633.53 / 637.26** | **600.47 / 601.20 / 600.40** | **-5.35%** | **-5.10%** |
| `lua(32)` `--lanes 1` | 94.09 / 94.95 / 94.35 | 79.18 / 79.39 / 79.13 | **-16.08%** | **-15.62%** |
| `musl(1,336)` `--lanes 1` | 654.42 / 654.02 / 655.99 | 383.21 / 383.28 / 383.09 | **-41.44%** | **-41.40%** |

## 3. Unmultiplexed Zen 5 Topdown (`<= 5` Events / Run, `100.00%` PMC Enabled)

Source: `raw/results/final_v2_vs_main_head/topdown.tsv` (3 passes × 3 rounds, zero multiplexing).

| Workload | Build | Usr (M) | Krn (M) | Ins (M) | IPC | Ops (M) | BrMisp (K) | FE% | BE% | ucode (M) | `ic_cache_fill_l2` (K) | `dTLB` (K) | `iTLB` (K) | PF |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | `main_head` | 75.73 | 8.17 | 176.96 | 2.34 | 166.81 | 818.4 | 46.3% | 15.1% | 0.92 | 4,933.6 | 10.1 | 0.0 | 942 |
| `sqlite3.c` | `final` | 74.10 | 9.06 | 174.53 | 2.36 | 164.57 | 812.3 | 45.1% | 15.1% | 0.89 | 4,414.2 | 10.0 | 0.0 | 822 |
| `rad/raddbg_main` | `main_head` | 274.69 | 34.35 | 893.86 | 3.25 | 830.51 | 1,892.4 | 32.8% | 22.0% | 3.71 | 12,809.7 | 35.9 | 0.1 | 3,976 |
| `rad/raddbg_main` | `final` | 249.29 | 33.48 | 799.06 | 3.21 | 743.42 | 1,766.3 | 33.8% | 21.1% | 3.43 | 11,771.8 | 28.8 | 0.1 | 3,144 |
| `lua(32)` | `main_head` | 84.06 | 10.01 | 190.71 | 2.27 | 174.84 | 1,014.6 | 48.0% | 13.6% | 0.92 | 4,229.1 | 14.5 | 0.1 | 1,416 |
| `lua(32)` | `final` | 69.16 | 10.01 | 161.07 | 2.33 | 147.75 | 830.9 | 48.0% | 13.1% | 0.58 | 3,453.7 | 14.7 | 0.2 | 968 |
| `musl(1,336)` | `main_head` | 571.51 | 79.28 | 1,452.40 | 2.54 | 1,321.80 | 4,892.5 | 41.6% | 21.1% | 7.51 | 26,491.0 | 91.1 | 0.8 | 4,058 |
| `musl(1,336)` | `final` | 334.51 | 49.13 | 932.31 | 2.79 | 850.37 | 2,701.1 | 41.1% | 19.5% | 3.00 | 15,946.5 | 43.2 | 0.4 | 1,445 |

## 4. Phase 3 (`#4639`) Verified Negative Result

Implemented, verified (100% SHA-256 parity + full `test-tape --cross-check`), and iteratively tuned (`p3` → `p3b` → `p3c`, patch preserved in `patches/p3c_avx512_mop_encoder.patch`; raw A/B logs in `raw/results/p3*_vs_c16/runs.tsv`) whole-function 8-byte `TapeMop` buffering + 16-wide AVX-512 x86-64 encoder. Measured net +1.6% cost vs direct 1-pass branchless `tape_x_rb_any` on SQLite and RAD due to irreducible store-buffer / mop-read / replay overhead; cleanly reverted in accordance with `#2924` / `AGENTS.md` measurement-gated rules.

## 5. Verification Gates Passed on Final Commit (`bd32089a1`)

- `BUSTER_HOST_ARCH=znver5` (`-g` and `-g0`) and `BUSTER_HOST_ARCH=vector` Release builds: **PASS**
- `./build.sh check-call-graph --config Release`: **PASS** (`49 TUs, 59,125 functions, 390,475 calls, 0 cycles, 9 allowed, 0 split variables`)
- `./build/compiler test-tape --cross-check` (all 6 variants + 4-way Clang `-O0`/`-O2` linked `_Complex` SysV ABI + volatile + `-g` `llvm-dwarfdump --verify` + 37,493 piped compiles): **PASS**
- `test-tape --assembly`, `test-tape --differential` (`-march=znver5`), `test-tape-stream` (951 functions × `-w`/`-fPIC`/`-mavx2`/`-std=c23` + 3 fault injections + `complex-*.c`): **PASS**
- `test-assembler --cross-check`, `test-x86-encoder`, `test-x86-semantics --cross-check` (7.56M checks), `test-baked-tables`, `test-check-units` (2,960 checks), `test-check-lanes` (8,895 checks), `test-profile` (61 checks), `tests/sanitizers/resources.c`: **PASS**
- Lane-vs-solo byte-identity: `lua(32)` **32/32 IDENTICAL** (linked binary verified), `musl(1,336)` **1,336/1,336 IDENTICAL**, mutually-taped `musl` vs `main_head` **1,329/1,329 IDENTICAL** (+7 unlocked → 1,336/1,336 tape).
- Clang Static Analyzer (`-Xclang -analyzer-werror`, `BUSTER_HOST_ARCH=vector`) on all 11 modified TUs: **PASS** (`ANALYZER_STATUS=0`)
- Sanitizers (`-O1`): **ASan/UBSan/bounds** (`test-tape`, `test-tape-stream`, `sqlite3.c`, `raddbg_main.c`, `lua(32)`, `musl(1,336)`), **TSan** (`test-tape`, `lua(32) --lanes 4`, `musl(1,336) --lanes 4`), **MSan** (`track-origins=2`, `test-tape`, `sqlite3.c`, `lua(32)`, `musl(1,336)`): **ALL PASS**
- `tools/ci/compile-count.sh check`: **PASS** (`+0.268%`, within ±0.5% without exception)
- `build/dco audit --base 0ad475dea --head bd32089a1`: **PASS** (`24 signed, 0 missing, 0 trailer findings`)
