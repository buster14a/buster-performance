# link-foreign Wave 5 Summary (#4273)

## What Wave 5 changed

Wave 5 targeted `.eh_frame` unwind discovery, pruning, relocation counting/scanning, and relocation reference checks across `foreign.c`, `foreign_link.c`, `foreign_unwind.c`, `foreign_unwind_link.c`, and `import.c`:

1. **Direct O(1) `.eh_frame` -> `.rela.eh_frame` lookup (`foreign.c`, `foreign_unwind_link.c`):**
   - Added `eh_frame_section` and `eh_frame_rela_section` to `ForeignObject`. `foreign_headers_vector` records unique `.eh_frame` section indices (`UINT32_MAX` fallback if multiple or exact path), and `foreign_check_tables` populates `eh_frame_rela_section` when `target == object->eh_frame_section`.
   - `foreign_link_object_unwind` jumps straight to `input->eh_frame_rela_section` instead of scanning all relocation sections per object.
2. **Unwind reference scan fast skip + unmasked AVX-512 batch & scalar tail (`import.c`, `foreign_link.c`, `foreign_unwind_link.c`):**
   - Added `import_load_records3_word1` and `import_load_records3_words12` (`__attribute__((unused))` for units importing `import.c` standalone) to extract only `r_info` (or `r_info` + `r_addend`) from 8× `Elf64_Rela` records without permuting `r_offset`.
   - `foreign_link_finish_unwind` tracks `unwind_has_changed`, `unwind_has_global_changed`, and per-object `unwind_changed_symbol[id]`.
   - `foreign_link_unwind_references` returns immediately when no `.eh_frame` changed size or when an object has `0` surviving symbols referencing a resized `.eh_frame`; when `only_local` identifies the single such local symbol, scans full 8-entry batches unmasked with `import_load_records3_words12` plus a tight `0..7` scalar tail checking `relocation.r_addend != 0 && type != R_X86_64_NONE && ELF64_R_SYM(relocation.r_info) == only_local`.
3. **`foreign_link_count_rela_bytes` word-1 loader (`foreign_link.c`):**
   - Uses `import_load_records3_word1` instead of full 3-word `import_load_records3` when counting non-`R_X86_64_NONE` relocations.
4. **Unchanged `.eh_frame` `memcpy` fast path & `kept` guard (`foreign_unwind.c`):**
   - When `built.bytes.length == built.old_length && built.relocation_count == input->relocation_count`, copies `.eh_frame` bytes and relocation records directly via `(const char*)` alignment-safe `memcpy`.
   - Otherwise on the vector path, loads 8-byte `r_offset` rather than full `Elf64_Rela` when checking kept relocations and skips `import_load_records3` when `kept == 0`.

## Documented negative findings caught via regression gate

1. **Removing per-part `MADV_DONTNEED` after `executable_chunk_mapped` (`executable_impl.c`):**
   - Tested removing `madvise(mapped + page_begin, page_end - page_begin, MADV_DONTNEED)` from workers in `executable_chunks`. While `write.chunks` fell slightly (`0.3–0.7 ms`), deferring all dirty/mapped PTE teardown to the single-threaded epilogue `munmap` (`write.finish`) caused large MT regressions:
     - `synthcpp_g.mt`: `write.finish` jumped `0.125 -> 13.098 ms` (`write` `32.681 -> 45.217 ms`), and `wave5-fresh` jumped `72.733 -> 98.336 ms` (`+35.2%`).
     - `buster_self.mt`: `write.finish` jumped `0.127 -> 5.586 ms` (`write` `15.151 -> 20.572 ms`).
     - `synth_g.mt`: `write.finish` jumped `0.095 -> 3.261 ms`.
     - `synth_o.mt`: `write.finish` jumped `0.080 -> 1.019 ms`.
   - Reverted cleanly; `write.finish` immediately returned to `0.121–0.143 ms` (`synthcpp_g.mt`) and `0.120–0.132 ms` (`buster_self.mt`), and `wave5-fresh` `synthcpp_g.mt` returned to `70.750 ms` (`wave5`) / `70.772 ms` (`buster_ld`).
2. **Batching `import_vector_groups` (`import.c`) and sequential `Elf64_Shdr` prefetches (`foreign.c`, `foreign_link_lanes.c`):**
   - Stack-buffered 3-stage COMDAT group batching and `_mm_prefetch(..., r + 4)` inside sequential section loops regressed `resolve.headers` (`+0.12 ms`) and `convert.relocations` (`+0.20 ms`) on C++ workloads. Both reverted.
