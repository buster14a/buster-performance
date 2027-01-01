# Trial C (`#7195`) — Unbatched One-Process Paired Timing Results

> **Scope & status:** Completed pre-declared **research paired experiment** for `buster14a/buster#7195` (Step 1 of `#7187`), **distinct from `wf_bench --sweep`'s batched corpora and independent of PR speed qualification**. Frozen buster revision `f52284f6477a5f5e152c898d10e7bf29f80410f1`; **zero shipping edits, zero `-g` tested, zero `lower_walk_expr.c` edits, zero batched/unbatched mixing**. All `98` immutable `runs/**/raw.txt` files are preserved in Git history and indexed in `../ARCHIVED.tsv`.

## 1. Pre-Declared Statistic, Estimator Formulas, Provenance & Execution Boundary

- **Host & isolation:** Ryzen 7 9700X (`benchpress`), CPU 2 pinned, SMT sibling CPU 10 offline (`cpu10/online=0`, `nmi_watchdog=1`, `core-cycles=on | no SMT sibling online` verified in **all 98/98** live `wf_bench.stdout.txt` files), `SOURCE_DATE_EPOCH=1700000000`.
- **Execution & lock boundary (`run_trial_c_benchpress.py`):**
  1. *Before acquiring `exclusive.sh` (benchpress):* verify source binary SHA-256s; for `ctest220`, copy `4*N` non-aliased `O_EXCL` binaries (`u00..u{4N-1}`) into `/dev/shm` and verify every SHA-256 and distinct inode (`copy-inodes.json`).
  2. *Inside `exclusive.sh` (benchpress, one short hold per single `(pair, workload, pad, attempt)`, never across a series, CI first):* execute ONLY stock unmodified `wf_bench_stock` (`--pair --both-orders --equalize-stack --core-cycles --out-state new --repeat 2 --reps 25 --copies N --cpu 2`).
  3. *After releasing `exclusive.sh` (benchpress):* post-run validation of `raw.txt` via `wf_c_analyze.py` and `wf_bench_stock --read-raw`.
  4. *Completely offline (minipc):* re-validate all `98/98` retrieved `raw.txt` files, all `98/98` live `wf_bench.stdout.txt` files, all `98/98` `locks-ledger.tsv` rows, all `ctest220` `copy-inodes.json` files, and all `97` recorded `meta.json` `cmd` arrays via `build_trial_c_report.py` + local `wf_bench_stock --read-raw`.
- **Hold accounting (`97` directly recorded holds + `1` recovered stream = `98` verified sample streams):**
  - **`97` `DIRECT_HOLD` live holds** (directly recorded `utc_start`, `utc_end`, `dur_s`, `rc=0`, exact `cmd`; `0` failed holds; max recorded hold `38.881s` vs 120s cap: `tiny` N=2 (`39` holds) `0.574–0.636s`, N=4 (`2` holds) `0.628–0.682s`; `ctest220` N=2 (`40` holds) `19.474–20.004s`, N=4 (`16` holds) `38.423–38.881s`).
  - **`1` `RECOVERED_RAW_NO_HOLD_TIMER` stream** (`runs/1-c2v2-vs-c2v2/tiny/p0/attempt-1-n2/raw.txt`, never counted as a new run or a measured hold duration): initial `N=2` duplicate-control raw stream completed on `benchpress`, then hit the pre-fix `wf_c_analyze.py` rounds-SE validation error before `meta.json`/`locks-ledger.tsv` were written; `dur_s` and `utc_start`/`utc_end` are **UNKNOWN** (the `0.0`/`0.000` in untouched `meta.json`/`locks-ledger.tsv` is a placeholder, NOT a measured zero or claimed `0.6s`), `rc` is `INFERRED_0`, and `cmd` was not persisted. That stream gave `q = 1.013332225093378 > 1.01` and triggered the healthy directly recorded `N=4` retest (`attempt-2-n4`, `dur_s=0.682`, `0.998165081468271` `WITHIN`). Full provenance and verbatim pre-fix error output: [`AUDIT-NOTE-RECOVERED-P0-TINY.md`](AUDIT-NOTE-RECOVERED-P0-TINY.md).
- **Exact tools (frozen unmodified):**
  - `wf_bench_stock`: `sha256=174b9379312800bc0e9eb108a789a111a81bb9955f56cc96a30772477b2e4cbe`
  - `wf_c_launch_timed` (reviewed C launcher, unbatched `ctest220` only): `sha256=2d8bc674714602d06c5b33c3e02144196d1683b4aa11404e7aa077b85424e2a6` (`--expect-count 220 --expect-list-sha256 6a2956e5921051eb114e920db5c45f8a2a6caf866508629cd0ce70933337d583 --out '{out}' --keep-last --prefix no/cc --pad-ptrs 2/1 --pad-bytes 40/37`, zero `--verify`/`--report-rusage` during timing, launcher overhead kept raw with zero `/bin/true` subtraction).
- **Exact estimator & variance formulas (`wf_c_analyze.py`, matching frozen `src/buster/tools/dev/bench.c`):**
  - *Between-files (wall & cycles):* for each file (`A1, B1, B2, A2`) in each order (`F, R`) and set `s in 0..N-1`, take the odd-`R` (`R=25`) after-self median (`4N` medians per side). Per-set log contrast `z_s = 0.5 * (c_{F,s} + c_{R,s})` where `c = 0.5 * (log(B1) + log(B2) - log(A1) - log(A2))`. Mean `zbar = sum(z_s)/N`, SE `sqrt(sum((z_s - zbar)^2) / (N*(N-1)))`, two-sided 95% Student-t (`df = N - 1`, `t_{0.975,1}` or `t_{0.975,3}`), exponentiated endpoints.
  - *Between-rounds (wall & cycles):* for each counted round `r = 1..25`, average the half-log contrasts across both orders and all `N` sets (`d_r`). Sort the `n = 25` round contrasts in ascending order `d_(1) <= ... <= d_(25)` (1-indexed order statistics). Apply a two-sided 20% trim (`k = 5`, retained count `m = 15`, `df = 14`): the **lowest retained value is the 6th order statistic `d_(6)`** (0-indexed `s[5]`) and the **highest retained value is the 20th order statistic `d_(20)`** (0-indexed `s[19]`). Winsorize the 5 lowest (`d_(1)..d_(5)`) to `d_(6)` and the 5 highest (`d_(21)..d_(25)`) to `d_(20)`, compute `ssw = sum((w_i - wmean)^2)` across all `n = 25` Winsorized values, and Tukey-McLaughlin SE `sqrt(ssw / (n - 1)) * sqrt(n) / m` (exact match to `src/buster/tools/dev/bench.c:1361-1393`, `wfb_trimmed_log_ci`), two-sided 95% Student-t (`df = 14`), exponentiated endpoints.
  - *Retest & `#7187` wall criterion (wall time between-files ONLY):* let `PA` and `PB` be the exact integer products of the `4N` per-side odd-`R` after-self wall medians. Retest with wholly fresh `N=4` sets × 25 rounds **if and only if** `PB * 100^8 > PA * 101^8` at `N=2` (exact equality passes without retest; no tolerance; cycles and between-rounds never gate retests). Final wall criterion: worst (max) across all 8 placements of the deciding unrounded between-files wall ratio vs `1.01` (`exact equality passes`).
  - *12-number cross-check precision:* all `98 × 12 = 1,176` printed 6-decimal numbers (`6` time + `6` cycles, both live `wf_bench.stdout.txt` and stock `wf_bench_stock --read-raw`, matching each other verbatim) agree with `wf_c_analyze.py` within half-ULP (`<= 5e-7`; observed worst `|diff| = 4.997e-07`).
- **Page-fault definition & `#7187` no-additional-page-faults criterion:**
  - Frozen `wf_bench` (`src/buster/tools/dev/bench.c:655`) records `faults = ru.ru_minflt + ru.ru_majflt` (total page faults; **not** separated into minor vs major inside timed `raw.txt`). Individual `minflt` vs `majflt` counts exist ONLY in the separate non-timed launcher `RUSAGE_SELF`/`RUSAGE_CHILDREN` controls (`preflight-benchpress-all32.txt` and `postflight-benchpress-all32.txt`, all `majflt=0`).
  - On the same decided sample, per-side page faults are the mean of the `4N` per-side after-self medians (for `ctest220`, reported both as 220-file total and `/ 220` per-file). Per-cell delta (`B - A`), 8-pad mean delta, and 8-pad worst (`max`) delta are reported separately against `#7187`'s **no additional page faults** criterion (zero invented fault tolerance).
- **Row & path conventions:** `all-attempts.tsv` has `98` rows (`1` per attempt, including `after_self_samples`, `hold_provenance`, `rc_provenance`, `max_12num_diff_vs_stock`, and `raw_rel_path`); `all-comparisons.tsv` has `80` rows (`1` per `(pair, workload, pad)` deciding cell, including `first_raw_rel_path` and `deciding_raw_rel_path`). Raw job artifacts live at `runs/<pair>/<workload>/p<pad>/attempt-<k>-n<N>/{raw.txt,wf_bench.stdout.txt,wf_bench.stderr.txt,meta.json}` (plus `copy-inodes.json` for `ctest220`). 15-decimal values are computed from exact integer raw medians before display rounding.

