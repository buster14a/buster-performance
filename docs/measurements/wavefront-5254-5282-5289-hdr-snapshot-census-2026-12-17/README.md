# Wavefront Pre-Build Header Snapshot Census (#5254, #5282, #5289)

Measurement-only pre-build census on the locked Ryzen 7 9700X (`benchpress`, CPU 2 pinned, CPU 10 SMT sibling offline, 100.00% `perf` running share across every run) against stock `buster14a/buster` `main` (`e994f0063e567c44ce8ab0da8df041ca8ed90134`), evaluating:

- **#5254** (`.wfh` binary post-`FILE_SCOPE` header preamble snapshot)
- **#5282** (`.wfcache` cross-process compositional per-header token/macro cache)
- **#5289** (`#pragma wavefront import_decls` opt-in binary declaration interface)

Zero production changes were made to `buster14a/buster`. All probe binaries produced **100% SHA-256 byte-identical `.o` outputs** vs stock `buster-wf-cc` across all **1,375/1,375** compilation units (`raw/bit_identity.log`, `raw/warm_bit_identity.log`).

---

## Executive Verdicts & Decision Gates

Gate criterion: **GO** for `#5254` / `#5282` iff headers account for `>= 25%` of cold compile cycles **AND** `statx()` + binary restore is `>= 3×` faster than cold header compilation, saving `>= 20%` total cold compile on `>= 3` corpora / small-medium units.

| Issue | Proposal | Verdict | Evidence Summary |
| :--- | :--- | :--- | :--- |
| **#5254** | `.wfh` single-file binary post-`FILE_SCOPE` preamble snapshot | **GO** (for single-TU / per-process builds, with mandatory layout constraints below) | **5 of 8 corpora pass ALL gates** even on contiguous preamble alone (`stdio_main` **+74–76%**, `lua33` per-proc **+66–68%**, `musl 1,336` per-proc **+62–66%**, `radbin` **+33–37%**, `lnk` **+25–28%**; `raddbg` saves **+21–23%** on its 23.8% contiguous preamble). Restore + `statx` floor is **6.3×–13.4×** faster (`read_prepop`) or **12.8×–21.0×** faster (`PROT_READ MAP_POPULATE`). Note: batch mode (`lua33_batch`, `musl1336_batch`) already shares VFS + in-process `WfPrePool`; `#5254`'s win is on per-process / incremental builds (`make -j` / Ninja). |
| **#5282** | `.wfcache` cross-process compositional per-header cache | **NO-GO** as a separate mechanism (subordinate to `#5254`; fix/retire regressing `--hdr-cache`) | Stock `--hdr-cache` warm **already regresses real corpora by +26% to +49%** (`radbin` 9.70 -> 12.21 ms **+25.8%**, `lua33` 25.09 -> 35.09 ms **+39.9%**, `musl1336` 313.67 -> 466.25 ms **+48.6%**; only trivial `stdio_main` improves 0.241 -> 0.189 ms) due to per-header file fan-out, ident remapping, and slab-bloat faults. On contiguous preambles `#5254` strictly dominates `#5282` (one file, zero ident remap, skips `STRUCT + FILE_SCOPE`). Once `#5254` exists, `#5282`'s residual late/interleaved header ceiling is only **0.4%–13.2%** across all 8 corpora (**0 corpora >= 20%**). |
| **#5289** | `#pragma wavefront import_decls` opt-in binary declaration interface | **NO-GO / DEFER** (until after `#5254`) | Skipping `statx(N)` validation completely adds only **+0.8% to +3.5%** of total cold compile over `#5254` (`stdio_main` +3.0%, `lua33` +3.5%, `musl1336` +2.9%, `radbin` +2.2%, `lnk` +1.8%, `raddbg` +0.8%, `shell` +1.4%, `sqlite3` +0.5%), or **+1.4% to +7.2%** over `#5282` (also skipping `ST_HDR + FS_HDR`, which is 0.9%–5.0% of cold compile). `#5254` captures **92%–96%** of `#5289`'s ceiling transparently on unmodified C code. |

