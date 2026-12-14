# Wavefront v3 Milestone M1 — Standalone Lowering Kernels (9700X Receipts & Refutation Verdict)

- **Tracking issue:** [buster14a/buster#4961](https://github.com/buster14a/buster/issues/4961) (includes 2026-12-12 amendment: `C1-T2` + `C1-T4`, packed `C1-V`, branch-free and predicted-branch variants of every form, exact recording-coverage share, and whole-input cycle estimate)
- **Commits (`buster14a/buster`, branch `wavefront-engine`):** `954863bb2` + `fc0c4bf724b63e9648e690acf6de119eca3cff5d` (`tools/wavefront/wf_kernels.c` only; **zero engine file changes**)
- **M0 WFR1 trace baseline:** `4c2484d6bb7a24ee1e9e16ca03ea2165a35e7893` (published in `docs/measurements/wavefront-m0-2026-12-12/`)
- **Host:** AMD Ryzen 7 9700X (`benchpress`), pinned once to physical core 2 (`taskset -c 2`), under `~/buster-fast-bench/exclusive.sh` per placement
- **Placements:** 3 code placements (`-DWFK_PAD_BYTES=0`, `1024`, `2048`), compiled with `clang -O3 -march=znver5 -Wall -Wextra -Werror`
- **Counters:** Linux `perf_event_open`, at most 4 hardware events per pass, never multiplexed (`GLOBAL min_run_pct = 100.00%` across every pass, placement, and corpus; retiring share = `ret_ops / (8 * cycles)` for Zen 5's 8-wide retire width)
- **Correctness:** 0 compiler warnings, 0 ASan+UBSan errors (`-O1 -fsanitize=address,undefined`), and **0 mismatches across all 12 cross-form bit-exact checks** (`C1-Q-br`, `C1-T2`, `C1-T2-br`, `C1-T4`, `C1-T4-br`, `C1-V-pack`, `C1-V-pack-br` vs `C1-Q`; `C2`, `C2-br`, `C2-scalar-br` vs `C2-ref`; `C3-T8`, `C3-br` vs `C3-ref`) across all 5 corpora (6,106,295 covered body tokens).

## Verdict: **M1 REFUTED** (per amended `#4961` whole-input estimate & original thresholds)

| Criterion (amended `#4961`) | Pass gate | Refuted if | `sqlite3` | `lua33` | `musl1336` | `raddbg_main` | `rad5` | Result |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Coverage (% body toks) | `>= 90%` sqlite, `>= 85%` others | `< 80%` any | **98.50%** | **100.00%** | **98.18%** | **100.00%** | **100.00%** | PASS |
| Best `C1` (cyc/tok; part guide) | `<= 8.0` | `> 12.0` guide | **31.27** (`T4-bf`) | **27.11** (`Q-br`) | **28.20** (`Q-br`) | **20.89** (`Q-br`) | **22.55** (`Q-br`) | **2.6×–3.9× over** |
| Best `C2+C3` (cyc/rec; part guide) | `<= 12.0` | `> 18.0` guide | **52.58** (`bf`) | **46.52** (`bf`) | **46.74** (`bf`) | **59.63** (`br`) | **63.77** (`br`) | **3.9×–5.3× over** |
| Covered sum `B3+B3b+C1+C2+C3` (cyc/tok) | `<= 19.6` (100%) | — | **72.67** | **60.56** | **72.08** | **59.76** | **68.23** | **3.1×–3.7× over** |
| **Whole-input est. (`1.25*cov + 49.2*uncov`)** | **`<= 13.5 M`** (sqlite) | **`> 17.0 M`** (sqlite) | **49.59 M** (`49.18 + 0.41`) | **14.79 M** (`75.7/tok`) | **26.47 M** (`26.21 + 0.27`) | **124.71 M** (`74.7/tok`) | **290.75 M** (`85.3/tok`) | **REFUTED (`2.92×`)** |
| M0 WFR1 recording share (`wfr_ev / recs`) | reported | — | **20.28%** (`60,791/299,705`) | **24.94%** (`22,145/88,801`) | **23.17%** (`36,659/158,186`) | **24.53%** (`177,296/722,694`) | **22.78%** (`367,380/1,612,768`) | reported |

*(Note: on `sqlite3.c`, `549,647` total body tokens = `541,408` covered + `8,239` uncovered (`5` functions containing `_Generic` or non-standard tokens). Even `C2+C3` alone (`29.11 * 1.25 * 541,408 = 19.70 M` cycles) or `C1` alone (`31.27 * 1.25 * 541,408 = 21.16 M` cycles) already exceeds `#4961`'s `17.0 M` whole-input refutation line on its own.)*

Per `#4961` (*"The estimate above 17 M ... the lowering track stops and reports."* / *"If the whole-input estimate stays above 17 M with every form of C1, the lowering track stops at M1 and M2's gains stand alone."*), the standalone 5-pass lowering core stops at M1 and is **not** integrated into the compiler (**M3 skipped**); **M2's front-end, file-scope, in-process batch-replay, and cold-start improvements stand alone.**

## 3-Placement Medians (cyc/unit, 3-placement min..max, IPC, Zen 5 ret %, BM/unit)

### `sqlite3.wfr` (`2,597/2,602` funcs, `541,408/549,647` toks = `98.50%`, `299,705` recs, `210,771` mops, `15` reps)
- **M0 WFR1 recording share:** `60,791 / 299,705` (**20.28%** of records in covered functions; `61,719` events in file including the 5 uncovered functions). Oracle checks on that 20.28% subset: `anchored_order 98.90%`, `all_order 99.33%`, `types 90.06%`, `forms 77.00%`, `memb_off 99.64%`. All 12 cross-form implementations agree on **100% of tokens** (`0` mismatches).
- **Packed `C1-V` stats:** `2,749` packed 64-tok windows, `83,647` packed tokens (`47.5%` window lane occupancy, `16.4%` pure-interior token share).

| Pass | cyc/unit (3p med) | 3p range | cyc/tok | ins/unit | IPC | ret % (`/8`) | BM/unit |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `B3` | 11.40 /tok | 11.38..11.65 | 11.40 | 30.67 | 2.69 | 30.9% | 0.1757 |
| `B3-refcount` (Owner's option) | 14.88 /tok | 14.86..15.07 | 14.88 (+3.48) | 35.18 | 2.37 | 26.9% | 0.2614 |
| `B3b (AVX-512)` | 0.90 /tok | 0.90..0.90 | 0.90 | 2.17 | 2.42 | 32.1% | 0.0002 |
| `C1-Q (bf)` | 44.31 /tok | 44.29..44.35 | 44.31 | 187.67 | 4.24 | 49.6% | 0.0578 |
| `C1-Q-br` | 31.46 /tok | 31.15..31.60 | 31.46 | 90.36 | 2.86 | 30.0% | 0.4011 |
| `C1-T2 (bf)` | 34.56 /tok | 34.56..34.60 | 34.56 | 113.79 | 3.29 | 40.3% | 0.0651 |
| `C1-T2-br` | 38.65 /tok | 38.56..39.09 | 38.65 | 110.88 | 2.87 | 31.5% | 0.6904 |
| `C1-T4 (bf)` | **31.27 /tok** | 31.27..31.28 | **31.27** | 83.27 | 2.66 | 36.0% | 0.0739 |
| `C1-T4-br` | 40.20 /tok | 40.18..40.20 | 40.20 | 84.31 | 2.10 | 28.5% | 0.2586 |
| `C1-V-pack (bf)` | 52.67 /tok | 52.66..52.69 | 52.67 | 186.96 | 3.55 | 41.0% | 0.4525 |
| `C1-V-pack-br` | 38.02 /tok | 37.93..38.07 | 38.02 | 107.30 | 2.83 | 30.8% | 0.5453 |
| `C1-V-win (pk, standalone)` | 59.02 /ptk | 58.64..59.72 | 9.12 | 97.27 | 1.65 | 19.2% | 1.0588 |
| `C2 (bf SIMD)` | **14.12 /rec** | 14.01..14.24 | 7.82 | 49.11 | 3.45 | 42.6% | 0.0028 |
| `C2-br (SIMD)` | 17.27 /rec | 17.15..17.28 | 9.56 | 43.52 | 2.52 | 31.5% | 0.1271 |
| `C2-scalar-br` | 28.95 /rec | 28.75..28.97 | 16.03 | 67.13 | 2.32 | 26.3% | 0.4449 |
| `C3-T8 (bf)` | **32.40 /rec** | 31.82..33.05 | 17.93 | 92.46 | 2.80 | 38.0% | 0.0272 |
| `C3-scalar (bf)` | 72.47 /rec | 72.39..72.56 | 40.12 | 330.78 | 4.56 | 51.8% | 0.4631 |
| `C3-br (sc)` | 44.75 /rec | 44.72..44.90 | 24.77 | 159.02 | 3.55 | 40.8% | 0.5960 |
| `C2+C3 (bf)` | **52.58 /rec** | 50.53..52.76 | **29.11** | 141.57 | 2.69 | 35.4% | 0.0578 |
| `C2+C3 (br)` | 62.81 /rec | 62.81..62.89 | 34.77 | 202.55 | 3.22 | 37.7% | 0.7384 |
| **Best Sum (`B3+B3b+C1-T4+C2+C3(bf)`)** | **72.67 /tok** | 71.43..73.03 | **72.67** | — | — | — | — |
| **Whole-Input Est. (`1.25*cov + 49.2*uncov`)** | **49.59 M cyc** | 48.74..49.83 M | **90.21 /all** | — | — | — | — |

### `lua33.wfr` (`1,088/1,088` funcs, `195,393` toks = `100.00%`, `88,801` recs, `65,380` mops, `15` reps)
- **M0 WFR1 recording share:** `22,145 / 88,801` (**24.94%**). Oracle: `anchored_order 99.53%`, `all_order 99.82%`, `types 83.99%`, `forms 73.92%`, `memb_off 99.06%`. `0` mismatches.
- **Packed `C1-V`:** `707` windows, `10,531` packed toks (`23.3%` occupancy, `5.4%` pure share).

| Pass | cyc/unit (3p med) | 3p range | cyc/tok | ins/unit | IPC | ret % (`/8`) | BM/unit |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `B3` / `B3-refcount` / `B3b` | 11.33 / 13.97 (+2.64) / 0.92 | 11.25..11.37 | 12.25 | 34.3 / 38.0 / 2.2 | 3.02 | 34.2% | 0.1429 / 0.0003 |
| `C1-Q (bf)` / `C1-Q-br` | 43.91 / **27.11** | 27.10..27.18 | **27.11** | 189.2 / 85.0 | 4.31 / 3.13 | 50.4 / 32.7% | 0.0250 / 0.2994 |
| `C1-T2 (bf)` / `C1-T2-br` | 32.95 / 38.10 | 32.89..32.97 | 32.95 | 109.2 / 104.6 | 3.31 / 2.75 | 40.8 / 30.0% | 0.0261 / 0.7185 |
| `C1-T4 (bf)` / `C1-T4-br` | 29.06 / 36.84 | 29.05..29.13 | 29.06 | 76.9 / 78.5 | 2.65 / 2.13 | 36.3 / 29.5% | 0.0315 / 0.1915 |
| `C1-V-pack (bf)` / `-br` / `-win` | 50.93 / 31.12 / 69.91 /ptk | 31.11..31.18 | 31.12 | 198.8 / 100.5 / 137.8 | 3.90 / 3.23 | 45.1 / 34.7% | 0.3012 / 0.3746 |
| `C2 (bf)` / `C2-br` / `C2-sbr` | 15.08 / **14.29** / 25.21 | 14.28..14.31 | 6.49 | 50.5 / 44.3 / 67.5 | 3.36 / 3.10 | 41.5 / 38.7% | 0.0039 / 0.0486 |
| `C3-T8 (bf)` / `C3-sc` / `C3-br` | **31.92** / 69.03 / 41.36 | 31.41..31.99 | 14.51 | 104.4 / 332.1 / 161.3 | 3.27 / 3.90 | 43.3 / 44.7% | 0.0088 / 0.4539 |
| `C2+C3 (bf)` / `C2+C3 (br)` | **46.52** / 59.54 | 46.12..46.85 | **21.14** | 154.9 / 205.5 | 3.33 / 3.45 | 43.1 / 40.3% | 0.0223 / 0.6079 |
| **Best Sum / Whole-Input Est.** | **60.56 /tok** | 60.36..60.57 | **75.70 /all** | **14.79 M cyc** (`1.25×cov + 0`) | — | — | — |

### `musl1336.wfr` (`2,902/2,924` funcs, `290,876/296,282` toks = `98.18%`, `158,186` recs, `143,976` mops, `15` reps)
- **M0 WFR1 recording share:** `36,659 / 158,186` (**23.17%**; `37,520` events in file). Oracle: `anchored_order 93.19%`, `all_order 94.10%`, `types 77.85%`, `forms 73.81%`, `memb_off 94.72%`. `0` mismatches.
- **Packed `C1-V`:** `2,292` windows, `46,835` packed toks (`31.9%` occupancy, `17.5%` pure share).

| Pass | cyc/unit (3p med) | 3p range | cyc/tok | ins/unit | IPC | ret % (`/8`) | BM/unit |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `B3` / `B3-refcount` / `B3b` | 17.36 / 20.08 (+2.72) / 1.08 | 17.28..17.81 | 18.44 | 53.1 / 58.3 / 2.7 | 3.06 | 34.3% | 0.1737 / 0.0004 |
| `C1-Q (bf)` / `C1-Q-br` | 42.95 / **28.20** | 28.17..28.21 | **28.20** | 182.7 / 87.6 | 4.25 / 3.11 | 49.8 / 32.9% | 0.0468 / 0.3316 |
| `C1-T2 (bf)` / `C1-T2-br` | 35.08 / 37.70 | 35.06..35.12 | 35.08 | 114.2 / 109.6 | 3.26 / 2.92 | 39.9 / 32.2% | 0.0636 / 0.6516 |
| `C1-T4 (bf)` / `C1-T4-br` | 32.55 / 40.25 | 32.51..32.56 | 32.55 | 84.8 / 86.1 | 2.61 / 2.14 | 35.1 / 29.0% | 0.0839 / 0.2478 |
| `C1-V-pack (bf)` / `-br` / `-win` | 50.65 / 35.47 / 56.45 /ptk | 35.43..35.50 | 35.47 | 179.2 / 104.2 / 103.6 | 3.53 / 2.94 | 40.9 / 32.4% | 0.3822 / 0.4398 |
| `C2 (bf)` / `C2-br` / `C2-sbr` | **15.16** / 16.59 / 26.02 | 15.10..15.37 | 8.24 | 52.5 / 45.6 / 68.1 | 3.41 / 2.75 | 42.0 / 34.2% | 0.0055 / 0.1109 |
| `C3-T8 (bf)` / `C3-sc` / `C3-br` | **30.76** / 70.12 / 43.84 | 30.65..30.82 | 16.73 | 96.8 / 326.3 / 161.3 | 3.15 / 3.68 | 42.6 / 42.2% | 0.0260 / 0.5192 |
| `C2+C3 (bf)` / `C2+C3 (br)` | **46.74** / 62.15 | 46.46..46.75 | **25.42** | 149.3 / 206.9 | 3.19 / 3.32 | 41.9 / 38.8% | 0.0836 / 0.6782 |
| **Best Sum / Whole-Input Est.** | **72.08 /tok** | 71.80..72.53 | **89.35 /all** | **26.47 M cyc** (`26.21 + 0.27`) | — | — | — |

### `raddbg_main.wfr` (`3,477/3,477` funcs, `1,669,559` toks = `100.00%`, `722,694` recs, `668,385` mops, `10` reps)
- **M0 WFR1 recording share:** `177,296 / 722,694` (**24.53%**). Oracle: `anchored_order 85.01%`, `all_order 81.52%`, `types 78.43%`, `forms 83.33%`, `memb_off 98.48%`. `0` mismatches.
- **Packed `C1-V`:** `4,188` windows, `119,364` packed toks (`44.5%` occupancy, `8.9%` pure share).

| Pass | cyc/unit (3p med) | 3p range | cyc/tok | ins/unit | IPC | ret % (`/8`) | BM/unit |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `B3` / `B3-refcount` / `B3b` | 12.14 / 14.15 (+2.01) / 0.86 | 12.10..12.19 | 13.00 | 32.3 / 36.3 / 1.9 | 2.66 | 29.1% | 0.1558 / 0.0002 |
| `C1-Q (bf)` / `C1-Q-br` | 36.65 / **20.89** | 20.86..20.90 | **20.89** | 155.1 / 73.8 | 4.23 / 3.54 | 49.5 / 37.2% | 0.0453 / 0.1868 |
| `C1-T2 (bf)` / `C1-T2-br` | 29.49 / 32.34 | 29.46..29.59 | 29.49 | 96.2 / 92.6 | 3.26 / 2.87 | 40.0 / 31.5% | 0.0565 / 0.5725 |
| `C1-T4 (bf)` / `C1-T4-br` | 27.22 / 33.90 | 27.16..27.28 | 27.22 | 71.0 / 72.0 | 2.61 / 2.12 | 35.3 / 28.8% | 0.0690 / 0.2087 |
| `C1-V-pack (bf)` / `-br` / `-win` | 40.25 / 24.46 / 59.00 /ptk | 24.44..24.51 | 24.46 | 159.9 / 86.7 / 110.5 | 3.98 / 3.54 | 46.0 / 38.2% | 0.2139 / 0.2535 |
| `C2 (bf)` / `C2-br` / `C2-sbr` | **17.59** / 18.18 / 24.90 | 17.29..17.99 | 7.62 | 47.6 / 42.4 / 66.5 | 2.71 / 2.33 | 33.5 / 29.3% | 0.0044 / 0.0871 |
| `C3-T8 (bf)` / `C3-sc` / `C3-br` | 49.94 / 68.18 / **39.18** | 39.14..39.20 | 16.96 | 90.2 / 330.4 / 161.8 | 1.74 / 4.13 | 23.7 / 47.4% | 0.0213 / 0.3657 |
| `C2+C3 (bf)` / `C2+C3 (br)` | 71.94 / **59.63** | 59.51..59.93 | **25.81** | 137.8 / 204.2 | 1.87 / 3.41 | 24.7 / 39.9% | 0.0361 / 0.4586 |
| **Best Sum / Whole-Input Est.** | **59.76 /tok** | 59.60..59.82 | **74.70 /all** | **124.71 M cyc** (`1.25×cov + 0`) | — | — | — |

### `rad5.wfr` (`9,760/9,760` funcs, `3,409,059` toks = `100.00%`, `1,612,768` recs, `1,421,630` mops, `5` reps)
- **M0 WFR1 recording share:** `367,380 / 1,612,768` (**22.78%**). Oracle: `anchored_order 89.82%`, `all_order 89.52%`, `types 80.03%`, `forms 85.28%`, `memb_off 98.76%`. `0` mismatches.
- **Packed `C1-V`:** `10,211` windows, `254,097` packed toks (`38.9%` occupancy, `8.3%` pure share).

| Pass | cyc/unit (3p med) | 3p range | cyc/tok | ins/unit | IPC | ret % (`/8`) | BM/unit |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `B3` / `B3-refcount` / `B3b` | 14.45 / 15.79 (+1.34) / 1.02 | 14.45..14.69 | 15.47 | 34.6 / 38.6 / 2.0 | 2.36 | 26.1% | 0.1617 / 0.0003 |
| `C1-Q (bf)` / `C1-Q-br` | 40.75 / **22.55** | 22.47..22.58 | **22.55** | 171.7 / 80.9 | 4.21 / 3.58 | 49.3 / 37.6% | 0.0450 / 0.1919 |
| `C1-T2 (bf)` / `C1-T2-br` | 33.26 / 33.08 | 33.21..33.33 | 33.26 | 105.5 / 101.3 | 3.17 / 3.09 | 38.8 / 34.0% | 0.0514 / 0.5181 |
| `C1-T4 (bf)` / `C1-T4-br` | 30.65 / 37.51 | 30.59..30.76 | 30.65 | 77.5 / 78.6 | 2.53 / 2.10 | 34.3 / 28.6% | 0.0655 / 0.2124 |
| `C1-V-pack (bf)` / `-br` / `-win` | 44.22 / 26.42 / 60.04 /ptk | 26.25..26.46 | 26.42 | 177.2 / 94.9 / 113.6 | 4.01 / 3.59 | 46.3 / 38.8% | 0.2167 / 0.2589 |
| `C2 (bf)` / `C2-br` / `C2-sbr` | **19.67** / 19.80 / 26.78 | 19.63..19.76 | 9.30 | 48.1 / 42.5 / 66.4 | 2.44 / 2.13 | 30.2 / 26.8% | 0.0040 / 0.0732 |
| `C3-T8 (bf)` / `C3-sc` / `C3-br` | 63.77 / 68.92 / **38.34** | 38.25..38.52 | 18.14 | 90.7 / 329.5 / 158.1 | 1.42 / 4.10 | 19.3 / 47.1% | 0.0293 / 0.3352 |
| `C2+C3 (bf)` / `C2+C3 (br)` | 84.82 / **63.77** | 63.34..63.99 | **30.17** | 138.7 / 200.6 | 1.63 / 3.17 | 21.4 / 37.1% | 0.0407 / 0.4210 |
| **Best Sum / Whole-Input Est.** | **68.23 /tok** | 68.19..68.26 | **85.29 /all** | **290.75 M cyc** (`1.25×cov + 0`) | — | — | — |

## Why M1 Is Decisively Refuted on Zen 5 Silicon (Key Microarchitectural Findings)

1. **Predicted-branch beats branch-free in single-stream `C1` and large-working-set `C3`, yet still lands ~3× above budget:**
   - `C1-Q-br` cuts `C1-Q (bf)` by `-29%` to `-45%` across every corpus (`44.31 -> 31.46` sqlite3, `43.91 -> 27.11` lua33, `42.95 -> 28.20` musl1336, `36.65 -> 20.89` raddbg_main, `40.75 -> 22.55` rad5) by halving retired instructions (`155–189 -> 74–90 ins/tok`).
   - `C1-T4 (bf)` (`27.22–32.55`) beats `C1-T2 (bf)` (`29.49–35.08`) by `7–12%`, confirming 4-wide round cost `< 1.54×` 2-wide round cost; branching on multi-stream masks (`C1-T2-br`, `C1-T4-br`) hurts badly (`BM` jumps `0.06 -> 0.21–0.72/tok`) because independent streams destroy per-stream TAGE branch correlation.
   - Packed `C1-V-pack` achieves `23.3%–47.5%` window occupancy over pure `<= 64`-tok block interiors (`5.4%–17.5%` of body tokens), but the standalone packed-window pass (`C1-V-win`: slice scan + pack + 64-wide AVX-512 NSV + bitmask unpack) alone costs `56.5–69.9 cyc/packed-tok`, making full `C1-V-pack-br` slower than `C1-Q-br` on every corpus (`38.02` vs `31.46` sqlite3, `24.46` vs `20.89` raddbg_main).
2. **`C2 + C3` floor (`46.5–63.8 cyc/rec` best vs `<= 12` guide / `> 18` refutation line):**
   - Branch-free 8-wide AVX-512 `C2 (bf)` (`14.12–19.67 cyc/rec`, `BM=0.0028–0.0055/rec`) beats `C2-br (SIMD)` (`14.29–19.80`) and `C2-scalar-br` (`24.90–28.95`) — and exceeds the entire `C2+C3 <= 12` guide on its own.
   - `C3-br (sc)` (`38.34–44.75 cyc/rec`) beats `C3-scalar (bf)` (`68.18–72.47`) by `-40%` everywhere and beats 8-lane `C3-T8 (bf)` on large-working-set RAD (`49.94 -> 39.18`, `63.77 -> 38.34`) by staying L1D-hot per function, whereas `C3-T8 (bf)` wins on L1D/L2-hot `sqlite3` (`32.40` vs `44.75`), `lua33` (`31.92`), and `musl1336` (`30.76`).
3. **Pass amplification vs fused lowering:** Splitting lowering into 5 separate passes (`B3 -> B3b -> C1 -> C2 -> C3`) materializes intermediate arrays (`tok_val64`, `tok_cls`, `recs`, `rec_tree`, `pref_clob`, `pref_home`, `rec_c2_out`, `rec_res`, `rec_fp`, `mops`), multiplying retired instructions (`~195 ins/tok` on `sqlite3.c`) and indirect L1D gathers. The resulting whole-input estimate on `sqlite3.c` is **`49.59 M` cycles** (`49.18 M` covered × 1.25 + `0.41 M` uncovered) vs `#4961`'s `13.5 M` budget and `17.0 M` refutation line (`2.92×` over).

## Provenance & SHA-256

Build command (per placement `P in {0, 1024, 2048}`):
```sh
clang -O3 -march=znver5 -Wall -Wextra -Werror -DWFK_PAD_BYTES=$P -Isrc -o wf_kernels_p$P tools/wavefront/wf_kernels.c
```

SHA-256 of inputs & measured binaries (also in `raw/SHA256SUMS`; binaries/traces excluded per size limits):
- `traces/sqlite3.wfr`: `ff4ff7a8b9da18dd1d7dd95bd55b62b0a063f5bcb65ebf4090859a972c1c8cb9`
- `traces/lua33.wfr`: `3bc7fdf548867001abdc8331a54bec77927dc6657cc0668083b3ed2562eff886`
- `traces/musl1336.wfr`: `3ae80142c64f9a90dc18e7db4810c893e7e5f7bae27f506af40017a0d3f51c5c`
- `traces/raddbg_main.wfr`: `4d07658186d4c60a2db30aec9e50007836adfe394f51e6e6b997979da78e990d`
- `traces/rad5.wfr`: `6a18bc848c062c89f16d80c1abadb03ebffeebef35bede5a6e1f3f96fa46d41b`
- `wf_kernels_p0`: `e6f960e28083a4b83bd247fa9f0d0fcf22d5e55d2661fdc932b8bdbcb6360517`
- `wf_kernels_p1024`: `5760d1b42bf00e9a881dc34f9cd2ffd8d3068dcb3fec2184ad2cb56a907b0fe8`
- `wf_kernels_p2048`: `af80fb27a7b14d7696c36e592a9286c98849703d61562ef495cce67f0a0c076e`
