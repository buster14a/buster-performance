# buster-ld -r: near-linear section placement and merged-section lookup (buster#6599)

Measured on December 28, 2026:
- Operation-count scaling (`llvm-cov` source counters on `src/buster/linker/relink.c`, Clang 23.1.7, `BUSTER_HOST_ARCH=vector`) on `minipc` (AMD Ryzen 9 7940HS).
- Base `1c4e6c05d` vs head `f2b11d95d` (`agy/6599-relink-scaling`).
- 9700X `wf_bench --linker` qualification: queued/running on `benchpress` (`buster-fast-bench/agy-6599-linker-a8380adc12b0ad6f`); results will be added here once complete.

## Operation counts (`llvm-cov` on `src/buster/linker/relink.c`)

### 1. Many input objects (`N` copies of `nop.o` vs 1 packed object)

| Inputs (`-r --lanes 1`) | Baseline slot-base adds (`relink.c:195 + 304`) | Baseline candidate visits (`relink.c:113`) | Head `relink.c` total DA hits | Head `relink_find_merged` calls / buckets / cand cmp | Head `relink_slot_base` O(1) lookups | Doubling factor (total DA) | Byte-identical |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | :---: |
| `many-1024` | — | — | 373,430 | 2,048 / 2,047 / 2,046 | 3,072 | — | yes (`count-ld == buster-ld`) |
| `many-2048` | — | — | 746,180 | 4,096 / 4,095 / 4,094 | 6,144 | 1.998× | yes (`count-ld == buster-ld`) |
| `many-4096` | 16,773,120 | 16,381 | 1,491,666 | 8,192 / 8,191 / 8,190 | 12,288 | 1.999× | yes (`count-ld == buster-ld`) |
| `many-8192` | 67,100,672 | 32,765 | 2,982,624 | 16,384 / 16,383 / 16,382 | 24,576 | 2.000× | yes (`== base == one.o`) |
| `many-16384` | — | — | 5,964,526 | 32,768 / 32,767 / 32,766 | 49,152 | 2.000× | yes (`count-ld == buster-ld`) |

### 2. Many distinct merged sections (1 object with `N` `-ffunction-sections` functions)

| Inputs (`-r --lanes 1`) | Baseline candidate visits (`relink.c:113`) | Head `relink.c` total DA hits | Head `relink_find_merged` calls / buckets / cand cmp / rehash | Head `relink_slot_base` O(1) lookups | Doubling factor (total DA) | Execution & bytes |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `split-2048` | — | 941,514 | 2,052 / 2,054 / 0 / 4,064 | 3 | — | `gcc` link + run exit 0 |
| `split-4096` | — | 1,881,587 | 4,100 / 4,102 / 0 / 8,160 | 3 | 1.998× | `gcc` link + run exit 0 |
| `split-8192` | 33,583,110 | 3,761,787 | 8,196 / 8,203 / 0 / 16,352 | 3 | 1.999× | `gcc` link + run exit 0 |
| `split-16384` | 134,275,078 | 7,522,266 | 16,388 / 16,411 / 0 / 32,736 | 3 | 2.000× | `== base split16k.o`, runs exit 0 |
| `split-32768` | — | 15,043,190 | 32,772 / 32,828 / 0 / 65,504 | 3 | 2.000× | `gcc` link + run exit 0 |

### 3. SQLite 3.53.2 amalgamation (`-O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`) and combined check

| Workload | Baseline candidate visits | Head `relink.c` total DA hits | Head `relink_find_merged` calls / buckets / cand cmp / rehash | Verification |
| --- | ---: | ---: | ---: | --- |
| SQLite default sections | 66 | 1,222,191 | 17 / 16 / 5 / 0 | Linked with `buster-ld`, `SELECT 6*7` = `42` |
| SQLite `-ffunction-sections -fdata-sections` | 3,960,705 | 3,263,637 | 2,820 / 2,822 / 5 / 4,064 | Linked with `buster-ld`, `SELECT 6*7` = `42` |
| Combined 512 objects × 16 sections (`--build-id=sha1`) | — | — | — | `buster-ld == count-ld`, `gcc` link + run exit 0 |
