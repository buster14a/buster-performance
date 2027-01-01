# Trial #7195 — Phase A Eight-Placement Sweeps (`sweeps-a/`)

> **STATUS:** Eight ordered Trial A comparisons on `benchpress` (AMD Ryzen 7 9700X, CPU 2, standard `.wf-turns` comparison line, CI first, `BUSTER_SWEEP_LOCK` unset, `SOURCE_DATE_EPOCH=1700000000`, `#7192` `order=alternating-sets`).
> **No PR speed qualification:** All eight comparisons are diagnostic research trials for `#7195` (not PR merge-queue speed evidence, even where `rc=0`).
> **Comparison #8 (`8-a1-vs-a6`) is DIAGNOSTIC ONLY (explicitly non-byte-equal real forced capture on frozen `f52284f6477a`, per David's 31 Dec 21:52 UTC ruling).**

## 1. Full-Precision Summary (`head / base`)

Every cell below was verified from raw `results/raw/*.raw` against the full `#7192` alternating-sets stream (`first`/`warmup`/`sample` slot/label/predecessor chain, `complete` receipt, `wfs_clear` early-stop bound, and unrounded `q > 1.01` retest policy) and cross-checked against shipped `wf_bench --sweep report` (`0` mismatches across `272` initial + `226` retest = **`498`** cells, `33` valid short stops). Exact values in `all-cells-full-precision.tsv` (15 decimal places, **computed before rounding**; full raw wall-ns integers preserved in archived `.raw` files) drive all counts, means, and extrema (preserving ties). Offline verification binds all 16 64-hex digests in `bins16-sha256.txt` against `manifest` verbatim (distinct from pre-send on-disk binary hashing and `p0` `known-arms-registry.tsv` verification performed by the build helper).

| # | Key (`head / base`) | Manifest ID | Corpora | Initial + Retest (Short) | Overall Mean | Best Cell (full precision) | Worst Cell Final (full precision) | `q > 1.01` (Final) | Computed / Shipped Gate | Qualification |
|---|---|---|---|---:|---:|---:|---:|---:|---|---|
| 1 | `1-a4r-vs-a6` (`A4R / A6`) | `09209ea28420b0fd` | 8 | 64 + 63 (0) | **1.016885** | 1.009262604954 (`musl1336@p0`) | **1.025575366047** (`ctest220@p1056`) | 63/64 | `rc=1` (`OVER` 1%; diagnostic only) | byte-equal (`OVER 1%`) |
| 2 | `2-a4-vs-a6` (`A4 / A6`) | `91c4f14681e8188a` | 8 | 64 + 64 (0) | **1.020917** | 1.010792181073 (`lua33@p0`) | **1.033258943334** (`ctest220@p1056`) | 64/64 | `rc=1` (`OVER` 1%; diagnostic only) | byte-equal (`OVER 1%`) |
| 3 | `3-a4r-vs-a6_committed` (`A4R / A6_committed`) | `141eb72550919b76` | 8 | 64 + 51 (1) | **1.013445** | 1.002768672150 (`musl1336@p0`) | **1.022384331200** (`lnk@p528`) | 48/64 | `rc=1` (`OVER` 1%; diagnostic only) | byte-equal (`OVER 1%`) |
| 4 | `4-a6-vs-a6_committed` (`A6 / A6_committed`) | `c49cecbfdd5e7826` | 2 | 16 + 0 (16) | **0.995612** | 0.990872352770 (`shell@p1056`) | **1.002005463047** (`sqlite3@p528`) | 0/16 | `rc=0` (`WITHIN` 1%; diagnostic only) | byte-equal (`WITHIN 1%`; NOT PR speed evidence) |
| 5 | `5-a5-vs-a6` (`A5 / A6`) | `6a61cb7f626cb7c3` | 2 | 16 + 0 (16) | **0.999217** | 0.996005043360 (`sqlite3@p2640`) | **1.002154696128** (`shell@p3168`) | 0/16 | `rc=0` (`WITHIN` 1%; diagnostic only) | byte-equal (`WITHIN 1%`; NOT PR speed evidence) |
| 6 | `6-a4r-vs-a5` (`A4R / A5`) | `3f81f06a03469cf8` | 2 | 16 + 16 (0) | **1.017228** | 1.009890568083 (`shell@p2112`) | **1.020046759685** (`sqlite3@p2112`) | 15/16 | `rc=1` (`OVER` 1%; diagnostic only) | byte-equal (`OVER 1%`) |
| 7 | `7-a2b-vs-a6` (`A2b / A6`) | `f91294286651a7cf` | 2 | 16 + 16 (0) | **1.032620** | 1.027284541079 (`sqlite3@p0`) | **1.041285122249** (`shell@p3168`) | 16/16 | `rc=1` (`OVER` 1%; diagnostic only) | byte-equal (`OVER 1%`) |
| 8 | `8-a1-vs-a6` (`A1 / A6`) | `80137a274c0a1f75` | 2 | 16 + 16 (0) | **1.117944** | 1.105812196932 (`shell@p2112`) | **1.132210653377** (`sqlite3@p528`) | 16/16 | `rc=1` (`OVER` 1%; diagnostic only) | **DIAGNOSTIC ONLY (non-byte-equal)** |