### Master Gate Table (9700X CPU 2, Cold Cycles in Millions)

All cold baselines come from **zero-overhead uninstrumented stock `wf_bench`** (Part 1A full compile minus Part 1D pure-header preamble and `empty_intx = 0.26M` process floor), cross-checked against origin-split PMU (Parts 1B & 1C). Restore floors compare two real kernel paths on tmpfs:
- **`ro_mmap` floor**: `statx(N)` + `mmap(PROT_READ, MAP_PRIVATE | MAP_POPULATE)` of the packed `.wfh` snapshot (zero-copy PTE wire; requires delta scatter of mutable entries).
- **`read_pre` floor**: `statx(N)` + `open` + `madvise(MADV_POPULATE_WRITE)` + `read` of the packed `.wfh` snapshot into pre-populated slab.

| Corpus | Cold Total (M cyc / ms) | Contig `.h` Pre (M / %) | All `.h` (%) | `statx(N)` (M / µs) | `mmap_ro` pk (M) | `read_pre` pk (M) | `#5254` Floor `ro` / `rd` (M) | Speedup vs Cold Hdr (`ro` / `rd`) | Cold Saved (`ro` / `rd`) | `#5254` Gate | `#5289` Gain vs `#5254` / `#5282` |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | :---: | ---: |
| `stdio_main` (29 `.h`) | 1.51 / 0.241 | 1.210 (80.1%) | 80.1% | 0.046 / 10.8 | 0.022 | 0.044 | 0.068 / 0.090 | **17.9× / 13.4×** | **+75.7% / +74.2%** | **PASS** | +3.0% / +4.6% |
| `lua33` per-proc (33u) | 133.96 / 25.087 | 96.860 (72.3%) | 73.5% | 4.648 / 927 | 1.084 | 3.593 | 5.732 / 8.241 | **16.9× / 11.8×** | **+68.0% / +66.2%** | **PASS** | +3.5% / +6.1% |
| `musl` per-proc (1,336u) | 1,570.02 / 313.674 | 1,109.000 (70.6%) | 71.0% | 45.345 / ~11,800 | 32.823 | 87.950 | 78.168 / 133.296 | **14.2× / 8.3×** | **+65.7% / +62.1%** | **PASS** | +2.9% / +4.7% |
| `radbin` (430 `.h`, 75 `.c`) | 53.00 / 9.702 | 20.860 (39.4%) | 48.1% | 1.147 / 210.6 | 0.386 | 2.087 | 1.533 / 3.234 | **13.6× / 6.5×** | **+36.5% / +33.3%** | **PASS** | +2.2% / +7.2% |
| `lnk` (451 `.h`, 95 `.c`) | 66.14 / 12.081 | 19.940 (30.1%) | 40.1% | 1.188 / 217.9 | 0.371 | 1.962 | 1.558 / 3.150 | **12.8× / 6.3×** | **+27.8% / +25.4%** | **PASS** | +1.8% / +6.1% |
| `raddbg` (587 `.h`, 171 `.c`) | 186.13 / 34.576 | 44.280 (23.8%) | 28.7% | 1.520 / 278.3 | 0.592 | 3.631 | 2.112 / 5.151 | **21.0× / 8.6×** | **+22.7% / +21.0%** | FAIL (<25% pre) | +0.8% / +3.7% |
| `shell` (162 `.h`) | 16.97 / 3.140 | 3.980 (23.5%)* | 36.5% | 0.242 / 46.5 | 0.058 | 0.246 | 0.300 / 0.488 | **13.3× / 8.2×** | **+21.7% / +20.6%** | FAIL (<25% pre) | +1.4% / +3.3% |
| `sqlite3` (157 `.h`) | 45.61 / 8.316 | 0.000 (0.0%)* | 13.2% | 0.235 / 45.3 | 0.063 | 0.279 | 0.298 / 0.514 | — | **0.0%** | **FAIL** | +0.5% / +1.4% |

