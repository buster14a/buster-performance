# Tape's objects through the foreign-object link, against today's link (buster#3817, step 2)

2026-12-05, on the 9700X under its lock, one Release build of buster main `fe606dc7`
(`results/buster.commit`, `results/build.log`). #3817's design sends an executable's tape image "into the linker
by the path that reads foreign objects, measured against today's link before it is chosen". This is that
measurement, before any driver change: the two links exist already, as separate commands.

## What was run

For four programs (`scripts/programs.sh`: `hello.c`; Lua 5.4.8's 33 units with `-lm -ldl`; SQLite's shell,
`shell.c sqlite3.c -lm`; `speedtest1.c sqlite3.c -lm`), one lock hold a program (`scripts/link-job2.sh`), a
warm-up round and 11 timed rounds of these commands, their order rotating each round, each in an empty tmpfs
directory, through `runlist` (the wall time is from spawn to wait) inside `perf stat` inside `taskset`:

| name | command | what it is |
|---|---|---|
| `today.N` | `compiler --lanes N FLAGS units.c... LIBS -o program` | today's command: the full pipeline's units, then its own (direct) link |
| `todayc.N` | `compiler --lanes N FLAGS -c units.c...` | the same units without the link (`--no-tape` for hello's one unit) |
| `tapec` | `compiler FLAGS -c unit.c -o unit.o`, a process a unit | the tape path's compiles, on CPU 2 |
| `ltape.N` | `compiler --lanes N units.o... LIBS -o program` | tape's objects through the foreign-object link |
| `lfull.N` | the same with the full pipeline's objects | the foreign-object link of today's objects |

N is 1 (CPU 2), 2, 4 and 8 (CPUs 0-7). `lists/` has each command as it ran. After the rounds, one
`--time-stages` run of `today`, `ltape` and `lfull` by 1 and 8 lanes (`*.stages`: the direct link is the stages
code-atoms, debug, publish-data, runtime, executable, write and release; the foreign-object link is inside
`release`, with its objects' opening in `lanes`).

`results/link/PROGRAM/` has each round's `*.wall.N` (runlist's), `*.perf.N` (perf stat's) and `*.status.N`,
`objects.log` (each unit's object by each path and its `.comment`), `tape.bails` (the units the tape path left:
`shell.c` alone, for a `-Wconstant-conversion` warning, so its "tape" object is the full pipeline's) and `hold.log`
(the host before and after). Empty files (the runs' empty standard errors) are left out. `summary.md` is
`scripts/summarize.py results 11`: medians of rounds 1 to 11.

The first run's Lua lists for `today.N` and `todayc.N` were broken at the newlines of the source list (each ran
`compiler ... lapi.c` alone and failed); `scripts/link-job.sh` is that script as it ran, `link-job2.sh` the fix, and
Lua's numbers here are the second job's (`rerun.log`), its outputs' checks the second's (`results/check`; the
first's, without Lua's `today` program, are `results/check-first`).

## The link alone (ms)

| program | lanes | today's link: `today` − `todayc`, median of the rounds' differences | today's link's stages (one run) | `ltape`: foreign-object link of tape's objects, a process, median [min, max] | its stages (one run, without the process's start) | `lfull`, median |
|---|---:|---:|---:|---:|---:|---:|
| hello | 1 | 0.235 | 0.137 | 0.629 [0.613, 0.727] | 0.367 | 0.599 |
| hello | 8 | 0.214 | 0.127 | 1.112 [0.853, 1.307] | 0.467 | 1.123 |
| lua | 1 | 1.887 | 1.113 | 1.291 [1.239, 1.371] | 0.918 | 1.157 |
| lua | 8 | 1.559 | 0.965 | 1.725 [1.553, 1.920] | 0.998 | 1.601 |
| shell | 1 | 2.065 | 1.895 | 1.804 [1.673, 1.852] | 1.204 | 1.811 |
| shell | 8 | 0.774 | 1.827 | 2.376 [2.111, 2.681] | 1.431 | 2.263 |
| speedtest1 | 1 | 1.876 | 1.502 | 1.371 [1.327, 1.607] | 0.897 | 1.483 |
| speedtest1 | 8 | 0.866 | 1.369 | 1.659 [1.537, 1.932] | 0.951 | 1.927 |

- By its stages, the foreign-object link of tape's objects takes 0.90 to 1.20 ms for Lua, the shell and speedtest1
  by one lane, where today's link takes 1.11 to 1.90 ms: it is the faster of the two there, and by 8 lanes it is
  equal for Lua (1.00 against 0.97) and faster for the two SQLite programs.
- For hello it is the slower: 0.37 ms against 0.14 by one lane (0.47 against 0.13 by 8). The foreign-object link
  opens and reads the C runtime's files at each link; today's link binds against the runtime it has baked.
- As a process of its own, start included, `ltape.1` is still under today's link's share of its command for the
  three programs (1.29, 1.80 and 1.37 ms against 1.89, 2.07 and 1.88) and over it for hello (0.63 against 0.24).
- Tape's objects cost the foreign-object link what the full pipeline's do (`ltape` against `lfull`: within 0.13 ms
  either way).
- The 8-lane differences `today` − `todayc` of the two SQLite programs are differences of two 120 to 146 ms
  commands whose rounds vary by more than the link; the stages are the better reading there.

## The whole command, as it would be (ms, medians)

The tape path's compiles (`tapec`, a process a unit, one CPU) and the foreign-object link of their objects
(`ltape.1`, a process), summed, against today's command. The sum has a process's start more than a command that
does both would, and compiles its units one after another:

| program | `tapec` + `ltape.1` | `today.1` | `today.8` |
|---|---:|---:|---:|
| hello | 0.771 + 0.629 = 1.400 | 1.789 | 2.127 |
| lua | 39.168 + 1.291 = 40.459 | 64.833 | 28.449 |
| shell | 56.336 + 1.804 = 58.140 | 185.579 | 146.424 |
| speedtest1 | 16.096 + 1.371 = 17.467 | 134.847 | 121.962 |

(Lua by 8 lanes is where the units' lanes matter: the 33 processes one after another are slower than today's 8
lanes. The several-file measurement has the tape path's units on lanes.)

## The programs run alike

`results/check/check.log` (`scripts/check-job.sh`): hello's output, five Lua scripts' outputs, a query through the
shell and speedtest1's verification hash are the same for today's program, the one linked from tape's objects and
the one from the full pipeline's objects through the foreign-object link.

## Reading

Tape's objects through the foreign-object link are not slower than today's link for the three real programs, and
are slower by about 0.23 ms for a one-file hello, whose whole command would still be faster than today's (1.40 ms
as two processes against 1.79). The driver change takes #3817's route.
