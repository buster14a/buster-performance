
## fwd.wfir

functions 6, with an ALLOCA 6, with a private one 5; flow skipped (cap) in 0

### 1. ALLOCAs by tier

ALLOCAs 6 (dynamic 0, unused 0); private (strict rule) 5 = 83.33%; private if icmp did not escape 5 = 83.33%

| Tier / first escaping use | ALLOCAs | Share |
| --- | ---: | ---: |
| private | 5 | 83.33% |
| call argument | 1 | 16.67% |
| stored as a value | 0 | 0.00% |
| returned | 0 | 0.00% |
| ptrtoint | 0 | 0.00% |
| phi/select merge with another pointer | 0 | 0.00% |
| icmp operand | 0 | 0.00% |
| volatile/atomic access | 0 | 0.00% |
| used as an offset/size/value operand | 0 | 0.00% |
| other use | 0 | 0.00% |

private split: whole-object only (SSA-promotable) 0 (scalar 0, aggregate 0), addressed (pointer arithmetic, partial or block access) 5 = 83.33% of ALLOCAs

bytes: private 80 (addressed 80), escaping 16

| Size | Private | Escaping |
| --- | ---: | ---: |
| <=8 B | 0 | 0 |
| 9-16 B | 5 | 1 |
| 17-64 B | 0 | 0 |
| 65-256 B | 0 | 0 |
| 257 B-4 KiB | 0 | 0 |
| >4 KiB | 0 | 0 |

private objects per function: max 1 (a_call); functions over 64: 0, holding 0 private objects

addressed private objects per function: max 1 (a_call); functions over 64: 0, holding 0

### 2./4. Loads (count, share of all loads; loop-weighted 10^min(depth,4), share)

| Loads | Count | Share | Weighted | Share |
| --- | ---: | ---: | ---: | ---: |
| all loads (LOAD, AGG_LOAD) | 5 | 100.00% | 5 | 100.00% |
| from private objects | 4 | 80.00% | 4 | 80.00% |
|   of which at a constant offset | 4 | 80.00% | 4 | 80.00% |
|   of which from addressed objects | 4 | 80.00% | 4 | 80.00% |
|   of which from whole-object scalars (removed outright by mem2reg) | 0 | 0.00% | 0 | 0.00% |
| from escaping ALLOCAs | 1 | 20.00% | 1 | 20.00% |
| from other memory | 0 | 0.00% | 0 | 0.00% |
| private, forwarded by the plan as written (A) | 1 | 20.00% | 1 | 20.00% |
|   store in the same block | 1 | 20.00% | 1 | 20.00% |
| **private, forwarded only with the tier (B and not A)** | 3 | 60.00% | 3 | 60.00% |
|   store in the same block | 2 | 40.00% | 2 | 40.00% |
|     a call or opaque barrier between | 1 | 20.00% | 1 | 20.00% |
|     only a foreign store between | 1 | 20.00% | 1 | 20.00% |
|   **from addressed objects (the RENAME_MEMORY tier proper)** | 3 | 60.00% | 3 | 60.00% |
| addressed private, forwarded by the plan as written (A) | 1 | 20.00% | 1 | 20.00% |
| any load, forwarded by the plan as written (A) | 1 | 20.00% | 1 | 20.00% |
|   store in the same block | 1 | 20.00% | 1 | 20.00% |

### 3./4. Stores (share of all STORE/AGG_STORE rows)

| Stores | Count | Share | Weighted | Share |
| --- | ---: | ---: | ---: | ---: |
| all STORE/AGG_STORE | 7 | 100.00% | 7 | 100.00% |
| writes to private objects (incl. MEMSET/MEMCPY dst) | 5 | 71.43% | 5 | 71.43% |
|   never read afterwards | 1 | 14.29% | 1 | 14.29% |
|     object never read at all | 1 | 14.29% | 1 | 14.29% |
|     to addressed objects | 1 | 14.29% | 1 | 14.29% |

### Functions with the most loop-weighted tier-only forwarded loads

| Function | Tier-only loads | Weighted | Weighted share of the function's loads | Private objects |
| --- | ---: | ---: | ---: | ---: |
| `a_call` | 1 | 1 | 100.00% | 1 |
| `b_foreign` | 1 | 1 | 100.00% | 1 |
| `d_cross` | 1 | 1 | 100.00% | 1 |

