# Tier 1 compilation and generated-code performance

The pull request was tested separately against main `33996a14e`, which already includes default loop vectorization. Its incremental timings, object comparisons and mixed-target regression are recorded in the [PR comparison](pr-comparison.md).

## Original experiment against `a847fd0e6`

Both Release compilers target the Ryzen 7 9700X host. The baseline is Buster `a847fd0e625358fe201e364f709a91a5545fdc18`. The updated compiler enables loop vectorization by default, selects each function’s own SIMD target, and clears upper vector registers on eligible returns. It also visits each unresolved inline call once and batches SSA dominance checks. The SHA-256 of `git diff -- src/buster/compiler` against the baseline is `40d882cf3a61d7b6a14ebd578f64c55d572609285161faa3dd02b9d93159af9e`. [Exact compiler patch](compiler.patch) · [Compiler and input hashes](hashes.txt) · [Measured Zen 5 instruction cost](zen5-cost.txt)

## Generated code

The frozen suite defines 19 array loops and six scalar controls. Each kernel was measured at four code placements on CPU 2. For each build and kernel, the table uses the median nanoseconds per element across placements. Each group reports the geometric mean of its before/after ratios. [All 650 measurements](kernels.tsv) · [Frozen source and inputs](../tier1-array-loops-2743-2026-11-14/src)

| Output target | 19 array loops | Changed kernels | Six scalar controls |
| --- | ---: | ---: | ---: |
| `znver5` | 4.84× | 12.28× (12 kernels) | 1.00× |
| `x86-64` | 1.45× | 4.07× (5 kernels) | 1.00× |

Relative to Clang 23.1.4 `-O2`, the time for the 19 array kernels went from 16.29× to 3.37× on Zen 5 and from 3.26× to 2.25× at portable x86-64. The strict floating-point dot product took 0.698 ns per element on Zen 5 with both Buster builds. On the separate explicit-vector source, Buster took 1.17× Clang’s time across the 12 changed Zen 5 kernels at their as-linked placement.

| Zen 5 kernel | Before, ns/element | After, ns/element | Speedup |
| --- | ---: | ---: | ---: |
| `copy_u8` | 0.1816 | 0.0031 | 58.6× |
| `blend_u8` | 0.4238 | 0.0253 | 16.7× |
| `scale_u8` | 0.2475 | 0.0149 | 16.6× |
| `add_i32` | 0.1890 | 0.0141 | 13.4× |
| `dot_i16` | 0.2942 | 0.0241 | 12.2× |

The changed-kernel group contains functions whose decoded instructions differed between builds. [Object comparison script](../tier1-loop-vectorizer-2743-2026-11-14/scripts/vectorized.py)

The original per-kernel executable also ran all 25 kernels at the as-linked Zen 5 placement. Both measurement methods, both Buster builds, and Clang agreed on every digest within each output target. The explicit-vector source was checked at the as-linked Zen 5 placement. [Independent as-linked run](linked-check.tsv)

Before the return cleanup, the as-linked scalar floating-point multiply-add took 1.08 ns per element when it followed a wide-vector loop. With `vzeroupper` it took 0.19 ns, matching the baseline. This effect is visible when kernels run in sequence. [Intermediate run before the return cleanup](before-upper-cleanup.tsv)

### Short loops

| Zen 5 kernel | Elements per call | Before, ns/call | After, ns/call |
| --- | ---: | ---: | ---: |
| `add_i32` | 1 | 0.90 | 1.99 |
| `add_i32` | 64 | 13.14 | 2.55 |
| `add_i32` | 256 | 73.00 | 5.93 |
| `copy_u8` | 1 | 1.08 | 1.44 |
| `copy_u8` | 64 | 12.62 | 1.44 |
| `copy_u8` | 256 | 61.94 | 1.80 |
| `sum_u8` | 1 | 0.90 | 0.90 |
| `sum_u8` | 64 | 10.22 | 1.80 |
| `sum_u8` | 256 | 51.64 | 4.23 |

The entry checks add measurable overhead on short copy and add calls. Each cell is the fastest of seven samples of 300,000 calls. The full record covers 13 lengths from zero through 256 elements and checks the same outputs against Clang at each length. [Short-loop data](short.tsv)

## Compilation

