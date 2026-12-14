# #3820's homes: the tape path's code against the direct path's build (2026-12-05)

[buster#3820](https://github.com/buster14a/buster/issues/3820) (#3817's step 1) made a plain `-c` the tape path's.
[#3817](https://github.com/buster14a/buster/issues/3817)'s G1 also asks that the code it writes be no slower than the
direct path's build (buster `c84011a1`) on `speedtest1`, Lua's five scripts and the musl workload. At the switch
([tape-switch-g1-3820-2026-12-05](../tape-switch-g1-3820-2026-12-05/README.md)) three were slower: Lua's `calls`
(+18.9%), its `arithmetic` (+4.8%) and the musl workload (+5.3%). The tape path kept every local and parameter in the
frame. [buster#4200](https://github.com/buster14a/buster/pull/4200) keeps up to five of a function's most-named
scalar locals in rbx and r12 to r15 ("homes"), chosen by a census of the body's tokens before its code.

With homes (#4200's head, d1e27281) all seven programs run faster than by the direct path's build: Lua's `calls` by
11.6%, its `arithmetic` by 11.7%, the musl workload by 1.0%, the others by 16.6% to 23.7%. Every compile of G1 stays
faster than the direct path's; against main's tape path the homes cost `sqlite3.c` 4.1%, the other corpora under 1%.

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

`results/` is the host's results directory, without the compilers' warnings (`*.stderr`, 14 MB), the objects' build
logs and `perf record`'s data files. `results/trees/` has each tree's commit, patch and build log; `logs/` the
measurements' logs and `configs.tsv`.

The configurations of m6: `direct` is the direct path's build (c84011a1), `tape2` main fe606dc7 (the branch's base),
`homes5` main with the homes before `ra`'s (the census follows `&((x))`), `homes6` main with #4200's head (tree
`final`: a member or an element after `&(x)` leaves x its home, and a name past a census step is read by the step that
sees its `&`, so `luaV_execute` keeps `ra` in a register).

## The code

m6 (`results/runtime-m6.tsv`; each run's `perf stat` in `results/runtime/PROGRAM/`): medians of rounds 1 to 21,
each program's builds in a rotating order on CPU 2. Every configuration's programs print the same outputs
(`results/quality/check.*.log`: Lua's five scripts, `speedtest1`'s verification hash, the musl workload's sums).

| Program | direct (ms) | tape2 | homes5 | homes6 |
| --- | ---: | ---: | ---: | ---: |
| Lua `calls` | 34.50 | +20.6% | -10.1% | **-11.6%** |
| Lua `arithmetic` | 57.53 | +8.2% | -11.5% | **-11.7%** |
| musl workload | 427.76 | +5.3% | -2.7% | **-1.0%** |
| Lua `closures` | 99.04 | -0.3% | -13.3% | **-16.6%** |
| Lua `strings` | 72.51 | -7.2% | -21.1% | **-21.2%** |
| Lua `tables` | 78.96 | -1.4% | -20.2% | **-23.7%** |
| `speedtest1` | 273.92 | -10.2% | -19.4% | **-19.4%** |

G1's code half holds: with homes, each of the seven programs is faster than the direct path's build, the three
slower ones by 11.6%, 11.7% and 1.0%. The instructions stay fewer than the direct path's (Lua `calls` 0.93 G against
1.06 G), and the cycles follow the loads and stores the homes take away. `ra`'s home (homes5 to homes6) moves Lua's
programs by 0 to 3.5 points; the musl workload's 1.7-point rise (2.29 to 2.33 G cycles, the same instructions) is not
`luaV_execute`'s and was not chased here.

## The compile (G1)

m6 (`results/compile/CORPUS.tsv`, each run's `perf stat` beside them): medians of rounds 1 to 11 (musl: 1 to 5).

| Corpus | direct (ms) | tape2 (ms) | homes6 (ms) | homes6 against direct | against tape2 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 17.57 | 14.37 | 14.96 | -14.9% | +4.1% |
| Lua's 33 units | 55.87 | 38.70 | 38.97 | -30.2% | +0.7% |
| an empty unit 500 times | 74.36 | 73.12 | 71.47 | -3.9% | -2.3% |
| musl's 1,355 units | 1063.49 | 913.37 | 920.23 | -13.5% | +0.8% |

G1's compile half still holds: every corpus compiles faster than by the direct path's build. The homes cost
`sqlite3.c` 7.6 M user instructions (165.9 M to 173.5 M) and 4.1% of its time against main: the census reads every
body's tokens before its code, and the frames save and restore the registers. The instrumented count of
`tools/ci/compile-count.sh` (G2) moves by +0.121% (23,791,931 to 23,820,759): it counts the calls of functions and the
arms of `?:`, which the census, written with masks, mostly doesn't make. m2's homes2 cost the same (14.96 ms against
main's 14.29 ms).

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
