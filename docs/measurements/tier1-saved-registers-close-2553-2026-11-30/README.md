# Tier 1: a caller's saved registers in its loops, withdrawn; #2553 against its baseline (buster#2553)

This record holds two measurements:

1. **A rule that was withdrawn** ([buster#3813](https://github.com/buster14a/buster/pull/3813), closed unmerged). It
   lets a function that calls give the callee-saved registers it already saves to the values spilled in its loops.
   It cut Lua's instructions by 0.15% but found no time on the 9700X, and it cost 15.2% more compile instructions on
   `sqlite3.c`.
2. **#2553's done-when, checked.** The issue's baseline, main `c5f0efb2`, against main `7764f117`, which holds every
   change for #2553 that merged. The comparison uses the tag counts and the 9700X at every code placement.

Files:

- `patches/`: the rule (`saved-rule.patch`, on `7764f117`) and the filter tried on it (`saved-filter.patch`);
- `callgrind/`: tag counts (`main`, `saved`), their comparisons and the baseline's check;
- `cloud/`: the filter's per-function outcomes;
- `9700x/`: three runs of #2553's method, and the compile time;
- `scripts/`: the scripts that made them.

## 1. The rule

### Cause

A function that calls gives the callee-saved registers to the values that live across its calls. Its other values
take only the caller-saved ones (`tier1_emit_cfg_problem`). Lua's `rehash` counts an array's live slots per
power-of-two slice in a loop whose temporaries evict its two outer values. It stores each at the loop's start and
reloads it on the back edge, over 1.18 M iterations of the five scripts. All the while `rbx`, `rbp` and `r12` to `r14`
are saved for its later calls and unused in the loop.

### Change (`patches/saved-rule.patch`)

`tier1_emit_cfg_saved` runs after #3479's leaf rule. Where a function that calls moves spilled values inside a loop
(`tier1_emit_cfg_looped_spills`), every general value may also take the callee-saved registers the function already
uses, and the problem is allocated again. The new allocation stands where all of these hold:

- it takes no other callee-saved register;
- it spills no more values, and moves fewer of them inside loops;
- the saves around calls it adds (`tier1_emit_cfg_call_saves`), with those around calls in loops counted twice, are
  fewer than the spilled values the loops no longer move.

Two looser forms lost:

- With no call-save test, `sqlite3Prepare` traded a parameter's spill for saves around each of its `memset` calls:
  +119 K instructions on speedtest1.
- With each save counted once, `sqlite3VdbeExec` traded three values its opcode loop moves for five saves around
  calls in it.

The branch's Tier 1 suites passed:

- `test-ir-optimize`, `test-tier1-cfg`, `test-tier1-emit`, `test-tier1-allocation`;
- `test-tier1-pipeline --cross-check`, `test-tier1-frame`, `test-tier1-frame-execution`, `test-tier1-schedule`;
- `test-tier1-cfg-source` and `test-c-testsuite --tier1` on the subset;
- the patterns driver, with its new `patterns_counted`. That test fails on main and with the rule switched off.

### Callgrind (`callgrind/main-saved.txt`)

Method: `scripts/cloud/measure.sh`, #1189's `gap.c` and tags (`scripts/cloud/kinds-main-7764f117.patch`, built with
`BUSTER_BUILD_DEFINES=-DBUSTER_TIER1_MEASURE_KINDS=1`), #2553's inputs and the flags
`--tier1 -fno-asynchronous-unwind-tables`. The rule's objects are the same bytes with and without the tags.

| | main `7764f117` | the rule |
| --- | ---: | ---: |
| speedtest1, all instructions | 2,226.24 M | 2,225.36 M |
| speedtest1, edge traffic (e+h+x+T+t+U+u) | 113.59 M | 113.08 M |
| speedtest1, spill stores and reloads (S+L) | 40.58 M | 40.38 M |
| Lua's five scripts, all instructions | 3,975.56 M | 3,968.86 M |
| Lua, edge traffic | 58.43 M | 55.67 M |
| Lua, spill stores and reloads | 42.22 M | 38.28 M |

- Saves around calls (C+R) are unchanged.
- **Lua:** `rehash` runs 5.90 M fewer instructions and `luaD_poscall` 0.80 M fewer, and no Lua function runs more.
- **speedtest1:** 31 functions run 0.89 M fewer instructions in all. Three run 2,805 more, 2,774 of them
  `resolveOrderGroupBy`'s edge moves.

The rule is tried for 227 of speedtest1's functions and taken by 62; for Lua, tried for 28 and taken by 5.

### Run time on the 9700X (`9700x/saved`)

#2553's method: Lua's objects linked in 33 orders and speedtest1 after 8 paddings, by `scripts/9700x/`. Those are
`baseline-main`'s; `saved` and `baseline-saved` ran the same scripts from workspaces of their own names
(`2553-claude-saves`, `2553-claude-close`). Every
executable's output was checked (`checks.txt`, 82 ok). The base is main `7764f117`'s objects, the head the rule's
(`objects-*.sha256`). There were 1,762 runs, none failed, and each run is pinned to CPU 2 and counted by `perf stat`.
The numbers are 100 ln(head / base):

| | instructions | cycles |
| --- | --- | --- |
| Lua, 33 orders | −0.15 at every order (−0.23 to −0.05) | +0.06, 95% interval −0.26 to +0.38; slower at 17 of 33 |
| speedtest1, 8 paddings | −0.04 at every padding | +0.02, 95% interval −0.51 to +0.55; slower at 4 of 8 |

### Compile time (`9700x/saved/compile`)

`measure-compile`, `--tier1 --lanes 1`, pinned to CPU 2, with `BUSTER_HOST_ARCH=vector` Release builds
(`BUSTER_DEBUG_INFO=0`, `compilers.sha256`). The head is measured against main's build:

| | main | the rule |
| --- | ---: | ---: |
| `sqlite3.c` (21 runs), user instructions | 6,628 M | 7,635 M (+15.2%) |
| `sqlite3.c`, user cycles | about 2,897 M | about 3,237 M (+11.7%) |
| `lvm.c` (41 runs), user instructions | 289.7 M | 320.0 M (+10.5%) |

`perf record` of the `sqlite3.c` compile (`9700x/saved/profile`) puts the extra work in the second allocation:

| function | main | the rule |
| --- | ---: | ---: |
| `tier1_cfg_prepare_path` | 5.61% | 8.51% |
| `tier1_cfg_finish` | 3.22% | 5.66% |
| `tier1_allocate_hinted` | 3.91% | 5.57% |

The functions it tries are the large ones: 39,524 blocks on speedtest1, the largest 3,591.

### The filter tried on it (`patches/saved-filter.patch`, `cloud/`)

The filter skips the second allocation unless some spilled value moved in a loop could keep a saved register there.
A value qualifies where one saved register is held by no fragment in any loop block that the value's fragments
overlap. It is O(1) per fragment, from prefix counts per register. `cloud/filter-*.dbg.gz` give each try's outcome
with the filter off:

| | speedtest1 | Lua |
| --- | --- | --- |
| tries kept that are accepted | 47 functions, 4,625 blocks | 5 functions, 143 blocks |
| tries kept that are rejected | 52 functions, 18,650 blocks | 3 functions, 163 blocks |
| tries skipped that are rejected | 113 functions, 14,574 blocks | 20 functions, 2,528 blocks |
| tries skipped that the rule takes | 15 functions, 1,675 blocks | none |

Lua's objects are the rule's. On speedtest1 the filter loses 0.18 M of the rule's 0.89 M, 0.16 M of it
`sqlite3LockAndPrepare`'s (`cloud/filter-lost-speedtest1.txt`). The tries it keeps are 59% of the blocks.

Even a perfect filter would re-allocate the 62 accepted functions, 16% of the tried blocks: roughly 2% more compile
work, for no measured cycles. #2610's carry was turned off by default for 0.44% more compile instructions and no
cycle gain. The rule is withdrawn: `rehash`'s and `luaD_poscall`'s spilled values stay.

## 2. #2553 against its baseline

### Tags (`callgrind/baseline-main.txt`)

The baseline's counts are #138's record's
([`callgrind/main/*-t1.tsv.gz`](../tier1-quality-138-2026-11-12/callgrind/main)); main's are `callgrind/main`. Both
use #1189's tags. Main's tell a live value's edge moves (h), moves through r11 (x), edge stores (t) and edge reloads
(u) apart from a phi's (e, T, U); the baseline's count them under e, T and U.

| | speedtest1, baseline | speedtest1, main | Lua, baseline | Lua, main |
| --- | ---: | ---: | ---: | ---: |
| edge moves (e+h+x) | 89.69 M | 31.22 M | 469.85 M | 33.43 M |
| edge stores (T+t) | 61.33 M | 30.53 M | 33.34 M | 5.54 M |
| edge reloads (U+u) | 76.33 M | 51.84 M | 52.52 M | 19.46 M |
| edge traffic, together | 227.35 M | 113.59 M | 555.71 M | 58.43 M |
| spill stores in blocks (S) | 23.77 M | 21.37 M | 32.92 M | 29.25 M |
| spill reloads in blocks (L) | 3.21 M | 19.20 M | 7.44 M | 12.96 M |
| all spill stores (T+t+S) | 85.10 M | 51.90 M | 66.25 M | 34.79 M |
| all spill reloads (U+u+L) | 79.54 M | 71.04 M | 59.96 M | 32.43 M |
| saves around calls (C+R) | 190.40 M | 89.74 M | 285.40 M | 152.25 M |
| all instructions | 3,078.71 M | 2,226.24 M | 5,577.02 M | 3,975.56 M |

Spill reloads in blocks rose because #2768 moved reloads from edges to the uses that read them. A range whose value is
in its slot waits there until its next use rather than taking a register at the block's start, so the reload that the
edges made is made at the use. All spill reloads together fell, as did all spill stores.

The per-function counts in `baseline-main.txt` also carry every inlining and lowering change since `c5f0efb2`. For
example, `memsys5Free` runs 16.0 M more untagged instructions there. Per function they don't compare like with like;
the program totals do.

The baseline's objects for the 9700X were built from `c5f0efb2` here, with the flags above. speedtest1 linked from them
runs 3,086.15 M instructions in its own code under callgrind (`callgrind/baseline-check`), 0.24% from the record's
3,078.71 M, whose executables its own scripts built.

### Run time on the 9700X (`9700x/baseline-main`)

#2553's method as above: the baseline's objects against main `7764f117`'s, 1,762 runs, none failed, 82 executables
checked. The numbers are 100 ln(main / baseline):

| | cycles, mean (95% interval) | cycles, range over placements | faster at | instructions |
| --- | --- | --- | --- | --- |
| Lua, 33 orders | −22.87 (−23.32 to −22.42) | −25.98 to −21.40 | 33 of 33 | −30.75 |
| speedtest1, 8 paddings | −26.88 (−27.71 to −26.04) | −28.32 to −25.67 | 8 of 8 | −32.25 |

Lua's scripts each fall at every order: `calls` −18.42, `tables` −20.42, `strings` −17.05, `arithmetic` −38.35 and
`closures` −21.52.

This is every change merged between the two revisions, #2553's and others', call saves, inlining and IR
optimizations among them. The tags above are the part this issue tracks. `9700x/baseline-saved` is the same run against
the withdrawn rule's objects: −22.50 and −27.58.
