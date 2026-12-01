# Tier 1: a loop's unread value and the value it was evicted for change places (#3893), 2026-12-01

For [buster14a/buster#3893](https://github.com/buster14a/buster/issues/3893), the in-handler spill placement that
[#3824](https://github.com/buster14a/buster/issues/3824) left in `sqlite3VdbeExec`. Base is main `33996a14`; the head is
branch `claude/zen-mccarthy-lrzok7`. The measurement builds carry #1189's tags (`patches/kinds.patch`, #3872's, and
`patches/kinds-stubs.patch`, stubs for the experiment bits that patch reads).

## 1. The two sites

`dump/sqlite3VdbeExec-main.dump.gz` is main's allocation, byte for byte #3872's head dump.

- **OP_Column's header loop** (blocks 754 to 769, 1.07 M iterations). Its seven values all cross calls elsewhere in the
  handler and take only the six callee-saved registers, which `aMem` and `pOp` share with them. The scan reaches the
  header first and keeps `aMem` and `pOp` there; block 768, which every iteration runs, evicts both for `aOffset` and
  `p2` (`S L S L`), and the back edge reloads them (`u u`).
- **The step counter at 41 handler entries.** In OP_Column (blocks 695 to 830) the restart loop's header, block 705,
  takes its places from the latch laid out before it, block 704 (the alternate-cursor restart), whose path, the cache
  miss, evicted the counter. Giving that header its dominator's places instead (variant bit 1) only moves the eviction into
  block 705: on the hit path `db`, `pC`, `p2`, `aOffset`, `pOp` and `aMem` already hold the six callee-saved registers.
  The OP_Next family (blocks 1977 to 2006) holds it in r15 because each handler continues its layout predecessor's
  ranges, which is #3894's question.

## 2. The change

`tier1_cfg_loop_swaps`, after each assignment: where it evicts a value v from register r in a block that dominates every
latch of a loop's header, and the same position reloads a value w into r, both defined outside the loop and v never
read in it, the two change places in the loop: in each of v's pieces in r in the loop's blocks, where w lies in its slot
throughout and may take r, w takes r and v its slot. The register holds one value at each position, as before. The
preparation keeps the dominator tree `tier1_cfg_anchors` reads or analyzes.

An assignment with no cut range, or a function with no loop, stops at once; the cut ranges are found sixteen intervals'
fragment counts at a time (AVX-512), and only the intervals a pair changed are rebuilt, the others copied whole. Every
object of speedtest1, sqlite3.c and Lua's library is the same, byte for byte, as the form that walked every fragment
(`scripts/cloud/objs.sh`, 34 objects).

## 3. Callgrind (cloud, `callgrind/`)

#1189's tags (`scripts/cloud/measure.sh`), speedtest1 `--size 5` and Lua's five scripts. `callgrind/*/sqlite3VdbeExec.ins.gz`
are per instruction (address, count, tag, text); `*/functions-*.txt` every function that changed.

| | main | head (swap) | second assignment (not shipped) |
| --- | ---: | ---: | ---: |
| speedtest1 | 2214.65 M | 2208.83 M (-5.82 M, -0.26%) | 2205.80 M (-8.84 M) |
| `sqlite3VdbeExec` | 444.96 M | 441.71 M | 440.62 M |
| its in-block spills and reloads (S+L) | 18.21 M | 13.74 M | 13.29 M |
| its edge moves (e+h+x) | 10.57 M | 11.13 M | 10.28 M |
| its edge stores and reloads (T+t+U+u) | 37.19 M | 37.85 M | 38.01 M |
| Lua, five scripts | | within 53 instructions | tables.lua -1.11 M |

- #3824's base (`7764f117`) had 9.64 M edge moves and 16.98 M in-block spills and reloads in `sqlite3VdbeExec`.
- Head: 29 of speedtest1's functions change: `balance_nonroot` -2.02 M, `vdbeSorterCompareInt` -0.20 M, `rtreeStepToLeaf`
  -0.18 M; `sqlite3Insert` +0.04 M is the largest rise. Spill stores rise only in `wherePathSolver` (+14 K; it runs 12 K
  fewer instructions).
- OP_Column's loop reloads only `p2` (its compare needs a register) and `zEndHdr` per iteration; at its entry `aOffset`
  moves into `aMem`'s register where main stored it, which is the edge moves' rise.
- speedtest1's `--verify` hash and Lua's outputs match (`callgrind/*/st.verify`, `lua.cmp.txt`). The tagged head's `.text`
  is the plain head's, byte for byte.

### Variants (`callgrind/variants.md`, `patches/experiments.patch`'s BUSTER_X3893 bits)

The second assignment (`m190`, which the branch first carried as `b1`) rested the loop's unread values in their slots,
gave the values the first assignment reloaded a register where the scan enters the loop, and stood where the marked
loops' transitions and back-edge moves fell. Its marked loops held 57% of sqlite3.c's intervals
(`9700x-second-assignment/second-assignments-sqlite3.txt`): see section 5. Each other variant and why it lost is in
`variants.md`.

## 4. Run time on the 9700X (`9700x/`)

#3872's method (`scripts/9700x/`): speedtest1's objects built in the cloud by main's and the head's plain compilers
(`objects-*.sha256`; main's is #3872's head object, byte for byte), linked after 32 paddings of 528 bytes, each
executable's `--verify` hash checked (`checks.txt`), each run pinned to CPU 2 and counted by `perf stat`, the revisions
alternated, 15 rounds, 960 runs, none failed. 100 ln(head / base), `analysis.txt`:

| | instructions | cycles, mean (95% interval) | task-clock | slower at |
| --- | --- | --- | --- | --- |
| head (swap) | -0.25 at every padding | +0.02 (-0.23 to +0.27) | +0.05 (-0.16 to +0.26) | 16 of 32 |
| second assignment (`9700x-second-assignment/`) | -0.38 at every padding | +0.00 (-0.22 to +0.23) | +0.01 (-0.19 to +0.21) | 20 of 32 |

`9700x-second-assignment/perf-stat.txt` (`scripts/9700x/perfcmp.sh`, three paddings, six runs each): cycles follow L1
instruction-cache misses, which move with the padding for either build (base 10.40 M to 12.59 M, the second assignment
10.81 M to 12.22 M), about 7 cycles each: 9.0 M cycles slower at padding 14784 with 1.8 M more misses, 10.8 M faster at
4752 with 1.4 M fewer. The stores and loads left out cost less than that layout noise.

## 5. Compile time on the 9700X

znver5 Release builds of main, the head and the head with `BUSTER_TIER1_LOOP_RESTS_TOGGLE` (`patches/toggle.patch`:
`BUSTER_LOOP_RESTS_OFF` turns the swaps off in that executable), built in the cloud with CI's LLVM 23.1.4 from main
`33996a14` and baked on the 9700X (`links.sha256`, `compilers.sha256`); `measure-compile` of sqlite3.c (21 runs) and lvm.c
(41), `--tier1 --lanes 1`, pinned to CPU 2, one hold (`scripts/9700x/compile.sh`). Medians, `9700x/compile/`:

| | user instructions | user cycles | wall |
| --- | --- | --- | --- |
| sqlite3.c, same executable, swaps on against off | 6,655.6 M against 6,649.2 M (+0.10%) | 2,911.5 M against 2,906.3 M (+0.18%) | +0.12% |
| sqlite3.c, head against main | 6,655.6 M against 6,648.4 M (+0.11%) | 2,903.4 M against 2,900.3 M (+0.11%) | +0.11% |
| lvm.c, same executable, on against off | 290.5 M against 290.4 M (+0.03%) | 106.8 M against 106.9 M | -0.6% |
| lvm.c, head against main | 290.5 M against 290.3 M (+0.07%) | 106.6 M against 106.6 M | -0.07% |

The same code differs by 8 M cycles between the head and the toggle build with the swaps on, so the cycles' 0.1% is
within the builds' layout. Peak memory is the same with the swaps on and off in one executable.

Earlier forms of the same swap, the same method:

- `compile-first/`: the first, which walked the dominator tree from each eviction: sqlite3.c +0.40% instructions in the
  same executable (6,675.8 M against 6,649.3 M), +0.41% cycles.
- `compile-second/`: the nearest loop memoized per block and each loop walked once, but every interval's fragments walked
  three times and all rebuilt on any change: +0.36% instructions (6,673.1 M against 6,649.2 M), +0.26% cycles.
  `compile-second/profile/` (`scripts/9700x/profile2.sh`, perf on instructions) put `tier1_cfg_loop_swaps` at 0.25% of
  the compile, half of it in the rebuild of every fragment and a third in the walks over them, which the final form
  removed.
- The second assignment (`9700x-second-assignment/compile/`, its toggle `patches/toggle-second-assignment.patch`):
  +4.1% instructions, +2.9% cycles.

## 6. Correctness

On the head rebased onto main `335a49fe`: `test-tier1-cfg` (0 failures; the loop-rests fixture and its control),
`test-tier1-allocation`, `test-tier1-pipeline --cross-check`, `test-tier1-emit`, `test-tier1-frame`,
`test-tier1-frame-execution`, `test-tier1-schedule`, `test-c-testsuite --cross-check` on the subset (220 of 220),
`check-call-graph` (no cycles), and `test-tier1-cfg-source` over sqlite3.c (2,544 functions, 2,542 allocations certified,
the one-call and two-call orders agreeing in all 5,084 cases) and Lua's lvm.c, lstrlib.c, lparser.c and ltable.c (238
functions, none failing). A first form keyed the reload it pairs with by position and register but not class, and paired
a vector eviction with a general reload: `test-tier1-cfg`'s checker refused two random cases ("an edge that doesn't bring
a live value"), which the class in the key fixed.

## Files

- `callgrind/main`, `callgrind/head`, `callgrind/second-assignment`: the tag counts (`gap.c`'s TSVs), per-instruction counts
  of `sqlite3VdbeExec`, the output checks, every function that changed; `variants.md`.
- `dump/`: the allocation dumps of `sqlite3VdbeExec` (`scripts/cloud/dump.sh`).
- `patches/`: the tag patch and its stubs, the experiments (BUSTER_X3893 bits, on the tag patch), the compile-time toggles
  of the swap and of the second assignment.
- `scripts/cloud/`: callgrind runs, dumps and their analyses; `scripts/9700x/`: the 9700X runs; `9700x/`,
  `9700x-second-assignment/`: their outputs, with each one's compile times and profiles.
