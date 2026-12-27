# Wavefront DWARF 5 (`-g`) M0 Feasibility & Component Pricing (#6180)

- **Issue:** [buster14a/buster#6180](https://github.com/buster14a/buster/issues/6180) (design: `docs/wavefront-debug-info.md`)
- **Date:** 2026-12-27
- **Host:** `benchpress` — AMD Ryzen 7 9700X (Zen 5, single core pinned on CPU 2, SMT sibling offline, all runs under `exclusive.sh`)
- **Compiler baseline:** `buster14a/buster` at `4f3f37c27` (`Release`, `BUSTER_HOST_ARCH=znver5`, exact `src/buster/app/drivers.flags` with pinned Clang 23.1.4 `efdd1dbd089b`)
- **Tooling PR (`wf_bench --pair` M0 additions, zero engine code):** branch `agy/6180-wf-bench-pair` (`aba69b80faa5`, rebased on `5160460ab`)
- **Primary `sqlite3.c` command used across Holds 3B–5:** `-w -c sqlite3.c` (`9,507,037 B` source, `671,742` tokens, `294,016` mops, `1,601,800 B` plain `.o`, `51.17M` existing / `51.96M` new baseline cycles on CPU 2)

## 1. Executive Verdict & Owner Decision Required (STOP BEFORE M1)

**Verdict: STOP FOR OWNER DECISION (per M0 stop rule in `docs/wavefront-debug-info.md`).**

Full-quality lossless DWARF 5 (`-g`, matching Clang's sub-expression rows, columns, statement stops, variables, scopes, and types) **misses the `<= 8.0%` upper-95%-CI limit on cold single-threaded `sqlite3.c`**, confirming and sharpening the design document's own initial estimate (`8.1%` existing / `9.2%` new):

1. **M5 full-instruction `.eh_frame` (always-on plain-compile gate `<= 1%`): CLEAR PASS in BOTH states.**
   - Existing: `1.0030 [1.0006, 1.0053]` wall / `1.0029 [1.0005, 1.0053]` cycles (`+0.15M` cycles).
   - New: `1.0047 [1.0017, 1.0077]` wall / `1.0047 [1.0017, 1.0076]` cycles (`+0.24M` cycles).
   - Can proceed independently of `-g`'s 8% decision.
2. **Two-copy ordinary-path zero-regression invariant: PROVEN.**
   - `e2e-plain / cc-plain` = `1.0023 [0.9969, 1.0076]` wall / `1.0023 [0.9970, 1.0076]` cycles (covers `1.00`), 6/6 hot functions at exact identical addresses and sizes, byte-identical `sqlite3.o`.
   - **Critical M1 build rule discovered in Hold 4:** `cc_dbg.o`'s `.text.unlikely*` and `.rodata*` sections MUST be renamed into `.text.wf_dbg_*` / `.rodata.wf_dbg_*` before linking; otherwise GNU `ld` hoists `cc_dbg.o`'s `.text.unlikely` ahead of `cc_plain.o`'s hot sections, shifting `wf_lex_tile` by `+0xA4000` and regressing ordinary compiles by `+0.72%`.
3. **Full-quality lossless `-g` (`<= 8%` gate): MISSES `<= 1.08` upper 95% CI, especially on new objects.**
   - **Measured Hold 5 two-copy prototype (un-fused lexer, 1 MiB rolling newline window, branch-free `wf_encode_flush` & `entries`):**
     - `dbg-live` (`104.7K` rows, `+953 KB`): **`1.1241 [1.1221, 1.1261]`** existing (`+6.35M` cyc) / **`1.1326 [1.1315, 1.1337]`** new (`+6.89M` cyc).
     - `dbg-fold` (`112K` rows, plain-local-load folding of 161K, `+982 KB`): **`1.1234 [1.1108, 1.1362]`** existing / **`1.1360 [1.1332, 1.1388]`** new.
     - `dbg-161k` (`161.6K` rows, full Clang parity sensitivity, `+1,182 KB`): **`1.1433 [1.1374, 1.1492]`** existing (`+7.34M` cyc) / **`1.1525 [1.1484, 1.1566]`** new (`+7.93M` cyc).
   - **Measured isolated component sum (Hold 2B + Hold 3B, excluding always-on M5):**
     - Unfused (separate `nl_scan` & post-lex `pos` copy): **`+9.3%` existing / `+10.0%` new** at full 161.6K rows (`+8.5%` / `+9.0%` at 104.7K live rows).
     - Planned M1–M5 optimized (fusing `nl_mask` capture & direct `out_pos` writes into `wf_lex_tile_core`, full-file or non-thrashing `nl` lookup, 1-THP packing): **`+8.2%` (`+4.19M`) existing / `+8.9%` (`+4.61M`) new** at full 161.6K rows (`+7.3%` / `+7.8%` at 104.7K live rows — razor-thin `0.2%` margin on `new`, insufficient for `upper 95% CI <= 1.08` once C17 macro file switches and remaining sub-expression positions are included).
   - **Irreducible Zen 5 silicon floor (excluding M5):** **`+7.1%` existing / `+7.8%` new** at full 161.6K rows (`+6.3%` / `+6.8%` at 104.7K live rows).
4. **Compact lossless DWARF 5 compatibility, RAD 64 MiB limit & small-unit batches: ALL PASS.**
   - All 7 variants (including winning `line_m1_6` `(-1, 6)` + 1B SLEB + `ref2`/`ref4` + `u2` loclistx/rnglistx + inline strings + `> 2 MiB` `u4` pairs) pass `readelf`, `objdump`, `addr2line`, `gdb` 15.1, `lldb` 18.1.3, `llvm-dwarfdump` 23.1.4 `--verify`, `llvm-symbolizer`, `eu-addr2line`, `valgrind` 3.22, GNU `ld`, `ld.lld`, `buster-ld` (`--gc-sections`), and `radbin_exe --rdi` (with verified decoded symbol content).
   - `raddbg.o` peaks at **`9.05 MB`** (`14.1%` of the 64 MiB mapping cap).
   - `lua33` (`+2.2%` new / `+8.9%` existing), `musl1336` (`+8.3%` new / `+10.8%` existing, avoiding `+12.3 MB` header bloat via per-unit `used_files`), and single-TU small files (`strlen.c` `+6.2%`, `lvm.c` `+6.4%`, `vfprintf.c` `+8.5%`) pay zero hugepage penalty under `MADV_NOHUGEPAGE`.

### Owner Decision Options (Before M1)
- **Option A — Raise the `-g` budget to `<= 10%` existing / `<= 11%` new (or `<= 12%` both) and keep 100% lossless full-quality DWARF 5** using the empirically optimal architecture below (incl. fusing `out_pos` + `nl_mask` into `wf_lex_tile_core` in M1).
- **Option B — Adopt a quality trade to fit `<= 8%`:**
  - *B1 (design doc's first trade — fold plain-local loads):* removes `-31%` of 161K rows (`161.6K -> 112K`, `-168 KB`, identical statement marks/stops, loses columns on plain-local loads); saves `-0.45M` existing / `-0.55M` new, bringing planned fused cost to `~7.4%` existing / `~7.9%` new (still razor-thin against `upper 95% CI <= 1.08` on new).
  - *B2 (statement-level `-g` / `-gno-column-info` default, full columns under `-gcolumn-info`):* cuts rows from `161.6K` to `~56K` (`-65%`, `-240 KB` `.debug_line`) and eliminates `vtop_pos`/`otop_pos` expression-stack tracking in `wf_eval_expr` (`-0.6M` to `-0.8M` cyc), bringing planned fused cost to `~6.0%` existing / `~6.7%` new — clearing `upper 95% CI <= 1.08` comfortably in both states.
- **Option C — Land M5 full-instruction `.eh_frame` now independently** (already proven `<= 1%` in both states: `1.0030` existing / `1.0047` new) while deciding Option A vs Option B for M1–M4.

## 2. `wf_bench --pair` M0 Additions Verification (9700X, CPU 2)

Verified `wf_bench --pair` (`--out-state new|existing`, `--core-cycles`, 95% CIs) against `perf stat -a -C 2` on `benchpress` (raw logs in `logs/verify_*.txt`, `logs/h4_aa_*.txt`):

| State | `wf_bench` wall mean | `wf_bench` whole-core cycles | `perf stat -a -C 2` match | Identical-copy A/A (`plain-again / plain`, 8x15 symmetric 2-arm) |
| --- | ---: | ---: | ---: | --- |
| Existing `sqlite3.o` | `9.223 ms` | `51.150M` (`u=47.1M`, `k=3.9M`) | `< 0.1%` (`logs/verify_perf_existing.txt`) | `0.9995 [0.9916, 1.0074]` wall / `0.9996 [0.9917, 1.0074]` cycles (`logs/h4_aa_existing.txt`) |
| New `sqlite3.o` | `9.339 ms` | `51.799M` (`u=47.2M`, `k=4.6M`) | `< 0.1%` (`logs/verify_perf_new.txt`) | `1.0000 [0.9987, 1.0013]` wall / `1.0001 [0.9989, 1.0014]` cycles (`logs/h4_aa_new.txt`, half-width `0.13%`) |

Note: Symmetric 2-arm pairs (`--copies 8 --reps 15`) eliminate the asymmetric 4-arm ring-predecessor bias observed in multi-arm rings (where `plain` immediately following a heavy debug arm paid `+0.30M` kernel reclaim cost vs `plain-again`).

## 3. Real-Engine Censuses Across All 8 Corpora + Clang 23.1.4 Reference

Collected via instrumented wavefront engine (`scripts/apply_m0_census.py`, raw per-unit TSVs in `census/census_*.tsv`, summarized by `scripts/summarize_census.py`):

### 3A. Code, Positions, Line Rows & Statement Marks

| Corpus | Units | Src KB | Tokens | Mops | Insns | `.text` KB | Live rows | Folded rows (`-Δ%`) | `r1_line` | `r3_jmp` | `lazy_esc%` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | 1 | 9,284.2 | 671,742 | 294,016 | 261,670 | 1,076.6 | 102,466 | 96,777 (-5.6%) | 54,877 | 703 | 3.00% |
| `shell` | 1 | 1,154.9 | 163,998 | 83,058 | 74,660 | 316.5 | 25,664 | 24,655 (-3.9%) | 13,978 | 353 | 3.66% |
| `lua33` | 35 | 686.0 | 150,382 | 82,901 | 72,817 | 282.8 | 18,271 | 17,884 (-2.1%) | 12,754 | 103 | 5.23% |
| `musl1336` | 1,545 | 1,415.8 | 781,536 | 253,735 | 227,677 | 866.4 | 60,953 | 59,347 (-2.6%) | 29,448 | 344 | 4.74% |
| `ctest220` | 222 | 97.5 | 40,305 | 20,510 | 17,290 | 73.7 | 4,599 | 4,473 (-2.7%) | 2,898 | 14 | 7.60% |
| `raddbg` | 1 | 43.2* | 2,935,264 | 854,944 | 797,818 | 4,009.2 | 151,205 | 140,887 (-6.8%) | 78,915 | 2,768 | 0.42% |
| `radbin` | 1 | 2.5* | 613,629 | 176,478 | 162,030 | 812.6 | 41,014 | 38,308 (-6.6%) | 22,485 | 1,736 | 0.54% |
| `lnk` | 1 | 317.3* | 766,006 | 285,559 | 260,675 | 1,257.0 | 65,426 | 61,424 (-6.1%) | 36,942 | 1,182 | 0.59% |

*\*Unity root `.c` size; included headers carry the full token volume.*

**Clang 23.1.4 `-O0 -g` reference comparison (`logs/clang_ref_census.txt`):**

| Corpus | Clang plain KB | Clang `-g` KB | Clang debug Δ KB | Clang `.debug_line` KB | Clang `.debug_info` KB | Clang `.debug_str` KB | Clang dbg relocs | Clang rows | Clang `is_stmt` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | 1,433.6 | 2,845.2 | 1,411.6 | 551.8 | 349.7 | 125.9 | 14,155 | 155,349 | 55,191 |
| `shell` | 599.5 | 1,006.0 | 406.6 | 139.2 | 91.0 | 29.5 | 5,185 | 39,487 | 14,176 |
| `radbin` | 971.3 | 1,952.5 | 981.3 | 229.9 | 220.4 | 170.4 | 13,502 | 64,490 | 23,008 |
| `lnk` | 1,775.9 | 3,578.8 | 1,802.9 | 543.2 | 457.5 | 230.8 | 20,935 | 152,030 | 48,228 |
| `raddbg` | 6,706.2 | 10,169.4 | 3,463.2 | 875.4 | 804.4 | 533.9 | 45,932 | 243,032 | 81,599 |

Key findings:
- Statement marks match Clang closely (`sqlite3`: `55,581` vs Clang `55,191`; `raddbg`: `81,689` vs Clang `81,599`).
- Live census hooks captured `102,466` sub-expression rows on `sqlite3.c` vs Clang's `155,349` (design doc's `161,556`); Holds 4B/5 explicitly time **all three** row points (`dbg-live` `104.7K`, `dbg-fold` `112K`, and `dbg-161k` `161.6K`).
- Compact lossless DWARF 5 cuts debug relocations **33x–37x** vs Clang (`~380` vs `14,155` on `sqlite3`, `~1,375` vs `45,932` on `raddbg`).

### 3B. Functions, Variables, Types, Object Sizes, 64 MiB Limit & Hugepage Slack

| Corpus | Fns (`>2M`, realign, cpuid/cx16) | Params (reg/mem/stk) | Locals (reg/mem) | Scopes (non-empty) | Types `r4 -> r2` KB (`>64K`) | Plain MB | Dbg base -> compact MB (`-Δ%`) | Max unit MB (`<64 MiB`) | M5 `.eh_frame` KB |
| --- | --- | --- | --- | ---: | --- | ---: | --- | ---: | ---: |
| `sqlite3` | 2,544 (0, 0, 0/0) | 6,217 (5838/267/112) | 8,657 (2670/5987) | 2,125 | `86.6 -> 62.1` (0) | 1.56 | `1.08 -> 0.98` (-8.9%) | 2.45 | 24.6 (25.7 real) |
| `shell` | 546 (0, 0, 0/0) | 1,208 (1168/40/0) | 2,055 (728/1327) | 464 | `23.0 -> 17.0` (0) | 0.63 | `0.25 -> 0.23` (-10.0%) | 0.82 | 5.4 |
| `lua33` | 1,088 (0, 0, 0/0) | 2,423 (2350/68/5) | 2,486 (1183/1303) | 728 | `72.9 -> 57.1` (0) | 0.59 | `0.40 -> 0.34` (-14.9%) | 0.09 | 10.5 |
| `musl1336` | 2,934 (0, 0, 0/0) | 6,047 (5073/881/93) | 5,264 (2103/3161) | 387 | `222.0 -> 188.4` (0) | 3.58 | `3.31 -> 3.14` (-5.2%) | 0.15 | 26.3 |
| `ctest220` | 431 (0, 0, 0/0) | 186 (134/52/0) | 342 (203/139) | 21 | `9.1 -> 8.0` (0) | 0.46 | `0.40 -> 0.39` (-2.4%) | 0.07 | 2.6 |
| `raddbg` | 2,417 (**1,202**, 9, 0/0) | 5,341 (3602/1649/90) | 24,852 (4221/20631) | 10,165 | `236.9 -> 188.8` (**1**) | 7.56 | `2.01 -> 1.90` (-5.3%) | **9.05** | 22.7 |
| `radbin` | 572 (0, 8, 0/0) | 1,409 (1085/274/50) | 7,108 (909/6199) | 2,661 | `65.8 -> 52.8` (0) | 1.05 | `0.55 -> 0.49` (-11.1%) | 1.48 | 5.7 |
| `lnk` | 1,620 (0, 10, 2/2) | 4,334 (3244/975/115) | 11,019 (2127/8892) | 3,724 | `116.2 -> 91.6` (**1**) | 1.62 | `0.99 -> 0.93` (-5.6%) | 2.45 | 15.8 |

Architectural consequences proven by the 8-corpus census:
- **RAD 64 MiB mapping cap:** `raddbg.o` peaks at **`9.05 MB`** (`14.1%` of 64 MiB).
- **`DW_FORM_ref2` overflow:** `raddbg` (`188.8 KB`) and `lnk` (`91.6 KB`) exceed `64 KiB`, requiring a secondary `DW_FORM_ref4` abbrev table for type offsets `>= 65536`; all other corpora fit `< 64 KiB` (`sqlite3`: `62.1 KB`).
- **Inline strings vs `.debug_str_offsets` (`strx`):** Inline strings beat `strx` across all 8 corpora (`sqlite3`: `146.1 KB` / `0` relocs vs `230.0 KB` / `5,757` relocs).
- **Per-unit `.debug_line` file table in batches:** Emitting only `used_files` referenced by the current unit (not pooled `eng->vfs_count`) avoids `+12.3 MB` header-table bloat on `musl1336`.
- **Existing hugepage slack on `sqlite3.c`:** `dense_slab` uses `3,518 KB` of `4,096 KB` (`578 KB` already-faulted free slack) — holds `M0NlState` (`294 KB`), `lazy_tok_dpos` (`40 KB`), `lazy_tok_esc` (`32 KB`), `lazy_esc_off` (`8 KB`), and packed `lbl_row_gen` (`128 KB`) = `502 KB <= 578 KB` with **zero extra page faults**.

## 4. Reader & Linker Compatibility Matrix

Tested via `scripts/check_compact_dwarf5.py` across `readelf -wilaRmor`, `objdump`, `addr2line`, `gdb` 15.1, `lldb` 18.1.3, `llvm-dwarfdump` 23.1.4 `--verify`, `llvm-symbolizer`, `eu-addr2line`, `valgrind` 3.22 (`--read-var-info=yes --track-origins=yes` with variable names, local container), GNU `ld` (`-no-pie`, `-pie`, `--gc-sections`), `ld.lld` (`--gc-sections`), `buster-ld` (`-no-pie`, `--gc-sections`), and RAD Debugger's `radbin_exe --rdi` (including decoded symbol assertions for `leaf`, `Node`, `Color`, `BLUE`, `argv`, `t.c`) (`logs/compat_buster_ld_radbin.txt`):

| Variant | Encoding tested | Total dbg bytes (fixture) | All readers & linkers (`gdb`, `lldb`, `dwarfdump --verify`, `buster-ld`, `radbin --rdi`) |
| --- | --- | ---: | --- |
| `baseline` | `ref4`, `u3`, `s3`, `(-3, 14)`, 2B `adv_line` | 1,673 B | **PASS** |
| `compact_min` | `ref2`, minimal `udata`/`loclistx`/`rnglistx`/`fbreg`, `(-1, 10)`, 1B SLEB | 1,518 B | **PASS** (incl. `valgrind` var names & `radbin --rdi`) |
| `compact_u2_data2` | `ref2`, `data2` `decl_line`, `u2` idx, `(-1, 8)`, 1B SLEB | 1,584 B | **PASS** |
| `line_m2_12` | `(-2, 12)`, 1B SLEB | 1,558 B | **PASS** |
| **`line_m1_6`** | **`(-1, 6)`, 1B SLEB (Hold 2B fastest)** | **1,562 B** | **PASS** (incl. `buster-ld --gc-sections` & `radbin --rdi` symbol check) |
| `line_0_8` | `(0, 8)`, 1B SLEB (smallest) | 1,560 B | **PASS** |
| `over_2mib` | `.text > 2 MiB` (`u4` offset pairs) + mixed `ref2`/`ref4` | 1,583 B | **PASS** (incl. `valgrind` var names & `radbin --rdi`) |

## 5. 9700X Standalone Kernel Pricing on Real `sqlite3.c` Streams (Hold 2B, CPU 2)

Measured on dumped real engine streams (`9,507,037 B` src, `294,016` mops, `103,965` rows, `24,212` events; `scripts/m0_kernels_bench.c`, `logs/kernels_9700x.txt`):

| Kernel | Cycles (M) | Insns (M) | Branch misses | IPC | Output / Metric |
| --- | ---: | ---: | ---: | ---: | --- |
| `1a. newline_index_full` | 0.477 | 0.713 | 127 | 1.49 | 148,608 blocks |
| `2a. find_rows_standalone` | 0.357 | 0.919 | 2 | 2.57 | 103,965 rows |
| **`2b. find_rows_fused_inc`** | **0.199** | **0.622** | 54 | **3.12** | **-0.158M cyc vs 2a** (drops to `~0.00–0.05M` branch-free inside `wf_encode_flush` in Hold 5!) |
| `3a. lines_win16` | 0.408 | 0.526 | 25 | 1.29 | 9,664 rounds |
| `3b. lines_win32` | 0.336 | 0.543 | 10 | 1.62 | 7,873 rounds |
| **`3c. lines_win32_cached`** | **0.215** | **0.576** | 9 | **2.68** | 4,424 reloads (**-0.193M cyc vs 3a**) |
| `4a. mark_jump_targets_wlk` | 0.244 | 0.312 | 98 | 1.28 | 27,801 jumps |
| **`4b. mark_jump_targets_dir`** | **0.181** | **0.157** | 22 | 0.86 | 4,028 hits (**-0.063M cyc vs 4a**) |
| `5a. pack_base(-3,14,2B)` | 0.522 | 1.302 | 41 | 2.50 | 387,460 B, 3,672 alone |
| `5b. pack_m2_12(1B_SLEB)` | 0.467 | 1.137 | 86 | 2.44 | 379,565 B, 2,361 alone |
| `5c. pack_m1_10(1B_SLEB)` | 0.431 | 0.982 | 87 | 2.28 | 375,395 B, 1,440 alone |
| `5d. pack_m1_8(1B_SLEB)` | 0.409 | 0.868 | 161 | 2.12 | 374,366 B, 757 alone |
| **`5e. pack_m1_6(1B_SLEB)`** | **0.390** | **0.811** | 170 | 2.08 | 375,775 B, **414 alone (-0.132M cyc & -11.7 KB vs 5a)** |
| `5f. pack_0_8(1B_SLEB)` | 0.406 | 0.879 | 147 | 2.16 | **374,072 B** (smallest), 825 alone |
| `6a. entries_base(r4,u3,s3)` | 0.225 | 1.063 | 11 | 4.72 | 586,188 B |
| **`6b. entries_compact(r2,u2)`** | **0.243** | **1.162** | 7 | **4.77** | **530,518 B (-55.7 KB -> net win on new write)** |
| `7a. types_emit_base(r4)` | 0.066 | 0.335 | 7 | 5.04 | 92,112 B |
| **`7b. types_emit_compact(r2)`** | **0.057** | **0.329** | 7 | **5.81** | **80,856 B (-11.3 KB AND faster)** |

Total line-table kernels dropped from `1.531M` cycles (baseline) to **`0.985M` cycles** (`-35.7%`, `-0.546M` cycles) on real `104K` rows, or **`1.373M–1.420M` cycles** scaled to Clang's full `155K–161K` rows.

## 6. 9700X Isolated In-Engine Component Pricing (Hold 3B, CPU 2)

Measured on `sqlite3.c` via `wf_bench --pair --core-cycles` and `perf stat -r 10` (`logs/h3_*.txt`):

| Component / Experiment | State | Time ratio [95% CI] | Whole-core cycles [95% CI] | Δ Cycles (M) | `perf` ΔIns / ΔBmiss / ΔL1I / ΔMinflt | Decision |
| --- | --- | --- | --- | ---: | --- | --- |
| **M5 `.eh_frame`** (`+25.7 KB`, 8x15) | Existing | `1.0030 [1.0006, 1.0053]` | `1.0029 [1.0005, 1.0053]` | `+0.148M` | `+0.53M` / `+3.3K` / `+69K` / `+1` | **PASS `<= 1%` gate** |
| **M5 `.eh_frame`** (`+25.7 KB`, 8x15) | New | `1.0047 [1.0017, 1.0077]` | `1.0047 [1.0017, 1.0076]` | `+0.241M` | (same binary) | **PASS `<= 1%` gate** |
| `pos-nl` (4 KiB slab + scalar lazy) | Existing | `1.0341 [1.0324, 1.0357]` | `1.0339 [1.0323, 1.0355]` | `+1.733M` | `+3.11M` / `+9.8K` / `+7.2K` / `+101` | Move to THP + fused lex + AVX-512 lazy |
| **`mop-2a` (inline `mop_pos`)** | Existing | `1.0439 [1.0416, 1.0461]` | `1.0436 [1.0415, 1.0457]` | **`+0.499M`** inc | **`+3.59M` / `0` / `+9.8K` / `+12`** | **WINNER (`-1.54M` vs 2B)** |
| `mop-2b` (sparse `pos_log`) | Existing | `1.0739 [1.0720, 1.0758]` | `1.0738 [1.0719, 1.0757]` | `+2.042M` inc | `+10.48M` / `+19.6K` / **`+569K`** / `+17` | Rejected (L1I blowout) |
| `rec-vars` (4 KiB `M0RecBuf` + inlined) | Existing | `1.0214 [1.0184, 1.0245]` | `1.0214 [1.0183, 1.0244]` | `+1.094M` | `+1.94M` / `+8.0K` / `+83K` / `+171` | Move to THP + `preserve_most` |
| Extra write `1.28 MB` (`MAP_SHARED`) | Existing | `1.0248` vs `alloc 1.0180` | `1.0248` vs `alloc 1.0179` | **`+0.350M`** pure | `0.27 cyc/B` pure copy (`+0.92M` was 4 KiB alloc) | Keep `MAP_SHARED` |
| **Extra write `1.14 MB` (direct `writev`)** | New | `1.0322` vs `alloc 1.0136` | `1.0321` vs `alloc 1.0134` | **`+0.719M`** kern | **`0.63 cyc/B`** pure `writev` kernel | **WINNER (`-0.32M` to `-0.46M` vs freshmap)** |
| Extra write `1.14 MB` (`allow_fresh` mmap) | New | `1.0383 [1.0361, 1.0404]` | `1.0382 [1.0360, 1.0404]` | `+1.989M` tot | `k=6.39M` vs `writev k=5.93M` | Rejected |

## 7. Integrated End-to-End Two-Copy Prototype, Bottom-Up Zen 5 Audit & Small Units (Holds 4 & 5)

### 7A. End-to-End 8%-Gate Paired Results (Hold 5, Symmetric 2-Arm, 8 copies x 15 reps, CPU 2)

| Arm (`sqlite3.c`, `-w -c`) | State | Output Δ B | Wall mean (ms) | Wall ratio [95% CI] | Whole-core cycles (M) | Cycles ratio [95% CI] | Δ Cycles (M) |
| --- | --- | ---: | ---: | --- | ---: | --- | ---: |
| `plain-again` (A/A control, Hold 4B v2) | Existing | `0` | `9.219` | `0.9995 [0.9916, 1.0074]` | `51.127` | `0.9996 [0.9917, 1.0074]` | `-0.023M` |
| `e2e-plain` (two-copy ordinary, Hold 4B v2) | Existing | `0` (exact) | `9.229` | `1.0023 [0.9969, 1.0076]` | `51.189` | `1.0023 [0.9970, 1.0076]` | `+0.117M` |
| **`dbg-live`** (`104.7K` rows, Hold 5) | Existing | `+952,828` | `10.372` | **`1.1241 [1.1221, 1.1261]`** | `57.514` | **`1.1241 [1.1221, 1.1261]`** | `+6.347M` |
| **`dbg-fold`** (`112K` rows, Hold 5) | Existing | `+981,657` | `10.429` | **`1.1234 [1.1108, 1.1362]`** | `57.837` | **`1.1234 [1.1109, 1.1360]`** | `+6.353M` |
| **`dbg-161k`** (`161.6K` rows, Hold 5) | Existing | `+1,181,992` | `10.564` | **`1.1433 [1.1374, 1.1493]`** | `58.590` | **`1.1433 [1.1374, 1.1492]`** | `+7.344M` |
| `plain-again` (A/A control, Hold 4B v2) | New | `0` | `9.339` | `1.0000 [0.9987, 1.0013]` | `51.807` | `1.0001 [0.9989, 1.0014]` | `+0.008M` |
| **`dbg-live`** (`104.7K` rows, Hold 5) | New | `+952,828` | `10.611` | **`1.1326 [1.1315, 1.1336]`** | `58.851` | **`1.1326 [1.1315, 1.1337]`** | `+6.889M` |
| **`dbg-fold`** (`112K` rows, Hold 5) | New | `+981,657` | `10.672` | **`1.1360 [1.1332, 1.1388]`** | `59.187` | **`1.1360 [1.1332, 1.1388]`** | `+7.087M` |
| **`dbg-161k`** (`161.6K` rows, Hold 5) | New | `+1,181,992` | `10.808` | **`1.1525 [1.1484, 1.1567]`** | `59.950` | **`1.1525 [1.1484, 1.1566]`** | `+7.933M` |

**Un-multiplexed 2-group Zen 5 hardware counters (`logs/h5_e2e_perf.txt`, `perf stat -r 10`, existing `sqlite3.o`, 100% running):**

| Arm | Cycles (u / k) | Insns (`ins/tok`) | Bmiss (`bmiss/tok`) | IPC | L1I misses | L1D misses | dTLB misses | Minor faults |
| --- | --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| `plain` | `50.74M` (`47.51M` / `3.22M`) | `111.73M` (`166.3`) | `674.0K` (`1.003`) | `2.20` | `431.3K` | `1,105.6K` | `5,386` | `323` |
| `dbg-live` | `56.71M` (`52.92M` / `3.77M`) | `126.19M` (`+21.5`) | `713.5K` (`+0.059`) | `2.23` | `513.9K` (`+82.7K`) | `1,702.1K` (`+596.5K`) | `6,242` (`+856`) | `414` (`+91`) |
| `dbg-fold` | `57.05M` (`53.25M` / `3.79M`) | `126.56M` (`+22.1`) | `715.2K` (`+0.061`) | `2.22` | `488.8K` (`+57.5K`) | `1,713.9K` (`+608.3K`) | `6,105` (`+719`) | `414` (`+91`) |
| `dbg-161k` | `57.89M` (`54.10M` / `3.78M`) | `128.25M` (`+24.6`) | `714.8K` (`+0.061`) | `2.22` | `527.7K` (`+96.5K`) | `1,780.0K` (`+674.4K`) | `6,251` (`+865`) | `414` (`+91`) |

Key Hold 5 diagnostic proof: making fused `find_rows` inside `wf_encode_flush` 100% branch-free (reusing `c_lid`, `lid01`/`lid23`, `n_br`, plus `vpopcntd` 16-lane prefix popcnt) cut `wf_encode_flush` from `3.91%` (`2.08M`) back down to `1.99%` (`1.05M` — zero overhead above `plain`'s `1.05M`!) and eliminated `21.7K–29.0K` branch misses.

### 7B. Bottom-Up Zen 5 Silicon Arithmetic Table (Measured Today vs Planned M1–M5 vs Irreducible Floor)

Baseline: `sqlite3.c` (`671,742` tokens, `294,016` mops), `51.17M` existing / `51.96M` new cycles (`8%` limit = `4.09M` existing / `4.16M` new). Every row distinguishes **measured** vs **planned/floor** and has single-stage ownership:

| Stage (single-stage owner) | Hold 5 Prototype (**measured**) | Isolated Sum (**measured** Hold 2B+3B) | Planned M1–M5 (**projected**) | Irreducible Zen 5 Floor (**derived**) | Evidence / Residual Gap |
| --- | ---: | ---: | ---: | ---: | --- |
| 1. M5 `.eh_frame` (always-on, plain baseline) | `0.15` / `0.24` | `0.15` / `0.24` | *(in plain baseline)* | *(in plain baseline)* | Measured Hold 3B (`+0.30%` / `+0.47%` PASS `<= 1%`). |
| 2. Source `newline_index` (`9.51 MB`) | `0.58` | `0.48` | `0.22` *(fused `nl_mask` in `lex`)* | `0.18` *(prefix-sum only)* | Hold 2B `0.477M`; fusing `nl_mask` into `wf_lex_tile_core` avoids 2nd 9.5 MB read. |
| 3. Token `pos` (LEX/INTERN/PP + lazy delta) | `1.45` *(incl. post-lex copy)* | `1.25` | `0.85` *(direct `lex->pos`)* | `0.65` *(`8 MB` L1/L2 stream)* | Hold 5 `+597K` L1D misses; 2.69 MB `uint32_t` stream x 3 passes. |
| 4. Per-mop `pos` (Design 2A inline + expr stk) | `0.50` | `0.50` | `0.50` | `0.45` | Measured Hold 3B (`+0.499M`, `0` bmiss, 4.1x better than 2B). |
| 5. Variable / scope / fn / type recording | `0.85` | `0.60` | `0.45` *(4-arg `preserve_most`)* | `0.35` | `17.4K` vars/params/fns + `2.1K` scopes + used-type bitsets. |
| 6. Fused `find_rows` + `lines` + `mark` + `pack(-1,6)` | `1.60` live / `2.40` 161K *(incl. `0.54M` rolling rebuild!)* | `0.99` live / `1.39` 161K | `0.85` live / `1.22` 161K *(no deferred rebuild thrash)* | `0.78` live / `1.15` 161K | Hold 5 `find_rows` ~0.05M + Hold 2B `0.786M` live / `1.19M` 161K. |
| 7. Compact `entries` + `types` + misc/relocs | `0.55` | `0.30` | `0.30` | `0.28` | Measured Hold 2B (`0.243M` + `0.057M` at IPC `4.77`–`5.81`). |
| 8. Debug slab alloc & exit teardown | `0.41` *(1 THP + 91 4K)* | `0.35` | `0.30` *(1 THP + `dense_slab` slack)* | `0.25` *(1 THP fault + exit)* | Measured Hold 5 (`k=+0.55M` existing minus `0.26M` write). |
| 9. Extra `.o` write (`0.95` / `1.18 MB`) | `0.26`–`0.32` ex / `0.60`–`0.74` new | `0.26`–`0.32` ex / `0.60`–`0.74` new | `0.26`–`0.32` ex / `0.60`–`0.74` new | `0.26`–`0.32` ex / `0.60`–`0.74` new | Measured Hold 3B: `0.27 cyc/B` `MAP_SHARED` ex, `0.63 cyc/B` `writev` new. |
| **TOTAL Existing (ex-M5 baseline `51.17M`)** | **`6.35M` (`+12.4%`) / `7.34M` (`+14.3%`)** *(incl. M5)* | **`4.73M` (`+9.2%`) / `5.19M` (`+10.1%`)** | **`3.73M` (`+7.3%`) live / `4.16M` (`+8.1%`) 161K** | **`3.20M` (`+6.3%`) live / `3.63M` (`+7.1%`) 161K** | Full 161K misses `8.0%` planned (`8.1%`); live leaves `0.7%` before C17 corner cases. |
| **TOTAL New (ex-M5 baseline `51.96M`)** | **`6.89M` (`+13.3%`) / `7.93M` (`+15.3%`)** *(incl. M5)* | **`5.07M` (`+9.8%`) / `5.61M` (`+10.8%`)** | **`4.07M` (`+7.8%`) live / `4.58M` (`+8.8%`) 161K** | **`3.54M` (`+6.8%`) live / `4.05M` (`+7.8%`) 161K** | **Full 161K silicon floor ITSELF is `7.8%` on new — `<= 1.08` upper 95% CI is unattainable.** |

### 7C. Small-Unit Batches & Single-TU Fixed Cost (Hold 4C, `logs/h4_small_units.txt`)

With `MADV_NOHUGEPAGE` on small/medium/batch units and per-unit `used_files` in `.debug_line`:

| Workload | State | Plain cycles (wall) | `-g` cycles (wall) | Δ Cycles | Plain -> `-g` output | Δ Minflt / Δ RSS |
| --- | --- | --- | --- | ---: | --- | --- |
| `lua33` (33u batch) | New (1x) | `49.25M` (`5.96 ms`) | `50.33M` (`9.26 ms`) | **`+2.2%`** | `590.3 KB -> 875.7 KB` (`+48.3%`) | `+147` / `+2.8 MB` |
| `lua33` (33u batch) | Existing (5x) | `42.42M` (`7.81 ms`) | `46.19M` (`8.50 ms`) | **`+8.9%`** | `590.3 KB -> 875.7 KB` | `+147` / `+2.8 MB` |
| `musl1336` (1,336u batch) | New (1x) | `152.21M` (`27.77 ms`) | `164.78M` (`30.04 ms`) | **`+8.3%`** | `3,365.4 KB -> 5,160.0 KB` (`+53.3%`) | `+163` / `+2.8 MB` |
| `musl1336` (1,336u batch) | Existing (3x) | `140.06M` (`25.59 ms`) | `155.20M` (`28.35 ms`) | **`+10.8%`** | `3,365.4 KB -> 5,160.0 KB` | `+162` / `+2.8 MB` |
| `strlen.c` (514 B, 1 TU, 20x) | New/per-proc | `912K` (`0.254 ms`) | `969K` (`0.269 ms`) | **`+6.2%`** | `1,560 B -> 2,468 B` | `+43` / **`+20 KB`** |
| `vfprintf.c` (16.8 KB, 1 TU, 20x) | New/per-proc | `2.92M` (`0.653 ms`) | `3.17M` (`0.702 ms`) | **`+8.5%`** | `21.6 KB -> 29.3 KB` | `+82` / **`+40 KB`** |
| `lvm.c` (59.1 KB, 1 TU, 20x) | New/per-proc | `9.63M` (`1.898 ms`) | `10.24M` (`2.015 ms`) | **`+6.4%`** | `68.3 KB -> 89.4 KB` | `+149` / **`-20 KB`** |

## 8. Alignment with `#6265` (Multi-Host & AArch64 Target)

- **Target description (`docs/targets.md`):** DWARF register tables (`in_reg`, `home_reg`, `DW_OP_call_frame_cfa` vs `x30` return address) and pointer/address sizes should be parameterized from the target description rather than hardcoded in the emitter.
- **One file with two programs (`docs/hosts.md`):** Because the AVX2 (`x86-64-v3`) host ships as its own embedded program rather than a second engine in one link, each host program links its own `-g` copy strictly behind its ordinary copy using the Hold 4 `.text.wf_dbg_*` / `.text.unlikely*` rename rule.

## 9. Files in This Record

- `census/census_*.tsv`: Raw per-unit censuses across all 8 corpora (`sqlite3`, `shell`, `lua33`, `musl1336`, `ctest220`, `raddbg`, `radbin`, `lnk`).
- `logs/verify_*.txt`: `wf_bench --pair` verification against `perf stat -a -C 2`.
- `logs/clang_ref_census.txt`: Clang 23.1.4 `-O0 -g` reference sizes, relocation counts, line rows, and `is_stmt` counts.
- `logs/compat_*.txt`: Compact lossless DWARF 5 reader and linker matrix (all 7 variants incl. `line_m1_6`, `buster-ld --gc-sections`, and `radbin --rdi`).
- `logs/kernels_9700x.txt`: Hold 2B standalone AVX-512 kernel timings on dumped real `sqlite3.c` streams.
- `logs/h3_*.txt`: Hold 3B isolated component pricing (M5 `.eh_frame`, `pos-nl`, `mop-2a` vs `mop-2b`, `rec-vars`, extra write `MAP_SHARED` vs `writev` vs `allow_fresh`).
- `logs/h4_*.txt`: Hold 4A/4B v2 & 4C two-copy address/byte-identity verification, symmetric A/A and `e2e-plain` controls, small-unit batches (`lua33`, `musl1336`, single-TU), and symbol-level `perf record` profiles.
- `logs/h5_*.txt`: Hold 5 branch-free `wf_encode_flush` / `entries` + pos-sanitized end-to-end 2-arm pairs (`live`, `fold`, `161k`, existing & new) and un-multiplexed 2-group Zen 5 hardware counters.
- `scripts/`: Throwaway M0 census, compatibility, kernel-pricing, and two-copy prototype scripts.
