# Wavefront `#5322` Step 0 — 7-Corpus Length-Bucket, `T1L` Conflict/Repeat & Live OOB Read Census (9700X)

Measurement record for [buster14a/buster#5322](https://github.com/buster14a/buster/issues/5322) (*Wavefront: `T1L` (`>24 B`) long-identifier 1-pass/2-way/repeat interning + fix OOB read in `wf_pp_intern_baked_zmm56`*), measured on stock `main` (`972214c823a577a34f2f395fe4cd633c82a9c16e`) on `benchpress` (AMD Ryzen 7 9700X, pinned to CPU 2, no SMT sibling online, exclusive lock held per individual run via `EXCLUSIVE_OWNER=agy-5322 ~/buster-fast-bench/exclusive.sh`).

## Verdict: SHIP PHASE A (LIVE OOB FIX) + GO FOR PHASE C (`T1L` REPEAT/RING/1-PASS OPTIMIZATION) · ROUTE `#5320` ZYDIS `T1M` MAJORITY (`+4.58 M` COLD / `81.6%` LOOKUPS) TO `#5220` & `#5215`

| Gate / Criterion (`#5322`) | Requirement | Measured Result (Ryzen 7 9700X, CPU 2) | Verdict |
|---|---|---|---|
| **Phase A — Live OOB Read (`c_wavefront_pp.c:316`)** | Always ship fix + ASan regression test | **1,900 / 3,781 (`50.25%`)** calls across the 7 corpora read **128 B past `eng->t1_long`** (`sl0 >= t1l_size`), with **0 / 3,781 (`0.00%`)** hit rate vs **2,662 / 3,781 (`70.4%`)** with fixed indexing | **SHIP IMMEDIATELY** |
| **Phase C Gate 1 — `T1L` Cycles on `raddbg_main.c`** | `T1L` (`25–56 B`) `>= 2.0 M` cycles on `raddbg_main.c` | Cold `buster-wf-cc-g`: **`wf_intern_batch_t1l = 2.053 M` cyc** alone + `~66%` of `wf_intern_l2` (`1.401 M` tot -> `~0.93 M`) = **`~2.98 M` cyc** (`~3.16 M` warm `buster-wf`: `2.018 M` batch + `~72%` of `1.583 M` L2) | **PASS (GO)** |
| **Phase C Gate 2 — `T1L` Conflicts + Repeats Share** | `>= 25%` of `T1L` lookups on `raddbg_main.c` | `raddbg_main.c`: **4-back MRU = `35.3%`** (`42,217 / 119,675`), **8-back = `62.2%`**, **whole-batch (`nm <= 64`) = `74.5%`** (`89,192`) + DM conflicts `2.08%` (`2,485`); `radbin` 4-MRU `41.6%`, `lnk` `36.4%`, `sqlite3` `25.9%` | **PASS (GO)** |
| **Architectural Takeaway for Phase C** | Distinguish 2-way vs 1-pass/MRU/ring | On `raddbg_main.c`, 2-way batch LRU at the same 512 KiB footprint saves only **`649` misses** (`12,423 -> 11,774`), whereas **eliminating same-batch duplicate misses** (`1,990` cold-dup + `958` conflict-dup = **`2,948` redundant `wf_intern_l2` calls** on `raddbg`, `1,259` on `radbin`, `1,370` on `lnk`) + **in-register MRU repeat skip** (`35.3%–62.2%` skip VAES + L2 probe!) + **removing the 128 B/ident `m_key512` spill/reload** dominate! A/B 1-way vs 2-way directly on 9700X. | **TARGET MRU + RING/1-PASS FIRST; A/B 2-WAY** |
| **Cross-Link to `#5220` & `#5215` (`#5320` Zydis `+8.23 M` `INTERN`)** | Split Zydis `INTERN` pool cleanly between `T1M` and `T1L` | Of Zydis's 20 tables (`557,627` `INTERN` ident lookups, `+8.23 M` warm `--perf-stages` / `+7.36 M` cold `INTERN` cycles): **`81.6%` (`454,971`) lookups & `+4.58 M` cold (`+4.39 M` warm) cycles sit in `T1M` (`9–24 B`)** — almost all in `wf_intern_batch_t1_2w` hits (`+4.34 M` cold)! **`T1L` (`25–56 B`)** holds `16.8%` (`93,716`) lookups & `+0.96 M` cold (`+1.58 M` warm) cycles (`wf_parse_ints_batch` `+1.00 M`, `wf_intern_block` `+0.66 M`, `T1S` `+0.16 M`). | **ROUTE `T1M` MAJORITY TO `#5220`/`#5215`** |

---

## 1. Probe Bit-Identity Verification (1,374 / 1,374 Objects)

The read-only census probe (`scripts/probe_5322.h`, applied via `scripts/apply_probe_5322.py` to stock `main` @ `972214c8`) produced **100% SHA-256 byte-identical `.o` outputs** against production `buster-wf-cc` across all 7 corpora (`raw/census_run.log`):

| Corpus | Units | Object Size / Verification | SHA-256 |
|---|---:|---:|---|
| `sqlite3.c` | 1 | 2,118,824 B (`cmp` OK) | `1b69db751b10492eb9095f652c317edc72f2738db545692ac38410c018eea89c` |
| `shell.c` | 1 | 743,064 B (`cmp` OK) | `9c9166df81ef0a91d2ab1c6e7179267c00f6061e1108d3bdd6ae05c941409fff` |
| `raddbg_main.c` | 1 | 9,607,640 B (`cmp` OK) | `39946a7b9c566ca3bedf9024e710d2d4c4f9f90afbc18492236a4a729430976b` |
| `radbin_main.c` | 1 | 1,651,920 B (`cmp` OK) | `5cb85008a9a683ed3c94c3d7bbb98cb8dbe4ebbdfae6a24b7a32ab4eef97b270` |
| `lnk.c` | 1 | 2,434,120 B (`cmp` OK) | `a1423d1f29c1621bcec6137cb0fb978b061b771091caf40c78e36af3f4e9630c` |
| `Lua 33` | 33 | 33 / 33 units (`diff -rq` OK) | 100% byte-identical |
| `musl 1,336` | 1,336 | 1,336 / 1,336 units (`diff -rq` OK) | 100% byte-identical |

---

## 2. Length-Bucket `INTERN` Lookups, Misses, and Cold 9700X Cycle Split (`summary_buckets.tsv`)

Cold user cycles are measured on unmodified production `buster-wf-cc-g` (`perf stat -r 5` × `perf record -e cycles:u -c 50003` over 10–40 cold runs, CPU 2):

| Corpus | `t1l_sz` | Total `INTERN` Lookups | `T1S` (`1–8 B`) Lookups / Misses / Cyc | `T1M` (`9–24 B`) Lookups / Misses / Cyc | `T1L` (`25–56 B`) Lookups / Misses / Batch+L2 Cyc | `>56 B` Lookups | `blk` / `ints` Cyc |
|---|---:|---:|---:|---:|---:|---:|---:|
| `raddbg_main.c` | 8,192 | 1,125,193 | 371,090 (33.0%) / 5,882 / 3.32 M | 634,421 (56.4%) / 40,877 / **11.44 M** | 119,675 (10.6%) / 12,423 / **2.05 M** + 1.40 M L2* | 7 | 1.92 M / 1.40 M |
| `radbin_main.c` | 8,192 | 248,172 | 168,845 (68.0%) / 3,547 / 1.64 M | 68,126 (27.5%) / 17,813 / 2.13 M | 11,199 (4.5%) / 4,734 / 0.35 M + 0.46 M L2 | 2 | 0.55 M / 0.21 M |
| `lnk.c` | 8,192 | 315,488 | 211,275 (67.0%) / 3,891 / 1.79 M | 90,103 (28.6%) / 21,022 / 2.55 M | 14,104 (4.5%) / 5,335 / 0.42 M + 0.42 M L2 | 6 | 0.66 M / 0.21 M |
| `sqlite3.c` | 2,048 | 263,046 | 207,487 (78.9%) / 4,269 / 1.63 M | 53,438 (20.3%) / 7,179 / 1.14 M | 2,121 (0.8%) / 684 / 0.10 M + 0.00 M L2 | 0 | 0.51 M / 0.19 M |
| `shell.c` | 2,048 | 62,812 | 49,324 (78.5%) / 2,247 / 0.58 M | 13,085 (20.8%) / 2,658 / 0.33 M | 403 (0.6%) / 161 / <0.01 M | 0 | 0.16 M / 0.06 M |
| `Lua 33` | 2,048 | 67,363 | 53,079 (78.8%) / 1,934 / 0.59 M | 14,077 (20.9%) / 2,116 / 0.28 M | 207 (0.3%) / 76 / <0.01 M | 0 | 0.15 M / <0.01 M |
| `musl 1,336` | 2,048 | 263,708 | 229,236 (86.9%) / 3,754 / 2.01 M | 33,496 (12.7%) / 3,019 / 0.69 M | 976 (0.4%) / 122 / <0.01 M | 0 | 1.22 M / 0.48 M |
| `raddbg_no_zydis_20` | 8,192 | 567,566 | 362,150 (63.8%) / 5,882 / 3.17 M | 179,450 (31.6%) / 40,583 / 6.86 M | 25,959 (4.6%) / 12,146 / 1.10 M + 1.50 M L2 | 7 | 1.26 M / 0.40 M |

\* Per DWARF call-graph (`raw/ibs_cg_raddbg_base.txt`, `raw/warm_wf_prof_raddbg_base.txt`), ~66% of cold `wf_intern_l2` (`~0.93 M` cyc) and ~72% of warm `wf_intern_l2` (`~1.14 M` cyc) come from `wf_intern_batch_t1l`, with the remainder from `wf_register_define*` and `wf_pp_intern_baked_zmm56`'s `1,912` buggy L2 fallbacks.

### Exact Decomposition of `#5320`'s Zydis 20-Table `INTERN` Delta (`raddbg_base` − `raddbg_no_zydis_20`)

Stubbing the exact 20 macro-bearing Zydis tables from `#5320` (19 flat-struct tables + `OPERAND_DEFINITIONS[]`, `11,016,826` source bytes removed) drops warm `--perf-stages` `INTERN` by **`+8.227 M` cycles (`20.404 M -> 12.177 M`, `+35.118 M` insns, `+316.6 K` L1D misses)** and cold user cycles by `+25.79 M` total (`162.95 M -> 137.16 M`). Splitting that exact delta across buckets:

| `INTERN` Component | Zydis Lookups Δ (% of 557,627) | Cold `buster-wf-cc-g` Cyc Δ | Warm `buster-wf` Cyc Δ | IBS Zero-Skid Ops Δ | Owner |
|---|---:|---:|---:|---:|---|
| **`T1M` (`9–24 B`) — `wf_intern_batch_t1_2w` + `resolve_t1_mask_cold`** | **`454,971` (`81.6%`)** | **`+4.581 M`** (`+4.342 M` hit loop + `+0.239 M` miss) | **`+4.389 M`** (`+4.148 M` + `+0.241 M`) | **`+1.61 M`** | **`#5220` / `#5215`** |
| **`T1L` (`25–56 B`) — `wf_intern_batch_t1l` (+ `wf_intern_l2`)** | **`93,716` (`16.8%`)** | **`+0.956 M`** (batch; `-0.094 M` L2 noise) | **`+1.575 M`** (`+1.308 M` batch + `+0.267 M` L2)* | **`+0.25 M`** | **`#5322`** |
| `wf_parse_ints_batch` (table integer literals) | — | `+1.004 M` | `+1.397 M` | `+0.36 M` | integer intern |
| `wf_intern_block` (64-tok bucket scan) | — | `+0.661 M` | `+0.554 M` | `+0.19 M` | intern scan |
| `T1S` (`1–8 B`) — `wf_intern_batch_t1s_4w` | `8,940` (`1.6%`) | `+0.156 M` | `-0.078 M` | `+0.22 M` | `#5243` |
| `> 56 B` (`gt56`) | `0` (`0.0%`) | `0.000 M` | `0.000 M` | `0.00 M` | — |

\* Note: `buster-wf` (`--perf-stages` / `--bench-warm`) initializes without `BUSTER_WF_INIT_UNITY`, giving `t1l_size = 2,048` instead of `buster-wf-cc`'s unity `8,192`, which explains the larger warm `T1L` + `L2` delta (`+1.575 M` warm vs `+0.956 M` cold). By Zydis table subset: the 19 flat-struct tables are `88.6%` `T1M` (`436,356`) / `11.4%` `T1L` (`56,197`), while `OPERAND_DEFINITIONS[]` is `57.7%` `T1L` (`37,519`) / `28.6%` `T1M` (`18,615`) / `13.7%` `T1S` (`8,940`).

---

## 3. `T1L` (`25–56 B`) Miss Breakdown & Shadow 2-Way Simulation (`summary_t1l_misses_repeats.tsv`)

Shadow 2-way simulations use the **exact same memory footprint** as stock 1-way `T1L` (`4,096` sets × 2 ways = `512 KiB` unity; `1,024` sets × 2 ways = `128 KiB` default):

| Corpus | `T1L` Lookups | Unique | Stock 1-Way DM Misses (%) | Cold First | Same-Batch Dup (Cold / Conf) | True DM Conflict | 2-Way Batch LRU Misses (Conf) | 2-Way Batch FIFO Misses | **2-Way 1-Pass LRU Misses (Conf)** | **2-Way 1-Pass FIFO Misses** |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `raddbg` | 119,675 | 8,273 | 12,423 (10.4%) | 7,948 | 1,990 / 958 (**2,948**) | 1,527 (1.28%) | 11,774 (1,836) | 11,816 | **9,159** (1,211) | 9,176 |
| `radbin` | 11,199 | 3,354 | 4,734 (42.3%) | 3,202 | 1,144 / 115 (**1,259**) | 273 (2.44%) | 4,483 (137) | 4,485 | **3,306** (104) | 3,306 |
| `lnk` | 14,104 | 3,950 | 5,335 (37.8%) | 3,733 | 1,266 / 104 (**1,370**) | 232 (1.64%) | 5,079 (80) | 5,090 | **3,785** (52) | 3,791 |
| `sqlite3` | 2,121 | 632 | 684 (32.2%) | 422 | 115 / 41 (**156**) | 106 (5.00%) | 590 (53) | 596 | **460** (38) | 464 |
| `shell` | 403 | 247 | 161 (40.0%) | 133 | 13 / 7 (20) | 8 (1.99%) | 153 (7) | 155 | 135 (2) | 136 |
| `Lua 33` | 207 | 76 | 76 (36.7%) | 76 | 0 / 0 (0) | 0 (0.00%) | 76 (0) | 76 | 76 (0) | 76 |
| `musl 1,336` | 976 | 104 | 122 (12.5%) | 104 | 17 / 0 (17) | 1 (0.10%) | 121 (0) | 121 | 104 (0) | 104 |

**Key structural discovery:**
- Direct-mapped conflict evictions alone are modest (`1.28%` of lookups on `raddbg`), and 2-way batch LRU eliminates only `649` misses on `raddbg` (`251` on `radbin`, `256` on `lnk`, `94` on `sqlite3`).
- By contrast, **same-batch duplicate misses** (unseen or evicted identifiers appearing multiple times inside one `nm <= 64` `wf_intern_batch_t1l` call before Loop 3 installs them!) cause **`2,948` redundant `wf_intern_l2` calls on `raddbg` (`23.7%` of all `T1L` misses), `1,259` on `radbin` (`26.6%`), and `1,370` on `lnk` (`25.7%`)**!
- 2-way FIFO (zero stores on way-1 hit) is virtually identical to 2-way LRU (`9,176` vs `9,159` misses on `raddbg`).

---

## 4. `T1L` Within-Batch & Within-Tile Repeat Rates (`summary_t1l_misses_repeats.tsv`)

| Corpus | `T1L` Lookups | Batches (`<=4` / `5–16` / `17–64`) | **1-Back** (%) | **4-Back MRU** (%) | **8-Back MRU** (%) | **Whole-Batch (`nm<=64`)** (%) | Tile-Carried 4-MRU (%) |
|---|---:|---|---:|---:|---:|---:|---:|
| `raddbg` | 119,675 | 2,882 (625 / 317 / 1,940) | 11,384 (9.5%) | **42,217 (35.3%)** | **74,410 (62.2%)** | **89,192 (74.5%)** | 43,937 (36.7%) |
| `radbin` | 11,199 | 689 (330 / 149 / 210) | 1,624 (14.5%) | **4,654 (41.6%)** | 5,116 (45.7%) | 5,385 (48.1%) | 4,743 (42.4%) |
| `lnk` | 14,104 | 755 (336 / 157 / 262) | 1,739 (12.3%) | **5,138 (36.4%)** | 5,824 (41.3%) | 6,358 (45.1%) | 5,240 (37.2%) |
| `sqlite3` | 2,121 | 238 (148 / 50 / 40) | 282 (13.3%) | **549 (25.9%)** | 620 (29.2%) | 667 (31.4%) | 552 (26.0%) |
| `shell` | 403 | 115 (98 / 13 / 4) | 46 (11.4%) | 62 (15.4%) | 71 (17.6%) | 79 (19.6%) | 62 (15.4%) |
| `Lua 33` | 207 | 120 (119 / 1 / 0) | 21 (10.1%) | 21 (10.1%) | 21 (10.1%) | 21 (10.1%) | 21 (10.1%) |
| `musl 1,336` | 976 | 213 (187 / 4 / 22) | 33 (3.4%) | 75 (7.7%) | 75 (7.7%) | 84 (8.6%) | 75 (7.7%) |
| `raddbg_no_zydis_20` | 25,959 | 1,383 (622 / 302 / 459) | 3,055 (11.8%) | **8,651 (33.3%)** | 9,881 (38.1%) | 10,909 (42.0%) | 8,872 (34.2%) |

Top hottest `T1L` identifiers on `raddbg_main.c` (`raw/census_raddbg.tsv`):
- `ZYDIS_OPERAND_VISIBILITY_EXPLICIT` (33 B): `6,809` lookups (`1` miss)
- `ZYDIS_OPERAND_ACTION_READ` (25 B): `4,949` lookups (`4` misses)
- `ZYDIS_MANDATORY_PREFIX_66` (25 B): `4,633` lookups (`1` miss)
- `ZYDIS_INSTRUCTION_ENCODING_EVEX` (31 B): `3,678` lookups (`1` miss)
- `ZYDIS_MASK_POLICY_ALLOWED` (25 B): `3,647` lookups (`1` miss)
- `ZYDIS_EVEX_STATIC_BROADCAST_NONE` (32 B): `3,568` lookups (`1` miss)
- `ZYDIS_MASK_OVERRIDE_DEFAULT` (27 B): `3,424` lookups (`1` miss)
- `ZYDIS_IVECTOR_LENGTH_DEFAULT` (28 B): `3,001` lookups (`12` DM misses -> `1` 2-way miss)

---

## 5. Live Out-Of-Bounds Read Audit of `wf_pp_intern_baked_zmm56` (`c_wavefront_pp.c:316`) (`summary_oob_audit.tsv`)

On stock `main`, `wf_pp_intern_baked_zmm56` shifts `(hash & eng->t1l_mask) << 1` on a `t1l_mask + 1`-entry array and loads `el0` and `el0 + 1` (128 bytes):

| Corpus | `t1l_size` | Total Calls (`padded` / `safe` / `paste ##`) | **Live OOB Reads (`sl0 >= t1l_size`)** | OOB % | Stock Hits (`el0` / `el1`) | Stock L2 Fallbacks | Would Hit (Fixed 1-Way) |
|---|---:|---|---:|---:|---:|---:|---:|
| `raddbg_main.c` | 8,192 | 1,912 (346 / 71 / 1,495) | **949** | **49.6%** | 0 / 0 | 1,912 (100%) | 1,288 (67.4%) |
| `radbin_main.c` | 8,192 | 1,084 (144 / 70 / 870) | **556** | **51.3%** | 0 / 0 | 1,084 (100%) | 829 (76.5%) |
| `lnk.c` | 8,192 | 715 (163 / 133 / 419) | **372** | **52.0%** | 0 / 0 | 715 (100%) | 499 (69.8%) |
| `sqlite3.c` | 2,048 | 8 (8 / 0 / 0) | **1** | **12.5%** | 0 / 0 | 8 (100%) | 5 (62.5%) |
| `shell.c` | 2,048 | 5 (4 / 1 / 0) | **4** | **80.0%** | 0 / 0 | 5 (100%) | 3 (60.0%) |
| `Lua 33` | 2,048 | 41 (2 / 39 / 0) | **7** | **17.1%** | 0 / 0 | 41 (100%) | 37 (90.2%) |
| `musl 1,336` | 2,048 | 16 (1 / 15 / 0) | **11** | **68.8%** | 0 / 0 | 16 (100%) | 1 (6.3%) |
| **7-Corpus Total** | — | **3,781** (668 / 329 / 2,784) | **1,900** | **50.25%** | **0 / 0 (0.0%)** | **3,781 (100%)** | **2,662 (70.4%)** |

---

## 6. Files in This Record

- `README.md` — this Step 0 report and Phase C decision-gate evaluation.
- `provenance.txt` — host, kernel, CPU, Clang 23.1.4, commit, binary SHA-256s, and 1,374/1,374 bit-identity hashes.
- `summary_buckets.tsv` — 7-corpus + `raddbg_no_zydis_20` length-bucket lookup/miss/cycle split.
- `summary_t1l_misses_repeats.tsv` — `T1L` DM miss breakdown, 2-way shadow simulations, and repeat rates.
- `summary_oob_audit.tsv` — `wf_pp_intern_baked_zmm56` call and OOB read counts.
- `SHA256SUMS` — SHA-256 manifest of all record files.
- `raw/` — per-corpus `census_*.tsv`, `census_run.log`, `build.log`, `ps_*.txt`, `cold_prof_*.txt`, `warm_wf_prof_*.txt`, `ibs_cg_*.txt`, and runner logs.
- `scripts/` — `probe_5322.h`, `apply_probe_5322.py`, `make_zydis_stub_5322.py`, `run_step0_5322.sh`, `run_step0_prof_5322.sh`.
