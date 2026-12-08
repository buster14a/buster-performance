# link-foreign Wave 4 Summary (#4273)

## What Wave 4 changed

Wave 4 targeted the remaining cold-link startup, scalar `memchr`, and hardware `vpgather` / `.debug_*` hotspots identified in Wave 3's `perf` profiles while testing 8 vs 12 vs 16 lanes on the 9700X (concluding 8 physical-core lanes remain optimal across 4/5 MT benchmarks):

1. **Standalone thin linker binary (`buster_ld.c`, `CMakeLists.txt`):**
   - Hosts `foreign_driver` directly without mapping the full compiler (`text` `1,632,079` bytes vs `84,741,872` bytes on `compiler` = **51.9x smaller**, `.bss` `4.26 MB` vs `228.6 MB` = **53.7x smaller**, `3.9M` binary vs `wild` `6.8M` / `mold` `39M` / `bald` `94M`).
   - Calls `arena_limits_fix()`, `arena_page_policy(getenv("BUSTER_HUGE_PAGES"), true)`, `main_response_expand()`, `run_foreign_link()`, and `lane_exit_helper_start()`, accepting both direct linker flags and optional `link-foreign`.
2. **Direct `link-foreign` fast dispatch & THP `.bss` base pages (`main.c`):**
   - Moves `links` (`link-foreign`) check before `arena_static_base_pages()` (advising `.bss` base pages and skipping `main_baked_writable()`) and dispatches directly via `main_foreign_link_command()`.
3. **Eliminate `vpgather` stalls in `.debug_*` checking & patching (`executable_impl.c`, `foreign_debug.c`):**
   - `executable_debug_apply` (`executable_debug_chunk`): replaces `_mm512_mask_i64gather_epi64` on `part->meanings`, `patch->addresses`, and `strings->index` with uniform-meaning broadcast detection + sparse mask-skip scalar loads (`symbolized`, `addressed`, `inside`), unmasked 8-record loads (`count == 8`), two-stage `.debug_str` prefetches, and AVX-512 comparisons.
   - `foreign_debug_check_vector`: replaces `_mm512_mask_i64gather_epi64` on `section->meanings` with uniform-meaning broadcast + sparse scalar loads, and unmasked 8-record loads.
4. **Vector NUL scan, batch header guards, and Pass 3 prefetch distance (`import.c`, `foreign.c`, `foreign_debug_strings.c`):**
   - `import_string` replaces `memchr` (`__memchr_evex512`, 3.7-4.1% on `synthcpp_o`) with an inline 64-byte AVX-512 NUL scan.
   - `foreign_headers_vector` uses unmasked loads when `n == BUSTER_IMPORT_BATCH` and guards empty `symtab`/`shndx`/`rela`/`group` mask reductions.
   - `foreign_debug_strings_merge` increases Pass 3 `slot_places` prefetch lead from 16 to 32 entries.

## Correctness, checks, and sanitizers

- **Call graph (`check-call-graph`):** `EXIT=0` (0 cycles).
- **`-Wall -Werror` self-check:** `main.c` and `buster_ld.c` both `EXIT=0`, 0 diagnostics.
- **9 Release suites (`results/wave4-tests.log`):** `test-link`, `test-import --cross-check`, `test-lanes`, `test-object-writer --cross-check`, `test-executable`, `test-dynamic --cross-check`, `test-static --cross-check`, `test-foreign --cross-check`, `test-foreign-corpus` — all `EXIT=0`.
- **40/40 byte-identity (`results/wave4-identity.log`):** `ALL_IDENTICAL (40/40)` — all 20 `(workload x mode)` ELF outputs from both `compiler-wave4` and `buster-ld-wave4` match `compiler-base` (`8731bf63`) bit-for-bit.
- **ASan+UBSan and TSan (`results/wave4-sanitize/`):**
  - Built both `compiler` and `buster-ld` cleanly under `BUSTER_SANITIZER=address` and `BUSTER_SANITIZER=thread`.
  - Passed `test-link`, `test-executable`, `test-foreign --cross-check`, and `synth_g.mt` under both ASan+UBSan and TSan `buster-ld` (SHA-256 `226610e1268c6d2352058ac4b2787388f48f7e2ffff4d276b5d0ae46dfa140e4`), with zero sanitizer diagnostics.