3. **2-byte aligned `ar` archive members (`libc.a`) under UBSan (`-fsanitize=alignment`):**
   - `foreign_unwind.c` lines 623 (`memcpy(..., input->relocations, ...)`) and 664 (`(const char*)(input->relocations + i)`) tripped UBSan alignment in `static_startup_*` and `hello_static` (`libc.a` members are 2-byte aligned). Fixed by casting `input->relocations` to `(const char*)` before `memcpy` and byte-offset arithmetic.

## Correctness, checks, and sanitizers

- **Call graph (`check-call-graph`):** `EXIT=0` (0 cycles).
- **`-Wall -Werror` self-check:** `main.c` and `buster_ld.c` both `EXIT=0`.
- **9 Release suites (`results/wave5-tests.log`, `results/wave5-final-verify.log`):** `test-link`, `test-import --cross-check`, `test-lanes`, `test-object-writer --cross-check`, `test-executable`, `test-dynamic --cross-check`, `test-static --cross-check`, `test-foreign --cross-check`, `test-foreign-corpus` — all `EXIT=0`.
- **40/40 byte-identity (`results/wave5-identity.log`):** `ALL_IDENTICAL (40/40)` on final post-fix binaries against `compiler-base`.
- **ASan+UBSan and TSan (`results/wave5-sanitize/`):**
  - Built both `compiler` and `buster-ld` cleanly under `BUSTER_SANITIZER=address` and `BUSTER_SANITIZER=thread`.
  - Passed `test-link`, `test-executable`, `test-foreign --cross-check` (`foreign command driver: 10573 checks, 0 failures`), and `synth_g.mt` under both ASan+UBSan and TSan `buster-ld` (SHA-256 `226610e1268c6d2352058ac4b2787388f48f7e2ffff4d276b5d0ae46dfa140e4`), with `ZERO_SANITIZER_DIAGNOSTICS`.

## End-to-end medians (ms, Ryzen 7 9700X)

### One lane, CPU 2 (`1t`)

| Input | bald | wild | mold | lld | base | wave3 | wave4 | wave5 | buster_ld | buster_ld vs wave4 | buster_ld vs fastest peer |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 2.314 | 1.701 | 2.691 | 6.472 | 0.630 | 0.543 | 0.486 | 0.480 | 0.470 | -3.3% (w5 -1.2%) | **3.62x** vs wild |
| hello, static | 5.225 | 4.636 | 6.525 | 10.44 | 1.719 | 1.530 | 1.330 | 1.340 | 1.377 | +3.5% (w5 +0.8%) | **3.37x** vs wild |
| SQLite `-O2` | 3.710 | 3.592 | 4.491 | 9.758 | 1.327 | 1.175 | 1.159 | 1.088 | 1.081 | -6.7% (w5 -6.1%) | **3.32x** vs wild |
| SQLite `-O2 -g` | 5.297 | 5.994 | 6.484 | 12.40 | 2.344 | 1.987 | 1.881 | 1.872 | 1.914 | +1.8% (w5 -0.5%) | **2.77x** vs bald |
| RAD Debugger unit, `-O0 -g` | 7.797 | 9.697 | 9.970 | 17.16 | 3.105 | 2.747 | 2.564 | 2.566 | 2.558 | -0.2% (w5 +0.1%) | **3.05x** vs bald |
| 512 C objects `-O2` | 87.01 | 133.3 | 96.50 | 103.6 | 59.13 | 53.71 | 52.66 | 52.28 | 51.97 | -1.3% (w5 -0.7%) | **1.67x** vs bald |
| 512 C objects `-O2 -g` | 126.8 | 233.3 | 146.6 | 166.2 | 95.54 | 89.68 | 82.09 | 81.66 | 80.99 | -1.3% (w5 -0.5%) | **1.57x** vs bald |
| buster's 45 objects, static `-g` | 103.7 | 186.6 | 146.6 | 193.4 | 69.07 | 67.84 | 59.04 | 58.17 | 57.70 | -2.3% (w5 -1.5%) | **1.80x** vs bald |
| 128 C++ objects `-O2` | 42.89 | 66.52 | 46.83 | 57.59 | 49.44 | 39.68 | 38.65 | 38.46 | 38.06 | -1.5% (w5 -0.5%) | **1.13x** vs bald |
| 128 C++ objects `-O2 -g` | 266.7 | 433.2 | 286.6 | 450.8 | 239.6 | 230.9 | 190.8 | 192.0 | 192.2 | +0.7% (w5 +0.6%) | **1.39x** vs bald |

### Default lanes (`mt`)

