# Wavefront Opt-2.2b (#5601): Cross-Block Homes IR & Slim B1

Measurement record for [buster14a/buster#5601](https://github.com/buster14a/buster/issues/5601) (part of [#5520](https://github.com/buster14a/buster/issues/5520)): replacing Cytron SSA construction in `wf_opt_ssa_finalize` with single-rule cross-block Homes IR, slimming B1 lowering to fit inside Zen 5's 32 KiB L1I (`<= 24 KiB`, `0` `vzeroupper`s), and cutting cold-process kernel memory setup (`d_cyc:k <= +4.0 M`).

## Host, Toolchain & Methodology

- **Host:** `benchpress` — AMD Ryzen 7 9700X (8C/16T Zen 5, 32 KiB L1I / 48 KiB L1D / 1 MiB L2 per core, 32 MiB L3), Linux `6.18.50-2-lts`, governor `performance`, THP `enabled=[always]`, `defrag=[madvise]`, pinned to `cpu 2` (`taskset -c 2`, SMT sibling CPU 10 offline), executed under `exclusive.sh` lock (`0.00–0.03` busy CPUs at settle).
- **Compiler & Target Flags:** `clang 23.1.1`, Release `BUSTER_HOST_ARCH=znver5` via `./build.sh print-host-flags` (`-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5`; never `-march=znver5`).
- **Base vs Head:** `base` = `33c9b2e175bdfbe1dd1308cad9f8c2d61c11edd1` (`origin/main`), `head` = `ag/wavefront-5601`.
- **Code Placements:** 3 link-order paddings (`0 B`, `512 B`, `1024 B` in `.text.wf_opt_b1`, `.text.wf_opt_ssa`, and `.text`) interleaved `base` vs `head`, `perf stat -r 5` with `<= 4` PMU events per pass (zero multiplexing), plus paired cold wall-time via `wf_bench --cpu 2 --reps 15 --repeat 2 --pair`.
- **Primary Corpus:** `sqlite3.c` (`9,507,037 B`, `547,819` body tokens, `2,544/2,544` functions covered = `100.00%`, including `sqlite3VdbeExec` and `yy_reduce`). Multi-corpus PMU on `lua33` (33 units, `1,092/1,092` fns), `raddbg_main.c` (`--unity-lazy`, `3,374/3,416` fns), and `musl` (1,336 units).

## Exit Gate Scorecard

| # | Gate (`sqlite3.c`, 9700X Release `znver5`, 3 placements) | Target | `base` med | `head` `p0` | `head` `p512` | `head` `p1024` | `head` med | Status |
|---|---|---:|---:|---:|---:|---:|---:|---|
| 1 | `Finalize` (`full - skip_fin`, all 2,544 fns) | `<= 8.0 M cyc:u` | `32.42 M` | **`7.90 M`** | **`7.38 M`** | **`7.54 M`** | **`7.54 M`** | **PASS (`4.30x` faster; all 3 `< 8.0 M`)** |
| 2 | Real B2 K-RA (`w_spills + w_edge`, honest in-block edge moves) | `<= main` | `1.89M / 1.75M / 143.0M` | — | — | — | **`0.91M / 0.81M / 121.3M`** | **PASS (`-52.1% / -53.8% / -15.2%`)** |
| 3 | Integrated `Opt-1 + B1` (`full - 22.35 M` from `#5523` §3.3) | `<= 47.0 M cyc:u` | `84.67 M` | **`46.67 M`** | **`46.39 M`** | **`46.30 M`** | **`46.39 M`** | **PASS (`1.83x` faster; all 3 `< 47.0 M`)** |
| 4 | Incremental `cycles:k` (`full - fe_only`) | `<= +4.0 M` | `+11.48 M` | **`+3.83 M`** | **`+3.72 M`** | **`+3.78 M`** | **`+3.78 M`** | **PASS (`3.04x` lower; all 3 `< +4.0 M`)** |
| 5 | `.text.wf_opt_b1` (`wf_opt_cc.o` / `wf_opt_b1_test.o`) | `<= 24 KiB`, `0` `vzu` | `36.32 / 35.37 KiB` (`34` `vzu`) | — | — | — | **`22.80 / 22.91 KiB`** (`0` `vzu`) | **PASS (`-37.2%`, `0` `vzeroupper`)** |
| 6 | `-O0` `wf_cc.o` identity (`sha256` & section sizes) | `+0 B` / identical | `b930fb15...` | — | — | — | **`b930fb15...` (`+0 B`)** | **PASS (exact bit-identical)** |
| 7 | Paired cold wall (`wf_bench`, 15 reps, report-only) | report | `22.686 ms` (`0.419 GB/s`) | **`14.306 ms`** | **`14.185 ms`** | **`14.127 ms`** | **`14.185 ms`** (`0.670 GB/s`) | **`0.625x` (`-37.5%` wall, `1.60x` faster)** |
| 8 | Correctness & hygiene (`wf_gates` 12/12 + `san`, `check-call-graph`, `style`, `single_return`) | all pass | — | — | — | — | **12/12 + 0 cycles + 0 lint** | **PASS** |

## Bottom-Up Zen 5 Silicon Arithmetic (`sqlite3.c`, `547,819` body tokens, `p512` stage breakdown)

Per-token rates divide by `547,819` captured function-body tokens (`671,739` total preprocessed tokens). Branch misprediction penalty on Zen 5 is `25.6–35` cycles/mispredict.

| Stage (`sqlite3.c`, `p512`, measured) | `base` cyc:u | `head` cyc:u | `base` insns (`ins/tok`) | `head` insns (`ins/tok`) | `base` bmiss (`bm/tok`) | `head` bmiss (`bm/tok`) | `base` IPC | `head` IPC | Ownership / Change |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| `FE + Opt-1 capture` (`--fe-only`) | `26.45 M` | `25.11 M` | `59.81 M` (`109.2`) | `57.88 M` (`105.7`) | `304.7 K` (`0.556`) | `289.3 K` (`0.528`) | `2.26` | `2.31` | 2-MiB aligned capture slab + zero-overhead capture hook |
| `B1 Lowering` (`skip_fin - fe_only`) | `48.22 M` | **`36.25 M`** | `126.37 M` (`230.7`) | **`86.53 M`** (`158.0`) | `529.6 K` (`0.967`) | **`451.4 K`** (`0.824`) | `2.62` | `2.39` | Single-pass prescan, slim `.text.wf_opt_b1` (`22.8 KiB`), branchless var reads (`[-1]` dummy slot), direct `insts_buf` emission |
| `Finalize` (`full - skip_fin`) | `32.34 M` | **`7.38 M`** | `46.17 M` (`84.3`) | **`15.14 M`** (`27.6`) | `557.9 K` (`1.018`) | **`63.9 K`** (`0.117`) | `1.43` | **`2.05`** | Cross-block Homes IR (zero Cytron/dominators/IDF), AVX-512 branchless read patcher (`first_ssa_read_inst`), zero-copy CFG |
| **Total `full` (`cycles:u`)** | **`107.02 M`** | **`68.74 M`** | **`232.35 M`** (`424.1`) | **`159.55 M`** (`291.2`) | **`1,392.1 K`** (`2.541`) | **`804.6 K`** (`1.469`) | **`2.17`** | **`2.32`** | **`-38.28 M` cyc:u (`-35.8%`), `-72.80 M` insns (`-31.3%`), `-587.5 K` bmiss (`-42.2%`)** |
| `L1I` / `L2DC` / `OpC` misses (`full`) | `1,272 K` / `245 K` / `17.97 M` | **`965 K` / `179 K` / `13.26 M`** | — | — | — | — | — | — | `.text.wf_opt_b1` `-13.5 KiB`, `.text.wf_opt_ssa` `-14.8 KiB`, `0` `vzeroupper`s in B1 |
| Cold `kernel` (`d_cyc:k = full - fe_only`) | `+11.44 M` (`+176` dmf) | **`+3.72 M`** (`+58` dmf) | — | — | — | — | — | — | `MADV_HUGEPAGE` + `MADV_POPULATE_WRITE` on exact `10 MiB` (`insts` 4M + `aux` 2M + `front` 4M), borrowing already-faulted `tok_data`/`tok_kind` THP tails; irreducible `10 MiB` Linux THP floor `~3.4 M cyc:k` |

### Reference `-O0` Baseline on Same Host (`wf_cc`, `sqlite3.c`)

- `wf_cc` 3-placement (`0 / 512 / 1024 B`): `44.70 / 45.19 / 45.17 M cyc:u`, `100.83 M insns`, `644.3 / 645.3 / 644.0 K bmiss`, `IPC 2.23–2.26`, `3.11 / 3.12 / 3.06 M cyc:k`, `317–319` minor faults.
- `buster-wf --perf-stages 5`: uninstrumented `45.111 M cyc` (`8.471 ms/iter`); FE stages (`READ+LEX+INTERN+PP+STRUCT+FILE_SCOPE`) = `20.826 M cyc`; `FUNC_BODY` = `22.239 M cyc`; `ENCODE+ELF_WRITE` = `2.209 M cyc`. Note that `#5601`'s gate uses `#5523` §3.3's frozen `base_FE_without_opt = 22.35 M` (`68.74 - 22.35 = 46.39 M <= 47.0 M`).

## Full 3-Placement `sqlite3.c` Table (`perf stat -r 5`)

| Arm & Placement | `full` cyc:u | `skip_fin` cyc:u | `fe_only` cyc:u | `Finalize` (`full - skip`) | `Opt-1 + B1` (`full - 22.35`) | `full` cyc:k | `fe_only` cyc:k | `d_cyc:k` | `dmf` (`mf`) | `insns:u` | `bmiss:u` | `IPC` | `L1I` | `L2DC` | `OpC` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `base p0` | `107.11 M` | `74.41 M` | `26.43 M` | `32.70 M` | `84.76 M` | `17.49 M` | `5.84 M` | `+11.65 M` | `+174` (`1115`) | `232.35 M` | `1393.5 K` | `2.17` | `1304.7 K` | `246.3 K` | `17.83 M` |
| `base p512` | `107.02 M` | `74.68 M` | `26.45 M` | `32.34 M` | `84.67 M` | `17.35 M` | `5.91 M` | `+11.44 M` | `+176` (`1115`) | `232.35 M` | `1392.1 K` | `2.17` | `1271.7 K` | `245.3 K` | `17.97 M` |
| `base p1024` | `106.55 M` | `74.13 M` | `26.27 M` | `32.42 M` | `84.20 M` | `17.35 M` | `5.87 M` | `+11.48 M` | `+173` (`1114`) | `232.35 M` | `1390.4 K` | `2.18` | `1137.2 K` | `246.8 K` | `17.83 M` |
| **`head p0`** | **`69.02 M`** | **`61.12 M`** | **`24.97 M`** | **`7.90 M`** | **`46.67 M`** | **`9.54 M`** | **`5.71 M`** | **`+3.83 M`** | **`+56` (`788`)** | **`159.55 M`** | **`804.9 K`** | **`2.31`** | **`1017.4 K`** | **`179.4 K`** | **`13.15 M`** |
| **`head p512`** | **`68.74 M`** | **`61.36 M`** | **`25.11 M`** | **`7.38 M`** | **`46.39 M`** | **`9.43 M`** | **`5.72 M`** | **`+3.72 M`** | **`+58` (`790`)** | **`159.55 M`** | **`804.6 K`** | **`2.32`** | **`964.6 K`** | **`178.7 K`** | **`13.26 M`** |
| **`head p1024`** | **`68.65 M`** | **`61.11 M`** | **`24.94 M`** | **`7.54 M`** | **`46.30 M`** | **`9.48 M`** | **`5.70 M`** | **`+3.78 M`** | **`+58` (`790`)** | **`159.55 M`** | **`805.0 K`** | **`2.32`** | **`867.6 K`** | **`178.7 K`** | **`13.14 M`** |

### Paired Cold Wall-Time (`wf_bench --cpu 2 --reps 15 --repeat 2 --pair`, `sqlite3.c`)

| Placement | `base` after-self med | `head` after-self med | Ratio (`head/base`) | `head` after-other ratio | `base` RSS | `head` RSS | `head` Throughput |
|---|---:|---:|---:|---:|---:|---:|---:|
| `p0` | `22.686 ms` (`q1 22.680, q3 22.731`) | **`14.306 ms`** (`q1 14.290, q3 14.329`) | **`0.6306x`** | `0.6533x` | `75.4 MB` | **`45.5 MB`** | **`0.665 GB/s`** |
| `p512` | `22.701 ms` (`q1 22.655, q3 22.750`) | **`14.185 ms`** (`q1 14.152, q3 14.193`) | **`0.6249x`** | `0.6532x` | `75.4 MB` | **`45.5 MB`** | **`0.670 GB/s`** |
| `p1024` | `22.602 ms` (`q1 22.548, q3 22.653`) | **`14.127 ms`** (`q1 14.113, q3 14.136`) | **`0.6251x`** | `0.6540x` | `75.4 MB` | **`45.5 MB`** | **`0.673 GB/s`** |

## Real B2 K-RA Quality Gate (`wf_opt_b2_test --verify --iters 10`)

Both `base` and `head` count in-block `BUSTER_WF_PMOP_F_EDGE_MOVE` pmops honestly in `w_edge` and `fo_w_edge`, with identical B1 coverage parity (`sqlite3.c`: `2544/2544`, `lvm.c`: `32/32`, `raddbg_main.c`: `3374/3416` with the same 42 refusals).

| Corpus (`.wfir` verified) | Arm | `ir` rows | `w_mops` | `w_spills` | `w_edge` | **`w_spills + w_edge`** | `fo_w_spills + fo_w_edge` | `crit_stubs` | Delta (`w_spills + w_edge`) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3.wfir` (`2544` fns) | `base` | `283,579` | `9,038,235` | `950,467` | `943,385` | `1,893,852` | `786,064` | `1,371` | — |
| `sqlite3.wfir` (`2544` fns) | **`head`** | **`260,729`** | **`8,468,129`** | **`710,219`** | **`196,817`** | **`907,036`** | **`414,963`** | **`13`** | **`-52.1%` (`-47.2%` `fo`)** |
| `lvm.wfir` (`32` fns) | `base` | `17,455` | `7,637,919` | `877,285` | `870,621` | `1,747,906` | `23,249` | `96` | — |
| `lvm.wfir` (`32` fns) | **`head`** | **`17,066`** | **`7,195,436`** | **`638,144`** | **`168,602`** | **`806,746`** | **`11,788`** | **`0`** | **`-53.8%` (`-49.3%` `fo`)** |
| `raddbg.wfir` (`3374` fns) | `base` | `965,541` | `1,930,773,510` | `81,941,809` | `61,048,775` | `142,990,584` | `119,491,161` | `2,456` | — |
| `raddbg.wfir` (`3374` fns) | **`head`** | **`930,828`** | **`1,927,574,637`** | **`87,207,346`** | **`34,110,525`** | **`121,317,871`** | **`103,345,568`** | **`90`** | **`-15.2%` (`-13.5%` `fo`)** |

## Multi-Corpus 9700X PMU (`p0`, `perf stat -r 3`)

| Corpus | Arm | `full` cyc:u | `fe_only` cyc:u | `Finalize` (`full - skip`) | `B1 Total` (`full - fe`) | `d_cyc:k` | `insns:u` | `bmiss:u` | `IPC` | `L1I` | `L2DC` | `OpC` |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `lua33` (33 units, `1092/1092`) | `base` | `120.54 M` | `88.17 M` | `9.04 M` | `32.37 M` | `+8.34 M` | `255.25 M` | `1562.8 K` | `2.12` | `1560.9 K` | `402.1 K` | `24.08 M` |
| `lua33` (33 units, `1092/1092`) | **`head`** | **`109.82 M`** | **`86.84 M`** | **`2.71 M`** (`3.34x`) | **`22.98 M`** (`-29.0%`) | **`+4.43 M`** (`-46.9%`) | **`237.03 M`** | **`1398.7 K`** | **`2.16`** | **`1478.2 K`** | **`384.7 K`** | **`22.04 M`** |
| `raddbg_main.c` (`--unity-lazy`, `3374/3416`) | `base` | `340.94 M` | `117.03 M` | `58.09 M` | `223.91 M` | `+25.72 M` | `921.77 M` | `2652.4 K` | `2.70` | `3477.4 K` | `1302.8 K` | `46.55 M` |
| `raddbg_main.c` (`--unity-lazy`, `3374/3416`) | **`head`** | **`250.45 M`** | **`112.05 M`** | **`16.77 M`** (`3.46x`) | **`138.40 M`** (`-38.2%`) | **`+14.25 M`** (`-44.6%`) | **`736.59 M`** | **`1743.8 K`** | **`2.94`** | **`3239.4 K`** | **`978.9 K`** | **`39.06 M`** |
| `musl` (1,336 units¹) | `base` | `758.23 M` | `643.96 M` | `27.13 M` | `114.28 M` | `+67.60 M` | `2185.12 M` | `5051.0 K` | `2.88` | `8164.9 K` | `8249.3 K` | `120.01 M` |
| `musl` (1,336 units¹) | **`head`** | **`673.83 M`** | **`594.05 M`** | **`4.15 M`** (`6.54x`) | **`79.79 M`** (`-30.2%`) | **`+18.36 M`** (`-72.8%`) | **`1986.43 M`** | **`4234.6 K`** | **`2.95`** | **`7447.8 K`** | **`7699.1 K`** | **`104.62 M`** |

¹ `wf_opt_b1_test --batch` uses the default `64 KiB` `data_cap` on both `base` and `head`, so `musl/src/locale/iconv.c` (`~250 KiB` rodata) is skipped identically on both arms during batch PMU (`1,335/1,336` units, `2,284/2,888` fns, `v_fail=0`); `iconv.c` is verified singly (`13/14` fns, `verify_ok=1`, see `raw/logs/musl_head_verify.log`), and `wf_gates [musl]` compiles and verifies all `1,336/1,336` units under `buster-wf-opt -O2 --opt-verify`.

## Section Sizes, `vzeroupper` Audit & `-O0` Identity

- **`-O0` `wf_cc.o` SHA-256 (`base` == `head`):** `b930fb1502427f4cf5fa317bd6923d86799a1e5dded5f8a2ce43dfadc9e0e6be` (`+0 B` delta across all 12 `.text*` sections).
- **`wf_opt_cc.o`:**
  - `.text.wf_opt_b1`: `37,195 B (36.32 KiB)` -> **`23,352 B (22.80 KiB)`** (`-13,843 B`, **`0` `vzeroupper`s** vs `base` `34`).
  - `.text.wf_opt_ssa`: `31,554 B (30.81 KiB)` -> **`16,360 B (15.98 KiB)`** (`-15,194 B`, `18` `vzeroupper`s vs `base` `38`).
  - `.text.wf_opt_b1_cold`: `0 B` -> `97,655 B (95.37 KiB)`.
- **`wf_opt_b1_test.o`:**
  - `.text.wf_opt_b1`: `36,221 B (35.37 KiB)` -> **`23,462 B (22.91 KiB)`** (`-12,759 B`).
  - `.text.wf_opt_ssa`: `30,098 B (29.39 KiB)` -> **`16,645 B (16.25 KiB)`** (`-13,453 B`).

## Verification Gates Summary

- `wf_gates` (12/12 PASS on 9700X): `build` (13.98s), `self` (6.55s), `tile` (0.19s), `ctest` (0.93s — 220/220 `-O1/-O2/-O3 --opt-strict --opt-verify`), `sqlite` (3.38s — both `sys0` and `cli14` `sqlite3.c` + `shell.c` byte-equal vs clang), `lua` (2.40s — 33u x 3 link orders x 5 scripts), `musl` (1.97s — 1,336/1,336 `-O2 --opt-verify`), `rad` (6.56s — 5/5 unity builds + 8/8 RAD tests byte-equal, 335 functions fallback), `skip` (0.08s), `objcheck` (3.48s — 1,744 objects O0/O2/clang-O0 + faults), `opt` (6.71s — all 14 sub-gates incl. 4,707 B2 exec functions over 1.35M inputs & 4x N linear complexity guard), `san` (16.96s — ASan+UBSan+LSan + label check clean).
- `./build.sh --config Release && ./build.sh check-call-graph --config Release`: PASS (`0` disallowed cycles across all 23 TUs).
- `style check` (`0` failures, `0` allowlist reductions) & `single_return check` (`0` violations).

## Layout of Raw Evidence

- `scripts/run1_build.sh`, `scripts/run2_sqlite_3place.sh`, `scripts/run3_multicorpus_and_b2.sh`: exact reproducible scripts executed on `benchpress`.
- `raw/perf/*.json`: raw `perf stat -j` outputs for `-O0`, 3-placement `sqlite3.c` (`base` vs `head`, `fe_only`/`skip_fin`/`full`), and multi-corpus (`lua33`, `raddbg`, `musl`).
- `raw/bench_out/pair_base_vs_head_p{0,512,1024}.txt`: full paired cold wall-time sample tables from `wf_bench`.
- `raw/logs/`: `b2_quality.log`, `wf_opt_test.log`, `sqlite3_o0_perf_stages.txt`, `perf_top_head_{full,lower,bmiss}.txt`, `wf_gates_part{1,2,3_san}.log`, `check_call_graph.log`, `run{1,2,3}_env.log`, and corpus coverage logs.
- `raw/meta/`: `host_and_bins.txt` (host info, compiler flags, binary SHA-256s), `lua33.list`, `musl1336.list`.