## 2. Executive Summary — `tiny_int_x.c` (Direct, Zero Wrapper, 1 Process)

| Pair (B / A) | Role | Retests | Wall Over 1% | Worst 8-pad Wall Files (unrounded) | Wall Files [min..max] | Wall Rounds [min..max] | Cycles Files [min..max] | Cycles Rounds [min..max] | Page Faults Δ Mean | Page Faults Δ Worst | Wall Gate (`<=1.01`) |
|---|---|---:|---:|---:|---|---|---|---|---:|---:|---|
| `1-c2v2-vs-c2v2` (`C2v2/C2v2`) | identical duplicate control (fresh copies both sides) | 1/8 | 0/8 | `1.008347544` (`p3696`) | `0.991896..1.008348` | `0.991037..1.007927` | `0.991893..1.009223` | `0.991037..1.008030` | `+0.016` | `+0.125` | **PASS (0/8 OVER)** |
| `2-c2v2-vs-a6` (`C2v2/A6_fresh`) | overall: full unified cc+opt+ld vs fresh cc | 0/8 | 0/8 | `1.009859340` (`p3168`) | `0.997655..1.009859` | `0.995309..1.009472` | `0.997659..1.009924` | `0.995263..1.009499` | `+0.000` | `+0.000` | **PASS (0/8 OVER)** |
| `3-c0-vs-a6` (`C0/A6_fresh`) | step 1: dormant in-process opt linked in (A4R vs A6_fresh) | 0/8 | 0/8 | `1.006402893` (`p1584`) | `0.981321..1.006403` | `0.992171..1.004058` | `0.981502..1.006689` | `0.992173..1.004037` | `-0.016` | `+0.000` | **PASS (0/8 OVER)** |
| `4-c1v2-vs-c0` (`C1v2/C0`) | step 2: zero-copy cc subcommand dispatch (C1v2 vs C0) | 0/8 | 0/8 | `1.005418897` (`p1584`) | `0.989006..1.005419` | `0.997248..1.004892` | `0.988782..1.005133` | `0.997178..1.004928` | `-0.016` | `+0.000` | **PASS (0/8 OVER)** |
| `5-c2v2-vs-c1v2` (`C2v2/C1v2`) | step 3: #7014 buster-ld linked in behind ld (C2v2 vs C1v2) | 1/8 | 0/8 | `1.002729863` (`p1056`) | `0.993152..1.002730` | `0.995528..1.002829` | `0.992759..1.002816` | `0.995486..1.002870` | `+0.047` | `+0.250` | **PASS (0/8 OVER)** |

## 3. Executive Summary — Unbatched `ctest220` (220 Fresh Processes via `wf_c_launch_timed`, Launcher Included)

> **Never mixed with batched `wf_bench --sweep` `ctest220`.** Launcher overhead (`wf_c_launch_timed`) is kept raw in both arms (no `/bin/true` subtraction). Page faults are `ru_minflt + ru_majflt` (`220-file total (per-file = total/220)`).

| Pair (B / A) | Role | Retests | Wall Over 1% | Worst 8-pad Wall Files (unrounded) | Wall Files [min..max] | Wall Rounds [min..max] | Cycles Files [min..max] | Cycles Rounds [min..max] | Page Faults Δ Mean | Page Faults Δ Worst | Wall Gate (`<=1.01`) |
|---|---|---:|---:|---:|---|---|---|---|---:|---:|---|
| `1-c2v2-vs-c2v2` (`C2v2/C2v2`) | identical duplicate control (fresh copies both sides) | 0/8 | 0/8 | `1.000706317` (`p1056`) | `0.996500..1.000706` | `0.996805..1.000610` | `0.996545..1.000740` | `0.996785..1.000610` | `+0.14 (+0.001/f)` | `+1.25 (+0.006/f)` | **PASS (0/8 OVER)** |
| `2-c2v2-vs-a6` (`C2v2/A6_fresh`) | overall: full unified cc+opt+ld vs fresh cc | 8/8 | 8/8 | `1.033202750` (`p1056`) | `1.019848..1.033203` | `1.019835..1.033678` | `1.019879..1.033232` | `1.019830..1.033703` | `+446.05 (+2.027/f)` | `+488.62 (+2.221/f)` | **FAIL (8/8 OVER)** |
| `3-c0-vs-a6` (`C0/A6_fresh`) | step 1: dormant in-process opt linked in (A4R vs A6_fresh) | 8/8 | 8/8 | `1.029961695` (`p1056`) | `1.014163..1.029962` | `1.013997..1.029841` | `1.014142..1.029975` | `1.013981..1.029858` | `+383.42 (+1.743/f)` | `+423.50 (+1.925/f)` | **FAIL (8/8 OVER)** |
| `4-c1v2-vs-c0` (`C1v2/C0`) | step 2: zero-copy cc subcommand dispatch (C1v2 vs C0) | 0/8 | 0/8 | `1.006247626` (`p3696`) | `0.995077..1.006248` | `0.995853..1.005829` | `0.994991..1.006312` | `0.995845..1.005854` | `-2.05 (-0.009/f)` | `+1.25 (+0.006/f)` | **PASS (0/8 OVER)** |
| `5-c2v2-vs-c1v2` (`C2v2/C1v2`) | step 3: #7014 buster-ld linked in behind ld (C2v2 vs C1v2) | 0/8 | 0/8 | `1.009136300` (`p0`) | `1.002625..1.009136` | `1.003320..1.010444` | `1.002534..1.009192` | `1.003325..1.010471` | `+64.22 (+0.292/f)` | `+66.88 (+0.304/f)` | **PASS (0/8 OVER)** |

### Key Attribution Observations (Measured Only; No Extrapolation to Batched `--sweep`, `-g`, or Cross-Binary Copy Variance Bounds)

- **Identical duplicate control (`1-c2v2-vs-c2v2`):** Observed reference on `C2v2` against its own fresh copies (note: does **not** establish an upper bound on copy-to-copy variance across different binaries). On `tiny`, `p0` had `N=2` `1.013332` (`RECOVERED_RAW_NO_HOLD_TIMER`), which resolved to `0.998165` on its mandatory `DIRECT_HOLD` `N=4` retest (`0/8` OVER; page-fault Δ `+0.00..+0.12`). On unbatched `ctest220`, `0/8` retests and `0/8` OVER (`0.996500..1.000706`; page-fault Δ `-1.00..+1.25` = `-0.005..+0.006`/file).
- **`tiny_int_x.c` (1 process, direct):** All 5 pairs satisfy the worst-placement `<= 1.01` wall criterion (`0/8` OVER; `5-c2v2-vs-c1v2 p2640` retested `1.011930 -> 0.997285`). Total page faults (`ru_minflt + ru_majflt`) stay at `44.00` (`2-c2v2-vs-a6`: `+0.000` across all 8 pads; worst across all non-control pairs `+0.250` on `5-c2v2-vs-c1v2 p0`, `43.75 -> 44.00`).
- **Unbatched `ctest220` wall & `#7187` page-fault attribution:**
  - **Overall (`2-c2v2-vs-a6`):** **FAILS `#7187` worst-placement wall criterion on 8/8 pads** (`1.019848..1.033203` after `N=4` retest; cycles `1.019879..1.033232`) AND **violates `#7187`'s no-additional-page-faults criterion** with `+446.05` mean / `+488.62` worst page faults per 220 files (`+2.027` mean / `+2.221` worst per file).
  - **Step 1 (`3-c0-vs-a6`, dormant optimizer linked in):** **FAILS `#7187` worst-placement wall criterion on 8/8 pads** (`1.014163..1.029962` after `N=4` retest) AND **violates no-additional-page-faults** with `+383.42` mean / `+423.50` worst page faults (`+1.743` mean / `+1.925` worst per file), accounting for most of both the wall slowdown and extra page faults of `C2v2`.
  - **Step 2 (`4-c1v2-vs-c0`, zero-copy `'cc'` dispatch):** **PASSES worst-placement wall criterion on 8/8 pads** (`0.995077..1.006248`, `0/8` retests); observed page-fault Δ is `-2.05` mean, ranging `-14.00` (`p3168`) to `+1.25` (`p1584`, `+0.006`/file).
  - **Step 3 (`5-c2v2-vs-c1v2`, `#7014 buster-ld` linked in behind `ld`):** **PASSES worst-placement wall criterion (`<= 1.01` between-files) on 8/8 pads** (`1.002625..1.009136`, `0/8` retests; note `p0` shows an honest estimator divergence: `between-files 1.009136 [1.0082, 1.0101]` vs `between-rounds 1.010444 [1.0091, 1.0118]`), **BUT violates `#7187`'s no-additional-page-faults criterion across all 8/8 pads** (`+64.22` mean / `+66.88` worst = `+0.292` mean / `+0.304` worst page faults per file; min `+62.00`).
  - **Stepwise fault additivity:** Step 1 (`+383.42`) + Step 2 (`-2.05`) + Step 3 (`+64.22`) = `+445.59` page faults/220f, matching directly measured overall `2-c2v2-vs-a6` (`+446.05`) within `0.46` faults (and consistent with the separate non-timed `p0` `RUSAGE` controls where `majflt=0`: preflight `+383 - 10 + 76 = +449`, postflight `+398 - 2 + 63 = +459`).

