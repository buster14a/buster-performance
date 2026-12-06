# #3820's homes: the tape path's code against the direct path's build (2026-12-05)

[buster#3820](https://github.com/buster14a/buster/issues/3820) (#3817's step 1) made a plain `-c` the tape path's.
[#3817](https://github.com/buster14a/buster/issues/3817)'s G1 also asks that the code it writes be no slower than the
direct path's build (buster `c84011a1`) on `speedtest1`, Lua's five scripts and the musl workload. At the switch
([tape-switch-g1-3820-2026-12-05](../tape-switch-g1-3820-2026-12-05/README.md)) three were slower: Lua's `calls`
(+18.9%), its `arithmetic` (+4.8%) and the musl workload (+5.3%). The tape path kept every local and parameter in the
frame. [buster#4200](https://github.com/buster14a/buster/pull/4200) keeps up to five of a function's most-named
scalar locals in rbx and r12 to r15 ("homes"), chosen by a census of the body's tokens before its code.

## How

Everything ran on the 9700X, each step under `exclusive.sh` (owner `3820-claude-g1`), from tmpfs
(`/tmp/3820-claude-g1`). `scripts/` is the harness:

- `common.sh`: the paths, the configurations' table (`configs.tsv`: a name, its compiler tree, the Lua units it
  leaves to `--no-tape`) and the flags. The inputs are compiler-comparison-2026-11-30's: the frozen corpus's
  `sqlite3.c` (for `speedtest1` and the compile), Lua 5.4.8 and its benchmark scripts, musl's 1,355 units and its
  workload.
- `tree.sh NAME COMMIT [PATCH]`: a Release build of buster at COMMIT, the patch applied.
- `objects.sh CONFIG...`: each configuration's Lua, `speedtest1` and musl workload (every musl unit and mallocng by
  the configuration's `-c`), linked by clang, and their outputs' hashes (`results/quality/check.CONFIG.log`).
- `run.sh PROGRAM ROUNDS CONFIG...`: one lock hold; a warm-up round 0 and ROUNDS rounds of each configuration's
  build, the order rotating a round, each on CPU 2 under `perf stat` (outside `taskset`) through the runner.
  `summarize.sh` gives the medians of rounds 1 and up.
- `compile.sh CORPUS ROUNDS CONFIG...`: G1's compile the same way: `sqlite3.c`, Lua's 33 units, musl's 1,355 units
  with their own flags, an empty unit 500 times, each into an empty tmpfs directory made outside the time.
- `cprof.sh COMPILES CONFIG...`: `perf record -e instructions:u -c 400009` (under the 9700X's 63,300 samples a
  second) over 100 compiles of `sqlite3.c`, each function's samples.
- `profile.sh`, `baseline.sh`: one profile of a program's run; the first baseline of the three programs.
- `m1.sh` to `m6.sh`: the order of each measurement below. m4 stopped at its homes5 build: the host's `/tmp` (a 32 GB
  tmpfs every session shares) was full. m5, queued behind it, never took the lock. m6 replaces both, and `tree.sh`
  now deletes a tree's `build/cmake` once its compiler is built (`build/compiler` is a hard link to it).

## Status

In progress (2026-12-06): m6 is running under the lock. It covers four configurations:
- the direct path's build (`direct`);
- main fe606dc7's tape path (`tape2`);
- the branch before `ra`'s home (`homes5`);
- the final branch (`homes6`, tree `final`, #4200's d1e27281).

Each program gets 21 rounds, and G1's compile is measured for direct, tape2 and homes6. The sections below will
hold its numbers.

## The code

Pending m6.

## The compile (G1)

Pending m6.

## The steps before

m1 (`results/earlier/m1-summary.txt`) measured homes1: the first homes, before the census followed `&((x))`.
`luaV_execute` had no homes then, since the census stopped at 32,768 tokens and at any `&((`. Medians of 11 rounds,
task-clock against `direct`:

| Program | tape (main) | homes1 |
| --- | ---: | ---: |
| calls | +17.5% | +15.8% |
| arithmetic | +8.8% | +3.0% |
| musl | +5.1% | -2.7% |
| closures | -1.2% | -6.6% |
| strings | -8.4% | -17.7% |
| tables | -0.2% | -9.1% |

`tapelvm0` (main's tape path with `lvm.c` by the full pipeline) put `calls` at -0.8% and `arithmetic` at +0.2%: the
whole gap was `luaV_execute`'s.

m2 measured G1's compile with homes2, in ms (11 rounds; musl 5):

| Corpus | direct | tape | homes2 |
| --- | ---: | ---: | ---: |
| sqlite3.c | 17.39 | 14.29 | 14.96 |
| Lua (33 units) | 54.75 | 37.38 | 37.86 |
| empty ×500 | 75.41 | 70.63 | 73.65 |
| musl (1,355 units) | 1069.75 | 920.84 | 925.79 |
