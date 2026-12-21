
## sqlite3.wfir

functions 2544, with an ALLOCA 536, with a private one 39; flow skipped (cap) in 0

### 1. ALLOCAs by tier

ALLOCAs 1040 (dynamic 0, unused 0); private (strict rule) 82 = 7.88%; private if icmp did not escape 82 = 7.88%

| Tier / first escaping use | ALLOCAs | Share |
| --- | ---: | ---: |
| private | 82 | 7.88% |
| call argument | 897 | 86.25% |
| stored as a value | 18 | 1.73% |
| returned | 0 | 0.00% |
| ptrtoint | 0 | 0.00% |
| phi/select merge with another pointer | 19 | 1.83% |
| icmp operand | 0 | 0.00% |
| volatile/atomic access | 4 | 0.38% |
| used as an offset/size/value operand | 0 | 0.00% |
| other use | 20 | 1.92% |

private split: whole-object only (SSA-promotable) 50 (scalar 50, aggregate 0), addressed (pointer arithmetic, partial or block access) 32 = 3.08% of ALLOCAs

bytes: private 1517 (addressed 1195), escaping 39632

| Size | Private | Escaping |
| --- | ---: | ---: |
| <=8 B | 57 | 596 |
| 9-16 B | 7 | 41 |
| 17-64 B | 14 | 219 |
| 65-256 B | 3 | 81 |
| 257 B-4 KiB | 1 | 19 |
| >4 KiB | 0 | 2 |

private objects per function: max 14 (sqlite3Pragma); functions over 64: 0, holding 0 private objects

addressed private objects per function: max 6 (balance_nonroot); functions over 64: 0, holding 0

### 2./4. Loads (count, share of all loads; loop-weighted 10^min(depth,4), share)

| Loads | Count | Share | Weighted | Share |
| --- | ---: | ---: | ---: | ---: |
| all loads (LOAD, AGG_LOAD) | 26128 | 100.00% | 1115182 | 100.00% |
| from private objects | 398 | 1.52% | 81146 | 7.28% |
|   of which at a constant offset | 300 | 1.15% | 78105 | 7.00% |
|   of which from addressed objects | 195 | 0.75% | 4263 | 0.38% |
|   of which from whole-object scalars (removed outright by mem2reg) | 203 | 0.78% | 76883 | 6.89% |
| from escaping ALLOCAs | 2896 | 11.08% | 173122 | 15.52% |
| from other memory | 22834 | 87.39% | 860914 | 77.20% |
| private, forwarded by the plan as written (A) | 101 | 0.39% | 2261 | 0.20% |
|   store in the same block | 56 | 0.21% | 587 | 0.05% |
| **private, forwarded only with the tier (B and not A)** | 70 | 0.27% | 1807 | 0.16% |
|   store in the same block | 14 | 0.05% | 419 | 0.04% |
|     a call or opaque barrier between | 13 | 0.05% | 319 | 0.03% |
|     only a foreign store between | 1 | 0.00% | 100 | 0.01% |
|   **from addressed objects (the RENAME_MEMORY tier proper)** | 18 | 0.07% | 27 | 0.00% |
| addressed private, forwarded by the plan as written (A) | 38 | 0.15% | 38 | 0.00% |
| any load, forwarded by the plan as written (A) | 896 | 3.43% | 19679 | 1.76% |
|   store in the same block | 637 | 2.44% | 15181 | 1.36% |

### 3./4. Stores (share of all STORE/AGG_STORE rows)

| Stores | Count | Share | Weighted | Share |
| --- | ---: | ---: | ---: | ---: |
| all STORE/AGG_STORE | 8891 | 100.00% | 197000 | 100.00% |
| writes to private objects (incl. MEMSET/MEMCPY dst) | 255 | 2.87% | 14115 | 7.16% |
|   never read afterwards | 0 | 0.00% | 0 | 0.00% |
|     object never read at all | 0 | 0.00% | 0 | 0.00% |
|     to addressed objects | 0 | 0.00% | 0 | 0.00% |

### Functions with the most loop-weighted tier-only forwarded loads

| Function | Tier-only loads | Weighted | Weighted share of the function's loads | Private objects |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3VdbeExec` | 17 | 1700 | 0.62% | 12 |
| `exprAnalyze` | 11 | 20 | 3.94% | 7 |
| `yy_reduce` | 13 | 13 | 1.75% | 3 |
| `sqlite3Parser` | 3 | 12 | 26.09% | 1 |
| `sqlite3_db_status64` | 1 | 10 | 1.30% | 1 |
| `pagerWriteLargeSector` | 1 | 10 | 6.71% | 1 |
| `balance_nonroot` | 1 | 10 | 0.13% | 8 |
| `whereLoopAddVirtualOne` | 1 | 10 | 3.66% | 1 |
| `sqlite3BtreeSetPageSize` | 7 | 7 | 43.75% | 1 |
| `unixShmLock` | 5 | 5 | 15.62% | 1 |
| `lockBtree` | 3 | 3 | 6.12% | 1 |
| `walBeginShmUnreliable` | 2 | 2 | 2.44% | 1 |

