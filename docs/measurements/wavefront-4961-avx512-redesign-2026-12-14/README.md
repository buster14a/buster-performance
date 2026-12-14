# Wavefront Engine AVX-512 & Architectural Redesign (#4961, 2026-12-14)

- **Host:** `benchpress` — AMD Ryzen 7 9700X 8-Core Processor (Zen 5, Linux `6.18.50-2-lts`)
- **Toolchain:** Clang `23.1.4` (`-O3 -march=znver5 -fno-strict-aliasing`), GNU `ld 2.47` (see `toolchain.txt` and `build_arm.sh`)
- **Base revision (`wavefront-engine`):** `44883125f427eceda43db8910167b7ec66d069aa`
- **Head revision (`opencode/4961-wavefront-avx512-redesign`):** `89ec516d80670d79ba81fa7a63896cd21a42c0c9` (17 signed commits)

## Summary of 9700X paired qualification (`wf_bench --pair`, CPU 2, no SMT sibling)

All real-world corpora measured across 3 code placements (`p0`, `p1040`, `p2096` via `wf_pad.c`); synthetics measured at `p0`. Per-round ratios are `head / base` medians across interleaved alternating-order rounds. Full raw logs in `final_pair_base_vs_head.txt`.

| Corpus | Size / Units | Placement | Base med | Head med | Head GB/s | Per-round ratio (IQR) |
| --- | --- | --- | ---: | ---: | ---: | --- |
| `raddbg` | 35,518,000 B | `p0` | 43.489 ms | 39.993 ms | 0.888 | `0.9185` (`0.9181..0.9196`) |
| `raddbg` | 35,518,000 B | `p1040` | 43.514 ms | 40.157 ms | 0.884 | `0.9227` (`0.9225..0.9241`) |
| `raddbg` | 35,518,000 B | `p2096` | 43.617 ms | 39.818 ms | 0.892 | `0.9138` (`0.9106..0.9145`) |
| `musl_batch` | 762 units | `p0` | 33.309 ms | 30.295 ms | — | `0.9078` (`0.9037..0.9146`) |
| `musl_batch` | 762 units | `p1040` | 33.474 ms | 30.482 ms | — | `0.9106` (`0.9063..0.9189`) |
| `musl_batch` | 762 units | `p2096` | 33.460 ms | 30.664 ms | — | `0.9159` (`0.9077..0.9218`) |
| `lua_batch` | 33 units | `p0` | 10.783 ms | 10.513 ms | — | `0.9716` (`0.9672..0.9793`) |
| `lua_batch` | 33 units | `p1040` | 10.851 ms | 10.586 ms | — | `0.9799` (`0.9694..0.9823`) |
| `lua_batch` | 33 units | `p2096` | 10.840 ms | 10.586 ms | — | `0.9776` (`0.9688..0.9794`) |
| `rad_lnk` | 11,160,000 B | `p0` | 16.182 ms | 15.861 ms | 0.704 | `0.9797` (`0.9744..0.9880`) |
| `rad_lnk` | 11,160,000 B | `p1040` | 16.188 ms | 15.936 ms | 0.700 | `0.9810` (`0.9779..0.9925`) |
| `rad_lnk` | 11,160,000 B | `p2096` | 16.221 ms | 15.779 ms | 0.707 | `0.9699` (`0.9662..0.9811`) |
| `radbin` | 10,260,000 B | `p0` | 13.536 ms | 13.236 ms | 0.775 | `0.9800` (`0.9673..0.9836`) |
| `radbin` | 10,260,000 B | `p1040` | 13.517 ms | 13.281 ms | 0.773 | `0.9861` (`0.9747..0.9913`) |
| `radbin` | 10,260,000 B | `p2096` | 13.568 ms | 13.196 ms | 0.778 | `0.9680` (`0.9661..0.9816`) |
| `sqlite3` | 9,507,037 B | `p0` | 10.067 ms | 9.962 ms | 0.954 | `0.9859` (`0.9813..0.9978`) |
| `sqlite3` | 9,507,037 B | `p1040` | 10.058 ms | 10.055 ms | 0.946 | `1.0036` (`0.9910..1.0061`) |
| `sqlite3` | 9,507,037 B | `p2096` | 10.051 ms | 9.914 ms | 0.959 | `0.9892` (`0.9769..0.9920`) |
| `syn_tables_init.c` | 10,001,428 B | `p0` | 5.944 ms | 3.817 ms | 2.620 | `0.6450` (`0.6315..0.6473`) |
| `syn_macros_heavy.c` | 3,000,320 B | `p0` | 26.696 ms | 25.736 ms | 0.117 | `0.9654` (`0.9558..0.9683`) |
| `syn_comments_ifdef.c` | 9,998,853 B | `p0` | 2.231 ms | 2.208 ms | 4.528 | `0.9868` (`0.9812..1.0094`) |
| `syn_fp_struct_abi.c` | 2,000,317 B | `p0` | 7.685 ms | 7.593 ms | 0.263 | `0.9917` (`0.9818..0.9949`) |
| `syn_dense_arith.c` | 7,999,982 B | `p0` | 11.503 ms | 11.340 ms | 0.705 | `0.9937` (`0.9761..1.0023`) |

