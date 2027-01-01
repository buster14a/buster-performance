# Trial #7195 — Phase B (6 Sweeps) & Phase D (2 Sweeps) Eight-Placement Results (`sweeps-bd/`)

> **STATUS:** Eight ordered Trial B (6 comparisons) and Trial D (2 comparisons) eight-placement sweeps on `benchpress` (AMD Ryzen 7 9700X, CPU 2, standard `.wf-turns` comparison line, CI first, `BUSTER_SWEEP_LOCK` unset, `SOURCE_DATE_EPOCH=1700000000`, `#7192` `order=alternating-sets`).
> **No PR speed qualification:** All eight comparisons are diagnostic research trials for `#7195` (not PR merge-queue speed evidence, even where `rc=0`).
> **Interpretation scope:** Near-one ratios do **NOT** prove zero overhead; activated hook costs are **unknown** (Trial B tests always-false guards only); **`B2p` and `B3p`** are the primary faithful 4-helper `scripts/proto.py` position-check replays, while **`B2` and `B3`** are extended controls with grouped/batch placements (1 branch per batch/table/prologue, NOT per individual vector lane), and **`B4`** tests 64B SIMD-block guards in lexer + preprocessor; do **NOT** extrapolate beyond these measured corpora (`sqlite3`, `shell`).
> **Trial D (`7..8`, `D1v2` = `093640471bf59ec974a3bda66f748b122a667618` vs native ancestor `D0` = `f52284f6477a5f5e152c898d10e7bf29f80410f1`):** **byte-equal within each level, hot-set size gate FAILED (`27,668 B > 24,576 B`, `+3,092 B` over the `24 KiB` B1 limit — raw failures preserved in `../trial-d/logs/`), DIAGNOSTIC ONLY (never a full pass, never shippable, even though speed ratios pass)**. Sweeps `7` (`-O0`, real unmodified forced capture on both sides) and `8` (`-O2`, genuinely optimized on both sides; compared strictly at matching flags) used the separate reviewed `wf_bench_trial_d_v2` (`ee43867e...`) with explicit `BUSTER_SWEEP_BASE_HOT_SET=optimizer-10` and `BUSTER_SWEEP_HEAD_HOT_SET=optimizer-shared-body-9`. No `lower_walk_expr.c` work started.

## 1. Full-Precision Summary (`head / base`)

Every cell below was verified from raw `results/raw/*.raw` against the full `#7192` alternating-sets stream (`first`/`warmup`/`sample` slot/label/predecessor chain, `complete` receipt, `wfs_clear` early-stop bound, and unrounded `q > 1.01` retest policy) and cross-checked against shipped `wf_bench --sweep report` (`0` mismatches across `128` initial + `1` retest = **`129`** cells, `121` valid short stops). Exact values in `all-cells-full-precision.tsv` (15 decimal places, **computed before rounding**; full raw wall-ns integers preserved in archived `.raw` files) drive all counts, means, and extrema (preserving ties). Offline verification binds all 16 64-hex digests in `bins16-sha256.txt` against `manifest` verbatim (distinct from pre-send on-disk binary hashing and `p0` `known-arms-registry.tsv` verification performed by the build helper).

