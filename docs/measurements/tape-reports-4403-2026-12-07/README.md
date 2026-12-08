# The tape path says `-Wshift-op-parentheses` itself: musl's build by its own lines (buster#4403, 2026-12-07)

[buster#4403](https://github.com/buster14a/buster/issues/4403) is the first slice of buster#3817's step 4: a unit
the tape path left for a `-Wshift-op-parentheses` warning and nothing else is compiled again by the path's
reporting variant (`c_tape_r.c`), which says the warning as clang does and writes the object, in place of the full
pipeline compiling the unit. It follows from
[one-thread-gbs-3743-2026-12-07](../one-thread-gbs-3743-2026-12-07), which found 236 of musl's 1,355 units leaving
the path for one expression of `include/endian.h`. This record is the change's measurements and its checks.

Everything timed is the Ryzen 7 9700X's (`benchpress`, Linux 6.18.50-2-lts), under its lock, one hold a run of
`scripts/stat.sh`: Release builds for `znver5`, with the default debug information, of the branch's base
`ed4b2de1c` (main) and its head `621331093` (the code measured; the branch then merged main twice and dropped its own spelling of a header beside its includer, which main's buster#4368 gave the front), side by side (`scripts/4403-build.sh`, `results/builds.txt` has the
executables' hashes). Whole fresh processes on one hardware thread (CPU 3), started by the `runset2` of
[tape-small-memory-3743-2026-12-03](../tape-small-memory-3743-2026-12-03) from the lists of
[one-thread-gbs-3743-2026-12-07](../one-thread-gbs-3743-2026-12-07) (`scripts/lists` there), objects on tmpfs. Each
list ran twice in turn: base, head, base, head (`scripts/4403-measure.sh`); a time is the median of 10 runs of a
musl list and of 20 of the others, the counters `perf stat -r`'s means over as many.

## Results

| | base `ed4b2de1c` | head `621331093` |
| --- | ---: | ---: |
| musl's 1,355 units, the comparison's lines (no `-w`) | 935.2, 936.6 ms | **752.4, 749.8 ms** (-19.7%) |
| user instructions | 6,294,494,233; 6,294,510,079 | 4,925,742,698; 4,925,807,655 |
| user cycles (first group) | 2,680.3 M; 2,710.4 M | 2,119.2 M; 2,115.3 M |
| the kernel's cycles (first group) | 2,035.8 M; 2,085.4 M | 1,735.2 M; 1,732.9 M |
| units the path left | 272 | 104 |
| the same lines with `-w` | 615.7, 616.4 ms | 611.3, 609.3 ms |
| user instructions | 3,542,871,192; 3,542,879,676 | 3,542,850,326; 3,542,825,775 |
| units the path left | 95 | 95 |
| `sqlite3.c` | 13.91, 13.79 ms | 13.73, 13.79 ms |
| user instructions | 166,042,111; 166,042,100 | 166,042,206; 166,042,209 |
| user cycles (four groups a turn) | 71.47 to 71.95 M | 71.89 to 72.24 M |
| Lua 5.4.8's 34 units | 36.72, 36.89 ms | 36.75, 36.66 ms |
| user instructions | 309,949,358; 309,949,911 | 309,950,472; 309,949,622 |
| user cycles | 142.37 to 142.65 M | 142.64 to 142.83 M |
| 100 empty units | 15.12, 15.51 ms | 15.20, 15.28 ms |
| user instructions | 18,739,472; 18,743,568 | 18,735,487; 18,740,755 |

- musl by its build's own lines is 185 ms, a fifth, faster: 168 units that the full pipeline compiled are the
  path's. Of the 236 units that left for the operator's precedence at the base, 168 are written and said by the
  path, 4 are left by the reporting variant (a token of the warning written by a macro's expansion), and the rest
  go on to what they would leave for under `-w` (a `_Complex` result or parameter, mostly) or to another warning.
  The bail logs' reasons are at each `stat-musl-*.txt`'s end.
- What is left between the head's 751 ms and `-w`'s 610 ms: each of the 168 is compiled twice by the path (the
  plain unit as far as the warning, then the reporting unit whole), and 9 units more than under `-w` go to the
  full pipeline. The two were not measured apart.
- A compile with nothing to say runs the plain unit, which has one more word (`Tape.bail_reportable`) and its
  entry one more read: `sqlite3.c` reads about 100 instructions more in 166 million, musl under `-w` 20 to 50
  thousand fewer in 3.5 billion, Lua's units the same to about a thousand in 310 million. `sqlite3.c`'s user cycles read
  0.4% higher in the head's build with the same instructions, which is inside what one placement of the code moves
  them (buster's `docs/tape-path.md`, "Where it stands": up to 1%); the times do not show it.
- The machine was not idle between holds (the load lines in each file: other sessions' queued work), which the
  lock keeps out of a hold; the musl base's first turn has one run of 973 ms against a median of 935.

## Checks

Not timings; run on the owner's desktop through `cores`, with clang 23.1.4 (buster's toolchain).

- `checks/cases.py`, `checks/mk.py`: the units of `test-tape`'s reporting section and the script that froze
  clang's standard error for each into `c_tape_report_test_cases.inc`.
- `checks/fuzz.py SEED N`: N units, each one function of a random expression of `+ - << >> * | ^ &`, casts (a
  typedef's and a keyword's), unary operators, calls, subscripts, `sizeof`, `++`, conditionals and members, with
  random blanks and tabs, in six statement shapes; each compiled by the default command and by clang, and, where
  the two print otherwise and the path wrote the object, by `--no-tape` too. `checks/fuzz.txt` has the runs.
  Seeds 1 (4,000 units), 2 and 3 (3,000 each): clang gives the shift's warning for 3,173 units, the path wrote and
  said 2,341 of them (the others leave for another warning or an error, which the fuzz makes often: an unsequenced
  `++` most of all), and in none did the path print anything the full pipeline doesn't print. In 15 units both
  paths print the same and clang prints more, which is the full pipeline's to give and not this change's:
  buster#4422 (a conditional's precedence, 14 units) and buster#4461 (`-Warray-bounds` of a pointer's index, 1).
- `checks/rundiff.py`: musl's 1,355 lines by the default command and by `--no-tape`: 0 units differ in exit status
  or standard error, 168 said by the path. `checks/objcmp.py`: every object the path wrote without `-w` is its
  object with `-w`, byte for byte (1,251 of 1,251).

## Reproduce

```sh
cd ~/buster-fast-bench/3743-opencode-gbs      # the earlier record's tree: runset2, lists, corpora
bash 4403-build.sh ed4b2de1c 621331093eb8bf6c87db5a705ee6449dd755c41c
./4403-measure.sh                             # results/4403/
```
