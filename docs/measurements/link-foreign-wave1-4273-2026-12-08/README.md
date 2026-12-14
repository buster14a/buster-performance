# link-foreign Wave 1 (zero-thread small links, multi-chunk SIMD hashing, vector COMDAT groups, zero-copy borrowed names, inline winner metadata), Ryzen 7 9700X, 8 December 2026

Measurements for Wave 1 of the `link-foreign` optimization series under
[buster#4273](https://github.com/buster14a/buster/issues/4273) on `benchpress`
(AMD Ryzen 7 9700X, 8 cores / 16 threads, Linux 6.18.50-2-lts), against
`main` (`8731bf63bb7a6d43cbe2727106a468a644eccd00`), using `linkbench` on
per-configuration output paths (`--own`) in `/dev/shm`.

Tested Release binaries (`./build.sh --config Release`):

- `compiler-base`: `51d062d91ee1e48f732f2fd7b82678f4a8509dd31be5c85ff2a7ec3f3deb8ee3`
- `compiler-wave1`: `5d8fd38c2ac1a55d18ac7e79ad7078c40f9e14b39bd422fa1e5559c56faa73b4`

## What Wave 1 changes

1. **Zero-thread small-link startup (1A)**: Without `--lanes`, `run_foreign_link`
   runs `foreign_open_first` up to `BUSTER_FOREIGN_DRIVER_LANE_BYTES` (3 MB)
   before starting `LaneSession`, skips `LaneSession` / worker thread creation
   on `< 3 MB` links, discovers dynamic interpreters inside
   `foreign_driver_link` concurrently with worker startup on multi-lane links,
   and preserves monotonic `--time` stage timestamps.
2. **Arbitrary-length 8-lane AVX-512 hashing + 128B inline name scan (1B-1)**:
   `link_hash_batch` / `link_hash_batch_rows` process all lengths in 64-byte
   SIMD chunks across 8 lanes without scalar `link_hash` fallback or out-of-bounds
   / zero-mask fault-suppression loads; `import_name_length` adds a second
   inline 64-byte AVX-512 NUL scan for `[64..127]` before `memchr`.
3. **Vector `SHT_GROUP` extraction & bitset validation (1B-2)**:
   `foreign_headers_vector` collects `group_headers`, `group_member_words`, and
   `shf_group_bits` in its 8-wide section scan; `import_vector_groups` validates
   COMDAT groups without re-scanning section headers and checks orphan
   `SHF_GROUP` sections 64 bytes (512 sections) at a time in AVX-512;
   `foreign_object_groups` batches COMDAT signature hashing via `link_hash_names`.
4. **Zero-copy borrowed global symbol names (1B-3)**: `foreign_symbols_vector`
   borrows NUL-terminated `.strtab` pointers directly into mapped input bytes
   (valid until `foreign_release`), `foreign_round_columns` NUL-copies
   `command->undefined`, `foreign_link_add_name` calls
   `link_add_name_borrowed_hashed`, and `foreign_link_names_lanes` drops
   global name byte copying and `Arena slice` pushing.
5. **Inline winner metadata on `ForeignNames` (1B-4)**: `foreign_winners`
   publishes `winner_{object,section,value,size,info,other}` directly from
   `ForeignWinner` / `ForeignRound.symbols`, eliminating binary searches
   (`foreign_symbol_object`, `foreign_symbol_round`) and random `Elf64_Sym`
   re-reads (`import_symbol`) from `foreign_link_decide_name`.

## Whole-process timing (`results/wave1-own`, `summary.md`)

Median wall milliseconds over 31 rounds (`hello`, `SQLite`, `raddbg`; 5 warmups,
10 ms pause), 21 rounds (`512 C`, `buster_self`, `C++ -O2`; 3 warmups, 20 ms
pause), and 15 rounds (`C++ -O2 -g`; 2 warmups, 50 ms pause). Every link
succeeded (`0` failures), and every `wave1` binary output across all 20
input/mode combinations matched `base` bit-for-bit (`sha256sum`).

### One lane, CPU 2

| Input | base | wave1 | wave1 / base | fastest other |
| --- | ---: | ---: | ---: | --- |
| hello, PIE | 0.607 | 0.538 | -11.3% | wild 1.626 |
| hello, static | 1.806 | 1.536 | -15.0% | wild 4.596 |
| SQLite `-O2` | 1.342 | 1.240 | -7.6% | wild 3.554 |
| SQLite `-O2 -g` | 2.329 | 2.129 | -8.6% | bald 5.412 |
| RAD Debugger unit, `-O0 -g` | 3.081 | 2.845 | -7.7% | bald 7.907 |
| 512 C objects `-O2` | 59.26 | 54.98 | -7.2% | bald 87.37 |
| 512 C objects `-O2 -g` | 95.73 | 91.11 | -4.8% | bald 125.9 |
| buster's 45 objects, static `-g` | 69.43 | 68.88 | -0.8% | bald 105.1 |
| 128 C++ objects `-O2` | 49.48 | 44.41 | -10.2% | bald 42.67 |
| 128 C++ objects `-O2 -g` | 239.7 | 234.0 | -2.4% | bald 268.3 |

### Default lanes

| Input | base | wave1 | wave1 / base | fastest other |
| --- | ---: | ---: | ---: | --- |
| hello, PIE | 1.002 | 0.993 | -0.9% | wild 2.807 |
| hello, static | 2.121 | 2.019 | -4.8% | wild 4.015 |
| SQLite `-O2` | 1.793 | 1.738 | -3.1% | wild 3.696 |
| SQLite `-O2 -g` | 2.524 | 2.477 | -1.9% | wild 4.702 |
| RAD Debugger unit, `-O0 -g` | 3.059 | 2.933 | -4.1% | wild 6.779 |
| 512 C objects `-O2` | 27.22 | 26.20 | -3.7% | wild 25.67 |
| 512 C objects `-O2 -g` | 41.40 | 39.28 | -5.1% | bald 40.66 |
| buster's 45 objects, static `-g` | 40.46 | 39.64 | -2.0% | bald 49.05 |
| 128 C++ objects `-O2` | 21.07 | 18.91 | -10.3% | bald 14.07 |
| 128 C++ objects `-O2 -g` | 84.74 | 80.58 | -4.9% | wild 86.82 |

## Phase breakdowns (`results/wave1-phases`, `link-foreign --time`)

Medians of 5 runs after warmup (`ms`):

- `hello_pie` default lanes: total `0.452 -> 0.267 ms` (`-40.9%`, `lanes` `0.023 session 8 of 8 -> 0.000 session 1 of 1`, `resolve` `0.297 -> 0.137 ms`); 1 lane `0.233 -> 0.194 ms`.
- `synth_o.1t`: `convert` `24.383 -> 15.190 ms` (`convert.names` `12.600 -> 3.614 ms`, `resolve` `24.096 -> 27.713 ms`, total `58.596 -> 54.302 ms`); `synth_o.mt`: `convert` `9.887 -> 7.465 ms` (total `26.991 -> 25.792 ms`).
- `synth_g.1t`: `convert` `41.419 -> 32.575 ms` (total `98.100 -> 94.358 ms`); `synth_g.mt`: `convert` `14.770 -> 13.340 ms` (total `42.661 -> 39.802 ms`).
- `synthcpp_o.1t`: `resolve` `28.101 -> 23.848 ms` (`symbols` `15.479 -> 12.361 ms`, `resolve` `5.513 -> 4.099 ms`), `convert.names` `0.830 -> 0.244 ms` (`48.325 -> 43.698 ms`).
- `synthcpp_o.mt`: `resolve` `9.483 -> 7.190 ms`, `convert` `8.954 -> 8.044 ms` (`20.769 -> 17.354 ms`).
- `synthcpp_g.mt`: `resolve` `9.952 -> 7.444 ms`, `write` `43.556 -> 41.097 ms` (`86.734 -> 83.256 ms`); `synthcpp_g.1t`: `resolve` `44.198 -> 39.106 ms` (`257.189 -> 248.897 ms`).

## `perf` hotspots remaining for Wave 2 (`results/wave1-perf`)

- `synthcpp_o.1t`: `foreign_parse` 19.88%, `foreign_lane_main` 13.29%, `import_vector_sections` 9.40%, `foreign_unwind_prune` 6.92%, `clear_page_erms` 6.04%, `foreign_link_relocations` 5.89%, `link_hash_batch_rows` 4.57%, `__memchr_evex512` 4.18%.
- `synthcpp_o.mt`: `clear_page_erms` 17.28%, `foreign_parse` 14.18%, `import_vector_sections` 9.57%, `foreign_lane_main` 8.89%, `osq_lock` 7.64%, `foreign_link_relocations` 5.97%, `foreign_unwind_prune` 4.16%.
- `synthcpp_g.mt`: `osq_lock` 22.22%, `executable_chunks` 13.79%, `foreign_debug_strings_merge` 13.48%, `rwsem_spin_on_owner` 6.58%, `foreign_debug_check_vector` 6.26%, `clear_page_erms` 5.85%.

## Checks

- `./build.sh --config Release`, `check-call-graph --config Release`, self-check `-Wall -Werror`: passed.
- `test-link` (0..300B hashes), `test-import --cross-check`, `test-lanes`, `test-object-writer --cross-check`, `test-executable`, `test-dynamic --cross-check`, `test-static --cross-check`, `test-foreign --cross-check`, `test-foreign-corpus` (364/364): passed.
- ASan+UBSan (`BUSTER_SANITIZER=address` Release, `results/wave1-sanitize/address.{build,test1,test2}.log`): build passed (194.6 s, `build exit 0`), `test-link` passed (`14407` round trips, `2762` hashes, `81` programs, `0` failed, `test exit 0`), `test-foreign --cross-check` passed (`0` failures and zero ASan/UBSan diagnostics across all suites including `35876` programs / `36567` GC marking / `30378` string merging / `10573` command driver / `6928` DWARF, `test exit 0`).
- TSan (`BUSTER_SANITIZER=thread` Release, `results/wave1-sanitize/thread.{build,test1,test2}.log`): build passed (85.1 s, `build exit 0`), `test-link` passed (`14407` round trips, `2762` hashes, `81` programs, `0` failed, `test exit 0`), `test-foreign --cross-check` passed (`0` failures and zero data-race diagnostics across all suites, `test exit 0`).
