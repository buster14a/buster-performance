# Wavefront Direct `ftruncate` + `mmap(MAP_SHARED)` ELF Emission (#5105) — 9700X Measurements

- **Host:** `benchpress` (AMD Ryzen 7 9700X, CPU 2, SMT sibling offline, pinned under `exclusive.sh`, Linux 6.18.50, `transparent_hugepage/enabled=[always]`, `shmem_enabled=[never]`)
- **Toolchain:** staged `clang` 23.1.4 (`-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`)
- **Baseline:** `origin/main` at `932f87e4` (wavefront C sources identical at `79a3af0e`)
- **Verification:**
  - `wf_gates`: **9/9 PASS** in `40.69 s` (`final_wf_gates.txt`), including ASan+UBSan + `BUSTER_WF_CHECK_LABELS=1` across `--test`, SQLite14, Lua 33u, RAD `raddbg_main.c`, musl 1,336u, and c-testsuite 220u.
  - Bit-identical `.o` across every tested corpus (`sqlite3.c`, `shell.c`, `raddbg_main.c`, `radbin_main.c`, `lnk.c`, `lua_batch` 33u, `musl_batch` 1,336u, `syn_tables_init.c`) and `--wf-pipe`.
  - Edge cases (`edge_cases.txt`): fresh tmpfs, same-size overwrite tmpfs, `70 KiB` non-page-aligned file growing to `2.19 MiB` and `11.03 MiB`, `20 MiB` pre-existing file shrinking to `2.19 MiB` and `11.03 MiB`, `--wf-pipe`, fresh and overwrite `btrfs`, `/dev/null`, `-o -`, FIFO, and compile-failure `unlink`.

## Binary SHA-256 Hashes

- `base/buster-wf-cc-p0`: `3514857a6a783daf818af986d00b018bd4800643238f3dc58797c305ff1f823f`
- `base/buster-wf-cc-p1040`: `e9808c66694a12429f5e48362ba617cbf89a9c2987d18f6a23ce841c6ddaad45`
- `base/buster-wf-cc-p2096`: `ff2c60eda43ac764429325fb0f2abba97e63194540a014e668af44ed1b2a3572`
- `head/buster-wf-cc-p0`: `fdea332eb781d3cb98d1c4f0733d7a02e99a8816915b3cfa3a4df5d17b760912`
- `head/buster-wf-cc-p1040`: `a38a082486117f9eff30e6f3cf0ebfa7335d3c32682753e366e60392e1378cf2`
- `head/buster-wf-cc-p2096`: `416ad14a80b6b41cc7d3ecf067996ad38c55bf7c1a361334e3909762583ffcd5`

## 3-Placement Paired Cold `buster-wf-cc` (`wf_bench`, overwrite `/dev/shm`)

All 7 wavefront corpora (plus `syn_tables_init.c` dense initializer control) across 3 code placements (`p0`, `p1040`, `p2096`), interleaved round-by-round in fresh processes with separate output paths (`final_paired_single.txt`, `final_paired_batch_and_extra.txt`):

