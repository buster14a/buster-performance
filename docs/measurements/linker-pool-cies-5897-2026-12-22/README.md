# Pooling CIEs in the executable writer (buster#5897), 2026-12-22

[buster#5933](https://github.com/buster14a/buster/pull/5933) replaces the pass that copied the whole link to drop
repeated CIEs (`--dedup-unwind`) with pooling as the writer lays `.eh_frame` out. This record holds its gate on the
9700X. #5897 asks that:

- pooling costs at most 0.5 ms on one lane and 0.3 ms on default lanes over the default options;
- default links stay within +1% of main's, at the upper end of the 95% interval;
- `.eh_frame` is lld's size.

## Result

**All three are met on all five inputs.** Pooling's limit is on its measured cost; on one lane its upper bounds for
buster's own objects and the C++ program with `-g` are above 0.5 ms.

Whole processes, wall time, ms. "Default" is this PR against main without the option; "pooling" is this PR with
`--dedup-unwind` against this PR without it.

| Input | Lanes | main | this PR | Default, 95% (limit: up to +1%) | Pooling, ms, 95% (limit: 0.5 / 0.3) |
| --- | --- | ---: | ---: | ---: | ---: |
| 512 C objects, `-O2` | one | 60.70 | 60.59 | −0.18% [−0.45, +0.10] | +0.28 [+0.09, +0.45] |
|  | default | 24.62 | 24.70 | +0.32% [−0.12, +0.69] | −0.01 [−0.10, +0.10] |
| 512 C objects, `-O2 -g` | one | 85.47 | 85.50 | +0.03% [−0.22, +0.27] | +0.14 [−0.07, +0.38] |
|  | default | 33.80 | 33.84 | +0.12% [−0.64, +0.81] | +0.07 [−0.18, +0.27] |
| buster's 45 objects, static `-g` | one | 58.86 | 58.84 | −0.04% [−0.65, +0.76] | +0.39 [−0.07, +0.68] |
|  | default | 29.04 | 29.15 | +0.38% [−0.11, +0.87] | +0.05 [−0.08, +0.19] |
| 128 C++ objects, `-O2` | one | 43.55 | 43.62 | +0.15% [−0.28, +0.65] | −0.11 [−0.33, +0.12] |
|  | default | 22.97 | 22.81 | −0.68% [−1.32, −0.14] | +0.01 [−0.11, +0.16] |
| 128 C++ objects, `-O2 -g` | one | 172.94 | 172.31 | −0.36% [−0.60, −0.10] | +0.35 [−0.00, +0.59] |
|  | default | 66.34 | 66.32 | −0.03% [−0.30, +0.29] | +0.09 [−0.16, +0.32] |

The old pass cost 22.6 to 23.9 ms on one lane and 38.2 to 38.6 on default lanes for the C programs, and 8.7 and 13.4
for the C++ program at `-O2` (`results/before-the-harness-fixes`, `old` against `base-16`; those runs' faults, below,
are small beside that).

`.eh_frame` is lld's size on all five (`results/outputs-*.txt`; the C++ programs' 259 CIEs become 2, where the old pass
removed none), one lane and eight write the same bytes, the default outputs are main's byte for byte, and every output
runs as main's does.

## What was run

- **Base:** main `229bb5280e` (its linker's sources are the same at the main merged into the PR). **Head:** `0cd11de5b`.
  Both built for znver5 with CI's toolchain in a container and shipped; `scripts/pad4.sh` links the same object again
  with 16, 32, 48 and 64 bytes before its code, so that both builds are timed at every 16-byte offset in a 64-byte line.
- **Inputs:** #4273's five: 512 C objects and 128 C++ objects, each at `-O2` and `-O2 -g`, and buster's own 45 objects,
  static, `-g`.
- **Runs:** `scripts/hold6.sh` under the machine's lock, at most 118 s a hold. Each round runs every configuration once in
  a new order (`scripts/gate6.c`). One lane is pinned to CPU 2.
- **Statistics:** `scripts/ci.py`: medians over the rounds at each offset, their ratios averaged over the four offsets,
  and 95% intervals from resampling the rounds.
- **Rounds were added to two inputs after seeing their first results:** the C++ program with `-g`, whose first run lacked
  pooled links on default lanes and had 17 rounds on one, and the 512 C objects, whose first run had an upper bound of
  +1.02% on default lanes. After three runs the C++ program's pooling read +0.62 ms on one lane, so `scripts/hold10.sh`
  ran that comparison alone twice more. The table combines all of an input's rounds; none was left out.

## Faults of the earlier runs

The runs before these gave numbers that weren't the linker's. Their summaries are in `results/before-the-harness-fixes`.

- **An output file for each configuration.** Its pages' places in memory stay for the whole hold, so more rounds don't
  average them out: the phase that writes the file read 59.8 to 67.8 ms across twelve equal builds of one input. Dealt
  out by position in the shuffled round, 65.5 to 66.0.
- **Waiting on the link's own CPU.** A one-lane link leaves its memory to a helper process, which competed with the harness
  for the pinned CPU, and 2.5 to 4 ms landed in the wall time of some runs: 114 of 180 for main and 166 of 180 for the PR
  on one input. With the harness on another core, 0 of 204.
- **Three code offsets, two of them the same modulo 64.** The conversion's exports phase takes 0.2 ms longer at one of
  the four offsets, main's and the PR's alike.

They also hid a real cost: buster's own link paid 0.7 ms on one lane for a pass over all its fixups, started by
`crtbeginT.o`'s symbol for its empty `.eh_frame`. `0cd11de5b` skips empty sections. The pass still runs, for about 0.3 ms,
where an object has a symbol for an `.eh_frame` with bytes, as two of buster's do.

## Found on the way

`foreign_link_symver_scan` is the function whose time depends on its offset (`results/synth_o-perf`: main's linker at the
offsets of `base-16` and `base-64`, `scripts/perf9.sh`). What it does costs far more than where it lands: it walks every
object's defined global names from up to three places in a link. [buster#5955](https://github.com/buster14a/buster/issues/5955)
is about it. The same linker without that walk (`scripts/hold11.sh`,
`results/*-scan`; the inputs have no versioned names, and in a container the outputs were the same bytes), default options:

| Input | Lanes | As it is, ms | Without the scan, ms | 95% |
| --- | --- | ---: | ---: | ---: |
| 512 C objects, `-O2` | one | 61.4 | 57.9 | −5.7% [−6.2, −5.4] |
|  | default | 25.0 | 20.7 | −17.1% [−18.6, −15.1] |
| 128 C++ objects, `-O2` | one | 44.3 | 38.7 | −12.7% [−13.7, −12.1] |
|  | default | 23.0 | 17.0 | −25.8% [−28.0, −23.4] |

## Other checks

`scripts/frames.py` compares every FDE of two outputs by where its fields point; `exc.sh` runs exceptions through pooled
frames in four kinds of output, on one lane and four, and an output written in order; `matrix.sh` links with
`--merge-strings` and `--no-eh-frame-hdr`; `mutants.py` plants 16 faults and runs the tests on each. Those four ran in a
container. The Python here is for this record alone.