*\*Note: `shell.c` places `typedef unsigned int u32; typedef unsigned short int u16;` on lines 61–62 before `#include <stdlib.h>` (line 152) and includes more headers through line 24,702; `sqlite3.c` interleaves `#include`s across lines 356–40,277. Unity builds `raddbg` and `radbin` have contiguous `.h` umbrella blocks (covering 71.5% and 70.9% of header tokens), with the remaining 28.5%–29.1% of header tokens coming from `.h` files `#include`d inside `.c` implementation files.*

---

## Measurement 1: Header vs `.c`-Body Cycle Breakdown

### 1A. Stock Cold Ground Truth, Batch Pool vs No-Pool, and Stock `--hdr-cache` Diagnostic

From `raw/stock_cold_wfbench.txt`, `raw/stock_hdronly_wfbench.txt`, and `raw/musl1336_batch_perfstat.txt` (`run=100.00%` on every row):

| Workload | Wall Med (ms) | `cyc_u` (M) | `cyc_k` (M) | Total Cyc (M) | `ins_u` (M) | Minor Faults | Peak RSS (KB) | Notes |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | :--- |
| `empty_intx` (`int x;`) | 0.064 | 0.05 | 0.21 | 0.26 | 0.01 | 69 | 2,188 | Process spawn + engine init floor |
| `stdio_main` stock cold | 0.241 | 0.79 | 0.72 | 1.51 | 1.57 | 150 | 3,348 | `hdr_pre = 1.21M` (80.1%) |
| `stdio_main` `--hdr-cache` warm | 0.189 | 0.22 | 0.75 | 0.97 | 0.38 | 188 | 5,952 | **−21.6% wall** (1 file, 51.4 KB) |
| `sqlite3` stock cold | 8.316 | 42.61 | 3.00 | 45.61 | 97.14 | 339 | 23,424 | All `.h` ≈ 6.00M (13.2%) |
| `shell` stock cold | 3.140 | 14.99 | 1.98 | 16.97 | 35.09 | 198 | 12,536 | Top pre `shell_hdr` = 4.24M (net 3.98M, 23.5%) |
| `raddbg` stock cold | 34.576 | 160.91 | 25.22 | 186.13 | 493.01 | 1,381 | 89,840 | Contig `raddbg_hdr` = 44.54M (net 44.28M, 23.8%) |
| `radbin` stock cold | 9.702 | 44.27 | 8.73 | 53.00 | 130.61 | 382 | 33,988 | Contig `radbin_hdr` = 21.12M (net 20.86M, 39.4%) |
| `radbin` `--hdr-cache` warm | 12.207 | 51.69 | 14.10 | 65.79 | 146.22 | 1,157 | 41,948 | **+25.8% SLOWER** (28 files, 378 KB) |
| `lnk` stock cold | 12.081 | 56.86 | 9.28 | 66.14 | 156.76 | 404 | 35,304 | Contig `lnk_hdr` = 20.20M (net 19.94M, 30.1%) |
| `lua33` per-proc stock | 25.087 | 91.62 | 42.34 | 133.96 | 187.93 | 8,199 | 6,120 | `lua33_hdr` = 105.44M (net 96.86M, 72.3%) |
| `lua33` per-proc `--hdr-cache` warm | 35.093 | 109.19 | 76.39 | 185.58 | 208.69 | 14,517 | 11,964 | **+39.9% SLOWER** (43 files, 906 KB) |
| `lua33` batch pool / nopool | 7.863 / 7.561 | 39.46 / 38.27 | 4.32 / 3.62 | 43.78 / 41.89 | 94.18 / 92.44 | 433 / 428 | 19,224 / 15,036 | Pool +4.0% (7 captured, 24 restored, 274 KB store) |
| `musl1336` per-proc stock | 313.674 | 634.97 | 935.05 | 1,570.02 | 1,643.02 | 250,809 | 11,456 | `musl_hdr` = 1,456.36M (net 1,109.0M, 70.6%) |
| `musl1336` per-proc `--hdr-cache` warm | 466.249 | 829.38 | 1,508.98 | 2,338.36 | 1,719.26 | 364,883 | 16,568 | **+48.6% SLOWER** (177 files, 3.50 MB) |
| `musl1336` batch pool / nopool* | 25.791 / 28.948 | 113.69 / 139.01 | 27.52 / 20.12 | 141.21 / 159.13 | 302.32 / 444.98 | 653 / 637 | 32,604 / 16,156 | Pool −10.9% (205 cap, 1,092 rest, 14.16 MB store) |

