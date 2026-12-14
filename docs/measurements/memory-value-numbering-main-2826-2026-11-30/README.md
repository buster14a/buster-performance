# Value numbering with memory on main `7764f117`: the cost's parts and the run time's gain (#2826)

buster14a/buster#2826, main `7764f117` (after #3793), the Ryzen 7 9700X under the lock, CPU 2. One znver5 Release
executable, `z-knob2` (`patches/knobs.patch` over main: built in a cloud container with CI's LLVM 23.1.4, baked on the
9700X), whose `--tier1-memory-policy=N` stands for `--tier1-passes=+memory` with these switches
(`BUSTER_MEMORY_POLICY`):

- 1: make the forward column (as the pass does where the identities made none) and stop;
- 4: stop after the scan, the slots and the keys (no clear entries, no walk, nothing forwarded);
- 8: stop after the clear entries (no walk);
- 2: the whole pass, with the forward column made only before the walk and kept only where it forwards a load.

Policy 0 is main's pass. Policy 2 gives the same objects as 0 for musl's 1,355 units, `sqlite3.c`, Lua's 34 sources,
c-testsuite's subset and speedtest1's unit (cloud container).

## What `+memory` costs, part by part

`9700x/run5/st-*.txt`, `lua-a-*.txt` (`measure-compile --runs 9`, twice; `scripts/run5.sh`). Means of the two
rounds, user cycles and instructions:

| speedtest1's `--tier1 --lanes 1 -c` | cycles | over `--tier1` | instructions |
| --- | ---: | ---: | ---: |
| `--tier1` | 3,061.0 M | | 6,998.7 M |
| policy 1: the forward column alone | 3,076.1 M | +15.1 M | +31.9 M |
| policy 4: + the scan, the slots and the keys | 3,095.0 M | +34.0 M | +77.5 M |
| policy 8: + the clear entries | 3,105.8 M | +44.8 M | +93.1 M |
| policy 0: + the walk (the pass) | 3,127.5 M | +66.5 M | +73.4 M |
| policy 2: the pass, the column only where it forwards | 3,130.0 M | +69.0 M | +65.8 M |

Lua's build: `--tier1` 896.7 M, policy 1 901.6 M, 4 905.6 M, 8 908.1 M, the pass 911.0 M (+14.3 M, 1.60%).

Having a forward column at all costs the optimizer's later stages (dead-code removal's roots and marks, the rewrite's
operands) about 15 M cycles and 32 M instructions of speedtest1's compile; making it only where the walk forwards a
load takes 7.6 M instructions and no cycles, since nearly all the instructions are in functions it forwards in. The
walk's forwards save instructions downstream (−19.7 M) and cost cycles (+21.7 M with the walk itself). A cycles
profile of `--tier1` against policy 1 (`9700x/prof6/`, eight compiles each) reads +0.13% in all and spreads the
difference over many functions, within its sampling noise.

## What `+memory` gains in run time

`scripts/progs.sh` builds speedtest1 and Lua's 33 sources by `z-knob2` with `--tier1` and `+memory` (policy 0) and links
each at eight placements (a 0–112-byte pad before the code, #1435); every placement's speedtest1 hash and script
outputs agree (`9700x/progs/verify.txt`). `scripts/time.sh`: `time-runs`, 8 rounds of each Lua script in one hold and 4
holds of 2 rounds of speedtest1; medians per build, then the mean over the eight placements (`9700x/progs/receipts/`):

| Program | `--tier1` | `+memory` | change | by placement |
| --- | ---: | ---: | ---: | --- |
| speedtest1 | 718.9 M | 712.1 M | −0.95% | +0.3 to −3.0% |
| Lua's five scripts | 974.2 M | 971.9 M | −0.24% | |
| arithmetic.lua | 158.6 M | 151.1 M | −4.75% | −3.6 to −7.7% |
| calls.lua | 106.0 M | 105.8 M | −0.18% | |
| tables.lua | 194.8 M | 191.6 M | −1.68% | |
| strings.lua | 236.0 M | 236.5 M | +0.19% | |
| closures.lua | 278.7 M | 287.0 M | +2.96% | −0.4 to +5.4% |

## The default

On main `7764f117`, `+memory` gains 0.95% of speedtest1's cycles for 2.2% of its compile, and 0.24% of Lua's for 1.6%
of its build. #2826's "Done when" (fewer cycles beyond placement noise, for less of the compile than it gains) holds on
neither program: Lua would need the pass about seven times cheaper. `--tier1` leaves the pass off.

## Files

- `scripts/`: `run5.sh` (the bake, the costs and the timings), `progs.sh`, `time.sh`, `prof6.sh`.
- `patches/knobs.patch`: the switches; `patches/lazy-column.patch`: policy 2 as code (not merged: no cycles).
- `9700x/`: `run5/` (`measure-compile` reports), `progs/` (verification, object hashes, `time-runs` receipts),
  `prof6/` (profile summaries and sampled addresses), and the runs' logs.
