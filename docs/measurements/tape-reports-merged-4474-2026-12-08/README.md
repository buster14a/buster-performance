# The tape path's reporting variant on main as of buster#4474's merge (2026-12-08)

[buster#4474](https://github.com/buster14a/buster/pull/4474) (buster#4403, the first slice of buster#3817's step 4)
gives the tape path a reporting variant (`c_tape_r.c`) that says `-Wshift-op-parentheses` itself, in place of
leaving the unit to the full pipeline. [tape-reports-4403-2026-12-07](../tape-reports-4403-2026-12-07) measured the
branch against its base before it merged main. Main then took 51 commits (#4248's pragma forms, #4421, #4442,
#4456 among them) and the pull request conflicted with it; this record measures the branch merged with main
(`5bf7c3fa`) against that main (`3611296b`), the comparison the merge would make.

Everything timed is the Ryzen 7 9700X's (`benchpress`, Linux 6.18.50-2-lts), under its lock, one hold a run of
`scripts/stat.sh`, by the scripts and inputs of the earlier record: Release builds for `znver5`, with the default
debug information (`scripts/build-arm.sh`, one hold each; `results/builds.txt` has the executables' hashes, the
`results/*.build.log` their builds), whole fresh processes on one hardware thread (CPU 3), started by the
`runset2` of [tape-small-memory-3743-2026-12-03](../tape-small-memory-3743-2026-12-03) (SHA-256 `71f9fc3e…5b32`) from
the lists of [one-thread-gbs-3743-2026-12-07](../one-thread-gbs-3743-2026-12-07) (`scripts/lists` there), their
output directories moved from `/dev/shm/opencode-gbs/` to `/dev/shm/claude-4403/` with `sed`, objects on tmpfs.
Each list ran twice in turn: base, head, base, head (`scripts/measure.sh`); a time is the median of 10 runs of a
musl list and of 20 of the others, the counters `perf stat -r`'s means over as many.

## Results

| | main `3611296b` | merged `5bf7c3fa` |
| --- | ---: | ---: |
| musl's 1,355 units, the build's own lines (no `-w`) | 929.9, 927.7 ms | **732.2, 734.0 ms** (-21.0%) |
| user instructions | 6,276,542,598; 6,276,588,333 | 4,830,284,497; 4,830,288,887 |
| user cycles (four groups a turn) | 2,677.4 to 2,682.8 M | 2,067.3 to 2,071.4 M |
| the kernel's cycles | 2,039.4 M; 2,041.8 M | 1,699.2 M; 1,701.3 M |
| units the path left | 267 | 91 |
| the same lines with `-w` | 603.5, 603.8 ms | 593.6, 594.8 ms |
| user instructions | 3,447,358,210; 3,447,383,949 | 3,447,517,031; 3,447,516,693 |
| units the path left | 82 | 82 |
| `sqlite3.c` | 14.20, 13.99 ms | 13.86, 13.90 ms |
| user instructions | 166,110,029; 166,110,048 | 166,110,195; 166,110,094 |
| user cycles (four groups a turn) | 72.13 to 75.25 M | 71.53 to 71.97 M |
| Lua 5.4.8's 34 units | 37.02, 37.18 ms | 36.62, 36.75 ms |
| user instructions | 309,909,213; 309,910,508 | 309,912,195; 309,911,698 |
| 100 empty units | 15.52, 15.42 ms | 15.07, 15.25 ms |
| user instructions | 18,723,609; 18,722,188 | 18,724,116; 18,728,917 |

- musl by its build's own lines is 196 ms faster: 176 units the full pipeline compiled at main are the path's
  (267 left, 91). The bail logs' reasons are at each `stat-musl-*.txt`'s end: at main 246 units leave for an
  operator's precedence; merged, none does, 4 are left by the reporting variant (a token of the warning written by
  a macro's expansion) and the rest go on to what they leave for under `-w` (56 for a function whose result's
  type the path doesn't return) or to another warning.
- A compile with nothing to say runs the plain unit, whose change is one word (`Tape.bail_reportable`) and its
  entry's one read: `sqlite3.c` reads 46 to 166 instructions more in 166.1 million (the earlier record: about 100),
  musl under `-w` 159 thousand more in 3,447 million (0.005%), Lua's units 1 to 3 thousand more in 310 million.
  The merged build's user cycles read lower than main's on all of them in these two builds, by up to 1.3%, which is
  inside what one placement of the code moves them (buster's `docs/tape-path.md`, "Where it stands": up to 1%) and
  not the change's.
- What remains between the merged tree's 733 ms and `-w`'s 594 ms is as the earlier record says: each said unit is
  compiled twice by the path (the plain unit as far as the warning, then the reporting unit whole), and 9 units
  more than under `-w` go to the full pipeline.
- The machine was not idle between holds (each file's load lines; one `exclusive.sh` wait for another session's
  hold, `results/measure.out`), which the lock keeps out of a hold.

## Counts of the merged tree's gates

Not timings: the correctness inventory's tape rows, run in a 4-CPU cloud container (Develop, `native`, clang
23.1.8) with the frozen corpus (`tools/ci/fetch-corpus.sh`), main's build and the merged one side by side.

| row | main `3611296b` | merged `5bf7c3fa` | its pin |
| --- | ---: | ---: | ---: |
| differential, `tests/` | 663 | 665 (2 said) | 653 (main's 651 and the 2) |
| differential, c-testsuite | 198 | 198 | 198 |
| differential, musl's `src/math` | 136 | 335 (199 said) | 335 |
| `-S`, `tests/` | 662, 1 left | 664, 1 left | 652 |
| `-S`, musl's `src/` | 1,153 | 1,372 (219 said) | 1,372 |

0 files differ from `--no-tape` in each, every object is the default compile's under `--tape-pipe`, and every said
unit's warnings are `-Wshift-op-parentheses`. The same rows of the reporting variant's units (`tests/tape/reports`,
musl's `src/math`, musl's `src/` by `-S`) and `test-tape` passed in `vector` AddressSanitizer and MemorySanitizer builds (the reporting variant runs on one
thread; ThreadSanitizer's build was not run).