## Non-multiplexed `--perf-stages` (`running=100.00%`, CPU 2)

Full tables in `final_perf_stages_base_vs_head.txt`.

### `raddbg_main.c` (3 reps)
- `uninstrumented_ref`: `37.603 -> 33.277 ms/iter` (**-11.50%**)
- `cycles:u`: `202.651M -> 178.722M` (**-23.929M / -11.81%**)
- `instructions:u`: `688.636M -> 590.361M` (**-98.275M / -14.27%**)
- `branches:u`: `108.119M -> 90.374M` (**-17.745M**), `branch-misses:u`: `1771.2K -> 1606.6K` (**-164.6K**)
- `L1D-load-misses:u`: `4829.4K -> 4466.0K` (**-363.4K**), `op_cache_miss`: `29.533M -> 26.244M` (**-3.289M**)
- Stage cycles: `INTERN 29.273M -> 22.786M (-22.2%)`, `PP 38.837M -> 33.159M (-14.6%)`, `FILE_SCOPE 22.162M -> 16.937M (-23.6%)`, `FUNC_BODY 73.690M -> 68.599M (-6.9%)`, `LEX 29.153M -> 29.002M`, `STRUCT 1.885M -> 1.885M` (untouched control).

### `sqlite3.c` (5 reps)
- `uninstrumented_ref`: `9.379 -> 9.177 ms/iter` (**-2.15%**)
- `cycles:u`: `49.700M -> 49.296M` (**-0.404M / -0.81%**)
- `instructions:u`: `108.104M -> 106.364M` (**-1.740M / -1.61%**)
- `branches:u`: `15.101M -> 14.759M` (**-342K**), `branch-misses:u`: `756.4K -> 746.3K` (**-10.1K**), `L1D-load-misses:u`: `956.4K -> 906.3K` (**-50.1K**)
- Stage cycles: `INTERN 4.520M -> 4.419M`, `PP 6.699M -> 6.516M`, `FILE_SCOPE 2.367M -> 2.313M`, `ENCODE 1.587M -> 1.550M`, `LEX 9.549M -> 9.483M`, `FUNC_BODY 25.215M -> 25.350M` (`45.339M -> 44.472M` insns), `STRUCT 0.312M -> 0.313M` (control).

## Verification

- `wf_gates` 9/9 ALL PASS (`wf_gates_head.txt`): `build`, `self`, `tile` (`4096 == 24576 == 49152`), `ctest` (220/220), `sqlite` (`sys0` + `cli14` byte-equal vs clang `-O0`), `lua` (33 units x 3 link orders), `musl` (1,336/1,336), `rad` (5/5 unity builds + assets + 8/8 official RAD tests byte-equal), `san` (ASan+UBSan + `BUSTER_WF_CHECK_LABELS` clean across all corpora).
- `--wf-pipe` verified bit-exact vs single-thread on `sqlite3.c` and `raddbg_main.c`.
- `--hdr-cache` (`WFHDRC03`) save + load roundtrip verified bit-exact on musl sample batch.
- `--bench-restore` verified 0 object differences across 4 pooled + 2 plain batches in 3 orders (6 identical `WfEngine` struct-diff ranges; `reset alone 0.247 -> 0.137 us`, `reset+restore 1.852 -> 1.568 us`).
- Note on `raddbg.o` diff vs `base`: commit `638d51934` fixes a C17 bug in `wf_infer_expr_type_cold` where `sizeof("...")` on `>512 B` escaped string literals previously returned raw escaped byte length instead of unescaped byte length (31 bytes in `.data` updated for escaped shader strings in `raddbg.o`; `sqlite3.o` and all 762 `musl` `.o` files are 100% bit-exact vs `base`).

## Files in this receipt directory

- `final_pair_base_vs_head.txt` — complete `wf_bench --pair` raw sample output across all 6 corpora (3 placements) + 5 synthetics.
- `final_perf_stages_base_vs_head.txt` — complete non-multiplexed `--perf-stages` 3-pass hardware counter tables for `sqlite3.c` and `raddbg_main.c`.
- `wf_gates_head.txt` — full 9/9 `wf_gates` log.
- `nm_{base,head}_p{0,1040,2096}.txt` — hot symbol addresses and sizes for all 3 placements of both arms.
- `build_arm.sh`, `toolchain.txt` — build script and host/toolchain metadata.