| # | Key (`head / base`) | Manifest ID | Corpora | Initial + Retest (Short) | Overall Mean | Best Cell (full precision) | Worst Cell Final (full precision) | `q > 1.01` (Final) | Computed / Shipped Gate | Qualification |
|---|---|---|---|---:|---:|---:|---:|---:|---|---|
| 1 | `1-b1-vs-b0` (`B1 / B0`) | `f09f541d6edb5e04` | 2 | 16 + 0 (15) | **0.999585** | 0.994795075426 (`sqlite3@p0`) | **1.006980307850** (`shell@p2112`) | 0/16 | `rc=0` (`WITHIN` 1%; diagnostic only) | byte-equal (`WITHIN 1%`; NOT PR speed evidence) |
| 2 | `2-b2p-vs-b0` (`B2p / B0`) | `cca64ba595f604da` | 2 | 16 + 0 (15) | **1.002043** | 0.996968303941 (`sqlite3@p0`) | **1.007776825287** (`shell@p2640`) | 0/16 | `rc=0` (`WITHIN` 1%; diagnostic only) | byte-equal (`WITHIN 1%`; NOT PR speed evidence) |
| 3 | `3-b3p-vs-b0` (`B3p / B0`) | `7da7b13b3647b3c3` | 2 | 16 + 0 (16) | **1.001429** | 0.998285468370 (`sqlite3@p3696`) | **1.006438484257** (`shell@p0`) | 0/16 | `rc=0` (`WITHIN` 1%; diagnostic only) | byte-equal (`WITHIN 1%`; NOT PR speed evidence) |
| 4 | `4-b4-vs-b0` (`B4 / B0`) | `1251cc75890da27a` | 2 | 16 + 0 (16) | **0.998620** | 0.994521060507 (`sqlite3@p3168`) | **1.002246086007** (`shell@p2640`) | 0/16 | `rc=0` (`WITHIN` 1%; diagnostic only) | byte-equal (`WITHIN 1%`; NOT PR speed evidence) |
| 5 | `5-b2-vs-b0` (`B2 / B0`) | `d634d856f860983b` | 2 | 16 + 0 (16) | **1.001347** | 0.998963475054 (`sqlite3@p2640`) | **1.005544163320** (`shell@p0`) | 0/16 | `rc=0` (`WITHIN` 1%; diagnostic only) | byte-equal (`WITHIN 1%`; NOT PR speed evidence) |
| 6 | `6-b3-vs-b0` (`B3 / B0`) | `05dbbd5ee2078828` | 2 | 16 + 0 (14) | **1.002492** | 0.992417048919 (`sqlite3@p1056`) | **1.007685129365** (`shell@p1056`) | 0/16 | `rc=0` (`WITHIN` 1%; diagnostic only) | byte-equal (`WITHIN 1%`; NOT PR speed evidence) |
| 7 | `7-d1v2-vs-d0-o0` (`D1v2 / D0 (-O0)`) | `fa8cd707e1bfc043` | 2 | 16 + 1 (13) | **1.003237** | 0.990111442973 (`sqlite3@p1056`) | **1.009234747359** (`shell@p1056`) | 0/16 | `rc=0` (`WITHIN` 1%; diagnostic only) | **byte-equal; hot-set size FAILED (`27,668 B > 24,576 B`); DIAGNOSTIC ONLY (speed WITHIN 1%, NOT a full pass)** |
| 8 | `8-d1v2-vs-d0-o2` (`D1v2 / D0 (-O2)`) | `9a29cb0a2228646a` | 2 | 16 + 0 (16) | **1.001763** | 0.996562794128 (`sqlite3@p2112`) | **1.006047861564** (`sqlite3@p3696`) | 0/16 | `rc=0` (`WITHIN` 1%; diagnostic only) | **byte-equal; hot-set size FAILED (`27,668 B > 24,576 B`); DIAGNOSTIC ONLY (speed WITHIN 1%, NOT a full pass)** |

---

## 2.1 `1-b1-vs-b0` — `B1 / B0` (`manifest_id=f09f541d6edb5e04`, `rc=0`)

