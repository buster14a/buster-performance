# Wavefront Opt-2.2b (#5601): Cross-Block Homes IR & Slim B1

Measurement record for [buster14a/buster#5601](https://github.com/buster14a/buster/issues/5601) (part of [#5520](https://github.com/buster14a/buster/issues/5520)): replacing Cytron SSA construction in `wf_opt_ssa_finalize` with single-rule cross-block Homes IR, slimming B1 lowering to fit inside Zen 5's 32 KiB L1I (`<= 24 KiB`, `0` `vzeroupper`s), and cutting cold-process kernel memory setup (`d_cyc:k <= +4.0 M`).

## Host, Toolchain & Methodology

- **Host:** `benchpress` — AMD Ryzen 7 9700X (8C/16T Zen 5, 32 KiB L1I / 48 KiB L1D / 1 MiB L2 per core, 32 MiB L3), Linux `6.18.50-2-lts`, governor `performance`, THP `enabled=[always]`, `defrag=[madvise]`, pinned to `cpu 2` (`taskset -c 2`, SMT sibling CPU 10 offline), executed under `exclusive.sh` lock (`0.00` busy CPUs at settle).
- **Compiler & Target Flags:** `clang 23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), Release `BUSTER_HOST_ARCH=znver5` via `./build.sh print-host-flags` (`-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5`; never `-march=znver5`).
- **Base vs Head:** `base` = `c8dac4c9deb1e108b193f49cdef16172fd6eafc8` (`origin/main`), `head` = `ag/wavefront-5601` (tree `d4a84b3db5f7df0d50b031659ff42bf297905b2a`, benchmarked commit `67d4f882781e5ebf078b0b944b87bda27ddbfa86`).
- **Code Placements:** 3 link-order paddings (`0 B`, `512 B`, `1024 B` in `.text.wf_opt_b1`, `.text.wf_opt_ssa`, and `.text`) interleaved `base` vs `head`, `perf stat -r 5` with `<= 4` PMU events per pass (zero multiplexing, `100.00%` running), plus paired cold wall-time via `wf_bench --cpu 2 --reps 15 --repeat 2 --pair`.
- **Primary Corpus:** `sqlite3.c` (`9,507,037 B`, `547,819` body tokens, `2,544/2,544` functions covered = `100.00%`, including `sqlite3VdbeExec` and `yy_reduce`). Multi-corpus PMU on `lua33` (33 units, `1,092/1,092` fns), `raddbg_main.c` (`--unity-lazy`, `3,401/3,424` fns), and `musl` (1,336 units).

## Exit Gate Scorecard

| # | Gate (`sqlite3.c`, 9700X Release `znver5`, 3 placements) | Target | `base` med | `head` `p0` | `head` `p512` | `head` `p1024` | `head` med | Status |
|---|---|---:|---:|---:|---:|---:|---:|---|
| 1 | `Finalize` (`full - skip_fin`, all 2,544 fns) | `<= 8.0 M cyc:u` | `32.39 M` | **`7.90 M`** | **`7.72 M`** | **`7.60 M`** | **`7.72 M`** | **PASS (`4.20x` faster; all 3 `< 8.0 M`)** |
| 2 | Real B2 K-RA (`w_spills + w_edge`, honest in-block edge moves) | `<= main` | `1.89M / 1.75M / 143.0M` | — | — | — | **`0.91M / 0.81M / 121.3M`** | **PASS (`-52.1% / -53.8% / -15.2%`)** |
| 3 | Integrated `Opt-1 + B1` (`full - 22.35 M` from `#5523` §3.3) | `<= 47.0 M cyc:u` | `84.69 M` | **`46.91 M`** | **`46.89 M`** | **`46.74 M`** | **`46.89 M`** | **PASS (`1.81x` faster; all 3 `< 47.0 M`)** |
| 4 | Incremental `cycles:k` (`full - fe_only`) | `<= +4.0 M` | `+11.47 M` | **`+3.78 M`** | **`+3.90 M`** | **`+3.77 M`** | **`+3.78 M`** | **PASS (`3.03x` lower; all 3 `< +4.0 M`)** |
| 5 | `.text.wf_opt_b1` (`wf_opt_cc.o` / `wf_opt_b1_test.o`) | `<= 24 KiB`, `0` `vzu` | `37.31 / 36.52 KiB` (`31` `vzu`) | — | — | — | **`22.01 / 22.09 KiB`** (`0` `vzu`) | **PASS (`-41.0%`, `0` `vzeroupper`)** |
| 6 | `-O0` `wf_cc.o` identity (`sha256` & section sizes) | `+0 B` / identical | `b79bbd1f...` | — | — | — | **`b79bbd1f...` (`+0 B`)** | **PASS (exact bit-identical)** |
| 7 | Paired cold wall (`wf_bench`, 15 reps, report-only) | report | `22.693 ms` (`0.419 GB/s`) | **`14.209 ms`** | **`14.226 ms`** | **`14.196 ms`** | **`14.209 ms`** (`0.669 GB/s`) | **`0.626x` (`-37.4%` wall, `1.60x` faster)** |
| 8 | Correctness & hygiene (`wf_gates` 12/12 + `san`, `check-call-graph`, `style`, `single_return`) | all pass | — | — | — | — | **12/12 + 0 cycles + 0 lint** | **PASS** |

## Bottom-Up Zen 5 Silicon Arithmetic (`sqlite3.c`, `547,819` body tokens, `p512` stage breakdown)

Per-token rates divide by `547,819` captured function-body tokens (`671,739` total preprocessed tokens). Branch misprediction penalty on Zen 5 is `25.6–35` cycles/mispredict. All rows below are measured on `benchpress` except the irreducible kernel THP floor.

| Stage (`sqlite3.c`, `p512`, measured) | `base` cyc:u | `head` cyc:u | `base` insns (`ins/tok`) | `head` insns (`ins/tok`) | `base` bmiss (`bm/tok`) | `head` bmiss (`bm/tok`) | `base` IPC | `head` IPC | Ownership / Change |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| `FE + Opt-1 capture` (`--fe-only`) | `26.70 M` | `25.05 M` | `59.93 M` (`109.4`) | `58.00 M` (`105.9`) | `303.0 K` (`0.553`) | `287.9 K` (`0.526`) | `2.24` | `2.32` | 2-MiB aligned capture slab + zero-overhead capture hook |
| `B1 Lowering` (`skip_fin - fe_only`) | `47.86 M` | **`36.47 M`** | `126.59 M` (`231.1`) | **`85.62 M`** (`156.3`) | `528.9 K` (`0.966`) | **`461.1 K`** (`0.842`) | `2.64` | `2.35` | Single-pass prescan, slim `.text.wf_opt_b1` (`22.01 KiB`), 0-push leaf emitters (`loc_bind_local`, `emit_op1`, `emit_icmp`, `new_block`), lazy BB metadata, branchless var reads (`[-1]` dummy slot), direct `insts_buf` emission |
| `Finalize` (`full - skip_fin`) | `32.48 M` | **`7.72 M`** | `46.17 M` (`84.3`) | **`15.09 M`** (`27.5`) | `559.4 K` (`1.021`) | **`64.2 K`** (`0.117`) | `1.42` | **`1.96`** | Cross-block Homes IR (zero Cytron/dominators/IDF), AVX-512 branchless read patcher (`first_ssa_read_inst`), zero-copy CFG, removed dead `bb_read_head`/`ssa_read_next` |
| **Total `full` (`cycles:u`)** | **`107.04 M`** | **`69.24 M`** | **`232.70 M`** (`424.8`) | **`158.71 M`** (`289.7`) | **`1,391.3 K`** (`2.540`) | **`813.1 K`** (`1.484`) | **`2.17`** | **`2.29`** | **`-37.80 M` cyc:u (`-35.3%`), `-73.99 M` insns (`-31.8%`), `-578.2 K` bmiss (`-41.6%`)** |
| `L1I` / `L2DC` / `OpC` misses (`full`) | `1,221 K` / `245.7 K` / `18.67 M` | **`999 K` / `179.5 K` / `13.42 M`** | — | — | — | — | — | — | `.text.wf_opt_b1` `-15.30 KiB` (`37.31 -> 22.01 KiB`), `.text.wf_opt_ssa` `-12.79 KiB` (`30.81 -> 18.02 KiB`), `0` `vzeroupper`s in B1 |
| Cold `kernel` (`d_cyc:k = full - fe_only`) | `+11.47 M` (`+175` dmf) | **`+3.90 M`** (`+58` dmf) | — | — | — | — | — | — | `MADV_HUGEPAGE` + `MADV_POPULATE_WRITE` sized at `0.40x` tok density (`4 MiB` insts + `2 MiB` aux + `4 MiB` front = `10 MiB`), borrowing already-faulted `tok_data`/`tok_kind` THP tails; irreducible `10 MiB` Linux THP floor `~3.4 M cyc:k` |

### Reference `-O0` Baseline on Same Host (`wf_cc`, `sqlite3.c`)

- `wf_cc` 3-placement (`0 / 512 / 1024 B`): `44.81 / 45.25 / 45.66 M cyc:u`, `101.25 M insns`, `643.0 / 640.7 / 642.3 K bmiss`, `IPC 2.22–2.26`, `3.15 / 3.10 / 3.10 M cyc:k`, `323–325` minor faults.
- `buster-wf --perf-stages 5`: uninstrumented `45.078 M cyc` (`8.479 ms/iter`); FE stages (`READ+LEX+INTERN+PP+STRUCT+FILE_SCOPE`) = `20.753 M cyc`; `FUNC_BODY` = `22.159 M cyc`; `ENCODE+ELF_WRITE` = `2.158 M cyc`. Note that `#5601`'s gate uses `#5523` §3.3's frozen `base_FE_without_opt = 22.35 M` (`69.24 - 22.35 = 46.89 M <= 47.0 M`).

## Full 3-Placement `sqlite3.c` Table (`perf stat -r 5`)

| Arm & Placement | `full` cyc:u | `skip_fin` cyc:u | `fe_only` cyc:u | `Finalize` (`full - skip`) | `Opt-1 + B1` (`full - 22.35`) | `full` cyc:k | `fe_only` cyc:k | `d_cyc:k` | `dmf` (`mf`) | `insns:u` | `bmiss:u` | `IPC` | `L1I` | `L2DC` | `OpC` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `base p0` | `107.40 M` | `75.03 M` | `26.37 M` | `32.37 M` | `85.05 M` | `17.42 M` | `5.86 M` | `+11.56 M` | `+175` (`1117`) | `232.70 M` | `1392.6 K` | `2.17` | `1508.2 K` | `245.9 K` | `18.60 M` |
| `base p512` | `107.04 M` | `74.56 M` | `26.70 M` | `32.48 M` | `84.69 M` | `17.36 M` | `5.90 M` | `+11.47 M` | `+175` (`1117`) | `232.70 M` | `1391.3 K` | `2.17` | `1221.0 K` | `245.7 K` | `18.67 M` |
| `base p1024` | `106.69 M` | `74.31 M` | `26.36 M` | `32.39 M` | `84.34 M` | `17.33 M` | `5.94 M` | `+11.39 M` | `+175` (`1117`) | `232.70 M` | `1391.5 K` | `2.18` | `1139.5 K` | `244.3 K` | `18.67 M` |
| **`head p0`** | **`69.26 M`** | **`61.36 M`** | **`25.19 M`** | **`7.90 M`** | **`46.91 M`** | **`9.55 M`** | **`5.77 M`** | **`+3.78 M`** | **`+59` (`792`)** | **`158.71 M`** | **`814.6 K`** | **`2.29`** | **`927.3 K`** | **`176.6 K`** | **`13.47 M`** |
| **`head p512`** | **`69.24 M`** | **`61.52 M`** | **`25.05 M`** | **`7.72 M`** | **`46.89 M`** | **`9.58 M`** | **`5.68 M`** | **`+3.90 M`** | **`+58` (`792`)** | **`158.71 M`** | **`813.1 K`** | **`2.29`** | **`999.2 K`** | **`179.5 K`** | **`13.42 M`** |
| **`head p1024`** | **`69.09 M`** | **`61.49 M`** | **`25.07 M`** | **`7.60 M`** | **`46.74 M`** | **`9.48 M`** | **`5.70 M`** | **`+3.77 M`** | **`+58` (`792`)** | **`158.71 M`** | **`812.8 K`** | **`2.30`** | **`948.6 K`** | **`178.4 K`** | **`13.41 M`** |

### Paired Cold Wall-Time (`wf_bench --cpu 2 --reps 15 --repeat 2 --pair`, `sqlite3.c`)

| Placement | `base` after-self med | `head` after-self med | Ratio (`head/base`) | `head` after-other ratio | `base` RSS | `head` RSS | `head` Throughput |
|---|---:|---:|---:|---:|---:|---:|---:|
| `p0` | `22.763 ms` (`q1 22.743, q3 22.800`) | **`14.209 ms`** (`q1 14.176, q3 14.225`) | **`0.6242x`** | `0.6516x` | `75.4 MB` | **`45.5 MB`** | **`0.669 GB/s`** |
| `p512` | `22.693 ms` (`q1 22.649, q3 22.760`) | **`14.226 ms`** (`q1 14.211, q3 14.244`) | **`0.6269x`** | `0.6553x` | `75.4 MB` | **`45.5 MB`** | **`0.668 GB/s`** |
| `p1024` | `22.582 ms` (`q1 22.572, q3 22.652`) | **`14.196 ms`** (`q1 14.186, q3 14.212`) | **`0.6286x`** | `0.6569x` | `75.4 MB` | **`45.5 MB`** | **`0.670 GB/s`** |

## Real B2 K-RA Quality Gate (`wf_opt_b2_test --verify --iters 10`)

Both `base` and `head` count in-block `BUSTER_WF_PMOP_F_EDGE_MOVE` pmops honestly in `w_edge` and `fo_w_edge`, with identical B1 coverage parity (`sqlite3.c`: `2544/2544`, `lvm.c`: `32/32`, `raddbg_main.c`: `3401/3424` with the same 23 refusals).

| Corpus (`.wfir` verified) | Arm | `ir` rows | `w_mops` | `w_spills` | `w_edge` | **`w_spills + w_edge`** | `fo_w_spills + fo_w_edge` | `crit_stubs` | Delta (`w_spills + w_edge`) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3.wfir` (`2544` fns) | `base` | `283,579` | `9,038,235` | `950,467` | `943,385` | `1,893,852` | `786,064` | `1,371` | — |
| `sqlite3.wfir` (`2544` fns) | **`head`** | **`260,729`** | **`8,468,129`** | **`710,219`** | **`196,817`** | **`907,036`** | **`414,963`** | **`13`** | **`-52.1%` (`-47.2%` `fo`)** |
| `lvm.wfir` (`32` fns) | `base` | `17,455` | `7,637,919` | `877,285` | `870,621` | `1,747,906` | `23,249` | `96` | — |
| `lvm.wfir` (`32` fns) | **`head`** | **`17,066`** | **`7,195,436`** | **`638,144`** | **`168,602`** | **`806,746`** | **`11,788`** | **`0`** | **`-53.8%` (`-49.3%` `fo`)** |
| `raddbg.wfir` (`3401` fns) | `base` | `966,863` | `1,930,776,061` | `81,942,063` | `61,048,913` | `142,990,976` | `119,491,553` | `2,462` | — |
| `raddbg.wfir` (`3401` fns) | **`head`** | **`932,115`** | **`1,927,577,234`** | **`87,207,696`** | **`34,110,556`** | **`121,318,252`** | **`103,345,949`** | **`90`** | **`-15.2%` (`-13.5%` `fo`)** |

**Verified `WFIRBIN1` SHA-256 digests:**
- `base_sqlite3.wfir`: `cd97d20f5847d0c7d870fb05649171ea8101a0f5d26ac705588c6862144ca6d7` (`12,279,191 B`)
- `head_sqlite3.wfir`: `34afaab55fe77326c58a8d697c1b990276b955b5427c6683a84cbf6eb60f34c5` (`11,623,760 B`)
- `base_lvm.wfir`: `0cba8a4689a25beb9e2113631c3cbee2d5d1ba5d481a87d57ff3d5b8d6890628` (`690,598 B`)
- `head_lvm.wfir`: `2722ffd32ce8e6bebaa6cd70fa7c2a239ef01c1444140e7cff6102c4314f10c4` (`649,452 B`)
- `base_raddbg.wfir`: `e97ee30e47cf3a680eba81337a87fa00916a0b58a8cac816e048a16168b3ec6a` (`40,694,658 B`)
- `head_raddbg.wfir`: `f9f51a1483837343e6f90bf5decaf1c9314b28782cae6d8c240940ba00980d9e` (`40,506,398 B`)

## Multi-Corpus 9700X PMU (`p0`, `perf stat -r 3`)

| Corpus | Arm | `full` cyc:u | `fe_only` cyc:u | `Finalize` (`full - skip`) | `B1 Total` (`full - fe`) | `d_cyc:k` | `insns:u` | `bmiss:u` | `IPC` | `L1I` | `L2DC` | `OpC` |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `lua33` (33 units, `1092/1092`) | `base` | `120.35 M` | `88.17 M` | `8.99 M` | `32.18 M` | `+8.43 M` | `255.46 M` | `1553.0 K` | `2.12` | `1658.4 K` | `394.0 K` | `23.97 M` |
| `lua33` (33 units, `1092/1092`) | **`head`** | **`110.26 M`** | **`86.98 M`** | **`2.06 M`** (`4.36x`) | **`23.28 M`** (`-27.7%`) | **`+4.50 M`** (`-46.6%`) | **`237.45 M`** | **`1392.6 K`** | **`2.15`** | **`1568.9 K`** | **`388.2 K`** | **`22.30 M`** |
| `raddbg_main.c` (`--unity-lazy`, `3401/3424`) | `base` | `342.97 M` | `117.54 M` | `58.24 M` | `225.43 M` | `+25.77 M` | `927.33 M` | `2663.2 K` | `2.70` | `3442.2 K` | `1325.3 K` | `47.13 M` |
| `raddbg_main.c` (`--unity-lazy`, `3401/3424`) | **`head`** | **`255.79 M`** | **`112.98 M`** | **`17.76 M`** (`3.28x`) | **`142.81 M`** (`-36.6%`) | **`+14.97 M`** (`-41.9%`) | **`746.96 M`** | **`1766.5 K`** | **`2.92`** | **`3746.6 K`** | **`1004.8 K`** | **`39.86 M`** |
| `musl` (1,336 units¹) | `base` | `756.73 M` | `640.16 M` | `25.99 M` | `116.57 M` | `+68.38 M` | `2186.53 M` | `5039.4 K` | `2.89` | `8696.6 K` | `8112.2 K` | `118.86 M` |
| `musl` (1,336 units¹) | **`head`** | **`679.37 M`** | **`599.74 M`** | **`9.84 M`** (`2.64x`) | **`79.63 M`** (`-31.7%`) | **`+21.46 M`** (`-68.6%`) | **`1986.69 M`** | **`4283.3 K`** | **`2.92`** | **`7763.4 K`** | **`7775.0 K`** | **`105.82 M`** |

¹ `wf_opt_b1_test --batch` uses the default `64 KiB` `data_cap` on both `base` and `head`, so `musl/src/locale/iconv.c` (`~250 KiB` rodata) is skipped identically on both arms during batch PMU (`1,335/1,336` units, `2,284/2,888` fns, `v_fail=0`); `iconv.c` is verified singly (`13/14` fns, `verify_ok=1`, see `raw/logs/musl_head_verify.log`), and `wf_gates [musl]` compiles and verifies all `1,336/1,336` units under `buster-wf-opt -O2 --opt-verify`.

## Section Sizes, `vzeroupper` Audit & `-O0` Identity

- **`-O0` `wf_cc.o` SHA-256 (`base` == `head`):** `b79bbd1f59eeeec3e48c5b4ded598c47414ff1d609df203cfb2911701eb64f26` (`+0 B` delta across all 12 `.text*` sections; `0` diff in `nm -u`).
- **`wf_opt_cc.o`:**
  - `.text.wf_opt_b1`: `38,203 B (37.31 KiB)` -> **`22,536 B (22.01 KiB)`** (`-15,667 B`, **`-41.0%`**, **`0` `vzeroupper`s** vs `base` `31`).
  - `.text.wf_opt_ssa`: `31,554 B (30.81 KiB)` -> **`18,456 B (18.02 KiB)`** (`-13,098 B`, `-41.5%`, `18` `vzeroupper`s vs `base` `38`).
  - `.text.wf_opt_b1_cold`: `0 B` -> `105,126 B (102.66 KiB)`.
- **`wf_opt_b1_test.o`:**
  - `.text.wf_opt_b1`: `37,394 B (36.52 KiB)` -> **`22,620 B (22.09 KiB)`** (`-14,774 B`, `-39.5%`).
  - `.text.wf_opt_ssa`: `30,098 B (29.39 KiB)` -> **`18,645 B (18.21 KiB)`** (`-11,453 B`, `-38.1%`).

## Verification Gates Summary

- `wf_gates` (12/12 PASS on 9700X, `--arch znver5`):
  - Part 1 (`26.90s`): `build` (`14.39s`), `musl` (`1.95s` — `1,336/1,336` `-O2 --opt-verify`), `rad` (`6.25s` — `5/5` unity builds + `8/8` official RAD tests byte-equal, `#5994` zero fallback), `skip` (`0.08s`), `objcheck` (`4.20s` — `1,761` units O0/O2/`--opt-verify=FILE`, `12,034/12,906` fns verified).
  - Part 2 (`39.16s`): `self` (`10.02s`), `tile` (`0.19s`), `ctest` (`0.89s` — `220/220` `-O1/-O2/-O3 --opt-strict --opt-verify`), `sqlite` (`3.36s` — `sys0` + `cli14` byte-equal vs clang), `lua` (`2.38s` — `33u x 3` link orders `x 5` scripts), `opt` (`6.95s` — `5,252/5,252` B2 exec-verify over `1,761,347` inputs, B2 faults, T3.1 scans, `220/220` c-testsuite B1 IR+interp).
  - Part 3 (`18.47s`): `san` (`18.44s` — ASan+UBSan+LSan clean across all tests & corpora).
- `wf_opt_test` (M1a): ALL 16 TEST GROUPS PASS.
- `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release && BUSTER_HOST_ARCH=znver5 ./build.sh check-call-graph --config Release`: PASS (`0` disallowed cycles across all 23 TUs).
- `style check tools/ci/style-allowed.txt` (`0` failures, `0` allowlist reductions) & `single_return check` (`0` violations).

## Layout of Raw Evidence

- `scripts/run1_build.sh`, `scripts/run2_sqlite_3place.sh`, `scripts/run3_multicorpus_and_b2.sh`: exact reproducible scripts executed on `benchpress`.
- `raw/perf/*.json`: raw `perf stat -j` outputs for `-O0`, 3-placement `sqlite3.c` (`base` vs `head`, `fe_only`/`skip_fin`/`full`), and multi-corpus (`lua33`, `raddbg`, `musl`).
- `raw/bench_out/pair_base_vs_head_p{0,512,1024}.txt`: full paired cold wall-time sample tables from `wf_bench`.
- `raw/logs/`: `b2_quality.log`, `wf_opt_test.log`, `sqlite3_o0_perf_stages.txt`, `perf_top_head_{full,lower,bmiss}.txt`, `wf_gates_part{1,2,3_san}.log`, `check_call_graph.log`, `run{1,2,3}_env.log`, and corpus coverage logs.
- `raw/meta/`: `env.txt`, `sections_summary.txt`, `vzeroupper.txt`, `wf_cc_sha256.txt`, `readelf_*.txt`, `nmu_*.txt`, `lua33.list`, `musl1336.list`.
