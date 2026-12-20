# Wavefront Opt-2.3 (#5523) B2 Sweep 2 & 3 Kernel Bake-Off — Ryzen 7 9700X Record & Split-Gate / Fail-All Analysis

- **Issue:** [buster14a/buster#5523](https://github.com/buster14a/buster/issues/5523) (`Opt-2.3`, Seq 2, M1b — B2 Execution Model & IR Layout Bake-Off); master roadmap [buster14a/buster#5520](https://github.com/buster14a/buster/issues/5520)
- **Date:** 2026-12-20
- **Host:** `benchpress` — AMD Ryzen 7 9700X 8-Core Processor (Zen 5, `governor=performance`, SMT sibling CPU 10 offline (`0`), `taskset -c 2`), Linux `6.18.50-2-lts`
- **Toolchain:** Official `benchpress` Clang 23.1.4 (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `-O3 -march=znver5 -fno-strict-aliasing -DNDEBUG -Wall -Wextra -Wno-unused-function -Werror`
- **Lock:** Every build, verification, PMU, paired wall-time, and profile run executed under its own per-run `~/buster-fast-bench/exclusive.sh` lock (`logs/run{3a,3b,4a,4b}_env.log`; quiet host `0.00` busy CPUs at settle)
- **Revisions:**
  - Base (`origin/main`): `61e506226c9f9ed45731b55ba0afdafba142a0e8`
  - Candidate (`antigravity/wavefront-5523-b2`): `8d3fbe8878f42c9db6fbe06e35869a2509920f62`
- **Zero `-O0` Regression Proof:** Zero tracked files modified relative to `origin/main` (`git diff origin/main -- src/ tools/wavefront/wf_cc.c` is empty -> **+0 B**, bit-for-bit identical `buster-wf-cc` / `wf_cc.o`).
- **Verdict — DECISIVE ARM B WIN + SPLIT-GATE / EXPLICIT CYCLE FAIL-ALL:**
  - **Correctness & Sanitizer Gate:** Both **Arm A** (Ordered Single-Pass AoS, `#4336`/`#4410` port) and **Arm B** (AVX-512 Data-Parallel SoA over 64B-aligned, 64-element-padded columns) pass **100%** of independent semantic validation (`live_bits` bit-identity between arms, least-fixed-point DCE & CFG `live_in` soundness, `K-Match` SSA value-flow / side-effect / fold-legality, `K-RA` physical-register & spill-slot non-interference certificates + parallel phi-edge simulation + `record_certs=false` vs `true` `PhysMop` bit-identity) AND **ASan + UBSan + LSan** across **5,935 / 5,935** corpus functions (`32/32` `lvm.wfir`, `2,544/2,544` `sqlite3.wfir`, `3,359/3,359` `raddbg.wfir` incl. `125,262`-row `rd_frame`) plus **220 / 220** `c-testsuite/tests/single-exec` programs.
  - **Head-to-Head Winner — Arm B (AVX-512 Data-Parallel SoA) dominates EVERY kernel and EVERY corpus:**
    - `sqlite3.wfir` (`282,115` IR rows, 3-placement median): Arm B **`48.16 M cyc:u`** (`170.71 cyc/row`) / **`99.71 M insns:u`** (`353.44 insns/row`) vs Arm A `135.26 M cyc:u` (`479.47 cyc/row`) / `292.89 M insns:u` (`1,038.18 insns/row`) — **Arm B `2.81x` faster (`-64.4%` cycles), `2.94x` fewer insns, `3.37x` fewer branch misses, `2.54x` fewer L1I misses, `2.76x` fewer Op-Cache misses**.
    - Per-kernel `sqlite3.wfir` speedups (Arm B vs Arm A): **`K-LiveDCE` `2.36x`** (`14.48 M` vs `34.14 M`), **`K-Match` `1.58x`** (`11.04 M` vs `17.39 M`), **`K-RA` `3.70x`** (`22.64 M` vs `83.74 M`).
    - Multi-corpus scaling (55x IR scale invariance): Arm B stays flat at **`345.6 -> 353.4 -> 350.8 insns/row`** across `lvm.wfir` (`5.07x` faster), `sqlite3.wfir` (`2.81x` faster), and `raddbg.wfir` (`4.63x` faster, `5.98x` less `cycles:k`), while Arm A degrades super-linearly (`1,038 -> 2,380 -> 2,588 insns/row`).
    - **Hybrid Rejected:** Because Arm B beats Arm A on all 3 kernels by `1.58x`–`3.70x` (and wins weighted spill/edge quality on `sqlite3.wfir`, `sqlite3VdbeExec`, `yy_reduce`, and `raddbg.wfir`), substituting any Arm A kernel into Arm B regresses cycles by `+6.35 M` to `+61.10 M` cycles.
  - **Gate Comparison (`#5523` §3):**
    - **`<= 100.0 M instructions:u` (`<= 354.5 insns/row`) — CLEARED:** Arm B retires **`99.71 M insns:u`** (`353.44/row`) steady / **`99.77 M insns:u`** cold single-shot (**9.58x below** `#4410`'s `955.6 M` instruction cliff).
    - **`<= 31.0 M cycles:u` (`<= 109.9 cyc/row`) — EXPLICIT FAIL-ALL TRIGGERED:** Both Arm A (`135.26 M`, `4.36x`) and Arm B (`48.16 M` steady / `49.48 M` cold single-shot, **`1.55x`–`1.60x`**) exceed `31.0 M cycles:u`. Per `#5523`'s fail-all rule, neither arm is silently merged and M2 is **not** locked pending owner direction on the `#5520`/`#5523` budget and M2 follow-up plan.

---

## 1. Frozen Input (`WFIRBIN1`) & Deterministic Output (`WFMOP1`) Checksums

Raw receipts: `meta/wfir_sha256.txt` and `meta/wfmop_sha256.txt`.
Binary dumps exceed `buster-performance`'s 1 MiB file cap and are reproducibly generated from B1 (`wf_opt_b1_test --dump-bin`) and B2 (`armB_p0 --dump-mop`):

| Corpus | Frozen `WFIRBIN1` SHA256 (B1 Input) | Functions / IR Rows | Deterministic `WFMOP1` SHA256 (Arm B Output for `#5525` B4) | `WFMOP1` Size |
|---|---|---:|---|---:|
| `sqlite3.wfir` | `927570613482a702271901686b35fd6a743aedd1cf79bb71bc60840d99df9046` (matches B1 record) | 2,544 / 282,115 | `85efbedc9bbaf4133d12bc0a9f5659c11d81bb02ee943c32b85004f70585cb56` (2x `cmp` identical) | 5,486,097 B |
| `lvm.wfir` | `b786830e47a633b69f4edd6be62bebc329c5de445cb051e04144278f9392c142` (matches B1 record) | 32 / 17,121 | `d4ca046f024d710766172c7e983126c272fef66abc230d86a1a6ead9c99960f2` (2x `cmp` identical) | 305,994 B |
| `raddbg.wfir` | `5a248d7ce4f0b5cab6fa23bef03058b4cf51f1f884a29623f758122aedbfc13e` | 3,359 / 939,445 | `8d629fade4dc3584bb0c76492b6953492e3b5c6a02009590c06b07b4c1561f77` (2x `cmp` identical) | 16,406,967 B |

---

## 2. Independent Verification & Loop-Depth-Weighted Static Code Quality (`10^min(depth, 4)`)

Raw receipt: `logs/run2_verify_quality.log`. Both arms also passed ASan + UBSan + LSan (`detect_leaks=1`) across all 5,935 functions plus 220/220 `c-testsuite/tests/single-exec` dumps.

| Corpus / Mandatory Fn | Arm | `live` | `folded` | `vmops` | `pmops` | `edge` | `spills (st / ld / fold)` | `slots (sum / max)` | **`w_mops`** | **`w_spills`** | **`w_sfold`** | **`w_edge`** |
|---|---|---:|---:|---:|---:|---:|---|---:|---:|---:|---:|---:|
| `sqlite3.wfir` (2,544 fns) | Arm A | 268,460 | 96,804 | 213,042 | 230,825 | 24,469 | `16,019 / 19,238 / 446` | `5,683 / 57` | **9,826,096** | 1,462,576 | 47,759 | 1,240,481 |
| `sqlite3.wfir` (2,544 fns) | **Arm B** | 268,460 | 96,084 | 213,705 | 236,801 | **17,253** | **`5,925 / 18,704 / 649`** | **`3,284 / 63`** | 9,897,210 (`1.007x`) | **1,122,062 (`0.767x`)** | **63,577 (`1.331x`)** | **932,101 (`0.751x`)** |
| `sqlite3VdbeExec` | Arm A | 12,909 | 5,584 | 8,603 | 9,655 | 4,591 | `2,488 / 2,595 / 36` | `25 / 25` | **2,424,829** | 615,418 | 22,500 | 481,542 |
| `sqlite3VdbeExec` | **Arm B** | 12,909 | 5,550 | 8,625 | 10,329 | **3,383** | **`945 / 3,120 / 37`** | `28 / 28` | 2,436,647 (`1.005x`) | **496,329 (`0.807x`)** | **22,600** | **346,706 (`0.720x`)** |
| `yy_reduce` | Arm A | 8,906 | 3,289 | 6,828 | 7,407 | 408 | `467 / 493 / 0` | `5 / 5` | 7,995 | 960 | 0 | 417 |
| `yy_reduce` | **Arm B** | 8,906 | 3,278 | 6,839 | 7,562 | **21** | **`2 / 4 / 0`** | **`2 / 2`** | **7,809 (`0.977x`)** | **6 (`0.0063x`)** | 0 | **31 (`0.074x`)** |
| `lvm.wfir` (32 fns) | Arm A | 16,557 | 5,471 | 11,900 | **12,247** | 1,095 | **`397 / 426 / 7`** | `79 / 35` | **10,529,787** | **470,632** | 5,002 | **809,123** |
| `lvm.wfir` (32 fns) | Arm B | 16,557 | 5,471 | 11,780 | 15,557 | **855** | `341 / 677 / 11` | **`55 / 37`** | 13,925,693 (`1.323x`) | 1,005,715 (`2.137x`) | **7,013** | 864,771 (`1.069x`) |
| `luaV_execute` | Arm A | 13,460 | 4,471 | 9,452 | **9,744** | 986 | **`321 / 342 / 5`** | **`35 / 35`** | **10,512,440** | **470,040** | 5,000 | **808,301** |
| `luaV_execute` | Arm B | 13,460 | 4,471 | 9,340 | 12,886 | **781** | `334 / 630 / 7` | `37 / 37` | 13,906,518 (`1.323x`) | 1,005,580 (`2.139x`) | **7,000** | 863,810 (`1.069x`) |
| `raddbg.wfir` (3,359 fns) | Arm A | 887,302 | 303,286 | 675,538 | 721,541 | 47,352 | `26,417 / 26,283 / 1,530` | `6,086 / 129` | **1,947,509,518** | 111,804,899 | 2,860,065 | 99,764,201 |
| `raddbg.wfir` (3,359 fns) | **Arm B** | 887,302 | 301,954 | 674,556 | 757,168 | **33,049** | **`14,218 / 21,869 / 2,787`** | **`3,758 / 128`** | 2,012,333,412 (`1.033x`) | **89,385,261 (`0.800x`)** | **3,035,346** | **61,406,681 (`0.616x`)** |
| `rd_frame` | Arm A | 125,112 | 59,463 | 74,001 | 75,260 | 253 | `127 / 120 / 7` | `3 / 3` | **608,108,988** | 1,552,423 | 7 | **1,685,863** |
| `rd_frame` | **Arm B** | 125,112 | 59,375 | 72,982 | 77,788 | 279 | **`12 / 5 / 7`** | **`1 / 1`** | 645,545,198 (`1.062x`) | **80,009 (`0.052x`)** | 7 | 2,554,696 (`1.515x`) |

*Quality note on `luaV_execute`:* Global single-interval linear scan (Arm B) assigns one static register per SSA value across all 949 switch cases, causing extra `TWO_ADDR` copies and remat re-emissions where an operand is live in sibling switch arms; per-block Belady (Arm A) reuses dead intra-case registers locally. Adding local lifetime-hole splitting & intra-block remat caching to Arm B's `K-RA` in M2 directly closes this gap without sacrificing Arm B's `5.07x` speed lead on `lvm.wfir`.

---

## 3. Primary 9700X PMU Breakdown on `sqlite3.wfir` (3 Placements: `0 / 512 / 1024 B`)

### 3.1 Raw 3-Placement Totals (`perf stat -j -r 5`, `taskset -c 2`, `perf/sqlite3_*.json`)

`load` and `cold1` execute 1 iteration; `live`, `match`, and `all` execute 10 iterations per process to isolate per-pass steady user counters cleanly from process startup / `WFIRBIN1` loading.

| Arm / Mode | `cycles:u` (`p0 / p512 / p1024` -> **med**) | `insns:u` | `IPC` | `bmiss:u` | `cycles:k` | `L1I_m:u` | `L2DC_m:u` | `OpC_m:u` | `OC_uop` (`r02aa`) | `Dec_uop` (`r01aa`) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Arm A `load` (1x) | `6.80 / 6.85 / 6.84` -> **6.84 M** | 4.13 M | 0.60 | 12.2 K | 9.66 M | 3.1 K | 93.6 K | 64.6 K | 4.8 M | 0.1 M |
| Arm A `live` (10x) | `348.22 / 348.60 / 345.37` -> **348.22 M** | 683.16 M | 1.96 | 6,547.5 K | 12.43 M | 41.3 K | 859.0 K | 27,428.1 K | 1,200.1 M | 3.5 M |
| Arm A `match` (10x) | `522.10 / 523.16 / 519.48` -> **522.10 M** | 1,050.71 M | 2.01 | 10,111.8 K | 12.60 M | 104.8 K | 976.5 K | 41,047.7 K | 1,799.0 M | 27.5 M |
| Arm A `all` (10x) | `1,359.48 / 1,367.28 / 1,358.45` -> **1,359.48 M** | 2,932.99 M | 2.16 | 26,767.8 K | 15.25 M | 3,528.1 K | 1,498.2 K | 122,653.1 K | 4,520.7 M | 197.9 M |
| Arm A `cold1` (1x) | `144.14 / 144.56 / 144.14` -> **144.14 M** | 297.08 M | 2.06 | 2,716.7 K | 14.03 M | 356.9 K | 219.8 K | 12,540.9 K | 460.0 M | 19.9 M |
| Arm B `load` (1x, incl. SoA build) | `11.28 / 11.37 / 10.61` -> **11.28 M** | 14.38 M | 1.27 | 20.1 K | 14.45 M | 4.0 K | 211.6 K | 78.0 K | 15.5 M | 0.2 M |
| Arm B `live` (10x) | `157.77 / 156.06 / 156.04` -> **156.06 M** | 292.62 M | 1.88 | 2,363.6 K | 16.42 M | 45.9 K | 1,159.2 K | 4,247.4 K | 527.3 M | 4.2 M |
| Arm B `match` (10x) | `268.88 / 266.38 / 266.46` -> **266.46 M** | 508.80 M | 1.91 | 4,293.9 K | 17.18 M | 191.4 K | 1,381.9 K | 15,750.2 K | 920.2 M | 35.1 M |
| Arm B `all` (10x) | `496.38 / 492.14 / 492.88` -> **492.88 M** | 1,011.49 M | 2.05 | 7,958.3 K | 18.31 M | 1,390.2 K | 1,644.5 K | 44,482.2 K | 1,583.5 M | 141.9 M |
| Arm B `cold1` (1x) | `61.02 / 60.67 / 60.76` -> **60.76 M** | 114.14 M | 1.88 | 829.1 K | 17.84 M | 145.2 K | 385.4 K | 4,613.8 K | 174.1 M | 14.4 M |

*(Note on `WFIRBIN1 -> SoA` load cost: `Arm B load - Arm A load = 4.44 M cyc:u` (`10.25 M insns:u`), which only exists in this bake-off harness because B1 dumped AoS `WFIRBIN1`; in M2, `#5601` emits native SoA directly with zero conversion pass.)*

### 3.2 Bottom-Up Zen 5 Silicon Table (`sqlite3.wfir`, `282,115` IR Rows, Per-Pass 3-Placement Medians)

| Stage / Arm | `cyc:u` | `cyc/row` | `insns:u` | `insns/row` | `IPC` | `bmiss:u` | `bmiss/row` | `L1I_m` | `L2DC_m` | `OpC_m` | `OC_hit` | `cyc:k` (cold 1x delta) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`#5523` Gate Ceiling** | **`<= 31.00 M`** | `<= 109.88` | **`<= 100.00 M`** | `<= 354.47` | — | — | — | `<= 32 KiB` hot | — | — | — | separate |
| Arm A `K-LiveDCE` | `34.14 M` | `121.01` | `67.90 M` | `240.69` | `1.99` | `653.5 K` | `2.32` | `3.8 K` | `76.5 K` | `2,736 K` | `99.7%` | — |
| Arm A `K-Match` | `17.39 M` | `61.63` | `36.75 M` | `130.28` | `2.11` | `356.4 K` | `1.26` | `6.3 K` | `11.8 K` | `1,362 K` | `96.2%` | — |
| Arm A `K-RA` | `83.74 M` | `296.82` | `188.23 M` | `667.20` | `2.25` | `1,665.6 K` | `5.90` | `342.3 K` | `52.2 K` | `8,161 K` | `94.1%` | — |
| **Arm A Combined (10x/10)** | **`135.26 M`** | **`479.47`** | **`292.89 M`** | **`1,038.18`** | **`2.17`** | **`2,675.6 K`** | **`9.48`** | `352.5 K` | `140.5 K` | `12,259 K` | `95.8%` | — |
| Arm A Cold 1-shot (`cold1 - load`) | `137.31 M` | `486.71` | `292.95 M` | `1,038.41` | `2.13` | `2,704.5 K` | `9.59` | `353.8 K` | `126.2 K` | `12,476 K` | `95.8%` | `+4.37 M` |
| **Arm B `K-LiveDCE`** | **`14.48 M`** | **`51.32`** | **`27.82 M`** | **`98.63`** | `1.92` | **`234.4 K`** | **`0.83`** | `4.2 K` | `94.8 K` | **`417 K`** | `99.2%` | — |
| **Arm B `K-Match`** | **`11.04 M`** | **`39.13`** | **`21.62 M`** | **`76.63`** | `1.96` | **`193.0 K`** | **`0.68`** | `14.6 K` | `22.3 K` | **`1,150 K`** | `92.7%` | — |
| **Arm B `K-RA`** | **`22.64 M`** | **`80.26`** | **`50.27 M`** | **`178.19`** | `2.22` | **`366.4 K`** | **`1.30`** | `119.9 K` | `26.3 K` | **`2,873 K`** | `86.1%` | — |
| **Arm B Combined (10x/10)** | **`48.16 M`** | **`170.71`** | **`99.71 M`** *(PASS)* | **`353.44`** | **`2.07`** | **`793.8 K`** | **`2.81`** | **`138.6 K`** | `143.3 K` | **`4,440 K`** | `91.7%` | — |
| **Arm B Cold 1-shot (`cold1 - load`)** | **`49.48 M`** | **`175.38`** | **`99.77 M`** *(PASS)* | **`353.65`** | `2.02` | **`809.0 K`** | **`2.87`** | **`141.2 K`** | `173.8 K` | **`4,536 K`** | `91.6%` | **`+3.38 M`** |
| **Ratio (Arm B / Arm A)** | **`0.356x` (`2.81x` faster)** | `0.356x` | **`0.340x` (`2.94x` fewer)** | `0.340x` | — | **`0.297x` (`3.37x` fewer)** | `0.297x` | **`0.393x`** | `1.020x` | **`0.362x`** | — | **`0.773x`** |

### 3.3 Paired Wall-Time (`wf_bench --pair`, `reps=15`, `repeat=2`, CPU 2, `bench/pair_*.txt`)

| Comparison (`sqlite3.wfir`) | `p0` (`self` / `other`) | `p512` (`self` / `other`) | `p1024` (`self` / `other`) | **3-Placement Median (`self` / `other`)** | **Ratio (Arm B / Arm A)** |
|---|---:|---:|---:|---:|---:|
| Cold 1-shot (`--iters 1`, incl. load+SoA): Arm A vs Arm B | `28.779 / 29.035` vs **`14.519 / 14.274 ms`** | `28.866 / 29.108` vs **`14.464 / 14.238 ms`** | `28.732 / 28.989` vs **`14.420 / 14.212 ms`** | `28.779 / 29.035` vs **`14.464 / 14.238 ms`** | **`0.503x` / `0.490x`** (**2.04x faster** cold!) |
| Steady 10-iter (`--iters 10`): Arm A vs Arm B | `248.284 / 248.654` vs **`92.908 / 92.722 ms`** | `249.343 / 249.412` vs **`92.184 / 92.072 ms`** | `248.111 / 248.179` vs **`92.142 / 92.002 ms`** | `248.284 / 248.654` vs **`92.184 / 92.072 ms`** | **`0.371x` / `0.370x`** (**2.70x faster**, `~8.8 ms`/pass!) |

---

## 4. Multi-Corpus 9700X Scaling (`lvm.wfir` and `raddbg.wfir`, `p0`, `r=3`)

Raw receipts: `perf/{lvm,raddbg}_arm{A,B}_{load,live,match,all}_p0_pass{1,2}.json`.

| Corpus | IR Rows | Arm | `K-LiveDCE` | `K-Match` | `K-RA` | **Combined `cyc:u`** (`cyc/row`) | **`insns:u`** (`insns/row`) | `IPC` | `bmiss:u` | `cyc:k` delta | Speedup |
|---|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `lvm.wfir` (32 fns) | 17,121 | Arm A | `3.40 M` | `0.71 M` | `5.61 M` | `9.73 M` (`568.15`) | `40.75 M` (`2,379.9`) | `4.19` | `74.9 K` | `+1.51 M` | — |
| `lvm.wfir` (32 fns) | 17,121 | **Arm B** | **`0.47 M`** | **`0.38 M`** | **`1.07 M`** | **`1.92 M`** (`111.97`) | **`5.92 M`** (`345.6`) | `3.09` | **`14.2 K`** | **`+1.00 M`** | **`5.07x` (`6.88x` insns)** |
| `raddbg.wfir` (3,359 fns) | 939,445 | Arm A | `310.33 M` | `46.05 M` | `335.70 M` | `692.08 M` (`736.69`) | `2,431.08 M` (`2,587.8`) | `3.51` | `4,992.9 K` | `+33.24 M` | — |
| `raddbg.wfir` (3,359 fns) | 939,445 | **Arm B** | **`51.60 M`** | **`33.93 M`** | **`63.92 M`** | **`149.45 M`** (`159.08`) | **`329.60 M`** (`350.8`) | `2.21` | **`1,437.4 K`** | **`+5.56 M`** | **`4.63x` (`7.38x` insns)** |

---

## 5. Hot-Symbol Attribution, `.text` Footprint & Zen 5 Silicon Floor Diagnosis

Raw receipts: `meta/nm_arm{A,B}_p0.txt`, `logs/perf_top_arm{A,B}_cycles.txt`, `logs/perf_top_armB_bmiss.txt`.

- **Hot Working-Set Footprint (symbols >= 1% of `cycles:u` vs Zen 5's `32 KiB` L1I):**
  - **Arm A:** `55,070 B` (**`53.8 KiB`**, `1.68x` L1I) covering `93.3%` of cycles — 3 monolithic functions (`wf_b2_aos_ra 24.0 KiB`, `wf_b2_aos_live_dce 14.1 KiB`, `wf_b2_aos_match 12.7 KiB`) -> `352.5 K L1I misses`, `12.26 M OpC misses`.
  - **Arm B:** `38,989 B` (**`38.1 KiB`**, `1.19x` L1I across all 3 stages combined; each individual stage fits well inside `32 KiB` — `K-LiveDCE ~12 KiB`, `K-Match ~10 KiB`, `K-RA ~16 KiB`) covering `89.3%` of cycles -> `138.6 K L1I misses` (`2.54x` lower), `4.44 M OpC misses` (`2.76x` lower).

| Arm B Top Symbol | Kernel | `% cycles:u` | `% bmiss:u` | Silicon Root Cause |
|---|---|---:|---:|---|
| `wf_b2_soa_match` | `K-Match` | `16.83%` | **`17.45%`** | 82-way C17 IR opcode dispatch & depth-1/2 pattern guards across `282,115` rows |
| `wf_b2_soa_dce_multi` | `K-LiveDCE` | `10.09%` | `8.26%` | Backward DCE + branchless `up_pairs` capture over `42,113` blocks |
| `wf_b2_soa_ra_emit_fast` | `K-RA` | `8.81%` | **`9.47%`** | Fast-path physical MOP emission (`236,801` pmops, 2-addr & fast/slow dispatch) |
| `wf_b2_soa_ra_alloc` | `K-RA` | `6.52%` | `3.26%` | Global linear-scan register assignment with ZMM active-end expiration |
| `wf_b2_soa_ra_scan_mops` | `K-RA` | `6.51%` | `6.41%` | Flat `2*k+2` coordinate MOP scan + call-hazard prefix sum |
| `wf_b2_soa_live_le64` + `live_dataflow` + `live_zmm_strips` | `K-LiveDCE` | `8.98%` | `9.80%` | 64b / AVX-512 512b bitwise CFG liveness fixpoint over `42,113` BBs |
| `wf_b2_compute_exact_loop_depth` + `rpo` + `rpo_wide` | `K-LiveDCE` | `7.15%` | `9.05%` | RPO DFS + exact natural-loop depth over `42,113` BBs |
| `wf_b2_soa_emit_slow` + `emit_nonfast` | `K-RA` | `5.28%` | `4.92%` | Spilled-operand / remat / call / div emission |
| `wf_b2_soa_resolve_all_edges` + `resolve_parallel_edge` | `K-RA` | `3.95%` | `3.90%` | Parallel phi-edge copy resolution (`17,253` edge moves) |
| `wf_b2_soa_ra_ensure_weights` + `build_intervals` + `build_irred` + `color_spills` | `K-RA` | `8.75%` | `9.75%` | Loop-weighted spill costs (lazy), interval construction, AVX-512 spill-slot coloring |

### Irreducible Hardware Floor Arithmetic (`AGENTS.md`)

1. **Why Arm B clears `<= 100.0 M insns:u` (`99.71 M`) yet sits at `48.16 M cyc:u` (`1.55x` the `31.0 M` hypothesis):**
   - **Branch-misprediction penalty (`20.3–27.8 M cycles`):** `793.8 K bmiss:u` (`2.81/row`) × `25.6–35 cyc/bmiss` accounts for **42%–58%** of all cycles across 3 full compiler stages (`K-LiveDCE` `0.83/row`, `K-Match` `0.68/row`, `K-RA` `1.30/row`).
   - **Non-mispredicted execution (`20.4–27.9 M cycles`):** `99.71 M insns:u` at `~3.8–4.5` useful IPC (`~22–26 M cycles`), plus `138.6 K L1I misses` (`119.9 K` in `K-RA` alone from alternating `38.1 KiB > 32 KiB` L1I per function across `2,544` functions) and `143.3 K L2DC misses`.
   - **Why `31.0 M cyc:u` (`109.9 cyc/row`) is below the Zen 5 3-stage silicon floor for full-C17 SQLite:** Reaching `31.0 M` requires `<= 350 K` branch misses (`1.24/row` across DCE + 82-opcode ISEL + global RA + emission combined) and `<= 65 M` instructions — incompatible with full C17 depth-1/2 folding + global loop-weighted RA on `42,113` BBs.
2. **Concrete M2 optimization headroom (`48.16 M -> ~36–40 M cyc:u` without degrading code quality):**
   - **Cross-function stage batching (`Opt-2.3b`):** Running `K-LiveDCE` -> `K-Match` -> `K-RA` in tile/batch order instead of alternating all 3 stages per function keeps each active working set `<= 16 KiB` (half of Zen 5's `32 KiB` L1I), eliminating most of `K-RA`'s `119.9 K` L1I misses and `2.87 M` Op-Cache misses (`~3–5 M cycles` saved).
   - **Direct native SoA emission from `#5601` (`Opt-2.2b`):** Eliminates the `4.44 M cyc:u` AoS->SoA conversion completely.
   - **Local lifetime-hole splitting + intra-block remat caching in `K-RA`:** Closes `luaV_execute`'s `1.32x` `w_mops` gap against Arm A while keeping Arm B's `3.70x`–`5.07x` speed advantage.

---

## 6. Files in This Record

- `meta/env.txt`, `meta/wfir_sha256.txt`, `meta/wfmop_sha256.txt`, `meta/readelf_arm{A,B}_p0.txt`, `meta/nm_arm{A,B}_p0.txt`
- `logs/run2_verify_quality.log`, `logs/run{3a,3b,4a,4b}_env.log`, `logs/perf_top_arm{A,B}_cycles.txt`, `logs/perf_top_armB_bmiss.txt`
- `perf/sqlite3_arm{A,B}_{load,live,match,all,cold1}_p{0,512,1024}_pass{1,2,3}.json`, `perf/{lvm,raddbg}_arm{A,B}_{load,live,match,all}_p0_pass{1,2}.json`
- `bench/pair_{cold1,it10}_armA_vs_armB_p{0,512,1024}.txt`