- **Description:** walk mode guard ('w', 4 walk switches, faithful `scripts/proto.py` replay; byte-equal, `-O0`)
- **Completion UTC:** `2027-01-01T02:45:11Z` | **Verified cells:** `16` initial + `0` retests (`15` valid short stops) | **Sanitized `sweep-clock-v2` rows:** `25` (`1-b1-vs-b0/clocks.tsv`) | **Whitelist `SOURCE_DATE_EPOCH=1700000000` receipt:** `1-b1-vs-b0/epoch-controller-receipt.txt`.
- **Note on controls & spreads:** `deciding_ctrl` and `deciding_spread` below report the deciding pass (retest when retested, first when not) for the worst cell of each corpus alongside the corpus first-pass summary (`first_ctrl`/`first_spread` from `report-final.txt`); every individual cell's own deciding and first-pass control/spread is in `all-cells-full-precision.tsv`.

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | Mean | Best (unrounded) | Worst (unrounded) | `q>1.01` | Worst-Cell Deciding Ctrl / Spread | First-Pass Corpus Ctrl / Spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 0.9948 (15r) | 0.9994 (15r) | 1.0043 (17r) | 0.9974 (15r) | 1.0048 (19r) | 0.9980 (15r) | 1.0003 (15r) | 0.9954 (15r) | **0.999293** | 0.994795075 | **1.004754729** | 0/8 | 0.9995 / 0.25% | 0.9983 / 1.18% |
| `shell` | 1.0006 (17r) | 1.0001 (17r) | 0.9992 (17r) | 0.9967 (17r) | 1.0070 | 1.0014 (17r) | 0.9950 (17r) | 0.9990 (17r) | **0.999876** | 0.995030941 | **1.006980308** | 0/8 | 1.0041 / 0.72% | 1.0033 / 1.38% |
- **Valid short stops (`wfs_clear`):** `15` cells (max exact upper bound = `1.0066929069035719 < 1.0075`).

## 2.2 `2-b2p-vs-b0` — `B2p / B0` (`manifest_id=cca64ba595f604da`, `rc=0`)

- **Description:** PRIMARY `scripts/proto.py` replay: 4 scalar `encode.c` helpers ('p'; byte-equal, `-O0`)
- **Completion UTC:** `2027-01-01T02:46:18Z` | **Verified cells:** `16` initial + `0` retests (`15` valid short stops) | **Sanitized `sweep-clock-v2` rows:** `25` (`2-b2p-vs-b0/clocks.tsv`) | **Whitelist `SOURCE_DATE_EPOCH=1700000000` receipt:** `2-b2p-vs-b0/epoch-controller-receipt.txt`.
- **Note on controls & spreads:** `deciding_ctrl` and `deciding_spread` below report the deciding pass (retest when retested, first when not) for the worst cell of each corpus alongside the corpus first-pass summary (`first_ctrl`/`first_spread` from `report-final.txt`); every individual cell's own deciding and first-pass control/spread is in `all-cells-full-precision.tsv`.

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | Mean | Best (unrounded) | Worst (unrounded) | `q>1.01` | Worst-Cell Deciding Ctrl / Spread | First-Pass Corpus Ctrl / Spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 0.9970 (15r) | 1.0012 (15r) | 1.0014 (15r) | 1.0035 (15r) | 1.0030 (15r) | 1.0027 (13r) | 1.0000 (13r) | 1.0032 (15r) | **1.001492** | 0.996968304 | **1.003450234** | 0/8 | 0.9984 / 0.35% | 0.9995 / 1.56% |
| `shell` | 1.0019 (17r) | 1.0033 (17r) | 1.0034 (17r) | 1.0033 (17r) | 1.0012 (15r) | 1.0078 | 1.0010 (15r) | 0.9989 (15r) | **1.002595** | 0.998894223 | **1.007776825** | 0/8 | 1.0018 / 0.29% | 1.0021 / 1.75% |
- **Valid short stops (`wfs_clear`):** `15` cells (max exact upper bound = `1.0069662320658144 < 1.0075`).

## 2.3 `3-b3p-vs-b0` — `B3p / B0` (`manifest_id=7da7b13b3647b3c3`, `rc=0`)