| Corpus | Rounds | `p0` ratio (Q1..Q3) | `p1040` ratio (Q1..Q3) | `p2096` ratio (Q1..Q3) | 3-pl Median (`base -> head`) | Median Ratio Delta | Mean Ratio Delta |
| --- | ---: | --- | --- | --- | --- | ---: | ---: |
| `raddbg_main.c` (`11.03 MB` `.o`) | 7 | `0.9773` (`0.9716..0.9880`) | `0.9835` (`0.9706..0.9911`) | `0.9778` (`0.9745..0.9832`) | `38.673 ms -> 37.796 ms` (`-0.877 ms`) | **-2.22%** | **-2.05%** |
| `lnk.c` (`3.51 MB` `.o`) | 11 | `0.9842` (`0.9761..0.9966`) | `0.9947` (`0.9816..1.0005`) | `0.9783` (`0.9747..0.9899`) | `15.014 ms -> 14.940 ms` (`-0.074 ms`) | **-1.58%** | **-1.43%** |
| `sqlite3.c` (`2.19 MB` `.o`) | 25 | `0.9831` (`0.9771..0.9972`) | `0.9915` (`0.9820..0.9977`) | `0.9843` (`0.9809..0.9994`) | `9.311 ms -> 9.221 ms` (`-0.090 ms`) | **-1.57%** | **-1.37%** |
| `shell.c` (`0.77 MB` `.o`) | 15 | `0.9836` (`0.9785..1.0103`) | `0.9873` (`0.9727..1.0083`) | `0.9885` (`0.9784..1.0054`) | `3.597 ms -> 3.564 ms` (`-0.033 ms`) | **-1.27%** | **-1.35%** |
| `radbin_main.c` (`2.67 MB` `.o`) | 11 | `0.9888` (`0.9753..0.9973`) | `0.9950` (`0.9824..1.0010`) | `0.9859` (`0.9726..0.9883`) | `12.599 ms -> 12.502 ms` (`-0.097 ms`) | **-1.12%** | **-1.01%** |
| `musl_batch` (1,336u, slab fallback) | 7 | `0.9960` (`0.9891..1.0041`) | `1.0014` (`0.9954..1.0075`) | `0.9953` (`0.9931..1.0037`) | `28.682 ms -> 28.645 ms` (`-0.037 ms`) | **-0.40%** | **-0.24%** |
| `lua_batch` (33u, slab fallback) | 11 | `0.9997` (`0.9923..1.0038`) | `1.0169` (`1.0136..1.0188`) | `0.9919` (`0.9888..1.0040`) | `9.956 ms -> 9.945 ms` (`-0.011 ms`) | **-0.03%** | **+0.28%** |
| `syn_tables_init.c` (dense fallback) | 11 | `1.0087` (`0.9959..1.0236`) | `1.0067` (`0.9886..1.0118`) | `1.0087` (`0.9968..1.0184`) | `1.758 ms -> 1.777 ms` (`+0.019 ms`) | `+0.87%` | `+0.80%` |

Every single-TU placement-corpus pair (`15/15`) beats `base`. Batch mode (`lua_batch`, `musl_batch`) and dense-initializer inputs (`syn_tables_init.c`) intentionally skip `MAP_SHARED` and keep the warm anonymous slab + `writev` path.

## Fresh `/dev/shm` and `btrfs` (`/home`) Paired Checks (`p0`)

Paired cold `buster-wf-cc-p0` runs with `unlink()` outside the timed spawn window for fresh cases (`final_paired_batch_and_extra.txt`):

| Target & Filesystem | Rounds | `base` med (faults, RSS) | `head` med (faults, RSS) | Per-round ratio (Q1..Q3) |
| --- | ---: | --- | --- | --- |
| `sqlite3.c` fresh `/dev/shm` (fallback) | 15 | `9.488 ms` (`886`, `21,552 KB`) | `9.492 ms` (`887`, `21,536 KB`) | `0.9917` (`0.9820..1.0154`) |
| `shell.c` fresh `/dev/shm` (fallback) | 15 | `3.622 ms` (`656`, `13,760 KB`) | `3.631 ms` (`658`, `13,752 KB`) | `1.0001` (`0.9881..1.0150`) |
| `raddbg_main.c` fresh `/dev/shm` (mapped) | 7 | `39.380 ms` (`4,485`, `69,372 KB`) | `39.137 ms` (`7,174`, `67,796 KB`) | `0.9947` (`0.9846..1.0044`) |
| `radbin_main.c` fresh `/dev/shm` (mapped) | 11 | `12.877 ms` (`1,659`, `27,072 KB`) | `13.004 ms` (`2,316`, `25,432 KB`) | `1.0052` (`0.9765..1.0196`) |
| `lnk.c` fresh `/dev/shm` (mapped) | 11 | `15.472 ms` (`1,778`, `27,968 KB`) | `15.429 ms` (`2,639`, `27,336 KB`) | `1.0001` (`0.9754..1.0165`) |
| `sqlite3.c` fresh `btrfs` (`fstatfs` fallback) | 11 | `9.631 ms` (`886`, `21,544 KB`) | `9.623 ms` (`885`, `21,528 KB`) | `0.9984` (`0.9818..1.0188`) |
| `sqlite3.c` overwrite `btrfs` (`fstatfs` fallback) | 11 | `9.548 ms` (`886`, `21,540 KB`) | `9.521 ms` (`888`, `21,536 KB`) | `0.9973` (`0.9926..1.0087`) |
| `raddbg_main.c` fresh `btrfs` (`fstatfs` fallback) | 5 | `39.957 ms` (`4,485`, `69,384 KB`) | `40.014 ms` (`4,485`, `69,376 KB`) | `0.9986` (`0.9925..1.0085`) |
| `raddbg_main.c` overwrite `btrfs` (`fstatfs` fallback) | 5 | `39.707 ms` (`4,487`, `69,376 KB`) | `39.735 ms` (`4,487`, `69,372 KB`) | `1.0019` (`1.0007..1.0024`) |

