# The inliner's splice: one vector form for every callee (#3449)

Ryzen 7 9700X (`benchpress`), Release builds, every build and run under the shared lock, CPU 2. 2026-12-06.
[buster14a/buster#3449](https://github.com/buster14a/buster/issues/3449)'s item `ir_inline_splice_scalar`: the general
expansion (`ir_optimize_inline.c`, #2541) spliced a callee 16 nodes a vector only where its parameters were the first
nodes of its body and at most 16, and any other callee a node at a time. The pull request makes the vector splice take
every callee and deletes the node-at-a-time one.

## Outcome

Head is main `c968022b1` with the pull request's `ir_optimize_inline.c` ([`patches/final.patch`](patches/final.patch)).
TSC ticks of the splice alone (the timing patch below), head over main, medians of five rounds, all six inputs
together ([`g6-main-head.md`](g6-main-head.md); [`g5.md`](g5.md) is the same two builds in an earlier run):

| callee's nodes | expansions | parameters first, at most 16 (g6) | (g5) | parameters not first (g6) | (g5) | every expansion (g6) | (g5) |
|---|---:|---:|---:|---:|---:|---:|---:|
| under 16 | 3,696 | 1.002 | 1.006 | 0.451 | 0.449 | 0.934 | 0.937 |
| 16 to 31 | 3,371 | 0.995 | 1.003 | 0.326 | 0.328 | 0.881 | 0.887 |
| 32 to 63 | 6,358 | 0.990 | 1.003 | 0.259 | 0.257 | 0.773 | 0.780 |
| 64 to 127 | 7,683 | 0.976 | 0.987 | 0.228 | 0.229 | 0.698 | 0.703 |
| 128 to 511 | 2,905 | 0.972 | 0.987 | 0.215 | 0.217 | 0.548 | 0.556 |
| 512 and more | 192 | 0.966 | 0.982 | 0.197 | 0.199 | 0.241 | 0.246 |
| all | 24,205 | 0.982 | 0.990 | 0.220 | 0.221 | 0.599 | 0.603 |

- **By size, over every general expansion, the splice is faster in every bin**: 0.93 of main's ticks under 16 nodes to
  0.24 from 512 on, 0.60 over all.
- **The callees that went a node at a time** (2,321 of the 24,205 expansions, 19% of the rows) take 0.20 to 0.45 of
  the ticks: 34.4 ticks a row on main, 7.6 on head.
- **The callees the vector splice already took** are 1 to 3% faster from 32 nodes up and at parity under 32 (0.995 to
  1.006). That bin moves with the build as much: main's own splice, the same source in two builds (`base` `a6804c0c` and
  `main` `c968022b1`, which differ in the verifier, #4320), measured 0.967 to 0.989 of one another by bin
  ([`g6.md`](g6.md), column `main / base`).
- No corpus callee has more than 16 parameters that begin its body, so that route (a gather for the values past the
  first 16) is measured by no row here; `test-ir-inline`'s fixtures run it.
- **Objects**: `-c --tier1` and `-c --tier1 --tier1-passes=+all` of sqlite3.c, Lua 5.4.8 and musl give the same 1,371
  objects and the same diagnostics by main and by head ([`builds-and-objects.txt`](builds-and-objects.txt),
  [`objects.tar.xz`](objects.tar.xz)).

## Reach

`-c --tier1 --lanes 1`, default passes: 9,736 general expansions (sqlite3.c 7,663, Lua 1,297, musl 776). 917 of them
(9.4%, and 18% of the rows: 135,709 of 741,210) are of callees whose parameters don't begin the body: a constant or a
frame address ahead of a parameter. None has more than 16 leading parameters. With `--tier1-passes=+all` they are 1,404
of 14,469. The gate's tables give the counts by corpus and size.

## What was measured

[`scripts/ticks_patch.py`](scripts/ticks_patch.py) wraps the splice's call in `ir_inline_expand_general` with `rdtsc`
and adds the ticks and the callee's nodes to a cell by route (parameters first and at most 16; first and more;
not first) and size bin, in a file the `BUSTER_INLINE_TICKS` variable names. It is a throwaway patch on both sides of
each comparison. [`scripts/gate.sh`](scripts/gate.sh) compiles sqlite3.c, Lua's 34 units and musl's 1,336 with
`-c --tier1` and with `--tier1-passes=+all`, one lane, five rounds, the variants' order turned each round;
[`scripts/gate_table.py`](scripts/gate_table.py) prints the medians of the per-round ratios. `gN-raw.tar.xz` has each
run's cells.

## The variants

All on `base` = main `a6804c0c`, each a patch in [`patches/`](patches); ratios to `base`, all inputs, the route the
vector splice already took (the other route is 0.20 to 0.45 in every variant):

| variant | under 16 | 16–31 | 32–63 | 64–127 | 128–511 | 512+ | gate |
|---|---:|---:|---:|---:|---:|---:|---|
| i1: one loop; every batch computes its packing mask and stores at a running position | 0.993 | 1.033 | 1.073 | 1.087 | 1.083 | 1.084 | [g1](g1.md) |
| i2: two phases, packed batches before the last parameter and whole ones after; one batch body, inlined three times (packed, whole, whole with the gather) | 1.028 | 1.026 | 1.017 | 0.998 | 0.983 | 0.982 | [g2](g2.md) |
| i3: i2 with the blocks' offsets past the parameters 16 a vector and the entry's stored outright | 0.984 | 0.974 | 0.960 | 0.952 | 0.945 | 0.959 | [g3](g3.md) |
| i4: i3 with the packed and gather loops marked unlikely, so the whole-batch loop follows the setup | 0.969 | 0.956 | 0.951 | 0.956 | 0.956 | 0.954 | [g4](g4.md) |

- i1's cost was per batch: the packing mask's popcount, the stored mask built from it and the position carried from
  batch to batch, in a route that never packs.
- i3 against i2: i2's block loop called the parameter count once for the entry and then added the shift a block at a
  time.
- i4 against i3: under 64 nodes musl's expansions, a few hundred spread over 1,336 units, were 2 to 8% slower than
  `base` with i3 and 4 to 7% faster with i4 ([g4](g4.md), `musl-tier1` and `musl-all`).
- The pull request is i4 with the far gather through `ir_gather32` (two gathers where an index has its top bit set),
  which the verifier's change brought to main.

## Checks

- **The digest.** `test-ir-inline` folds every unit's result into a frozen digest. With the new fixtures, main's splice
  (the node-at-a-time one for most of them) and head's give the same digest, `0xfc3f2f8ef4680052`: the two write the
  same columns for every fixture.
- **Fixtures** (`ir_inline_test_general_wide`): callees of 16, 17 and 40 leading parameters; parameters spread through
  the body between steps that each read an earlier one (the last at node 17, past node 64, and nodes 16 to 32 alone);
  parameters in a second and a third block; calls of an external function and phis among them; 20 and 33 blocks past
  them; indices forwards and backwards.
- **Fault injection.** [`mutants/mutants.py`](mutants/mutants.py): 27 single faults in the splice, each built
  (Develop) and run through `test-ir-inline`. The run on the final splice ([`mutants/results.txt`](mutants/results.txt))
  left one alive, the sixteenth lane of the block offsets' vector, and stopped one only because it did not build
  (mutant 13, then "none taken out"). [`mutants/rerun.txt`](mutants/rerun.txt) has both killed: the first by the
  chained-block fixtures it led to, the second rewritten as `mutants.py` now has it. An earlier run, on i2, found three
  gaps that the fixtures above close: the flags column in a packed batch, two blocks among the parameters, and a
  rebuilt node before a later parameter.
- **Sanitizers and targets**: in the pull request's description.

## Files

| file | what |
|---|---|
| `g1.md` … `g6.md`, `g6-main-head.md` | the gates' tables; `g6.md` has `base`, `main`, i4 and head in one run |
| `gN-raw.tar.xz` | each gate's cells, statuses and times |
| `builds-and-objects.txt`, `objects.tar.xz` | the compilers' SHA-256, and every object's by main and by head |
| `patches/` | i1 to i4 on `a6804c0c`; `final.patch` on `c968022b1` |
| `scripts/` | the timing patch, builds (`mk.sh`), the gate, its table, the chains as run, `objects.sh` |
| `mutants/` | the faults, the runner and both result lists |
