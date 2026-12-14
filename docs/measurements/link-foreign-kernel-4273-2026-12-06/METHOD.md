# Method

Every timed run was on `benchpress`, the Ryzen 7 9700X (Linux 6.18.50-2-lts; transparent huge pages `enabled` at
`always`, `defrag` at `madvise`, `shmem_enabled` at `never`), inside `~/buster-fast-bench/exclusive.sh`, one hold a
line of a queue file (`scripts/queue.sh`, `scripts/queue-*.txt`), with CI's and other sessions' holds between them.
Outputs went to tmpfs (`/dev/shm`) and were deleted after each list.

## Builds

One tree of buster at main `d9e33d5440cd5b9f0311fcf25902ad2989f4c33b`, built `./build.sh --config Release` under the
lock (`scripts/build-tree.sh`, `results/build-base.*`). Each other build is that tree with one of `patches/` applied,
built incrementally in the same tree and copied out, and the tree restored (`scripts/build-variant.sh`,
`results/variant-*`: each build's log, diffstat and SHA-256).

| Build | Patch | What |
| --- | --- | --- |
| `base` | none | main |
| `a-3471048be` | `final-a.patch` | the exit and huge-page change as committed |
| `b-ec209ee0f` | `final-b.patch` | the debug sections' change as committed |
| `ab-3471048be-ec209ee0f` | `final-ab.patch` | both |
| `head-a`, `head-b`, `head-ab` | `a.patch`, `b.patch`, `ab.patch` | earlier states of the same two changes |
| `head-abc`, `head-abc2`, `head-abc3` | `abc.patch`, `abc2.patch`, `abc3.patch` | `head-ab`'s change with the mapped-output prototypes |

The commits named are the branches' heads when the final lists were built; the pull requests' later commits change
documentation and commit messages only.

## Lists and timing

`scripts/mklists.py` writes one list an input and mode from the linker comparison's lists
(`linker-comparison-2026-12-06/scripts/lists`, the clang driver's own `ld` line for each input): a line a buster build
and a line for each reference linker asked for, every configuration of a list writing the same output path, so that
one output at a time is on tmpfs and every link but a list's first writes over an existing file. `1t` lists run
`link-foreign --lanes 1` (and the others' one-thread options) pinned to CPU 2; `mt` lists run every linker with its
default threads on every CPU. bald is `--no-incremental --cache=0`, a full link. The lists are in `lists/`.

`scripts/time-one.sh` times a list in one hold with the comparison's `linkbench` (`linker-comparison-2026-12-06/scripts/linkbench.c`):
warm-up rounds, then the rounds, each round every configuration in turn with a pause after each link, and each link's
wall time, user and system time, peak resident set and exit status. It records the load, the busiest processes, the
free memory and `/proc/vmstat`'s compaction and huge-page counters before and after, in the list's `.env`.

| Lists | Warm-ups, rounds, pause |
| --- | --- |
| the C++ `-g` program | 2, 15, 50 ms |
| the 512 C objects, buster's objects, the C++ `-O2` program | 3, 21, 20 ms |
| hello, SQLite, the RAD Debugger's unit | 5, 31, 10 ms |

bald's and wild's user time and resident set in the tables are their front processes' only: both hand the link to a
child that the harness doesn't wait for separately.

`scripts/phases.sh` runs `link-foreign --time` of each buster configuration of a list, one warm-up and then 3 to 7
runs back to back, pinned as the list says.

## Experiments

- `scripts/mkadvice.py` makes the advice lists: build `head-a` twice through `/usr/bin/env`, with
  `BUSTER_TEST_HUGE_ADVICE=1` and `=0`.
- `scripts/backtoback.sh`: build `head-ab`'s one-lane C++ `-g` link by `--time` on CPU 2, back to back and 200 ms
  apart.
- `scripts/map-experiment.sh`, `map-experiment2.sh` and `map-experiment3.sh`: `--time` of the default-lanes line with
  `--lanes` 1, 2, 4 and 8 (one lane pinned to CPU 2), with `BUSTER_TEST_OUTPUT_MAP` 0 and 1, into a new file (the
  output removed first) and over the last output, 5 or 7 rounds in turn. One line a run: state, map, lanes, the whole
  link, `chunks`, `finish`.
- `scripts/readbench.c` (its header comment says what it times): 5 or 7 rounds on CPU 2 over an input's objects
  (`scripts/queue-read.txt`).
- `scripts/profile.sh`: `perf record -F 15000 -g` of five links after a warm-up.

## Reading the results

`scripts/analyze.py results/DIR` prints every list's configurations (median, minimum, maximum, CPU time, peak
resident set); `summary.md` is its output for `final`, `a`, `b` and `advice`. `scripts/summarize.py results/DIR
base,a,b,ab` prints the README's tables.
