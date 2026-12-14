# Tier 1: a dispatch loop's handlers take its places (#3893), 2026-12-02

For [buster14a/buster#3893](https://github.com/buster14a/buster/issues/3893)'s remaining part, `sqlite3VdbeExec`'s edge
moves, after [#3915](https://github.com/buster14a/buster/pull/3915) brought its in-block spills and reloads below
#3824's base ([its record](../tier1-loop-rests-3893-2026-12-01/README.md)). Base is main `539c558f` (with #3915); the head
is branch `claude/zen-mccarthy-lrzok7`.

## 1. The change

A block that a multiway branch laid out after it enters, a dispatch loop's handler, no longer continues its layout
predecessor's ranges (another handler's tail): it takes the dispatch's places, as its siblings do. This is #3824's
`unmerge.patch` ([its record](../tier1-handler-unmerge-3824-2026-12-01/README.md)), unchanged but for its comment, with
its fixture. #3824 left it out for a +0.25% cycles reading over 32 paddings; #3894's four campaigns read it at −0.33 to
+0.09% ([its record](../tier1-icache-layout-3894-2026-12-01/README.md)).

## 2. Callgrind (cloud, `callgrind/`)

#1189's tags (`scripts/cloud/measure.sh`, the #3915 record's `patches/kinds.patch` and `kinds-stubs.patch` on main and on
the head), speedtest1 `--size 5` and Lua's five scripts. `callgrind/*/*.tsv.gz` are `gap.c`'s tag counts;
`callgrind/functions.txt` every function that changed; `callgrind/sqlite3VdbeExec.txt` its tags.

| `sqlite3VdbeExec` | #3824's base | main | head |
| --- | ---: | ---: | ---: |
| instructions | | 441.71 M | 430.97 M |
| edge moves (e+h+x) | 9.64 M | 11.13 M | 5.16 M |
| in-block spills and reloads (S+L) | 16.98 M | 13.74 M | 13.94 M |
| edge stores and reloads (T+t+U+u) | | 37.85 M | 32.80 M |

- speedtest1: 2,208.83 M to 2,198.04 M (−10.79 M, −0.49%). Only `sqlite3VdbeExec` and `testset_orm` change.
- Stores: `sqlite3VdbeExec` S +1.24 M, T +0.14 M, t −2.67 M (1.28 M fewer in all); `testset_orm` S +6 K, t −17 K (11 K fewer).
  Reloads: 3.56 M and 11 K fewer.
- Lua: `luaV_execute` −0.39 M in `strings.lua`, −6 K in `tables.lua`; the rest within 40 instructions.
- speedtest1's `--verify` hash and Lua's outputs match (`callgrind/*/st.verify`, `lua.cmp.txt`).

## 3. Run time on the 9700X (`9700x/`)

