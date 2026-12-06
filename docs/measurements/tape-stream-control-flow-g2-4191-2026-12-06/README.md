# The stream sink's control flow: is the plain `-c` what it was? (buster#4191, 2026-12-06)

G2 of [buster#3817](https://github.com/buster14a/buster/issues/3817) for
slice 1 of step 3's plan ([#4191](https://github.com/buster14a/buster/issues/4191)),
control flow in the tape generator's stream sink. The sink is a third unit
(`c_tape_stream.c`), and its hooks, the slice's nine new ones included, are
empty in the two units a plain `-c` and a `-g` compile run. This compares main
with the slice on the 9700X: the two plain units' code, and `sqlite3.c`'s
plain `-c` by each build. It is the run of
[tape-stream-slice1-g2-4191-2026-12-06](../tape-stream-slice1-g2-4191-2026-12-06)
(the first slice's) again, with the same scripts.

- base: buster main `366566561bcb02ee34e809ce36ae76f3880ecac2`, fetched from
  GitHub by commit; head: that commit with
  [scripts/slice.patch](scripts/slice.patch) applied, the slice's changes to
  `src/` (six files) as its branch had them at `086afa37`
  ([results/base.tree.txt](results/base.tree.txt),
  [results/head.tree.txt](results/head.tree.txt): the commit, the patch's
  size, the executable's hash and size).
- Each built by `./build.sh --config Release` under the host's lock, in a new
  directory ([results/build-base.log](results/build-base.log): 46 units,
  101.7 s; [results/build-head.log](results/build-head.log): 46 units,
  102.0 s).
- Then one hold of the lock ([results/hold.log](results/hold.log)): the
  objects' comparison, a warm-up compile by each build, and 21 rounds of
  `sqlite3.c` (the pinned corpus's, [results/host.txt](results/host.txt) has
  its hash) by each build's plain `-c`, base first in odd rounds and head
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
| `c_tape.c.o` | 165,684 | the same text (sha256 `04fb0ccb...`) |
| `c_tape_g.c.o` | 147,904 | the same text (sha256 `e4ce7021...`) |

- Every section of the two objects other than the debug information's has
  the same size (`size -A` without the `.debug` sections, in
  `results/*.size`: the two builds' files are equal).
- Both builds wrote the same `sqlite3.o`, byte for byte (sha256 `c9fda042...`).

## `sqlite3.c`'s plain `-c`

Medians of the 21 rounds ([summary.txt](summary.txt) has the ranges; no compile
failed):

| | base | head | head over base |
| --- | ---: | ---: | ---: |
| user instructions | 174,207,179 | 174,207,131 | -48 |
| user cycles | 72,677,207 | 72,662,509 | -0.02% |
| kernel cycles | 6,669,838 | 6,688,157 | +0.27% |
| task clock, ms | 14.31 | 14.31 | 0 |

- **The count doesn't move**: by round the head's instructions less the
  base's are a median of -46 (-356 to +2968: in round 10 the head's compile
  ran some 3000 instructions above its others).
- The user cycles are a single layout's: by round the head over the base is
  a median of -0.22% (-3.07% to +0.64%), above in 9 of the 21 rounds. The
  head's executable is 61,352 bytes larger (216,221,768 and 216,283,120: the
  sink). No placements were varied.

## The generated units

[generated/](generated) has the scratch generator of the pull request's
fourth oracle row, which is not a measurement of this host: it ran in the
session's container. `gen.py SEED COUNT DIRECTORY` writes one function a unit
(nested `if`, loops, `switch`, `goto`, `break`, `continue`, returns, and
expressions of `!`, `&&`, `||`, `?:`, comparisons, casts and calls);
`gen2.py` adds pointers as truths, constant second operands of `&&` and `||`,
constant switch values and labels inside blocks. Seeds 1 to 5 of the first and
11 to 13 of the second, 1,500 units each, through
`build/compiler test-tape-stream -w --refusals DIRECTORY/*.c`: each seed's
last line and refusal counts are in `s1.txt` to `s5.txt` and `t11.txt` to
`t13.txt`. In all, 8,154 functions taken, every one equal to the lowering's
stream; 1,627 refused. `gen2.py`'s runs exit 1 for the generator's own
invalid C (a `switch` on a pointer), which both compiles reject. An earlier
run of seed 1 found the one difference of the slice, a `switch` on a
constant, which the sink refuses since.

## Notes

- The hold was 2026-12-06 14:49:24 to 14:49:26 UTC, with a load average of
  4.44, 4.31 and 2.80 at both ends: this run's own two builds ended at 14:45
  and 14:47, and another session's measurements held the lock between them
  and before the hold. In the hold's own lists the busiest other process was
  a kernel worker at 0.1% of a CPU.
- The other session's lock-wait lines (its command's text) were removed from
  the head of `build-head.log` and `run.log`; nothing else was edited.