*\*Untruncated `perf stat -r 5` (`raw/musl1336_batch_perfstat.txt`); `wf_bench --perf-reps` truncated batch argv at `pargv[256]`.*

### 1B & 1C. Origin-Split Stage Breakdown (`.h` Headers vs Included `.c` vs Main `.c`)

Warm uninstrumented Pass 0 reference vs Pass 1 origin-split HW counters (`wf_warm_hdr_probe`, `raw/warm_origin_all.tsv`, `100.00%` running share, `ovh = -0.32%` to `+3.47%` on single-TU corpora):

| Corpus | Warm Ref (M cyc / ms) | `HDR_FE` (`INCIO+LEX+INT+PP`) | `HDR_ST+FS` (`STRUCT+FILE_SCOPE`) | Total `HDR_PRE` | `HDR_FB+ENC` (`static inline` emitted) | Included `.c` (`INCC`) | Main `.c` | `LEX` % in `.h` | `INTERN` % in `.h` | `PP` % in `.h` | `STRUCT` % in `.h` | `FILE_SCOPE` % in `.h` |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `stdio_main` | 0.394 / 0.083 | 89.2% | 5.6% | **94.7%** | 0.0% | 0.0% | 0.5% | 99.6% | 98.4% | 99.9% | 99.7% | 98.4% |
| `sqlite3` | 43.113 / 8.104 | 10.0% | 0.9% | **10.9%** | 0.0% | 0.0% | 85.9% | 27.0% | 11.5% | 25.5% | 6.3% | 22.7% |
| `shell` | 14.621 / 2.743 | 29.5% | 2.1% | **31.5%** | 0.0% | 0.0% | 64.4% | 70.7% | 40.1% | 42.7% | 16.6% | 45.5% |
| `raddbg` | 163.407 / 30.335 | 19.7% | 3.3% | **23.0%** | 3.2% | **67.3%** | 0.3% | 68.0% | 32.1% | 28.2% | 16.2% | 29.9% |
| `radbin` | 43.332 / 7.973 | 34.4% | 6.0% | **40.5%** | 9.2% | **44.9%** | 0.1% | 83.2% | 65.7% | 48.8% | 50.8% | 73.2% |
| `lnk` | 55.924 / 10.356 | 27.7% | 5.0% | **32.7%** | 7.0% | **47.1%** | 7.8% | 79.6% | 58.1% | 47.6% | 46.5% | 67.2% |
| `lua33` (33u) | 75.248 / 13.937 | 65.2% | 4.4% | **69.7%** | 0.0% | 0.0% | 26.3% | 97.4% | 89.7% | 37.3% | 61.1% | 86.1% |
| `musl1336` (1,336u) | 377.417 / 71.021 | 75.6% | 6.8% | **82.4%** | 0.5% | 0.0% | 9.7% | 98.8% | 89.4% | 79.3% | 93.1% | 90.6% |

