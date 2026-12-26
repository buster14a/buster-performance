# Radical Compiler Architecture Search: Can Buster Wavefront Reach >=10x Single-Threaded 0C Throughput on Zen 5?

Measured 2026-12-26 on the approved AMD Ryzen 7 9700X host (`benchpress`, CPU 2 pinned, SMT sibling CPU 10 offline, governor `performance`, under `~/buster-fast-bench/exclusive.sh`, CI Clang 23.1.4, `buster` `d4857bb` Release with explicit `znver5` ISA flags per [buster#5827](https://github.com/buster14a/buster/issues/5827)). Every hardware PMC pass ran at **100.00% running share** (zero multiplexing) and **<=0.1%** background CPU activity. All prototypes were verified under ASan+UBSan (0 findings), checked for 100% token/AST/stream parity against non-strawman V3 baselines, and timed across **3 code-placement pads (`PROTO_PAD_BYTES = 0, 528, 1056`)**.

---

## Executive Verdict

**>=10x single-threaded, cold-process, full-C17 `0C` speedup over current `buster` `main` (`d4857bb`) is physically and algorithmically infeasible on AMD Zen 5 across the 8-corpus C suite.**

Four independent, empirically measured floors on the Ryzen 7 9700X each forbid `>=10x` on their own:

1. **Cold Linux Kernel + I/O + Matched `.o` Output Floor (`Hold 2` + [buster#5673](../wavefront-5673-kernel-floor-2026-12-21/README.md)):** Even a zero-compiler binary executing **0 user compilation instructions** spends `3.59 M` cycles on `ctest220` (**max `4.3x`** vs `main`'s `15.50 M`, without opening a single header), `20.04 M` cycles on `musl1336` (**max `7.1x`** with zero headers; **`4.5x-6.3x`** with `#5673` Cold Floor A including its 257 headers), `5.81 M` on `sqlite3.c` (**max `8.9x`**), and `#5673` Cold Floor A leaves `20.34-25.7 M` kernel cycles on `raddbg` (**max `7.8x-9.8x`**) and `6.30-7.5 M` on `radbin` (**max `7.8x-9.2x`**).
2. **Frontend Scan + Mandatory C17 Intern/PP Floor (`Hold 4A`):** Against a faithful non-strawman baseline replicating Wavefront's V3 `VPERMB+VPCOMPRESSB` lexer + 4-way SoA `T1S` + 32,768-tok `WfTile` + 64-wide AVX-512 `STRUCT`, deleting 100% of interning, PP, and STRUCT leaves pure `v3_scan` at only **`3.60x-5.17x`** on real C (`1.24x-1.31x` on string/directive-heavy headers). Retaining mandatory C17 interning and macro tracking bounds realistic frontend speedups to **`1.24x-1.41x`** (`v3_bit31`).
3. **C Syntax/Semantic Entropy + Zen 5 L1I / 2-Port Permute / 448-ROB Floor (`Hold 1` + `Hold 3`):** On `main` (`d4857bb`), `FUNC_BODY` is `48.8%` of warm user cycles on `sqlite3.c` and only `29.5%-40.4%` on `radbin`, `raddbg`, `lnk`, and `shell` (Amdahl ceiling with zero-cost `FUNC_BODY` is `1.42x-1.95x`). Even on 100% straight-line ideal C (`adv_ideal`, `0.01%` bmiss), ZMM 64-token register-window lowering (`A1_RWC64`) hits a **`12.1 cyc/tok` / `2.90 IPC`** wall caused by Zen 5's 2-port `VPERMB`/`VPERMD` (`FP1/FP2`) bottleneck. On real full-C17 function bodies (`WFR1` traces), `A1_RWC64` covers only `30.7%-67.2%` of tokens (`1.15x` on `sqlite3`, **`0.97x` slower on `raddbg`**), while 256-template stencil lowering (`A4_STENCIL256`) wins `8.00x` on `adv_ideal` and **loses `-5% to -10%` on 7 of 8 real corpora** due to skeleton branch mispredicts (`+16.1%` bmiss on `sqlite3`).
4. **Hardware L1I Thrashing Is `main`'s #1 Fixable Bottleneck (`Hold 1` + `Hold 3`):** Current `main` suffers **1 L1I miss every `14.7-36.6` retired instructions** (`3.81 M` L1I misses on `sqlite3`, `14.01 M` on `raddbg`, `15.92 M` on `musl1336`) because the recursive lowering core spills ~92 KiB of hot code over Zen 5's 32 KiB L1I. In `Hold 3`, the ultra-compact **`A7_SHUNT_LUT`** (`3.7 KiB` hot `.text`, table-driven flat shunting-yard, 100% coverage) was the **only backend architecture to beat baseline on all 8/8 real corpora (`1.08x-1.68x`)** while emitting `11%-48%` smaller x86-64 output.

### Largest Defensible Single-Thread Cold `0C` Speedup (Zero Constraints Relaxed)

| Metric | `sqlite3.c` | `raddbg` | `musl1336` | `ctest220` | Full 8-Corpus Suite |
|---|---:|---:|---:|---:|---:|
| **Current `main` (`d4857bb`) Cold Total `(M)`** | `51.91 M` cyc (`9.76 ms`) | `199.95 M` cyc (`36.48 ms`) | `143.24 M` cyc (`26.50 ms`) | `15.50 M` cyc (`3.21 ms`) | Baseline `1.00x` |
| **Absolute Physical/Algorithmic Floor `(F)`** | `~26.4 M` cyc (**`1.97x`**) | `~108 M` cyc (**`1.85x`**) | `~82 M` cyc (**`1.75x`**) | `~8.9 M` cyc (**`1.74x`**) | **`1.70x-1.97x`** |
| **Defensible 4-Part Architectural Target `(P)`** | **`~32-36 M` cyc (`1.44x-1.62x`)** | **`~125-145 M` cyc (`1.38x-1.60x`)** | **`~95-108 M` cyc (`1.33x-1.51x`)** | **`~10.5-12 M` cyc (`1.29x-1.48x`)** | **`1.35x-1.60x` cold** (`~1.50x-1.75x` warm) |

*(Notation throughout: **`(M)`** = directly measured on Ryzen 7 9700X; **`(F)`** = derived irreducible Zen 5 / Linux hardware floor; **`(P)`** = projected engineering ceiling.)*

Reaching `>=10x` requires relaxing at least two stated constraints simultaneously (e.g., 8-core multicore `~5.5-6.8x` + warm daemon process [buster#5249](https://github.com/buster14a/buster/issues/5249) + disk header snapshots [buster#5254](https://github.com/buster14a/buster/issues/5254), or changing the source language as tracked in [buster#6430](https://github.com/buster14a/buster/issues/6430)).

---

## 1. Hold 1 — Current `main` (`d4857bb`) 8-Corpus Cold & Stage Baseline `(M)`

Whole-core `perf stat -a -C 2` (5 reps, median, `min_running = 100.00%`, fresh `.o` files on `/dev/shm` matching clean builds; `--hdr-cache` enabled by default for `lua33`/`musl1336`, with `_nocache` controls also measured):

| Corpus | Output `.o` (units) | Wall ms | User Cyc | Kernel Cyc | Total Cyc | Kernel % | Insns | IPC | BMiss | BMiss % | L1I Misses | L2 IC Fills | Insns / L1I Miss |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`sqlite3`** | 1,569,952 B (1) | 9.76 | 47.058 M | 4.854 M | **51.912 M** | **9.3%** | 105.13 M | 2.23 | 653.1 K | 4.55% | 3,805.2 K | 1,447.5 K | **27.6** |
| **`shell`** | 626,880 B (1) | 3.98 | 16.846 M | 3.142 M | **19.987 M** | **15.7%** | 37.79 M | 2.24 | 222.4 K | 4.02% | 1,792.4 K | 741.1 K | **21.1** |
| **`lua33`** | 593,336 B (33) | 8.50 | 39.453 M | 5.457 M | **44.910 M** | **12.2%** | 88.57 M | 2.24 | 492.4 K | 3.46% | 4,618.0 K | 1,766.3 K | **19.2** |
| **`ctest220`** | 460,248 B (220) | 3.21 | 10.147 M | 5.353 M | **15.499 M** | **34.5%** | 22.33 M | 2.20 | 114.6 K | 3.12% | 1,514.4 K | 728.6 K | **14.7** |
| **`musl1336`** | 3,374,808 B (1,336) | 26.50 | 114.633 M | 28.608 M | **143.241 M** | **20.0%** | 285.71 M | 2.49 | 1,055.3 K | 2.50% | 15,917.5 K | 7,265.4 K | **17.9** |
| **`raddbg`** | 7,564,024 B (1) | 36.48 | 169.358 M | 30.597 M | **199.954 M** | **15.3%** | 512.82 M | 3.03 | 1,324.5 K | 1.86% | 14,007.3 K | 5,173.1 K | **36.6** |
| **`radbin`** | 1,052,064 B (1) | 10.86 | 48.039 M | 10.171 M | **58.209 M** | **17.5%** | 134.17 M | 2.79 | 461.2 K | 2.32% | 4,960.3 K | 1,915.0 K | **27.0** |
| **`lnk`** | 1,621,344 B (1) | 13.83 | 63.455 M | 11.120 M | **74.576 M** | **14.9%** | 165.29 M | 2.60 | 666.5 K | 2.79% | 6,959.8 K | 2,823.6 K | **23.7** |
| `lua33_nocache` | 593,336 B (33) | 9.30 | 43.099 M | 6.274 M | 49.373 M | 12.7% | 95.13 M | 2.21 | 550.2 K | 3.67% | 4,745.3 K | 1,842.8 K | 20.0 |
| `musl1336_nocache` | 3,372,328 B (1,336) | 42.43 | 201.270 M | 30.263 M | 231.533 M | 13.1% | 627.34 M | 3.12 | 1,408.8 K | 1.55% | 23,026.3 K | 10,031.5 K | 27.2 |

### Stage-Level Ownership (`buster-wf --perf-stages 3`, 100.00% Running Share) `(M)`

All five single-TU corpora reconciled within `-3.08% .. +0.34%` of uninstrumented warm cycles (`raw/hold1/perf_stages.txt`):

| Stage | `sqlite3.c` (`671,742` toks) | `shell.c` (`163,998` toks) | `raddbg` (`2,935,264` toks) | `radbin` (`613,629` toks) | `lnk` (`766,006` toks) | Key Zen 5 Bottleneck `(M)` |
|---|---:|---:|---:|---:|---:|---|
| `READ` | 0.082 M (0.2%) | 0.012 M (0.1%) | 0.001 M (0.0%) | 0.001 M (0.0%) | 0.005 M (0.0%) | Warm page-cache read |
| `LEX` | 9.174 M (19.8%) | 4.854 M (30.0%) | 26.933 M (16.8%) | 10.544 M (22.2%) | 10.981 M (18.1%) | `IPC 2.02-2.58`, `122K-234K` bmiss, `1.27-2.97M` OC miss |
| `INTERN` | 3.809 M (8.2%) | 1.334 M (8.2%) | 21.699 M (13.5%) | 6.707 M (14.1%) | 7.392 M (12.2%) | `IPC 2.46-3.42`, `L1D` T1M misses on long/RAD idents |
| `PP` | 5.398 M (11.7%) | 1.496 M (9.3%) | 21.886 M (13.6%) | 9.706 M (20.4%) | 10.049 M (16.5%) | `IPC 2.01-3.20`, unconditional `buf1->buf0` token copy |
| `STRUCT` | 0.742 M (1.6%) | 0.215 M (1.3%) | 4.335 M (2.7%) | 0.847 M (1.8%) | 0.901 M (1.5%) | Already 64-wide AVX-512 (`IPC 2.78-3.52`) |
| `FILE_SCOPE` | 2.229 M (4.8%) | 0.862 M (5.3%) | **18.270 M (11.4%)** | **4.512 M (9.5%)** | **4.808 M (7.9%)** | `77.6 M` insns on `raddbg` header decls + static tables |
| **`FUNC_BODY`** | **22.584 M (48.8%)** | **6.536 M (40.4%)** | **60.635 M (37.7%)** | **14.036 M (29.5%)** | **24.506 M (40.3%)** | **`376K-611K` bmiss, `3.93-12.59M` OC miss, `107-248M` FE_NOOP** |
| `ENCODE` | 1.880 M (4.1%) | 0.627 M (3.9%) | 5.142 M (3.2%) | 1.046 M (2.2%) | 1.810 M (3.0%) | Already 16-wide AVX-512 (`IPC 2.90-3.26`) |
| `ELF_WRITE` | 0.374 M (0.8%) | 0.236 M (1.5%) | 1.833 M (1.1%) | 0.173 M (0.4%) | 0.284 M (0.5%) | **`IPC 1.47` (`BE_STAL` `8.77 M`) on `raddbg`** |
| **Warm Sum** | **46.273 M** (`8.89 ms`) | **16.171 M** (`3.04 ms`) | **160.735 M** (`30.82 ms`) | **47.572 M** (`8.67 ms`) | **60.737 M** (`11.21 ms`) | `sqlite3`: `68.9 cyc/tok`, `157.0 insns/tok`, `0.97 bmiss/tok` |

**Immediate Amdahl Implication:** On `sqlite3.c`, `FUNC_BODY` is `48.8%` of warm user cycles (`43.5%` of cold total). Even deleting `FUNC_BODY` to `0.00` cycles yields only **`1.77x`** cold (`1.95x` warm) on `sqlite3` and **`1.42x`** on `radbin`. No single-stage rewrite can deliver `10x` — or even `2x`.

---

## 2. Hold 2 — Empirical Zero-Compiler Linux Kernel + I/O + Scan Floor `(M)`

`protos/proto_kernel_floor.c` performs strictly zero C compilation: it opens the corpus `.c` files, touches every byte once with an AVX-512 XOR scan, and writes fresh `.o` files of the exact byte count produced by `buster-wf-cc` on `/dev/shm` (`raw/hold2/kf_perf.txt`, 5 reps, CPU 2, 100.00% running).

| Workload | Files Read | `.o` Written | User Cyc | Kernel Cyc | **Floor Total** | Page Faults | `main` Cold Total | **Max Speedup (Zero Compiler!)** | Cross-Check: `#5673` Cold Floor A Kernel (Over / New) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| `exit_static` | 0 | 0 B | 0.104 M | 0.373 M | **0.477 M** | 27 | — | — | `0.287 M` (`int x;`) |
| `exit_dyn` | 0 | 0 B | 0.178 M | 0.585 M | **0.762 M** | 56 | — | — | — |
| **`sqlite3`** | 1 (`.c` only) | 1,569,952 B (1) | 0.543 M | 5.265 M | **5.809 M** | 68 | 51.912 M | **`8.9x`** | `3.10 M` / `~4.15 M` (incl. 157 hdrs) |
| **`shell`** | 2 (`.c` only) | 626,880 B (1) | 0.276 M | 1.335 M | **1.611 M** | 63 | 19.987 M | `12.4x` (no hdrs) | `1.88 M` / `~2.30 M` (**`8.7x-10.6x`** w/ 161 hdrs) |
| **`lua33`** | 33 (`.c` only) | 593,340 B (33) | 0.260 M | 1.573 M | **1.833 M** | 66 | 44.910 M | `24.5x` (no hdrs) | `2.19 M` / `~3.00 M` (w/ 136 hdrs) |
| **`ctest220`** | 220 (`.c` only) | 460,240 B (220) | 0.431 M | 3.162 M | **3.593 M** | 66 | 15.499 M | **`4.3x`** | `main` actual kernel = `5.35 M` (`2.9x`) |
| **`musl1336`** | 1,336 (`.c` only) | 3,374,736 B (1,336) | 1.549 M | 18.487 M | **20.036 M** | 65 | 143.241 M | **`7.1x`** | `22.66 M` / `~32.0 M` (**`4.5x-6.3x`** w/ 257 hdrs!) |
| **`raddbg`** | 42 (direct subset) | 7,564,024 B (1) | 0.317 M | 6.013 M | **6.331 M** | 66 | 199.954 M | `31.6x` (42f only) | `20.34 M` / `~25.7 M` (**`7.8x-9.8x`** w/ all hdrs!) |
| **`radbin`** | 7 (direct subset) | 1,052,064 B (1) | 0.223 M | 1.218 M | **1.441 M** | 63 | 58.209 M | `40.4x` (7f only) | `6.30 M` / `~7.50 M` (**`7.8x-9.2x`** w/ all hdrs!) |
| **`lnk`** | 11 (direct subset) | 1,621,344 B (1) | 0.239 M | 1.502 M | **1.741 M** | 63 | 74.576 M | `42.8x` (11f only) | `6.92 M` / `~8.70 M` (**`8.6x-10.8x`** w/ all hdrs!) |

**Result:** On `ctest220`, `musl1336`, `sqlite3`, `raddbg`, and `radbin`, cold Linux process + VFS + page-fault + `.o`-write kernel cost alone prohibits `10x` even with a hypothetical zero-cycle compiler.

---

## 3. Hold 3 — Backend Architecture Shootout (`proto_bodies_v2.c`, 3 Placement Pads) `(M)`

All six backend architectures lowered identical real full-C17 function-body `WFR1` traces captured from `buster-wf` across all 8 corpora (`summary/wfr1_census.txt`) plus 5 targeted adversarial suites (`adv_ideal`, `adv_deep`, `adv_long90`, `adv_switch`, `adv_chain4`), emitting real x86-64 machine code via 16-wide AVX-512 `wf_encode_flush` or direct bytes:

- **`a5` (Baseline — Compact Recursive/Loop Lowerer + 16-wide `wf_encode_flush`, `2.68 KiB` hot loop + `1.81 KiB` scalar helper):** Faithful non-strawman representation of Wavefront's compact scalar lowering core.
- **`a1` / `a1p` (`A1_RWC64` — 64-Token ZMM Register-Window Compiler, `9.91 KiB` hot `.text`):** Loads 64-token expression windows into ZMM registers, computes `VPERMB`/`VPERMD` operator precedence & paren-depth masks, resolves up to 16 local variables in-register (`_mm512_permutexvar_epi32`), falls back to `a5` on unsupported C17 constructs. (`a1p` adds register-pressure / lifetime pruning.)
- **`a3` (`A3_COL512` — Columnar 512-Token Multi-Pass SIMD Lowerer, `8.22 KiB` tile flush):** Batches 512 tokens across statements before emitting, attempting deeper cross-statement SIMD amortization.
- **`a4` (`A4_STENCIL256` — Top-256 Skeleton Copy-and-Patch Template Emitter, `1.53 KiB` dispatcher):** Hashes statement token skeletons against the corpus-mined top-256 templates (`summary/wfr1_census.txt`) and copy-patches x86-64 templates directly.
- **`a7` (`A7_SHUNT_LUT` — Ultra-Compact `3.74 KiB` Table-Driven Flat Shunting-Yard + Direct Compact x86-64 Emitter):** Explicit flat operator/value stacks, zero recursion, 1-byte token/type dispatch table, 100% coverage of all statements without fallback transitions.

### 3-Pad Median Timings (`ns/tok`, `PROTO_PAD_BYTES = 0, 528, 1056`) & Coverage `(M)`

| Corpus | `a5` (Base) | `a1` (`RWC64`) | `a3` (`COL512`) | `a4` (`STENCIL`) | **`a7` (`SHUNT_LUT`)** | `a5 / a1` | **`a5 / a7`** | `a1` Fast Cov | `a4` Hit Cov | Output `.text` (`a7` vs `a5` / `a1`) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| **`sqlite3`** (`542.5K` toks) | 4.78 (0.4%) | **4.16** (1.0%) | 4.26 (0.0%) | 5.22 (0.0%) | 4.41 (1.4%) | **1.15x** | 1.08x | 67.2% | 18.9% | `990 KB` (`-16%` vs `a5`, `-35%` vs `a1`) |
| **`shell`** (`149.6K` toks) | 4.10 (1.0%) | **3.54** (1.7%) | 3.66 (0.5%) | 4.38 (0.2%) | 3.72 (1.3%) | **1.16x** | 1.10x | 64.9% | 19.9% | `292 KB` (`-17%` vs `a5`, `-35%` vs `a1`) |
| **`lua33`** (`194.9K` toks) | 3.83 (0.5%) | 3.58 (0.6%) | 3.70 (0.3%) | 4.17 (0.7%) | **3.21** (1.9%) | 1.07x | **1.19x** | 46.2% | 10.1% | `243 KB` (`-29%` vs `a5`, `-42%` vs `a1`) |
| **`musl1336`** (`303.7K` toks) | 4.62 (0.4%) | 4.20 (0.5%) | 4.34 (0.5%) | 5.06 (0.6%) | **4.11** (1.2%) | 1.10x | **1.12x** | 49.0% | 19.4% | `449 KB` (`-28%` vs `a5`, `-41%` vs `a1`) |
| **`ctest220`** (`37.7K` toks) | 2.08 (2.9%) | 2.33 (1.3%) | 2.60 (1.2%) | 1.73 (1.2%) | **1.24** (3.2%) | **0.89x** | **1.68x** | 30.7% | 22.3% | `30 KB` (`-48%` vs `a5`, `-57%` vs `a1`) |
| **`raddbg`** (`1,446K` toks) | 3.60 (1.1%) | 3.72 (0.8%) | 3.98 (1.3%) | 3.78 (0.8%) | **3.08** (1.0%) | **0.97x** | **1.17x** | 40.2% | 12.8% | `2.60 MB` (`-11%` vs `a5`, `-28%` vs `a1`) |
| **`radbin`** (`309.9K` toks) | 3.59 (0.6%) | 3.64 (0.5%) | 4.08 (0.5%) | 3.75 (0.5%) | **2.87** (2.1%) | **0.99x** | **1.25x** | 43.4% | 19.7% | `415 KB` (`-26%` vs `a5`, `-43%` vs `a1`) |
| **`lnk`** (`480.1K` toks) | 4.27 (0.9%) | 4.21 (1.4%) | 4.52 (0.2%) | 4.52 (0.4%) | **3.50** (1.4%) | 1.01x | **1.22x** | 50.5% | 19.2% | `684 KB` (`-24%` vs `a5`, `-42%` vs `a1`) |
| `adv_ideal` (100% 64t expr) | 3.12 (1.3%) | 2.17 (0.5%) | 2.12 (0.5%) | **0.39** (0.0%) | 2.42 (1.2%) | 1.44x | 1.29x | 100.0% | 100.0% | Synthetic upper bound (`a4 = 8.00x`!) |
| `adv_deep` (deep parens) | 2.00 (0.5%) | 2.56 (0.0%) | 2.60 (0.4%) | 2.03 (2.0%) | **1.89** (0.5%) | **0.78x** | **1.06x** | 100.0% | 0.0% | Breaks fixed-depth ZMM folding |
| `adv_long90` (>64t stmts) | 3.93 (1.5%) | 3.98 (2.5%) | 3.94 (1.5%) | 3.96 (5.1%) | **3.62** (0.0%) | 0.99x | **1.09x** | 0.0% | 0.0% | Exceeds 64-tok ZMM window |
| `adv_switch` (switch/case) | 2.25 (1.8%) | 2.61 (7.3%) | **5.92** (0.0%) | 2.73 (1.1%) | **1.76** (0.6%) | **0.86x** | **1.28x** | 0.0% | 18.2% | `a3` blows up `2.63x` on control breaks |
| `adv_chain4` (4-hop `->`) | **1.51** (0.7%) | 2.48 (0.8%) | 2.53 (0.4%) | 1.58 (0.6%) | 2.00 (0.0%) | **0.61x** | 0.76x | 100.0% | 0.0% | Serial pointer-chase breaks ZMM |

*(Parentheses show 3-pad spread `(max - min) / median`. `a1p` matched `a1` within `0.02 ns/tok` everywhere.)*

### Hold 3 Hardware PMCs (13 Passes = 1 Warmup + 12 Timed, Pad 0, 100.00% Running) `(M)`

| Input | Arm | User Cyc | Insns | **IPC** | Branches | BMiss | BMiss % | Key Microarchitectural Takeaway |
|---|---|---:|---:|---:|---:|---:|---:|---|
| `sqlite3.wfr` | `a5` | 197.93 M | 614.87 M | 3.11 | 85.32 M | 3,396.6 K | 3.98% | Baseline |
| `sqlite3.wfr` | `a1` | **174.01 M** | 370.47 M | **2.13** | 35.26 M | **2,180.6 K** | 6.18% | **`-39.7%` insns & `-35.8%` bmiss, but IPC collapses `3.11->2.13` (2-port `VPERMB`/`VPERMD`)** |
| `sqlite3.wfr` | `a4` | 215.53 M | 589.66 M | 2.74 | 80.73 M | **3,941.9 K** | 4.88% | **`+16.1%` MORE branch misses** from 81% stencil miss + fallback transitions |
| `sqlite3.wfr` | `a7` | 184.94 M | 465.27 M | 2.52 | 72.31 M | 3,502.3 K | 4.84% | `-24.3%` insns, `3.7 KiB` hot `.text`, `-6.6%` cyc |
| `raddbg.wfr` | `a5` | 389.93 M | 1,663.15 M | 4.27 | 230.54 M | 4,516.4 K | 1.96% | High IPC on dense member/call code |
| `raddbg.wfr` | `a1` | **405.75 M** | 1,382.01 M | **3.41** | 159.82 M | 3,651.4 K | 2.28% | **`+4.1%` SLOWER!** `-19.1%` bmiss overwhelmed by IPC drop & 60% fallback |
| `raddbg.wfr` | **`a7`** | **340.84 M** | **1,201.03 M** | 3.52 | 184.78 M | 4,843.6 K | 2.62% | **`-12.6%` cycles & `-27.8%` insns — clean winner on unity builds** |
| `adv_ideal` | `a5` | 116.46 M | 876.67 M | **7.53** | 112.19 M | 9.2 K | 0.01% | Zen 5 saturates 8-wide scalar decode/retire |
| `adv_ideal` | `a1` | 81.61 M | 236.77 M | **2.90** | 12.05 M | 9.3 K | 0.08% | **Hard Zen 5 2-port ZMM permute ceiling (`12.1 cyc/tok` even at 0.01% bmiss!)** |
| `adv_ideal` | `a4` | **17.89 M** | 101.54 M | 5.67 | 14.28 M | 7.7 K | 0.05% | **`8.00x` synthetic mirage — proves why synthetic benchmarks lie** |

---

## 4. Hold 4 — Non-Strawman Frontend (`proto_front_v2.c`) & End-to-End Streaming (`proto_e2e_stream.c`) `(M)`

### Hold 4A — Non-Strawman Frontend Shootout (`LEX + INTERN + PP + STRUCT`, 3 Placement Pads) `(M)`

Every arm starts from Wavefront's real **V3 `VPERMB` 128B LUT + parallel `wf_op_first`/`wf_op_second` + in-block comment absorption + `VPCOMPRESSB` + 4-way SoA `T1S` + 64-wide AVX-512 `STRUCT`**, with `O(dirty)` L2 reset strictly outside the timed region:

- **`v3_split` (Baseline):** Faithful 32,768-token decoupled `WfTile` (`LEX` -> `INTERN` -> `PP` with `macro_flags[]` probe + `buf1->buf0` token copy -> 64-wide `STRUCT`).
- **`v3_bit31` (Winner):** Keeps the exact 32,768-token decoupled `WfTile`, packs `macro_bit` into bit 31 of `T1S`/`L2` intern IDs, and uses 16-wide `_mm512_movepi32_mask` to skip the `buf1->buf0` PP copy and `macro_flags[]` lookup on macro-free chunks with zero extra probes.
- **`v3_tile`:** Same as `v3_bit31` with `4,096`-token L1D tiles instead of `32,768`-token L2 tiles.
- **`v3_inline` / `v3_ring`:** Fused single-pass inline lex+intern (no decoupled `LEX`/`INTERN` stage boundary) with linear or ring token buffer.
- **`v3_scan` (Absolute Physical Scan Floor):** V3 `VPERMB+VPCOMPRESSB` raw byte scan ONLY (deletes 100% of interning, PP, macros, and STRUCT).

| Corpus (Tokens, `T1S` Hit %) | `v3_split` (Base) | **`v3_bit31`** | `v3_tile` (4K) | `v3_inline` | `v3_ring` | `v3_scan` (Floor) | **`split / bit31`** | `split / scan` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| **`sqlite3.c`** (`1.107M`, 77.8%) | 6.59 (0.6%) | **4.96** (1.6%) | 4.94 (0.8%) | 5.03 (2.2%) | 4.94 (2.4%) | 1.65 (0.6%) | **1.33x** | 3.99x |
| **`shell.c`** (`181.5K`, 78.3%) | 6.99 (1.1%) | **5.24** (1.1%) | 5.27 (1.1%) | 5.24 (0.2%) | 5.18 (0.4%) | 1.83 (0.5%) | **1.33x** | 3.82x |
| **`lua33.c`** (`118.3K`, 78.9%) | 6.69 (0.7%) | **5.00** (1.2%) | 5.00 (1.4%) | 5.30 (2.8%) | 5.22 (2.1%) | 1.32 (0.8%) | **1.34x** | 5.07x |
| **`musl.c`** (`320.0K`, 86.8%) | 5.74 (0.7%) | **4.07** (1.7%) | 4.05 (1.2%) | 3.79 (2.1%) | 3.70 (1.4%) | 1.11 (0.9%) | **1.41x** | 5.17x |
| **`rad.c`** (`2.896M`, **30.2%**) | 4.90 (0.6%) | **3.96** (1.0%) | 3.98 (0.5%) | **4.91** (3.9%) | 4.80 (4.0%) | 1.36 (0.7%) | **1.24x** | **3.60x** |
| `adv_comments` (`533.8K`, 100%) | 2.09 (0.5%) | **1.86** (0.5%) | 1.87 (0.0%) | 2.20 (0.5%) | 2.06 (1.0%) | 0.99 (0.0%) | **1.12x** | 2.11x |
| `adv_longid` (`387.2K`, **0.0%**) | 4.04 (2.5%) | **3.68** (2.7%) | 3.66 (1.6%) | **4.85** (10.9%) | **4.62** (6.9%) | 1.87 (0.5%) | **1.10x** | 2.16x |
| `adv_strings` (`756.3K`, 100%) | 4.44 (0.2%) | **4.19** (0.2%) | 4.19 (0.2%) | 4.34 (0.0%) | 4.22 (0.2%) | 3.59 (0.6%) | **1.06x** | **1.24x** |
| `adv_dirs` (`524.3K`, 100%) | 4.73 (10.6%) | **4.41** (6.6%) | 4.23 (0.7%) | **4.94** (0.4%) | 4.68 (0.4%) | 3.60 (0.3%) | **1.07x** | **1.31x** |

**Hold 4A PMCs (8 reps, Pad 0, 100.00% running) — Falsification of Naive Single-Pass Lex+Intern Fusion `(M)`:**
- **`sqlite3.c`**: `v3_bit31` cut user cycles **`-17.3%`** (`529.6 M -> 437.7 M`), insns `-10.6%`, and branch misses **`-22.7%`** (`11,294 K -> 8,732 K`).
- **`rad.c` (30.2% `T1S` hit — realistic long-identifier C codebase!)**: `v3_bit31` cut user cycles **`-12.9%`** (`1,078.4 M -> 939.2 M`) and branch misses **`-18.6%`** (`15,605 K -> 12,707 K`), whereas **`v3_inline` REGRESSED `+5.6%` cycles (`1,139.3 M`) and `+8.4%` insns** (`adv_longid` regressed **`+20.0%`** wall time and `+8.7%` cycles)! Fusing `LEX` and `INTERN` destroys the vectorization batch boundary when identifiers miss `T1S` and forces scalar L2 probes into the 64B `VPERMB/VPCOMPRESSB` loop — confirming [buster#5697](../wavefront-pass-boundaries-5697-test-2026-12-26/README.md) on real hardware.

### Hold 4B — End-to-End Streaming Prototype (`proto_e2e_stream.c`, 3 Placement Pads) `(M)`

All three arms use faithful V3 lexing + `T1S` interning + real x86-64 code emission (`100.000%` byte-exact token/code parity verified across all 5 corpora including 2.896M tokens of `rad.c`):
- **`e0` (Baseline):** Decoupled 32K `WfTile` V3 `LEX` -> `INTERN` -> `PP` copy -> scalar expression lowering + `flush_mops`.
- **`e1` (`A8-RWC64`):** Unified `T1S` (macro bit-31 + cached local slot displacement in the same 64B line) + zero-copy PP skip + `RWC64` expression windows.
- **`e2` (`A8-Shunt`):** Unified `T1S` + zero-copy PP skip + compact flat shunting-yard lowering.

| Corpus | `e0` (`ns/tok`, GB/s) | `e1` (`ns/tok`, GB/s) | `e2` (`ns/tok`, GB/s) | `e0 / e1` | `e0 / e2` | PMC Cyc Drop (`e1` / `e2`) | PMC BMiss Drop (`e1` / `e2`) |
|---|---:|---:|---:|---:|---:|---:|---:|
| **`sqlite3.c`** | 10.69 (0.80) | **6.85** (1.25) | 9.28 (0.93) | **1.56x** | 1.15x | **`-27.6%`** / `-10.3%` | **`-39.1%`** / `-10.3%` |
| **`shell.c`** | 11.05 (0.59) | **6.96** (0.94) | 9.21 (0.71) | **1.59x** | 1.20x | — | — |
| **`lua33.c`** | 10.65 (0.56) | **6.64** (0.90) | 8.64 (0.69) | **1.60x** | 1.23x | — | — |
| **`musl.c`** | 9.75 (0.49) | **5.56** (0.86) | 7.58 (0.63) | **1.75x** | 1.29x | — | — |
| **`rad.c`** | 7.68 (0.91) | **6.02** (1.16) | 6.94 (1.00) | **1.28x** | 1.11x | **`-16.7%`** / `-6.1%` | **`-28.0%`** / `-2.2%` |

**Crucial Methodological Contrast (Why `Hold 3` Must Govern Backend Selection, Not `Hold 4B` Alone):** In `Hold 4B`, `e1` sees `98%-99%` `RWC64` window coverage (`19,627/19,811` on `sqlite3`, `53,397/54,547` on `rad.c`) because `proto_e2e_stream.c` lowers raw brace-delimited expression streams without full C17 declarations/casts/struct-member type chases. When full C17 statement semantics are enforced on real `WFR1` traces in **`Hold 3`**, `RWC64` coverage drops to **`40.2%` on `raddbg` and `67.2%` on `sqlite3`**, turning `RWC64` into **`0.97x` (slower!) on `raddbg`** and **`1.15x` on `sqlite3`**, while `A7_SHUNT_LUT` holds **`1.08x-1.68x` across all 8 corpora**. Both Hold 4B (`e2` unified `T1S` + zero-copy PP) and Hold 3 (`A7` compact flat lowering) combine cleanly without `RWC64`'s 10 KiB `.text` cost and fallback cliffs.

---

## 5. Bottom-Up Zen 5 Silicon Arithmetic & Full 12-Architecture Evaluation

### Bottom-Up Cold Cycle Model on `sqlite3.c` (`9,507,037 B`, `671,742` post-PP toks, `1,569,952 B` `.o`)

| Stage / Ownership | `main` (`d4857bb`) `(M)` | Target 4-Part Arch `(P)` | Irreducible Floor `(F)` | `insns/tok` (`M -> P -> F`) | `bmiss/tok` (`M -> P -> F`) | Mechanism / Why Floor Holds |
|---|---:|---:|---:|---|---|---|
| Cold Kernel + I/O + `.o` | `4.85 M` (7.2 c/t) | `3.4-4.1 M` | `3.10 M` | — | — | `#5349` 2 MiB THP dense front + `#5673` Cold Floor A (`3.10 M` over / `4.15 M` new) |
| `READ` + `LEX` | `9.26 M` (13.8 c/t) | `7.5-8.2 M` | `5.80 M` | `27.6 -> 22 -> 18` | `0.18 -> 0.13 -> 0.10` | `v3_scan` floor (`Hold 4A`) + `#5242` / `#5236` in-block literals & `//` warp |
| `INTERN` + `PP` + `STRUCT` | `9.95 M` (14.8 c/t) | `6.2-7.0 M` | `4.70 M` | `35.1 -> 24 -> 18` | `0.16 -> 0.10 -> 0.08` | **Rank #2:** `v3_bit31` zero-copy PP bypass + unified 64B `T1S` (`1.33x` in Hold 4A) |
| `FILE_SCOPE` | `2.23 M` (3.3 c/t) | `1.2-1.5 M` | `1.00 M` | `9.0 -> 5 -> 4` | `0.04 -> 0.02 -> 0.02` | **Rank #3:** `top_end_mask` lazy file-scope skip (`raddbg`: `18.3 M -> ~6-9 M`!) |
| `FUNC_BODY` | `22.58 M` (33.6 c/t) | `12.0-14.0 M` | `10.00 M` | `75.4 -> 48 -> 38` | `0.56 -> 0.30 -> 0.22` | **Rank #1:** `<=12 KiB` hot `.text` `A7_SHUNT_LUT` + 1-byte type fast path (cures `222K` L1I & `3.93M` OC misses!) |
| `ENCODE` + `ELF_WRITE` | `2.25 M` (3.4 c/t) | `1.8-2.0 M` | `1.80 M` | `9.9 -> 8.5 -> 8` | `0.03 -> 0.02 -> 0.02` | Already 16-wide AVX-512 `3.07 IPC`; `#5238` fixes `ELF_WRITE` `1.47 IPC` on `raddbg` |
| **Cold Total** | **`51.91 M`** (`9.76 ms`) | **`32.1-36.8 M`** (**`1.41x-1.62x`**) | **`26.40 M`** (**`1.97x`**) | **`157 -> 108 -> 86`** | **`0.97 -> 0.57 -> 0.44`** | **`10x` would require `<= 5.19 M` total (< kernel+scan floor alone!)** |

*(Sum of warm stages in `main` is `46.27 M`; cold user overhead adds `0.78 M` for `47.06 M` user + `4.85 M` kernel = `51.91 M`.)*

### Ranked Evaluation of All 12 Candidate Architectures (Including Explicitly Rejected Designs)

| Rank / Status | Architecture | Work Eliminated / Remaining | Working Set / `.text` | Measured / Derived Result on 9700X | Verdict |
|---|---|---|---|---|---|
| **#1 (PROCEED)** | **`A7`: Hot/Cold L1I-Diet Flat Lowering Core (`<=12 KiB` Hot `.text`, `A7_SHUNT_LUT` + 1-Byte Type Tag + Cold C17 Split)** | Eliminates 120-fn recursive call graph, L1I thrashing (`3.8-15.9M` misses), OC misses (`3.9-12.6M`), and cold C17 branches in hot loop. Keeps full C17 via out-of-line slow path. | `<=12 KiB` hot `.text` (`3.7 KiB` in proto); `<=4 KiB` flat stacks in L1D | **Won 8/8 real corpora (`1.08x-1.68x` vs already-compact `a5`, `-11%..-48%` smaller `.text`); bigger upside vs `main`'s 92 KiB recursive core (`-35%..-45%` `FUNC_BODY`)** | **Highest-leverage single-thread architectural change** |
| **#2 (PROCEED)** | **`A2-Bit31` + Unified `T1S`: Bit-31 Macro-Tagged Zero-Copy PP Bypass + Cached Local Slot in 64B `T1S` Line** | Eliminates `buf1->buf0` PP token copy (~14-29 MB/TU), per-ident `macro_flags[]` probes, and separate local-var hash lookup. Preserves 32K decoupled `WfTile`. | 32K `WfTile` in L2; `64 B` `T1S` line | **`1.24x-1.41x` across all 5 real C corpora (`-12.9%..-17.3%` cyc, `-18.6%..-22.7%` bmiss), `1.06x-1.12x` on all 4 adversarial suites, ZERO regressions** | **Cleanest proven frontend architecture win** |
| **#3 (PROCEED)** | **`A10`: Demand-Driven Lazy File-Scope Declaration Parsing (`top_end_mask` Boundary Index)** | Skips parsing 80%-95% of unreferenced header prototypes, structs, enums, and static inlines on demand via 1-pass AVX-512 top-level terminator index. | `1 bit/64 toks` + sparse decl offset table in L1/L2 | `FILE_SCOPE` is `18.3 M` (`11.4%`) on `raddbg`, `4.5-4.8 M` on `radbin`/`lnk`, `~16%` on `musl1336` `(M)`; lazy skip cuts `FILE_SCOPE` `40%-65%` `(P)` (`5-10 M` saved on `raddbg`) | **Biggest non-body win on header-heavy & unity builds** |
| **#4 (PROCEED)** | **`A6`: Single-Front 2 MiB THP Arena + Minimal-Syscall OS + Vectorized `ELF_WRITE`** (tracked in `#5349`, `#5238`, `#5673`) | Eliminates 4 KiB page-fault storms, duplicate `fstat`, late libc init, and scalar `Elf64_Rela` `1.47 IPC` stalls. | `ceil(touched / 2 MiB)` dense front | Saves `1.5-10 M` cold kernel cycles (`#5673` Cold Floor A) + `~1 M` on `raddbg` `ELF_WRITE` | **Already partially tracked (`#5349`, `#5238`); essential to unlock cold ceiling** |
| **#5 (CONDITIONAL)** | **`A1_RWC64`: 64-Token ZMM Register-Window Lowerer** | Eliminates scalar expr loop on straight-line `<=64`-tok C expressions (`-39.7%` insns, `-35.8%` bmiss on `sqlite3.wfr`). | `9.9 KiB` hot `.text` (eats 31% of L1I!) | **Mixed:** `1.15x-1.16x` on `sqlite3`/`shell`, **`0.97x` SLOWER on `raddbg`**, `0.89x` on `ctest220`, `0.61x-0.78x` on `adv_chain4`/`adv_deep`; Zen 5 2-port permute caps ideal IPC at `2.90` | **Do NOT deploy as default backend; only revisit if selectively gated after #1 fits L1I** |
| **REJECTED** | **`A4_STENCIL256`: Top-256 Skeleton Copy-and-Patch Template Compiler** | Attempts O(1) template copy per statement skeleton. | `1.5 KiB` dispatch + template table | **`8.00x` on synthetic `adv_ideal`, REGRESSED `-5% to -10%` on 7/8 real corpora (`+16.1%` bmiss on `sqlite3.wfr`)**; real C has `3,001-10,539` unique skeletons (`10%-22%` fast hit rate!) | **REJECTED — synthetic mirage falsified on real C** |
| **REJECTED** | **`A2-Inline` / `A2-Ring`: Single-Pass Fused Lex+Intern+Lower (Pass Deletion)** | Deletes `WfTile` intermediate token buffer between `LEX` and `INTERN`. | Small ring in L1D | **REGRESSED `+5.6%` cycles / `+8.4%` insns on `rad.c` (30.2% `T1S` hit) and `+20.0%` wall time on `adv_longid`** (`Hold 4A`); breaks SIMD batching on L2 intern misses | **REJECTED — decoupled `WfTile` beats scalar pass fusion on Zen 5** |
| **REJECTED** | **`A3_COL512`: 512-Token Multi-Pass Columnar SIMD Lowerer** | Batches 512 tokens across statements into columnar passes. | `8.2 KiB` `.text` + wide SoA tile | **Loses to `a1` on 8/8 real corpora and to `a5` on 4/8 (`0.88x-0.90x` on `raddbg`/`radbin`); blows up `2.63x` on `adv_switch`** | **REJECTED — control-flow boundaries break wide columnar passes** |
| **REJECTED** | **`A9`: Whole-File Branchless Data-Parallel Parsing / AST-Free Prefix-Scan Compiler (Zero Scalar Lowering)** | Attempts purely branchless AVX-512 parsing & lowering of arbitrary C17. | Huge mask/permute intermediates | C17's context-sensitive typedef grammar, arbitrary pointer chains (`adv_chain4` = `0.61x`!), implicit conversions, and Zen 5's `448`-ROB branchless cliff (`llm-memory`) + 2-port permute cap IPC at `<=2.90` | **REJECTED — C17 semantics + Zen 5 permute/ROB physics block it** |
| **REJECTED** | **`A11`: Multi-Token Dispatch / Fused Row Lowerer (`#5822` & prior `M1` / Design E')** | Multi-token jump tables (`#5822`) or fused lex+lower (`M1`). | Large jump tables thrashing L1I/BTB | Prior 9700X records: `#5822` covers `<=6%` of `sqlite3.c` (closed); `M1` regressed vs decoupled stages (`#5697`) | **REJECTED — already falsified in `buster-performance` records** |
| **REJECTED** | **`A12`: Speculative Pre-Decoding / JIT Codegen / Dynamic Specialization of Compiler** | Generates specialized native machine code at compile time for hot headers/macros. | JIT startup > entire compile! | Entire cold `sqlite3.c` compile is `9.76 ms` (`ctest220` is `3.21 ms`); any runtime JIT/specialization costs more than the whole compile | **REJECTED — startup cost exceeds total cold compile budget** |
| **OUT-OF-SCOPE (Constraint Violation)** | **Relaxed-Constraint Multipliers (`#5249` Warm Daemon, `#5254` Header Snapshots, 8-Core Parallelism, `#6430` Buster L0 Language)** | Eliminates cold kernel (`#5249`), header re-lex/parse (`#5254`), 1-thread limit (8 cores), or C17 context-sensitive grammar (`#6430`). | — | Only way to exceed `2x` and approach `>=10x`, but explicitly violates the strict single-thread cold `0C` C17 constraints | **Explicitly separated from strict `0C` ceiling** |

---

## 6. Reproducibility & File Index

All prototype C sources, benchmark scripts, raw `perf stat` / `--perf-stages` / 3-pad logs, host receipts, and SHA-256 hashes are stored in this directory:

- `protos/proto_kernel_floor.c` — Zero-compiler Linux kernel + I/O + AVX-512 scan floor binary (`Hold 2`).
- `protos/proto_bodies_v2.c` — 6-arm backend shootout (`a5`, `a1`, `a1p`, `a3`, `a4`, `a7`) on real `WFR1` traces + 5 adversarial suites (`Hold 3`).
- `protos/proto_front_v2.c` — 6-arm non-strawman V3 frontend shootout (`v3_split`, `v3_bit31`, `v3_tile`, `v3_inline`, `v3_ring`, `v3_scan`) on 5 real corpora + 4 adversarial suites (`Hold 4A`).
- `protos/proto_e2e_stream.c` — 3-arm end-to-end streaming prototype (`e0`, `e1`, `e2`) with 100% parity verification (`Hold 4B`).
- `protos/arch_census.c` — `WFR1` corpus structure, distinct-identifier, 64-tok window, tier, and skeleton-entropy census tool.
- `scripts/` — Exact scripts run under `exclusive.sh` on `benchpress` (`hold1_main_baseline.sh`, `holdA2_rest.sh`, `holdA3_final.sh`, `hold2_kernel_floor.sh`, `hold3_bodies.sh`, `hold4_front_e2e.sh`, `queue.sh`, `analyze_9700x.py`).
- `raw/hold{1,2,3,4}/` — Unedited 9700X `perf stat`, `--perf-stages`, 3-pad timing logs, binary symbol sizes, binary SHA-256s, and before/after host receipts.
- `summary/all_9700x_tables.txt`, `summary/wfr1_census.txt` — Machine-parsed summary tables.
- `provenance.txt`, `sha256sums.txt` — Full hardware/software provenance and file integrity checksums.

---
Agent session: v1/default/jetski_remote_agents_3p_devbox/cb9c0431-df7f-4645-9c47-ce41f2c50c4d (Google Antigravity session ID; no share URL is exposed)
Model: Google Antigravity (exact model identifier not exposed to the session)