- **Description:** PRIMARY `scripts/proto.py` replay: walk + 4 scalar `encode.c` helpers ('wp'; byte-equal, `-O0`)
- **Completion UTC:** `2027-01-01T02:47:27Z` | **Verified cells:** `16` initial + `0` retests (`16` valid short stops) | **Sanitized `sweep-clock-v2` rows:** `25` (`3-b3p-vs-b0/clocks.tsv`) | **Whitelist `SOURCE_DATE_EPOCH=1700000000` receipt:** `3-b3p-vs-b0/epoch-controller-receipt.txt`.
- **Note on controls & spreads:** `deciding_ctrl` and `deciding_spread` below report the deciding pass (retest when retested, first when not) for the worst cell of each corpus alongside the corpus first-pass summary (`first_ctrl`/`first_spread` from `report-final.txt`); every individual cell's own deciding and first-pass control/spread is in `all-cells-full-precision.tsv`.

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | Mean | Best (unrounded) | Worst (unrounded) | `q>1.01` | Worst-Cell Deciding Ctrl / Spread | First-Pass Corpus Ctrl / Spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1.0002 (15r) | 1.0033 (15r) | 1.0000 (15r) | 1.0008 (15r) | 1.0016 (15r) | 1.0020 (15r) | 1.0016 (15r) | 0.9983 (15r) | **1.000970** | 0.998285468 | **1.003295536** | 0/8 | 1.0006 / 0.35% | 1.0000 / 0.73% |
| `shell` | 1.0064 (23r) | 1.0019 (17r) | 1.0011 (17r) | 0.9999 (17r) | 1.0024 (17r) | 1.0037 (17r) | 0.9997 (15r) | 1.0000 (17r) | **1.001889** | 0.999656733 | **1.006438484** | 0/8 | 0.9991 / 0.65% | 1.0025 / 0.94% |
- **Valid short stops (`wfs_clear`):** `16` cells (max exact upper bound = `1.0071483137808395 < 1.0075`).

## 2.4 `4-b4-vs-b0` — `B4 / B0` (`manifest_id=1251cc75890da27a`, `rc=0`)

- **Description:** 64B SIMD-block position guard in `wf_lex_tile_core`, `wf_pp_read_body`, inner `wf_pp_expand_raw_to_tile` ('lp'; byte-equal, `-O0`)
- **Completion UTC:** `2027-01-01T02:48:37Z` | **Verified cells:** `16` initial + `0` retests (`16` valid short stops) | **Sanitized `sweep-clock-v2` rows:** `25` (`4-b4-vs-b0/clocks.tsv`) | **Whitelist `SOURCE_DATE_EPOCH=1700000000` receipt:** `4-b4-vs-b0/epoch-controller-receipt.txt`.
- **Note on controls & spreads:** `deciding_ctrl` and `deciding_spread` below report the deciding pass (retest when retested, first when not) for the worst cell of each corpus alongside the corpus first-pass summary (`first_ctrl`/`first_spread` from `report-final.txt`); every individual cell's own deciding and first-pass control/spread is in `all-cells-full-precision.tsv`.

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | Mean | Best (unrounded) | Worst (unrounded) | `q>1.01` | Worst-Cell Deciding Ctrl / Spread | First-Pass Corpus Ctrl / Spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 0.9984 (15r) | 0.9992 (15r) | 0.9988 (15r) | 0.9974 (15r) | 0.9973 (15r) | 1.0020 (15r) | 0.9945 (15r) | 0.9970 (15r) | **0.998086** | 0.994521061 | **1.001979171** | 0/8 | 1.0089 / 1.45% | 1.0008 / 1.45% |
| `shell` | 0.9996 (17r) | 1.0019 (17r) | 1.0011 (17r) | 0.9948 (17r) | 1.0002 (17r) | 1.0022 (17r) | 0.9950 (17r) | 0.9984 (17r) | **0.999153** | 0.994755203 | **1.002246086** | 0/8 | 1.0056 / 1.01% | 1.0020 / 1.01% |
- **Valid short stops (`wfs_clear`):** `16` cells (max exact upper bound = `1.0056934742282453 < 1.0075`).

## 2.5 `5-b2-vs-b0` — `B2 / B0` (`manifest_id=d634d856f860983b`, `rc=0`)