## Hardware Counters (`final_hw_counters.txt`, `final_perf_stages.txt`)

- **`raddbg_main.c` cold `buster-wf-cc-p0` (overwrite `/dev/shm`):**
  - `wf_bench --perf-reps 3`: `cyc_k` **`30.37 M -> 24.16 M` (`-6.21 M`, `-20.4%`)**, RSS **`69,372 -> 67,796 KB` (`-1,576 KB`)**.
  - Direct `perf stat -r 5`: `cycles:k` **`30.333 M -> 23.852 M` (`-6.481 M`, `-21.4%`)**, `cycles:u` `180.203 M -> 181.071 M` (`+0.868 M` from `+4,061` `dTLB-load-misses:u` on 4 KiB tmpfs vs 2 MiB anon THP), `page-faults` **`4,102 -> 4,096` (`-6`)** (batched `MAP_POPULATE` `filemap_map_pages` installs all 11.03 MiB PTEs with zero added faults), elapsed `38.943 -> 38.018 ms` (`-0.925 ms`).
- **`sqlite3.c` cold `buster-wf-cc-p0` (overwrite `/dev/shm`):**
  - `wf_bench --perf-reps 5`: `cyc_k` **`4.27 M -> 3.65 M` (`-0.62 M`, `-14.5%`)**, `cyc_u` `46.57 M -> 46.49 M`, RSS `21,540 -> 21,408 KB`.
  - Direct `perf stat -r 7`: `cycles:k` **`4.448 M -> 3.617 M` (`-0.832 M`, `-18.7%`)**, `page-faults` **`504 -> 480` (`-24`)**, `dTLB-load-misses:u` `7,563 -> 8,063` (`+500`), elapsed `9.491 -> 9.297 ms` (`-0.194 ms`).
- **`lnk.c` cold `buster-wf-cc-p0` (overwrite `/dev/shm`):**
  - `wf_bench --perf-reps 3`: `cyc_k` **`12.08 M -> 10.07 M` (`-2.01 M`, `-16.6%`)**, RSS `27,972 -> 27,200 KB` (`-772 KB`).
- **Warm `--perf-stages` (`buster-wf`, unmapped warm-slab path):**
  - `sqlite3.c` (`5` reps): `8.502 ms/iter`, `ELF_WRITE` `0.215 M` cyc — zero regression.
  - `raddbg_main.c` (`3` reps): `32.428 -> 32.087 ms/iter`, `ELF_WRITE` `1.307 -> 1.269 M` cyc — zero regression.

## Refuted Directions Measured During Investigation

