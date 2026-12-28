# buster-ld -r: near-linear section placement and merged-section lookup (buster#6599)

Measured on December 28, 2026:
- Operation-count scaling (`llvm-cov` source counters on `src/buster/linker/relink.c`, Clang 23.1.7, `BUSTER_HOST_ARCH=vector`) on `minipc` (AMD Ryzen 9 7940HS).
- Combined `#6685` + `#6599` comparison: base `98b7bbc9c` (PR `#6685`, `claude/quirky-sagan-txej0p`) vs head `174a58284` (PR `#6686`, `agy/6599-relink-scaling`, stacked on `#6685`).
- Earlier standalone pre-`#6685` comparison (`1c4e6c05d` vs `f2b11d95d`) is in commit `ba895782a`; its premature 9700X run (`agy-6599-linker-a8380adc12b0ad6f`) was canceled under the review-first rule. The single final 9700X `wf_bench --linker` qualification will be recorded here only after combined review clearance and `#6685` landing on `main`.

## Operation counts (`llvm-cov` on `src/buster/linker/relink.c`, head `174a58284` vs base `98b7bbc9c`)

### 1. Many input objects (`N` copies of `nop.o`)

| Inputs (`-r --lanes 1`) | Base `98b7bbc9c` slot-base adds (`relink.c:262+371`) | Base `98b7bbc9c` cand visits (`relink.c:137`) | Base `relink.c` total DA | Head `174a58284` total DA | Head `relink_find_merged` calls / probes / cmp | Head `relink_slot_base` O(1) lookups | Doubling factor (head DA) | Byte-identical vs `98b7bbc9c` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | :---: |
| `many-1024` | — | — | — | 403,148 | 2,048 / 2,047 / 2,046 | 3,072 | — | `cov == rel` |
| `many-2048` | — | — | — | 805,594 | 4,096 / 4,095 / 4,094 | 6,144 | 1.998× | `cov == rel` |
| `many-4096` | 16,773,120 | 16,381 | 68,330,145 | 1,610,472 | 8,192 / 8,191 / 8,190 | 12,288 | 1.999× | **MATCH** (42.4× less DA) |
| `many-8192` | 67,100,672 | 32,765 | 270,877,359 | 3,220,214 | 16,384 / 16,383 / 16,382 | 24,576 | 2.000× | **MATCH** (84.1× less DA) |
| `many-16384` | — | — | — | 6,439,684 | 32,768 / 32,767 / 32,766 | 49,152 | 2.000× | `cov == rel` |

### 2. Many distinct merged sections (1 object with `N` `-ffunction-sections` functions)

| Inputs (`-r --lanes 1`) | Base `98b7bbc9c` cand visits (`relink.c:137`) | Base `relink.c` total DA | Head `174a58284` total DA | Head `relink_find_merged` calls / probes / cmp / rehash | Head `relink_slot_base` O(1) lookups | Doubling factor (head DA) | Byte-identical vs `98b7bbc9c` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | :---: |
| `split-2048` | — | — | 986,875 | 2,052 / 2,054 / 0 / 4,064 | 3 | — | `cov == rel` |
| `split-4096` | — | — | 1,972,063 | 4,100 / 4,102 / 0 / 8,160 | 3 | 1.998× | `cov == rel` |
| `split-8192` | 33,583,110 | 204,375,974 | 3,942,418 | 8,196 / 8,203 / 0 / 16,352 | 3 | 1.999× | **MATCH** (51.8× less DA) |
| `split-16384` | 134,275,078 | 811,403,208 | 7,883,124 | 16,388 / 16,411 / 0 / 32,736 | 3 | 2.000× | **MATCH** (102.9× less DA) |
| `split-32768` | — | — | 15,764,435 | 32,772 / 32,828 / 0 / 65,504 | 3 | 2.000× | `cov == rel` |

### 3. SQLite 3.53.2 amalgamation (`-O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`)