- **Description:** EXTENDED all-store-sites ('p+': adds `wf_em_raw` + 5 grouped/batch sites — 1 branch/batch, NOT per vector lane; byte-equal, `-O0`)
- **Completion UTC:** `2027-01-01T02:49:46Z` | **Verified cells:** `16` initial + `0` retests (`16` valid short stops) | **Sanitized `sweep-clock-v2` rows:** `25` (`5-b2-vs-b0/clocks.tsv`) | **Whitelist `SOURCE_DATE_EPOCH=1700000000` receipt:** `5-b2-vs-b0/epoch-controller-receipt.txt`.
- **Note on controls & spreads:** `deciding_ctrl` and `deciding_spread` below report the deciding pass (retest when retested, first when not) for the worst cell of each corpus alongside the corpus first-pass summary (`first_ctrl`/`first_spread` from `report-final.txt`); every individual cell's own deciding and first-pass control/spread is in `all-cells-full-precision.tsv`.

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | Mean | Best (unrounded) | Worst (unrounded) | `q>1.01` | Worst-Cell Deciding Ctrl / Spread | First-Pass Corpus Ctrl / Spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1.0033 (15r) | 1.0023 (15r) | 1.0023 (15r) | 0.9999 (15r) | 1.0004 (15r) | 0.9990 (15r) | 1.0004 (15r) | 0.9991 (15r) | **1.000824** | 0.998963475 | **1.003312224** | 0/8 | 1.0008 / 0.47% | 0.9995 / 1.76% |
| `shell` | 1.0055 (21r) | 1.0030 (17r) | 1.0005 (17r) | 1.0000 (17r) | 1.0050 (19r) | 1.0014 (17r) | 1.0005 (17r) | 0.9991 (17r) | **1.001869** | 0.999087736 | **1.005544163** | 0/8 | 1.0046 / 0.74% | 1.0022 / 1.47% |
- **Valid short stops (`wfs_clear`):** `16` cells (max exact upper bound = `1.0069508124694115 < 1.0075`).

## 2.6 `6-b3-vs-b0` — `B3 / B0` (`manifest_id=05dbbd5ee2078828`, `rc=0`)

- **Description:** EXTENDED walk + all-store-sites ('wp+': 1 branch/batch on grouped sites, NOT per vector lane; byte-equal, `-O0`)
- **Completion UTC:** `2027-01-01T02:51:30Z` | **Verified cells:** `16` initial + `0` retests (`14` valid short stops) | **Sanitized `sweep-clock-v2` rows:** `25` (`6-b3-vs-b0/clocks.tsv`) | **Whitelist `SOURCE_DATE_EPOCH=1700000000` receipt:** `6-b3-vs-b0/epoch-controller-receipt.txt`.
- **Note on controls & spreads:** `deciding_ctrl` and `deciding_spread` below report the deciding pass (retest when retested, first when not) for the worst cell of each corpus alongside the corpus first-pass summary (`first_ctrl`/`first_spread` from `report-final.txt`); every individual cell's own deciding and first-pass control/spread is in `all-cells-full-precision.tsv`.

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | Mean | Best (unrounded) | Worst (unrounded) | `q>1.01` | Worst-Cell Deciding Ctrl / Spread | First-Pass Corpus Ctrl / Spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1.0047 (19r) | 1.0047 (15r) | 0.9924 (15r) | 0.9997 (15r) | 1.0034 (15r) | 1.0035 (15r) | 0.9964 (15r) | 0.9997 (15r) | **1.000543** | 0.992417049 | **1.004697951** | 0/8 | 0.9970 / 0.48% | 0.9987 / 1.90% |
| `shell` | 1.0072 (23r) | 1.0004 (15r) | 1.0077 | 1.0024 (17r) | 1.0048 (19r) | 1.0077 | 1.0016 (17r) | 1.0037 (17r) | **1.004441** | 1.000445283 | **1.007685129** | 0/8 | 1.0042 / 0.75% | 1.0009 / 2.04% |
- **Valid short stops (`wfs_clear`):** `14` cells (max exact upper bound = `1.0074766030096678 < 1.0075`).

## 2.7 `7-d1v2-vs-d0-o0` — `D1v2 / D0 (-O0)` (`manifest_id=fa8cd707e1bfc043`, `rc=0`)

