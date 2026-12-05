# -S of one C file on the tape path (#3817's step 2), 2026-12-05

[buster#3817](https://github.com/buster14a/buster/issues/3817), list 3's `-S`: the tape path writes `-S` of one
C file by printing the object it made back as assembly (`c_tape_assembly.c`). Its gates:

- **G1:** the tape path's `-S` is faster than the full pipeline's `-S` on `sqlite3.c`, Lua's units, musl's units and
  an empty unit, on the 9700X under its lock.
- **G2:** the plain `-c` compile's instruction count (`compile-count.sh`, `tools/ci/compile-instructions.txt`)
  doesn't move, or its move is stated.

Trees: base `3866c56d` (main), branch `18ac24c9` (the PR's two commits on it).

## G2: the instrumented count

`results/compile-count.txt`: `tools/ci/compile-count.sh check` of base against branch in the cloud session (the
instrumented `-O0` build's profile counts of `tools/ci/compile-instructions.txt`'s compile): 23,792,663 at the base,
23,792,662 at the branch, **+0.000%**. `-S` adds a callback the driver sets only for `-S`
(`CTapeRequest.object_sink`), which a plain `-c` tests once per compile.

## The 9700X runs

Scripts in `scripts/`, run in `~/buster-fast-bench/3817-S-claude-wvj0l3` on the 9700X, each step a run of its own
under `exclusive.sh`:

- `build.sh`: the base's and the branch's Release builds.
- `lists.sh`: each corpus's list of compiles, from the step-1 comparison's `-c` lists
  (`~/buster-fast-bench/compare-claude-hlhm2c/lists`: `sqlite3.c` and Lua's and musl's units with their options):
  A is `-S` by default (the tape path), B the same with `--no-tape` (the full pipeline), C `-c` by default. The
  empty unit is one compile, a hundred times a round.
- `abrun.c`: runs list A then list B, a warm-up round and then ROUNDS rounds, each compile spawned in its directory;
  prints each round's elapsed time and the medians.
- `measure.sh`: the census of units `-S` leaves (`BUSTER_TEST_TAPE_BAILS`), G1 (A against B: 11 rounds, musl 5),
  what the `-S` writer adds to the tape path's compile (C against A), and G2 on the host (`measure-compile --runs 3`
  of `sqlite3.c`'s default `-c`, base and branch in turn, five rounds).
- `profile.sh`: `perf record` of twenty `-S` compiles of `sqlite3.c` by the branch, by symbol.
- `chain.sh`: runs `measure.sh` and `profile.sh` after the builds.

Results follow in `results/` when the runs are done.
