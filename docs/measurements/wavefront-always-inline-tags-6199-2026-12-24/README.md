# An expanded `always_inline` body keeps its caller's tags (buster#6199, PR buster#6392)

## Compile time

`wf_bench --sweep` of `e6d377072` over `9c22dcb85`, for `buster-wf-cc`. The PR's later commit changes a test only. `cc/` has the raw samples, the binaries' hashes and the machine's state.

`wf_ai_hide_caller` is the only function that changed (`tools/ci/same-code`), 501 bytes to 585. It runs when a call is expanded, which neither unit has, so this times what moving the functions behind it costs. `buster-wf-opt` is timed together with four other PRs.

`buster-wf-cc`, head `e6d377072` over its base `9c22dcb85` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e5e6a5648ded5bed`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9989 | 1.0013 | 0.9988 | 0.9992 | 1.0008 | 0.9992 | 0.9979 | 0.9963 | **0.9991** | 1.0013 | 1.0006 | 2.19% |
| shell | 1.0007 | 0.9991 | 1.0001 | 1.0017 | 0.9952 | 0.9987 | 0.9987 | 1.0016 | **0.9995** | 1.0017 | 1.0005 | 0.99% |

Within the 1% gate: the slowest placement reads 1.0017.

## Generated programs against clang

`programs/gen.py` writes functions that call 23 `always_inline` bodies, which nothing defines but inline, in 29 places, from callers up to three blocks deep that declare a `struct`, `union`, `enum`, typedef, variable and function at each depth and use them after the call. `programs/run.sh` compares each function's hash of its values with clang 23.1.8's at `-O0`. Seeds 1 to 3 (`SEED SHARD 60` for shards 0 to 59) have 6,003 functions; 101, with cleanup variables, and 201, with arrays of variable length too, at every third shard, have 1,334.

| Functions with wrong output | `9c22dcb85` | `e6d377072` |
| --- | --- | --- |
| `buster-wf-cc`, 6,003 | 3,375 | 0 |
| `buster-wf-opt -O2`, 6,003 | 407 | 0 |
| `buster-wf-opt`, every function in `-O0`'s code, 6,003 | 3,359 | 0 |
| The same three with those scopes in the caller, 1,334 | 1,063, 1,046, 1,061 | 0, 0, 0 |

The base's counts move by about 20 from run to run (3,388, 407 and 3,342 in an earlier one). Its wrong programs read garbage, and some then crash or loop until the limit of 20 s, whose shard counts as wrong in full. `programs/results.txt` has each shard of the run above. The base's compilers were built from `ce8d26ea8`, whose `src/` is `9c22dcb85`'s.

Agent session: https://claude.ai/code/session_01TiDLnvA7oiFP9oHTquoqgQ
