# Wavefront Opt: unroll known-trip-count loops in `always_inline` bodies (`buster#6293`)

- **Issue:** https://github.com/buster14a/buster/issues/6293 (part of https://github.com/buster14a/buster/issues/6090)
- **Base commit (`buster` `main`):** `ec2e73d7c1e29be810615e9cb62f807d2f1a98fd`
- **Head commit (`agy/inline-unroll-6293`):** `4c7d3fbdd7150962ee3b06ae5d9a72efb04236b3`
- **Host:** `benchpress` — AMD Ryzen 7 9700X 8-Core Processor, Linux x86-64, pinned Clang 23.1.4, `exclusive.sh` lock
- **Date:** 2026-12-25

## Summary

Specializes reducible loops with known trip counts inside `always_inline` bodies during `wf_inl_look_ahead` (bounded to 16 iterations, 128 kept rows, 512 raw rows, and 1,024 extra states; collapsing back to a single merged header on an unknown exit branch or budget limit), with cross-block SSA and multi-predecessor `PHI2` variable promotion and reverse post-order copy-out. Loop-unrolling helpers live in `.text.wf_cold_end` at full `-O3`, keeping `.text.wf_opt_b1` at 23,524 / 24,576 B and `.text.wf_opt_b1_cold` (`wf_inl_take`..`wf_inl_copy_call`) contiguous.

## 1. Compile-time 1% gate: 8-placement `wf_bench --sweep` (`buster-wf-opt -O2`)

Run ID `2f9540ffcef38d5b` ([`sweep/manifest`](sweep/manifest), [`sweep/machine`](sweep/machine), [`sweep/table.md`](sweep/table.md), [`sweep/run.log`](sweep/run.log), 48 raw files in `sweep/raw/`). After-itself medians in the order `main`, `head`, `head`, `main`, 4 fresh copies per build, 25 rounds:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | 1.0017 | 1.0041 | 1.0040 | 1.0034 | 1.0015 | 1.0042 | 1.0035 | 0.9982 | **1.0026** | 1.0042 | 1.0005 | 0.53% |
| `shell` | 1.0007 | 1.0055 | 1.0037 | 0.9992 | 0.9989 | 1.0021 | 1.0025 | 0.9982 | **1.0013** | 1.0055 | 0.9991 | 0.90% |
| `lua33` | 0.9998 | 1.0043 | 1.0021 | 1.0024 | 1.0006 | 1.0007 | 0.9997 | 0.9968 | **1.0008** | 1.0043 | 0.9990 | 0.42% |
| `raddbg` | 1.0039 | 1.0035 | 1.0019 | 1.0029 | 1.0017 | 1.0024 | 1.0029 | 1.0005 | **1.0025** | 1.0039 | 1.0000 | 0.37% |
| `radbin` | 1.0065 | 1.0010 | 1.0027 | 1.0076 | 1.0026 | 1.0033 | 1.0038 | 1.0028 | **1.0038** | 1.0076 | 1.0014 | 0.97% |
| `lnk` | 1.0064 | 1.0084 | 1.0059 | 1.0077 | 1.0064 | 1.0090 | 1.0066 | 1.0051 | **1.0069** | 1.0090 | 1.0003 | 0.54% |

**Result:** PASS (`wf_bench --sweep report` exit 0) — every one of the 48 placement × corpus cells is under 1.0100 (slowest cell: `1.0090`).

## 2. Target benchmark (`tests/wavefront/opt_bench/inline_sort.c`, `-O2`)

Bit-identical `inline_sort.o` across Zen 5 and x86-64-v3 (`SHA-256: 46fdb04e0654611b9e7fc413235047a641e2667241cbb0766bcf8b4876a4f9f4`). Paired 9700X runtime via `wf_bench --pair --reps 21` ([`inline_sort/sort_rec24_final.raw`](inline_sort/sort_rec24_final.raw), [`inline_sort/sort_u64_final.raw`](inline_sort/sort_u64_final.raw); all arms verified identical checksums `u64=593a354f6b41f2e6`, `rec24=e17d6dacc75f552a`):

