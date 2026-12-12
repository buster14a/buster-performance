# Wavefront v3 Milestone M1 — Standalone Lowering Kernels (9700X Receipts & Refutation Verdict)

- **Tracking issue:** [buster14a/buster#4961](https://github.com/buster14a/buster/issues/4961)
- **Commit (`buster14a/buster`, branch `wavefront-engine`):** `954863bb20d8a1a716eef5b2437c300af1081a31` (`tools/wavefront/wf_kernels.c` only; zero engine file changes)
- **M0 WFR1 trace baseline:** `4c2484d6bb7a24ee1e9e16ca03ea2165a35e7893` (published in `docs/measurements/wavefront-m0-2026-12-12/`)
- **Host:** AMD Ryzen 7 9700X (`benchpress`), pinned to physical core 2 (`taskset -c 2`), under `~/buster-fast-bench/exclusive.sh` per placement
- **Placements:** 3 code placements (`-DWFK_PAD_BYTES=0`, `1024`, `2048`), compiled with `clang -O3 -march=znver5 -Wall -Wextra -Werror`
- **Counters:** Linux `perf_event_open`, at most 4 hardware events per pass, never multiplexed (`min_run_pct = 100.00%` on every pass/placement/corpus)
- **Correctness:** 0 compiler warnings, 0 ASan+UBSan errors (`-O1 -fsanitize=address,undefined`), and **0/0/0/0 bit-exact mismatches** (`C1-T4 == C1-Q`, `C1-V == C1-Q`, `C2-T8 == ref`, `C3-T8 == ref`) across all 5 corpora (6,106,295 covered body tokens).

## Verdict: **M1 REFUTED** (per `#4961` thresholds)

| Criterion (`#4961`) | Pass gate | Refuted if | `sqlite3` | `lua33` | `musl1336` | `raddbg_main` | `rad5` | Result |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Coverage (% body toks) | `>= 90%` sqlite, `>= 85%` others | `< 80%` any | **98.50%** | **100.00%** | **98.18%** | **100.00%** | **100.00%** | PASS |
| Best `C1` (`C1-T4`, cyc/tok) | `<= 8.0` | **`> 12.0`** | **31.52** | **29.07** | **32.65** | **27.50** | **31.01** | **REFUTED** |
| Best `C1` (`C1-T4`, BM/tok) | `<= 0.02` | — | **0.0739** | **0.0226** | **0.0813** | **0.0702** | **0.0659** | FAIL |
| `C2 + C3` (cyc/rec) | `<= 12.0` | **`> 18.0`** | **50.01** | **46.07** | **45.58** | **70.83** | **85.57** | **REFUTED** |
| Sum `B3+B3b+C1+C2+C3` (cyc/tok) | `<= 20.0` | **`> 30.0`** | **71.53** | **62.06** | **75.84** | **71.36** | **87.18** | **REFUTED** |

Per `#4961` (*"Every C1 above 12, or under 80% on any corpus; C2+C3 above 18; the sum above 30. Then the lowering track stops and reports."* / *"A refuted step is reported and dropped, not tuned."*), the standalone 5-pass lowering core stops at M1 and is **not** integrated into the compiler (M3 skipped); **M2's front-end, file-scope, in-process batch-replay, and cold-start improvements stand alone.**

## 3-Placement Medians (cyc/unit, 3-placement min..max, IPC, retiring %, BM/unit)

### `sqlite3.wfr` (`2,597/2,602` funcs, `541,408/549,647` toks = `98.50%`, `299,705` recs, `210,771` mops, `20` reps)
Oracle alignment: `anchored_order 98.90%`, `all_order 99.33%`, `types 90.06%`, `forms 77.00%`, `memb_off 99.64%`. `C1-V` NSV coverage: `19.5%`.

| Pass | cyc/unit (3p med) | 3p range | cyc/tok | ins/unit | IPC | ret % | BM/unit |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: |
| `B3` | 11.36 /tok | 11.34..11.43 | 11.36 | 30.67 | 2.70 | 41.3% | 0.1742 |
| `B3-refcount` (Owner's option) | 15.00 /tok | 14.97..15.01 | 15.00 (+3.64) | 35.18 | 2.34 | 35.5% | 0.2668 |
| `B3b` (64-wide AVX-512) | 0.90 /tok | 0.90..0.91 | 0.90 | 2.17 | 2.41 | 42.7% | 0.0002 |
| `C1-Q` (pushdown) | 44.16 /tok | 44.14..44.19 | 44.16 | 187.67 | 4.25 | 66.3% | 0.0577 |
| `C1-T4` (4-fn AVX-512VL) | **31.52 /tok** | 31.48..31.70 | 31.52 | 83.47 | 2.65 | 47.5% | 0.0739 |
| `C1-V` (64-wide NSV + fb) | 55.23 /tok | 54.90..55.32 | 55.23 | 186.68 | 3.38 | 52.8% | 0.4180 |
| `C2` (8-wide prefix+rev) | 14.17 /rec | 14.09..14.38 | 7.84 | 49.11 | 3.47 | 57.1% | 0.0034 |
| `C3` (8-fn eval + 8-wide emit) | 32.35 /rec | 31.54..32.68 | 17.91 | 92.46 | 2.86 | 51.8% | 0.0281 |
| `C2+C3` | **50.01 /rec** | 49.93..50.39 | 27.69 | 141.57 | 2.83 | 49.7% | 0.0377 |
| **TOTAL (`B3+B3b+C1-T4+C2+C3`)** | **71.53 /tok** | 71.38..71.84 | **71.53** | — | — | — | — |

### `lua33.wfr` (`1,088/1,088` funcs, `195,393` toks = `100.00%`, `88,801` recs, `65,380` mops, `20` reps)
Oracle alignment: `anchored_order 99.53%`, `all_order 99.82%`, `types 83.99%`, `forms 73.92%`, `memb_off 99.06%`. `C1-V` NSV coverage: `14.0%`.

| Pass | cyc/unit (3p med) | 3p range | cyc/tok | ins/unit | IPC | ret % | BM/unit |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: |
| `B3` | 11.25 /tok | 11.13..11.27 | 11.25 | 34.27 | 3.04 | 45.8% | 0.1401 |
| `B3-refcount` | 14.07 /tok | 14.03..14.08 | 14.07 (+2.82) | 38.02 | 2.70 | 40.5% | 0.2131 |
| `B3b` | 0.92 /tok | 0.92..0.93 | 0.92 | 2.24 | 2.43 | 42.9% | 0.0002 |
| `C1-Q` | 43.82 /tok | 43.82..43.85 | 43.82 | 189.16 | 4.32 | 67.4% | 0.0264 |
| `C1-T4` | **29.07 /tok** | 28.90..29.29 | 29.07 | 77.10 | 2.65 | 48.4% | 0.0226 |
| `C1-V` | 51.14 /tok | 50.73..51.23 | 51.14 | 191.88 | 3.75 | 58.6% | 0.2956 |
| `C2` | 14.96 /rec | 14.88..15.11 | 6.80 | 50.50 | 3.38 | 55.5% | 0.0015 |
| `C3` | 31.56 /rec | 31.56..31.58 | 14.34 | 104.36 | 3.31 | 58.3% | 0.0059 |
| `C2+C3` | **46.07 /rec** | 45.86..46.09 | 20.94 | 154.86 | 3.36 | 58.0% | 0.0047 |
| **TOTAL** | **62.06 /tok** | 61.92..62.44 | **62.06** | — | — | — | — |

### `musl1336.wfr` (`2,902/2,924` funcs, `290,876/296,282` toks = `98.18%`, `158,186` recs, `143,976` mops, `20` reps)
Oracle alignment: `anchored_order 93.19%`, `all_order 94.10%`, `types 77.85%`, `forms 73.81%`, `memb_off 94.72%`. `C1-V` NSV coverage: `19.8%`.

| Pass | cyc/unit (3p med) | 3p range | cyc/tok | ins/unit | IPC | ret % | BM/unit |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: |
| `B3` | 17.32 /tok | 17.23..17.54 | 17.32 | 53.09 | 3.06 | 45.9% | 0.1725 |
| `B3-refcount` | 20.09 /tok | 20.05..20.35 | 20.09 (+2.77) | 58.29 | 2.90 | 43.2% | 0.2394 |
| `B3b` | 1.08 /tok | 1.07..1.09 | 1.08 | 2.70 | 2.50 | 44.1% | 0.0003 |
| `C1-Q` | 42.78 /tok | 42.76..42.81 | 42.78 | 182.70 | 4.27 | 66.7% | 0.0474 |
| `C1-T4` | **32.65 /tok** | 32.63..32.74 | 32.65 | 85.01 | 2.60 | 46.6% | 0.0813 |
| `C1-V` | 52.70 /tok | 52.30..52.77 | 52.70 | 177.19 | 3.36 | 52.5% | 0.3689 |
| `C2` | 15.19 /rec | 14.95..15.33 | 8.26 | 52.46 | 3.45 | 56.7% | 0.0027 |
| `C3` | 30.59 /rec | 30.48..30.86 | 16.64 | 96.81 | 3.16 | 57.1% | 0.0264 |
| `C2+C3` | **45.58 /rec** | 45.35..45.78 | 24.79 | 149.27 | 3.27 | 57.2% | 0.0401 |
| **TOTAL** | **75.84 /tok** | 75.60..76.26 | **75.84** | — | — | — | — |

### `raddbg_main.wfr` (`3,477/3,477` funcs, `1,669,559` toks = `100.00%`, `722,694` recs, `668,385` mops, `20` reps)
Oracle alignment: `anchored_order 85.01%`, `all_order 81.52%`, `types 78.43%`, `forms 83.33%`, `memb_off 98.48%`. `C1-V` NSV coverage: `12.4%`.

| Pass | cyc/unit (3p med) | 3p range | cyc/tok | ins/unit | IPC | ret % | BM/unit |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: |
| `B3` | 12.08 /tok | 12.04..12.20 | 12.08 | 32.26 | 2.67 | 39.0% | 0.1547 |
| `B3-refcount` | 13.99 /tok | 13.97..14.00 | 13.99 (+1.91) | 36.32 | 2.60 | 37.8% | 0.2148 |
| `B3b` | 0.86 /tok | 0.85..0.87 | 0.86 | 1.92 | 2.22 | 39.6% | 0.0002 |
| `C1-Q` | 36.60 /tok | 36.59..36.63 | 36.60 | 155.14 | 4.24 | 66.1% | 0.0461 |
| `C1-T4` | **27.50 /tok** | 27.47..27.76 | 27.50 | 71.17 | 2.59 | 46.5% | 0.0702 |
| `C1-V` | 41.97 /tok | 41.83..42.02 | 41.97 | 160.56 | 3.83 | 59.7% | 0.1887 |
| `C2` | 17.44 /rec | 16.88..18.13 | 7.55 | 47.62 | 2.73 | 45.1% | 0.0032 |
| `C3` | 51.32 /rec | 49.38..51.91 | 22.21 | 90.17 | 1.76 | 31.9% | 0.0217 |
| `C2+C3` | **70.83 /rec** | 70.59..72.06 | 30.66 | 137.79 | 1.95 | 34.2% | 0.0311 |
| **TOTAL** | **71.36 /tok** | 71.12..71.57 | **71.36** | — | — | — | — |

*(Note: an earlier per-function L1D-hot DAG-wavefront variant (`v9`) lowered RAD `C2+C3` from `70.83` to `56.30 cyc/rec` by keeping each RAD function in L1D/L2, at the expense of multi-wave re-evaluation on SQLite/Lua/musl (`53.8/55.7/49.4 cyc/rec`); either way `C2+C3` exceeds the `18 cyc/rec` refutation threshold by `2.5x–3.9x`.)*

### `rad5.wfr` (`9,760/9,760` funcs, `3,409,059` toks = `100.00%`, `1,612,768` recs, `1,421,630` mops, `10` reps)
Oracle alignment: `anchored_order 89.82%`, `all_order 89.52%`, `types 80.03%`, `forms 85.28%`, `memb_off 98.76%`. `C1-V` NSV coverage: `11.5%`.

| Pass | cyc/unit (3p med) | 3p range | cyc/tok | ins/unit | IPC | ret % | BM/unit |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: |
| `B3` | 14.51 /tok | 14.26..14.55 | 14.51 | 34.62 | 2.39 | 35.2% | 0.1620 |
| `B3-refcount` | 15.84 /tok | 15.74..15.89 | 15.84 (+1.33) | 38.61 | 2.44 | 35.9% | 0.2239 |
| `B3b` | 1.04 /tok | 1.02..1.05 | 1.04 | 1.99 | 1.92 | 34.0% | 0.0003 |
| `C1-Q` | 40.67 /tok | 40.57..41.04 | 40.67 | 171.67 | 4.22 | 65.9% | 0.0452 |
| `C1-T4` | **31.01 /tok** | 30.72..31.33 | 31.01 | 77.67 | 2.51 | 45.1% | 0.0659 |
| `C1-V` | 45.98 /tok | 45.87..46.13 | 45.98 | 178.02 | 3.87 | 60.5% | 0.1909 |
| `C2` | 19.64 /rec | 19.55..19.75 | 9.29 | 48.05 | 2.45 | 40.3% | 0.0050 |
| `C3` | 63.93 /rec | 63.46..65.16 | 30.25 | 90.66 | 1.42 | 25.7% | 0.0302 |
| `C2+C3` | **85.57 /rec** | 85.08..87.04 | 40.48 | 138.71 | 1.62 | 28.5% | 0.0406 |
| **TOTAL** | **87.18 /tok** | 86.78..87.44 | **87.18** | — | — | — | — |

## Why M1 Is Refuted on Zen 5 Silicon

1. **Removing mispredicts does not buy back the pass-amplification instruction & load floor.** The vector passes genuinely crush mispredicts (`B3b` `0.0002 BM/tok`, `C2` `0.0015–0.0050 BM/rec`, `C3` `0.0059–0.0302 BM/rec`) and sustain high Zen 5 IPC (`C1-Q` `4.25 IPC` / `66%` retiring, `C2` `3.47 IPC` / `57%` retiring, `C3` `2.86–3.31 IPC` / `52–58%` retiring). Yet splitting lowering into 5 passes (`B3 -> B3b -> C1 -> C2 -> C3`) retires `~195 ins/tok` on `sqlite3.c` (`30.7 + 2.2 + 83.5 + 78.4`) with heavy indirect L1D gathers (`t_cls2`, `t_delim`, `stk`, `ctx[p]`, `pref_home[e0]`, `pref_clob[p]`, `res[c0,c1]`, `vals64[tok]`, `t_type`, `t_form`, `member_tab`), yielding `71.5 cyc/tok` vs today's fused single-pass lowering at `~44 cyc/tok`.
2. **`C1` structural floor (`27.5–32.7 cyc/tok` best vs `<= 8` gate / `> 12` refuted):**
   - `C1-Q` hits a ~1.6-step/token recurrence (`183–189 ins/tok`, `4.25 IPC` -> `36.6–44.2 cyc/tok`).
   - `C1-T4` hides the latency recurrence across 4 functions (`71–85 ins/tok`) but pays 4-way OR'd cold control branches (`BM = 0.023–0.081/tok`) and per-step scalar gathers/scatters -> `27.5–32.7 cyc/tok`.
   - `C1-V` only covers `11.5–19.8%` of body tokens in `<= 64`-token pure slices (even after adding `[]` and `return`) before calls, casts, declarations, or control boundaries interrupt the run; consistent with `#4961`'s own note that main's vector structure kernels cost `16.1 cyc/tok` alone.
3. **`C2 + C3` floor (`45.6–85.6 cyc/rec` vs `<= 12` gate / `> 18` refuted):**
   - `C2` alone takes `14.17–19.64 cyc/rec` (`48–52 ins/rec`, `BM = 0.0015–0.0050/rec`) — already exceeding the entire `C2+C3 <= 12` gate on its own.
   - `C3` alone takes `30.59–63.93 cyc/rec` (`90–104 ins/rec`), of which contiguous 8-wide `C3-emit` alone is `5.9 cyc/rec`.

## Provenance & SHA-256

Build command (per placement `P in {0, 1024, 2048}`):
```sh
clang -O3 -march=znver5 -Wall -Wextra -Werror -DWFK_PAD_BYTES=$P -Isrc -o wf_kernels_p$P tools/wavefront/wf_kernels.c
```

SHA-256 of inputs & measured binaries (not committed here per size limits):
- `traces/sqlite3.wfr`: `ff4ff7a8b9da18dd1d7dd95bd55b62b0a063f5bcb65ebf4090859a972c1c8cb9`
- `traces/lua33.wfr`: `3bc7fdf548867001abdc8331a54bec77927dc6657cc0668083b3ed2562eff886`
- `traces/musl1336.wfr`: `3ae80142c64f9a90dc18e7db4810c893e7e5f7bae27f506af40017a0d3f51c5c`
- `traces/raddbg_main.wfr`: `4d07658186d4c60a2db30aec9e50007836adfe394f51e6e6b997979da78e990d`
- `traces/rad5.wfr`: `6a18bc848c062c89f16d80c1abadb03ebffeebef35bede5a6e1f3f96fa46d41b`
- `wf_kernels_p0`: `43adaf68cdafbd7245a01066a78c93173f1f59e3cd33bdfeddf77edcec6e4b51`
- `wf_kernels_p1024`: `0755d669d95548aaa2a7c39e7b2f6603a36643a4f250ee4149580235a3d06ae4`
- `wf_kernels_p2048`: `33cc667022163c55947cfc91bd9195afc49c962b2e9a7f8ae153fd578bd379af`
