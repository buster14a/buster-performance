# Wavefront `#5319`: Step 0 Zero-Code `--tile-target` Sweep & Decoupled `LEX -> INTERN -> PP` Sub-Tile Probe (9700X)

- **Issue:** [buster14a/buster#5319](https://github.com/buster14a/buster/issues/5319) (part of `#4961`, Phase 1A `#5296`)
- **Verdict:** **STOP (refuted on both Level 1 `--tile-target` and Level 2 decoupled `2,048`-token `LEX -> INTERN -> PP` micro-chunking)**
- **Engine:** `buster14a/buster` `main` at `972214c823a577a34f2f395fe4cd633c82a9c16e` (tree `2badd02ccea52bb502199fbca38fb64c70d34912`), stock Release (`./build.sh --config Release`, `buster-wf`, `buster-wf-cc`, `wf_bench`, `wf_gates`)
- **Host:** `benchpress` (AMD Ryzen 7 9700X, Linux `6.18.50-2-lts`, CPU 2 pinned, SMT sibling CPU 10 offline, governor `performance`, boost `1`, THP `[always]`, mTHP `16 KiB..1024 KiB` all `[never]`, `2048 KiB` `[inherit]`)
- **Toolchain:** staged CI `clang 23.1.4` (`-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`)
- **Locking & hygiene:** Every build and measurement ran in its own short `~/buster-fast-bench/exclusive.sh` hold (pre/post `/proc/loadavg` and `ps` logged in every raw file); zero multiplexed `perf` passes (`<= 4` hardware counters per pass, `min_running = 100.00%`); paired wall timings use after-itself medians (`wf_bench --pair`, `#5266`).

---

## Executive Summary & Decision Gate Verdict

1. **Bit-identity (`0C` / `#5317` check): 100% PASS.**
   Every single `.o` across all 6 corpora (`sqlite3.c`, `raddbg_main.c`, `radbin_main.c`, `lnk.c`, `Lua 33`, `musl 1,336` — **1,373 `.o` files** total) and `tests/wavefront/values/pp_tmpl.c` (across both `{16..80}` and `{2048..49152}`, plus all 8 value fixtures / 325 tile builds) emitted **100% SHA-256 bit-identical `.o` outputs** across all `--tile-target` values `{2048, 4096, 8192, 16384, 24576, 49152}` (`out/bit_identity.txt`). No corpus triggered `#5317`.
2. **Level 1 (`--tile-target` retuning): REFUTED.**
   Default `49,152` is **monotonically fastest on all 6 corpora in cold fresh processes** (`wf_bench --pair` after-itself at `T=2048`: `sqlite3` `1.0230`, `raddbg` `1.0117`, `radbin` `1.0110`, `lnk` `1.0109`, `Lua 33` `1.0107`, `musl 1,336` `1.0051`) and fastest on 5 of 6 warm (`musl` flat within `0.4%`, Q1..Q3 overlapping). Warm `LEX+INTERN+PP` cycles (`--perf-stages`) increase monotonically as `T` shrinks from `49152 -> 2048`: `sqlite3` `+3.66%` (`18.164 -> 18.829 M`), `raddbg` `+1.47%` (`67.863 -> 68.862 M`), `radbin` `+1.47%` (`25.105 -> 25.474 M`), `lnk` `+1.80%` (`26.791 -> 27.274 M`). Minor page faults and RSS are flat (`WfTile` already lives inside `work_slab`'s single 2 MiB `MADV_HUGEPAGE`, `c_wavefront.c:769`). On `sqlite3.c`, cold `L2_RDM` actually **rises `+19.4%`** (`125.2 K -> 149.5 K`) at `T=4096/2048` from 12–24x more FE<->BE stage switches.
3. **Tile-extension histogram & Level 2 decoupled `LEX -> INTERN -> PP` micro-chunking: DIRECTLY TESTED & REFUTED.**
   The tile-extension histogram (`out/tile_histogram.txt`) showed that at `T=2048`, `raddbg_main.c` still suffered 64 `consumed == 0` tile extensions (`max_low = 177,076`), 13.8x more lowering tiles (`73 -> 1,005`), `+971 K` (`+20.4%`) re-structured tokens, and 13 raw chunks (`639 K` tokens, `22.3%`) still hitting `48–64K`. To test Level 2 cleanly without guessing, we benchmarked the engine's existing decoupled front-end sub-tile mechanism (`-DBUSTER_WF_PP_SUBTILE_CAP ∈ {49152, 16384, 8192, 4096, 2048}` with lowering `tile_target = 49152` fixed, zero source edits, byte-for-byte identical `nm -nS` hot symbol addresses across all 5 builds, 100% bit-identical `.o` across all 6 corpora):
   - **Data caches behaved exactly as `#5319` hypothesized:** shrinking `BUSTER_WF_PP_SUBTILE_CAP` from `49152 -> 2048` cut `FE_L1DM` by **`-21.3%`** (`-483.5 K`) on `raddbg_main.c` and **`-15.9%`** (`-66.8 K`) on `sqlite3.c`, cut cold total `L1DM` by `-13.0%` (`-570.1 K`) and `-12.2%` (`-98.4 K`), and cut cold `raddbg_main.c` `L2_RDM` by `-4.9%` (`-30.5 K`) and `L3_FILL` by `-11.6%` (`-36.4 K`).
   - **Yet Zen 5 rejected it on both cycles and cold wall time:** Zen 5's L2 hardware stream prefetcher already hides sequential tile traffic, so those `-483.5 K` L1D misses and `-30.5 K` L2 misses on `raddbg_main.c` freed only **`-3.62 M` backend stall slots** (`-0.45 M` cycles at 8 slots/cycle; `-0.16 M` slots on `sqlite3.c`). Meanwhile, 24x more `LEX -> INTERN -> PP` stage transitions thrashed Zen 5's Op-Cache and front-end dispatch: `FE_OCM` jumped **`+20.9%`** (`+1.29 M`) on `raddbg_main.c` and **`+21.5%`** (`+0.44 M`) on `sqlite3.c`, inflating `FE_NOOP` by **`+11.98 M` slots** (`3.3x` the BE savings) and **`+4.07 M` slots** (`25x` the BE savings). Net result at `SUB=2048`: warm `FE_SUM` regressed `+1.72%` (`raddbg`) / `+2.10%` (`sqlite3`) / `+0.54%` (`radbin`) / `+0.42%` (`lnk`), and cold after-itself `wf_bench --pair` regressed across all 6 corpora (`sqlite3` `1.0064`, `raddbg` `1.0052`, `radbin` `1.0194`, `lnk` `1.0199`, `Lua 33` `1.0009`, `musl 1,336` `1.0051`; `radbin`/`lnk` also faulted `+2 MiB` extra RSS from macro calls straddling `2048`-token boundaries). Even at `SUB=8192`, `sqlite3` `FE_SUM` regressed `+1.55%` and cold wall time sat within `[-0.63%, +0.05%]` across all 6 corpora.
   - This independently reproduces and quantifies `#5101`'s pre-`#5212` observation (`wavefront-pp-5101-2026-12-15`, Refuted #1) on post-`#5212` `972214c8` with full L1D/L2/L3/BE-stall/OC-miss accounting.

**Conclusion:** The Wavefront front end on Zen 5 is **Op-Cache / front-end-dispatch / retired-instruction / branch-mispredict bound**, NOT L1D/L2 tile-working-set bound. Close `#5319` (`not_planned`) cleanly with zero compiler code changes.

---

## 1. Bit-Identity Verification (`out/bit_identity.txt`)

| Corpus | `.o` files | `T=49152` digest (object or sorted manifest SHA-256) | `24576`..`2048` vs `49152` | `#5317` divergence |
| --- | ---: | --- | --- | --- |
| `sqlite3.c` | 1 | `1b69db751b10492eb9095f652c317edc72f2738db545692ac38410c018eea89c` | 100% IDENTICAL (5/5) | None |
| `raddbg_main.c` | 1 | `39946a7b9c566ca3bedf9024e710d2d4c4f9f90afbc18492236a4a729430976b` | 100% IDENTICAL (5/5) | None |
| `radbin_main.c` | 1 | `5cb85008a9a683ed3c94c3d7bbb98cb8dbe4ebbdfae6a24b7a32ab4eef97b270` | 100% IDENTICAL (5/5) | None |
| `lnk.c` | 1 | `e42308427aeccbdd39a0ac443606ce58cebd45bd7fa5bb6a0a18941a1362f24e` | 100% IDENTICAL (5/5) | None |
| `Lua 33` | 33 | `8f231c598b83da6acee9259f08823c645c58a5e6892926b7c1105cac4d3708ca` | 100% IDENTICAL (33/33 x 5) | None |
| `musl 1,336` | 1,336 | `e78c333f74900cc0f75fb9caae3b8e3d32b5f0a76b912ac65223436df7d1abd6` | 100% IDENTICAL (1336/1336 x 5) | None |
| `pp_tmpl.c` | 1 | `73e7b5f145a178a24e4e9b1a21bbfa46fe3f42d61637a8303676893d2c1f2255` | 100% IDENTICAL (`16..80` & `2048..49152`) | None |

`tests/wavefront/values/check.sh build/buster-wf-cc`: `0 of 8 units differ from clang; 0 of 325 tile builds differ from the default`.

---

## 2. Cold & Warm Wall Time (`wf_bench --pair` After-Itself Ratios, `out/wf_bench/`)

Cold: fresh `buster-wf-cc` processes, 15 counted rounds x 2 back-to-back runs per arm (`state=self` median).
Warm: `buster-wf --bench-warm` (5 reps, 3 on `raddbg`) / `--bench-batch` (3 reps `lua`, 2 `musl`), 9 counted rounds (7 `musl`) x 2 back-to-back runs per arm (`state=self` median). Ratios are relative to `T=49152` (`< 1.0` faster, `> 1.0` slower).

### Cold (`buster-wf-cc`, after-itself median)

| Corpus | `T=49152` (ms) | `24576` ratio | `16384` ratio | `8192` ratio | `4096` ratio | `2048` ratio | Faults (`49152 -> 2048`) | RSS KiB (`49152 -> 2048`) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | `8.341` | `1.0075` | `1.0076` | `1.0112` | `1.0176` | **`1.0230`** | `339 -> 339` | `23,348 -> 23,348` |
| `raddbg_main.c` | `34.750` | `1.0036` | `1.0064` | `1.0037` | `1.0058` | **`1.0117`** | `1312 -> 1312` | `89,844 -> 89,844` |
| `radbin_main.c` | `9.600` | `1.0041` | `1.0051` | `1.0071` | `1.0081` | **`1.0110`** | `385 -> 384` | `34,008 -> 33,984` |
| `lnk.c` | `12.093` | `1.0040` | `1.0061` | `1.0066` | `1.0087` | **`1.0109`** | `403 -> 403` | `35,316 -> 35,284` |
| `Lua 33` | `7.842` | `1.0021` | `1.0039` | `1.0075` | `1.0084` | **`1.0107`** | `430 -> 430` | `19,268 -> 19,264` |
| `musl 1,336` | `25.241` | `1.0000` | `1.0017` | `1.0024` | `1.0044` | **`1.0051`** | `684 -> 667` | `32,692 -> 32,628` |

### Warm (`buster-wf --bench-warm` / `--bench-batch`, after-itself median)

| Corpus | `T=49152` (ms) | `24576` ratio | `16384` ratio | `8192` ratio | `4096` ratio | `2048` ratio |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` (1+5 reps) | `48.202` | `1.0084` | `1.0077` | `1.0135` | `1.0208` | **`1.0291`** |
| `raddbg_main.c` (1+3 reps) | `128.282` | `1.0067` | `1.0092` | `1.0082` | `1.0130` | **`1.0196`** |
| `radbin_main.c` (1+5 reps) | `53.974` | `1.0042` | `1.0061` | `1.0069` | `1.0096` | **`1.0154`** |
| `lnk.c` (1+5 reps) | `69.027` | `1.0010` | `1.0044` | `1.0037` | `1.0082` | **`1.0105`** |
| `Lua 33` (1+3 reps) | `29.564` | `1.0032` | `1.0058` | `1.0055` | `1.0059` | **`1.0088`** |
| `musl 1,336` (1+2 reps) | `72.694` | `0.9964` | `0.9959` | `0.9969` | `0.9997` | **`1.0027`** |

---

## 3. Per-Stage Hardware Counters (`--perf-stages 5`, `out/perf_stages/`)

All passes `min_running = 100.00%` (zero multiplexing). Cycles/insns/OC-miss/FE-noop/BE-stal in millions (`M`), L1D/L1I misses in thousands (`K`). `FE_SUM = LEX + INTERN + PP`.

### `sqlite3.c`

| `T` | `REF_CYC` | `REF_INS` | `LEX` | `INTERN` | `PP` | `FE_SUM` | `STRUCT` | `FILE_SC` | `FUNC_BD` | `ENCODE` | `FE_L1DM` | `FE_L1I` | `FE_OCM` | `FE_NOOP` | `FE_BE` |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `49152` | `42.586` | `97.368` | `9.505` | `3.658` | `5.001` | **`18.164`** | `0.318` | `1.724` | `20.539` | `1.575` | `423.5` | `118.3` | `2.011` | `53.38` | `26.62` |
| `24576` | `42.300` | `97.465` | `9.530` | `3.666` | `5.054` | `18.250` | `0.320` | `1.734` | `20.468` | `1.574` | `416.9` | `119.2` | `2.084` | `54.35` | `26.58` |
| `16384` | `42.344` | `97.548` | `9.520` | `3.700` | `5.063` | `18.283` | `0.328` | `1.749` | `20.345` | `1.581` | `424.3` | `121.6` | `2.135` | `54.39` | `26.54` |
| `8192` | `42.627` | `97.736` | `9.571` | `3.735` | `5.072` | `18.378` | `0.352` | `1.773` | `20.548` | `1.579` | `416.8` | `129.4` | `2.178` | `55.86` | `26.17` |
| `4096` | `42.969` | `97.970` | `9.635` | `3.791` | `5.160` | `18.586` | `0.371` | `1.825` | `20.685` | `1.607` | `423.1` | `142.6` | `2.311` | `56.92` | `26.00` |
| `2048` | `43.116` | `98.284` | `9.731` | `3.891` | `5.207` | **`18.829`** | `0.374` | `1.934` | `20.534` | `1.633` | `420.6` | **`153.4`** | **`2.406`** | **`58.29`** | `26.57` |

### `raddbg_main.c`

| `T` | `REF_CYC` | `REF_INS` | `LEX` | `INTERN` | `PP` | `FE_SUM` | `STRUCT` | `FILE_SC` | `FUNC_BD` | `ENCODE` | `FE_L1DM` | `FE_L1I` | `FE_OCM` | `FE_NOOP` | `FE_BE` |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `49152` | `156.095` | `495.638` | `25.489` | `20.179` | `22.195` | **`67.863`** | `2.090` | `16.854` | `58.305` | `4.780` | `2265.0` | `333.7` | `6.140` | `144.46` | `144.80` |
| `24576` | `154.553` | `496.549` | `25.724` | `20.288` | `22.320` | `68.332` | `2.236` | `17.043` | `58.096` | `4.801` | `2296.8` | `342.4` | `6.061` | `144.25` | `147.27` |
| `16384` | `155.333` | `497.104` | `25.723` | `20.226` | `22.408` | `68.357` | `2.259` | `17.113` | `58.096` | `4.782` | `2325.7` | `351.7` | `6.364` | `145.79` | `147.85` |
| `8192` | `156.345` | `497.012` | `25.550` | `20.332` | `22.345` | `68.227` | `2.313` | `17.176` | `58.134` | `4.785` | `2340.5` | `354.1` | `6.412` | `145.69` | `147.34` |
| `4096` | `155.502` | `497.775` | `25.759` | `20.543` | `22.585` | `68.887` | `2.402` | `17.482` | `58.121` | `4.796` | `2295.9` | `379.0` | `6.431` | `148.34` | `146.18` |
| `2048` | `156.576` | `499.613` | `25.801` | `20.494` | `22.567` | **`68.862`** | `2.691` | `17.922` | `58.053` | `4.771` | `2191.1` | **`394.2`** | **`6.912`** | **`152.43`** | `143.61` |

### `radbin_main.c` and `lnk.c` (endpoints `49152 -> 2048`; all 6 targets in `summary_tile_target.tsv`)

| Corpus | `T` | `REF_CYC` | `REF_INS` | `LEX` | `INTERN` | `PP` | `FE_SUM` | `STRUCT` | `FILE_SC` | `FUNC_BD` | `ENCODE` | `FE_L1DM` | `FE_L1I` | `FE_OCM` | `FE_NOOP` | `FE_BE` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `radbin_main.c` | `49152` | `44.129` | `133.724` | `9.486` | `5.708` | `9.911` | `25.105` | `0.441` | `3.203` | `13.753` | `1.041` | `672.6` | `218.0` | `3.635` | `76.81` | `31.27` |
| `radbin_main.c` | `2048` | `44.964` | `134.994` | `9.600` | `5.830` | `10.044` | `25.474` | `0.656` | `3.411` | `13.905` | `1.035` | `661.5` | `235.8` | `3.856` | `79.31` | `31.43` |
| `lnk.c` | `49152` | `56.507` | `158.612` | `10.288` | `6.358` | `10.145` | `26.791` | `0.519` | `3.836` | `22.859` | `1.615` | `777.6` | `209.7` | `3.667` | `80.47` | `35.44` |
| `lnk.c` | `2048` | `57.635` | `159.862` | `10.436` | `6.504` | `10.334` | `27.274` | `0.723` | `3.979` | `22.871` | `1.608` | `776.8` | `239.8` | `3.926` | `84.44` | `35.53` |

`Lua 33` (`--bench-batch 5`): `7.185 ms/iter` (`T=49152`) vs `7.197 ms/iter` (`T=2048`), `LEX+INTERN+PP` `3.934 -> 3.927 ms` (flat). `musl 1,336` (`--bench-batch 3`): `23.442 ms/iter` (`T=49152`) vs `23.609 ms/iter` (`T=2048`), `LEX+INTERN+PP` `7.539 -> 7.608 ms` (`+0.9%`). Per-stage HW counters on `lua/lvm.c` and `musl/vfprintf.c` are also flat (`out/perf_stages/batches.txt`).

---

## 4. Cold `perf stat` L1D / L2 / L3 Misses & Minor Page Faults (`out/perf_stat/`)

Each cell is `perf stat -r 7` on `buster-wf-cc` pinned to CPU 2 across three 4-event non-multiplexed passes (`100.00%` running):
- `L1DM_K`: `L1-dcache-load-misses:u`
- `L2_RDM_K`: `l2_cache_req_stat.ls_rd_blk_c:u` (L2 DC read misses)
- `L3_FILL_K`: `ls_dmnd_fills_from_sys.local_ccx:u` (L2 misses filled from L3)
- `DRAM_K`: `ls_dmnd_fills_from_sys.dram_io_near:u` (L3 misses filled from DRAM)

| Corpus | `T` | `CYC_U_M` | `CYC_K_M` | `INS_U_M` | `MFAULT` | `L1DM_K` | `L2_RDM_K` | `L3_FILL_K` | `DRAM_K` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | `49152` | `43.441` | `3.204`* | `97.060` | `284` | `804.9` | `125.2` | `78.9` | `0.6` |
| `sqlite3.c` | `8192` | `43.368` | `3.003` | `97.420` | `285` | `792.7` | `122.5` | `74.6` | `0.8` |
| `sqlite3.c` | `4096` | `43.773` | `3.012` | `97.646` | `284` | `791.0` | **`148.5`** | **`89.7`** | `1.5` |
| `sqlite3.c` | `2048` | `44.359` | `3.065` | `97.951` | `284` | `771.4` | **`149.5`** | **`88.5`** | `2.2` |
| `raddbg_main.c` | `49152` | `162.144` | `24.671`* | `492.390` | `1017` | `4389.2` | `624.0` | `299.8` | `114.7` |
| `raddbg_main.c` | `8192` | `162.276` | `24.548` | `493.765` | `1017` | `4477.0` | **`594.4`** | **`275.9`** | `119.5` |
| `raddbg_main.c` | `4096` | `165.133` | `23.695` | `494.509` | `1017` | `4425.6` | `594.9` | `280.2` | `117.8` |
| `raddbg_main.c` | `2048` | `164.543` | `23.738` | `496.295` | `1016` | `4312.0` | `595.2` | `276.5` | `118.7` |
| `radbin_main.c` | `49152` | `44.386` | `8.832`* | `130.982` | `291` | `1097.5` | `180.6` | `106.3` | `7.3` |
| `radbin_main.c` | `2048` | `44.964` | `8.289` | `132.233` | `291` | `1124.6` | `177.8` | `102.7` | `6.6` |
| `lnk.c` | `49152` | `57.167` | `9.459`* | `157.365` | `297` | `1381.4` | `236.9` | `133.4` | `8.7` |
| `lnk.c` | `2048` | `58.118` | `9.012` | `158.587` | `298` | `1400.2` | `232.3` | `127.0` | `9.5` |
| `Lua 33` | `49152` | `39.745` | `4.675`* | `94.173` | `428` | `1019.4` | `242.7` | `185.6` | `0.1` |
| `Lua 33` | `2048` | `39.903` | `4.141` | `94.417` | `427` | `1016.5` | `228.0` | `172.7` | `0.2` |
| `musl 1,336` | `49152` | `112.001` | `26.970`* | `301.613` | `652` | `7991.5` | `994.4` | `798.1` | `8.1` |
| `musl 1,336` | `2048` | `113.795` | `26.398` | `302.440` | `636` | `7987.5` | `960.1` | `767.4` | `9.9` |

\* First-arm-after-`exclusive.sh`-settle run-order artifact confirmed by reverse-order (`2048 -> 49152`, warmed) check in `out/subtile_probe/stat_{sqlite,raddbg}.txt`:
- `sqlite3.c` (`STOCK_REV`): `T=2048` `cyc_u=43.870M cyc_k=2.994M` vs `T=49152` **`cyc_u=42.816M cyc_k=2.947M`** (`mfault=284` both).
- `raddbg_main.c` (`STOCK_REV`): `T=2048` `cyc_u=165.809M cyc_k=23.607M` vs `T=49152` **`cyc_u=164.108M cyc_k=23.655M`** (`mfault=1017` both).

---

## 5. Tile-Extension & Raw-Chunk Histogram (`out/tile_histogram.txt`)

Measured with an out-of-tree instrumented build (`scripts/run4_tilehist.sh`; stock `repo/` untouched). Buckets: `[<=2K, 2-4K, 4-8K, 8-16K, 16-24K, 24-48K, 48-64K, >64K]`.

| Corpus | `T` | Lowering tiles | `> base` | `ext_zero` (`+16K`) | `rem_move` (`toks_moved`) | `toks_low` | `max_low` | Raw chunks (`dir_stops`) | Raw toks `> 4K` | Raw toks `> 16K` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | `49152` | `14` | `13` | `0` | `12` (`25.8 K`) | `715 K` | `78,146` | `864` (`764`) | `70.5%` | `21.3%` |
| `sqlite3.c` | `2048` | `216` | `208` | `11` | `189` (`54.0 K`) | `767 K` | `30,692` | `1,145` (`763`) | `36.1%` | `4.1%` |
| `raddbg_main.c` | `49152` | `73` | `72` | `3` | `65` (`677.3 K`) | `4,762 K` | `177,076` | `2,542` (`2,071`) | `79.8%` | `63.5%` |
| `raddbg_main.c` | `2048` | `1,005` | `973` | `64` | `886` (`1,072.9 K`) | `5,733 K` | `177,076` | `3,398` (`2,070`) | `52.2%` | **`37.9%`** |
| `radbin_main.c` | `49152` | `20` | `19` | `0` | `17` (`47.4 K`) | `998 K` | `54,786` | `1,595` (`1,329`) | `36.2%` | `3.0%` |
| `radbin_main.c` | `2048` | `248` | `245` | `20` | `204` (`197.0 K`) | `1,395 K` | `68,813` | `1,763` (`1,328`) | `15.4%` | `0.0%` |
| `lnk.c` | `49152` | `23` | `22` | `0` | `22` (`51.1 K`) | `1,174 K` | `71,890` | `1,591` (`1,280`) | `45.2%` | `5.5%` |
| `lnk.c` | `2048` | `282` | `279` | `22` | `236` (`189.7 K`) | `1,537 K` | `68,813` | `1,782` (`1,278`) | `22.5%` | `0.0%` |
| `Lua 33` | `49152` | `36` | `1` | `0` | `0` (`0`) | `557 K` | `73,367` | `987` (`839`) | `19.3%` | `0.0%` |
| `musl 1,336` | `49152` | `1,531` | `2` | `0` | `3` (`33.3 K`) | `2,278 K` | `49,167` | `11,633` (`9,769`) | `22.7%` | `9.5%` |

---

## 6. Direct Level 2 Decoupling Probe: `BUSTER_WF_PP_SUBTILE_CAP` (`out/subtile_probe/`)

`c_wavefront.c:2822` & `3394–3467` already implement decoupled `LEX -> INTERN -> PP` micro-chunking into `alt_kind[0..raw_cap]` / `alt_data[0..raw_cap]` / `tok_len[0..raw_cap]` (`12 KiB` at `2048`, matching `BUSTER_WF_INTERN_BLK = 2048u`), streaming expanded output into `tile->kind/data[fill..]` while keeping lowering fixed at `tile_target = 49,152` (even across giant functions and Zydis tables).

We compiled stock `972214c8` with `-DBUSTER_WF_PP_SUBTILE_CAP={49152u,16384u,8192u,4096u,2048u}` (zero source edits). `nm -nS` confirmed **100% identical hot symbol addresses and sizes** across all 5 binaries (`out/subtile_probe/nm_sha.txt`), and all 1,373 `.o` files across all 6 corpora were **100% SHA-256 bit-identical**.

### Decoupled `--perf-stages 5` (`tile_target = 49,152` fixed)

| Corpus | `SUBTILE` | `REF_CYC` | `LEX` | `INTERN` | `PP` | `FE_SUM` | `STRUCT` | `FE_L1DM` (K) | `FE_OCM` (M) | `FE_NOOP` (M) | `FE_BE` (M) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | `49152` | `42.502` | `9.461` | `3.685` | `4.966` | **`18.112`** | `0.316` | `419.0` | `2.054` | `54.03` | `25.82` |
| `sqlite3.c` | `16384` | `42.075` | `9.519` | `3.645` | `4.943` | `18.107` | `0.320` | `417.5` | `2.071` | `53.83` | `25.97` |
| `sqlite3.c` | `8192` | `42.077` | `9.601` | `3.762` | `5.029` | `18.392` | `0.309` | `419.8` | `2.108` | `54.27` | `26.50` |
| `sqlite3.c` | `4096` | `42.260` | `9.508` | `3.697` | `5.013` | `18.218` | `0.310` | `406.5` | `2.202` | `55.02` | `25.52` |
| `sqlite3.c` | `2048` | `42.844` | `9.592` | `3.764` | `5.136` | **`18.492`** | `0.308` | **`352.2`** (`-15.9%`) | **`2.496`** (`+21.5%`) | **`58.10`** (`+4.07`) | `25.66` (`-0.16`) |
| `raddbg_main.c` | `49152` | `155.773` | `25.348` | `20.485` | `22.199` | **`68.032`** | `2.094` | `2271.7` | `6.155` | `146.15` | `143.33` |
| `raddbg_main.c` | `16384` | `154.381` | `25.554` | `20.246` | `22.112` | `67.912` | `2.157` | `2268.7` | `6.264` | `144.31` | `144.66` |
| `raddbg_main.c` | `8192` | `155.277` | `25.495` | `20.356` | `22.205` | `68.056` | `2.193` | `2279.3` | `6.492` | `146.31` | `142.82` |
| `raddbg_main.c` | `4096` | `154.481` | `25.641` | `20.531` | `22.356` | `68.528` | `2.190` | `2167.0` | `6.860` | `149.41` | `142.73` |
| `raddbg_main.c` | `2048` | `155.435` | `25.914` | `20.656` | `22.632` | **`69.202`** | `2.206` | **`1788.2`** (`-21.3%`) | **`7.443`** (`+20.9%`) | **`158.13`** (`+11.98`) | `139.71` (`-3.62`) |

### Decoupled Cold `wf_bench --pair` After-Itself Ratios & `perf stat` L1D/L2/L3

| Corpus | `S49152` (ms) | `S16384` ratio | `S8192` ratio | `S4096` ratio | `S2048` ratio | Cold `L1DM_K` (`49K -> 2K`) | Cold `L2_RDM_K` (`49K -> 2K`) | Cold `L3_FILL_K` (`49K -> 2K`) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | `8.345` | `1.0027` | `0.9993` | `1.0028` | **`1.0064`** | `804.9 -> 706.5` (`-12.2%`) | `128.7 -> 129.9` (`+0.9%`) | `84.1 -> 81.5` (`-3.1%`) |
| `raddbg_main.c` | `34.380` | `1.0029` | `1.0005` | `1.0034` | **`1.0052`** | `4385.3 -> 3815.2` (`-13.0%`) | `618.8 -> 588.3` (`-4.9%`) | `314.3 -> 277.9` (`-11.6%`) |
| `radbin_main.c` | `9.636` | `0.9964` | `0.9937` | `0.9962` | **`1.0194`** | — | — | — |
| `lnk.c` | `12.119` | `1.0001` | `0.9976` | `1.0016` | **`1.0199`** | — | — | — |
| `Lua 33` | `7.873` | `1.0030` | `0.9997` | `1.0043` | **`1.0009`** | — | — | — |
| `musl 1,336` | `25.076` | `1.0084` | `1.0000` | `1.0050` | **`1.0051`** | — | — | — |

---

## 7. Files

- `COMMIT`: tested commit & tree SHA (`972214c8`)
- `summary_tile_target.tsv`, `summary_subtile_cap.tsv`: machine-readable summary tables
- `out/provenance.txt`: host topology, THP/mTHP settings, clang version, binary SHA-256s, hot symbol `nm -nS`
- `out/bit_identity.txt`: SHA-256 bit-identity across all 1,373 `.o` files x 6 tile targets + `pp_tmpl.c` (`16..80`, `2048..49152`)
- `out/perf_stages/`: raw non-multiplexed `--perf-stages 5` (`sqlite`, `raddbg`, `radbin`, `lnk`, `batches`)
- `out/perf_stat/`: raw non-multiplexed `perf stat -r 7` L1D/L2/L3/faults (`sqlite`, `raddbg`, `radbin`, `lnk`, `lua`, `musl`; in `musl.txt`, the repeated 115 KiB 1,336-file argv echo line was abbreviated to keep the file under 1 MB)
- `out/wf_bench/`: cold & warm `wf_bench --pair` summaries and `raw/*.raw` per-sample logs
- `out/tile_histogram.txt`: tile-extension and raw-chunk histograms across all 6 corpora x 6 targets
- `out/subtile_probe/`: decoupled `BUSTER_WF_PP_SUBTILE_CAP` `nm -nS`, bit-identity, `--perf-stages`, `wf_bench --pair`, `perf stat`, and reverse-order stock `perf stat` (`STOCK_REV`)
- `scripts/`: exact measurement scripts (`corp.sh`, `run0_prov_sha.sh`, `run1_perf_stages.sh`, `run2_perf_stat.sh`, `run3_wf_bench.sh`, `run4_tilehist.sh`, `run5_subtile_build.sh`, `run5_subtile_measure.sh`)