**Key Measurement 1 insights**:
1. **In cold per-process compiles, kernel time dominates header overhead on small units**: On `musl1336_perproc`, `626.8M / 1,109.0M` (**56.5%**) of pure header cycles are `cycles:k` (`open`/`fstat`/`read`/`close` + page faults across 19,402 header reads). On `lua33_perproc`, 34.7% is kernel time; on `raddbg_hdr` / `radbin_hdr`, 31.3%–31.7% is kernel time.
2. **In unity files (`raddbg`, `radbin`, `lnk`), 100% of `#include`s are `.h` or `.c`** (zero `.inc`/`.inl` files). Separating `.h` headers from `.c` implementation includes is essential: `raddbg` spends **67.3%** of warm cycles in included `.c` files vs **23.0%** in `.h` headers (+3.2% in emitted header `static inline` functions).
3. **`LEX_HDR + INCIO_HDR` is the overwhelming header bottleneck** (~65%–78% of header cycles), whereas **`ST_HDR + FS_HDR` is only 5%–14% of header cycles** (0.9%–6.8% of total compile cycles).
4. **Cold PMU transition-overhead audit (`raw/cold_origin_*.tsv`)**: Each `read(perf_fd)` stage switch adds ~850–940 kernel cycles (`~160–340` user cycles), which inflates `cycles:k` in high-transition stages; using uninstrumented stock `wf_bench` on pure-header preambles (`Part 1D`) eliminates 100% of switch bias from the cold header cycle totals used in the Decision Gates.

---

## Measurement 2: Exact Serialized Post-Header `WfEngine` State Footprint

Captured immediately after the header preamble and before the first function body (`FE_PRE` for pure frontend tables + `FS_PRE` for pure `FILE_SCOPE` tables on contiguous-preamble corpora; `FIRST_FN` on interleaved `sqlite3`/`shell`), using exact System V x86-64 struct sizes from `c_wavefront_base.h` (`summary/summary_footprint.tsv`):