## 4. Per-Pair Detailed 8-Pad Tables (Deciding Sample; Both Between-Files and Between-Rounds 95% Log CIs)

### `1-c2v2-vs-c2v2` — `C2v2 / C2v2` (identical duplicate control (fresh copies both sides))

#### `tiny_int_x.c` (1 process, direct)

| Pad | N1 (`N=2`) | Dec N | Wall Files [95% CI] | Wall Rounds [95% CI] | Cycles Files [95% CI] | Cycles Rounds [95% CI] | Wall us (A / B) | Cycles (A / B) | User / Kern Cyc (A → B) | Page Faults (A / B, Δ) | Wall Verdict |
|---|---:|---:|---|---|---|---|---|---|---|---|---|
| `p0` | `1.013332`* | `4` | `0.998165` [`0.9888`, `1.0076`] | `1.000470` [`0.9928`, `1.0082`] | `0.998464` [`0.9887`, `1.0083`] | `1.000447` [`0.9927`, `1.0082`] | `43.3` / `43.2` | `240.4k` / `240.0k` | u `28.4k→28.4k`; k `211.8k→211.6k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p528` | `0.997450` | `2` | `0.997450` [`0.8787`, `1.1323`] | `1.003127` [`0.9918`, `1.0146`] | `0.997409` [`0.8746`, `1.1374`] | `1.003133` [`0.9920`, `1.0144`] | `43.7` / `43.6` | `242.5k` / `241.8k` | u `28.2k→28.0k`; k `214.1k→213.7k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p1056` | `1.001048` | `2` | `1.001048` [`0.9095`, `1.1018`] | `1.001893` [`0.9920`, `1.0119`] | `1.000864` [`0.9063`, `1.1053`] | `1.001933` [`0.9921`, `1.0119`] | `43.3` / `43.4` | `240.5k` / `240.7k` | u `28.5k→28.3k`; k `211.8k→212.1k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p1584` | `0.991896` | `2` | `0.991896` [`0.9119`, `1.0789`] | `0.999990` [`0.9901`, `1.0100`] | `0.991893` [`0.9137`, `1.0768`] | `1.000002` [`0.9901`, `1.0100`] | `43.3` / `42.9` | `240.1k` / `238.2k` | u `28.1k→28.1k`; k `211.9k→210.2k` | `43.88` / `44.00` (`+0.12`) | WITHIN |
| `p2112` | `1.006697` | `2` | `1.006697` [`0.8516`, `1.1900`] | `1.003355` [`0.9951`, `1.0117`] | `1.006723` [`0.8533`, `1.1877`] | `1.003343` [`0.9950`, `1.0117`] | `43.0` / `43.3` | `238.9k` / `240.5k` | u `27.9k→28.1k`; k `211.0k→212.4k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p2640` | `0.993688` | `2` | `0.993688` [`0.9018`, `1.0950`] | `0.991037` [`0.9801`, `1.0021`] | `0.993515` [`0.9044`, `1.0914`] | `0.991037` [`0.9802`, `1.0020`] | `43.4` / `43.2` | `241.3k` / `239.7k` | u `28.4k→28.1k`; k `212.9k→211.6k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p3168` | `0.995705` | `2` | `0.995705` [`0.8196`, `1.2097`] | `0.999607` [`0.9877`, `1.0117`] | `0.995853` [`0.8172`, `1.2135`] | `0.999704` [`0.9878`, `1.0118`] | `43.4` / `43.2` | `241.1k` / `240.1k` | u `27.9k→28.0k`; k `213.1k→212.0k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p3696` | `1.008348` | `2` | `1.008348` [`0.8994`, `1.1305`] | `1.007927` [`0.9998`, `1.0162`] | `1.009223` [`0.9007`, `1.1308`] | `1.008030` [`0.9999`, `1.0162`] | `43.3` / `43.6` | `240.1k` / `242.3k` | u `28.4k→28.9k`; k `211.8k→213.4k` | `44.00` / `44.00` (`+0.00`) | WITHIN |

\* `1-c2v2-vs-c2v2/tiny/p0/attempt-1-n2` is the `RECOVERED_RAW_NO_HOLD_TIMER` initial stream (decided by healthy `DIRECT_HOLD` `attempt-2-n4`); see `AUDIT-NOTE-RECOVERED-P0-TINY.md`.

#### unbatched `ctest220` (220 processes via `wf_c_launch_timed`; per-file = total/220)

| Pad | N1 (`N=2`) | Dec N | Wall Files [95% CI] | Wall Rounds [95% CI] | Cycles Files [95% CI] | Cycles Rounds [95% CI] | Wall us/f (A / B) | Cyc/f (A / B) | User/f → Kern/f (A → B) | Page Faults tot (Δ, Δ/f) | Wall Verdict |
|---|---:|---:|---|---|---|---|---|---|---|---|---|
| `p0` | `0.999459` | `2` | `0.999459` [`0.9992`, `0.9997`] | `0.998885` [`0.9971`, `1.0006`] | `0.999402` [`0.9982`, `1.0006`] | `0.998904` [`0.9972`, `1.0006`] | `103.51` / `103.46` | `572.6k` / `572.3k` | u `195.9k→194.9k`; k `376.7k→377.2k` | `11880.2`/`11880.5` (`+0.25`, `+0.001/f`) | WITHIN |
| `p528` | `0.999331` | `2` | `0.999331` [`0.9910`, `1.0077`] | `1.000138` [`0.9972`, `1.0031`] | `0.999238` [`0.9908`, `1.0078`] | `1.000104` [`0.9972`, `1.0030`] | `104.15` / `104.08` | `576.2k` / `575.8k` | u `197.3k→196.5k`; k `379.1k→379.2k` | `11926.5`/`11926.5` (`+0.00`, `+0.000/f`) | WITHIN |
| `p1056` | `1.000706` | `2` | `1.000706` [`0.9940`, `1.0074`] | `1.000610` [`0.9982`, `1.0030`] | `1.000740` [`0.9948`, `1.0068`] | `1.000610` [`0.9982`, `1.0031`] | `104.16` / `104.23` | `576.2k` / `576.6k` | u `198.7k→198.6k`; k `377.6k→378.0k` | `11926.1`/`11926.5` (`+0.38`, `+0.002/f`) | WITHIN |
| `p1584` | `0.998023` | `2` | `0.998023` [`0.9961`, `0.9999`] | `0.996920` [`0.9942`, `0.9996`] | `0.997992` [`0.9966`, `0.9994`] | `0.996913` [`0.9942`, `0.9996`] | `104.71` / `104.50` | `579.3k` / `578.1k` | u `201.0k→199.8k`; k `378.3k→378.4k` | `11915.6`/`11914.6` (`-1.00`, `-0.005/f`) | WITHIN |
| `p2112` | `0.998230` | `2` | `0.998230` [`0.9719`, `1.0252`] | `0.997729` [`0.9960`, `0.9995`] | `0.998197` [`0.9727`, `1.0244`] | `0.997716` [`0.9960`, `0.9995`] | `103.78` / `103.60` | `574.1k` / `573.1k` | u `197.5k→197.1k`; k `376.7k→376.0k` | `11914.8`/`11916.0` (`+1.25`, `+0.006/f`) | WITHIN |
| `p2640` | `0.999044` | `2` | `0.999044` [`0.9764`, `1.0222`] | `0.999470` [`0.9978`, `1.0012`] | `0.999038` [`0.9756`, `1.0230`] | `0.999470` [`0.9978`, `1.0012`] | `103.59` / `103.50` | `573.1k` / `572.5k` | u `195.8k→195.8k`; k `377.3k→376.7k` | `11908.4`/`11908.6` (`+0.25`, `+0.001/f`) | WITHIN |
| `p3168` | `0.996500` | `2` | `0.996500` [`0.9668`, `1.0271`] | `0.996805` [`0.9942`, `0.9994`] | `0.996545` [`0.9670`, `1.0270`] | `0.996785` [`0.9942`, `0.9993`] | `104.33` / `103.96` | `577.2k` / `575.2k` | u `199.3k→197.6k`; k `377.6k→377.5k` | `11897.4`/`11896.6` (`-0.75`, `-0.003/f`) | WITHIN |
| `p3696` | `0.999766` | `2` | `0.999766` [`0.9799`, `1.0200`] | `1.000333` [`0.9970`, `1.0036`] | `0.999743` [`0.9797`, `1.0202`] | `1.000345` [`0.9970`, `1.0037`] | `104.02` / `103.99` | `575.4k` / `575.2k` | u `198.9k→198.5k`; k `376.4k→376.7k` | `11851.2`/`11852.0` (`+0.75`, `+0.003/f`) | WITHIN |

