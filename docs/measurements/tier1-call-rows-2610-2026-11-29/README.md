# Tier 1 call-save rows at joins (#2610), 2026-11-29

[buster#2610](https://github.com/buster14a/buster/issues/2610): parameters kept in their incoming caller-saved
registers past their definitions' blocks are saved at every call. This record measures
[buster#3766](https://github.com/buster14a/buster/pull/3766): what it lands, and the larger variant it measured and
left out.

## What lands

A Tier 1 CFG block used to start with no call-save rows unless its one predecessor came earlier in layout (#1270), so
at a join its first call stored again what every path into it had stored already. `tier1_emit_cfg_records` now starts
a join whose predecessors all come earlier with the owner each of them leaves in every row
(`tier1_emit_cfg_join_rows`), dropping the rows of the values the join defines. Branch head `9a6fb651d`, against main
`c1a22346`, which it merges.

## Cloud counts (callgrind)

Inputs: SQLite 3.53.2's frozen `sqlite3.c` (benchpress corpus `preprocessor-391e729af658`) with `speedtest1.c`
(`--size 5 --testset mix1`, #136's options), and Lua 5.4.8 with the `cc3387f` record's five scripts. Each compiler
builds them with `--tier1 --lanes 1 -fno-asynchronous-unwind-tables -march=x86-64 -c` (valgrind has no AVX-512) and
clang links them `-no-pie`. Each compiler carries #2553's measurement tags (`scripts/measurement-tags.patch`, from
`incoming-spill-homes-2553-2026-11-29`), built with `BUSTER_BUILD_DEFINES=-DBUSTER_TIER1_MEASURE_KINDS=1`; the tagged
main compiles `speedtest1.o` byte-identical to untagged main. #1189's `gap.c` (`tier1-gap-1189-2026-11-03`) joins
the tags and the captures; every capture has 0 unmatched instructions. Every build prints speedtest1's `--verify`
hash `1248168 a7fa3957...`, and every Lua script's output matches clang -O0's. Scripts: `scripts/build-progs.sh`,
`run-progs.sh`, `measure.sh`, `summ.py`. Captures and totals: `cloud/base2` (main) and `cloud/head7` (the change).

| Workload | main `c1a22346` | change | difference |
| --- | ---: | ---: | ---: |
| speedtest1 | 2,234,924,707 | 2,232,178,986 | −2,745,721 (−0.12%) |
| Lua tables | 876,853,183 | 876,247,314 | −605,869 |
| Lua arithmetic | 954,457,521 | 954,456,187 | −1,334 |
| Lua calls | 514,192,318 | 514,191,743 | −575 |
| Lua strings | 720,236,588 | 719,195,730 | −1,040,858 (−0.14%) |
| Lua closures | 1,062,938,147 | 1,060,811,593 | −2,126,554 (−0.20%) |

Every saved instruction is a call-save store (`C`). `function-deltas-main-final.tsv` lists each function that moved.
Two run more: `sqlite3GetToken` (+42) and `luaS_new` (+95). Their code is identical in both builds after addresses
are normalized; the difference is run-to-run path counts (the #2610 rows record saw the same in `sqlite3GetToken`).
`yy_reduce`'s C+R goes from 3,923,938 to 3,852,739; `sqlite3VdbeExec`'s from 8,657,389 to 8,517,542
(`main-c1a22346-vs-final.txt`).

`--verify` compiles of speedtest1's unity file, Lua's 33 units and `sqlite3.c` at `-march=native` pass, with objects
byte-identical to the plain compile's.

## 9700X

The `--tier1 --lanes 1 -c sqlite3.c` compile (`9700x/results6`, `scripts/run6.sh`: 12 alternating pairs, CPU 2,
`perf stat` user counters, under the 9700X lock) against main `c1a22346`: 7,000,859,000 user instructions against
7,004,270,662 (median, −0.049%: the records are shorter), and 3,041.7 M cycles against 3,049.9 M (−0.27%, within the
pairs' spread). The generated programs' runtime wasn't measured for this change alone. Its instruction savings are a
fifth of the variant's below, whose cycles didn't move.

## The variant left out: rows solved around loops

`tier1_emit_cfg_row_solution` solved the rows to a fixed point over every block before the records were written. A
block's effect is a lane mask and 16 owners: a call leaves the rows of the caller-saved registers whose fragments cover
its definition phase holding those fragments' values; a fixed registers' sequence or an asm body leaves its registers'
rows unknown. The records took each block's entry from the solution, checked every edge afterwards, and fell back to
the carry where one broke (never, on these inputs). Loops whose every way out of the header passes a call saving a
value got that save on their entering edges (`tier1_emit_cfg_rows_hoist`). The variant's code is in branch history
(`fd465105` to `be290ebf` on `claude/eager-bohr-7yxxs7`).

| Workload | main `c1a22346` | solution | difference |
| --- | ---: | ---: | ---: |
| speedtest1 | 2,234,924,707 | 2,221,887,379 | −13,037,328 (−0.58%) |
| Lua tables | 876,853,183 | 873,885,889 | −2,967,294 |
| Lua strings | 720,236,588 | 714,466,188 | −5,770,400 (−0.80%) |
| Lua closures | 1,062,938,147 | 1,059,184,328 | −3,753,819 |

No function ran more instructions. The solution alone (`variants/3c81242b-vs-solution-without-hoists.txt`) matched the
#2610 rows prototype (`rows-partition-20261126`) to 238 instructions on speedtest1. That prototype tracked parameters
alone, so only parameters gain.

**Runtime, 9700X** (`9700x/run1`, at `fd465105` against `3c81242b`): 5 alternating pairs at each of four text paddings,
CPU 2, `perf stat` user counters. The instruction deltas matched callgrind's exactly. Cycles didn't move beyond layout:

| Workload | median cycles, change/main | per padding 0, 16, 32, 48 |
| --- | ---: | --- |
| speedtest1 | 1.0009 | 1.0035, 0.9990, 0.9979, 1.0014 |
| Lua tables | 1.0014 | 1.0100, 0.9869, 0.9797, 1.0137 |
| Lua strings | 0.9809 | 1.0291, 0.9631, 0.9986, 0.9693 |
| Lua closures | 0.9879 | 0.9840, 1.0149, 0.9875, 0.9866 |
| Lua arithmetic, calls | 1.0070, 1.0142 | noise, their instructions barely change |

**Compile cost, 9700X** (`--tier1 --lanes 1 -c sqlite3.c`, 12 alternating pairs, CPU 2):

| Build | user instructions | cycles (median) |
| --- | ---: | ---: |
| first solver, `fd465105` vs `3c81242b` (`9700x/run1`) | +98.8 M (+1.39%) | +1.6% |
| worklist, cyclic CFGs only, `95b96eae` vs `c1a22346` (`results2`) | +67.2 M (+0.96%) | +1.0% |
| one sparse pass, `ef9aac67` (`results3`) | +44.8 M (+0.64%) | +0.75% |
| no interval lookups, `5142d66f` (`results4`) | +43.3 M (+0.62%) | +0.64% |
| the saves' positions, `be290ebf` (`results5`) | +25.8 M (+0.37%) | +0.47% |
| the same, the solution never called (`results5`, head6x) | −3.7 M (−0.05%) | −0.32% |

Over `sqlite3.c` the solution ran in 566 functions: 322 K intervals, 60 K blocks and 80 K worklist visits. A per-symbol
profile put 10.5 M in the worklist itself. Since speedtest1's cycles didn't move, 0.37% of the compile wasn't worth
it.

**Hoisting into every loop's entering edges** (`variants/solution-vs-hoists-into-every-loop.txt`): speedtest1
−3,348,985, Lua calls −1,906,535 and closures −5,000,087 more than the solution alone. It costs loops that often leave
before calling: tables +355,734, `walFindFrame` +258 K, `jsonTranslateTextToBlob` +320 K. Requiring a share of the
header's back edges to bring the value (`h1-4`, `h1-2`, `h1-1`: a quarter, half, all) didn't remove those
(`variants/solution-vs-hoists-every-back-edge.txt`), and strings got worse with `h1-1` (+0.98 M). Only the forced rule
(a saving call on every way out of the header, entering blocks with the header their one successor) was
regression-free: speedtest1 −1.15 M, closures −0.80 M.

**Deferred restores** (a call's loads carried across edges) weren't attempted. `scripts/wasted.py` on main's
speedtest1 finds at most 3.30 M of its 33.40 M general-register restores whose register is written, saved again or
dead before a read on the straight path.

## `yy_reduce`'s target

#2610 asks for `yy_reduce`'s C+R at 0.66 M or below. That figure was measured while `yy_find_reduce_action` was a call
at the switch's join, on every path; it has since been inlined.

- **Who crosses calls now:** `yy_reduce` runs 1,227,631 times, and 1,022,189 of those go through its switch. Its
  parameters live across calls only in the cases. By the jump table's targets and the executed saves, at most 38.7% of
  its calls save `rdi` (`yypParser`), 39.9% `rsi` (`yyruleno`) and 20.6% `r9` (`pParse`).
- **The per-path floor:** one store and one load per such path is about 0.95 M, 0.98 M and 0.51 M: 2.44 M in all.
- **A callee-saved home instead:** it costs a move at every entry, 1.23 M per parameter, before the cost of the
  registers it takes from the cases' values; all six are already pushed.
- **This change's effect:** its hottest case, `expr ::= VARIABLE`, stored about 7 rows per entry (726 K stores over
  103 K entries) over its two or three calls. The change takes away only the stores repeated at joins whose
  predecessors all saved; the loads after each call stay.