- **Description:** DIAGNOSTIC ONLY (`27,668 B > 24,576 B` RED): shared statement walk `093640471bf5` vs frozen `f52284f6477a` `buster-opt -O0` (real forced capture on both; strict `optimizer-10` vs `optimizer-shared-body-9`)
- **Completion UTC:** `2027-01-01T02:53:10Z` | **Verified cells:** `16` initial + `1` retests (`13` valid short stops) | **Sanitized `sweep-clock-v2` rows:** `26` (`7-d1v2-vs-d0-o0/clocks.tsv`) | **Whitelist `SOURCE_DATE_EPOCH=1700000000` receipt:** `7-d1v2-vs-d0-o0/epoch-controller-receipt.txt`.
- **Note on controls & spreads:** `deciding_ctrl` and `deciding_spread` below report the deciding pass (retest when retested, first when not) for the worst cell of each corpus alongside the corpus first-pass summary (`first_ctrl`/`first_spread` from `report-final.txt`); every individual cell's own deciding and first-pass control/spread is in `all-cells-full-precision.tsv`.

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | Mean | Best (unrounded) | Worst (unrounded) | `q>1.01` | Worst-Cell Deciding Ctrl / Spread | First-Pass Corpus Ctrl / Spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1.0034 (17r) | 0.9995 (15r) | 0.9901 (15r) | 1.0073 | 1.0048 (17r) | 1.0056 (19r) | 1.0052 (1st 1.0115) | 1.0011 (17r) | **1.002130** | 0.990111443 | **1.007339531** | 0/8 | 1.0001 / 0.10% | 1.0004 / 3.94% |
| `shell` | 1.0024 (17r) | 0.9993 (17r) | 1.0092 | 1.0054 (19r) | 1.0064 (23r) | 1.0071 (23r) | 1.0023 (19r) | 1.0027 (17r) | **1.004345** | 0.999340747 | **1.009234747** | 0/8 | 1.0002 / 0.31% | 1.0010 / 0.55% |
- **Valid short stops (`wfs_clear`):** `13` cells (max exact upper bound = `1.0074698274199569 < 1.0075`).

## 2.8 `8-d1v2-vs-d0-o2` — `D1v2 / D0 (-O2)` (`manifest_id=9a29cb0a2228646a`, `rc=0`)

- **Description:** DIAGNOSTIC ONLY (`27,668 B > 24,576 B` RED): shared statement walk `093640471bf5` vs frozen `f52284f6477a` `buster-opt -O2` (genuinely optimized; strict `optimizer-10` vs `optimizer-shared-body-9`)
- **Completion UTC:** `2027-01-01T02:55:59Z` | **Verified cells:** `16` initial + `0` retests (`16` valid short stops) | **Sanitized `sweep-clock-v2` rows:** `25` (`8-d1v2-vs-d0-o2/clocks.tsv`) | **Whitelist `SOURCE_DATE_EPOCH=1700000000` receipt:** `8-d1v2-vs-d0-o2/epoch-controller-receipt.txt`.
- **Note on controls & spreads:** `deciding_ctrl` and `deciding_spread` below report the deciding pass (retest when retested, first when not) for the worst cell of each corpus alongside the corpus first-pass summary (`first_ctrl`/`first_spread` from `report-final.txt`); every individual cell's own deciding and first-pass control/spread is in `all-cells-full-precision.tsv`.

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | Mean | Best (unrounded) | Worst (unrounded) | `q>1.01` | Worst-Cell Deciding Ctrl / Spread | First-Pass Corpus Ctrl / Spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1.0038 (15r) | 0.9977 (15r) | 1.0043 (15r) | 1.0058 (17r) | 0.9966 (15r) | 0.9999 (15r) | 1.0042 (15r) | 1.0060 (19r) | **1.002283** | 0.996562794 | **1.006047862** | 0/8 | 0.9993 / 0.39% | 0.9990 / 1.12% |
| `shell` | 1.0007 (15r) | 0.9997 (15r) | 1.0021 (15r) | 1.0019 (15r) | 1.0002 (15r) | 1.0016 (15r) | 1.0019 (15r) | 1.0018 (15r) | **1.001244** | 0.999720917 | **1.002091398** | 0/8 | 0.9975 / 0.43% | 0.9983 / 0.71% |
- **Valid short stops (`wfs_clear`):** `16` cells (max exact upper bound = `1.0071215730209460 < 1.0075`).


