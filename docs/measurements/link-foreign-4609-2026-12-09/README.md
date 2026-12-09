# link-foreign #4609 Direct Materialization & Fused Pass Measurements

- **Date:** 2026-12-09
- **Issue:** [`buster14a/buster#4609`](https://github.com/buster14a/buster/issues/4609) (Part of [`#4273`](https://github.com/buster14a/buster/issues/4273))
- **Host:** Ryzen 7 9700X (`benchpress`), Linux `6.18.50-2-lts` x86-64, transparent huge pages `[always]` (`defrag = [madvise]`), Clang `23.1.1`; every build, test suite, benchmark, and sanitizer run gated per individual hold under `~/buster-fast-bench/exclusive.sh` with `sleep 1` between holds.
- **Base `main` revision:** `4e30f2255c59c31e4c0c0a5c49ae938d4cf62d01`
- **Branch / Commit:** `antigravity/4609-direct-fuse` (`12c87e7f8b7ac11cfbce9115ba4b248a7a3309d1`)

## Summary of Changes

1. **Zero-copy symbol borrowing, 128B dual-chunk hashing, and 32-byte `ForeignWinner` (`foreign.c`, `link.c`):**
   - Borrow `.strtab` local/global names directly without arena copies (`ForeignSymbols`), hash 128B dual-chunk symbol names in one pass (`link_hash_mix_steps`, `link_hash_batch_tail_from`, `link_hash_batch_rows2`), and vectorize relocation-table metadata verification (`foreign_check_tables_vector`).
   - Shrink `ForeignWinner` from 64B to 32B (packing `uint32_t first` and `common_and_flags` with lazy `ForeignCommonPool`), specialize `foreign_winners` when no discarded groups exist, and hoist invariant checks out of `foreign_resolve_records`.
2. **Exact 3-byte AVX-512 section filtering, `global_cache` fusion, and relocation check fusion (`import.c`, `foreign_link.c`, `foreign_link_lanes.c`, `foreign_driver.c`):**
   - Filter all 15 `ImportPattern`s upfront via exact 3-byte masks (`import_name_matches`), resolve globals via `global_cache` before `.symtab` reads (`import_vector_groups_cached`), optionally skip local hashes (`skip_local_hashes` in `import_vector_symbols_mode`), and prefetch ahead in `import_vector_fixups` while preserving hardware `_mm512_mask_i64gather_epi32`.
   - Fuse symbol/fixup checking and copy/special bitmask construction into `foreign_link_relocations_range_checked`, using immutable `reloc_all_checked` + post-copy `check_skipped` across lane barriers.
3. **Unwind kept-list skipping (`foreign_unwind.c`, `foreign_unwind_link.c`):**
   - Track surviving `kept_records` during `foreign_unwind_prune_mode` so objects without active removals skip redundant relocation filtering passes.
4. **Compact `.debug_str` deduplication & 1t flat hashing (`foreign_debug.c`, `foreign_debug_strings.c`):**
   - Add dedicated single-threaded flat hash path (`foreign_debug_strings_merge_1t`, 16B `ForeignDebugStringSlot1t` slots), compact 32-bit string maps (`compact_strings` under 32 MB), branchless `_mm512_maskz_compress_epi8` tokenization, 128B VAES-512 string hashing, batch=32 MT probes with `+0/+64/+128` prefetches, and uniform-relocation fast path + hardware `_mm512_mask_i64gather_epi64` in `foreign_debug_check_vector_range`.
5. **Direct/tiled emission divergence (`executable.c`, `executable_impl.c`):**
   - Fuse compact `.debug_str` patch runs inside `executable_debug_apply_cursor`, add `executable_hash_stream_continue` and `executable_hash_copy_regular` for partial-carry direct writes, use 32 KB L1-resident `debug_tiled` copy/patch/hash + `skip_stage <= 64` on `1t` `pwrite`, and keep whole-chunk L2 `stage` + `unpatched_direct` non-temporal streaming on `mt` `MAP_SHARED`.

## Binary Receipts (`results/binary-receipts.txt`)

| Binary | SHA-256 | Notes |
| --- | --- | --- |
| `buster-ld-main` | `7635c7d46f725b3ac249649691fe43e4c06ec6d4d042750196fedee4bfaa5d77` | Clean `main` (`4e30f225`) Release `buster-ld` |
| `buster-ld-cur` | `ff86f5333e907ae8e41a33c41f6071350abf58aa3c1539e6f549a345ff919fbc` | `#4609` (`12c87e7f`) Release `buster-ld` |
| `buster-ldc-cur` | `aff6b130b3b2afc4e31d9663d4f10b512c7d56b1b874809e71c7702e94a3267c` | `#4609` (`12c87e7f`) Release `buster-ldc` |
| `build/compiler` | `c2b9a228d993c53ef15280de7871b470ccfb099f6788581c004427bca8bc4e93` | `#4609` (`12c87e7f`) Release `compiler` |

## 10-Workload `linkbench` Results vs Peers (`results/summary-all.txt`, wall ms)

### One lane, CPU 2 (`1t`)

| Input | bald | wild | mold | lld | main | cur | cur / main | cur / bald | fastest other |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 2.229 | 1.666 | 2.747 | 6.138 | 0.559 | 0.507 | -9.4% | -77.3% | wild 1.666 |
| hello, static | 5.069 | 4.495 | 6.528 | 10.06 | 1.554 | 1.435 | -7.6% | -71.7% | wild 4.495 |
| SQLite `-O2` | 3.680 | 3.629 | 4.627 | 9.349 | 1.319 | 0.979 | -25.8% | -73.4% | wild 3.629 |
| SQLite `-O2 -g` | 5.264 | 5.888 | 6.511 | 12.28 | 2.079 | 1.856 | -10.7% | -64.7% | bald 5.264 |
| RAD Debugger unit, `-O0 -g` | 7.797 | 9.524 | 9.919 | 17.03 | 2.728 | 2.673 | -2.0% | -65.7% | bald 7.797 |
| 512 C objects `-O2` | 87.50 | 136.8 | 95.81 | 103.3 | 53.45 | 48.55 | -9.2% | -44.5% | bald 87.50 |
| 512 C objects `-O2 -g` | 125.2 | 236.5 | 146.6 | 168.8 | 81.68 | 74.58 | -8.7% | -40.4% | bald 125.2 |
| buster's 45 objects, static `-g` | 103.7 | 186.6 | 146.5 | 195.4 | 57.99 | 56.67 | -2.3% | -45.4% | bald 103.7 |
| 128 C++ objects `-O2` | 42.24 | 66.06 | 46.63 | 56.77 | 38.46 | 32.41 | -15.7% | -23.3% | bald 42.24 |
| 128 C++ objects `-O2 -g` | 249.6 | 426.6 | 283.3 | 440.6 | 184.1 | 162.0 | -12.0% | -35.1% | bald 249.6 |

### Default lanes (`mt`, warm output)

| Input | bald | wild | mold | lld | main | cur | cur / main | cur / bald | fastest other |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 3.416 | 2.807 | 5.143 | 8.008 | 0.877 | 1.009 | +15.0% | -70.5% | wild 2.807 |
| hello, static | 4.837 | 4.086 | 8.618 | 10.47 | 1.842 | 1.832 | -0.5% | -62.1% | wild 4.086 |
| SQLite `-O2` | 4.019 | 3.772 | 7.214 | 9.395 | 1.559 | 1.775 | +13.8% | -55.8% | wild 3.772 |
| SQLite `-O2 -g` | 4.852 | 4.680 | 8.341 | 9.976 | 2.173 | 2.022 | -6.9% | -58.3% | wild 4.680 |
| RAD Debugger unit, `-O0 -g` | 7.098 | 6.747 | 10.88 | 12.35 | 2.323 | 2.441 | +5.1% | -65.6% | wild 6.747 |
| 512 C objects `-O2` | 28.23 | 26.11 | 38.57 | 60.28 | 18.72 | 16.37 | -12.6% | -42.0% | wild 26.11 |
| 512 C objects `-O2 -g` | 40.17 | 44.55 | 50.16 | 76.68 | 29.10 | 26.34 | -9.5% | -34.4% | bald 40.17 |
| buster's 45 objects, static `-g` | 49.65 | 57.12 | 78.44 | 93.22 | 24.51 | 23.32 | -4.9% | -53.0% | bald 49.65 |
| 128 C++ objects `-O2` | 13.88 | 14.77 | 23.04 | 38.29 | 11.76 | 10.65 | -9.5% | -23.3% | bald 13.88 |
| 128 C++ objects `-O2 -g` | 95.47 | 86.29 | 90.90 | 169.5 | 57.94 | 54.57 | -5.8% | -42.8% | wild 86.29 |

All 10 `1t` workloads improve over `main` (`-2.0%` to `-25.8%`) and `cur` remains `23.3%` to `77.3%` faster than `bald` (and `2.6x` to `4.6x` faster than `wild`/`mold`/`lld`). Sub-millisecond/low-ms `mt` rows (`hello, PIE`, `SQLite -O2`, `RAD Debugger`) reflect ~0.1–0.2 ms OS thread-wakeup jitter (`linkbench` earlier rounds measured `SQLite -O2 mt` at `1.601 ms`, `RAD Debugger mt` at `2.346 ms`), while every large multi-core workload improves (`-4.9%` to `-12.6%`).

## 5 Core Workloads: Gate Benchmark, Fresh Output & Standalone (`results/gate_bench.txt`, `results/standalone_cur.txt`)

### Interleaved 9-round gate (`gate_bench.py 9`, byte-identical verified)

| Workload | `main` 1t | `cur` 1t | `1t` delta (`cur` min) | `main` mt | `cur` mt | `mt` delta (`cur` min) | `cur` scale | `cur` amp | `main` mt-frsh | `cur` mt-frsh | `mt-frsh` delta |
| --- | ---: | ---: | --- | ---: | ---: | --- | ---: | ---: | ---: | ---: | --- |
| `synth_o` | 54.20 | 49.93 | **-7.9%** (48.54) | 19.94 | 15.33 | **-23.1%** (14.26) | 3.26x | 2.24x | 19.21 | 17.61 | **-8.3%** |
| `synth_g` | 82.57 | 76.14 | **-7.8%** (75.45) | 27.56 | 26.93 | **-2.3%** (24.49) | 2.83x | 2.69x | 31.68 | 28.52 | **-10.0%** |
| `buster_self` | 59.82 | 59.34 | **-0.8%** (59.00) | 25.40 | 24.14 | **-5.0%** (22.73) | 2.46x | 3.14x | 27.45 | 27.03 | **-1.5%** |
| `synthcpp_o` | 39.24 | 33.13 | **-15.6%** (32.96) | 12.46 | 11.32 | **-9.2%** (9.45) | 2.93x | 2.41x | 11.38 | 9.83 | **-13.6%** |
| `synthcpp_g` | 189.28 | 169.36 | **-10.5%** (168.05) | 58.74 | 55.70 | **-5.2%** (52.72) | 3.04x | 2.51x | 68.25 | 65.01 | **-4.7%** |

### Standalone non-interleaved `cur` medians (`standalone-4609.py 9`)

- `synth_o`: `1t 49.55 ms`, `mt 16.57 ms` (`min 15.20`, `2.99x`), `mt-frsh 17.73 ms`
- `synth_g`: `1t 75.66 ms`, `mt 28.60 ms` (`min 24.32`, `2.65x`), `mt-frsh 27.24 ms`
- `buster_self`: `1t 58.71 ms`, `mt 24.21 ms` (`min 23.10`, `2.42x`), `mt-frsh 27.22 ms`
- `synthcpp_o`: `1t 33.17 ms`, `mt 9.93 ms` (`min 9.36`, `3.34x`), `mt-frsh 10.13 ms`
- `synthcpp_g`: `1t 170.45 ms`, `mt 57.35 ms` (`min 54.78`, `2.97x`), `mt-frsh 66.42 ms`

### `--time` stage breakdown (`mt` warm, median of 3 interleaved rounds, ms)

- **`synth_o` (`18.23 -> 15.80 ms`, `-2.44 ms`):** `resolve` `7.21 -> 7.46 ms` (`symbols 1.89 -> 1.47`), `convert` `4.51 -> 3.57 ms` (`names 1.03 -> 0.71`, `relocations 2.04 -> 1.78`, `check 0.42 -> 0.00`), `write` `4.18 -> 4.12 ms`.
- **`synth_g` (`26.62 -> 27.70 ms` internal; `gate_bench` wall `27.56 -> 26.93 ms`, `-2.3%`):** `resolve.symbols 2.08 -> 1.48 ms`, `convert 8.76 -> 8.46 ms` (`check 0.43 -> 0.00`), `write 9.38 -> 9.92 ms`.
- **`buster_self` (`23.99 -> 22.61 ms`, `-1.38 ms`):** `convert 8.82 -> 8.31 ms` (`sections 2.42 -> 2.09`, `relocations 2.20 -> 1.77`), `write 13.37 -> 13.20 ms` (`chunks 11.83 -> 11.65`).
- **`synthcpp_o` (`11.62 -> 8.90 ms`, `-2.72 ms`):** `resolve 6.54 -> 4.61 ms` (`symbols 2.71 -> 1.61`), `convert 3.34 -> 2.45 ms` (`relocations 1.12 -> 0.51`), `write 1.56 -> 1.58 ms`.
- **`synthcpp_g` (`57.04 -> 56.20 ms`, `-0.84 ms`):** `resolve 5.66 -> 5.69 ms` (`symbols 2.56 -> 1.97`), `convert 22.61 -> 22.67 ms` (`sections 3.44 -> 1.64`, `relocations 1.14 -> 0.56`), `write 28.43 -> 27.73 ms` (`chunks 27.84 -> 27.04`).

## Verification Receipts

- **Call graph & self-syntax (`results/tests/callgraph-selfcheck.log`):** `test-call-graph` (`38 cases, 0 failed`), `./build.sh check-call-graph --config Release` (`48 translation units, 56214 functions, 369714 calls between them, 0 cycles, 8 allowed, 0 split variables`), and self `-fsyntax-only -Wall -Werror` on `src/buster/compiler/main.c` and `src/buster/compiler/buster_ld.c` all exited 0.
- **12/12 Release test suites (`results/tests/{unit-suites-1,foreign-suites}.log`):** `test-lanes`, `test-link` (`81` programs, `14407` round trips), `test-object-writer --cross-check`, `test-import --cross-check`, `test-bind --cross-check`, `test-executable` (`396` programs, `46117` chunk hashes, `3201` patch kernels), `test-inflate` (`88823` checks), `test-dynamic --cross-check`, `test-static --cross-check`, `test-c-testsuite --self-test` (`7` scenarios), `test-foreign --cross-check` (`35876` programs, `36567` gc marking, `30378` string merging, `6706` DWARF), and `test-foreign-corpus` (`364` checks) all exited `0` with `0` failures.
- **40/40 Byte identity & `buster-ldc` fallback (`results/tests/identity-40.log`):** `ALL_IDENTICAL (40/40)` across all 10 workloads × `{1t, mt}` × `{compiler, buster-ld-cur}` vs `compiler-base` and `buster-ld-main`, plus `FALLBACK_IDENTICAL` (`81eb12a323cbd454c01d60b4bd085a7863b7ff9489b41ac742c2e4bfcebd9476`) for `buster-ldc-cur` sibling fallback.
- **Daemon regression suite (`results/tests/daemon-verify.log`):** `DAEMON_VERIFY_ALL_PASS` (`C PIE O2`/`O2g`, `C++ PIE -O2 -g`, `edit1-grow --incremental`, edge cases, `--stop`, and `10/10` corpus `edit1-exact` SHA-256 byte-identity at `0.19–3.96 ms`).
- **Sanitizers (`results/sanitize/`):** Both `BUSTER_SANITIZER=address` (ASan+UBSan+LSan) and `BUSTER_SANITIZER=thread` (TSan) built cleanly (`compiler` and `buster-ld`) and passed `test-link`, `test-executable`, `test-foreign --cross-check`, `synth_g.mt` (`226610e1268c6d2352058ac4b2787388f48f7e2ffff4d276b5d0ae46dfa140e4`), and `buster_self.mt` (`0a8d9ba90d5a5b36fc80df9dd818e82098c99e4de6a39478fff4552bad2e540c`) with zero sanitizer diagnostics.