### `2-c2v2-vs-a6` — `C2v2 / A6_fresh` (overall: full unified cc+opt+ld vs fresh cc)

#### `tiny_int_x.c` (1 process, direct)

| Pad | N1 (`N=2`) | Dec N | Wall Files [95% CI] | Wall Rounds [95% CI] | Cycles Files [95% CI] | Cycles Rounds [95% CI] | Wall us (A / B) | Cycles (A / B) | User / Kern Cyc (A → B) | Page Faults (A / B, Δ) | Wall Verdict |
|---|---:|---:|---|---|---|---|---|---|---|---|---|
| `p0` | `1.000400` | `2` | `1.000400` [`0.9498`, `1.0537`] | `1.008497` [`0.9937`, `1.0235`] | `1.000576` [`0.9481`, `1.0560`] | `1.008535` [`0.9939`, `1.0234`] | `43.3` / `43.3` | `240.2k` / `240.4k` | u `28.1k→28.2k`; k `212.0k→212.0k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p528` | `1.004152` | `2` | `1.004152` [`0.9582`, `1.0523`] | `1.009472` [`0.9979`, `1.0212`] | `1.004369` [`0.9589`, `1.0520`] | `1.009499` [`0.9979`, `1.0212`] | `43.3` / `43.5` | `240.2k` / `241.3k` | u `28.2k→28.1k`; k `211.7k→213.1k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p1056` | `0.998685` | `2` | `0.998685` [`0.9787`, `1.0191`] | `0.997880` [`0.9884`, `1.0074`] | `0.998755` [`0.9787`, `1.0193`] | `0.997769` [`0.9884`, `1.0072`] | `43.2` / `43.2` | `240.0k` / `239.7k` | u `28.5k→28.5k`; k `211.4k→211.1k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p1584` | `0.997655` | `2` | `0.997655` [`0.9715`, `1.0246`] | `0.999413` [`0.9870`, `1.0119`] | `0.997659` [`0.9670`, `1.0293`] | `0.999416` [`0.9870`, `1.0119`] | `43.1` / `43.0` | `239.1k` / `238.5k` | u `28.2k→28.2k`; k `210.7k→209.9k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p2112` | `1.009158` | `2` | `1.009158` [`0.9121`, `1.1165`] | `1.007622` [`0.9990`, `1.0163`] | `1.009205` [`0.9119`, `1.1169`] | `1.007628` [`0.9991`, `1.0163`] | `43.0` / `43.4` | `238.8k` / `241.0k` | u `28.1k→27.9k`; k `210.8k→213.2k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p2640` | `1.005637` | `2` | `1.005637` [`1.0039`, `1.0074`] | `0.995309` [`0.9834`, `1.0074`] | `1.006039` [`0.9991`, `1.0130`] | `0.995263` [`0.9834`, `1.0073`] | `42.9` / `43.1` | `238.1k` / `239.5k` | u `28.2k→27.7k`; k `209.8k→211.8k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p3168` | `1.009859` | `2` | `1.009859` [`0.9915`, `1.0285`] | `1.008112` [`0.9974`, `1.0189`] | `1.009924` [`0.9954`, `1.0247`] | `1.008133` [`0.9974`, `1.0190`] | `42.9` / `43.4` | `238.4k` / `240.8k` | u `28.1k→28.3k`; k `210.4k→212.4k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p3696` | `1.004545` | `2` | `1.004545` [`0.9233`, `1.0929`] | `1.008696` [`0.9972`, `1.0203`] | `1.004290` [`0.9243`, `1.0912`] | `1.008567` [`0.9970`, `1.0203`] | `43.1` / `43.3` | `239.5k` / `240.5k` | u `28.6k→28.8k`; k `210.9k→211.8k` | `44.00` / `44.00` (`+0.00`) | WITHIN |

#### unbatched `ctest220` (220 processes via `wf_c_launch_timed`; per-file = total/220)

| Pad | N1 (`N=2`) | Dec N | Wall Files [95% CI] | Wall Rounds [95% CI] | Cycles Files [95% CI] | Cycles Rounds [95% CI] | Wall us/f (A / B) | Cyc/f (A / B) | User/f → Kern/f (A → B) | Page Faults tot (Δ, Δ/f) | Wall Verdict |
|---|---:|---:|---|---|---|---|---|---|---|---|---|
| `p0` | `1.024636` | `4` | `1.028305` [`1.0262`, `1.0304`] | `1.028275` [`1.0269`, `1.0297`] | `1.028311` [`1.0262`, `1.0304`] | `1.028293` [`1.0269`, `1.0297`] | `100.76` / `103.61` | `557.4k` / `573.2k` | u `192.5k→196.8k`; k `365.0k→376.4k` | `11427.9`/`11880.8` (`+452.81`, `+2.058/f`) | **OVER** |
| `p528` | `1.026181` | `4` | `1.029841` [`1.0259`, `1.0338`] | `1.029906` [`1.0289`, `1.0309`] | `1.029863` [`1.0258`, `1.0339`] | `1.029913` [`1.0289`, `1.0309`] | `100.84` / `103.85` | `557.8k` / `574.5k` | u `192.4k→197.5k`; k `365.5k→377.1k` | `11437.6`/`11926.2` (`+488.62`, `+2.221/f`) | **OVER** |
| `p1056` | `1.033407` | `4` | `1.033203` [`1.0311`, `1.0353`] | `1.033678` [`1.0325`, `1.0349`] | `1.033232` [`1.0311`, `1.0354`] | `1.033703` [`1.0325`, `1.0349`] | `100.77` / `104.12` | `557.5k` / `576.0k` | u `192.6k→198.2k`; k `364.9k→377.7k` | `11438.3`/`11926.1` (`+487.81`, `+2.217/f`) | **OVER** |
| `p1584` | `1.035906` | `4` | `1.031280` [`1.0282`, `1.0344`] | `1.030589` [`1.0294`, `1.0317`] | `1.031414` [`1.0283`, `1.0345`] | `1.030593` [`1.0294`, `1.0317`] | `101.41` / `104.59` | `561.1k` / `578.7k` | u `195.5k→200.7k`; k `365.7k→378.0k` | `11437.6`/`11915.4` (`+477.81`, `+2.172/f`) | **OVER** |
| `p2112` | `1.021290` | `4` | `1.023766` [`1.0213`, `1.0263`] | `1.024418` [`1.0229`, `1.0259`] | `1.023788` [`1.0213`, `1.0263`] | `1.024415` [`1.0229`, `1.0260`] | `101.23` / `103.64` | `560.0k` / `573.4k` | u `194.8k→197.4k`; k `365.3k→376.0k` | `11436.4`/`11914.8` (`+478.38`, `+2.174/f`) | **OVER** |
| `p2640` | `1.022421` | `4` | `1.019848` [`1.0183`, `1.0214`] | `1.019835` [`1.0184`, `1.0213`] | `1.019879` [`1.0182`, `1.0216`] | `1.019830` [`1.0184`, `1.0212`] | `101.45` / `103.46` | `561.3k` / `572.4k` | u `195.0k→196.4k`; k `366.3k→376.0k` | `11485.6`/`11908.3` (`+422.75`, `+1.922/f`) | **OVER** |
| `p3168` | `1.030196` | `4` | `1.029676` [`1.0246`, `1.0348`] | `1.029979` [`1.0292`, `1.0307`] | `1.029729` [`1.0246`, `1.0349`] | `1.029985` [`1.0292`, `1.0307`] | `100.80` / `103.79` | `557.7k` / `574.2k` | u `192.4k→198.4k`; k `365.2k→375.8k` | `11492.8`/`11896.2` (`+403.44`, `+1.834/f`) | **OVER** |
| `p3696` | `1.021755` | `4` | `1.023778` [`1.0211`, `1.0264`] | `1.024786` [`1.0238`, `1.0258`] | `1.023815` [`1.0212`, `1.0265`] | `1.024805` [`1.0238`, `1.0258`] | `101.23` / `103.63` | `560.0k` / `573.3k` | u `194.0k→198.8k`; k `366.1k→374.6k` | `11495.4`/`11852.2` (`+356.75`, `+1.622/f`) | **OVER** |

### `3-c0-vs-a6` — `C0 / A6_fresh` (step 1: dormant in-process opt linked in (A4R vs A6_fresh))

#### `tiny_int_x.c` (1 process, direct)