| function / workload | `main` | `head` (`4c7d3fb`) | `clang -O2` | `head / main` | `head / clang` |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sort_rec` `.text` size | 3,682 B | **1,351 B** | 907 B | **−63.3%** (−2,331 B) | 1.49× |
| `sort_u64` `.text` size | 635 B | **635 B** | 526 B | **0.0%** (bit-identical) | 1.21× |
| `rec24 60` runtime (after-itself med, n=21) | 71.500 ms (q1 71.384, q3 71.520) | **65.404 ms** (q1 65.109, q3 65.779) | 53.938 ms (q1 53.760, q3 54.140) | **0.9147× (−8.5%)** | **1.213×** |
| `u64 60` runtime (after-itself med, n=21) | 48.778 ms (q1 48.746, q3 48.845) | 49.412 ms (q1 49.353, q3 49.487) | 41.550 ms (q1 41.440, q3 41.581) | 1.0130× (ELF layout shift from `main` moving `0x10f0 -> 0x7d0`; `sort_u64` bytes identical) | 1.189× |

## 3. Corpus `.text` sizes (`-O2`, `ec2e73d` vs `4c7d3fb`)

| corpus | `base` `.text` | `head` `.text` | delta | changed functions |
| --- | ---: | ---: | ---: | --- |
| `inline_sort` | 5,191 B | 2,855 B | **−2,336 B (−45.00%)** | 1 (`sort_rec`: 3,682 → 1,351 B) |
| `sqlite3` | 947,749 B | 947,749 B | **+0 B (+0.00%)** | 0 |
| `shell` | 258,635 B | 258,635 B | **+0 B (+0.00%)** | 0 |
| `lua33` (33 units) | 235,975 B | 235,975 B | **+0 B (+0.00%)** | 0 |
| `radbin` | 639,753 B | 640,729 B | **+976 B (+0.15%)** | 1 (`XXH3_hashLong_64b_withSeed`: 2,053 → 3,033 B) |
| `lnk` | 1,388,507 B | 1,392,763 B | **+4,256 B (+0.31%)** | 8 (`XXH3_*` SSE2 `always_inline` loops) |

## 4. Correctness, gates, sanitizers, Csmith, planted faults, and v3 host parity

- **Full `wf_gates` (`znver5`, 14/14 gates PASS):**
  - [`gates/wf_gates_opt_san.log`](gates/wf_gates_opt_san.log): `build`, `opt` (24.00 s), `san` (51.80 s — ASan + UBSan + LSan across all unit tests, corpora, arena reuse `#6142`, poisoned 1-element table growth `#6396`).
  - [`gates/wf_gates_corpora_cxx.log`](gates/wf_gates_corpora_cxx.log): `build` (B1 hot `.text.wf_opt_b1`: 23,524 / 24,576 B, no `vzeroupper`; verified identical `0x5be4` = 23,524 B on final `4c7d3fb`), `self` (40/40 `inline_sizes.c` exact matches across `-O1`..`-O3` + 2 planted failures caught), `tile`, `ctest`, `sqlite`, `lua`, `musl`, `rad`, `skip`, `objcheck`, `cxx`.
  - [`gates/wf_gates_calls.log`](gates/wf_gates_calls.log): `build`, `calls` (base 1,500 + v3 600 + v4 600 signatures, 0 unexpected).
- **Host 1 (`x86-64-v3`) parity:** `wf_host_isa_test --repo .` PASS (246 ops, 74 source files audited, 4,081,233 checks); `buster-wf-opt` compiled with `v3` flags emits bit-identical `inline_sort.o` (`46fdb04e0654611b9e7fc413235047a641e2667241cbb0766bcf8b4876a4f9f4`) and passes `inline_blocks.c` and all 40 pairs of `inline_sizes.c` under `--opt-strict --opt-verify`.
- **Csmith (`--inline`):** 160 seeds generated; 133/133 terminating programs compared bit-for-bit identical to `clang` across `-O1`, `-O2`, `-O3` (0 wrong, 0 refused, 0 malformed).
- **Planted-fault checks (all 3 caught):**
  1. Disabling loop unrolling caught by `inline_sizes.c` (6 pairs mismatch: `copy24` 130 vs 39 B, `copy27` 130 vs 73 B, `copy48` 130 vs 69 B, `move152` 234 vs 115 B, `unroll_do` 33 vs 29 B, `unroll_for` 36 vs 35 B).
  2. Disabling duplicated-block `row_vars` promotion caught by `inline_blocks.c` (`unroll_cross_break`, `--opt-verify`: `SSA def does not strictly dominate use`).
  3. Disabling multi-predecessor `phi_vars` promotion caught by `inline_blocks.c` (`joins`, `--opt-verify`: `non-phi within leading phi_count`).
- **Static checks:** `single_return check` (0 failures), `style check tools/ci/style-allowed.txt` (0 failures, 0 lowerable), `guide-size check` (`docs/commands/wavefront-inlining.md`: 11,812 / 60,000 B).