**`A4 / A6` minus `A4R / A6` corpus-mean differences (separate means vs worst; NOT claimed as pure entry cost):** span **`+0.074` pp (`raddbg`)** through **`+0.958` pp (`ctest220`)** (`sqlite3: +0.420 pp, shell: +0.416 pp, lua33: +0.188 pp, musl1336: +0.633 pp, ctest220: +0.958 pp, raddbg: +0.074 pp, radbin: +0.351 pp, lnk: +0.185 pp`).

---

## 2.1 `1-a4r-vs-a6` — `A4R / A6` (`manifest_id=09209ea28420b0fd`, `rc=1`)

- **Description:** cc-first in-process opt vs fresh cc (byte-equal, non-SPMD)
- **Completion UTC:** `2027-01-01T01:38:03Z` | **Verified cells:** `64` initial + `63` retests (`0` valid short stops) | **Sanitized `sweep-clock-v2` rows:** `206` (`1-a4r-vs-a6/clocks.tsv`) | **Whitelist `SOURCE_DATE_EPOCH=1700000000` receipt:** `1-a4r-vs-a6/epoch-controller-receipt.txt`.
- **Note on controls & spreads:** `deciding_ctrl` and `deciding_spread` below report the deciding pass (retest when retested, first when not) for the worst cell of each corpus alongside the corpus first-pass summary (`first_ctrl`/`first_spread` from `report-final.txt`); every individual cell's own deciding and first-pass control/spread is in `all-cells-full-precision.tsv`.

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | Mean | Best (unrounded) | Worst (unrounded) | `q>1.01` | Worst-Cell Deciding Ctrl / Spread | First-Pass Corpus Ctrl / Spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1.0142 (1st 1.0125) | 1.0176 (1st 1.0157) | 1.0220 (1st 1.0177) | 1.0184 (1st 1.0205) | 1.0170 (1st 1.0217) | 1.0184 (1st 1.0170) | 1.0218 (1st 1.0155) | 1.0185 (1st 1.0213) | **1.018479** | 1.014162481 | **1.022035869** | 8/8 | 0.9991 / 0.37% | 1.0001 / 1.22% |
| `shell` | 1.0118 (1st 1.0135) | 1.0170 (1st 1.0167) | 1.0177 (1st 1.0172) | 1.0163 (1st 1.0156) | 1.0128 (1st 1.0125) | 1.0159 (1st 1.0167) | 1.0181 (1st 1.0172) | 1.0149 (1st 1.0157) | **1.015572** | 1.011792404 | **1.018073429** | 8/8 | 1.0058 / 1.80% | 1.0015 / 0.80% |
| `lua33` | 1.0114 (1st 1.0122) | 1.0181 (1st 1.0163) | 1.0195 (1st 1.0173) | 1.0130 (1st 1.0140) | 1.0109 (1st 1.0143) | 1.0177 (1st 1.0174) | 1.0175 (1st 1.0163) | 1.0117 (1st 1.0112) | **1.014982** | 1.010939739 | **1.019489949** | 8/8 | 0.9998 / 0.50% | 1.0002 / 0.91% |
| `musl1336` | 1.0093 | 1.0141 (1st 1.0122) | 1.0148 (1st 1.0136) | 1.0104 (1st 1.0102) | 1.0114 (1st 1.0126) | 1.0125 (1st 1.0126) | 1.0138 (1st 1.0118) | 1.0173 (1st 1.0138) | **1.012940** | 1.009262605 | **1.017280611** | 7/8 | 1.0010 / 0.66% | 1.0009 / 0.81% |
| `ctest220` | 1.0174 (1st 1.0163) | 1.0222 (1st 1.0204) | 1.0256 (1st 1.0247) | 1.0215 (1st 1.0197) | 1.0181 (1st 1.0188) | 1.0182 (1st 1.0169) | 1.0237 (1st 1.0221) | 1.0184 (1st 1.0202) | **1.020632** | 1.017359780 | **1.025575366** | 8/8 | 1.0047 / 1.16% | 1.0078 / 2.11% |
| `raddbg` | 1.0145 (1st 1.0134) | 1.0176 (1st 1.0131) | 1.0176 (1st 1.0155) | 1.0151 (1st 1.0134) | 1.0157 (1st 1.0149) | 1.0149 (1st 1.0170) | 1.0161 (1st 1.0186) | 1.0141 (1st 1.0146) | **1.015703** | 1.014121730 | **1.017624693** | 8/8 | 1.0009 / 0.30% | 1.0011 / 1.35% |
| `radbin` | 1.0129 (1st 1.0164) | 1.0177 (1st 1.0188) | 1.0201 (1st 1.0194) | 1.0181 (1st 1.0178) | 1.0159 (1st 1.0150) | 1.0168 (1st 1.0154) | 1.0199 (1st 1.0177) | 1.0156 (1st 1.0108) | **1.017131** | 1.012942602 | **1.020070160** | 8/8 | 0.9991 / 0.47% | 1.0005 / 1.63% |
| `lnk` | 1.0169 (1st 1.0182) | 1.0233 (1st 1.0191) | 1.0226 (1st 1.0217) | 1.0181 (1st 1.0176) | 1.0189 (1st 1.0168) | 1.0207 (1st 1.0205) | 1.0222 (1st 1.0204) | 1.0145 (1st 1.0147) | **1.019643** | 1.014513375 | **1.023259411** | 8/8 | 0.9980 / 0.41% | 1.0005 / 1.04% |