## lvm.wfir

functions 32, with an ALLOCA 14, with a private one 6; flow skipped (cap) in 0

### 1. ALLOCAs by tier

ALLOCAs 153 (dynamic 0, unused 0); private (strict rule) 121 = 79.08%; private if icmp did not escape 121 = 79.08%

| Tier / first escaping use | ALLOCAs | Share |
| --- | ---: | ---: |
| private | 121 | 79.08% |
| call argument | 31 | 20.26% |
| stored as a value | 0 | 0.00% |
| returned | 0 | 0.00% |
| ptrtoint | 0 | 0.00% |
| phi/select merge with another pointer | 1 | 0.65% |
| icmp operand | 0 | 0.00% |
| volatile/atomic access | 0 | 0.00% |
| used as an offset/size/value operand | 0 | 0.00% |
| other use | 0 | 0.00% |

private split: whole-object only (SSA-promotable) 120 (scalar 120, aggregate 0), addressed (pointer arithmetic, partial or block access) 1 = 0.65% of ALLOCAs

bytes: private 1624 (addressed 664), escaping 320

| Size | Private | Escaping |
| --- | ---: | ---: |
| <=8 B | 120 | 27 |
| 9-16 B | 0 | 4 |
| 17-64 B | 0 | 1 |
| 65-256 B | 0 | 0 |
| 257 B-4 KiB | 1 | 0 |
| >4 KiB | 0 | 0 |

private objects per function: max 113 (luaV_execute); functions over 64: 1, holding 113 private objects

addressed private objects per function: max 1 (luaV_execute); functions over 64: 0, holding 0

### 2./4. Loads (count, share of all loads; loop-weighted 10^min(depth,4), share)

| Loads | Count | Share | Weighted | Share |
| --- | ---: | ---: | ---: | ---: |
| all loads (LOAD, AGG_LOAD) | 1432 | 100.00% | 1129654 | 100.00% |
| from private objects | 487 | 34.01% | 430039 | 38.07% |
|   of which at a constant offset | 409 | 28.56% | 352939 | 31.24% |
|   of which from addressed objects | 78 | 5.45% | 77100 | 6.83% |
|   of which from whole-object scalars (removed outright by mem2reg) | 409 | 28.56% | 352939 | 31.24% |
| from escaping ALLOCAs | 38 | 2.65% | 16022 | 1.42% |
| from other memory | 907 | 63.34% | 683593 | 60.51% |
| private, forwarded by the plan as written (A) | 131 | 9.15% | 105764 | 9.36% |
|   store in the same block | 54 | 3.77% | 39420 | 3.49% |
| **private, forwarded only with the tier (B and not A)** | 128 | 8.94% | 98975 | 8.76% |
|   store in the same block | 25 | 1.75% | 24001 | 2.12% |
|     a call or opaque barrier between | 2 | 0.14% | 2000 | 0.18% |
|     only a foreign store between | 23 | 1.61% | 22001 | 1.95% |
|   **from addressed objects (the RENAME_MEMORY tier proper)** | 0 | 0.00% | 0 | 0.00% |
| addressed private, forwarded by the plan as written (A) | 0 | 0.00% | 0 | 0.00% |
| any load, forwarded by the plan as written (A) | 131 | 9.15% | 105764 | 9.36% |
|   store in the same block | 54 | 3.77% | 39420 | 3.49% |

### 3./4. Stores (share of all STORE/AGG_STORE rows)

| Stores | Count | Share | Weighted | Share |
| --- | ---: | ---: | ---: | ---: |
| all STORE/AGG_STORE | 582 | 100.00% | 433014 | 100.00% |
| writes to private objects (incl. MEMSET/MEMCPY dst) | 287 | 49.31% | 197000 | 45.50% |
|   never read afterwards | 0 | 0.00% | 0 | 0.00% |
|     object never read at all | 0 | 0.00% | 0 | 0.00% |
|     to addressed objects | 0 | 0.00% | 0 | 0.00% |

### Functions with the most loop-weighted tier-only forwarded loads

| Function | Tier-only loads | Weighted | Weighted share of the function's loads | Private objects |
| --- | ---: | ---: | ---: | ---: |
| `luaV_execute` | 90 | 98100 | 8.70% | 113 |
| `luaV_concat` | 22 | 850 | 44.27% | 1 |
| `forprep` | 12 | 12 | 31.58% | 3 |
| `copy2buff` | 1 | 10 | 20.00% | 1 |
| `luaV_finishOp` | 2 | 2 | 6.45% | 2 |
| `floatforloop` | 1 | 1 | 12.50% | 1 |

## raddbg.wfir

functions 3359, with an ALLOCA 2103, with a private one 1855; flow skipped (cap) in 0

### 1. ALLOCAs by tier

ALLOCAs 13247 (dynamic 0, unused 0); private (strict rule) 9596 = 72.44%; private if icmp did not escape 9596 = 72.44%