| Pad | N1 (`N=2`) | Dec N | Wall Files [95% CI] | Wall Rounds [95% CI] | Cycles Files [95% CI] | Cycles Rounds [95% CI] | Wall us (A / B) | Cycles (A / B) | User / Kern Cyc (A → B) | Page Faults (A / B, Δ) | Wall Verdict |
|---|---:|---:|---|---|---|---|---|---|---|---|---|
| `p0` | `0.992100` | `2` | `0.992100` [`0.9739`, `1.0107`] | `0.992171` [`0.9807`, `1.0038`] | `0.992266` [`0.9714`, `1.0136`] | `0.992173` [`0.9806`, `1.0039`] | `43.0` / `42.7` | `238.9k` / `237.1k` | u `28.0k→28.3k`; k `210.9k→208.8k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p528` | `1.001216` | `2` | `1.001216` [`0.9134`, `1.0975`] | `0.998837` [`0.9850`, `1.0129`] | `1.001310` [`0.9126`, `1.0987`] | `0.998852` [`0.9850`, `1.0129`] | `43.1` / `43.1` | `239.2k` / `239.5k` | u `28.2k→28.4k`; k `210.7k→211.0k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p1056` | `0.992867` | `2` | `0.992867` [`0.9069`, `1.0870`] | `0.994412` [`0.9884`, `1.0004`] | `0.992776` [`0.9098`, `1.0833`] | `0.994324` [`0.9885`, `1.0002`] | `43.6` / `43.3` | `242.2k` / `240.5k` | u `28.6k→28.1k`; k `213.3k→212.1k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p1584` | `1.006403` | `2` | `1.006403` [`0.9313`, `1.0875`] | `1.004058` [`0.9923`, `1.0160`] | `1.006689` [`0.9330`, `1.0862`] | `1.004037` [`0.9922`, `1.0160`] | `43.7` / `44.0` | `242.7k` / `244.3k` | u `28.6k→28.7k`; k `213.8k→215.6k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p2112` | `0.995971` | `2` | `0.995971` [`0.9591`, `1.0343`] | `0.995823` [`0.9851`, `1.0067`] | `0.995804` [`0.9604`, `1.0325`] | `0.995870` [`0.9851`, `1.0068`] | `43.5` / `43.3` | `241.7k` / `240.7k` | u `28.6k→28.0k`; k `213.0k→212.5k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p2640` | `0.981321` | `2` | `0.981321` [`0.9188`, `1.0481`] | `0.994818` [`0.9823`, `1.0075`] | `0.981502` [`0.9178`, `1.0496`] | `0.994883` [`0.9824`, `1.0075`] | `43.8` / `42.9` | `242.9k` / `238.4k` | u `28.8k→28.3k`; k `214.3k→209.8k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p3168` | `1.001015` | `2` | `1.001015` [`0.9914`, `1.0107`] | `1.003763` [`0.9964`, `1.0112`] | `1.001127` [`0.9940`, `1.0083`] | `1.003842` [`0.9965`, `1.0112`] | `43.6` / `43.7` | `242.1k` / `242.4k` | u `28.6k→28.7k`; k `213.5k→213.7k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p3696` | `1.000284` | `2` | `1.000284` [`0.9616`, `1.0405`] | `1.002047` [`0.9906`, `1.0136`] | `1.000363` [`0.9612`, `1.0411`] | `1.001947` [`0.9905`, `1.0136`] | `43.2` / `43.2` | `239.7k` / `239.8k` | u `28.4k→28.8k`; k `211.3k→210.9k` | `44.00` / `43.88` (`-0.12`) | WITHIN |

#### unbatched `ctest220` (220 processes via `wf_c_launch_timed`; per-file = total/220)

| Pad | N1 (`N=2`) | Dec N | Wall Files [95% CI] | Wall Rounds [95% CI] | Cycles Files [95% CI] | Cycles Rounds [95% CI] | Wall us/f (A / B) | Cyc/f (A / B) | User/f → Kern/f (A → B) | Page Faults tot (Δ, Δ/f) | Wall Verdict |
|---|---:|---:|---|---|---|---|---|---|---|---|---|
| `p0` | `1.018022` | `4` | `1.016299` [`1.0119`, `1.0207`] | `1.017786` [`1.0168`, `1.0188`] | `1.016270` [`1.0118`, `1.0207`] | `1.017783` [`1.0168`, `1.0188`] | `101.14` / `102.78` | `559.5k` / `568.6k` | u `192.9k→194.5k`; k `366.7k→374.0k` | `11428.2`/`11814.5` (`+386.31`, `+1.756/f`) | **OVER** |
| `p528` | `1.016601` | `4` | `1.017339` [`1.0162`, `1.0185`] | `1.017089` [`1.0158`, `1.0184`] | `1.017297` [`1.0161`, `1.0185`] | `1.017062` [`1.0158`, `1.0184`] | `100.90` / `102.65` | `558.2k` / `567.9k` | u `193.2k→193.7k`; k `365.1k→374.1k` | `11437.6`/`11861.1` (`+423.50`, `+1.925/f`) | **OVER** |
| `p1056` | `1.030829` | `4` | `1.029962` [`1.0275`, `1.0324`] | `1.029841` [`1.0284`, `1.0313`] | `1.029975` [`1.0275`, `1.0325`] | `1.029858` [`1.0284`, `1.0313`] | `100.86` / `103.88` | `558.0k` / `574.8k` | u `193.0k→198.5k`; k `365.0k→376.3k` | `11438.8`/`11861.9` (`+423.12`, `+1.923/f`) | **OVER** |
| `p1584` | `1.023536` | `4` | `1.022671` [`1.0205`, `1.0249`] | `1.023686` [`1.0225`, `1.0248`] | `1.022679` [`1.0205`, `1.0249`] | `1.023680` [`1.0225`, `1.0248`] | `101.39` / `103.68` | `560.9k` / `573.6k` | u `194.8k→197.3k`; k `366.0k→376.3k` | `11436.6`/`11850.4` (`+413.75`, `+1.881/f`) | **OVER** |
| `p2112` | `1.015275` | `4` | `1.015360` [`1.0131`, `1.0176`] | `1.015891` [`1.0146`, `1.0172`] | `1.015383` [`1.0132`, `1.0176`] | `1.015863` [`1.0145`, `1.0172`] | `101.30` / `102.86` | `560.4k` / `569.0k` | u `195.0k→195.5k`; k `365.5k→373.6k` | `11437.8`/`11851.1` (`+413.31`, `+1.879/f`) | **OVER** |
| `p2640` | `1.016686` | `4` | `1.016564` [`1.0136`, `1.0195`] | `1.016010` [`1.0152`, `1.0168`] | `1.016543` [`1.0135`, `1.0196`] | `1.015980` [`1.0152`, `1.0168`] | `101.50` / `103.18` | `561.5k` / `570.8k` | u `194.1k→196.5k`; k `367.4k→374.2k` | `11484.9`/`11844.7` (`+359.75`, `+1.635/f`) | **OVER** |
| `p3168` | `1.024326` | `4` | `1.025730` [`1.0228`, `1.0287`] | `1.026361` [`1.0255`, `1.0273`] | `1.025772` [`1.0228`, `1.0288`] | `1.026350` [`1.0255`, `1.0272`] | `101.08` / `103.68` | `559.2k` / `573.6k` | u `192.8k→198.7k`; k `366.4k→375.0k` | `11492.9`/`11846.6` (`+353.75`, `+1.608/f`) | **OVER** |
| `p3696` | `1.016654` | `4` | `1.014163` [`1.0110`, `1.0173`] | `1.013997` [`1.0134`, `1.0146`] | `1.014142` [`1.0111`, `1.0172`] | `1.013981` [`1.0134`, `1.0145`] | `101.14` / `102.57` | `559.5k` / `567.4k` | u `193.8k→195.6k`; k `365.7k→371.8k` | `11494.4`/`11788.2` (`+293.88`, `+1.336/f`) | **OVER** |

### `4-c1v2-vs-c0` — `C1v2 / C0` (step 2: zero-copy cc subcommand dispatch (C1v2 vs C0))

#### `tiny_int_x.c` (1 process, direct)

