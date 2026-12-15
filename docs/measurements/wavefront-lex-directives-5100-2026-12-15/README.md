# Wavefront Lexer & Directive Vectorization (#5100) — 9700X Measurements

- **Host:** `benchpress` (AMD Ryzen 7 9700X, CPU 2, SMT sibling offline, pinned under `exclusive.sh`)
- **Toolchain:** staged `clang` 23.1.4 (`-O3 -march=znver5 -fno-strict-aliasing`)
- **Baseline:** `origin/main` at `42011f9b4` (wavefront sources identical through `3d3e23c0d`)
- **Verification:** `wf_gates` **9/9 PASS** (`final_wf_gates.txt`), bit-identical `.o` on `sqlite3.c` and `raddbg_main.c` (`base == head == head(--wf-pipe)`), `values/check.sh` (0/5 diffs, 0/130 tile-target diffs) and `preamble/check.sh` clean under both Release and ASan+UBSan+`BUSTER_WF_CHECK_LABELS=1`.

## 3-Placement Paired Cold `buster-wf-cc` (`wf_bench`)

All 7 corpora across all 3 code placements (`p0`, `p1040`, `p2096`), interleaved round-by-round in fresh processes (`final_paired_7corpora.txt`, plus 25-round `sqlite3.c` confirmation in `final_sqlite3_25.txt`):

| Corpus | Rounds | `p0` ratio (Q1..Q3) | `p1040` ratio (Q1..Q3) | `p2096` ratio (Q1..Q3) | 3-pl Median (`base -> head`) | Mean Ratio Delta |
| --- | ---: | --- | --- | --- | --- | ---: |
| `shell.c` | 15 | `0.9640` (`0.9630..0.9906`) | `0.9688` (`0.9580..0.9856`) | `0.9629` (`0.9601..0.9858`) | `3.694 ms -> 3.595 ms` | **-3.48%** |
| `musl_batch` (1336u) | 7 | `0.9799` (`0.9746..0.9822`) | `0.9832` (`0.9798..0.9907`) | `0.9733` (`0.9701..0.9809`) | `29.396 ms -> 28.847 ms` | **-2.12%** |
| `radbin_main.c` | 11 | `0.9763` (`0.9735..0.9905`) | `0.9796` (`0.9694..0.9852`) | `0.9863` (`0.9758..0.9918`) | `12.919 ms -> 12.684 ms` | **-1.93%** |
| `lnk.c` | 11 | `0.9849` (`0.9766..0.9944`) | `0.9769` (`0.9721..0.9882`) | `0.9821` (`0.9778..0.9961`) | `15.365 ms -> 15.093 ms` | **-1.87%** |
| `raddbg_main.c` | 7 | `0.9839` (`0.9828..0.9856`) | `0.9787` (`0.9773..0.9819`) | `0.9873` (`0.9817..0.9886`) | `39.269 ms -> 38.676 ms` | **-1.67%** |
| `lua_batch` (33u) | 11 | `0.9851` (`0.9774..0.9874`) | `0.9812` (`0.9703..0.9872`) | `0.9837` (`0.9792..0.9880`) | `10.161 ms -> 9.979 ms` | **-1.67%** |
| `sqlite3.c` | 25 | `0.9950` (`0.9923..1.0106`) | `0.9989` (`0.9881..1.0051`) | `0.9931` (`0.9864..0.9989`) | `9.371 ms -> 9.318 ms` | **-0.43%** (`-0.57%` med) |

## Hardware Counters (`final_hw_counters.txt`, `final_perf_stages.txt`)