| Corpus | Unique `.h` / Raw Src | `idents` (`id+spell` packed) | `T1S/T1M/T1L/L2` (live / packed / flat `mmap`) | `macros+PP+mac_fast` (cnt / packed) | `hdr_exp_toks` (×5 B) | `binds` / `structs`+`fields`+`memb` / `arr`+`sigs` / `lazy` / `inl` (packed `FS_decl`) | **(a) `#5282`** (mac+PP+toks) | **(b1) `#5254` packed** (w/ T1; delta*) | **(b2) `#5254` flat `mmap`** |
| :--- | ---: | ---: | ---: | ---: | ---: | :--- | ---: | ---: | ---: |
| `stdio_main` | 29 / 146 KB | 893 (17.6 KB) | 195/374/32/32 (17.0 KB / 640 KB) | 502 (53.9 KB) | 2,984 (14.6 KB) | 178 / 10+0+0 / 1+0 / 91p+6s+980t / 0 inl (**9.4 KB**) | **86.1 KB** | **97.8 KB** (75 KB) | **1.21 MB** |
| `sqlite3` | 157 / 681 KB | 6,474 (131.4 KB) | 1823/4135/452/516 (190.0 KB / 1.62 MB) | 2,821 (274.5 KB) | 13,553 (66.2 KB) | 1,890 / 163+235+235 / 12+0 / 1499p+108s+16.9Kt / 6 inl (**164.9 KB**) | **472.1 KB** | **760.7 KB** (738 KB) | **2.72 MB** |
| `shell` | 162 / 1.37 MB | 5,615 (109.3 KB) | 1980/3266/332/369 (156.6 KB / 1.62 MB) | 3,022 (294.0 KB) | 30,472 (148.8 KB) | 1,861 / 102+21+21 / 4+1 / 1160p+81s+11.9Kt / 6 inl (**112.8 KB**) | **552.1 KB** | **672.7 KB** (650 KB) | **2.67 MB** |
| `raddbg` | 587 / 14.25 MB | 52,826 (1.24 MB) | 7277/34919/5934/10630 (1.62 MB / 5.25 MB) | 21,344 (2.09 MB) | 506,104 (2.41 MB) | 23,986 / 1785+1041+1041 / 133+13 / 10.5Kp+1674s+102Kt / **4,074 inl+531Kt (2.66 MB)** (**3.83 MB**) | **5.74 MB** | **8.78 MB** (8.75 MB) | **13.21 MB** |
| `radbin` | 430 / 5.01 MB | 26,531 (607.8 KB) | 4873/17567/3187/4091 (856.3 KB / 5.25 MB) | 7,752 (865.5 KB) | 349,825 (1.67 MB) | 14,610 / 845+309+309 / 44+13 / 7.7Kp+778s+63Kt / **4,074 inl+531Kt (2.66 MB)** (**3.37 MB**) | **3.11 MB** | **5.64 MB** (5.62 MB) | **10.74 MB** |
| `lnk` | 451 / 5.11 MB | 24,057 (545.3 KB) | 4680/15778/2905/3599 (775.9 KB / 5.25 MB) | 7,583 (845.5 KB) | 333,977 (1.59 MB) | 12,751 / 604+114+114 / 25+13 / 7.5Kp+544s+58Kt / **4,074 inl+531Kt (2.66 MB)** (**3.29 MB**) | **2.95 MB** | **5.40 MB** (5.38 MB) | **10.58 MB** |
| `lua33` med (`lstring`) | 88 / 355 KB | 2,430 (43.3 KB) | 760/1347/42/42 (56.9 KB / 640 KB) | 1,451 (140.7 KB) | 8,817 (43.1 KB) | 531 / 60+15+15 / 4+0 / 251p+56s+3863t / 0 inl (**34.7 KB**) | **227.1 KB** | **275.6 KB** (253 KB) | **1.36 MB** |
| `lua33` max (`lvm`) | 124 / 587 KB | 4,007 (71.9 KB) | 1091/2489/56/110 (103.3 KB / 640 KB) | 2,175 (223.0 KB) | 19,703 (96.2 KB) | 946 / 98+16+16 / 8+0 / 503p+91s+7692t / 0 inl (**67.9 KB**) | **391.1 KB** | **466.0 KB** (444 KB) | **1.51 MB** |
| `musl` med (`conj`) | 13 / 41 KB | 934 (15.8 KB) | 376/265/0/0 (14.2 KB / 640 KB) | 476 (49.1 KB) | 5,446 (26.6 KB) | 345 / 2+0+0 / 1+0 / 309p+1s+808t / 28 inl+2483t (**27.9 KB**) | **91.6 KB** | **107.0 KB** (84 KB) | **1.22 MB** |
| `musl` p90 (`pthread_setspecific`) | 35 / 169 KB | 2,600 (49.2 KB) | 986/1474/33/33 (65.3 KB / 640 KB) | 1,789 (177.1 KB) | 8,505 (41.5 KB) | 558 / 65+0+0 / 13+0 / 486p+59s+5446t / 8 inl+529t (**41.6 KB**) | **267.8 KB** | **333.2 KB** (311 KB) | **1.40 MB** |
| `musl` max (`aio`) | 47 / 533 KB | 5,834 (117.2 KB) | 1844/4151/35/74 (164.5 KB / 640 KB) | 4,475 (444.8 KB) | 10,879 (53.1 KB) | 674 / 65+14+14 / 10+0 / 494p+57s+5628t / 34 inl+2889t (**54.4 KB**) | **615.1 KB** | **780.8 KB** (758 KB) | **1.88 MB** |

*\*Delta subtracts the ~23 KB of 323 baked keywords/predefs + 215 baked macros already present in `WfPredefSnap`. Cross-check: stock in-process `WfPrePool` (which omits idents/spellings/T1/L2) averaged 69.1 KB/preamble across 205 captured musl preambles (`14,157,232 B`).*