---

## 3. Pre-Send Preflight, Ancestry, Hot-Set & Epoch Provenance

| # | Key | Manifest ID | Native Base (`merge-base`) | Head Commit (Tree) | `wf_bench` | Hot Sets (`base / head`) | Pre-Send All-16-Pad Preflight | `SOURCE_DATE_EPOCH=1700000000` Chain |
|---|---|---|---|---|---|---|---|---|
| 1 | `1-b1-vs-b0` | `f09f541d6edb5e04` | `f52284f6477a` (`ee0e46f44f47`) | `fcd4c87d1baa` (`3ea215bb8d17`) | `wf_bench_trial_a` | default `buster-cc` (7/7) | `ALL_16_PADS_PREFLIGHT_PASS (16/16 pad x corpus exact byte-equal)` | `8` live PIDs incl. `--sweep time` / child |
| 2 | `2-b2p-vs-b0` | `cca64ba595f604da` | `f52284f6477a` (`ee0e46f44f47`) | `0ef4bf5bcfd0` (`b86a55be7ca1`) | `wf_bench_trial_a` | default `buster-cc` (7/7) | `ALL_16_PADS_PREFLIGHT_PASS (16/16 pad x corpus exact byte-equal)` | `8` live PIDs incl. `--sweep time` / child |
| 3 | `3-b3p-vs-b0` | `7da7b13b3647b3c3` | `f52284f6477a` (`ee0e46f44f47`) | `202d96185ef6` (`daca2a088240`) | `wf_bench_trial_a` | default `buster-cc` (7/7) | `ALL_16_PADS_PREFLIGHT_PASS (16/16 pad x corpus exact byte-equal)` | `8` live PIDs incl. `--sweep time` / child |
| 4 | `4-b4-vs-b0` | `1251cc75890da27a` | `f52284f6477a` (`ee0e46f44f47`) | `7f3a08ade1cc` (`4eb09292472e`) | `wf_bench_trial_a` | default `buster-cc` (7/7) | `ALL_16_PADS_PREFLIGHT_PASS (16/16 pad x corpus exact byte-equal)` | `8` live PIDs incl. `--sweep time` / child |
| 5 | `5-b2-vs-b0` | `d634d856f860983b` | `f52284f6477a` (`ee0e46f44f47`) | `040085b964e1` (`b93383a31596`) | `wf_bench_trial_a` | default `buster-cc` (7/7) | `ALL_16_PADS_PREFLIGHT_PASS (16/16 pad x corpus exact byte-equal)` | `7` live PIDs incl. `--sweep time` / child |
| 6 | `6-b3-vs-b0` | `05dbbd5ee2078828` | `f52284f6477a` (`ee0e46f44f47`) | `fd632c3af7f2` (`7108d889466b`) | `wf_bench_trial_a` | default `buster-cc` (7/7) | `ALL_16_PADS_PREFLIGHT_PASS (16/16 pad x corpus exact byte-equal)` | `8` live PIDs incl. `--sweep time` / child |
| 7 | `7-d1v2-vs-d0-o0` | `fa8cd707e1bfc043` | `f52284f6477a` (`ee0e46f44f47`) | `093640471bf5` (`95875abcd57f`) | `wf_bench_trial_d_v2` | `optimizer-10` / `optimizer-shared-body-9` | `ALL_16_PADS_PREFLIGHT_PASS (16/16 pad x corpus exact byte-equal)` | `8` live PIDs incl. `--sweep time` / child |
| 8 | `8-d1v2-vs-d0-o2` | `9a29cb0a2228646a` | `f52284f6477a` (`ee0e46f44f47`) | `093640471bf5` (`95875abcd57f`) | `wf_bench_trial_d_v2` | `optimizer-10` / `optimizer-shared-body-9` | `ALL_16_PADS_PREFLIGHT_PASS (16/16 pad x corpus exact byte-equal)` | `8` live PIDs incl. `--sweep time` / child |