| Workload | Base `98b7bbc9c` cand visits | Base `relink.c` total DA | Head `174a58284` total DA | Head `relink_find_merged` calls / probes / cmp / rehash | Byte-identical vs `98b7bbc9c` |
| --- | ---: | ---: | ---: | ---: | :---: |
| SQLite default sections | 66 | 1,209,888 | 1,210,440 | 12 / 11 / 0 / 0 | **MATCH** |
| SQLite `-ffunction-sections -fdata-sections` | 3,960,705 | 22,956,790 | 3,283,153 | 2,815 / 2,817 / 0 / 4,064 | **MATCH** (7.0× less DA) |

### 4. Multiple ended `.eh_frame` sections (mixed `@progbits`/`@unwind`, terminators + empty label splits)

Repeating 4-object cycles (`eh_term_pb`, `eh_live_uw`, `eh_lbl_pb`, `eh_term_uw`), ending 3 `.eh_frame` sections per cycle (2 by terminator, 1 by empty label):

| Inputs (`-r --lanes 1`) | Ended `.eh_frame` sections | Base `98b7bbc9c` cand visits | Base `98b7bbc9c` slot-base adds | Base `relink.c` total DA | Head `174a58284` total DA | Head calls / probes / retires / ret_probes / rehash | Doubling factor (head DA) | Byte-identical vs `98b7bbc9c` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | :---: |
| `eh-256` | 192 | 108,694 | 89,728 | 1,122,098 | 287,590 | 1,088 / 1,087 / 192 / 192 / 0 | — | **MATCH** |
| `eh-512` | 384 | 426,294 | 359,680 | 4,008,750 | 574,210 | 2,176 / 2,175 / 384 / 384 / 0 | 1.997× | **MATCH** |
| `eh-1024` | 768 | 1,688,182 | 1,440,256 | 15,078,154 | 1,147,422 | 4,352 / 4,351 / 768 / 768 / 0 | 1.998× | **MATCH** |
| `eh-2048` | 1,536 | 6,718,710 | 5,764,096 | 58,401,446 | 2,293,818 | 8,704 / 8,703 / 1,536 / 1,536 / 0 | 1.999× | **MATCH** (25.5× less DA) |

Notice `probes == calls - 1`, `ret_probes == retires`, and `rehash == 0`: every retired `.eh_frame` slot is reused in place without probe-chain growth or table churn.

### 5. Equal-name COMDAT group members + distinct sections (`N` `SHF_GROUP` `.relink_member` + `N` `.text.fn_i` + ungrouped `.relink_member`)

| Inputs (`-r --lanes 1`) | Base `98b7bbc9c` cand visits | Base `relink.c` total DA | Head `174a58284` total DA | Head calls / probes / cmp / rehash | Doubling factor (head DA) | Byte-identical vs `98b7bbc9c` |
| --- | ---: | ---: | ---: | ---: | ---: | :---: |
| `comdat-256` | 99,203 | 738,003 | 263,969 | 515 / 258 / 0 / 480 | — | **MATCH** |
| `comdat-512` | 395,011 | 2,514,159 | 527,536 | 1,027 / 519 / 0 / 992 | 1.998× | **MATCH** |
| `comdat-1024` | 1,576,451 | 9,190,571 | 1,054,456 | 2,051 / 1,031 / 0 / 2,016 | 1.999× | **MATCH** |
| `comdat-2048` | 6,298,627 | 34,247,879 | 2,108,258 | 4,099 / 2,057 / 0 / 4,064 | 1.999× | **MATCH** (16.2× less DA) |

`RELINK_MERGED_ALONE` and `SHT_GROUP` sections bypass probing (`2,057` probes for `4,099` calls at `N=2048`) and stay out of the bucket table, eliminating the quadratic scan over group members on subsequent non-group lookups while keeping byte-identical output.

**Scope note:** These `minipc` `llvm-cov` DA counts measure work reduction on the five workloads above, not 9700X wall-clock timing. `relink_index_rebuild` still scans `state->merged[]` (including retired and `RELINK_MERGED_ALONE` entries) when a bucket resize occurs; repeated same-key `.eh_frame` retirement above triggers 0 rebuilds, so these counts establish linear scaling for the five measured workloads rather than a general mixed-key adversarial retirement bound.