#3872's method (`scripts/9700x/`): speedtest1's objects built in the cloud by main's and the head's plain compilers
(`objects-*.sha256`, `scripts/cloud/objs.sh`'s flags), linked after 32 paddings of 528 bytes, each executable's
`--verify` hash checked, each run pinned to CPU 2 and counted by `perf stat`, the revisions alternated, 15 rounds. Three
campaigns, each its own fresh links of the same objects (#3894 found campaigns disagree by more than their intervals),
2,880 runs, none failed. 100 ln(head / base):

| | instructions | cycles, mean (95% interval) | slower at |
| --- | --- | --- | --- |
| campaign a | −0.47 at every padding | +0.13 (−0.10 to +0.36) | 20 of 32 |
| campaign b | −0.47 at every padding | −0.00 (−0.17 to +0.17) | 15 of 32 |
| campaign c | −0.47 at every padding | +0.13 (−0.05 to +0.31) | 18 of 32 |
| pooled, 96 cells (`pooled.txt`) | | +0.09 (−0.02 to +0.20) | 53 of 96 |

The same padding reads differently in different campaigns (10560: +1.07, −1.30, −0.07), so the cells' spread is the
executables' placement, not the change. #3894's record has why: speedtest1's hot code overfills the L1 instruction
cache, and the dispatch loop's line phase moves cycles by 0.5%.

## 4. Compile time on the 9700X

znver5 Release builds of main, the head and the head with `BUSTER_TIER1_UNMERGE_TOGGLE` (`patches/toggle.patch`:
`BUSTER_UNMERGE_OFF` lets a dispatch's handlers merge again in that executable), built in the cloud with CI's LLVM
23.1.4 and baked on the 9700X; `measure-compile` of sqlite3.c (21 runs) and lvm.c (41), `--tier1 --lanes 1`, pinned to
CPU 2, one hold (`scripts/9700x/compile.sh`). Medians, `9700x/compile/`:

| | user instructions | user cycles | wall |
| --- | --- | --- | --- |
| sqlite3.c, same executable, rule on against off | 6,666.5 M against 6,659.8 M (+0.10%) | 2,974.6 M against 2,971.5 M (+0.10%) | +0.05% |
| sqlite3.c, head against main | 6,665.8 M against 6,659.0 M (+0.10%) | 2,961.9 M against 2,960.3 M (+0.05%) | +0.19% |
| lvm.c, same executable, on against off | 291.4 M against 291.5 M (−0.03%) | 111.4 M against 111.9 M | −0.7% |
| lvm.c, head against main | 291.4 M against 291.4 M | 109.3 M against 109.5 M | −0.2% |

The rule itself only reads, for each block that would continue, its predecessors' successor counts; this run doesn't
break the 6.7 M down further.

`9700x/compile-broken-toggle/` is a first run whose toggle was wrong: with the variable set, the predecessor loop began at
predecessor 0 rather than not running, so it read every earlier block's predecessors (sqlite3.c +274 M instructions with
the variable set; `envcheck.txt` checks that no other variable does it). Its head and main rows are the same executables
as the run above.

## 5. Correctness

`test-tier1-cfg-source` and the emitted code's certificate don't reach this rule. The source adapter's sqlite3.c problems
have the same 501,877 intervals and 24,153 moves on main and the head (no multiway branch laid out after a block it enters), and
`--verify` leaves a function with a jump table uncertified (`verify/dispatch.c`, a switch in a loop compiled alone with
`--tier1 --verify --tier1-report`, reads `code_uncertified=1`): speedtest1's compile certifies 1,223 functions and
leaves 74 uncertified on both (`verify/`). What checks it: `test-tier1-cfg`'s fixture under
`tier1_cfg_verify`, speedtest1's `--verify` hash in the callgrind runs and in all 192 timed
executables, Lua's outputs and the c-testsuite subset.

On the head: `test-tier1-cfg` (0 failures, with the dispatch-unmerged fixture), `test-tier1-allocation`,
`test-tier1-pipeline --cross-check`, `test-tier1-emit`, `test-tier1-frame`, `test-tier1-frame-execution`,
`test-tier1-schedule`, `test-c-testsuite --cross-check` on the subset (220 of 220), `check-call-graph` (no cycles), and
`test-tier1-cfg-source` over sqlite3.c (2,542 allocations certified, the one-call and two-call orders agreeing in all
5,084 cases) and Lua's lvm.c, lstrlib.c, lparser.c and ltable.c (238 functions, none failing).

## Files

- `callgrind/`: tag counts of main and the head, the functions that changed, `sqlite3VdbeExec`'s tags.
- `verify/`: speedtest1's `--tier1 --verify --tier1-report` on main and the head.
- `9700x/campaign-{a,b,c}/`: each campaign's runs, checks, executables' hashes and analysis; `pooled.txt`; `compile/` and
  `compile-broken-toggle/`.
- `patches/toggle.patch`: the compile-time toggle, on the head.
- `scripts/cloud/`: callgrind runs and their analyses, the objects' flags; `scripts/9700x/`: the campaign (`chain.sh`,
  `setup.sh`, `link.sh`, `time.sh`, `round.sh`, `analyze.c`, `pooled.py`), `compile.sh`, `launch.c` and `envcheck.sh`.
