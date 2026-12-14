# link-foreign header pass: prefetch section headers (buster#4393, PR buster#4512)

Main `3611296b1` against the PR's head `d2b9cb88d` on benchpress (Ryzen 7 9700X), under the lock, Release, built with
the 9700X job's clang 23.1.4 (`mk.sh`; `compilers.sha256`). Each build at eight placements of its code: as built (`0`),
`./build.sh shifts … main.c 64 448 1024 2560` (`s…`) and `… main_unit_executable.c 16 32 48` (`u…`).

The head adds two prefetches: within an object, its first 64 section headers on entry and at each batch the batch 64
sections on (point 1 of the issue); across objects, the next object's first eight section headers and the file header
of the one after it (point 2).

## Inputs (`inputs.sh`)

As foreign-reports-3453-2026-12-07's, remade here: `small` is 4,097 objects of nine sections kept from
`benchmark-foreign-gc --counts 4096 --only all --runs 1 --keep`, `hello` a static hello against glibc, `many` four
gcc `-ffunction-sections` objects of 10,013 sections (`inputs/many.txt` in `raw.tar.xz`).

## Gates (`gate.sh`, `chain.sh`; `placements2.py` gives `gates.txt`, `spread.py` gives `spread.txt`)

`link-foreign --time` on CPUs 2-9, 11 links a compiler and path a turn, the 16 compilers interleaved, 5 turns, a
turn a hold of the lock. The median over each placement's 55 links, then the median over the eight placements, in µs
(head/main, and at how many of the 8 placements head is above main):

| input, lanes | path | headers main | headers head | ratio | above | link main | link head | ratio | above |
|---|---|---|---|---|---|---|---|---|---|
| small, 1 | vector | 462 | 386 | 0.837 | 0 | 11,190 | 11,130 | 0.995 | 2 |
| small, 1 | exact | 330 | 240 | 0.727 | 0 | 10,763 | 10,694 | 0.994 | 1 |
| small, 8 | vector | 79 | 75 | 0.949 | 0 | 9,064 | 8,932 | 0.985 | 2 |
| small, 8 | exact | 58 | 52 | 0.897 | 0 | 9,175 | 8,970 | 0.978 | 1 |
| many, 1 | vector | 600 | 632 | 1.054 | 6 | 6,240 | 6,286 | 1.008 | 5 |
| many, 1 | exact | 364 | 356 | 0.977 | 5 | 7,628 | 7,627 | 1.000 | 4 |
| many, 8 | vector | 250 | 254 | 1.018 | 7 | 3,079 | 3,069 | 0.997 | 4 |
| many, 8 | exact | 72 | 72 | 1.000 | 2 | 6,212 | 6,243 | 1.005 | 6 |
| hello, 1 | vector | 134 | 136 | 1.015 | 5 | 1,310 | 1,313 | 1.003 | 4 |
| hello, 1 | exact | 141 | 148 | 1.050 | 6 | 1,584 | 1,608 | 1.015 | 7 |

## Reading

- The across-objects prefetch works where the issue expected it: the small input's header phase is 16% lower on the
  vector path and 27% on the exact path on one lane, below main at every placement, and lower on eight lanes too.
- The within-object prefetch does not help the many-sections input: its vector header phase is 5% higher on one lane
  (6 of 8 placements) and 2% on eight (7 of 8). The headers a page ahead lie in a page of the lazily mapped file that
  no load has touched yet; a software prefetch that misses the page tables is dropped, so the pass still waits on the
  first touch of each page, and the prefetches cost their slots. The spread on this input is wide (one lane, vector,
  placement 0: minimum 500/503, lower quartile 544/537, median 615/625 µs).
- hello's differences (1.5 to 5% in the header phase, up to 1.5% in the link on the exact path) are within its spread
  (exact headers at placement 0: lower quartile 119/124 µs).
- The issue's gate (header phase and link at or below main on each input) is met on `small` and not on `many` or
  `hello`.

## Second round: the within-object prefetch dropped (`6cac7b5d2`)

The PR's revision keeps the across-objects prefetch alone. Its build at the same eight placements (`chain2.sh`;
`compilers2.sha256`) against main's builds above, the same five gates (`g2-*`), and hello again with 15 turns
(`g3-hello-1`, 165 links a compiler and path); `gates2.txt`, `spread2.txt`, `raw2.tar.xz`:

| input, lanes | path | headers main | headers head | ratio | above | link ratio | above |
|---|---|---|---|---|---|---|---|
| small, 1 | vector | 476 | 378 | 0.794 | 0 | 0.994 | 2 |
| small, 1 | exact | 326 | 235 | 0.722 | 0 | 0.995 | 2 |
| small, 8 | vector | 607 | 602 | 0.991 | 0 | 0.985 | 4 |
| small, 8 | exact | 54 | 49 | 0.899 | 0 | 0.968 | 3 |
| many, 1 | vector | 616 | 638 | 1.035 (mean 1.000) | 4 | 0.994 | 3 |
| many, 1 | exact | 368 | 362 | 0.985 | 2 | 1.001 | 5 |
| many, 8 | vector | 252 | 250 | 0.996 | 1 | 0.974 | 3 |
| many, 8 | exact | 71 | 72 | 1.007 | 3 | 1.014 | 4 |
| hello, 1 (5 turns) | vector | 126 | 133 | 1.060 | 7 | 1.021 | 7 |
| hello, 1 (5 turns) | exact | 140 | 140 | 0.996 | 4 | 1.019 | 6 |
| hello, 1 (15 turns) | vector | 131 | 132 | 1.004 (mean 1.020) | 6 | 0.999 (mean 1.007) | 6 |
| hello, 1 (15 turns) | exact | 141 | 141 | 1.000 | 3 | 0.994 | 2 |

- small keeps its gain (header phase 0.79 vector, 0.72 exact on one lane, at every placement).
- many's vector header phase is now at main's: median 1.035 but mean 1.000 over the placements, above main at 4 of
  8, where the first round's was above at 6 of 8; the link is 0.994 on one lane and 0.974 on eight.
- hello's five turns put the vector path 6% above main in the header phase, the longer run 0.4% (mean 2%), with the
  link at 0.999 (mean 1.007): a few microseconds in 130, above main at 6 of 8 placements, within its spread (lower
  quartiles 109 and 110 µs) but leaning the same way. hello's objects are six command-line ones and the C library's
  members, whose bytes the lookahead doesn't know until they load, so it asks for little there.
- On eight lanes the small input's header phase is 600 µs in this round for both builds, where the first round's was
  about 80: its `open` and `arguments` steps grew alike, which the two builds share; the comparison is within the round.

## Files

`raw.tar.xz` (first round) and `raw2.tar.xz` (second): every link's `--time` output (`g-*/…-vector.txt`, `…-scalar.txt`), the lock logs, the inputs' arguments
and the build logs. The only other busy processes the lock saw were this record's own `sha256sum` (0 s) and a `git`
(4 s), as the lock was taken for a build.

---
Agent session: [private session](https://claude.ai/code/session_01NNmNQvVASu6HxRYJ73q6md)
Model: Anthropic / claude-opus-5-5