## scope.wfir

functions 2, with an ALLOCA 1, with a private one 1; flow skipped (cap) in 0

### 1. ALLOCAs by tier

ALLOCAs 2 (dynamic 0, unused 0); private (strict rule) 1 = 50.00%; private if icmp did not escape 1 = 50.00%

| Tier / first escaping use | ALLOCAs | Share |
| --- | ---: | ---: |
| private | 1 | 50.00% |
| call argument | 1 | 50.00% |
| stored as a value | 0 | 0.00% |
| returned | 0 | 0.00% |
| ptrtoint | 0 | 0.00% |
| phi/select merge with another pointer | 0 | 0.00% |
| icmp operand | 0 | 0.00% |
| volatile/atomic access | 0 | 0.00% |
| used as an offset/size/value operand | 0 | 0.00% |
| other use | 0 | 0.00% |

private split: whole-object only (SSA-promotable) 1 (scalar 1, aggregate 0), addressed (pointer arithmetic, partial or block access) 0 = 0.00% of ALLOCAs

bytes: private 4 (addressed 0), escaping 4

| Size | Private | Escaping |
| --- | ---: | ---: |
| <=8 B | 1 | 1 |
| 9-16 B | 0 | 0 |
| 17-64 B | 0 | 0 |
| 65-256 B | 0 | 0 |
| 257 B-4 KiB | 0 | 0 |
| >4 KiB | 0 | 0 |

private objects per function: max 1 (f); functions over 64: 0, holding 0 private objects

addressed private objects per function: max 0 (); functions over 64: 0, holding 0

### 2./4. Loads (count, share of all loads; loop-weighted 10^min(depth,4), share)

| Loads | Count | Share | Weighted | Share |
| --- | ---: | ---: | ---: | ---: |
| all loads (LOAD, AGG_LOAD) | 3 | 100.00% | 12 | 100.00% |
| from private objects | 2 | 66.67% | 11 | 91.67% |
|   of which at a constant offset | 2 | 66.67% | 11 | 91.67% |
|   of which from addressed objects | 0 | 0.00% | 0 | 0.00% |
|   of which from whole-object scalars (removed outright by mem2reg) | 2 | 66.67% | 11 | 91.67% |
| from escaping ALLOCAs | 1 | 33.33% | 1 | 8.33% |
| from other memory | 0 | 0.00% | 0 | 0.00% |
| private, forwarded by the plan as written (A) | 0 | 0.00% | 0 | 0.00% |
|   store in the same block | 0 | 0.00% | 0 | 0.00% |
| **private, forwarded only with the tier (B and not A)** | 0 | 0.00% | 0 | 0.00% |
|   store in the same block | 0 | 0.00% | 0 | 0.00% |
|     a call or opaque barrier between | 0 | 0.00% | 0 | 0.00% |
|     only a foreign store between | 0 | 0.00% | 0 | 0.00% |
|   **from addressed objects (the RENAME_MEMORY tier proper)** | 0 | 0.00% | 0 | 0.00% |
| addressed private, forwarded by the plan as written (A) | 0 | 0.00% | 0 | 0.00% |
| any load, forwarded by the plan as written (A) | 0 | 0.00% | 0 | 0.00% |
|   store in the same block | 0 | 0.00% | 0 | 0.00% |

### 3./4. Stores (share of all STORE/AGG_STORE rows)

| Stores | Count | Share | Weighted | Share |
| --- | ---: | ---: | ---: | ---: |
| all STORE/AGG_STORE | 3 | 100.00% | 12 | 100.00% |
| writes to private objects (incl. MEMSET/MEMCPY dst) | 2 | 66.67% | 11 | 91.67% |
|   never read afterwards | 0 | 0.00% | 0 | 0.00% |
|     object never read at all | 0 | 0.00% | 0 | 0.00% |
|     to addressed objects | 0 | 0.00% | 0 | 0.00% |

### Functions with the most loop-weighted tier-only forwarded loads

| Function | Tier-only loads | Weighted | Weighted share of the function's loads | Private objects |
| --- | ---: | ---: | ---: | ---: |
