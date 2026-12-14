# Tier 1's pipeline by part and by function, and the typed streams' shape, on the 9700X (2026-12-07)

The record of [buster#4400](https://github.com/buster14a/buster/issues/4400), step 0 of
[buster#4336](https://github.com/buster14a/buster/issues/4336)'s Tier 1 redesign: its tables, reproduced on the 9700X by
the commands the step added (`--tier1-work`, `--tier1-function-work`, `measure-typed-streams`), where
[the design's own record](../tier1-sweeps-design-2026-12-06) had a desktop's counts and throwaway scripts.

- buster `3e280f5089d49776a1af0a5e7a15aa54f3e2441d` (PR #4405's head, on main `ed4b2de1c`), `./build.sh --config Release`
  with the 9700X's toolchain; the executable's SHA-256 is in [host.txt](host.txt).
- Host: `benchpress`, Ryzen 7 9700X, Linux 6.18.50. Every measurement was its own hold of the lock
  ([run.sh](run.sh)), pinned with `taskset -c 2`, one lane unless a line says eight.
- Inputs: the frozen `sqlite3.c` (SHA-256 `0a409f16…`, in host.txt) and Lua 5.4.8's 34 `src/*.c` with
  `-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX`.
- **The host was not quiet.** `exclusive.sh` listed other sessions' processes running outside the lock as most holds
  began ([busy.txt](busy.txt): `perf`, `objdump`, `git`, `sha256sum`). The instruction counts below repeat to five
  digits and are what this record is for. **Its wall times and cycles are not for citing**: `measure-compile`'s
  default compile reads 16.1 ms here, where the quiet record
  [tape-stream-handover-4191-2026-12-05](../tape-stream-handover-4191-2026-12-05) has 12.90 ms.

## 1. Whole compiles of `sqlite3.c`

`perf stat -e instructions:u,cycles:u`, three runs each ([counts.txt](counts.txt)):

| compile | user instructions | user cycles (busy host) |
| --- | ---: | ---: |
| the default (the tape path) | 164.57 M | 71.5 to 72.8 M |
| `--no-tape` (the full pipeline, Tier 0) | 1,233.4 M | 570 to 600 M |
| `--tier1 --tier1-passes=-inline` | 3,897.1 M | 1,930 to 2,092 M |
| `--tier1` | 6,771.5 M | 2,980 to 3,064 M |

`measure-compile --runs 11` ([measure-compile.txt](measure-compile.txt)) has the same instructions (164.4 M, 1,233.3 M,
6,771.3 M) and, on the busy host, 16.1 ms, 124.9 ms and 580.8 ms.

## 2. The pipeline by part (`--tier1 --tier1-work --lanes 1 -c sqlite3.c`)

User instructions of the compiling thread, by part of Tier 1's pipeline (three runs each, which agree to five digits:
[work-inline-1.txt](work-inline-1.txt) to 3, [work-noinline-1.txt](work-noinline-1.txt) to 3):

| part | `--tier1` | `--tier1-passes=-inline` |
| --- | ---: | ---: |
| `unit` (the inliner's unit stage) | 1.5 M | 0 |
| `summaries` (the inline summaries: lowering, expansion, passes) | 1,122.0 M | 0 |
| `lower` (admission, the lowering to the IR) | 72.1 M | 185.3 M |
| `expand` (the calls' expansion, SROA) | 102.3 M | 18.5 M |
| `passes` (promotion to the optimizer) | 765.0 M | 691.9 M |
| **front** | **2,062.9 M** | **895.7 M** |
| `select` (the selection plan) | 792.9 M | 368.3 M |
| `emit` (liveness, allocation, emission) | 2,565.6 M | 1,281.6 M |
| `publish` | 2.1 M | 3.0 M |
| **back** | **3,360.6 M** | **1,652.9 M** |
| **the pipeline** | **5,423.5 M** | **2,548.6 M** |
| the rest of the compile (section 1 less the pipeline) | 1,348.0 M | 1,348.5 M |

- The design's table had 5,205 M and 2,403 M for the pipeline, by a sampled profile grouped by symbol prefix: it left
  the pipeline's own `memset`, `memcpy` and `x86_validate` outside. The parts counted around each function are 4% and
  6% more.
- The rest of the compile is the same 1,348 M with and without the inlining: the front end, the checker, the lowering
  to the typed stream and the tail both tiers share. `--no-tape`'s whole compile is 1,233 M.
- At eight lanes ([work-inline-8-lanes.txt](work-inline-8-lanes.txt), still pinned to one CPU) the parts are the same
  to four digits: a summary's instructions are its function's whichever lane builds it.

## 3. By function (`--tier1-function-work`)

[function-work-inline.txt.xz](function-work-inline.txt.xz) and
[function-work-noinline.txt.xz](function-work-noinline.txt.xz): a line a function, 2,602 each.

| | `--tier1` | `--tier1-passes=-inline` |
| --- | ---: | ---: |
| functions with Tier 1's code; left without code by the inlining | 1,353; 1,249 | 2,602; 0 |
| their typed entries; optimized rows; records | 284,206; 723,703; 331,883 | 371,515; 351,175; 211,429 |
| the back half, an optimized row | 4,643 | 4,707 |
| the back half, a record | 10,124 | 7,817 |
| the back half of a function: 10th percentile, median, 90th | 66,595; 704,993; 4,820,986 | 41,050; 211,825; 1,127,066 |
| the functions of at most 16 records: how many, the back half a record | 246; 9,297 | 894; 8,687 |
| `sqlite3VdbeExec`: rows, records, front, back | 40,365; 16,913; 149.0 M; 320.7 M | 17,725; 8,373; 64.1 M; 132.7 M |

- **The back half costs 4,650 to 4,700 instructions for each optimized row it is given, with the inlining or
  without.** That is the denominator of #4336's gate C1 for the back half: a fifth is 930 a row.
- A function of 16 records or fewer pays as much a record as the unit's average: the cost is not the large
  functions'.
- Lua's 34 units ([function-work-lua.txt.xz](function-work-lua.txt.xz), a compile each): front 409.4 M (summaries
  371.4 M), back 574.2 M (select 138.5 M, emit 434.9 M), over 1,104 functions.

The figures of this table are sums and percentiles of the files' fields, by a few lines of Python not kept: `back`
summed over the lines with `tier=tier1`, divided by their `rows` and `records` summed.

## 4. The typed streams (`measure-typed-streams`)

[census-sqlite.txt](census-sqlite.txt), [census-lua.txt](census-lua.txt), and every function's line in
[census-sqlite-functions.txt.xz](census-sqlite-functions.txt.xz). The counts are the input's and do not depend on the
host; they are here because the commands now are the tree's.

| | `sqlite3.c` | Lua, 34 files |
| --- | ---: | ---: |
| functions; typed entries | 2,602; 371,515 | 1,104; 88,183 |
| blocks; with two predecessors or more | 35,939; 27.7% | 8,605; 27.1% |
| block starts with an empty stack | 34,560 | 7,942 |
| loop headers; functions with a loop | 1,551; 792 | 394; 245 |
| loops entered past their header from outside; in functions | 10; 5 | 84; 1 |
| promotable locals; with one definition | 16,026; 77.0% | 5,837; 88.3% |
| promotable locals stored in a loop's interval, per loop | 6,552 | 27,191 |
| calls; of a function **the same file** defines | 13,465; 94.0% | 4,611; **39.8%** |
| a `PTR_ADD` whose second operand is a constant | 87.9% of 32,341 | 82.8% of 6,580 |
| loads and stores through a pointer in a local | 81.9% of 33,412 | 80.7% of 7,173 |
| branches that test a comparison's truth value against zero; a value's | 66.5%; 31.4% | 59.4%; 32.1% |
| functions with no refused family; their entries | 2,502 (96.2%); 79.7% | 1,035 (93.8%); 70.9% |
| ... and with jump tables taken | 2,542 (97.7%); 89.4% | 1,079 (97.7%); 82.6% |

Where the definitions are the same, every count is the design record's scripts', to the digit (entries by kind,
locals, branch tests, addresses, calls, callee sizes). **Three of the design's figures change:**

- **Lua's calls of a function "the unit defines" are 39.8%, not 88.0%.** The script matched names across all 34 files;
  a unit-level inliner sees a file. `sqlite3.c`'s 94.0% stands, being one file.
- **`luaV_execute` has 84 loops entered past their header, not 2**, and Lua 394 loop headers, not 311: the scripts had
  no edges for `goto *`. `sqlite3.c` has 10 in 5 functions, not 8 in 4 (`sqlite3_str_vappendf`'s switch enters a loop).
- **Both interpreter loops are outside a slice of "scalar kinds alone".** `sqlite3VdbeExec` has atomic accesses and
  `luaV_execute` volatile ones and address-taken labels. The functions with no refused family are 96.2% of
  `sqlite3.c`'s with 79.7% of its entries, where the looser script counted 98.0% and 81.6%.

## What this record does not have

- A time or a cycle count to cite (the host was busy; section 1's source for those is the handover record).
- The `--tier1-sweeps` option, which arrives with step 1 (buster#4410).
