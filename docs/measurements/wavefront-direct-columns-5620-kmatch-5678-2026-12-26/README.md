# B1 column production and K-Match batching on the Ryzen 7 9700X

**Keep the row readers, pursue the vector converter and stop the proposed K-Match
batching experiment.** On `benchpress` on 26 December 2026, the two boundary tests
used the original B2 SQLite input. A separate driver check used the same C source
on a newer compiler. All changes are confined to measurement builds.

* [#5620](https://github.com/buster14a/buster/issues/5620) — Direct B1 output saves
  **2.03 M user cycles** against the original whole-module conversion. Rebuilding
  all rows to serve existing readers erases that gain. On the per-function schedule,
  a converter that retains the rows saves **2.28 M user cycles** against the original
  conversion at the same point. It also cut the [complete SQLite compile time](#sqlite-driver-check)
  by **1.12–1.23%**, with byte-identical objects.
* [#5678](https://github.com/buster14a/buster/issues/5678) — The cheapest complete
  empty-emitter path costs **9.44 user cycles per input row** on its first pass and
  **8.06 on reuse**. Every observation of all three complete paths exceeds the proposed
  stop threshold of six. Even the lookup and mask compression alone exceed the four-cycle
  budget for proceeding.

## SQLite driver check

At [64f3782a](https://github.com/buster14a/buster/commit/64f3782a4e04f185cc39c6ec90ffc563e1651b24), the vector converter
reduced the elapsed time for a complete SQLite `-O2 -c` compile by **1.12–1.23%**.
It kept the rows and won 91 of 93 pairs that ran after the same mode. These numbers
cover one input at three placements. A production patch would still need the full
correctness checks and eight-placement driver sweep.

| Code pad (bytes) | Original median (ms) | Vector median (ms) | Time saved | Pairs won |
|---:|---:|---:|---:|---:|
| 0 | 37.889 | 37.466 | 1.12% | 30/31 |
| 1,056 | 37.845 | 37.411 | 1.15% | 31/31 |
| 2,112 | 37.741 | 37.277 | 1.23% | 30/31 |

[The driver experiment](scripts/driver.py) adds two out-of-line versions of
`wf_b2_soa_build_func` to a disposable copy of `buster-wf-opt`. Each executable runs
either the original converter (`--col=0`) or the single-slab AVX-512 converter
(`--col=1`). The latter reuses the transpose and tail initialization from the boundary
test and preserves the newer compiler's extra values and type fields. Both paths
use the same executable file, command length and placement of the surrounding code.
The dispatch and out-of-line calls are specific to this experiment.

[Verification](logs/build-driver.log) ran both converters for each function in a third mode
with `--opt-verify`. At each placement, all nine columns including padding and all size
fields agreed across 1,702 conversions covering 303,804 IR instructions. This newer driver
compiles the same C file with its own inlining and optimization pipeline. Its counts differ
from the older B1-only test. All nine build checks and the six final objects from the
[timing run](logs/pair-driver.log) reproduced SHA-256
`a1b7b780fa31119e49862b25d689c9fab3aa7f676d08a46b0fed3afe5b6fcf63`.

The [build commands](scripts/job.sh) use the project's Zen 5 host flags, its
`drivers.flags` and both hot and ordinary code padding. `wf_bench --check-placements`
confirmed three distinct page offsets for all eight tracked symbols. `wf_bench --pair`
ran six arms on CPU 2 in a single 15-second hold. It started a fresh process twice
in a row for each arm in each of 31 rounds after warm-up. For every pad,
[the summary](scripts/driver_summary.py) divides the second-run median of the vector
mode by that of the original mode at the same pad. The [raw samples](out/driver.raw)
and [table](out/driver.tsv) also give first runs after the other arm. Their fixed order
can favor the vector mode because it follows the same executable, while the original
mode follows a different one. Only the second runs enter the table above.

## B1 through B2 column availability

The [original 4.4 M estimate](https://github.com/buster14a/buster/issues/5620) came from
the difference in load costs of two B2 implementations. Measuring the conversion within
the same process after a real B1 build gives **3.357 M user cycles**. Counting the first
touches of the output pages as well gives **5.747 M user plus kernel cycles**.
Changing the producer and skipping the conversion saves **2.029 M user cycles**
against the original path. That is 2.7% of the measured interval.

| [Path](out/columns-summary.tsv) | M user cycles | M kernel cycles | M user instructions | K user branch misses | IPC |
|---|---:|---:|---:|---:|---:|
| Original conversion after B1 (`stock`) | 76.015 | 11.535 | 167.31 | 1,068.4 | 2.20 |
| Vector conversion after B1 (`post`) | 74.407 | 12.342 | 159.27 | 1,068.2 | 2.14 |
| Original conversion per function (`stock_early`) | 77.400 | 12.671 | 167.34 | 1,071.9 | 2.16 |
| Vector conversion per function (`early`) | 75.227 | 12.701 | 159.29 | 1,069.2 | 2.12 |
| Direct columns only (`direct`) | 74.044 | 11.020 | 152.55 | 1,063.4 | 2.06 |
| Direct columns then rebuild rows (`restore`) | 77.241 | 12.712 | 162.28 | 1,065.8 | 2.10 |

The [paired figures](out/paired.tsv) measure a saving in the same round and placement.
They differ slightly from subtracting the individual medians above. All 432 fresh
processes in the [raw run](out/columns.csv) had full counter running time.

| Comparison, positive saves cycles | M user cycles saved | M user + kernel saved | Pairs winning on user cycles |
|---|---:|---:|---:|
| Original after B1 → direct | 2.029 | 2.481 | 72/72 |
| Original after B1 → direct then rebuild | −1.209 | −2.415 | 0/72 |
| Original after B1 → vector after B1 | 1.768 | 0.943 | 72/72 |
| Vector after B1 → direct | 0.356 | 1.687 | 62/72 |
| Original per function → vector per function | 2.277 | 2.234 | 72/72 |
| Original per function → direct | 3.351 | 5.031 | 72/72 |
| Original per function → direct then rebuild | 0.082 | −0.006 | 44/72 |
| Vector per function → direct | 1.188 | 2.851 | 72/72 |

The vector converter removes about 8 M instructions while keeping the row view.
Against that per-function control, direct writing removes another 6.7 M instructions.
Restoring **all** rows then costs 3.276 M user cycles and 4.921 M with kernel cycles.
Its difference from the original per-function converter straddles zero across pairs.
Converting the row readers or retaining only selected rows could change this tradeoff.

## K-Match overhead in windows of 64 functions

| [Path](out/match-summary.tsv) | First pass cycles/row | Repeated cycles/row | First pass M cycles | First pass instructions/row | First pass K branch misses |
|---|---:|---:|---:|---:|---:|
| Given candidates in output order | 3.67 | 2.97 | 1.034 | 11.50 | 6.77 |
| Opcode alone through placement | 4.28 | 3.51 | 1.209 | 13.20 | 5.72 |
| Keys, lookup and mask compression alone | 5.84 | 5.07 | 1.648 | 4.31 | 3.56 |
| Complete, indexed stores into pre-sized bins | **9.44** | **8.06** | 2.664 | 15.81 | 10.37 |
| Complete, per-rule `vpcompressd` | 18.03 | 15.53 | 5.087 | 18.80 | 20.25 |
| Complete, histogram and dense bins | 10.19 | 8.80 | 2.875 | 17.29 | 10.51 |

All counters in this table cover user mode. The [raw observations](out/match.csv)
put the cheapest complete path at 9.17–9.85 cycles per input row on first use and
7.94–8.20 on reuse. Its three first-pass placement medians are 9.45, 9.44 and 9.42.
There were 72 processes per variant and no multiplexing. [The build checks](logs/build-match.log)
cover all six variants and all three placements. The [timing log](logs/pair-match.log)
pins the table, executable and data file hashes.

The `ready` and `key` controls show why this is difficult. Grouping and placement
alone nearly exhaust the first-pass budget even with the IDs supplied in order.
The key path has two operand gathers and a table gather per 16 rows. It retires
just 4.31 instructions per input row but achieves only 0.74 instructions per cycle.
The controls run separately and their times need not add to the complete path.
The faster opcode-only control drops the operand and immediate tests that motivated
the table. It cannot establish the case for the full proposal.

The [earlier stock result](https://github.com/buster14a/buster-performance/blob/79657f66abf6c19a1ce988a6c2fb009e9c80f6bc/docs/measurements/wavefront-pass-boundaries-5697-test-2026-12-26/README.md)
was 11.123 M user cycles and 192.9 K branch misses, with 57.3% of sampled misses
on potentially key-determined sites. As a sensitivity check, giving those sites
27 cycles each would recover about 2.98 M cycles. Even the 2.275 M repeated cost
leaves about 0.71 M for a net gain, short of the 1.623 M required to reach 9.5 M.
This arithmetic counts the skeleton's own branch costs once. It assumes no other
savings or added work. A different design that replaces significant existing work
could change the outcome. The empty-emitter result is sufficient to stop this port
under the proposed screen.

## Scope and reproducibility

The two boundary tests use the [B2 bake-off source](https://github.com/buster14a/buster/tree/8d3fbe8878f42c9db6fbe06e35869a2509920f62)
and the [same SQLite input as #5697](https://github.com/buster14a/buster-performance/blob/79657f66abf6c19a1ce988a6c2fb009e9c80f6bc/docs/measurements/wavefront-pass-boundaries-5697-test-2026-12-26/README.md). This holds the
work fixed at 282,115 IR rows, 2,544 functions and 42,113 blocks. The build reproduces
the original WFIRBIN1 SHA-256 `927570613482a702271901686b35fd6a743aedd1cf79bb71bc60840d99df9046`.
These are boundary measurements. Neither is a total compiler timing or a merge gate on current main.

### Direct columns

[The generator](scripts/columns.py) instruments a private copy of the original B1 finalizer.
Each process reads and compiles the original C source. The [counter interval](scripts/boundary.h)
starts immediately before B1 builds the unit and ends when all nine B2 columns are available.
It pays for the actual producer, arena allocations, first touches, final ID resolution and padding.
The interval excludes parsing, verification, serialization and consumers. A second reading at
the end of B1 isolates any separate conversion. The same executable selects each path at run time.

* `stock` builds final rows and then calls the original `wf_b2_soa_build_from_mod`.
  `stock_early` uses that routine's inner loop at the end of each function, retaining rows.
* `post` and `early` keep those respective schedules and retain rows. They use
  [one aligned slab per function, a 16-row AVX-512 transpose and tail-only initialization](scripts/columns.h).
* `direct` publishes columns at B1 finalization. It can read a contiguous function's drafts
  directly. When B1 has to place blocks and insert phis, it uses per-function scratch,
  rewound after each function. The final ID remap produces column values directly.
  Terminator and two-input phi fixups target the columns. This removes the persistent
  instruction and auxiliary rows. B1's drafts and temporary placement still cost time.
* `restore` adds a full reconstruction of both row arrays per function inside the interval.
  It measures one compatibility strategy. Selective row retention and converting consumers
  to use columns would have different costs.

Of 282,115 rows, 258,155 (91.5%) take the fused remap, 17,698 take the identity
multi-block route and 6,262 come from the fast single-block path. The slow single-block
path has no coverage here. The module arena shrinks by 9,362,272 bytes in `direct`.
Only `stock` reserves exactly 2,544 function descriptors in the column arena.
The other paths reserve the B1 capacity up front and touch the descriptors they use.
The resulting arena offsets and page costs are part of the comparisons.

Each path checks the 64-byte alignment and all 376,000 padded positions in each column
against the original converter. For `direct` the row view needed by the verifier is rebuilt
only after the counter stops. To guard against a circular check, the [separate build and parity run](logs/build-columns.log)
compares all 18 complete WFIRBIN1 files byte for byte with the [independently built original](logs/input.log).
The measured runs also execute the original IR verifier after the interval.

The production path has since changed. At [64f3782a](https://github.com/buster14a/buster/blob/64f3782a4e04f185cc39c6ec90ffc563e1651b24/src/buster/compiler/c_wavefront_opt_codegen.c#L796-L847),
the compiler already converts and consumes one function at a time, then rewinds the arena.
[The inliner](https://github.com/buster14a/buster/blob/64f3782a4e04f185cc39c6ec90ffc563e1651b24/src/buster/compiler/c_wavefront_opt_inline.c#L289-L324),
[rematerialization](https://github.com/buster14a/buster/blob/64f3782a4e04f185cc39c6ec90ffc563e1651b24/src/buster/compiler/c_wavefront_opt_b2_edge.c#L127-L128)
and [K-Emit](https://github.com/buster14a/buster/blob/64f3782a4e04f185cc39c6ec90ffc563e1651b24/src/buster/compiler/c_wavefront_opt_emit.c#L932-L933)
still read rows. [Home values and branch temporaries](https://github.com/buster14a/buster/blob/64f3782a4e04f185cc39c6ec90ffc563e1651b24/src/buster/compiler/c_wavefront_opt_b2.h#L296-L380)
also affect column sizing and type initialization. Even `stock_early` retains all the columns
for a whole module in this test. The driver check above uses its normal per-function
arena lifetime.

### Empty K-Match batches

[The untimed planner](scripts/match.py) records the row index and exact emitted opcode
sequence at every actual dispatch, after LiveDCE and folding. Reverse each function's trace
to recover virtual-mop order, since the original loop prepends its results.
[The table builder](scripts/bake.py) groups by [the row key](scripts/key.h), consisting of
opcode, type and two operand opcode tags. Out-of-range fields use tag zero.
Each integer-constant tag includes whether its value fits a signed 32-bit immediate.
An in-range raw operand field can be a non-value, such as a branch target.

For each of 1,744 distinct keys, choose the most frequent tuple of opcode, type and emitted
opcode sequence on this very trace. Its in-sample agreement is 145,477 / 161,434 (90.1%).
A multiplicative hash is collision-free on these keys and indexes a 128 KiB byte table.
These are candidate rules. Resolving disagreements, discovering folds, handling unseen keys,
the real emitters and WFMOP1 parity are all outside this test. The actual tuple gives
3,965 occupied batches across 40 windows of 64 functions. The proxy uses 3,218 batches
with a median of 10 rows and mean 50.17. See the [occupancy table](out/batches.tsv).

[The skeleton](scripts/batch.h) gets the dispatch masks, output ranks and variable result
lengths for free. Timed classification reads the original SoA inputs, computes tags
and lookup indices in groups of 16, and compresses records for eligible rows with
`vpcompressd`. Each record holds the candidate ID and row rank. Partitioning groups
records by rule within each window. A prefix sum over the actual lengths computes
destinations. Empty emitters place one four-byte marker at the first slot of each result.
A full emitter would fill all 213,705 virtual operations. Every result on this trace has length
one or more. An untimed check verifies every dispatch exactly once, its candidate,
its group and the first output slot against the scalar trace. A compiler barrier keeps
the intermediate and output stores observable across windows.

* `ready` starts with known candidates in output order. It pays only for grouping,
  the prefix sum and placing the markers.
* `opcode` uses opcode alone, skipping operand analysis and rule lookup.
* `key` stops after key generation, lookup and mask compression. It omits partitioning and placement.
* `scalar` includes the whole path with indexed stores into rule bins. `compress` uses
  a mask and `vpcompressd` for each distinct rule within each group of 16 records.
  Both get each bin's maximum capacity across windows in advance, as do `ready` and `opcode`.
* `hist` includes the whole path and determines bin sizes with a histogram and prefix sum.

The [proposed screen](https://github.com/buster14a/buster/issues/5678) is 4 cycles or less
to proceed and over 6 to stop. The denominator is all 282,115 input rows, including the
120,681 that never reach dispatch. Thus the cutoffs are 1.12846 M and 1.69269 M user cycles.
The earlier #5697 forecast for the replacement still needs an actual matcher to score it.

### Method

[The job script](scripts/job.sh) uses the official Clang 23.1.4 with `-O3 -march=znver5`,
the performance governor, CPU 2 and its SMT sibling offline. Each [comparison](scripts/measure.py)
rotates through three text placements (0, 512 and 1,024 bytes) and 24 rounds of a six-arm
balanced Latin square with reversals. Every arm runs in each order position four times per
placement. [Pinned thread counters](scripts/pmu.h) collect user cycles, user instructions,
user branch misses and kernel cycles in one group. Unequal running and enabled times fail
the run. Report the median of the three placement medians. Compute paired savings within
each round and placement first. Quartiles cover all 72 pairs. A positive saving favors the
second path. The K-Match primary sample is the first pass after input and oracle setup.
The separate 32-pass average tests sensitivity to reuse. In the [column binaries](logs/build-columns.log)
the padding moved the conversion and publishing routines, but the hot section kept
`wf_opt_ssa_finalize` at 0xdb300 in all three. This limits the sample of code layouts.
The [column log](logs/pair-columns.log) hashes the measurement script before its
K-Match-only branch was filled in. To verify that version's hash, run
`patch -s -o - scripts/measure.py < scripts/columns-version.diff | sha256sum`.
Both versions execute the same column code.

To reproduce, copy `scripts/` into a fresh issue directory on benchpress and set
`BUSTER` to a checkout containing both pinned revisions. Transfer the source archives if
the checkout lives elsewhere. Each [lock invocation](scripts/hold.sh) covers one build
with parity checks or one interleaved comparison.

```bash
git -C "$BUSTER" archive --format=tar.gz 8d3fbe8878f42c9db6fbe06e35869a2509920f62 src tools/wavefront > source.tar.gz
git -C "$BUSTER" archive --format=tar.gz 64f3782a4e04f185cc39c6ec90ffc563e1651b24 src tools/wavefront > driver.tar.gz
mkdir srcroot driver
tar -xzm -f source.tar.gz -C srcroot
tar -xzm -f driver.tar.gz -C driver
for job in input build-columns pair-columns build-match pair-match build-driver pair-driver; do
    bash scripts/hold.sh "$job" "$job" || exit 1
done
python3 scripts/summarize.py
python3 scripts/driver_summary.py
```
