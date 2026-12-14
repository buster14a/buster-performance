# Value numbering with memory: run time over placements, the issue's policy, and a cheaper pass (#2826)

buster14a/buster#2826, main `3c81242b768e3f2a17ae180aee1c2600aff2b26b`, the Ryzen 7 9700X under the lock, Release
builds, CPU 2. Cloud-container work (callgrind instruction counts, the pass's phase split, the comparison mode) is
labelled as such and decides nothing about time.

## Run time: `+memory` gains on both programs, over eight placements

`scripts/progs-inner.sh` compiles speedtest1 (one unit, #136's flags) and Lua 5.4.8's 33 sources by each build into
objects and links each program at eight placements (an object of 0 to 112 bytes of `nop` before the code, #1435's
shifts). `scripts/time-inner.sh` runs `time-runs` over every build's eight placements (one warm-up round, then rounds
in a Williams order); Lua's scripts take 8 rounds in one hold, speedtest1 4 holds of 2 rounds. Every placement's
speedtest1 `--verify` hash and five script outputs matched `--tier1`'s (`9700x/run1/verify.txt`, `9700x/run4/verify.txt`).
User cycles, the medians of each build against `--tier1`'s in the same rounds (`9700x/run*/receipts/`):

| Build | speedtest1, 8 chunks | Lua's five scripts (sum of medians) | arithmetic.lua |
| --- | --- | ---: | ---: |
| `+memory` (run 1) | −0.56%, −0.88%, −0.79%, −0.52% | −1.47% | −4.98% (−6.29% to −3.69%) |
| `+memory` (run 4) | −0.69%, −0.77%, −1.15%, −0.88% | −1.63% | −4.89% (−6.30% to −3.78%) |
| q1: no forwarding from a load its one kept user folds (run 1) | −0.25%, −0.62%, −0.26%, −0.41% | −0.72% | +0.04% (−0.98% to +1.82%) |
| s64: a forwarded load's extensions take its source's (run 4) | −0.17%, −0.44%, −1.06%, −0.72% | −1.47% | −5.20% (−6.38% to −3.90%) |

`+memory` gains 0.78% of speedtest1's cycles on average and about 1.5% of Lua's; arithmetic.lua's 5% is there at every
placement. The other scripts move by placement as much as by the pass (strings.lua's −1.51% and +0.12%).

## Why the programs run more instructions, and what the issue's policy does about it

`container/callgrind-instructions.txt`: callgrind's instructions of each script and of speedtest1 (`scripts/count.sh`,
`scripts/table.sh`; closures.lua's count moves between runs, Lua hashing strings by address and time). `+memory` adds
5.9% to arithmetic.lua, 1.8% to Lua's five and 1.2% to speedtest1. `container/instruction-shapes.txt` (per-instruction
counts of `luaV_execute` and `sqlite3VdbeExec`, `scripts/cgparse.py`, `scripts/shapes.py`): in `luaV_execute` the whole
+56 M is 31.3 M `cmp byte [mem], imm` turned into `movzx` + `mov r, r` + `cmp r, imm`; no load is removed. A Lua tag
check (`ttisinteger(v1)`, then `ttisfloat(v1)` on the float path) reads one byte twice; forwarding the second read
leaves the first with two users, so Tier 1 no longer folds it into its comparison, and the zero extension of the loaded
byte becomes a copy. `tag.c`, `t1.s`, `mem.s` reproduce it in 15 lines. In `match` (lstrlib) the same happens to a
`char`'s `movsx`, and in `sqlite3VdbeExec` to the opcode's dispatch and the `Mem` flags' tests (+12 M copies against
−2.6 M loads).

q1 refuses to forward from a load whose one user that dead-code removal keeps would fold it (a comparison or arithmetic
in its block, or an extension: `movzx`/`movsx` is the load). It needs the kept users: the lowering repeats a branch's
comparison (`l_likely`), and the copies' `zext`/`sext` chains are dead. It restores `--tier1`'s instructions exactly on
arithmetic.lua and takes Lua's five to −0.15% and speedtest1 to −0.66% of `--tier1`'s instructions, but loses the run
time (the table above): forwarding the tag's second read is worth 5% of arithmetic.lua's cycles though it adds 6% of its
instructions. s64 makes a forwarded load's `zext`, `sext` and `trunc` the equal extension of its source that dominates
them, so the load folds into one `movzx` and the second check reads its register (`x64.s`): half the added
instructions go, and the cycles don't move. Neither is kept: the pass keeps its rules (`patches/experiment-1-policies.patch`,
`patches/experiment-4-sharing-timers.patch`, policy bits 1 and 64).

## Compile time: the cost is the pass's own work