| Pad | N1 (`N=2`) | Dec N | Wall Files [95% CI] | Wall Rounds [95% CI] | Cycles Files [95% CI] | Cycles Rounds [95% CI] | Wall us (A / B) | Cycles (A / B) | User / Kern Cyc (A → B) | Page Faults (A / B, Δ) | Wall Verdict |
|---|---:|---:|---|---|---|---|---|---|---|---|---|
| `p0` | `0.997376` | `2` | `0.997376` [`0.9594`, `1.0368`] | `1.002021` [`0.9934`, `1.0107`] | `0.997429` [`0.9574`, `1.0392`] | `1.002018` [`0.9934`, `1.0107`] | `43.2` / `43.1` | `239.9k` / `239.3k` | u `28.6k→28.4k`; k `211.4k→210.8k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p528` | `0.989006` | `2` | `0.989006` [`0.9878`, `0.9902`] | `0.997248` [`0.9859`, `1.0087`] | `0.988782` [`0.9874`, `0.9901`] | `0.997178` [`0.9859`, `1.0086`] | `43.6` / `43.1` | `242.1k` / `239.3k` | u `29.1k→28.6k`; k `213.0k→210.4k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p1056` | `1.003941` | `2` | `1.003941` [`0.9705`, `1.0385`] | `1.004892` [`0.9938`, `1.0161`] | `1.004098` [`0.9739`, `1.0353`] | `1.004928` [`0.9938`, `1.0162`] | `43.3` / `43.4` | `240.1k` / `241.1k` | u `28.1k→28.2k`; k `211.9k→212.6k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p1584` | `1.005419` | `2` | `1.005419` [`0.9606`, `1.0524`] | `1.003039` [`0.9944`, `1.0117`] | `1.005133` [`0.9610`, `1.0513`] | `1.003037` [`0.9943`, `1.0118`] | `43.1` / `43.3` | `239.4k` / `240.6k` | u `28.4k→28.1k`; k `210.8k→212.6k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p2112` | `1.002039` | `2` | `1.002039` [`0.9990`, `1.0051`] | `1.001413` [`0.9907`, `1.0122`] | `1.002219` [`0.9975`, `1.0069`] | `1.001421` [`0.9907`, `1.0122`] | `43.3` / `43.4` | `240.2k` / `240.7k` | u `28.4k→28.5k`; k `211.8k→212.3k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p2640` | `0.998904` | `2` | `0.998904` [`0.9174`, `1.0876`] | `1.000502` [`0.9835`, `1.0178`] | `0.999037` [`0.9159`, `1.0897`] | `1.000520` [`0.9835`, `1.0178`] | `43.0` / `43.0` | `238.8k` / `238.5k` | u `28.5k→28.3k`; k `210.1k→210.1k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p3168` | `1.003000` | `2` | `1.003000` [`0.9698`, `1.0374`] | `1.002376` [`0.9826`, `1.0226`] | `1.002930` [`0.9672`, `1.0400`] | `1.002412` [`0.9825`, `1.0227`] | `43.1` / `43.2` | `239.2k` / `239.9k` | u `28.8k→28.8k`; k `210.8k→210.4k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p3696` | `0.991833` | `2` | `0.991833` [`0.9361`, `1.0509`] | `0.998338` [`0.9868`, `1.0100`] | `0.992024` [`0.9375`, `1.0497`] | `0.998379` [`0.9869`, `1.0100`] | `43.3` / `43.0` | `240.5k` / `238.5k` | u `28.5k→28.4k`; k `211.9k→209.9k` | `44.00` / `43.88` (`-0.12`) | WITHIN |

#### unbatched `ctest220` (220 processes via `wf_c_launch_timed`; per-file = total/220)

| Pad | N1 (`N=2`) | Dec N | Wall Files [95% CI] | Wall Rounds [95% CI] | Cycles Files [95% CI] | Cycles Rounds [95% CI] | Wall us/f (A / B) | Cyc/f (A / B) | User/f → Kern/f (A → B) | Page Faults tot (Δ, Δ/f) | Wall Verdict |
|---|---:|---:|---|---|---|---|---|---|---|---|---|
| `p0` | `0.999599` | `2` | `0.999599` [`0.9920`, `1.0072`] | `0.999854` [`0.9983`, `1.0014`] | `0.999487` [`0.9914`, `1.0076`] | `0.999857` [`0.9983`, `1.0014`] | `102.57` / `102.53` | `567.4k` / `567.1k` | u `194.5k→194.0k`; k `372.8k→373.1k` | `11815.4`/`11815.9` (`+0.50`, `+0.002/f`) | WITHIN |
| `p528` | `1.004113` | `2` | `1.004113` [`0.9976`, `1.0107`] | `1.003819` [`1.0021`, `1.0055`] | `1.004161` [`0.9969`, `1.0114`] | `1.003811` [`1.0021`, `1.0055`] | `102.70` / `103.12` | `568.1k` / `570.4k` | u `193.8k→195.4k`; k `374.3k→374.9k` | `11861.8`/`11861.5` (`-0.25`, `-0.001/f`) | WITHIN |
| `p1056` | `0.999575` | `2` | `0.999575` [`0.9794`, `1.0202`] | `0.999878` [`0.9985`, `1.0013`] | `0.999612` [`0.9793`, `1.0203`] | `0.999868` [`0.9985`, `1.0013`] | `103.60` / `103.56` | `573.1k` / `572.9k` | u `198.4k→198.5k`; k `374.7k→374.6k` | `11862.1`/`11861.6` (`-0.50`, `-0.002/f`) | WITHIN |
| `p1584` | `1.000595` | `2` | `1.000595` [`0.9755`, `1.0264`] | `1.002061` [`1.0005`, `1.0036`] | `1.000625` [`0.9742`, `1.0277`] | `1.002091` [`1.0005`, `1.0037`] | `103.41` / `103.48` | `572.1k` / `572.4k` | u `196.6k→197.5k`; k `375.4k→374.9k` | `11851.0`/`11852.2` (`+1.25`, `+0.006/f`) | WITHIN |
| `p2112` | `0.999982` | `2` | `0.999982` [`0.9883`, `1.0118`] | `0.999871` [`0.9986`, `1.0012`] | `1.000081` [`0.9881`, `1.0122`] | `0.999878` [`0.9986`, `1.0012`] | `103.05` / `103.05` | `570.1k` / `570.1k` | u `195.8k→195.9k`; k `374.4k→374.4k` | `11851.4`/`11849.2` (`-2.12`, `-0.010/f`) | WITHIN |
| `p2640` | `1.003535` | `2` | `1.003535` [`0.9914`, `1.0158`] | `1.004224` [`1.0025`, `1.0060`] | `1.003552` [`0.9919`, `1.0153`] | `1.004262` [`1.0026`, `1.0060`] | `102.99` / `103.35` | `569.7k` / `571.8k` | u `195.8k→197.7k`; k `373.9k→374.3k` | `11844.4`/`11843.9` (`-0.50`, `-0.002/f`) | WITHIN |
| `p3168` | `0.995077` | `2` | `0.995077` [`0.9882`, `1.0021`] | `0.995853` [`0.9941`, `0.9976`] | `0.994991` [`0.9867`, `1.0034`] | `0.995845` [`0.9941`, `0.9976`] | `103.96` / `103.45` | `575.2k` / `572.3k` | u `199.4k→198.3k`; k `375.6k→374.0k` | `11845.6`/`11831.6` (`-14.00`, `-0.064/f`) | WITHIN |
| `p3696` | `1.006248` | `2` | `1.006248` [`0.9930`, `1.0197`] | `1.005829` [`1.0050`, `1.0067`] | `1.006312` [`0.9927`, `1.0201`] | `1.005854` [`1.0050`, `1.0067`] | `102.76` / `103.40` | `568.5k` / `572.1k` | u `195.9k→198.0k`; k `372.7k→374.1k` | `11788.2`/`11787.5` (`-0.75`, `-0.003/f`) | WITHIN |

### `5-c2v2-vs-c1v2` — `C2v2 / C1v2` (step 3: #7014 buster-ld linked in behind ld (C2v2 vs C1v2))

#### `tiny_int_x.c` (1 process, direct)

| Pad | N1 (`N=2`) | Dec N | Wall Files [95% CI] | Wall Rounds [95% CI] | Cycles Files [95% CI] | Cycles Rounds [95% CI] | Wall us (A / B) | Cycles (A / B) | User / Kern Cyc (A → B) | Page Faults (A / B, Δ) | Wall Verdict |
|---|---:|---:|---|---|---|---|---|---|---|---|---|
| `p0` | `0.997957` | `2` | `0.997957` [`0.9499`, `1.0485`] | `0.999913` [`0.9904`, `1.0095`] | `0.997990` [`0.9501`, `1.0483`] | `0.999605` [`0.9900`, `1.0093`] | `43.5` / `43.4` | `241.4k` / `240.9k` | u `28.4k→28.8k`; k `212.8k→211.9k` | `43.75` / `44.00` (`+0.25`) | WITHIN |
| `p528` | `0.993152` | `2` | `0.993152` [`0.9166`, `1.0761`] | `0.995528` [`0.9886`, `1.0025`] | `0.992759` [`0.9170`, `1.0748`] | `0.995486` [`0.9886`, `1.0024`] | `43.4` / `43.1` | `240.7k` / `238.9k` | u `28.6k→28.3k`; k `211.6k→210.5k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p1056` | `1.002730` | `2` | `1.002730` [`0.8907`, `1.1289`] | `1.002829` [`0.9939`, `1.0118`] | `1.002816` [`0.8977`, `1.1202`] | `1.002870` [`0.9940`, `1.0118`] | `43.3` / `43.4` | `240.3k` / `241.0k` | u `28.2k→28.8k`; k `212.2k→212.0k` | `43.88` / `44.00` (`+0.12`) | WITHIN |
| `p1584` | `0.995515` | `2` | `0.995515` [`0.9622`, `1.0300`] | `0.998069` [`0.9907`, `1.0054`] | `0.995584` [`0.9553`, `1.0376`] | `0.997941` [`0.9907`, `1.0053`] | `43.8` / `43.6` | `243.2k` / `242.1k` | u `28.8k→28.7k`; k `214.5k→213.2k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p2112` | `1.000563` | `2` | `1.000563` [`0.9013`, `1.1108`] | `1.002649` [`0.9947`, `1.0106`] | `1.000585` [`0.9003`, `1.1120`] | `1.002626` [`0.9947`, `1.0106`] | `43.4` / `43.5` | `241.1k` / `241.2k` | u `28.3k→28.4k`; k `212.9k→212.8k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p2640` | `1.011930` | `4` | `0.997285` [`0.9789`, `1.0161`] | `0.998307` [`0.9922`, `1.0045`] | `0.997338` [`0.9790`, `1.0160`] | `0.998335` [`0.9922`, `1.0045`] | `42.9` / `42.7` | `237.9k` / `237.3k` | u `28.4k→28.4k`; k `209.3k→208.7k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p3168` | `1.001141` | `2` | `1.001141` [`0.9911`, `1.0113`] | `1.000051` [`0.9915`, `1.0087`] | `1.001532` [`0.9932`, `1.0099`] | `1.000072` [`0.9915`, `1.0087`] | `43.1` / `43.1` | `239.1k` / `239.5k` | u `28.2k→28.1k`; k `210.6k→211.2k` | `44.00` / `44.00` (`+0.00`) | WITHIN |
| `p3696` | `0.996868` | `2` | `0.996868` [`0.8987`, `1.1057`] | `0.997505` [`0.9878`, `1.0073`] | `0.996741` [`0.8956`, `1.1094`] | `0.997470` [`0.9878`, `1.0073`] | `43.4` / `43.3` | `241.0k` / `240.2k` | u `28.5k→28.8k`; k `212.5k→211.5k` | `44.00` / `44.00` (`+0.00`) | WITHIN |