## End-to-end medians (ms, Ryzen 7 9700X)

Every single one of the 20 `(workload x mode)` cells improved or beat `wave3` with zero regressions. `buster-ld-wave4` leads every peer linker (`bald`, `wild`, `mold`, `lld`) across 19 of 20 cells (within 6.0% of `bald` on `synthcpp_o` MT).

### One lane, CPU 2 (`1t`)

| Input | bald | wild | mold | lld | base | wave2 | wave3 | wave4 | buster_ld | buster_ld vs wave3 | buster_ld vs fastest peer |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 2.257 | 1.682 | 2.687 | 6.485 | 0.604 | 0.549 | 0.513 | 0.439 | 0.500 | -2.5% (`wave4` -14.4%) | **3.36x** (`3.83x` `wave4`) vs wild |
| hello, static | 5.226 | 4.703 | 6.609 | 10.43 | 1.629 | 1.495 | 1.430 | 1.378 | 1.309 | -8.5% | **3.59x** vs wild |
| SQLite `-O2` | 3.706 | 3.666 | 4.487 | 9.791 | 1.303 | 1.197 | 1.191 | 1.158 | 1.099 | -7.7% | **3.34x** vs wild |
| SQLite `-O2 -g` | 5.114 | 5.936 | 6.355 | 12.29 | 2.185 | 1.971 | 1.870 | 1.816 | 1.863 | -0.4% (`wave4` -2.9%) | **2.75x** vs bald |
| RAD Debugger unit, `-O0 -g` | 7.730 | 9.691 | 9.942 | 17.15 | 3.094 | 2.757 | 2.662 | 2.580 | 2.551 | -4.2% | **3.03x** vs bald |
| 512 C objects `-O2` | 87.54 | 136.6 | 96.45 | 104.1 | 58.77 | 54.30 | 52.66 | 52.30 | 52.15 | -1.0% | **1.68x** vs bald |
| 512 C objects `-O2 -g` | 123.3 | 233.3 | 146.6 | 166.2 | 95.83 | 90.84 | 89.36 | 81.81 | 81.09 | -9.3% | **1.52x** vs bald |
| buster's 45 objects, static `-g` | 104.9 | 186.6 | 146.6 | 195.8 | 69.61 | 68.46 | 68.59 | 60.23 | 60.24 | -12.2% | **1.74x** vs bald |
| 128 C++ objects `-O2` | 42.54 | 66.36 | 46.69 | 57.55 | 49.42 | 42.50 | 39.79 | 38.76 | 38.72 | -2.7% | **1.10x** vs bald |
| 128 C++ objects `-O2 -g` | 265.6 | 429.9 | 286.4 | 447.5 | 237.3 | 232.5 | 231.2 | 192.0 | 187.9 | -18.7% | **1.41x** vs bald |

### Default lanes (`mt`)

| Input | bald | wild | mold | lld | base | wave2 | wave3 | wave4 | buster_ld | buster_ld vs wave3 | buster_ld vs fastest peer |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 3.410 | 2.750 | 5.056 | 8.173 | 0.888 | 1.042 | 1.020 | 0.922 | 0.919 | -9.9% | **2.99x** vs wild |
| hello, static | 4.995 | 4.054 | 8.669 | 10.64 | 2.158 | 1.944 | 2.005 | 1.913 | 1.951 | -2.7% (`wave4` -4.6%) | **2.08x** vs wild |
| SQLite `-O2` | 4.106 | 3.607 | 7.243 | 9.556 | 1.745 | 1.673 | 1.631 | 1.619 | 1.589 | -2.6% | **2.27x** vs wild |
| SQLite `-O2 -g` | 4.961 | 4.794 | 8.331 | 10.19 | 2.345 | 2.317 | 2.339 | 2.333 | 2.277 | -2.7% | **2.11x** vs wild |
| RAD Debugger unit, `-O0 -g` | 7.272 | 6.776 | 10.76 | 13.00 | 3.155 | 2.957 | 2.857 | 2.784 | 2.751 | -3.7% | **2.46x** vs wild |
| 512 C objects `-O2` | 28.38 | 26.06 | 37.43 | 60.29 | 27.73 | 25.46 | 24.35 | 24.33 | 24.20 | -0.6% | **1.08x** vs wild |
| 512 C objects `-O2 -g` | 43.03 | 45.24 | 50.26 | 78.90 | 42.28 | 40.03 | 38.32 | 35.38 | 35.34 | -7.8% | **1.22x** vs bald |
| buster's 45 objects, static `-g` | 49.46 | 57.73 | 79.37 | 95.02 | 39.74 | 35.13 | 31.48 | 29.46 | 29.43 | -6.5% | **1.68x** vs bald |
| 128 C++ objects `-O2` | 14.56 | 15.11 | 23.08 | 38.52 | 21.08 | 17.22 | 15.67 | 15.65 | 15.43 | -1.5% | 1.06x slower vs bald |
| 128 C++ objects `-O2 -g` | 90.81 | 86.78 | 94.78 | 167.5 | 83.88 | 78.47 | 73.33 | 69.59 | 69.68 | -5.0% | **1.25x** vs wild |

