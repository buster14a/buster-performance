# link-foreign #4608 8-Lane Cold Scaling & Contention Measurements

- **Date:** 2026-12-09
- **Issue:** [`buster14a/buster#4608`](https://github.com/buster14a/buster/issues/4608) (Part of [`#4273`](https://github.com/buster14a/buster/issues/4273))
- **Host:** Ryzen 7 9700X (`benchpress`), Linux `6.18.50-2-lts` x86-64, transparent huge pages `[always]`; every build, test suite, benchmark, sanitizer run, and `perf` capture gated per individual hold under `~/buster-fast-bench/exclusive.sh` with `sleep 1` between holds.
- **Base `main` revision:** `0f4fd1cc6f784f76fa36db85a881336ffd289352`
- **Branch:** `antigravity/4608-cold-scaling`

## Summary of Changes

1. **Multicore kernel contention & THP elimination (`foreign_driver.c`, `buster_ld_daemon.c`):**
   - On hosts with THP `[always]` (`benchpress`), disable transparent huge pages for the linking session (`prctl(PR_SET_THP_DISABLE, 1)`) when `lanes >= 2` and `BUSTER_HUGE_PAGES` is unset (restored at session end), eliminating cross-core 2 MB zeroing/compaction stalls on short-lived 8-lane cold links.
2. **Parallel `resolve` table sizing, buffered L1 exchange & zero-contention scatter (`foreign.c`):**
   - Pre-size partition symbol and group hash tables (`foreign_grow_to`, `foreign_grow_groups_to`) using object estimate.
   - Increase `BUSTER_FOREIGN_PARTITION_RECORDS` to `8192` with `bits >= 4` floor (`estimate >= 16384`), stage 32-byte records through an L1-resident 4-record write-combining buffer in `foreign_exchange` to avoid store-forwarding stalls, and perform contention-free per-lane `lane_partition_begin`/`lane_partition_count` scatter of `round->symbols.name_id` in `foreign_winners`.
3. **Parallel `convert` passes, relocation sharding & zero-copy bounds (`foreign_link.c`, `foreign_link_lanes.c`, `link.c`):**
   - Parallelize dynamic symbol marking (`foreign_link_dynamic_mark_library`) and collection (`foreign_link_dynamic_collect_range`), copy-relocation marking (`foreign_link_mark_copies_range`), vectorized `foreign_link_undefined`, compact SoA 24-column compaction in `foreign_link_objects_lanes`, `link_check_lanes` AVX-512 symbol checking + 64-atom `lane_take` blocks without early break, and zero-copy `reuse_sole` + gap-only zeroing + parallel `foreign_link_bounds_copy_range` in `foreign_link_bounds_merge_prepare`.
   - Shard large `SHT_RELA` sections by alloc-only `reloc_obj_bytes` with `r >= active_max_last` scheduling and `lanes <= 1` fast paths.
4. **DWARF scan narrowing & `debug_str` deduplication (`foreign.c`, `foreign_debug.c`, `foreign_debug_strings.c`):**
   - Track zero-init-safe `no_debug`, `[debug_section_begin, debug_section_end)`, and pre-filtered `debug_relocations` on `ForeignObject`, fast-reject non-`.debug_` section names, cache Pass 1 section kinds, shard large `.rela.debug_* >= 16384` checks, and pad cross-lane atomics (`_Alignas(64)`) with batched `budget_cache`/`inserted_cache`, branch-free AVX-512 `_mm512_maskz_compress_epi8` tokenization, cached probe loads, and `+128` prefetch in `foreign_debug_strings.c`.
5. **Output writer streaming & batched `MADV_DONTNEED` (`executable.c`, `executable_impl.c`):**
   - Gate `BUSTER_EXECUTABLE_STAGE_LIMIT` (`512 KB`) L2 staging + fused VAES-512 hash + `_mm512_stream_si512` non-temporal streaming (`executable_hash_stream_aligned`, `executable_stream_copy`) strictly on warm overwrites (`end <= shared->mapped_existing`) so warm overwrites avoid RFO DRAM reads while fresh outputs hit `clear_page_erms`-warmed L1/L2 pages directly; issue one post-`lane_sync()` parallel 2 MB-aligned `MADV_DONTNEED` pass per write.

## Binary Receipts (`results/binary-receipts.txt`)

| Binary | SHA-256 | Notes |
| --- | --- | --- |
| `buster-ld-main` | `02bc9408f231425de852cf855619a37892e244df1bc83d0a770dfe3c253eca02` | Clean `origin/main` (`0f4fd1cc`) Release `buster-ld` |
| `buster-ld-cur` | `9e7c55877d6eb41ff365742d6a92cfa96e6b77083ab86d4e004dbd15a8bb99f8` | `#4608` Release `buster-ld` |
| `buster-ldc-cur` | `aff6b130b3b2afc4e31d9663d4f10b512c7d56b1b874809e71c7702e94a3267c` | `#4608` Release `buster-ldc` |
| `build/compiler` | `d934d5298db6189f031a0dc67df42abe37f02c486206300d419d1d616b72064c` | `#4608` Release `compiler` |

## 10-Workload `linkbench` Results vs Peers (`results/summary-all.txt`, wall ms)

### One lane, CPU 2 (`1t`)

| Input | bald | wild | mold | lld | main | cur | cur / main | cur / bald | fastest other |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 2.302 | 1.642 | 2.711 | 6.530 | 0.545 | 0.519 | -4.7% | -77.4% | wild 1.642 |
| hello, static | 5.102 | 4.533 | 6.557 | 10.20 | 1.596 | 1.351 | -15.4% | -73.5% | wild 4.533 |
| SQLite `-O2` | 3.670 | 3.643 | 4.503 | 9.488 | 1.290 | 1.094 | -15.1% | -70.2% | wild 3.643 |
| SQLite `-O2 -g` | 5.302 | 5.891 | 6.529 | 12.23 | 2.104 | 1.940 | -7.8% | -63.4% | bald 5.302 |
| RAD Debugger unit, `-O0 -g` | 7.912 | 9.556 | 9.898 | 17.00 | 2.698 | 2.623 | -2.8% | -66.8% | bald 7.912 |
| 512 C objects `-O2` | 86.66 | 136.5 | 95.53 | 103.9 | 53.54 | 53.40 | -0.3% | -38.4% | bald 86.66 |
| 512 C objects `-O2 -g` | 125.2 | 233.5 | 146.6 | 166.3 | 82.96 | 81.47 | -1.8% | -34.9% | bald 125.2 |
| buster's 45 objects, static `-g` | 104.7 | 186.6 | 146.6 | 193.6 | 59.18 | 57.70 | -2.5% | -44.9% | bald 104.7 |
| 128 C++ objects `-O2` | 42.42 | 66.52 | 46.64 | 57.20 | 38.95 | 38.09 | -2.2% | -10.2% | bald 42.42 |
| 128 C++ objects `-O2 -g` | 252.3 | 429.7 | 283.3 | 439.3 | 189.3 | 183.0 | -3.4% | -27.5% | bald 252.3 |

### Default lanes (`mt`, warm output)

| Input | bald | wild | mold | lld | main | cur | cur / main | cur / bald | fastest other |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 3.436 | 2.786 | 5.318 | 8.041 | 0.943 | 0.961 | +1.9% | -72.0% | wild 2.786 |
| hello, static | 4.968 | 4.113 | 8.732 | 10.51 | 1.904 | 1.709 | -10.2% | -65.6% | wild 4.113 |
| SQLite `-O2` | 4.112 | 3.733 | 7.315 | 9.335 | 1.651 | 1.592 | -3.6% | -61.3% | wild 3.733 |
| SQLite `-O2 -g` | 4.756 | 4.831 | 8.218 | 9.715 | 2.345 | 2.192 | -6.5% | -53.9% | bald 4.756 |
| RAD Debugger unit, `-O0 -g` | 7.250 | 6.748 | 10.76 | 12.50 | 2.793 | 2.462 | -11.9% | -66.0% | wild 6.748 |
| 512 C objects `-O2` | 27.77 | 26.09 | 37.70 | 59.58 | 24.13 | 18.86 | -21.9% | -32.1% | wild 26.09 |
| 512 C objects `-O2 -g` | 40.85 | 43.98 | 50.52 | 77.38 | 35.68 | 29.00 | -18.7% | -29.0% | bald 40.85 |
| buster's 45 objects, static `-g` | 48.94 | 56.73 | 77.85 | 89.52 | 29.19 | 24.47 | -16.2% | -50.0% | bald 48.94 |
| 128 C++ objects `-O2` | 13.86 | 14.44 | 22.89 | 38.81 | 15.45 | 11.93 | -22.8% | -13.9% | bald 13.86 |
| 128 C++ objects `-O2 -g` | 98.05 | 85.85 | 91.29 | 164.5 | 69.21 | 57.95 | -16.3% | -40.9% | wild 85.85 |

`cur` is faster than every peer (`bald`, `wild`, `mold`, `lld`) across all 10 workloads in both `1t` and `mt` (sub-ms `hello_pie` `mt` `0.943 -> 0.961 ms` is 18 us process-spawn variance).

## 5 Core Workloads: Scaling, CPU Amplification & Fresh-File (`results/gate_bench.txt`, `results/standalone_cur.txt`)

### Interleaved 9-round gate (`gate_bench.py 9`, byte-identical verified)

| Workload | `main` 1t | `main` mt | `main` scale | `main` amp | `cur` 1t | `cur` mt | `cur` scale | `cur` amp | `mt` delta (`cur` min) | `main` mt-frsh | `cur` mt-frsh | `mt-frsh` delta |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `synth_o` | 53.73 | 24.49 | 2.19x | 3.47x | 53.93 | 18.70 | **2.88x** | **2.59x** | **-23.6%** (16.46) | 25.04 | 18.26 | **-27.1%** |
| `synth_g` | 83.02 | 36.15 | 2.30x | 3.28x | 81.86 | 30.08 | **2.72x** | **2.77x** | **-16.8%** (26.76) | 36.81 | 30.48 | **-17.2%** |
| `buster_self` | 61.13 | 29.91 | 2.04x | 3.75x | 58.56 | 23.92 | **2.45x** | **3.11x** | **-20.0%** (23.54) | 30.68 | 28.07 | **-8.5%** |
| `synthcpp_o` | 38.93 | 14.68 | 2.65x | 2.85x | 38.82 | 11.12 | **3.49x** | **2.11x** | **-24.2%** (10.40) | 15.03 | 12.05 | **-19.8%** |
| `synthcpp_g` | 195.26 | 70.19 | 2.78x | 2.73x | 190.43 | 59.60 | **3.20x** | **2.40x** | **-15.1%** (58.62) | 73.05 | 68.03 | **-6.9%** |

### `--time` stage breakdown (`mt` warm, median of 3 rounds, ms)

- **`synth_o` (`23.78 -> 18.46 ms`, `-5.32 ms`):** `resolve` `11.10 -> 8.57 ms` (`-2.53`), `convert` `7.69 -> 5.12 ms` (`-2.57`), `write` `4.14 -> 4.12 ms`. (`cur` `1t -> mt`: `resolve 3.42x`, `resolve.headers 7.86x`, `resolve.resolve 4.80x`, `convert 2.74x`, `write 2.70x`.)
- **`synth_g` (`38.40 -> 28.93 ms`, `-9.47 ms`):** `resolve` `12.19 -> 7.33 ms` (`-4.86`), `convert` `15.46 -> 8.85 ms` (`-6.62`), `write` `11.11 -> 9.80 ms` (`-1.31`).
- **`buster_self` (`28.64 -> 23.74 ms`, `-4.90 ms`):** `resolve` `1.64 -> 1.14 ms` (`-0.50`), `convert` `11.29 -> 8.79 ms` (`-2.50`, `convert.unwind 1.03 -> 0.53 ms`), `write` `15.59 -> 13.36 ms` (`-2.23`, `write.chunks 13.77 -> 11.88 ms`).
- **`synthcpp_o` (`15.09 -> 11.30 ms`, `-3.79 ms`):** `resolve` `7.20 -> 6.04 ms` (`-1.16`), `convert` `6.03 -> 3.40 ms` (`-2.63`), `write` `1.67 -> 1.57 ms`. (`cur` `1t -> mt`: `resolve 3.98x`, `resolve.resolve 5.38x`, `write.dynamic 5.26x`.)
- **`synthcpp_g` (`68.58 -> 56.58 ms`, `-12.00 ms`):** `resolve` `7.20 -> 5.37 ms` (`-1.83`), `convert` `27.80 -> 23.45 ms` (`-4.34`, `convert.debug 23.23 -> 17.61 ms`), `write` `33.34 -> 27.99 ms` (`-5.35`, `write.chunks 32.11 -> 27.41 ms`).

### Remaining Physical Ceilings (`results/perf/*.cur.mt.{stat,symbols}.txt`)

- `mwaitx` (`lane_wait`) registers as busy `user` CPU time on Linux (`~7.4 * wall`), tying CPU amplification to `~7.4 / wall_speedup`.
- **`synthcpp_g` (`58–59 ms`, `3.20–3.23x`):** `write.chunks` (`27.4 ms`, ~540 MB output) + `convert.debug` (`17.6–21.1 ms`, scanning 306 MB `.debug_str` + 6.04M debug relocations) saturate single-CCD Ryzen 7 9700X GMI3 memory bandwidth.
- **`buster_self` (`23.9–24.6 ms`, `2.41–2.45x`):** `convert.sections` (`2.49–2.71 ms`, `1.15x`) processes one 84.8 MB object (`native.o`, 7,731 sections, 72K symbols) in a single per-object work item.
- **`synth_o` (`18.7 ms`, `2.88x`):** `minflt ~39K` anonymous 4 KB pages (needed under THP `[always]` to avoid 2 MB compaction stalls) + ~1.1 ms process startup/`exit_group`.

## Verification Receipts

- **Call graph & self-syntax (`results/tests/callgraph-selfcheck.log`):** `./build.sh check-call-graph --config Release` reported `47 translation units, 54523 functions, 357748 calls between them, 0 cycles, 7 allowed, 0 split variables`; self `-fsyntax-only -Wall -Werror` exited 0 on both `src/buster/compiler/main.c` and `src/buster/compiler/buster_ld.c`.
- **11/11 Release test suites (`results/tests/{unit-suites-1,foreign-suites}.log`):** `test-lanes`, `test-link` (`81` programs, `14407` round trips), `test-object-writer --cross-check`, `test-import --cross-check`, `test-bind --cross-check`, `test-executable` (`396` programs, `46117` chunk hashes, `3201` patch kernels), `test-inflate`, `test-dynamic --cross-check`, `test-static --cross-check`, `test-foreign --cross-check`, and `test-foreign-corpus` (`364` checks) all exited `0` with `0` failures.
- **40/40 Byte identity & `buster-ldc` fallback (`results/tests/identity-40.log`):** `ALL_IDENTICAL (40/40)` across all 10 workloads × `{1t, mt}` × `{compiler, buster-ld-cur}` vs `compiler-base` and `buster-ld-main`, plus `FALLBACK_IDENTICAL` (`81eb12a323cbd454c01d60b4bd085a7863b7ff9489b41ac742c2e4bfcebd9476`) for `buster-ldc-cur` sibling fallback.
- **Wave 6 Daemon regression suite (`results/tests/daemon-verify.log`):** `DAEMON_VERIFY_ALL_PASS` (`C PIE O2`/`O2g`, `C++ PIE -O2 -g`, `edit1-grow --incremental`, edge cases, `--stop`, and `10/10` corpus `edit1-exact` SHA-256 byte-identity at `0.28–3.85 ms`).
- **Sanitizers (`results/sanitize/`):** Both `BUSTER_SANITIZER=address` (ASan+UBSan+LSan) and `BUSTER_SANITIZER=thread` (TSan) built cleanly (`compiler` and `buster-ld`) and passed `test-link`, `test-executable`, `test-foreign --cross-check`, `synth_g.mt` (`226610e1268c6d2352058ac4b2787388f48f7e2ffff4d276b5d0ae46dfa140e4`), and `buster_self.mt` (`0a8d9ba90d5a5b36fc80df9dd818e82098c99e4de6a39478fff4552bad2e540c`) with zero sanitizer diagnostics. (An earlier diagnostic run of `test-lanes` under ASan failed solely on untouched `lane_test_exit_executable()`'s `< 128` RDTSC tick threshold due to ASan instrumentation overhead taking `570` ticks on huge-page-collapsed reads; `test-lanes` passed cleanly in Release and matches Wave 5/6's sanitizer test scope.)