#### unbatched `ctest220` (220 processes via `wf_c_launch_timed`; per-file = total/220)

| Pad | N1 (`N=2`) | Dec N | Wall Files [95% CI] | Wall Rounds [95% CI] | Cycles Files [95% CI] | Cycles Rounds [95% CI] | Wall us/f (A / B) | Cyc/f (A / B) | User/f → Kern/f (A → B) | Page Faults tot (Δ, Δ/f) | Wall Verdict |
|---|---:|---:|---|---|---|---|---|---|---|---|---|
| `p0` | `1.009136` | `2` | `1.009136` [`1.0082`, `1.0101`] | `1.010444` [`1.0091`, `1.0118`] | `1.009192` [`1.0072`, `1.0112`] | `1.010471` [`1.0091`, `1.0118`] | `102.29` / `103.23` | `565.9k` / `571.1k` | u `193.9k→195.6k`; k `372.1k→375.6k` | `11816.1`/`11879.9` (`+63.75`, `+0.290/f`) | WITHIN |
| `p528` | `1.003595` | `2` | `1.003595` [`0.9954`, `1.0118`] | `1.004570` [`1.0032`, `1.0060`] | `1.003579` [`0.9951`, `1.0121`] | `1.004563` [`1.0031`, `1.0060`] | `103.33` / `103.70` | `571.7k` / `573.7k` | u `196.9k→196.8k`; k `374.8k→376.9k` | `11861.4`/`11926.5` (`+65.12`, `+0.296/f`) | WITHIN |
| `p1056` | `1.002625` | `2` | `1.002625` [`0.9943`, `1.0110`] | `1.003330` [`1.0013`, `1.0053`] | `1.002534` [`0.9943`, `1.0108`] | `1.003350` [`1.0014`, `1.0053`] | `103.78` / `104.05` | `574.2k` / `575.7k` | u `198.9k→198.9k`; k `375.5k→376.8k` | `11862.4`/`11924.4` (`+62.00`, `+0.282/f`) | WITHIN |
| `p1584` | `1.006894` | `2` | `1.006894` [`0.9874`, `1.0268`] | `1.005262` [`1.0036`, `1.0069`] | `1.006858` [`0.9876`, `1.0265`] | `1.005255` [`1.0036`, `1.0069`] | `103.54` / `104.25` | `572.9k` / `576.8k` | u `197.6k→200.2k`; k `375.5k→376.7k` | `11851.0`/`11916.0` (`+65.00`, `+0.295/f`) | WITHIN |
| `p2112` | `1.007058` | `2` | `1.007058` [`0.9899`, `1.0245`] | `1.007200` [`1.0056`, `1.0088`] | `1.007188` [`0.9893`, `1.0254`] | `1.007236` [`1.0057`, `1.0088`] | `103.03` / `103.76` | `570.0k` / `574.1k` | u `195.9k→197.4k`; k `374.3k→376.5k` | `11851.1`/`11914.4` (`+63.25`, `+0.287/f`) | WITHIN |
| `p2640` | `1.002742` | `2` | `1.002742` [`0.9791`, `1.0270`] | `1.003320` [`1.0012`, `1.0055`] | `1.002794` [`0.9785`, `1.0277`] | `1.003325` [`1.0012`, `1.0055`] | `103.35` / `103.63` | `571.7k` / `573.3k` | u `197.7k→197.1k`; k `374.1k→376.3k` | `11845.0`/`11908.0` (`+63.00`, `+0.286/f`) | WITHIN |
| `p3168` | `1.007919` | `2` | `1.007919` [`1.0058`, `1.0101`] | `1.007994` [`1.0069`, `1.0091`] | `1.007918` [`1.0053`, `1.0106`] | `1.008028` [`1.0069`, `1.0091`] | `103.11` / `103.93` | `570.5k` / `575.0k` | u `197.6k→199.2k`; k `372.9k→375.7k` | `11830.9`/`11897.8` (`+66.88`, `+0.304/f`) | WITHIN |
| `p3696` | `1.004198` | `2` | `1.004198` [`1.0006`, `1.0078`] | `1.004802` [`1.0027`, `1.0069`] | `1.004198` [`1.0021`, `1.0063`] | `1.004795` [`1.0027`, `1.0069`] | `103.08` / `103.51` | `570.3k` / `572.7k` | u `197.1k→198.1k`; k `373.2k→374.7k` | `11787.8`/`11852.5` (`+64.75`, `+0.294/f`) | WITHIN |

## 5. Verification, Preflight, Postflight, Placement & Offline Fault Controls

- **32-binary immutable manifest:** `bins32-manifest.tsv` (verified bit-for-bit against published `sweeps-a/1-a4r-vs-a6/bins16-sha256.txt`, `trial-c/bins-sha256sums.txt`, and `known-arms-registry.tsv`; zero-copy `wf_cc_main` `sub $0xd8,%rsp` confirmed on all 16 `C1v2`/`C2v2` binaries; old `stack_argv[256]` absent).
- **8-pad placement checks (`placements-all32.txt`):** ALL 5/5 PASS (`A6_fresh` 7/7 direct via stock `wf_bench_stock`; `C0`, `C1v2`, `C2v2` 10/10 opt+direct via `wf_bench_trial_a`; `C2v2` 8/8 linker via stock `wf_bench_stock --linker`).
- **Offline fault & regression controls (`test_trial_c_faults.py` -> `fault-controls-proof.txt`):** ALL PASS (strictly synthetic/throwaway, never mixed into measurements):
  - `F1`: equal-output `u00`/`u01` swap (`A6_fresh` vs `C0`) refused on SHA-256 identity.
  - `F2a`/`F2b`: 4-set-for-2-set substitution and single dropped `state=self` sample (with intact or forged footer) refused by both `wf_c_analyze.py` and stock `wf_bench_stock --read-raw`.
  - `F3a`/`F3b`: all-constant `N=2` `R=25` boundary fixtures — `101000040/100000000 = 1.0100004` (prints `1.010000`) -> `PB*100^8 > PA*101^8` OVER / retest required; exact `101000000/100000000 = 1.0100000` -> `PB*100^8 == PA*101^8` WITHIN / no retest.
  - `F4a`/`F4b`/`F4c` (Astra nonconstant `N=2` `R=25` oracle): reproduces pre-fix wrong rounds bounds (`time [0.968752, 1.050972]`, `cycles [0.994325, 1.035409]`) and proves both are caught (`|diff|=5.517e-4`, `2.818e-4 > 5e-7`); proves the old 2-point cycles-only check would have missed a cycles-CI-only error while the tightened 12-number half-ULP check catches it; proves BOTH post-fix `wf_c_analyze.py` AND stock `wf_bench_stock --read-raw` match all 12 oracle numbers verbatim at 6 decimals (`time files 1.009950 [0.890558, 1.145349]`, `rounds 1.009025 [0.969304, 1.050374]`; `cycles files 1.014889 [0.841129, 1.224545]`, `rounds 1.014659 [0.994607, 1.035116]`; `exact_over_1pct=False`, NO wall retest).
- **Inputs & object digests (identical across `minipc` preflight, `benchpress` preflight, `benchpress` postflight, and `counts-live`):**
  - `tiny_int_x.c` (7 B): `7c725f30854a46033dd94f728ac6b08caf10845993cd3ed48e40079cdb0a76a6` → `tiny_int_x.o` (1,024 B): `1321aaf3caad1bd13acde410f0a8aeea3b3dbe4b13aa1d5a0891d909544fef38`
  - `ctest220` content+order (220 units): `c3d04e616b1d58df0405747eadf43afbac9982c21dbe06a11bbaa72961e8e948`; `benchpress` pinned list: `6a2956e5921051eb114e920db5c45f8a2a6caf866508629cd0ce70933337d583` → aggregate 220 objects (460,808 B): `de8d12cdbe9ba36111888e9ea6f49b2d07fdd9ad04b8215ce8b77193034e80c4`; `--keep-last` `00220.o` (1,800 B): `35ad35d02d8c9f953e1d6e0b4908a5e242bb4fa9d8832000847e85c35c6769b4`