**Key Measurement 2 insights**:
1. **Unused Clang `<immintrin.h>` inline bodies are half of RAD's `.wfh` size**: All 3 RAD corpora include **4,074 `static inline` functions totaling 530,822 tokens (`2.66 MiB`)** — 47%–49% of `radbin`/`lnk`'s entire packed post-`FILE_SCOPE` snapshot — yet only 207–348 header functions are ever emitted. Keeping `inl_toks` in an immutable `PROT_READ` section (never copied eagerly!) saves ~1.0–1.5M kernel cycles per unity restore.
2. **Cross-process snapshots MUST pack `ident_spell_b` (not just `str_pool_used`)**: Single-TU compiles leave 25%–58% of identifier spellings zero-copy in `src_arena` via `BUSTER_WF_IDENT_SRC_BIT` (`raddbg`: 350 KB of 985 KB spellings vs 13.7 MB raw header source). Packing `ident_spell_b` is 10–14× smaller than persisting `src_arena`.
3. **Flat direct-`mmap` hash tables (`t1s+t1m+t1l+l2+members`) bloat small snapshots 12×**: Small units (`stdio_main`, `musl`) have 14–17 KB of live T1/L2 entries and 0 KB of members, vs 1.14 MiB of flat hash table capacity (`640 KB T1/L2 + 512 KB members`).

---

## Measurement 3: 9700X Cold Validation (`statx`) & Binary Restore Floor

Measured on CPU 2 (`tmpfs` `/dev/shm`, fresh process per rep, 15–25 reps per point, 2,653 total rows, **100.0000% perf running share**, `summary/summary_restore_floor.tsv`):

### 3A. `statx()` Validation Cost Across Actual Included Header Sets

| Corpus | `N` Headers | Wall Med (µs) | ns / hdr | Total Cycles (M) | cyc / hdr | Kernel % |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: |
| `musl` med (`conj`) | 13 | 8.0 | 615 | 0.031 | 2,357 | 97.8% |
| `stdio_main` | 29 | 10.8 | 372 | 0.046 | 1,581 | 97.1% |
| `musl` p90 | 35 | 17.0 | 485 | 0.080 | 2,283 | 98.1% |
| `musl` max (`aio`) | 47 | 21.5 | 457 | 0.105 | 2,227 | 98.1% |
| `lua33` med (`lstring`) | 88 | 27.9 | 317 | 0.140 | 1,587 | 97.5% |
| `lua33` max (`lvm`) | 124 | 38.3 | 309 | 0.196 | 1,584 | 97.6% |
| `sqlite3` | 157 | 45.3 | 288 | 0.235 | 1,498 | 97.4% |
| `shell` | 162 | 46.5 | 287 | 0.242 | 1,492 | 97.5% |
| `radbin` | 430 | 210.6 | 490 | 1.147 | 2,667 | 98.6% |
| `lnk` | 451 | 217.9 | 483 | 1.188 | 2,633 | 98.6% |
| `raddbg` | 587 | 278.3 | 474 | 1.520 | 2,590 | 98.6% |

### 3B. Snapshot Load Strategy Comparison (`mmap` vs `read` vs `read+memcpy`, tmpfs, CPU 2)

| Snapshot Size (Corpus) | `mmap(PROT_READ, MAP_POPULATE)` (µs / M cyc) | `mmap(PROT_RW, MAP_POPULATE)` (µs / M cyc) | `madvise+read` (`read_prepop`) (µs / M cyc) | `read_cold` (demand fault) (µs / M cyc) | `read_prepop + memcpy` (µs / M cyc) |
| :--- | ---: | ---: | ---: | ---: | ---: |
| 97.8 KB (`stdio_main` pk) | **6.5 / 0.022** | 11.4 / 0.050 | 10.5 / 0.044 | 15.0 / 0.069 | 15.7 / 0.073 |
| 107.0 KB (`musl` med pk) | **6.3 / 0.021** | 12.0 / 0.053 | 11.2 / 0.048 | 15.9 / 0.074 | 16.8 / 0.079 |
| 275.6 KB (`lua33` med pk) | **8.4 / 0.033** | 22.8 / 0.112 | 21.6 / 0.105 | 33.8 / 0.173 | 36.6 / 0.188 |
| 672.7 KB (`shell` pk) | **13.0 / 0.058** | 50.1 / 0.263 | 47.1 / 0.246 | 78.3 / 0.419 | 85.9 / 0.460 |
| 760.7 KB (`sqlite3` pk) | **13.9 / 0.063** | 55.1 / 0.291 | 53.0 / 0.279 | 87.9 / 0.473 | 96.9 / 0.523 |
| 5.40 MB (`lnk` pk) | **69.5 / 0.371** | 368.5 / 2.027 | 357.2 / 1.962 | 628.2 / 3.463 | 727.8 / 4.006 |
| 5.64 MB (`radbin` pk) | **72.3 / 0.386** | 392.1 / 2.156 | 380.0 / 2.087 | 664.2 / 3.662 | 776.1 / 4.273 |
| 8.78 MB (`raddbg` pk) | **109.7 / 0.592** | 706.8 / 3.894 | 659.5 / 3.631 | 1,097.7 / 6.063 | 1,521.9 / 8.339 |
| 13.21 MB (`raddbg` flat `mmap`) | **163.0 / 0.887** | 1,436.1 / 7.916 | 1,343.3 / 7.286 | — | — |

