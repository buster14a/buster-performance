# The stream sink's places: is the plain `-c` what it was? (buster#4191, 2026-12-06)

G2 of [buster#3817](https://github.com/buster14a/buster/issues/3817) for
slice 2 of step 3's plan ([#4191](https://github.com/buster14a/buster/issues/4191)),
places in the tape generator's stream sink, pull request
[buster#4328](https://github.com/buster14a/buster/pull/4328). The sink is a
third unit (`c_tape_stream.c`), and its hooks, the slice's five new ones
included, are empty in the two units a plain `-c` and a `-g` compile run. This
compares main with the slice on the 9700X, the run of
[tape-stream-control-flow-g2-4191-2026-12-06](../tape-stream-control-flow-g2-4191-2026-12-06)
(slice 1's) again with the same scripts. It also keeps the generator and the
fixture scripts the slice was checked with.

- base: buster main `044f2d2e358639e4b04224a0d8e7bf89e204dbe4`, fetched from
  GitHub by commit; head: that commit with [scripts/slice.patch](scripts/slice.patch)
  applied, the slice's changes to `src/` (seven files) as its branch had them
  at `de92ff85` ([results/base.tree.txt](results/base.tree.txt),
  [results/head.tree.txt](results/head.tree.txt)).
- Each built by `./build.sh --config Release` under the host's lock, in a new
  directory ([results/build-base.log](results/build-base.log),
  [results/build-head.log](results/build-head.log)).
- Then one hold of the lock ([results/hold.log](results/hold.log)): the
  objects' comparison, a warm-up compile by each build, and 21 rounds of
  `sqlite3.c` (the pinned corpus's) by each build's plain `-c`, base first in
  odd rounds and head first in even ones, each one process under
  `perf stat -e instructions:u,cycles:u,cycles:k,task-clock` on CPU 2.
- [scripts/g2.sh](scripts/g2.sh) is the run; [scripts/summarize.py](scripts/summarize.py)
  makes [summary.txt](summary.txt) from [results/rounds.txt](results/rounds.txt).

## The code is the same

[results/objects.txt](results/objects.txt): `objdump -d -r --no-show-raw-insn`
of each build's object, less its first two lines.

| unit | lines of disassembly | base and head |
| --- | ---: | --- |
| `c_tape.c.o` | 168,174 | the same text (sha256 `2bc49284...`) |
| `c_tape_g.c.o` | 148,597 | the same text (sha256 `376a1944...`) |

- Every section of the two objects other than the debug information's has the
  same size (`results/*.size`).
- Both builds wrote the same `sqlite3.o`, byte for byte (sha256 `c9fda042...`).

## `sqlite3.c`'s plain `-c`

Medians of the 21 rounds ([summary.txt](summary.txt) has the ranges; no compile
failed):

| | base | head | head over base |
| --- | ---: | ---: | ---: |
| user instructions | 175,534,830 | 175,534,833 | +3 |
| user cycles | 73,435,855 | 73,518,837 | +0.11% (by round: median -0.17%, -1.06% to +1.23%) |
| kernel cycles | 6,575,658 | 6,612,398 | +0.56% |
| task clock, ms | 14.48 | 14.47 | -0.07% |

The plain units being the same code, these are the run's noise: the slice
changes nothing a plain `-c` runs except the driver's test of the stream
reader's pointer, which slice 1 already had.

## The slice's other checks (cloud container, not timings)

- [generated/gen3.py](generated/gen3.py): slice 1's `gen.py` with places
  (pointers, members, indexing, `&`, updates, commas): `gen3.py SEED COUNT DIR`,
  then `build/compiler test-tape-stream -w DIR/*.c`. Its first 1,500 units
  found 11 different and 19 invalid functions at the handoff's head; the two
  causes are reduced in [generated/reduced-comma-start.c](generated/reduced-comma-start.c)
  (a conversion of the operand under a comma put after the comma's discarded
  call) and [generated/reduced-pending-start.c](generated/reduced-pending-start.c)
  (a conditional on an object not read yet, under a late conversion).
  [generated/reduce.py](generated/reduce.py) is the reducer used
  (`reduce.py IN.c OUT.c`, keeping the failure's kind).
- After the fix, at `de92ff85`: seeds 1 to 8 (12,000 units) 8,560 taken, all
  equal, on the Develop and the Release builds; seeds 1 to 4 on the
  `BUSTER_SANITIZER=address` Release build, clean. Slice 1's `gen.py` and
  `gen2.py` (seed 11): all equal.
- A function of 512 hidden-local owners is taken, one of 513 refused; four
  functions of 500 in one unit are all taken.
- [fixtures/](fixtures/): how `tests/tape-stream/places.c`, `updates.c` and
  `commas.c` were made from the handoff probes
  ([tape-stream-places-wip-4191-2026-12-06](../tape-stream-places-wip-4191-2026-12-06)):
  `collect.py` renames the probes' declarations apart, `keep.sh` keeps a
  function that clang compiles silently alone and the sink takes equal alone;
  `hand.c` is the hand-written commas.