- **All 8 sweeps used native ancestry directly over frozen `f52284f6477a5f5e152c898d10e7bf29f80410f1`** (`git merge-base == f52284f6477a`, full `build/dco audit` transcripts preserved inside each `<sweep>/build.log`).
- **Digest & binary identity distinction:** Pre-send `sweep_bd_helper.py build` hashed all 16 compiled binaries on disk against `manifest`, matched `base/p0` and `head/p0` bit-for-bit against `known-arms-registry.tsv` (whose pad-0 binaries were verified on `benchpress` against target-host headers and `SOURCE_DATE_EPOCH=1700000000` in `../counts-live/live-20270101T004243Z/preflight/benchpress-preflight-summary.txt`), and wrote `bins16-sha256.txt`. Offline `build_sweeps_bd_index.py` (via `../sweeps-a/build_sweeps_index.py`) binds all 16 64-hex digests in `bins16-sha256.txt` directly against `manifest` verbatim (validated by fault control `F3d`).
- **Side-specific 8-pad placement proofs (`<sweep>/build.log`):** Every build ran `wf_bench`'s strict `--check-placements` across all 8 pads (`p0..p3696`): Trial B (`1..6`) verified all 7 `buster-cc` direct hot symbols on both sides; Trial D (`7..8`) verified all 10 optimizer symbols (`optimizer-10`, incl. `wf_lower_function_body_base` + `wf_sink_walk_body`) on `D0` base and all 9 shared-body symbols (`optimizer-shared-body-9`, incl. `wf_lower_function_body_fast`) on `D1v2` head.
- **Pre-send all-16-pad object equality & `-O2` mode proofs (`<sweep>/preflight-all-pads.txt`):** Every sweep verified all 16 padded binaries (`base/p0..p3696` and `head/p0..p3696`) on `sqlite3` and `shell` at exact sweep flags (`-O0` for `1..7`; `-O2` for `8`) with `SOURCE_DATE_EPOCH=1700000000` BEFORE `--sweep send` (`16/16` byte-equal valid ELF objects, `rc=0`, `0B/0B` stdout/stderr). `7-d1v2-vs-d0-o0` preserves unmodified real forced capture on both `D0` and `D1v2`; `8-d1v2-vs-d0-o2` verified `wf_opt_fn: 0 f optimized` via `--opt-list` on both `base/p0` and `head/p0` and confirmed `-O2` object SHA-256s are strictly distinct from `-O0` on both `sqlite3` and `shell`.
- **Trial D hot-set gate status (unwaived FAIL — diagnostic only):** `D1v2` (`093640471bf5`) has real B1 hot total `27,668 B` (`+3,092 B` over `24,576 B`, raw failing logs in `../trial-d/logs/d1v2-wf-gates-unmodified.log`, `d1v2-wf-gates-strict.log`, `d1v2-wf-gates-diag.log`). Even though both `-O0` (`slowest 1.0092`) and `-O2` (`slowest 1.0060`) speed sweeps returned `rc=0`, Trial D is strictly **byte-equal, size-failed, diagnostic only** (never a full pass, never shippable).
- **Offline fault controls (`fault-controls-proof.txt`):** Reuses `../sweeps-a/test_sweeps_index_faults.py` (`F1a`, `F1b`, `F2`, `F3a`, `F3b`, `F3c`, `F3d`), proving boundary `1.01004` vs exact `1.010000000`, missing-retest refusal, predecessor-chain refusal, invalid short-stop refusal, wrong-manifest receipt refusal, and corrupted `bins16-sha256.txt` digest refusal.
- **Parameterized replay commands (equivalent replay after restoring archived `results/raw/*.raw` from `../ARCHIVED.tsv`):**
  ```sh
  python3 "<RECORD>/sweeps-a/test_sweeps_index_faults.py" --sweeps-dir "<RECORD>/sweeps-a" --out /tmp/faults-check.txt
  python3 "<RECORD>/sweeps-bd/build_sweeps_bd_index.py" --root "<RECORD>/sweeps-bd"
  ```