The table gives median elapsed wall time for fresh compiler processes. The registry source has one early-defined function that calls each helper once. The callee bodies appear later in the translation unit. Standalone compiler and C program inputs include Buster's lexer and assembler, SQLite 3.53.2 and the array suite. [Single-lane timings and counters](compile.tsv) · [Assembler and eight-lane timings](more-compiles.tsv)

| Input | Lanes | Before, ms | After, ms | Speedup |
| --- | ---: | ---: | ---: | ---: |
| Registry, 6,000 helpers | 1 | 51.65 | 39.08 | 1.32× |
| Registry, 24,000 helpers | 1 | 384.40 | 182.25 | 2.11× |
| Registry, 48,000 helpers | 1 | 1,312.07 | 458.14 | 2.86× |
| SQLite | 1 | 625.06 | 630.73 | 0.99× |
| Buster lexer | 1 | 171.28 | 171.62 | 1.00× |
| Array suite | 1 | 2.64 | 3.27 | 0.81× |
| Buster assembler | 1 | 1,453.02 | 1,468.48 | 0.99× |
| Registry, 48,000 helpers | 8 | 369.87 | 368.06 | 1.00× |
| SQLite | 8 | 228.27 | 230.84 | 0.99× |

Every row in the table uses `--tier1 -O2 -march=znver5` and the specified lane count. The single-lane record also contains the portable SQLite target and the scalar compiler path. Round 0 warms both binaries and records their initial invocations. Timed rounds alternate order. Single-lane runs use CPU 2. Eight-lane runs use one hardware thread on each of cores 0 through 7. Both builds emitted identical registry objects at all three sizes and at eight lanes on the largest input. The large single-lane gain comes from eliminating repeated scans when one caller needs many previously unseen inline summaries. With eight lanes, other workers can already finish most callee summaries before the caller needs them.

## SQLite execution

SQLite's standard `speedtest1` mix1 workload took **2.081 s before and 2.129 s after**. Median user cycles were 735.6 million and 749.9 million. SQLite vectorized two of 2,081 examined loops. Each measured process starts with a fresh database. Both Buster builds and Clang produced the same verification hash, and the four SQL scripts produced byte-identical output. All 1,389 SQLite functions compiled under strict Tier 1. The final compiler reproduced the timed SQLite and kernel objects byte for byte. [Seven alternating pairs and the warm-up](sqlite-speed.tsv) · [Compiler reports and SQLite hash](tier1-reports.txt) · [Correctness results and host](verification.txt)

## Reproduction

Use an exclusive Ryzen 7 9700X with Release builds of both compilers configured with `BUSTER_HOST_ARCH=znver5`. Put `compiler-base`, `compiler-head`, the updated source checkout `src/`, the baseline checkout `frozen/`, and a `lock.sh` wrapper for the project host lock in the working directory. Copy this record’s scripts there and the frozen `kernels.c`, `kernels_hand.c`, `kernels.h` and `harness.c` files into `inputs/`. To recreate the updated source, apply this record’s `compiler.patch` to another checkout of the baseline with `git apply`. Set `CLANG` to the pinned Clang 23.1.4 executable, put its bin directory on `PATH`, and set `SQLITE_DIR` to the frozen SQLite 3.53.2 amalgamation directory. The SQLite runtime script reads upstream commit `ccc132c5be20ab5c755c97a08d06b1b592fef330` from the local SQLite mirror at `$HOME/.cache/buster/ci/sqlite.git`.

```sh
python3 measure.py build
python3 measure.py compile
python3 suite.py
python3 isolated.py
bash run-short.sh
bash more-compiles.sh
bash check-real.sh
bash sqlite-speed.sh
```

The native suite uses the frozen harness's data, kernel wrappers, digest and calibration loop. It checks the address of every kernel modulo 64 against the original executable for each placement, then releases the host lock after each executable. It reads grouped user cycles and instructions for the fastest of seven calibrated samples per kernel. The independent as-linked cross-check runs each kernel alone using the original harness. `suite.py` writes `results/suite.tsv`, saved here as `kernels.tsv`. `isolated.py` writes `results/isolated.tsv`, saved as `linked-check.tsv`. The compile clock measures the child's fork, exec and exit using `CLOCK_MONOTONIC`. Raw compile counters include its small parent wrapper. SQLite's timed driver is the matching upstream `test/speedtest1.c`, compiled once with Clang and linked separately against each engine. Seven timed rounds follow the warm-up.