- **Exhaustive 32-binary × 221-compile (`7,072` compiles) preflight & postflight:**
  - `minipc` preflight (`preflight-minipc-all32.txt`): `32/32` binaries, `7,072/7,072` exact ELF objects, exact child stack parity `stack_ptrs=11 stack_bytes=246`, omitted `'cc'` refused on `C1v2`/`C2v2` (`rc=1`, no object).
  - `benchpress` preflight (`preflight-benchpress-all32.txt` + `preflight-benchpress-hold.log`): `32/32` binaries, `7,072/7,072` exact ELF objects, exact child stack parity `stack_ptrs=11 stack_bytes=278`, separate non-timed launcher `RUSAGE_SELF`/`RUSAGE_CHILDREN` controls (`A6_fresh`: `self_minflt=67 child_minflt=11351 total_minflt=11418 majflt=0`; `C0`: `69/11732/11801/0`; `C1v2`: `68/11723/11791/0`; `C2v2`: `70/11797/11867/0`).
  - `benchpress` postflight (`postflight-benchpress-all32.txt` + `postflight-benchpress-hold.log`): `TRIAL_C_32BIN_BENCHPRESS-POSTFLIGHT_PASS: 32/32 binaries verified (7,072/7,072 exact ELF objects, stack parity exact)`; separate non-timed launcher `RUSAGE_SELF`/`RUSAGE_CHILDREN` controls (`A6_fresh`: `self_minflt=69 child_minflt=11328 total_minflt=11397 majflt=0`; `C0`: `self_minflt=69 child_minflt=11726 total_minflt=11795 majflt=0`; `C1v2`: `self_minflt=68 child_minflt=11725 total_minflt=11793 majflt=0`; `C2v2`: `self_minflt=68 child_minflt=11788 total_minflt=11856 majflt=0`).
- **Path anonymization in published record:** All `98` archived `runs/**/raw.txt` files, all `98` `wf_bench.stdout.txt`/`wf_bench.stderr.txt`, all `56` `copy-inodes.json`, all `80` `decision.json`, `runs/locks-ledger.tsv`, and `runs/1-c2v2-vs-c2v2/tiny/p0/attempt-1-n2/meta.json` contain zero private paths and are published byte-for-byte unmodified. The `97` `DIRECT_HOLD` `runs/**/meta.json` `cmd` arrays and `preflight/postflight-benchpress-hold.log` redact the `benchpress` home staging prefix to `<STAGE>`, and `bins32-manifest.tsv` redacts the local scratch root to `<WORK>` (pre- vs post-anonymization metadata hashes documented in `AUDIT-NOTE-RECOVERED-P0-TINY.md`).

## 6. Representative Parameterized Execution & Published Offline Replay Recipes

- **Fixed environment & arm-prefix rules:** Every live hold ran with `SOURCE_DATE_EPOCH=1700000000` exported to the child, `--cpu 2` pinned on the 9700X with SMT sibling CPU 10 offline, `--equalize-stack`, `--core-cycles`, `--out-state new`, `--repeat 2`, `--reps 25`, and NO explicit `-O` flag. Arms `A6_fresh` and `C0` (`A4R`) take NO subcommand prefix (`--prefix no`, `--pad-ptrs 2 --pad-bytes 40` in `wf_c_launch_timed`); arms `C1v2` and `C2v2` take literal `argv[1]="cc"` (`--prefix cc`, `--pad-ptrs 1 --pad-bytes 37` in `wf_c_launch_timed`). For `ctest220`, `wf_c_launch_timed` sits in the command slot of `A1`/`B1`/`B2`/`A2` (not wrapping `wf_bench`), spawning `220` fresh compiler processes from `--copy-bin-dir <SHM_U>` (`u00..u{4N-1}` verified before lock) and writing the 220th object to `{out}` via `--out '{out}' --keep-last`.

```sh
# 1. Retrieve all 98 immutable sweeps-c raw.txt files from ../ARCHIVED.tsv into a clean working copy:
#    Run from <RECORD>/sweeps-c inside a clone of buster14a/buster-performance:
#    (ARCHIVED.tsv columns: path, bytes, git_blob_sha1, commit)
awk -F'\t' '!/^#/ && $1 ~ /^sweeps-c\//' ../ARCHIVED.tsv | while IFS=$'\t' read -r rel bytes blob commit; do
  out="${rel#sweeps-c/}"
  mkdir -p "$(dirname "$out")"
  git show "${commit}:docs/measurements/one-engine-trials-7195-2026-12-31/${rel}" > "$out"
  test "$(git hash-object "$out")" = "$blob"
done
sed -n '/^## Archived files/,$p' sha256sums.txt | grep -E '^[0-9a-f]{64}  ' | sha256sum -c -

# 2. Offline full-precision re-verification of all 98 retrieved raw streams, live stdouts, ledger, and tables:
#    (Run from <RECORD>/sweeps-c; pass explicit path to frozen unmodified wf_bench_stock)
python3 -B build_trial_c_report.py \
  --base-dir . \
  --stock-wf-bench <WF_BENCH_STOCK>

# 3. Offline fault & Astra nonconstant oracle regression checks (throwaway /tmp only):
python3 -B test_trial_c_faults.py \
  --stock-wf-bench <WF_BENCH_STOCK> \
  --bin-a6 <A6_P0_BIN> --bin-c0 <C0_P0_BIN> \
  --out /tmp/trial-c-fault-controls-check.txt

# 4. Representative live benchpress direct tiny_int_x.c hold (e.g., 2-c2v2-vs-a6: A6_fresh [no prefix] vs C2v2 [argv[1]=cc]):
SOURCE_DATE_EPOCH=1700000000 EXCLUSIVE_OWNER=neon-7195 \
  EXCLUSIVE_TITLE='buster #7195 Trial C 2-c2v2-vs-a6 tiny p<PAD> n<N>' \
  EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/7195 \
  ~/buster-fast-bench/exclusive.sh \
  <WF_BENCH_STOCK> --pair --both-orders --equalize-stack --core-cycles \
    --out-state new --repeat 2 --reps 25 --copies <N> --cpu 2 \
    --copy-dir <SHM_CP> --raw <RAW_OUT> -- \
    A1 <A6_BIN> -c <TINY_C> -o '{out}' ::: \
    B1 <C2V2_BIN> cc -c <TINY_C> -o '{out}' ::: \
    B2 <C2V2_BIN> cc -c <TINY_C> -o '{out}' ::: \
    A2 <A6_BIN> -c <TINY_C> -o '{out}'

# 5. Representative live benchpress unbatched ctest220 hold (e.g., 2-c2v2-vs-a6; 4*N O_EXCL copies in <SHM_U> verified pre-lock):
SOURCE_DATE_EPOCH=1700000000 EXCLUSIVE_OWNER=neon-7195 \
  EXCLUSIVE_TITLE='buster #7195 Trial C 2-c2v2-vs-a6 ctest220 p<PAD> n<N>' \
  EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/7195 \
  ~/buster-fast-bench/exclusive.sh \
  <WF_BENCH_STOCK> --pair --both-orders --equalize-stack --core-cycles \
    --out-state new --repeat 2 --reps 25 --copies <N> --cpu 2 \
    --copy-dir <SHM_CP> --raw <RAW_OUT> -- \
    A1 <WF_C_LAUNCH_TIMED> --copy-bin-dir <SHM_U> --list <CTEST_LIST> \
       --expect-list-sha256 6a2956e5921051eb114e920db5c45f8a2a6caf866508629cd0ce70933337d583 --expect-count 220 \
       --out '{out}' --keep-last --prefix no --pad-ptrs 2 --pad-bytes 40 ::: \
    B1 <WF_C_LAUNCH_TIMED> --copy-bin-dir <SHM_U> --list <CTEST_LIST> \
       --expect-list-sha256 6a2956e5921051eb114e920db5c45f8a2a6caf866508629cd0ce70933337d583 --expect-count 220 \
       --out '{out}' --keep-last --prefix cc --pad-ptrs 1 --pad-bytes 37 ::: \
    B2 <WF_C_LAUNCH_TIMED> --copy-bin-dir <SHM_U> --list <CTEST_LIST> \
       --expect-list-sha256 6a2956e5921051eb114e920db5c45f8a2a6caf866508629cd0ce70933337d583 --expect-count 220 \
       --out '{out}' --keep-last --prefix cc --pad-ptrs 1 --pad-bytes 37 ::: \
    A2 <WF_C_LAUNCH_TIMED> --copy-bin-dir <SHM_U> --list <CTEST_LIST> \
       --expect-list-sha256 6a2956e5921051eb114e920db5c45f8a2a6caf866508629cd0ce70933337d583 --expect-count 220 \
       --out '{out}' --keep-last --prefix no --pad-ptrs 2 --pad-bytes 40
```