| Tier / first escaping use | ALLOCAs | Share |
| --- | ---: | ---: |
| private | 9596 | 72.44% |
| call argument | 3475 | 26.23% |
| stored as a value | 85 | 0.64% |
| returned | 0 | 0.00% |
| ptrtoint | 0 | 0.00% |
| phi/select merge with another pointer | 49 | 0.37% |
| icmp operand | 0 | 0.00% |
| volatile/atomic access | 0 | 0.00% |
| used as an offset/size/value operand | 0 | 0.00% |
| other use | 42 | 0.32% |

private split: whole-object only (SSA-promotable) 4286 (scalar 2309, aggregate 1977), addressed (pointer arithmetic, partial or block access) 5310 = 40.08% of ALLOCAs

bytes: private 210995 (addressed 152613), escaping 360751

| Size | Private | Escaping |
| --- | ---: | ---: |
| <=8 B | 3210 | 1426 |
| 9-16 B | 4959 | 295 |
| 17-64 B | 1107 | 1263 |
| 65-256 B | 133 | 293 |
| 257 B-4 KiB | 187 | 365 |
| >4 KiB | 0 | 9 |

private objects per function: max 1515 (rd_frame); functions over 64: 12, holding 4106 private objects

addressed private objects per function: max 324 (rd_frame); functions over 64: 10, holding 1391

### 2./4. Loads (count, share of all loads; loop-weighted 10^min(depth,4), share)

| Loads | Count | Share | Weighted | Share |
| --- | ---: | ---: | ---: | ---: |
| all loads (LOAD, AGG_LOAD) | 119538 | 100.00% | 523946268 | 100.00% |
| from private objects | 28628 | 23.95% | 81918566 | 15.63% |
|   of which at a constant offset | 26904 | 22.51% | 80519412 | 15.37% |
|   of which from addressed objects | 17340 | 14.51% | 29225769 | 5.58% |
|   of which from whole-object scalars (removed outright by mem2reg) | 8426 | 7.05% | 49964078 | 9.54% |
| from escaping ALLOCAs | 7206 | 6.03% | 11240367 | 2.15% |
| from other memory | 83704 | 70.02% | 430787335 | 82.22% |
| private, forwarded by the plan as written (A) | 2266 | 1.90% | 7092367 | 1.35% |
|   store in the same block | 1936 | 1.62% | 5845258 | 1.12% |
| **private, forwarded only with the tier (B and not A)** | 7346 | 6.15% | 22987280 | 4.39% |
|   store in the same block | 2113 | 1.77% | 6986599 | 1.33% |
|     a call or opaque barrier between | 1576 | 1.32% | 4789540 | 0.91% |
|     only a foreign store between | 537 | 0.45% | 2197059 | 0.42% |
|   **from addressed objects (the RENAME_MEMORY tier proper)** | 2003 | 1.68% | 2072246 | 0.40% |
| addressed private, forwarded by the plan as written (A) | 488 | 0.41% | 633413 | 0.12% |
| any load, forwarded by the plan as written (A) | 2695 | 2.25% | 7295386 | 1.39% |
|   store in the same block | 2247 | 1.88% | 5981496 | 1.14% |

### 3./4. Stores (share of all STORE/AGG_STORE rows)

| Stores | Count | Share | Weighted | Share |
| --- | ---: | ---: | ---: | ---: |
| all STORE/AGG_STORE | 45287 | 100.00% | 143634023 | 100.00% |
| writes to private objects (incl. MEMSET/MEMCPY dst) | 18961 | 41.87% | 39700735 | 27.64% |
|   never read afterwards | 224 | 0.49% | 605276 | 0.42% |
|     object never read at all | 223 | 0.49% | 605275 | 0.42% |
|     to addressed objects | 41 | 0.09% | 33728 | 0.02% |

### Functions with the most loop-weighted tier-only forwarded loads

| Function | Tier-only loads | Weighted | Weighted share of the function's loads | Private objects |
| --- | ---: | ---: | ---: | ---: |
| `rd_frame` | 1536 | 12216795 | 5.61% | 1515 |
| `rdim_bake` | 716 | 3791516 | 17.45% | 649 |
| `d2r_convert` | 830 | 3379628 | 20.35% | 649 |
| `rd_window_frame` | 132 | 886425 | 1.26% | 286 |
| `rd_view_ui` | 90 | 806112 | 0.64% | 187 |
| `cv2r_convert` | 71 | 516131 | 4.83% | 149 |
| `rd_view_ui__memory` | 100 | 310375 | 4.17% | 140 |
| `rd_cell` | 139 | 282082 | 27.52% | 41 |
| `md5_process_bmi2` | 168 | 160044 | 21.74% | 4 |
| `rd_code_slice` | 42 | 146166 | 0.40% | 169 |
| `d_ctrl_thread__eval_scope_begin` | 9 | 90000 | 25.76% | 6 |
| `d_ctrl_thread__next_dmn_event` | 29 | 60320 | 2.93% | 41 |