| Input | bald | wild | mold | lld | base | wave3 | wave4 | wave5 | buster_ld | buster_ld vs wave4 | buster_ld vs fastest peer |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 3.260 | 2.726 | 5.063 | 8.121 | 1.057 | 1.076 | 0.983 | 0.972 | 1.017 | +3.5% (w5 -1.1%) | **2.68x** vs wild |
| hello, static | 4.837 | 4.164 | 8.419 | 10.52 | 1.924 | 2.013 | 1.871 | 1.819 | 1.954 | +4.4% (w5 -2.8%) | **2.13x** vs wild |
| SQLite `-O2` | 4.006 | 3.756 | 7.262 | 9.577 | 1.728 | 1.630 | 1.590 | 1.615 | 1.526 | -4.0% (w5 +1.6%) | **2.46x** vs wild |
| SQLite `-O2 -g` | 4.873 | 4.770 | 8.303 | 9.992 | 2.545 | 2.361 | 2.326 | 2.272 | 2.252 | -3.2% (w5 -2.3%) | **2.12x** vs wild |
| RAD Debugger unit, `-O0 -g` | 7.373 | 6.824 | 10.91 | 12.84 | 3.158 | 2.780 | 2.756 | 2.805 | 2.692 | -2.3% (w5 +1.8%) | **2.53x** vs wild |
| 512 C objects `-O2` | 27.98 | 25.76 | 38.15 | 60.52 | 27.57 | 23.91 | 23.35 | 23.23 | 23.90 | +2.4% (w5 -0.5%) | **1.08x** vs wild |
| 512 C objects `-O2 -g` | 44.48 | 43.88 | 50.66 | 78.28 | 41.38 | 36.73 | 36.23 | 35.98 | 35.30 | -2.6% (w5 -0.7%) | **1.24x** vs wild |
| buster's 45 objects, static `-g` | 48.99 | 57.32 | 78.55 | 93.25 | 40.60 | 31.34 | 29.57 | 29.69 | 29.03 | -1.8% (w5 +0.4%) | **1.69x** vs bald |
| 128 C++ objects `-O2` | 14.05 | 14.56 | 23.05 | 38.95 | 20.70 | 15.88 | 15.56 | 15.28 | 14.99 | -3.7% (w5 -1.8%) | 1.07x slower vs bald |
| 128 C++ objects `-O2 -g` | 91.89 | 88.19 | 97.24 | 171.5 | 101.7 | 73.27 | 67.21 | 69.49 | 68.53 | +2.0% (w5 +3.4%) | **1.29x** vs wild |

### Fresh-output (`wave5-fresh`, unlinked prior to each run, n=15)

| Input | base | wave3 | wave4 | wave5 | buster_ld | buster_ld / base |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `synth_g.mt` | 51.540 | 38.748 | 36.711 | 36.738 | 39.277 | **-23.8%** (`wave5` -28.7%) |
| `synthcpp_g.mt` | 121.891 | 76.774 | 71.202 | 70.750 | 70.772 | **-41.9%** |

## `--time` phase highlights and `perf` hotspots (Wave 6 baseline)

- **Phase gains (`results/wave5-phases/summary.txt`):**
  - `buster_self.1t`: `69.499 -> 67.048 (wave5) / 66.295 ms (buster_ld)`, `convert` `29.411 -> 27.485 / 26.386 ms` (-3.0 ms).
  - `synthcpp_o.mt`: `13.583 -> 13.250 (wave5) / 12.188 ms (buster_ld)`, `convert` `5.006 -> 4.471 ms`.
  - `synthcpp_g.mt`: `resolve` `6.581 -> 5.472 ms`; `write.finish` `0.121–0.164 ms`.
- **Remaining `perf` hotspots (`results/wave5-perf/`, 0 `.perf.data*` retained):**
  - `hello_pie.1t` (`buster_ld`): kernel page faults / zeroing & VMA/file ops dominate (`clear_page_erms` 31.47%, `_find_first_bit` 9.15%, `executable_write` 8.93%, `foreign_link_build_end` 8.70%, `__pi_memset` 8.16%, `locks_remove_posix` 7.76%, `vma_prepare` 7.15%).
  - `synthcpp_o.1t` / `.mt` (`buster_ld`): `foreign_parse` 27.08% / 23.17%, `foreign_lane_main` 13.36% / 10.52%, `link_hash_batch_rows` 5.91% / 3.65%, `foreign_unwind_prune` 5.71% / 4.86%, `foreign_link_relocations_range` 5.37% / 5.61%.
  - `synthcpp_g.mt` / `buster_self.mt` (`buster_ld`): `__memmove_avx512_unaligned_erms` 34.05% / 30.70%, `executable_debug_chunk` 10.95% / 8.53%, `foreign_debug_strings_lanes` 11.72% / 3.19%, `foreign_debug_relocation_section` 4.98% / 2.52% (with `clear_page_erms` down to 0.93% / 1.19%).

This establishes the cold-link baseline before **Wave 6**: persistent resident `buster-ld` daemon + pre-parsed object/archive cache + true in-place incremental ELF/debug patching to clear the 10x peer-speedup goal.
