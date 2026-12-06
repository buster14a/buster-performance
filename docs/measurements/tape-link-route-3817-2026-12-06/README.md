# A command that links C files by the tape path, against the full pipeline's (buster#3817, step 2)

2026-12-06, on the 9700X under its lock. The base is buster main `bd9bf13a` (`results/base.commit`, with
[buster#4200](https://github.com/buster14a/buster/pull/4200), the tape path's homes), where a command that
links compiles every C unit by the full pipeline and links by its own link. The head is `4b87782a`
(`results/head.commit`, [buster#4267](https://github.com/buster14a/buster/pull/4267) with that main merged),
where the command's C units go to the tape path first, a unit the path leaves is compiled by the full
pipeline alone, and one link of the foreign objects' kind takes the path's objects where they are in memory.
Both are Release builds (`results/build.base.log`, `results/build.head.log`).

The gates: G1, the command is faster than the one it replaces, at 1, 2, 4 and 8 lanes and by default; G2, a
plain `-c`'s instruction count doesn't move, or its move is stated.

Four passes were measured, one for each head the PR had. This page's tables are the fourth's. The first
three ([first](first-pass/), head `cea5e7cb`; [second](second-pass/), `4f273dad`; [third](third-pass/),
`e6a4b2a9`) are against main before #4200 (`591953a4`), and between them the PR changed the shape of one
function of the tape path, `tape_cc_discard` ("G2" below). Every pass agrees on G1 ("The four passes").

## What was run

Seven commands (`scripts/common.sh`), each `compiler [--lanes N] FLAGS units.c... LIBS -o program`:

| program | C units | what it is |
|---|---:|---|
| hello | 1 | a `puts` |
| pair | 2 | a `printf` and a function of one line |
| lua | 33 | Lua 5.4.8's interpreter, its Makefile's flags |
| luaagain | 34 | Lua and one more unit, whose uncalled static function refers to a name nothing defines |
| shell | 2 | SQLite 3.53.2's `shell.c` and `sqlite3.c`, configure's shell options |
| speedtest1 | 2 | `speedtest1.c` and `sqlite3.c`, #136's flags |
| synth | 512 | `test-check-units --generate`: 512 units of 200 functions |

One lock hold a program (`scripts/link-job.sh`): first, untimed, each build's command, the head's with
`BUSTER_TEST_TAPE_BAILS` (`census.log`, `tape.bails`: the units the path left and the links linked again);
then a warm-up round and 11 timed rounds of `base.N` and `head.N` for N of 1 (on CPU 2), 2, 4 and 8 (on CPUs
0-7) and `d` (no `--lanes`, CPUs 0-7), their order rotating each round, each in an empty tmpfs directory,
through `runlist` (the wall time is the command's, from spawn to wait) inside `perf stat` inside `taskset`.
Each build has a cache directory of its own (`XDG_CACHE_HOME`, "The runtime's snapshot" below). `lists/` has
each command as it ran. With speedtest1, G2's two commands as well: `plain.base` and `plain.head`,
`compiler FLAGS -c sqlite3.c -o sqlite3.o` on CPU 2.

`results/link/PROGRAM/` has each round's `*.wall.N` (runlist's), `*.perf.N` (perf stat's) and `*.status.N`,
and `hold.log` (the host before and after). Empty files (the runs' empty standard errors) are left out.
`summary.md` is `scripts/summarize.py results 11`: medians of rounds 1 to 11, and each round's head against
its base.

Which commands the head sends to the path: every one but hello's by `--lanes` 2, 4 and 8. A command of one C
file with `--lanes N` above 1 asks for the full pipeline's lanes and stays there, so those three rows are the
same path, and the same instruction count, in both builds. The path took every unit but `shell.c`, which it
leaves for a `-Wconstant-conversion` warning the full pipeline prints (`results/link/shell/tape.bails`): the
shell's head command is the full pipeline's `shell.c`, compiled alone, beside the path's `sqlite3.c`.

Before the timed runs, one hold (`scripts/check-job.sh`, `results/check/check.log`) linked hello, Lua,
SQLite's shell and speedtest1 by each build and ran them: hello's output, five Lua scripts' outputs, a
query's result by the shell and speedtest1's `--verify` hash (`1248168
a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739`) are the same by both builds, and both write a PIE with
the interpreter `/lib64/ld-linux-x86-64.so.2`.

## G1: the command's wall time (ms, median of 11 rounds)

| program | lanes | base | head | head / base | rounds the head won |
|---|---|---:|---:|---:|---:|
| hello | 1 | 1.803 | 1.044 | 0.579 | 11 of 11 |
| hello | default | 2.065 | 1.392 | 0.674 | 11 of 11 |
| pair | 1 | 3.029 | 1.250 | 0.413 | 11 of 11 |
| pair | 2 | 3.433 | 1.575 | 0.459 | 11 of 11 |
| pair | 4 | 3.630 | 1.649 | 0.454 | 11 of 11 |
| pair | 8 | 3.556 | 1.597 | 0.449 | 11 of 11 |
| pair | default | 3.602 | 1.585 | 0.440 | 11 of 11 |
| lua | 1 | 64.516 | 31.925 | 0.495 | 11 of 11 |
| lua | 2 | 40.236 | 18.923 | 0.470 | 11 of 11 |
| lua | 4 | 29.238 | 11.545 | 0.395 | 11 of 11 |
| lua | 8 | 28.807 | 8.253 | 0.286 | 11 of 11 |
| lua | default | 29.026 | 8.317 | 0.287 | 11 of 11 |
| shell | 1 | 185.232 | 62.054 | 0.335 | 11 of 11 |
| shell | 2 | 148.879 | 59.822 | 0.402 | 11 of 11 |
| shell | 4 | 145.378 | 59.238 | 0.407 | 11 of 11 |
| shell | 8 | 144.388 | 59.027 | 0.409 | 11 of 11 |
| shell | default | 144.995 | 59.038 | 0.407 | 11 of 11 |
| speedtest1 | 1 | 133.944 | 17.294 | 0.129 | 11 of 11 |
| speedtest1 | 2 | 124.732 | 16.724 | 0.134 | 11 of 11 |
| speedtest1 | 4 | 121.831 | 16.812 | 0.138 | 11 of 11 |
| speedtest1 | 8 | 121.055 | 16.831 | 0.139 | 11 of 11 |
| speedtest1 | default | 120.874 | 16.604 | 0.137 | 11 of 11 |
| synth | 1 | 1617.285 | 358.058 | 0.221 | 11 of 11 |
| synth | 2 | 913.041 | 198.215 | 0.217 | 11 of 11 |
| synth | 4 | 559.579 | 119.685 | 0.214 | 11 of 11 |
| synth | 8 | 436.756 | 83.663 | 0.192 | 11 of 11 |
| synth | default | 435.566 | 83.794 | 0.192 | 11 of 11 |

- Every command the head sends to the path is faster at every lane count, in every round: it takes 0.13 to
  0.67 of the base's time.
- The link is part of both columns. Lua by one lane: 728.952 M user instructions by the base, 328.769 M by
  the head; by eight lanes the base's lanes spend 469.96 M cycles in the kernel and the head's 101.94 M
  (`summary.md`).
- The shell's head pays for `shell.c` by the full pipeline after the round of the path, so lanes give it
  little: 62.054 ms by one lane and 59.027 ms by eight.

### One C file with `--lanes` above 1: the same path in both builds

| program | lanes | base | head | head / base | rounds the head won | user instructions, both builds |
|---|---|---:|---:|---:|---:|---:|
| hello | 2 | 2.412 | 2.401 | 0.995 | 5 of 11 | 7.509 M |
| hello | 4 | 2.359 | 2.414 | 1.023 | 4 of 11 | 7.519 M |
| hello | 8 | 2.255 | 2.312 | 1.025 | 5 of 11 | 7.537 M |
| hello | 4, 101 rounds | 2.293 | 2.355 | 1.027 | 37 of 101 | 7.516 M |

These commands don't reach the path in either build and run the same user instructions. Over 101 rounds with
the builds' order swapped every round (`scripts/hello4-job.sh`, `results/link/hello4`) the head's 2.3 ms
were 0.06 ms (2.7%) behind in this pass and ahead in 37 rounds; the same check read 1.004 (ahead in 53) in
the third pass and 1.008 (46) in the second, of builds that differ from this one's by main's merge and by
the discard's shape. The difference is between two binaries, not between two paths.

## The command that is slower: a link of the path's objects that fails

The path's object can refer to more than the full pipeline's: an uncalled static function's body is in it,
with its references. Where such a reference is to a name nothing defines, the link of the path's objects
fails, quietly, and the command links again as it did before the path, units compiled by the full pipeline
and all. `luaagain` is that case: Lua's 33 units and one whose uncalled static function calls an undefined
function (`results/link/luaagain/tape.bails`: `a link of the path's objects that failed`).

| program | lanes | base | head | head / base | rounds the head won |
|---|---|---:|---:|---:|---:|
| luaagain | 1 | 64.695 | 96.287 | 1.488 | 0 of 11 |
| luaagain | 2 | 40.184 | 58.100 | 1.446 | 0 of 11 |
| luaagain | 4 | 29.647 | 39.955 | 1.348 | 0 of 11 |
| luaagain | 8 | 28.781 | 36.183 | 1.257 | 0 of 11 |
| luaagain | default | 28.785 | 36.168 | 1.256 | 0 of 11 |

The command pays for the path's compile and its failed link (Lua's whole head command, 31.925 ms by one
lane) on top of the base's. A command whose link fails with an error for the user pays the same. What would
remove it: a link's unit that drops an uncalled static function's code as the full pipeline does, so that
the path's object refers to no more than that one's.

## G2: a plain `-c`

`compiler FLAGS -c sqlite3.c -o sqlite3.o` on CPU 2, 11 rounds: 173.417 M user instructions by the base and
173.530 M by the head, **+0.113 M (+0.065%)**; 74.15 M and 72.07 M user cycles (-2.79%). Against main
before #4200 the third pass read the same move: 165.753 M and 165.865 M, +0.113 M (+0.068%), the object the
same (`f6cd36b9e65c784b`, `third-pass/results/candidates/plain.*.object.*`).

The move is `tape_cc_discard`'s, the one function of the plain path the PR changes: a link's unit keeps a
symbol whose address is discarded (`(void)f;`), and the test for it is in the discard, inline at its 22
uses. sqlite3.c discards 30,568 values, 1,371 of them a symbol or its address (counted with a probe in the
cloud container; by kind: 10,379 locals, 6,360 constants, 5,131 indirect, 5,092 void, 2,228 registers,
1,173 symbols' addresses, 198 symbols, 7 conditions). Five shapes of the test were counted against
`591953a4` (`third-pass/scripts/variants-job.sh`, `third-pass/results/variants` and `candidates`;
`third-pass/summary.md` has both holds' tables):

| shape | build | user instructions M | against the base |
|---|---|---:|---:|
| main (`591953a4`) | base | 165.750 | |
| the discard as a call (the first pass's head, `cea5e7cb`) | first pass | 166.363 | +0.611 M (+0.368%) |
| one test for a condition and a symbol, in front (`4f273dad`) | head | 166.118 | +0.368 M (+0.222%) |
| the same, the rare kinds in one call out of line | v1 | 166.200 | +0.452 M (+0.273%) |
| a symbol tested for last, behind the vector register | v2, a | 165.911, 165.912 | +0.161 M, +0.163 M (+0.097%, +0.098%) |
| a symbol in the vector register's test (`e6a4b2a9`, as merged) | b | 165.862 | +0.113 M (+0.068%) |

(The first pass's row is its own hold's, against that hold's 165.753 M; `v2` and `a` are the same shape,
`a` with the request's test moved into the cold function.) User cycles of the five builds in one hold are
within 1% of the base's either way.

Most of a shape's cost is not its test. Exact counts by single-stepping
([stephist](../tier1-vector-lexer-breakdown-1344-2026-11-14/stephist.c)) a 34,000-line prefix of sqlite3.c
in the cloud container (`discard/funcsum-*.txt`, each function's instructions by `591953a4` and by a
shape):

| shape | whole compile | `tape_cc_expr` | `tape_cc_expression_statement` | `tape_cc_constant` |
|---|---:|---:|---:|---:|
| main (`591953a4`) | 24,079,980 | 545,512 | 61,678 | 15,872 |
| one test in front (`4f273dad`) | +14,661 | +10,213 | +2,426 | +1,449 |
| the rare kinds in one call (v1) | +18,607 | +10,108 | +3,618 | +1,269 |
| a symbol tested for last (v2) | +8,197 | +988 | +3,954 | +2,016 |

`tape_cc_expr` holds 14 of the discard's uses and ran 6 discards on the prefix: with the test in front its
+10,213 instructions are 9,208 more register and stack moves, the same in v1, a different register
allocation of the function and no work of the discard's. With the tests the function had before, in their
order, it is +988. The last shape was not stepped.

## The code the commands write

[buster#4243](https://github.com/buster14a/buster/issues/4243) asks a switch for more than the command's
time: the code it writes not slower than the full pipeline's. `measure-tier1-programs --tape`
(`scripts/harness-job.sh`, `results/harness/tier1-programs.log`) builds speedtest1 and Lua by Tier 0, the
tape path (linked by the head's own command), `--tier1`, clang and tcc and runs them, 11 runs each on CPU 2
in one hold (median ms; `scripts/programs-summary.py`):

| program | Tier 0 (the base's links) | the tape path | tape / Tier 0 | `--tier1` | clang -O0 | clang -O2 | tcc |
|---|---:|---:|---:|---:|---:|---:|---:|
| speedtest1 | 217.923 | 220.593 | 1.012 | 143.563 | 294.198 | 130.642 | 269.273 |
| Lua, calls | 32.014 | 29.006 | 0.906 | 19.434 | 46.521 | 18.183 | 46.189 |
| Lua, tables | 57.745 | 61.135 | 1.059 | 36.218 | 81.612 | 32.942 | 86.276 |
| Lua, strings | 57.701 | 56.148 | 0.973 | 42.306 | 69.715 | 36.166 | 67.234 |
| Lua, arithmetic | 56.894 | 50.365 | 0.885 | 29.037 | 76.752 | 31.985 | 78.862 |
| Lua, closures | 86.871 | 82.728 | 0.952 | 50.196 | 101.972 | 45.652 | 113.124 |
| Lua, the five | 291.2 | 279.4 | 0.959 | 177.2 | 376.6 | 164.9 | 391.7 |

With #4200's homes the path's code is 4.1% faster than Tier 0's over Lua's five scripts, 5.9% slower on
`tables` and 1.2% slower on speedtest1 (1,127.0 M cycles against 1,113.9 M, in 3,688.4 M instructions
against 4,628.7 M). Before the homes, at the first pass's head, the same command read 1.139 for speedtest1
and 1.179 for the five (`first-pass/summary.md`): 247.472 ms and 343.0 ms. Every build's outputs are the
same (`test-sqlite`, 9 of SQLite's CLI tests and 4 scripts, `results/harness/test-sqlite.log`, and the
command's own checks). The two commands took 53.7 s and 7.0 s in their holds.

## The runtime's snapshot

The full pipeline's link keeps the C runtime's imported snapshot in `$XDG_CACHE_HOME/buster/runtime.snapshot`
(`~/.cache/buster` by default), and uses only one its own build wrote. The first pass began with both builds
on one cache (`first-pass/scripts/link-job-shared-cache.sh`): a command that found the other build's snapshot
imported the runtime again and wrote its own, 11.8 M user instructions against 7.5 M and about 4 ms. The
path's link doesn't use the cache, so only the rows that are the full pipeline's link in both builds, after
a row of the other build's, paid: hello by `--lanes 2` read 2.178 ms by the base and 6.158 ms by the head,
and by default 5.649 ms by the base (the shared-cache pass of hello is in the first pass's
`results/rounds.tar.gz`, `link-shared-cache/`). hello was run again with a cache a build
(`first-pass/scripts/rerun.sh`), and the later passes ran every program so. The other programs' base rows of
the first pass followed head rows that don't touch the cache, and match the later passes'.

## The four passes

| pass | base | head | what the head changed | plain `-c` | lua, 8 lanes | speedtest1, 1 lane | luaagain, 1 lane |
|---|---|---|---|---:|---:|---:|---:|
| first | `591953a4` | `cea5e7cb` | the route | +0.368% | 0.291 | 0.125 | 1.477 |
| second | `591953a4` | `4f273dad` | the discard inline again | +0.222% | 0.286 | 0.123 | 1.465 |
| third | `591953a4` | `e6a4b2a9` | the discard's tests in their old order | +0.068% | 0.285 | 0.124 | 1.476 |
| fourth | `bd9bf13a` | `4b87782a` | two tests' cases; main with #4200 merged | +0.065% | 0.286 | 0.129 | 1.488 |

(Head over base; each pass's `summary.md` has every row, and its `results/rounds.tar.gz` the first three's
rounds.)

## Files

- `scripts/`: the fourth pass's. `common.sh` (the commands), `setup.sh` (both builds), `run.sh`,
  `check-job.sh`, `link-job.sh`, `hello4-job.sh`, `harness-job.sh`, `summarize.py`, `programs-summary.py`,
  `plain-summary.py`.
- `lists/`, `results/`, `summary.md`, `run.log`, `setup.log`: the fourth pass.
- `third-pass/`: its scripts, which the second pass shared (`setup.sh` and `run.sh` are the second's;
  `confirm.sh` the third's, which took the build of `results/candidates` named `b`; `variants-job.sh` and
  `plain-summary.py` the discard's shapes), its lists, summary and checks, and `results/variants` and
  `results/candidates`, the shapes' builds and counts (`*.tree`: each shape's tree; `build.*.log`).
- `second-pass/`, `first-pass/`: their summaries, checks, logs and rounds; the first's own scripts and
  lists, and its `results/harness/`.
- `discard/`: the single-step counts' tables and `funcsum.py`, which makes one from two of stephist's
  histograms.

The host's clone is shallow, so each head's tree went there as a commit of its own in a bundle; the builds
ran in `/tmp/3817-claude-link3`, `-link4`, `-link5` and `-link6` on the host's tmpfs (its `/home`, a btrfs,
had no metadata space left on 2026-12-06 and refused writes).