`9700x/run2/`: `measure-compile --runs 5` of `--tier1 --lanes 1 -c` speedtest1's unit, twice. Policy 16 runs the pass and
applies none of its forwards: 3,352.2 M and 3,313.4 M user cycles against `--tier1`'s 3,250.1 M and 3,218.5 M (+3.1%,
+2.9%), the same as `+memory`'s 3,352.7 M and 3,321.0 M; its 7,524.7 M instructions against `+memory`'s 7,475.9 M say the
forwards save 49 M instructions downstream, which no cycle shows. `9700x/run3/`: the pass's function holds 1.41% of the
compile's instructions and 2.54% of its cycles. `9700x/run5/`: by perf, its functions take 1.63% of the cycles and 2.2%
of the branch misses, but only 0.72% of the L1 data misses.

The pass's phases by the TSC (`9700x/run6/rep-*.txt`, `patches/experiment-7-lean.patch`, policy 32 the old pass and
1056 the restructure, then still with the overlaps' sort) over the same compile's 2,714 calls (1.05 M IR instructions,
107 K blocks, 122 K events, 100 K accesses): the old phases total 55.4 M ticks, of which classification, derivation,
escapes, events and the blocks' first events take 19.0 M; the restructure's scan and slots' walk take 3.3 M of its 39.4 M.
The guide's "SIMD: what pays" has the table. The reports of policies 1056 and 17440 print the restructure's laps under
the old pass's labels: their lines are, in order, set-up, scan, early exits, slots, columns, tables' fill, keys, overlaps,
the walk's columns, clear entries, walk, identities, end. In the container (`container/splits.txt`), held callees'
summaries take 47% of the pass's ticks, and a call of under 256 instructions about 5,500 ticks.

Experiments that did not pay, in the container: eight address chains in lockstep with branch-free steps took 2.3 times
the scalar loop's ticks (38.8 M against 17 M, policy 8192); clear entries without a branch per block, by rank, took about
the same (policy 16384, and `9700x/run6` 38.7–39.0 M against 38.9–39.4 M); skipping empty leaf blocks in the walk took
the same.

## The restructured pass

`patches/final.patch` (the PR's `ir_optimize_memory.c`) replaces the per-instruction phases by a scan of each reachable
block's operations and a walk from each slot's addresses, keys each access in one loop with its overlaps found as it
comes, and updates each event in the walk by selects. It forwards the same loads: `scripts/equiv.sh` compiled musl's
1,355 units and `sqlite3.c` (the corpus's headers and pinned predefines) by main's compiler and the branch's with
`--tier1 --tier1-passes=+memory`, every object identical; so were c-testsuite's 220-unit subset, `sqlite3.c` with
`+all`, and speedtest1's and Lua's `+memory` executables. The run-time table above is therefore the restructure's too.
Before the final code, the experiment's comparison mode (policy 2048) ran both versions on every function of
speedtest1, Lua and `test-ir-source --passes` on `sqlite3.c` (5,120 calls) with no difference; it also found that the
restructure first read a store's value before the walk had forwarded it, which the `memory-narrow` fixture caught
alone and comparison mode hid (a pre-allocated `forward` column ran the identities' clean-up). `scripts/mutate.sh`:
counting no write, marking no overlap, letting no slot escape, ignoring a key's family's stores, dropping the extension
rule or making a volatile slot's access plain fails `test-ir-optimize` (136, 43, 168, 173, 3 and 3 failures); reading
a stored value without the walk's forwards failed nothing until the PR's `memory-stored` fixture.

`9700x/final/` (`scripts/run7.sh`): `measure-compile --runs 7` three times of speedtest1's unit and of Lua's build,
znver5 Release builds of main and the branch (`scripts/run8.sh` re-ran the third speedtest1 run and Lua's three, whose
source list `run7.sh` split across lines). User cycles in millions, the branch's `--tier1` as the base:

| Run | speedtest1: `--tier1` | branch `+memory` | main `+memory` | Lua's build: `--tier1` | branch `+memory` | main `+memory` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 3,195.1 | 3,266.4 (+71.3) | 3,300.5 (+105.4) | 916.8 | 933.8 (+17.0) | 942.4 (+25.6) |
| 2 | 3,197.0 | 3,270.7 (+73.7) | 3,303.0 (+106.0) | 916.7 | 933.8 (+17.1) | 942.4 (+25.7) |
| 3 | 3,194.9 | 3,265.1 (+70.2) | 3,296.1 (+101.2) | 917.2 | 935.1 (+17.9) | 943.1 (+25.9) |

The pass costs 2.24% of speedtest1's compile (main's 3.26%) and 1.89% of Lua's build (main's 2.81%): a third less,
in 3.7 M more instructions (7,477.4 M against 7,473.7 M), which it runs at a higher rate. Against the run time it
gains (0.78% of speedtest1's cycles, about 1.5% of Lua's), it still costs more on both programs, so `--tier1` leaves it
off.

## Files

- `scripts/`: the 9700X runs (`run1.sh` to `run7.sh`, `progs-inner.sh`, `time-inner.sh`) and the container's tools.
- `patches/`: the experiments (policy bits read from `BUSTER_MEMORY_POLICY` or `--tier1-memory-policy=N`) and the final pass.
- `9700x/`: receipts, verification, `measure-compile` reports, phase reports, perf summaries, and each hold's busiest
  processes before and after.
- `container/`: callgrind counts, instruction shapes, the reproduction.