### Critical Architectural Findings for Implementing `#5254`

1. **NEVER use `mmap(PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_POPULATE)`**: On Linux 6.18, `PROT_WRITE | MAP_POPULATE` forces `mm_populate()` to eagerly break COW and copy **every single page** upfront (`706.8 µs` / `3.894M` cycles on `raddbg_pk`, `1,436 µs` / `7.916M` cycles on `raddbg_mm`), making it slightly slower than `madvise(MADV_POPULATE_WRITE) + read` (`659.5 µs` / `3.631M`) and **6.6×–8.9× slower** than `mmap(PROT_READ, MAP_PRIVATE | MAP_POPULATE)` (`109.7 µs` / `0.592M`, zero page copies, ~84 GB/s PTE wire)!
2. **Split `.wfh` into a `PROT_READ | MAP_POPULATE` immutable section + compact packed delta section**: Keep `ident_spell_b`, `lazy_toks`, `inl_toks` (2.66 MiB on RAD), and read-only metadata zero-copy in a `PROT_READ` mapping, and scatter only live mutable deltas (`macros`, `binds`, `structs`, `T1/L2` live entries) into the `WfEngine` slab.
3. **Never persist flat 1.2–5.3 MB hash tables for small/medium units**: Mapping a flat `1.25 MB` image per unit on `musl1336` costs `660M` cycles across 1,329 units (`1.7×` speedup — FAILS the `3×` gate), whereas packed delta snapshots (`~85 KB` median) cost `78M–133M` cycles (`8.3×–14.2×` speedup, saving **+62%–66%** of cold compile!).
4. **Lift `WfPrePool` unity refusal caps if targeting `raddbg`**: `raddbg`'s preamble produces `tag_live = 1,782` (exceeding stock `WfPrePool`'s `tag_dirty_count <= 1024` limit) and `inl_defs = 4,074`.
5. **Fix or remove stock `--hdr-cache`**: Today `--hdr-cache` regresses every real multi-header corpus by +26% to +49% even when warm; `#5254` single-file `.wfh` snapshots supersede it cleanly.

---

## Directory Layout

- `README.md` — this report
- `provenance.txt` — exact `buster` HEAD SHA, host/CPU/kernel/clang provenance, binary & `.o` SHA-256 verification, perf counter audit
- `SHA256SUMS` — SHA-256 manifest of all files in this receipt
- `summary/` — machine-readable summary TSVs (`summary_cycle_breakdown.tsv`, `summary_footprint.tsv`, `summary_restore_floor.tsv`, `summary_decision_gates.tsv`)
- `raw/` — verbatim `wf_bench` logs, origin-split cold/warm PMU TSVs, audit footprint TSVs, restore-floor raw TSVs, bit-identity logs, and included header lists (`raw/hdrlists/`)
- `tools/` — all disposable C probes (`probe_hdr_5254.h`, `wf_warm_hdr_probe.c`, `bench_restore_floor.c`), patcher (`apply_probe_5254.py`), benchmark scripts (`part1a..part3`), and Python analysis scripts