### Fresh-output (`wave4-fresh`, unlinked prior to each run, n=15)

| Input | base | wave2 | wave3 | wave4 | buster_ld | buster_ld / base |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `synth_g.mt` | 47.099 | 44.178 | 36.644 | 35.388 | 35.400 | **-24.8%** |
| `synthcpp_g.mt` | 122.877 | 118.294 | 76.839 | 70.944 | 70.650 | **-42.5%** |

## `--time` phase highlights and `perf` hotspots (Wave 5 targets)

- **Debug gather elimination impact (`results/wave4-phases/summary.txt`):**
  - `synthcpp_g.1t`: `total` `246.909 -> 205.589 ms`; `convert.debug` `95.861 -> 76.822 ms` (-19.0 ms); `write.chunks` `97.649 -> 77.592 ms` (-20.1 ms).
  - `synth_g.1t`: `convert.debug` `15.316 -> 11.577 ms`; `write.chunks` `25.550 -> 21.926 ms`.
  - `buster_self.1t`: `convert.debug` `13.700 -> 8.867 ms`; `write.chunks` `38.001 -> 32.510 ms`.
  - `hello_pie.1t` internal time: `0.349 -> 0.222 (wave4) -> 0.191 ms (buster_ld)`.
- **Remaining `perf` hotspots (`results/wave4-perf/`, 0 `.perf.data*` left):**
  - `hello_pie.1t` (`buster_ld`): kernel page faults / zeroing dominate (`clear_page_erms` 25.25%, `find_vma_prev` 7.59%, `__filemap_get_folio` 7.20%, `mod_memcg_lruvec_state` 6.66%, `pte_offset_map_rw_nolock` 5.47% — >52% kernel), plus `__libc_close` 9.00%, `foreign_driver_write_lane` 8.90%, `foreign_link_build_start` 8.78%, `foreign_read_indices` 8.34%.
  - `synthcpp_o.mt` (`buster_ld`): `foreign_parse` 22.49%, `clear_page_erms` 14.86%, `foreign_lane_main` 11.73%, `foreign_link_relocations_range` 5.24%, `foreign_unwind_prune` 4.99%, `foreign_link_lane` 4.63%, `__memmove_avx512_unaligned_erms` 3.91%, `link_hash_batch_rows` 2.99%.
  - `synthcpp_g.mt` (`buster_ld`): `__memmove_avx512_unaligned_erms` 29.15%, `foreign_debug_strings_lanes` 12.66%, `executable_debug_chunk` 9.30% (down from ~17% in Wave 3), `clear_page_erms` 6.22%, `mod_memcg_lruvec_state` 5.35%, `foreign_parse` 4.09%, `foreign_debug_relocation_section` 4.01%, `set_pte_range` 3.97%.

This points directly to **Wave 5**: (1) a resident `buster-ld` daemon/worker pool reusing pre-warmed arenas, thread lanes, and pre-indexed system runtime/archive metadata across builds (eliminating per-process `clear_page_erms` / VMA faults / `runtime_discover` / libc+crt parse); (2) incremental / content-addressed object & debug caches for warm builds; and (3) algorithmic parallelization of `foreign_parse` (`import_object_groups`, `foreign_unwind_prune`) and non-temporal / parallel `.debug_*` chunk writing for cold links.
