# S0: ceilings and defaults for SPMD in `buster-wf-opt`, measured before any of it is built (2026-12-22)

Part of [buster#5520](https://github.com/buster14a/buster/issues/5520). A new pass, K-Gang, is to turn loops written in SPMD C, and
ISPC code, into AVX-512. This record measures on the Ryzen 7 9700X what such a pass can reach and which defaults it should have, with
hand-written stand-ins for its output. No compiler code exists yet.

**Everything down to "Results" was pushed before the timings that count,** with the kernels, inputs, seeds, rules and predictions.

## How it is measured

- **Arms.** `clang -O3` on the plain loops (`plain.c`); a **model of K-Gang's output** (`model.c`, `model.inc`); hand-scheduled code
  (`hand.c`, and buster's `hand_matmul_f32`); and ispc 1.32.0 (`kernels.ispc`), Debian's build on LLVM 23.1.
- **The model** does one gang a turn, with masks and one accumulator a lane, and fuses where the plain loop does. It doesn't unroll,
  add accumulators, interchange or block. It is compiled at `-O2` with clang's vectorizer and unroller off.
- **Two builds.** `v4` is `x86-64-v4` and ispc's `avx512skx-x16/32/64`. `znver5` is `-march=znver5` and ispc's `avx512icl-x16/32/64` with
  `--cpu=znver5`. All host code is by clang 23.1.8.
- **Numbers.** User cycles from `perf_event_open`, the median of 9 rounds with the arms in a new random order each round. Each build
  runs at four placements (every kernel moved by 0, 16, 32 and 48 bytes) and twice. Placements and repeats are combined by the
  geometric mean. Buffers start at a multiple of 64, and in a second set of runs 4 bytes past one. Each starts well inside a page.
- **Windows.** Calls on up to 256 elements take eight parts of the buffers in turn, so that a call doesn't read what the last one wrote.
- **Lengths.** "Fixed" calls one length many times, so its branches are learned. "Shuffled" calls every length from 1 to 256
  equally often in an order that never repeats.
- **Checks.** Every arm gives the plain loop's bytes at lengths 0 to 300, reading up to a page that can't be touched and writing nothing
  past the end. Float sums are compared with the tree that the design documents. `s0 plant` turns one bit in each of 33,610 results,
  and every comparison sees it. ispc's escape-time fuses across statements, as its rules allow, so 56 of 24,576 points differ there.

## Questions and rules

`rules.py` holds the rules as code, and `rules.py --self-test` shows that each can say yes and no. Ratios are reference cycles ÷
candidate cycles. Aligned buffers decide and the others are reported. `znver5` decides; where `v4` disagrees, the answer is given for each
target.

| Question | Known before timing | Rule |
| --- | --- | --- |
| **Tail.** A masked copy of the body (`mc`), a loop that is always masked (`fm`) or a serial rest (`sr`), on axpy, `float` dot fused (`dot`) and not (`dot2`), and a 256-byte table lookup (`classify`) | Open | The lowest geometric mean of cycles over lengths 1 to 256 and the four kernels; within 2%, the smaller code. Shuffled lengths decide instead if they rank another form first by more than 2% |
| **Default width.** Four registers against one, for three classes: with a reduction (`dot`, byte sums), without (`axpy`, byte blend), and with an inner loop (a matrix row, escape-time) | One register of sums waits for each add: 4 to 8 floats a cycle, against 16 in four | For each class, four registers if ≥ 1.1 at 4,096 elements and ≥ 0.97 in the mean over lengths 1 to 256, on both kernels |
| **Serial cutoff.** The chosen form against the serial loop | Open | The smallest k, in eighths of a gang, from which the vector form is ≥ 0.98 at every length to 256 on the four tail kernels. It must hold on three held-out kernels too (`clamp`, `poly`, `keep`), or no cutoff is adopted |
| **Gather and scatter.** The instruction against one move a lane, on tables of 4 KB, 256 KB and 16 MB, with every lane there or a quarter picked at random each time and bad addresses in the rest | An 8-lane gather costs what 8 loads and their inserts do ([#2874](../tier0-batches-2874-2026-11-23)); a masked gather takes about 13 cycles whatever its mask; a scatter takes 17 ([#1840](../ir-fma-scatters-1840-2026-11-14)) and lost even with one or two lanes set ([#4480](../executable-stubs-4480-2026-12-13)) | Moves, for each operation and mask, where they are ≥ 1.1 at all three sizes |
| **Refill.** Lanes that finish early take the next elements, against the fastest of the serial loop, clang's and the masked loops, on escape-time, `uint32` gcd and chained hash lookups | Over a masked loop it gains at most 1 ÷ the share of busy lanes, which each run prints | One policy for all, tuned on seed A. Kept if ≥ 1.25 on every divergent input (at most 80% of 16 lanes busy) of two kernels, and ≥ 0.97 on every other input. Seed B and the coherent inputs judge |

**Ceilings,** without a rule: the matrix product (96 and 480), a `uint32` filter that keeps 2, 50 and 98%, the table lookup, and
escape-time on an image, on all four arms.

**Not timed, because records answer it:** `_Ordered` runs lane by lane. A gather, a conflict test and a scatter take 30 cycles for 16
lanes before any conflict, while this machine does scalar histogram updates in 0.80 to 1.18 cycles each
([the #4964 review](../wavefront-opt-review-2026-12-12)), 13 to 19 for 16.

Two things differ from the plan that was approved, both before any timing. The width question has a third class, loops with an inner
loop, because a matrix row and escape-time wait on a chain in each lane as a reduction does. And four registers have a third form of
their last turns (`sk`), which stops after the last register that has an element.

**Changed after one process** (`v4`, no pad, offset 4), which isn't used. It showed two faults of the harness. Every buffer of the
offset runs began 60 bytes before a page's end, so the first vector of each short loop crossed a page, at about 50 cycles a call. And
the generator of the gather and scatter arms was a chain of 12 cycles, under which nothing cheaper could show. Buffers now start
inside a page and calls move through windows, a matrix row's length no longer puts every row in one set of the L1 cache, and only an
addition links one draw to the next. A hold of the lock now runs one build's eight variants, as one comparison. No rule, kernel or
prediction changed.

## Predictions, written before timing

- **Tail:** `mc` first, `fm` within 10%, `sr` at least 1.3 times slower on shuffled lengths.
- **Width:** four registers for reductions (`dot` 3 to 4 times, sums about 2 at 4,096) and for inner loops (the row 3 to 4, escape-time
  1.5 to 2.5). One register without either, where a store a cycle is the limit.
- **Cutoff:** about half of a gang of 16, set by `axpy`.
- **Gather and scatter:** the instruction for gathers. Moves are ≥ 1.2 for a full scatter at 4 KB and 256 KB, but the misses at 16 MB hide
  it, so the rule says the instruction there too.
- **Refill:** dropped. Only escape-time on random points reaches 1.25; a lookup's three steps are too short to pay for refilling.
- **Ceilings:** the matrix at 480: the model 8 flops a cycle with one register and 20 to 25 with four, the hand's tile 55 to 60, ispc's
  tile 40 to 55. ispc's filter is at least 1.5 times slower than the model, since it uses the memory form of `vpcompressd`.

## Results

32 processes in four holds of the lock (`results/log.txt`), every one complete. `results/verdicts.txt` is what `rules.py` prints. Two
repeats of one process differ by 0.5% in the median, and the four placements of one kernel by about 4% (`results/noise.txt`).

| Question | `znver5`, which decides | `v4` |
| --- | --- | --- |
| Tail | `mc`, the masked copy | the same |
| Width with a reduction | Four registers | the same |
| Width with an inner loop | Four registers | the same |
| Width without either | One register | the same |
| Serial cutoff | None needed: k = 0, and the held-out kernels agree | An eighth of a gang, and the held-out kernels agree |
| Gather and scatter | The instructions, everywhere | the same |
| Refill | Dropped | the same |

All numbers below are `znver5` on aligned buffers. `v4` differs little but where it is named.

### Last turns

| Form | Cycles, mean over lengths 1 to 256 | Against the best at each length | Cycles, shuffled lengths |
| --- | ---: | ---: | ---: |
| `mc`, a masked copy | 14.9 | 0.999 | 41.4 |
| `fm`, always masked | 17.9 | 0.83 | 43.1 |
| `sr`, a serial rest | 26.9 | 0.55 | 79.9 |

### Width

Four registers against one, both with a masked copy: how many times as fast.

| Kernel | At 4,096 elements | Mean over 1 to 256 | Shuffled lengths |
| --- | ---: | ---: | ---: |
| `dot`, fused | 3.24 | 1.10 | 1.19 |
| byte sums | 2.64 | 1.08 | 1.29 |
| a matrix row (64 rows, from L2) | 1.19 | 1.06 | 1.13 |
| escape-time | 2.42 | 1.90 | 2.08 |
| `axpy` | 1.19 | 0.92 | 1.15 |
| byte blend | 1.05 | 0.81 | 1.21 |

- **The form of the last turns with four registers.** The rule's script picks `sk`, which stops after the last register with an element,
  because it has the lowest mean over fixed lengths (1.18 for `dot`, 1.17 for sums). But it is 0.80 and 0.82 on shuffled lengths, since
  its three branches are mispredicted. The tail question's rule lets shuffled lengths overrule in that case, and by it the form is
  `mc`. The rule for the width holds with `mc` too, as the table shows. So the design takes `mc`.
- **With buffers 4 bytes off,** every vector crosses a cache line. `dot` drops to 1.65 at 4,096 and the matrix row to 0.96 in the mean,
  so the class with an inner loop would fail there.
- **Two registers were timed without a rule.** On loops without a reduction or an inner loop they look better than one: 1.25, 1.03 and
  1.33 at 4,096 for `axpy`, the blend and `clamp`; 0.98, 0.95 and 1.05 in the mean; 1.06, 1.11 and 1.14 shuffled. This matters because
  clang unrolls: with one register `axpy` takes 1.20 times clang's cycles at 4,096 and `clamp` 1.43 times. With two it is 0.96 and 1.08.

### Serial cutoff

The vector forms are never under 0.98 of the serial loop on the seven kernels of the rule, at any length from 1. With `mc` in place of
`sk`, `dot` is 0.979 at 2 elements. Two more things are worth knowing. Byte sums, which the rule didn't include, are 0.80 to 0.92 with
four registers at 1 to 4 elements, or 1 to 2 cycles. And on `v4` the table lookup is 0.79 to 0.95 at 1 to 4 bytes, from loading its
table, which is all that `v4`'s eighth of a gang is for.

### Gather and scatter

Cycles for 16 lanes, with the draw of indices.

| | 4 KB | 256 KB | 16 MB |
| --- | ---: | ---: | ---: |
| gather, every lane: instruction / moves | 20.5 / 20.2 | 20.9 / 21.0 | 32.6 / 32.7 |
| gather, a quarter: instruction / best moves | 23.9 / 29.7 | 23.3 / 28.3 | 26.3 / 35.0 |
| scatter, every lane: instruction / moves | 18.9 / 22.7 | 23.2 / 26.7 | 35.3 / 35.5 |
| scatter, a quarter: instruction / best moves | 21.1 / 24.3 | 21.1 / 24.3 | 21.2 / 24.4 |

Taking the lanes of a quarter one by one is worse than these "best moves", at 50 to 62 cycles: its loop is mispredicted once a vector.

### Refill

| Input | Lanes busy, of 16 | Refill against the fastest other form |
| --- | ---: | ---: |
| escape-time, random points | 28% | 1.88 |
| lookups, 4 keys a bucket | 44% | 1.54 |
| lookups, 1 key a bucket | 48% | 1.21 |
| gcd, random pairs | 76% | 0.92 |
| escape-time, three views | 89 to 100% | 0.95 to 1.00 |
| gcd, equal pairs | 100% | 0.92 |
| lookups, equal chains | 100% | 0.69 |

One policy did best on seed A: 64 lanes, waiting for half of them, results stored by scatters. It reaches 1.25 on one kernel of the
two it needs.

### Ceilings

Cycles, and how many times as fast as clang's better plain form.

| | clang `-O3` | K-Gang's model | By hand | ispc 1.32, its best |
| --- | ---: | ---: | ---: | ---: |
| matrix product, 96 | 140,200 (12.6 flops a cycle) | 66,400, 2.1x (26.6) | 29,500, 4.8x (60.0) | 32,800, 4.3x (54.0) |
| matrix product, 480 | 14.7 M (15.1) | 14.8 M, 1.0x (14.9) | 3.65 M, 4.0x (60.5) | 4.00 M, 3.7x (55.3) |
| table lookup, 16 KB | 14,900 | 630, 23.7x | 574, 26.0x | 628, 23.7x |
| the same on `v4` | 17,700 | 1,449, 12.2x | 1,239, 14.3x | 15,160, 1.2x |
| escape-time, an image | 16.2 M | 0.544 M, 29.7x | 0.526 M, 30.8x | 1.03 M, 15.7x |
| filter, 256 KB, half kept | 60,500 | 17,600, 3.4x | 15,500, 3.9x | 16,500, 3.7x |

- **The matrix product written for one element** gains little over clang's i-k-j loop. ispc's and the hand's best forms are tiled in
  the source, and SPMD C will need that too.
- **Escape-time:** ispc compares a counter in every lane and packs its masks into one register on every turn. The model keeps the
  counter as one value, since every lane still in the loop has the same one, and is 1.9 times as fast.
- **The filter at 256 KB** varies by up to a factor of 2.1 between processes, with where its pages lie in L2, so it doesn't rank the last
  three.

### After the runs: how a filter should store what it keeps

ispc's filter was not slower than the model's, as I had predicted, so `src/extra.c` times the store alone, in one more hold
(`hold-extra.sh`, `results/extra.tsv`). Cycles for 16 elements, 4,096 of them, half kept:

| | One register | Four registers |
| --- | ---: | ---: |
| `vpcompressd` in a register, then a masked store: the model's | 3.78 | 3.17 |
| `vpcompressd` to memory | 4.23 | 3.79 |
| ispc's `packed_store_active`, 16 and 64 lanes | 4.20 | 3.55 |
| by hand, two vectors a turn | 2.58 | |

So the model's form stays. ispc's lead when 2% is kept (2.18 against 3.74) is a branch over empty stores, which the predictor learned
because the input repeats.

### The predictions

- **Right:** the masked copy; four registers for reductions and for escape-time, one without either; the instruction for gathers;
  refill dropped; the matrix by hand and by ispc's tile.
- **Wrong:** an always-masked loop is 20% slower, not within 10%. The matrix row gains 1.19, not 3 to 4, because its 1 MB comes from L2.
  No cutoff is needed, where I expected half a gang. A scatter by moves is slower than the instruction, not faster. Lookups of three
  steps do gain from refill, 1.54. The annotated product at 480 reaches 14.9 flops a cycle, not 20 to 25. And ispc's filter keeps up.

## Files

- `results/lengths-ARCH-OFFSET.tsv`: cycles at every length for every arm. `results/rest-ARCH-OFFSET.tsv`: all other rows, with the lowest
  and highest process, instructions and mispredicts. `tables.py` makes both.
- `results/processes.tar.xz` holds the 32 processes' own output. It is off `main`: `ARCHIVED.tsv` has the commands to get it back.
- `results/binaries.sha256`: the binaries that ran. The main runs are commit `c1f84f8e2c`'s sources, the follow-up this commit's.

## Reproduce

```sh
./build.sh OUT BUSTER ISPC          # BUSTER at f28430d (track2_hand.c is 6eb2022's), ISPC from Debian's ispc_1.32.0-1_amd64.deb (sha256 cd2df5a5…4a2fb)
OUT/s0-znver5-0 check && OUT/s0-znver5-0 plant
./run.sh OUT RESULTS 1 2            # on the 9700X
python3 rules.py RESULTS            # with OUT/sizes-*.tsv copied into RESULTS
```
