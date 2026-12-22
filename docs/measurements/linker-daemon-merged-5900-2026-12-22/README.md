# buster-ld's daemon patches links that merge (buster#5900), 2026-12-22

[buster#6050](https://github.com/buster14a/buster/pull/6050) lets the daemon patch an edit in a link with `--merge-strings`
or `--dedup-unwind`, which it linked in full before: 70 ms for one of 512 C objects, against 0.5 with the default options
([the design's record](../link-foreign-maps-5846-2026-12-22)). #5900 asks that:

- the same edit with both options takes at most 1.1 times the default options' in the same run;
- one letter of a literal takes at most 0.2 ms more;
- a cached link takes at most 3 MB more on each of the five large inputs;
- and #5846's design that default links stay within +1% of main's, at the upper end of the 95% interval.

## Result

- **Whole links by default:** all ten rows are within main's; the highest upper end is +0.77%.
- **One letter:** at most 0.088 ms more, 0.112 at the interval's upper end. Met.
- **Memory:** at most 2.8 MB more. Met.
- **Text and frame edits:** the medians over all four holds are 0.97 to 1.07 times the default options'. For seven of the eight
  rows the interval's upper end is below 1.1 as well. For a frame edit of the 512 C objects it is not: 1.067 [1.024, 1.129],
  0.037 ms more. By hold its medians were 1.048, 1.091, 1.058 and 1.102. So its median is within the limit, and the interval
  does not exclude 1.1.

Holds c and d of the edits were added after a and b, whose pooled intervals passed 1.1 in three rows. Their number and size, and
that they would be the last, were fixed before they ran. All four are pooled.

### Edits through the daemon

One object rewritten in place at an equal size, then relinked: ms from the client's start to its exit, default lanes,
medians. "Text" is a byte of a function, "frame" one of an FDE's instructions, "letter" one of a string literal. Frame edits of the C++
objects aren't here: most are full links by default too, since their frames lose dropped COMDAT functions' records (#5998).

| Edit | Input | main, default | here, default | here, both | both / default | both - default, ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| text | 512 C objects | 0.450 | 0.426 | 0.412 | 0.967 [0.925, 1.005] | -0.014 [-0.032, +0.002] |
| text | 512 C objects, `-g` | 0.431 | 0.434 | 0.434 | 1.001 [0.965, 1.037] | +0.000 [-0.016, +0.017] |
| text | buster's 45 objects | 0.350 | 0.344 | 0.340 | 0.988 [0.949, 1.047] | -0.004 [-0.019, +0.015] |
| text | 128 C++ objects | 0.357 | 0.358 | 0.347 | 0.969 [0.911, 1.028] | -0.011 [-0.031, +0.010] |
| text | 128 C++ objects, `-g` | 0.522 | 0.510 | 0.521 | 1.021 [0.998, 1.050] | +0.011 [-0.002, +0.025] |
| frame | 512 C objects | 3.805 | 0.542 | 0.579 | 1.067 [1.024, 1.129] | +0.037 [+0.013, +0.067] |
| frame | 512 C objects, `-g` | 3.853 | 0.594 | 0.580 | 0.976 [0.938, 1.020] | -0.014 [-0.038, +0.011] |
| frame | buster's 45 objects | 1.456 | 0.360 | 0.370 | 1.028 [0.988, 1.076] | +0.010 [-0.004, +0.026] |
| letter | 512 C objects | 0.422 | 0.415 | 0.503 | 1.213 [1.158, 1.272] | +0.088 [+0.066, +0.111] |
| letter | 512 C objects, `-g` | 0.430 | 0.409 | 0.490 | 1.199 [1.136, 1.282] | +0.081 [+0.054, +0.112] |
| letter | buster's 45 objects | 0.253 | 0.252 | 0.332 | 1.313 [1.270, 1.356] | +0.079 [+0.069, +0.088] |
| letter | 128 C++ objects | 0.381 | 0.366 | 0.373 | 1.018 [0.973, 1.078] | +0.007 [-0.011, +0.028] |
| letter | 128 C++ objects, `-g` | 0.557 | 0.538 | 0.548 | 1.018 [0.984, 1.058] | +0.010 [-0.007, +0.030] |

By default a frame edit was 3.8 ms on main for the C program: each record searched the whole `.eh_frame_hdr`. Now each changed
section scans it once.

### Whole links

| Input | Lanes | main, ms | here, ms | Default options (limit +1%) | main, both | here, both | Both options |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 512 C objects | one | 42.16 | 42.25 | +0.22% [-0.21, +0.54] | 44.59 | 44.50 | -0.19% [-0.41, +0.10] |
| 512 C objects | default | 16.25 | 16.19 | -0.33% [-0.80, +0.12] | 17.30 | 17.29 | -0.09% [-0.52, +0.39] |
| 512 C objects, `-g` | one | 64.26 | 64.30 | +0.06% [-0.32, +0.40] | 67.03 | 67.03 | -0.01% [-0.33, +0.32] |
| 512 C objects, `-g` | default | 25.33 | 25.31 | -0.05% [-0.59, +0.59] | 26.39 | 26.20 | -0.71% [-1.19, -0.20] |
| buster's 45 objects | one | 50.39 | 50.29 | -0.22% [-0.88, +0.18] | 54.99 | 54.97 | -0.03% [-0.50, +0.41] |
| buster's 45 objects | default | 23.80 | 23.76 | -0.18% [-0.83, +0.46] | 25.47 | 25.39 | -0.34% [-1.13, +0.42] |
| 128 C++ objects | one | 28.94 | 28.95 | +0.04% [-0.09, +0.17] | 29.20 | 29.16 | -0.12% [-0.25, +0.06] |
| 128 C++ objects | default | 10.39 | 10.32 | -0.64% [-1.16, -0.03] | 10.54 | 10.52 | -0.14% [-0.62, +0.48] |
| 128 C++ objects, `-g` | one | 152.28 | 152.36 | +0.05% [-0.94, +0.77] | 153.90 | 153.52 | -0.25% [-1.41, +0.48] |
| 128 C++ objects, `-g` | default | 52.76 | 52.66 | -0.18% [-0.56, +0.16] | 53.40 | 53.22 | -0.34% [-0.74, +0.15] |

### A cached link's memory

By the daemon's own count (`daemon_entry_measure`), KB more with both options than with the default ones (`scripts/mem3.sh`, a
throwaway build of `e2d1b392ce` that prints it; later commits keep nothing more): 512 C objects 2,243, with `-g` 2,307, buster's 45 objects 2,841, 128 C++ objects 177, with
`-g` 198. Before the merge's tables went back it was 5,307 and 5,977 for the C program and buster's.

## A string's look-up

A changed string must not be in the pool already. Looking for it by its first and last letter took 0.2 to 0.27 ms on the 512 C
objects, over the limit: their strings begin, end and are as long alike, so that nearly all of them were compared one by one.
`scripts/has.c` times six ways on the two real pools, in cycles on a pinned core (`has.txt`). By the letter that changed, in its
place: 130,000 cycles for the 1.7 MB pool in that run (123,000 in an earlier one), from 616,000.

## What was run

- **Base:** main `b5111f0886`. **Head:** `5ab4e40f08`, the PR's last commit that changes the linker. Both built for znver5 with
  CI's toolchain in a container and shipped. `scripts/pad4.sh` links the same object again at four 16-byte offsets of the code
  in a 64-byte line, and of its read-only data in a page; the edits use the first.
- **Edits:** `scripts/edits.sh`, four holds of 3 pairs of fresh daemons an edit and 30 rounds each. A round does the edit
  for main's build and for this branch's with the default options and with both, in a new order (`scripts/edits3.c`). Each
  daemon holds at most two links, since it keeps 512 MB of them. Every last output was a fresh link's.
- **Whole links:** `scripts/hold.sh`, two holds an input, each round every configuration once in a new order.
- **Statistics:** `scripts/pool.py` and `scripts/whole.py`: medians, and 95% intervals from resampling the rounds.

## Checks

- `tests/foreign/daemon.c`: 42 edits by rows, each case and fallback of #5900, against a fresh link's bytes, and undone again.
  `scripts/faults.py` plants 28 faults on the last commit, one at a time, and it fails on all of them (`faults.txt`).
- `scripts/fuzz.py`: random edits of five or six objects of each large input, one or two at a time, each output against a fresh
  link's bytes. 12 rounds on the last commit: 2,187 edits, 1,299 patched, none different (`fuzz.txt`); as many on the
  one before it.
- Memory, Address and ThreadSanitizer: `test-foreign`, `test-executable` and the daemon's test (`sanitizers.txt`).

The Python here is for this record alone.
