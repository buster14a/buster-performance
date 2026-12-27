# S2 on the Ryzen 7 9700X

[Issue #6126](https://github.com/buster14a/buster/issues/6126) asks how many registers to use for a gang without reductions, what K-Gang spends ordering blocks and building masks, and how compiled loops compare with clang. These tests use `buster-opt` and the S2 clauses on the [S0 loops](../spmd-s0-2026-12-22). All timings ran on benchpress, pinned to CPU 2 under `exclusive.sh`.

## Width decision

[The rule posted before timing](https://github.com/buster14a/buster/issues/6126#issuecomment-8129687145) compares each width's worst ratio to clang on axpy and clamp, at 4,096 elements and over lengths 1 through 256. The lower worst ratio wins. Within 2% one register wins if it passes the 1.10 limit everywhere. If both miss, keep tuning and report it.

**Use two registers.** For `znver5` the worst ratio across these four comparisons was 1.0795 with two registers and 1.5556 with one. Both results are for the explicit widths. The separately linked default had a worst ratio of 1.0798. Sum, the other loop clang vectorized, peaked at 1.0511 for the default.

| Kernel | Elements | clang cycles/call | One/clang | Two/clang | Default/clang |
| --- | --- | ---: | ---: | ---: | ---: |
| axpy | 1–256 | 18.87 | 0.8280 | 0.8074 | 0.8092 |
| axpy | 4,096 | 306.67 | 1.2856 | 1.0795 | 1.0798 |
| clamp | 1–256 | 19.17 | 0.8064 | 0.7837 | 0.7836 |
| clamp | 4,096 | 257.17 | 1.5556 | 1.0181 | 1.0446 |
| sum | 1–256 | 21.16 | | | 0.7299 |
| sum | 4,096 | 162.95 | | | 1.0511 |

For `x86-64-v4`, the worst ratios on axpy and clamp were 0.7467 with two registers and 1.0175 with one. The default's worst ratio on the three vectorized loops was 0.7589. The [clang optimization remarks](results/clang-remarks.txt) show four interleaved vectors of eight lanes here and four vectors of sixteen on `znver5`. Adding `-Rpass=loop-vectorize -Rpass-missed=loop-vectorize` reproduced the clang objects byte for byte. Buster emitted identical kernel objects on the two targets.

| Kernel | Elements | clang cycles/call | One/clang | Two/clang | Default/clang |
| --- | --- | ---: | ---: | ---: | ---: |
| axpy | 1–256 | 24.74 | 0.6334 | 0.6200 | 0.6286 |
| axpy | 4,096 | 599.64 | 0.6401 | 0.5515 | 0.5505 |
| clamp | 1–256 | 20.10 | 0.7625 | 0.7467 | 0.7456 |
| clamp | 4,096 | 389.88 | 1.0175 | 0.7037 | 0.6726 |
| sum | 1–256 | 20.34 | | | 0.7589 |
| sum | 4,096 | 310.79 | | | 0.5494 |

[The first exploratory run](results/exploratory.tsv) at one placement had a 1.1904 ratio for two registers on long clamp. K-Gang then kept the endpoint for whole gangs invariant, removing the second induction variable. The table covers all four placements after that change. The exploratory run is separate.

The dot products show the effect of allowing a change of order. Plain clang keeps them serial under these flags. The S2 code accumulates by lane, combines in halves and adds the initial value last. Its fused and unfused dot products took 263.02 and 266.01 cycles per long call. Neither enters the width decision or the limit on loops clang vectorizes.

## Reproducing the loop measurements

Use clang 23.1.4 and set `BUSTER` to an absolute path to the release optimizing driver. The [build](build.sh) compiles [the loops](src/loops.c) with clang at `-O3` and Buster at `-O2 --opt-verify --opt-strict`, targeting each of `znver5` and `x86-64-v4` separately. The one- and two-register arms use 16 and 32 lanes of 32 bits. The [width reports](results/widths.txt) show the default widths too. The byte sum takes four registers of 32-bit accumulators. The [addresses](results/places.tsv) move each kernel by 0, 16, 32 and 48 bytes. [Checksums](results/sha256.txt) cover the objects and executables.

```sh
bash build.sh "$OUT" znver5 x86-64-v4
# On benchpress, set EXCLUSIVE_OWNER, EXCLUSIVE_TITLE and EXCLUSIVE_LINK.
for arch in znver5 x86-64-v4; do
    for pad in 0 16 32 48; do
        ~/buster-fast-bench/exclusive.sh timeout 110 taskset -c 2 "$OUT/$arch/t$pad" "$arch.$pad.1" >> "$arch.tsv"
        sleep 1
    done
done
python3 report.py results/znver5.tsv results/x86-64-v4.tsv
```

[The harness](src/bench.c) checks answers at 0 through 300 before measuring. A pinned `perf_event_open` counter measures user cycles around complete calls. Short calls rotate between eight windows. Each length runs 2,048 times in succession, so the resulting cycles per call are the arithmetic mean across lengths. Long calls use one window in L1 and run 8,192 times. Buffers are 64-byte aligned. Each arm gets one warm-up round followed by nine recorded rounds, shuffling arm order each round. The report takes the median at each placement, then the geometric mean across placements. The raw columns are target.pad.repeat, kernel, length, arm, round and cycles per call. The fixed-length protocol doesn't predict a shuffled sequence of lengths or misaligned buffers.

## Ordering and masks

[The instrumenter](instrument.py) operates on two private copies of [67e5a3d05](https://github.com/buster14a/buster/commit/67e5a3d0505f0f263858110b31a19dada78c30a9). The first copy times `wf_gang_region` from entry through replacement of the function. The second also times the block and edge checks in `wf_gang_order`, both calls of `wf_gang_masks` and every call of `wf_gang_edge`. The latter includes writing the mask rows. Cost inside these intervals is an estimate of the sequential work. It doesn't estimate the speedup of a parallel implementation.

[The input generator](profile.py) repeats the five kernels and a branch-heavy loop with a continue 240 times each. The order and masks depend on the shape of the function, so each row below summarizes 240 distinct compilations in the same translation unit. The measurements use fenced TSC ticks. Subtract the median back-to-back stamp cost once per interval, take the median across copies, then divide the combined median by the median from the whole-only build. The median of a sum can differ from the sum of the medians. These ticks are separate from the user cycles in the loop measurements.

```sh
bash profile.sh "$OUT" "$BUSTER_REPO" 67e5a3d0505f0f263858110b31a19dada78c30a9
cd "$OUT"
for mode in whole split; do
    ~/buster-fast-bench/exclusive.sh timeout 110 taskset -c 2 "./probe-$mode" -O2 -march=znver5 --opt-strict -c profile.c -o "$mode.o" > "$mode.tsv"
    sleep 1
done
cmp whole.o split.o
```

Run `python3 profile.py results/whole.tsv results/split.tsv` from this record. The raw columns are source line, body blocks, register groups, empty interval, total, number of inner intervals, order, entry masks and edges. [Probe checksums](results/probe-sha256.txt) identify the builds, input and outputs.


| Kernel | Blocks | Groups | K-Gang ticks | Order | Entry masks | Edge masks | Combined | Share |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| axpy | 1 | 2 | 4,066 | 38 | 114 | 76 | 228 | 5.61% |
| clamp | 7 | 2 | 4,522 | 152 | 114 | 76 | 304 | 6.72% |
| dot | 1 | 4 | 5,548 | 38 | 114 | 76 | 266 | 4.79% |
| dot2 | 1 | 4 | 5,548 | 38 | 114 | 76 | 266 | 4.79% |
| sum | 1 | 4 | 4,598 | 38 | 114 | 76 | 266 | 5.79% |
| mask | 8 | 2 | 9,272 | 152 | 114 | 874 | 1,140 | 12.30% |

The empty interval was 38 TSC ticks. The shortest intervals are near the counter's resolution. Interpret the shares as estimates. The eight-block example spends most of its measured sequential time forming edge masks, even with only one more block than clamp. The cost of the edge also depends on whether the branch can be folded and whether masks must be combined. The two instrumented drivers wrote [byte-identical objects](results/probe-sha256.txt).

## Revisions and checks

The timings use [the S2 implementation at 67e5a3d05](https://github.com/buster14a/buster/commit/67e5a3d0505f0f263858110b31a19dada78c30a9). After changes to source checks and wraparound handling, I rebuilt the loops with the release driver from [85fb55d88](https://github.com/buster14a/buster/commit/85fb55d88688c2d8a9d30f345a36851a6fca1f09). All eight objects, eight executables and six width reports matched. The release driver used clang 23.1.4 and the repository's `vector` host flags. Its SHA-256 was `796e822b604bab723facc17fc050e9312feb814388076f55d1cea4067a3df5a6`. The release `buster-cc` executable at that revision and at [the base](https://github.com/buster14a/buster/commit/cf909682887d535949ffbbbdb3a165c6acef3acd) had the same SHA-256, `afa490c98260d26ffcb02f3cb7920a5fa7ee4eb2137977506bc03c3e7b55132a`.

Check the files created by the commands above from the output directory, using the absolute path of this record for `RECORD`.

```sh
sha256sum -c "$RECORD/results/sha256.txt"
sha256sum -c "$RECORD/results/probe-sha256.txt"
```

### Extra native checks

[The check script](qualify.sh) uses the [S2 fixtures](https://github.com/buster14a/buster/tree/85fb55d88688c2d8a9d30f345a36851a6fca1f09/src/samples/compiler/opt/spmd) from the compiler checkout. It changes the explicit width and the oracle's lane count together, and extends the dense set of lengths through 257. It compiles the scalar tree and integer oracles with clang, UBSan, vectorization disabled and contraction off.

- All 150,640 tree comparisons passed at 4, 8, 16, 32 and 64 lanes, seven optimization levels and both targets. Each build reported the requested width for all eight loops. As a sensitivity check, substituting serial accumulation for the 16-lane implementation failed 1,757 of 2,152 comparisons, including cancellation.
- [Integer folds and stepped loops](src/folds.c) matched [serial execution](src/folds_check.c) in 66,000 checks per target. The tests vary element and gang widths, sparse and empty masks, multiple last writes, paired ascending and descending loops and the index after each loop.

[Results](results/qualification.txt) were recorded on a native AVX-512 host, independently of timing on the 9700X. From the record directory with absolute paths for the release driver and Buster checkout, run

```sh
BUSTER="$BUSTER" bash qualify.sh "$OUT/check" "$BUSTER_REPO"
```
