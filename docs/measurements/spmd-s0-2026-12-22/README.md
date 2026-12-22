# S0: ceilings and defaults for SPMD in `buster-wf-opt`, measured before any of it is built (2026-12-22)

Part of [buster#5520](https://github.com/buster14a/buster/issues/5520). A new pass, K-Gang, is to turn loops written in SPMD C, and
ISPC code, into AVX-512. This record measures on the Ryzen 7 9700X what such a pass can reach and which defaults it should have, with
hand-written stand-ins for its output. No compiler code exists yet.

**This file was pushed before the first timing**, with the kernels, inputs, seeds, rules and predictions below. Results are in a later
commit, under "Results".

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

## Reproduce

```sh
./build.sh OUT BUSTER ISPC          # BUSTER at f28430d (track2_hand.c is 6eb2022's), ISPC from Debian's ispc_1.32.0-1_amd64.deb (sha256 cd2df5a5…4a2fb)
OUT/s0-znver5-0 check && OUT/s0-znver5-0 plant
./run.sh OUT RESULTS 1 2            # on the 9700X
python3 rules.py RESULTS            # with OUT/sizes-*.tsv copied into RESULTS
```