## 2.2 `2-a4-vs-a6` — `A4 / A6` (`manifest_id=91c4f14681e8188a`, `rc=1`)

- **Description:** opt-first w/ cc front vs fresh cc (byte-equal, non-SPMD, #7190)
- **Completion UTC:** `2027-01-01T01:56:55Z` | **Verified cells:** `64` initial + `64` retests (`0` valid short stops) | **Sanitized `sweep-clock-v2` rows:** `214` (`2-a4-vs-a6/clocks.tsv`) | **Whitelist `SOURCE_DATE_EPOCH=1700000000` receipt:** `2-a4-vs-a6/epoch-controller-receipt.txt`.
- **Note on controls & spreads:** `deciding_ctrl` and `deciding_spread` below report the deciding pass (retest when retested, first when not) for the worst cell of each corpus alongside the corpus first-pass summary (`first_ctrl`/`first_spread` from `report-final.txt`); every individual cell's own deciding and first-pass control/spread is in `all-cells-full-precision.tsv`.

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | Mean | Best (unrounded) | Worst (unrounded) | `q>1.01` | Worst-Cell Deciding Ctrl / Spread | First-Pass Corpus Ctrl / Spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1.0185 (1st 1.0183) | 1.0242 (1st 1.0233) | 1.0219 (1st 1.0235) | 1.0203 (1st 1.0239) | 1.0237 (1st 1.0248) | 1.0220 (1st 1.0242) | 1.0233 (1st 1.0246) | 1.0274 (1st 1.0250) | **1.022680** | 1.018527482 | **1.027442680** | 8/8 | 0.9988 / 0.58% | 1.0012 / 1.02% |
| `shell` | 1.0156 (1st 1.0157) | 1.0200 (1st 1.0191) | 1.0205 (1st 1.0202) | 1.0205 (1st 1.0216) | 1.0188 (1st 1.0159) | 1.0203 (1st 1.0208) | 1.0219 (1st 1.0249) | 1.0203 (1st 1.0215) | **1.019736** | 1.015584713 | **1.021879932** | 8/8 | 1.0006 / 0.42% | 1.0026 / 1.83% |
| `lua33` | 1.0108 (1st 1.0129) | 1.0223 (1st 1.0199) | 1.0158 (1st 1.0195) | 1.0167 (1st 1.0166) | 1.0144 (1st 1.0154) | 1.0229 (1st 1.0230) | 1.0180 (1st 1.0150) | 1.0140 (1st 1.0122) | **1.016863** | 1.010792181 | **1.022886018** | 8/8 | 1.0001 / 0.74% | 1.0007 / 0.60% |
| `musl1336` | 1.0199 (1st 1.0204) | 1.0223 (1st 1.0222) | 1.0164 (1st 1.0184) | 1.0224 (1st 1.0201) | 1.0185 (1st 1.0197) | 1.0189 (1st 1.0212) | 1.0189 (1st 1.0186) | 1.0169 (1st 1.0195) | **1.019268** | 1.016449011 | **1.022448344** | 8/8 | 1.0011 / 0.55% | 0.9991 / 0.74% |
| `ctest220` | 1.0289 (1st 1.0273) | 1.0290 (1st 1.0284) | 1.0333 (1st 1.0293) | 1.0307 (1st 1.0304) | 1.0276 (1st 1.0279) | 1.0313 (1st 1.0309) | 1.0320 (1st 1.0283) | 1.0289 (1st 1.0298) | **1.030209** | 1.027582524 | **1.033258943** | 8/8 | 1.0077 / 1.29% | 1.0066 / 1.66% |
| `raddbg` | 1.0169 (1st 1.0174) | 1.0136 (1st 1.0149) | 1.0157 (1st 1.0186) | 1.0179 (1st 1.0155) | 1.0163 (1st 1.0168) | 1.0150 (1st 1.0161) | 1.0167 (1st 1.0176) | 1.0195 (1st 1.0176) | **1.016448** | 1.013601490 | **1.019478158** | 8/8 | 0.9985 / 0.50% | 1.0003 / 0.49% |
| `radbin` | 1.0195 (1st 1.0191) | 1.0208 (1st 1.0191) | 1.0206 (1st 1.0208) | 1.0212 (1st 1.0203) | 1.0189 (1st 1.0175) | 1.0200 (1st 1.0184) | 1.0242 (1st 1.0262) | 1.0199 (1st 1.0189) | **1.020641** | 1.018880041 | **1.024161350** | 8/8 | 0.9974 / 0.62% | 1.0014 / 0.87% |
| `lnk` | 1.0171 (1st 1.0224) | 1.0230 (1st 1.0246) | 1.0221 (1st 1.0228) | 1.0230 (1st 1.0250) | 1.0187 (1st 1.0202) | 1.0209 (1st 1.0244) | 1.0246 (1st 1.0241) | 1.0226 (1st 1.0224) | **1.021495** | 1.017081419 | **1.024641110** | 8/8 | 1.0008 / 0.62% | 1.0000 / 0.53% |

## 2.3 `3-a4r-vs-a6_committed` — `A4R / A6_committed` (`manifest_id=141eb72550919b76`, `rc=1`)

- **Description:** cc-first in-process opt vs frozen committed cc (native ancestry, byte-equal, non-SPMD)
- **Completion UTC:** `2027-01-01T02:15:49Z` | **Verified cells:** `64` initial + `51` retests (`1` valid short stops) | **Sanitized `sweep-clock-v2` rows:** `180` (`3-a4r-vs-a6_committed/clocks.tsv`) | **Whitelist `SOURCE_DATE_EPOCH=1700000000` receipt:** `3-a4r-vs-a6_committed/epoch-controller-receipt.txt`.
- **Note on controls & spreads:** `deciding_ctrl` and `deciding_spread` below report the deciding pass (retest when retested, first when not) for the worst cell of each corpus alongside the corpus first-pass summary (`first_ctrl`/`first_spread` from `report-final.txt`); every individual cell's own deciding and first-pass control/spread is in `all-cells-full-precision.tsv`.

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | Mean | Best (unrounded) | Worst (unrounded) | `q>1.01` | Worst-Cell Deciding Ctrl / Spread | First-Pass Corpus Ctrl / Spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1.0096 | 1.0148 (1st 1.0151) | 1.0134 (1st 1.0143) | 1.0165 (1st 1.0183) | 1.0138 (1st 1.0154) | 1.0178 (1st 1.0159) | 1.0149 (1st 1.0145) | 1.0116 (1st 1.0106) | **1.014042** | 1.009586162 | **1.017843511** | 7/8 | 0.9983 / 0.52% | 0.9998 / 1.24% |
| `shell` | 1.0114 (1st 1.0135) | 1.0126 (1st 1.0109) | 1.0095 (1st 1.0146) | 1.0113 (1st 1.0122) | 1.0100 | 1.0157 (1st 1.0133) | 1.0077 | 1.0088 | **1.010871** | 1.007668578 | **1.015713416** | 4/8 | 1.0023 / 0.52% | 1.0013 / 0.92% |
| `lua33` | 1.0090 | 1.0131 (1st 1.0156) | 1.0131 (1st 1.0134) | 1.0097 | 1.0091 (1st 1.0114) | 1.0104 (1st 1.0107) | 1.0138 (1st 1.0129) | 1.0073 | **1.010690** | 1.007308505 | **1.013758604** | 4/8 | 1.0009 / 0.75% | 1.0006 / 0.95% |
| `musl1336` | 1.0028 (15r) | 1.0077 | 1.0109 (1st 1.0101) | 1.0091 | 1.0111 (1st 1.0137) | 1.0110 (1st 1.0124) | 1.0079 | 1.0077 | **1.008527** | 1.002768672 | **1.011142333** | 3/8 | 0.9996 / 0.50% | 1.0007 / 0.83% |
| `ctest220` | 1.0155 (1st 1.0154) | 1.0154 (1st 1.0136) | 1.0178 (1st 1.0177) | 1.0165 (1st 1.0165) | 1.0190 (1st 1.0202) | 1.0150 (1st 1.0147) | 1.0159 (1st 1.0164) | 1.0175 (1st 1.0171) | **1.016586** | 1.014984492 | **1.019046203** | 8/8 | 1.0027 / 1.50% | 1.0064 / 1.77% |
| `raddbg` | 1.0100 (1st 1.0111) | 1.0162 (1st 1.0157) | 1.0144 (1st 1.0132) | 1.0140 (1st 1.0146) | 1.0167 (1st 1.0152) | 1.0155 (1st 1.0157) | 1.0132 (1st 1.0148) | 1.0086 | **1.013561** | 1.008600186 | **1.016666096** | 6/8 | 0.9994 / 0.33% | 1.0008 / 0.72% |
| `radbin` | 1.0157 (1st 1.0152) | 1.0177 (1st 1.0161) | 1.0194 (1st 1.0191) | 1.0147 (1st 1.0123) | 1.0176 (1st 1.0169) | 1.0149 (1st 1.0155) | 1.0163 (1st 1.0176) | 1.0115 (1st 1.0131) | **1.015983** | 1.011515345 | **1.019398004** | 8/8 | 1.0003 / 0.48% | 1.0008 / 0.85% |
| `lnk` | 1.0143 (1st 1.0133) | 1.0224 (1st 1.0226) | 1.0194 (1st 1.0202) | 1.0164 (1st 1.0176) | 1.0174 (1st 1.0134) | 1.0177 (1st 1.0183) | 1.0186 (1st 1.0150) | 1.0122 (1st 1.0121) | **1.017302** | 1.012150168 | **1.022384331** | 8/8 | 0.9964 / 0.62% | 1.0011 / 1.05% |

- **Unrounded `~1.0100` boundary cells:** `shell@p2112`: dec=1.009996466596479 (WITHIN), first=1.009996466596479; `raddbg@p0`: dec=1.009998913438161 (WITHIN), first=1.011123803571079
- **Valid short stops (`wfs_clear`):** `musl1336@p0`: 15r q=1.002768672149624 upper=1.0048159525877642

## 2.4 `4-a6-vs-a6_committed` — `A6 / A6_committed` (`manifest_id=c49cecbfdd5e7826`, `rc=0`)

- **Description:** fresh same-day layout vs committed layout (native ancestry, byte-equal)
- **Completion UTC:** `2027-01-01T02:17:37Z` | **Verified cells:** `16` initial + `0` retests (`16` valid short stops) | **Sanitized `sweep-clock-v2` rows:** `25` (`4-a6-vs-a6_committed/clocks.tsv`) | **Whitelist `SOURCE_DATE_EPOCH=1700000000` receipt:** `4-a6-vs-a6_committed/epoch-controller-receipt.txt`.
- **Note on controls & spreads:** `deciding_ctrl` and `deciding_spread` below report the deciding pass (retest when retested, first when not) for the worst cell of each corpus alongside the corpus first-pass summary (`first_ctrl`/`first_spread` from `report-final.txt`); every individual cell's own deciding and first-pass control/spread is in `all-cells-full-precision.tsv`.

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | Mean | Best (unrounded) | Worst (unrounded) | `q>1.01` | Worst-Cell Deciding Ctrl / Spread | First-Pass Corpus Ctrl / Spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 0.9949 (17r) | 1.0020 (13r) | 0.9945 (15r) | 0.9995 (15r) | 0.9936 (15r) | 0.9936 (15r) | 0.9909 (15r) | 0.9938 (15r) | **0.995367** | 0.990884642 | **1.002005463** | 0/8 | 1.0007 / 0.41% | 1.0010 / 1.37% |
| `shell` | 1.0002 (17r) | 0.9949 (15r) | 0.9909 (17r) | 0.9983 (15r) | 1.0013 (17r) | 0.9954 (15r) | 0.9917 (17r) | 0.9942 (15r) | **0.995856** | 0.990872353 | **1.001274034** | 0/8 | 1.0010 / 0.80% | 1.0023 / 0.98% |
- **Valid short stops (`wfs_clear`):** `16` cells (max exact upper bound = `1.0065824007414983 < 1.0075`).

## 2.5 `5-a5-vs-a6` — `A5 / A6` (`manifest_id=6a61cb7f626cb7c3`, `rc=0`)

- **Description:** optimizer struct fields only vs fresh cc (byte-equal)
- **Completion UTC:** `2027-01-01T02:19:21Z` | **Verified cells:** `16` initial + `0` retests (`16` valid short stops) | **Sanitized `sweep-clock-v2` rows:** `25` (`5-a5-vs-a6/clocks.tsv`) | **Whitelist `SOURCE_DATE_EPOCH=1700000000` receipt:** `5-a5-vs-a6/epoch-controller-receipt.txt`.
- **Note on controls & spreads:** `deciding_ctrl` and `deciding_spread` below report the deciding pass (retest when retested, first when not) for the worst cell of each corpus alongside the corpus first-pass summary (`first_ctrl`/`first_spread` from `report-final.txt`); every individual cell's own deciding and first-pass control/spread is in `all-cells-full-precision.tsv`.

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | Mean | Best (unrounded) | Worst (unrounded) | `q>1.01` | Worst-Cell Deciding Ctrl / Spread | First-Pass Corpus Ctrl / Spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1.0012 (17r) | 0.9983 (15r) | 1.0006 (15r) | 0.9985 (15r) | 0.9987 (15r) | 0.9960 (15r) | 1.0015 (15r) | 0.9997 (15r) | **0.999317** | 0.996005043 | **1.001497729** | 0/8 | 1.0000 / 0.76% | 1.0010 / 1.39% |
| `shell` | 0.9985 (17r) | 0.9969 (17r) | 0.9993 (17r) | 0.9979 (17r) | 1.0018 (17r) | 0.9964 (17r) | 1.0022 (17r) | 1.0001 (17r) | **0.999117** | 0.996365166 | **1.002154696** | 0/8 | 1.0015 / 0.28% | 1.0007 / 1.46% |
- **Valid short stops (`wfs_clear`):** `16` cells (max exact upper bound = `1.0051517480744239 < 1.0075`).

## 2.6 `6-a4r-vs-a5` — `A4R / A5` (`manifest_id=3f81f06a03469cf8`, `rc=1`)

- **Description:** cc-first in-process opt vs struct-fields-only (byte-equal, non-SPMD)
- **Completion UTC:** `2027-01-01T02:22:20Z` | **Verified cells:** `16` initial + `16` retests (`0` valid short stops) | **Sanitized `sweep-clock-v2` rows:** `48` (`6-a4r-vs-a5/clocks.tsv`) | **Whitelist `SOURCE_DATE_EPOCH=1700000000` receipt:** `6-a4r-vs-a5/epoch-controller-receipt.txt`.
- **Note on controls & spreads:** `deciding_ctrl` and `deciding_spread` below report the deciding pass (retest when retested, first when not) for the worst cell of each corpus alongside the corpus first-pass summary (`first_ctrl`/`first_spread` from `report-final.txt`); every individual cell's own deciding and first-pass control/spread is in `all-cells-full-precision.tsv`.

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | Mean | Best (unrounded) | Worst (unrounded) | `q>1.01` | Worst-Cell Deciding Ctrl / Spread | First-Pass Corpus Ctrl / Spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1.0114 (1st 1.0139) | 1.0175 (1st 1.0165) | 1.0192 (1st 1.0109) | 1.0200 (1st 1.0152) | 1.0200 (1st 1.0181) | 1.0166 (1st 1.0157) | 1.0188 (1st 1.0200) | 1.0169 (1st 1.0168) | **1.017554** | 1.011407503 | **1.020046760** | 8/8 | 0.9991 / 0.27% | 1.0012 / 3.94% |
| `shell` | 1.0155 (1st 1.0159) | 1.0177 (1st 1.0167) | 1.0199 (1st 1.0199) | 1.0182 (1st 1.0190) | 1.0099 (1st 1.0122) | 1.0162 (1st 1.0167) | 1.0194 (1st 1.0204) | 1.0184 (1st 1.0173) | **1.016902** | 1.009890568 | **1.019883252** | 7/8 | 1.0074 / 1.79% | 1.0025 / 0.84% |

- **Unrounded `~1.0100` boundary cells:** `shell@p2112`: dec=1.009890568082644 (WITHIN), first=1.012180263274055

## 2.7 `7-a2b-vs-a6` — `A2b / A6` (`manifest_id=f91294286651a7cf`, `rc=1`)

- **Description:** cc-flags/layout opt w/ capture off vs fresh cc (byte-equal, non-SPMD)
- **Completion UTC:** `2027-01-01T02:25:22Z` | **Verified cells:** `16` initial + `16` retests (`0` valid short stops) | **Sanitized `sweep-clock-v2` rows:** `48` (`7-a2b-vs-a6/clocks.tsv`) | **Whitelist `SOURCE_DATE_EPOCH=1700000000` receipt:** `7-a2b-vs-a6/epoch-controller-receipt.txt`.
- **Note on controls & spreads:** `deciding_ctrl` and `deciding_spread` below report the deciding pass (retest when retested, first when not) for the worst cell of each corpus alongside the corpus first-pass summary (`first_ctrl`/`first_spread` from `report-final.txt`); every individual cell's own deciding and first-pass control/spread is in `all-cells-full-precision.tsv`.

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | Mean | Best (unrounded) | Worst (unrounded) | `q>1.01` | Worst-Cell Deciding Ctrl / Spread | First-Pass Corpus Ctrl / Spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1.0273 (1st 1.0247) | 1.0290 (1st 1.0278) | 1.0277 (1st 1.0259) | 1.0315 (1st 1.0287) | 1.0315 (1st 1.0316) | 1.0298 (1st 1.0288) | 1.0306 (1st 1.0297) | 1.0289 (1st 1.0290) | **1.029529** | 1.027284541 | **1.031538854** | 8/8 | 0.9984 / 0.75% | 0.9987 / 1.31% |
| `shell` | 1.0334 (1st 1.0334) | 1.0372 (1st 1.0359) | 1.0386 (1st 1.0346) | 1.0319 (1st 1.0324) | 1.0332 (1st 1.0314) | 1.0362 (1st 1.0367) | 1.0413 (1st 1.0413) | 1.0338 (1st 1.0341) | **1.035711** | 1.031895458 | **1.041285122** | 8/8 | 1.0029 / 0.78% | 1.0035 / 1.37% |

## 2.8 `8-a1-vs-a6` — `A1 / A6` (`manifest_id=80137a274c0a1f75`, `rc=1`)

- **Description:** REAL unmodified forced-capture buster-opt -O0 (f52284f6477a) vs fresh cc (NON-BYTE-EQUAL DIAGNOSTIC ONLY)
- **Completion UTC:** `2027-01-01T02:28:40Z` | **Verified cells:** `16` initial + `16` retests (`0` valid short stops) | **Sanitized `sweep-clock-v2` rows:** `48` (`8-a1-vs-a6/clocks.tsv`) | **Whitelist `SOURCE_DATE_EPOCH=1700000000` receipt:** `8-a1-vs-a6/epoch-controller-receipt.txt`.
- **Note on controls & spreads:** `deciding_ctrl` and `deciding_spread` below report the deciding pass (retest when retested, first when not) for the worst cell of each corpus alongside the corpus first-pass summary (`first_ctrl`/`first_spread` from `report-final.txt`); every individual cell's own deciding and first-pass control/spread is in `all-cells-full-precision.tsv`.

| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | Mean | Best (unrounded) | Worst (unrounded) | `q>1.01` | Worst-Cell Deciding Ctrl / Spread | First-Pass Corpus Ctrl / Spread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1.1247 (1st 1.1267) | 1.1322 (1st 1.1314) | 1.1223 (1st 1.1235) | 1.1225 (1st 1.1166) | 1.1257 (1st 1.1256) | 1.1254 (1st 1.1249) | 1.1226 (1st 1.1233) | 1.1235 (1st 1.1259) | **1.124848** | 1.122274588 | **1.132210653** | 8/8 | 1.0021 / 0.60% | 1.0006 / 1.51% |
| `shell` | 1.1093 (1st 1.1102) | 1.1179 (1st 1.1189) | 1.1100 (1st 1.1111) | 1.1071 (1st 1.1034) | 1.1058 (1st 1.1038) | 1.1122 (1st 1.1141) | 1.1157 (1st 1.1163) | 1.1104 (1st 1.1096) | **1.111040** | 1.105812197 | **1.117915020** | 8/8 | 1.0038 / 0.79% | 1.0018 / 1.22% |

---

## 3. Verification, Provenance, Object Equivalence & Restoration

### 3.1 Object, Status, and Output Equivalence Proofs
- **Known BEFORE timing (preflight):** Pad-0 (`p0`) binaries of all 7 Trial A arms (`A6`, `A6_committed`, `A4R`, `A4`, `A5`, `A2b`, `A1`) were verified during Trial A preparation and Pad-0 PMU preflight/postflight (`counts-live`), and all `16` binary SHA-256s per sweep were recorded in each sweep's `manifest` and cross-checked against `p0` of `known-arms-registry.tsv` before `--sweep send`.
- **Checked AFTER timing (all-pad & target-host corroboration — NOT claimed as preflight):**
  - **All 56 deduplicated padded binaries covering all 128 sweep slots (`object-equivalence-all-pads.txt`):** Verified on `minipc` with `check_sweep_corpora.c` (compiled directly against frozen `src/buster/tools/dev/corpora.h`, matching `bench_corpora.c:wfb_corpora_side_command` argv order verbatim with trailing `-O0` and `SOURCE_DATE_EPOCH=1700000000`, checking `wf_corpora_check` input hashes, `rc=0`, regular non-empty ELF objects (`\x7fELF` magic), exact unit counts, aggregate object manifest SHA-256, `stdout=0B`, `stderr=0B`, plus 3 negative fault controls + 1 positive control). Sweeps `1–7` are **`100%` byte-equal across all pads and timed corpora** (`64/64`, `64/64`, `64/64`, `16/16`, `16/16`, `16/16`, `16/16`). Sweep `8` (`A1/A6`) differs on `16/16` cells as expected for real unmodified forced-capture `A1` (`+32 B` on `sqlite3.o` and `shell.o`) and is explicitly marked **DIAGNOSTIC ONLY (non-byte-equal)**.
  - **Target-host `benchpress` `p0` corroboration (`object-equivalence-benchpress-p0.txt`):** Single short `exclusive.sh` hold (`2027-01-01T02:36:24Z`) running `check_sweep_corpora` on the actual uploaded `p0` sweep binaries against the exact uploaded `neon-7195-sweep-09209ea28420b0fd/wavefront-inputs` and target-host machine headers (`85` `ctest220`, `136` `lua33`, `157` `sqlite3`, `161` `shell`, `346` `radbin`/`lnk`, `405` `raddbg`, and `0` system headers on `musl1336` via `-nostdinc`) at `SOURCE_DATE_EPOCH=1700000000` and `-O0`. All 4 eight-corpus arms (`A6`, `A4R`, `A4`, `A6_committed`) produced bit-for-bit identical object manifests across all 8 corpora (`sqlite3..lnk`), `A5` and `A2b` matched `A6` bit-for-bit on `sqlite3,shell`, and `A1` produced the exact expected distinct forced-capture objects (`+32 B` on `sqlite3.o`, `+16 B` on `shell.o`).

### 3.2 `SOURCE_DATE_EPOCH=1700000000` Transmission Proof
- Every sweep used the reviewed Trial A `wf_bench_trial_a` glue (`SHA-256: d8091db71a00da93607c36658aa93ccf81f8f2a838e15e2ce776bfb3dd8dd828`), which prefixes the remote controller launch with `SOURCE_DATE_EPOCH=1700000000 setsid nohup ./wf_bench ... run .` without altering timing, thresholds, or `#7192` scheduling.
- Whitelist-only `/proc/<pid>/environ` receipts (`<sweep>/epoch-controller-receipt.txt`, reading ONLY `SOURCE_DATE_EPOCH=...` for PIDs whose `/proc/<pid>/cwd` matches the active sweep directory; zero unrelated env or sessions captured; local `$HOME` prefix redacted on publication):
  - **Sweep 1 (`09209ea28420b0fd`):** captured on controller `./wf_bench --sweep --clocks run .`, `exclusive.sh`, and `flock 9` immediately after upload while waiting on the lock.
  - **Sweeps 2–8 (`91c4f14681e8188a` .. `80137a274c0a1f75`):** captured across the complete live process chain from `./wf_bench --sweep --clocks run .` -> `exclusive.sh` -> `--line serve` -> `--sweep <turn> hold` -> `--sweep time complete ...`, confirming `SOURCE_DATE_EPOCH=1700000000` reached `--sweep time`.

### 3.3 Exact Signed Sibling-Branch Restoration Recipe (`branch-ancestry-and-dco-receipt.txt`)
- All comparisons freeze upstream `buster` at `f52284f6477a5f5e152c898d10e7bf29f80410f1` (tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`).
- Sweeps `3` (`A4R / A6_committed`) and `4` (`A6 / A6_committed`) use **native ancestry** directly over `f52284f6477a` (`git merge-base == f52284f6477a`).
- Because `wfs_change_ex` computes `git merge-base` between `BUSTER_SWEEP_BASE` and `head`, sibling arms (`A6`, `A5`, `A4R`, `A4`, `A2b`, `A1`) cannot name each other directly as `BUSTER_SWEEP_BASE` without falling back to `f52284f6477a`. For Sweeps `1, 2, 5, 6, 7, 8`, we built isolated local signed child commits whose parent is the exact intended base and whose Git tree SHA matches the immutable head arm bit-for-bit (`EXACT_MATCH=1`, audited with `build/dco audit --base <base> --head <child>`):
  ```sh
  # Parameterized restoration in an isolated disposable clone of f52284f6477a with Trial A arm branches applied:
  #   sh .githooks/enable-sign-off.sh --maintainer-session
  #   git checkout -B "sweep-a/<name>" "<base_ref>"
  #   git diff --binary --full-index "<base_ref>" "<head_ref>" | git apply --index
  #   git commit -m "sweep-a/<name>: exact <HEAD_ARM> tree on <BASE_ARM> parent for #7195"
  #   test "$(git merge-base <base_ref> sweep-a/<name>)" = "$(git rev-parse <base_ref>^{commit})"
  #   test "$(git rev-parse sweep-a/<name>^{tree})" = "$(git rev-parse <head_ref>^{tree})"
  #   "$BUSTER_REPO/build/dco" audit --base "<base_ref>" --head "sweep-a/<name>"
  ```
- Every exact commit SHA, tree SHA, merge-base check, and `build/dco audit` transcript is preserved in `branch-ancestry-and-dco-receipt.txt`.

### 3.4 Offline Fault Controls (`test_sweeps_index_faults.py`, `fault-controls-proof.txt`)
- Replayable offline verification on synthetic throwaway directories (zero fake data in real evidence):
  - `F1a`: exact `101004000 / 100000000 = 1.01004` (prints `1.0100`) -> classified **OVER** (`rc=1`, retest required).
  - `F1b`: exact `101000000 / 100000000 = 1.010000000` (prints `1.0100`) -> classified **WITHIN** (`rc=0`, no retest).
  - `F2`: missing required retest raw while stale `report-final.txt` still claims pass -> **REFUSED**.
  - `F3a`: corrupted `#7192` alternating-sets predecessor chain -> **REFUSED**.
  - `F3b`: invalid short-stop round count failing `wfs_clear` bound -> **REFUSED**.
  - `F3c`: mismatched manifest identity in `complete` receipt -> **REFUSED**.
  - Real Sweep 3 anchor check: `p0-raddbg-again` `deciding_q=1.009998913438161` (`WITHIN`, prints `1.0100`); `p0-musl1336` `15r` valid short stop (`upper_bound=1.0048159525877642 < 1.0075`).

### 3.5 Parameterized Replay Commands
- **Re-verify all 498 raw cells after restoring archived `.raw` files from Git history (`ARCHIVED.tsv`):**
  ```sh
  # Equivalent replay (substitute <SWEEPS_A_DIR> with local path containing restored results/raw/*.raw):
  python3 "<SWEEPS_A_DIR>/test_sweeps_index_faults.py" --sweeps-dir "<SWEEPS_A_DIR>"
  python3 "<SWEEPS_A_DIR>/build_sweeps_index.py" --root "<SWEEPS_A_DIR>"
  ```
- **Re-compile & run all-pad object equivalence corroborator (requires frozen `f52284f6477a` `src/buster/tools/dev/` and pinned `wavefront-inputs`):**
  ```sh
  clang -O2 -I"<BUSTER_REPO>/src/buster/tools/dev" "<SWEEPS_A_DIR>/check_sweep_corpora.c" -o /tmp/check_sweep_corpora
  python3 "<SWEEPS_A_DIR>/verify_trial_a_objects.py" --sweeps-dir "<SWEEPS_A_DIR>" --checker /tmp/check_sweep_corpora --inputs "<WAVEFRONT_INPUTS>" --out /tmp/obj-corrob.txt --jobs 4
  ```
