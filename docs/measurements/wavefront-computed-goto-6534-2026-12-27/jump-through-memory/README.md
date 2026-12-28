# Reading a computed goto's address in the jump: no gain (buster#6534, second step)

`jmp *(%rsi,%rdi,8)` in place of `mov (%rsi,%rdi,8),%rcx` and `jmp *%rcx`, as clang does. **It isn't worth having on the Ryzen 7 9700X, so main stays as it is.**

- **What it does:** all 78 dispatches of Lua's `luaV_execute` read their address from the table, and no other of the six programs changes. The scripts execute 0.1% (`strings`) to
  2.1% (`arithmetic`) fewer instructions, with the same branches.
- **What it brings:** over 48 random placements the five scripts' summed time is 0.9989 of main's, with a standard error of 0.0012, and higher at 19 of the 48. The [plan](PLAN.md), written before
  timing, asked for a mean below 1 by more than two standard errors. This is less than one.
- **The eight standard placements look better, 0.9930, for one reason:** `tables` at placement 4, where main itself is slow (0.8551). The limits of 1.02 at 0, 3 and 6 hold; the slowest is `calls` at 3, 1.0059.
- **Slow placements** are 3 in main alone and 10 in the change alone (sign test, p = 0.09): not significant, but no argument for it either.

| Lua, 48 random placements | Mean ratio | Slow, main | Slow, change |
| --- | ---: | ---: | ---: |
| arithmetic | 1.0023 ± 0.0015 | 0 | 1 |
| calls | 1.0022 ± 0.0027 | 0 | 2 |
| closures | 0.9989 ± 0.0026 | 3 | 3 |
| strings | 0.9962 ± 0.0022 | 0 | 3 |
| tables | 0.9978 ± 0.0024 | 2 | 3 |

Base `7ea5acc44`, change `2e287ab2c`, which [change.patch](change.patch) holds for `git am`. It is correct as far as was tested: `wf_gates` in full with `san`, `msan`, `tsan`, `equiv`, `csmith`, `number` and `gen`,
and YARPGen's seeds 1 to 1,400 (1,097 right at every level, 26 refused as listed, none wrong). That run covers buster#6609 and buster#6611 too. The cold-compile sweep wasn't run, since the change isn't proposed.

`python3 read.py` prints the times from [the samples](data).
