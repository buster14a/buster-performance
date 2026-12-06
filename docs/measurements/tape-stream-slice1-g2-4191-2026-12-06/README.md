# The stream sink's first slice: is the plain `-c` what it was? (buster#4191, 2026-12-06)

G2 of [buster#3817](https://github.com/buster14a/buster/issues/3817) for
[buster#4264](https://github.com/buster14a/buster/pull/4264), the first slice
of step 3 ([#4191](https://github.com/buster14a/buster/issues/4191)): the tape
generator's stream sink is a third unit (`c_tape_stream.c`), and its hooks are
empty in the two units a plain `-c` and a `-g` compile run. This compares main
with the pull request's head on the 9700X: the two plain units' code, and
`sqlite3.c`'s plain `-c` by each build.

- base: buster main `d197117bc31556e047d5f00ab7b330d3ccbbb33e`; head: the pull
  request's `00d2c7ada62066de89c6b10be7391d8f783dbfa3` (main merged in). Both
  fetched from GitHub by commit, clean trees ([results/base.tree.txt](results/base.tree.txt),
  [results/head.tree.txt](results/head.tree.txt): the commit, the count of
  changed files, the executable's hash and size).
- Each built by `./build.sh --config Release` under the host's lock
  ([results/build-base.log](results/build-base.log): 13 units compiled over
  that tree's earlier builds of main, 98.7 s;
  [results/build-head.log](results/build-head.log): 46 units, its build
  directory configured afresh, 101.4 s).
- Then one hold of the lock ([results/hold.log](results/hold.log)): the
  objects' comparison, a warm-up compile by each build, and 21 rounds of
  `sqlite3.c` (the pinned corpus's 3.53.2, [results/host.txt](results/host.txt)
  has its hash) by each build's plain `-c`, base first in odd rounds and head
  first in even ones. A compile is one process under
  `perf stat -e instructions:u,cycles:u,cycles:k,task-clock` on CPU 2, with
  `taskset` outside `perf stat`.
- [scripts/g2.sh](scripts/g2.sh) is the run; [scripts/summarize.py](scripts/summarize.py)
  makes [summary.txt](summary.txt) from [results/rounds.txt](results/rounds.txt).

## The code is the same

[results/objects.txt](results/objects.txt): `objdump -d -r --no-show-raw-insn`
of each build's object, less its first two lines (the file's name).

| unit | lines of disassembly | base and head |
| --- | ---: | --- |
| `c_tape.c.o` | 157,473 | the same text (sha256 `e288ce61...`) |
| `c_tape_g.c.o` | 144,409 | the same text (sha256 `6bc65546...`) |

- Every section of the two objects has the same size but the debug
  information's (`size -A`, [results/host.txt](results/host.txt)):
  `.debug_line` and `.debug_info` differ by 2 and 3 bytes in `c_tape.c.o`, and
  `.debug_info` by 3 in `c_tape_g.c.o`: where the sources' line numbers are,
  which the hooks' lines move.
- Both builds wrote the same `sqlite3.o`, byte for byte (sha256 `085470af...`).

## `sqlite3.c`'s plain `-c`

Medians of the 21 rounds ([summary.txt](summary.txt) has the ranges; no compile
failed):

| | base | head | head over base |
| --- | ---: | ---: | ---: |
| user instructions | 173,389,409 | 173,389,342 | -67 |
| user cycles | 73,092,994 | 73,505,565 | +0.56% |
| kernel cycles | 6,703,439 | 6,744,420 | +0.61% |
| task clock, ms | 14.43 | 14.49 | +0.42% |

- **The count doesn't move**: by round the head's instructions less the
  base's are a median of -66 (-3015 to +2898: rounds 9 and 18, where one build's
  compile ran some 3000 instructions above its others).
- The user cycles are a **single layout's**: by round the head over the base
  is a median of +0.79% (-3.98% to +2.34%), above in 16 of the 21 rounds. The
  tape units' code is the same and so are the instructions, so this is where
  the code sits, not what it is: the head's executable is 2,090,328 bytes
  larger (212,819,072 and 214,909,400: the stream unit), and the guide's
  figure for the same code over placements on this host is up to 2% either
  way (`docs/commands/build.md`, "`./build.sh shifts`"). No placements were
  varied here.

## Notes

- The hold was 2026-12-06 06:31:09 to 06:31:11 UTC, with a load average of
  6.51, 5.05 and 4.43 at both ends: the lock had just passed from another
  session's build, and this run's own head build ended at 06:26. In the
  hold's own lists the busiest other process was a CI runner's worker at 1.0%
  of a CPU, then kernel workers at 0.2 to 0.3%.
- Other sessions' lock-wait lines were removed from `build-head.log` and
  `run.log`; nothing else was edited.
- Two earlier attempts of this run, at 00:40 and 01:18 UTC, measured nothing:
  the host's `/home` (btrfs) was out of metadata space, and a `git checkout`
  and then a build stopped at a rename with `No space left on device`. The
  filesystem was the same at this run (1 MiB unallocated, metadata 5.49 of
  6.01 GiB, in `results/host.txt`); its builds went through.