- **`raddbg_main.c` cold `buster-wf-cc-p0` (`--perf-reps 3`):**
  - User cycles: `183.42 M -> 179.78 M` (`-3.64 M`, `-1.98%`)
  - Instructions: `602.46 M -> 585.86 M` (`-16.60 M`, `-2.76%`)
  - Branch misses: `1,517.1 K -> 1,496.0 K` (`-21.1 K`)
  - Stage breakdown (`--perf-stages 3`, identical `29,766` transitions): `LEX 28.732 -> 27.657 M` (`-3.74%`, `-6.83 M` insns), `INTERN 22.661 -> 22.021 M` (`-2.82%`, `-4.62 M` insns), `PP 32.807 -> 32.860 M` (`-5.42 K` bmiss).
- **`sqlite3.c` cold `buster-wf-cc-p0` (`--perf-reps 5`) & `--perf-stages 5` (identical `11,138` transitions):**
  - Cold instructions: `107.81 M -> 106.78 M` (`-1.03 M`), branch misses `719.1 K -> 715.2 K` (`-3.9 K`).
  - Stage breakdown: `LEX 9.616 -> 9.507 M` (`-169 K` branches, `-2.07 K` bmiss), `INTERN 4.542 -> 4.221 M` (`-7.07%`, `-712 K` insns), `PP 6.192 -> 6.139 M` (`-1.44 K` bmiss). Total `LEX+INTERN+PP`: `20.350 -> 19.867 M` (`-2.37%`).

## Refuted Directions Measured During Investigation

1. **Always-CLMUL / gated-CLMUL replacement of `wf_lex_tile_core`:** `base`'s `wf_lex_tile_core` already runs at `0.36 c/B` on `raddbg_main.c` (`10.97 M` cyc) and `3.91 M` cyc on `sqlite3.c`, faster than the scaled `exp2c_clmul_l1d.c` ceiling (`0.74 c/B`). Loop-carried CLMUL state spilled 25–35 stack slots and added `+10–20 K` branch misses.
2. **Deferred `#define`/`#undef` queues across full tiles (Pillar 3):** Eliminated ~70% of frontend tile stops and looked faster on `buster-wf --perf-stages` (partially because `buster-wf` calls `clock_gettime` on every stage transition), but regressed `sqlite3.c` (`+0.26%` 3-pl mean) and barely broke even on `raddbg_main.c` (`-0.32%`) on production `buster-wf-cc`: longer tiles caused `wf_pp_expand_tile_phase2_cold` (`+0.71%` on `sqlite3.c`) to copy far more trailing tokens whenever a macro triggered Phase 2, and bloom/premark/deferral bookkeeping added `+0.74%`.
3. **Eliminating `in_bc` from `wf_warp_inactive_if`'s fast loop:** `base` toggles `in_bc` branchlessly on the fast path across multiline `/*...*/` blocks with zero slow-path exits; forcing multiline `/*` into a slow-path 128B warp added `+2.20%` branch misses on `sqlite3.c`. Keeping `in_bc` on the fast path while masking `dirs | line_stops` branchlessly when `in_bc && closes == 0` avoided both regressions.
4. **`ntok > 16` branch around `out_data + count + 16` in `wf_lex_tile_core`:** Added branch misses on `sqlite3.c` (`+0.60%` vs `v7g`).
5. **Inlining `wf_warp_line` (`post_special == 3`) into `wf_lex_tile_core`:** Moved `0.34%` from `wf_consume_special_rare` directly into `.text.wf_hot_fe`, hurting L1I/op-cache and `sqlite3.c`.

## Files

- `final_wf_gates.txt`: 9/9 `wf_gates` run log
- `final_paired_7corpora.txt`: 3-placement paired cold `wf_bench` across all 7 corpora
- `final_sqlite3_25.txt`: 25-round 3-placement paired cold `wf_bench` confirmation on `sqlite3.c`
- `final_perf_stages.txt`: non-multiplexed `--perf-stages` (`base` vs `final`) on `sqlite3.c` and `raddbg_main.c`
- `final_hw_counters.txt`: `wf_bench --perf-reps` cold HW counters (`base` vs `final`) on `sqlite3.c` and `raddbg_main.c`