1. **Step 1 (`mmap` inside `wf_build_elf` only, copying `.text` from anonymous slab):** Regressed `sqlite3.c` (`+0.80%`), `raddbg_main.c` (`+1.37%`), `lua_batch` (`+0.33%`), and `musl_batch` (`+1.02%`) because it paid both anonymous THP allocation and tmpfs 4 KiB PTE setup/faults.
2. **Opening with `O_TRUNC`:** Regressed `sqlite3.c` `+2.06%` and `raddbg_main.c` `+3.09%` by destroying existing tmpfs pages and forcing fresh 4 KiB page allocation + zeroing.
3. **Demand 4 KiB faults (omitting `MAP_POPULATE` / `MADV_POPULATE_WRITE`):** Flat on `sqlite3.c` (`1.0012`) and only `-0.36%` on `raddbg_main.c`; `MAP_SHARED | MAP_FIXED | MAP_POPULATE` on existing tmpfs uses Linux's batched `filemap_map_pages()` (`+11` faults for `2.19 MiB` and `+30` faults for `11.03 MiB`, `34%` faster than `MADV_POPULATE_WRITE` in isolated I/O microbenchmarks).
4. **Explicit `munmap()` before `_exit(0)` in `buster-wf-cc`:** Regressed `raddbg_main.c` `+0.82%` (`38.48 vs 38.28 ms`) compared to keeping the mapping alive for kernel exit teardown (`close(fd)` only).
5. **Direct `MAP_SHARED` on `btrfs` (`/home`):** Per-page `btrfs_page_mkwrite()` extent locking regressed `sqlite3.c` `+5.0%` fresh (`9.530 -> 10.023 ms`) and `+29%` on existing-file I/O microbenchmarks. Gating on `fstatfs().f_type == TMPFS_MAGIC` eliminates the regression.
6. **Direct `MAP_SHARED` on fresh non-unity `tmpfs` (`sqlite3.c`, `shell.c`) and dense `.data`:** On fresh `tmpfs`, `write()` elides `clear_page_erms()` inside `shmem_write_begin()` for full-page writes whereas `MAP_SHARED` must zero every 4 KiB page (`+0.31%` on fresh `sqlite3.c`, `+0.64%` on fresh `shell.c`); on `dense_hex` (`.text == 0`), `writev` beat `MAP_SHARED + memcpy` by `3.77%`. Keeping `allow_fresh = is_unity` and skipping dense initializers preserves wins on unity builds (`-0.53%` fresh `raddbg_main.c`) with zero regression elsewhere.
7. **Why #5105's standalone `cold_io_mmap.c` reported `-0.416 ms` on fresh `sqlite3.c`:** `cold_io_mmap.c` compared against an unfaulted 4 KiB `.bss` array with `O_TRUNC` (paying 531 faults inside `copy_from_user` plus tmpfs teardown), whereas `buster-wf-cc` already had 2 MiB `MADV_HUGEPAGE` on `elf_out`, in-place `.text` at `elf_out + 64`, and no `O_TRUNC`.

## Files

- `final_wf_gates.txt`: 9/9 `wf_gates` run log
- `edge_cases.txt`: edge-case verification receipt (fresh, overwrite, grow, shrink, `--wf-pipe`, btrfs, `/dev/null`, `-o -`, FIFO, unlink on failure)
- `final_paired_single.txt`: 3-placement paired cold `wf_bench` across `sqlite3.c`, `shell.c`, `raddbg_main.c`, `radbin_main.c`, `lnk.c`
- `final_paired_batch_and_extra.txt`: 3-placement paired cold `wf_bench` across `lua_batch`, `musl_batch`, `syn_tables_init.c`, plus fresh `/dev/shm` and fresh/overwrite `btrfs` paired checks
- `final_hw_counters.txt`: `wf_bench --perf-reps` and direct `perf stat` user/kernel cycles, faults, and dTLB counters
- `final_perf_stages.txt`: non-multiplexed warm `--perf-stages` (`base` vs `head`) on `sqlite3.c` and `raddbg_main.c`
- `nm_{base,head}_p{0,1040,2096}.txt`: hot-symbol `nm` maps for all 6 benchmarked binaries
