# A `-c` of several C files by the tape path, against the full pipeline's (buster#3817, step 2)

2026-12-05 to 2026-12-06, on the 9700X under its lock. The base is buster main `fe606dc7`
(`results/base.commit`), where a `-c` of several files compiles every unit by the full pipeline. The head is
`1153c484` (`results/head.commit`, [buster#4238](https://github.com/buster14a/buster/pull/4238)), where each C
unit goes to the tape path on the lane that takes it and a unit the path leaves is compiled by the full
pipeline on that lane. Both are Release builds (`results/build.log` is the head's; the base's binary is
[tape-link-3817-2026-12-05](../tape-link-3817-2026-12-05/)'s).

#3817's gates for the switch: G1, the command is faster than the one it replaces, at 1, 2, 4 and 8 lanes
and by default; G2, a plain `-c`'s instruction count doesn't move.

## What was run

Five commands (`scripts/common.sh`), each `compiler [--lanes N] FLAGS -c units.c...`:

| program | units | what it is |
|---|---:|---|
| pair | 2 | a `printf` and a function of one line |
| lua | 33 | Lua 5.4.8's interpreter, its Makefile's flags |
| shell | 2 | SQLite 3.53.2's `shell.c` and `sqlite3.c`, configure's shell options |
| speedtest1 | 2 | `speedtest1.c` and `sqlite3.c`, #136's flags |
| synth | 512 | `test-check-units --generate`: 512 units of 200 functions |

One lock hold a program (`scripts/files-job.sh`): first, untimed, the head's command with
`BUSTER_TEST_TAPE_BAILS` (`census.log`, `tape.bails`: the units the path left); then a warm-up round and 11
timed rounds of `base.N` and `head.N` for N of 1 (on CPU 2), 2, 4 and 8 (on CPUs 0-7) and `d` (no `--lanes`,
CPUs 0-7), their order rotating each round, each in an empty tmpfs directory, through `runlist` (the wall time
is the command's, from spawn to wait) inside `perf stat` inside `taskset`. `lists/` has each command as it ran.
With speedtest1, G2's two commands as well: `plain.base` and `plain.head`, `compiler FLAGS -c sqlite3.c -o
sqlite3.o` on CPU 2.

`results/files/PROGRAM/` has each round's `*.wall.N` (runlist's), `*.perf.N` (perf stat's) and `*.status.N`,
and `hold.log` (the host before and after). Empty files (the runs' empty standard errors) are left out.
`summary.md` is `scripts/summarize.py results 11`: medians of rounds 1 to 11, and each round's head against
its base.

The path took every unit but `shell.c`, which it leaves for a `-Wconstant-conversion` warning the full
pipeline prints (`results/files/shell/tape.bails`); the shell's head command is one unit by each path.

## G1: the command's wall time (ms, median of 11 rounds)

| program | lanes | base | head | head / base | rounds the head won |
|---|---|---:|---:|---:|---:|
| pair | 1 | 2.727 | 0.949 | 0.348 | 11 of 11 |
| pair | 2 | 3.237 | 1.179 | 0.364 | 11 of 11 |
| pair | 4 | 3.331 | 1.265 | 0.380 | 11 of 11 |
| pair | 8 | 3.137 | 1.309 | 0.417 | 11 of 11 |
| pair | default | 3.204 | 1.291 | 0.403 | 11 of 11 |
| lua | 1 | 63.252 | 31.274 | 0.494 | 11 of 11 |
| lua | 2 | 39.421 | 17.972 | 0.456 | 11 of 11 |
| lua | 4 | 27.950 | 10.417 | 0.373 | 11 of 11 |
| lua | 8 | 27.135 | 7.136 | 0.263 | 11 of 11 |
| lua | default | 27.006 | 7.143 | 0.264 | 11 of 11 |
| shell | 1 | 184.617 | 60.282 | 0.327 | 11 of 11 |
| shell | 2 | 149.243 | 44.996 | 0.301 | 11 of 11 |
| shell | 4 | 145.792 | 44.626 | 0.306 | 11 of 11 |
| shell | 8 | 145.592 | 43.947 | 0.302 | 11 of 11 |
| shell | default | 145.766 | 43.978 | 0.302 | 11 of 11 |
| speedtest1 | 1 | 132.547 | 15.788 | 0.119 | 11 of 11 |
| speedtest1 | 2 | 124.608 | 15.426 | 0.124 | 11 of 11 |
| speedtest1 | 4 | 120.798 | 15.521 | 0.128 | 11 of 11 |
| speedtest1 | 8 | 120.827 | 15.333 | 0.127 | 11 of 11 |
| speedtest1 | default | 120.325 | 15.295 | 0.127 | 11 of 11 |
| synth | 1 | 1593.640 | 308.827 | 0.194 | 11 of 11 |
| synth | 2 | 892.943 | 168.715 | 0.189 | 11 of 11 |
| synth | 4 | 542.947 | 96.560 | 0.178 | 11 of 11 |
| synth | 8 | 418.714 | 62.384 | 0.149 | 11 of 11 |
| synth | default | 417.898 | 63.007 | 0.151 | 11 of 11 |

- The head is faster at every lane count of every program, in every round: its command takes 0.12 to 0.49
  of the base's time.
- The head scales where the base stopped: Lua's 33 units go from 31.3 ms by one lane to 7.1 ms by eight
  (4.4 times), the base's from 63.3 to 27.1 (2.3 times); synth's 512 from 308.8 to 62.4 (5.0 times), the
  base's from 1593.6 to 418.7 (3.8 times). The base's lanes spend their time in the kernel (Lua by eight
  lanes: 449.8 M kernel cycles against the head's 87.1 M; `summary.md`).
- The two SQLite commands are one large unit and a small one, so lanes past two give them nothing by either
  path. The shell's head is the full pipeline's `shell.c` (the unit the path leaves) beside the path's
  `sqlite3.c`.

## G2: a plain `-c`

`compiler FLAGS -c sqlite3.c -o sqlite3.o` on CPU 2, 11 rounds: 165.766 M user instructions by the base and
165.752 M by the head, -0.015 M (-0.009%); 69.20 M and 68.71 M user cycles (-0.71%). The plain `-c`'s
instruction count doesn't move.
