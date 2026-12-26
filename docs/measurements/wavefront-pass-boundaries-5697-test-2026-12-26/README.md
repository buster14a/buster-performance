# B2 stage batching saves 0.79 M cycles on SQLite

Follow-up to [buster#5697](https://github.com/buster14a/buster/issues/5697) · 26 December 2026 ·
Ryzen 7 9700X (`benchpress`), one core. The [predictions](https://github.com/buster14a/buster-performance/blob/4ae04c0fee3425e124e3e75350522f0fac1c03ce/docs/measurements/wavefront-pass-boundaries-5697-2026-12-26/README.md)
were fixed before this run. The test uses the same historical B2 revision and SQLite input.
This is a measurement of a standalone harness. There are no compiler changes.

**[Cross-function stage batching](https://github.com/buster14a/buster/issues/5620) wins every
pair and falls short of the 1.2 M cycle gate in every pair.** The first block measures
**47.559 M** user cycles against **47.950 M** predicted. The error on the frozen quantity is
`abs(47.950 − 47.559) / 47.559 = 0.82%`. The prediction got the decision right but missed
most of the gain. It predicted 0.21 M saved. Measured against the same-binary control, the
saving is **0.791 M (1.64%)**, and 0.845 M in reverse order. Even the unmodified stock driver
costs only 0.726 M more than the staged driver in the first block.

| [Schedule](out/summary.tsv) | First block, M cycles | Reversed, M cycles | First block, M instructions | First block, K branch misses | First block, Op-Cache share |
|---|---:|---:|---:|---:|---:|
| Original driver | 48.285 | 48.240 | 99.712 | 791.2 | 91.73% |
| Control, by function | 48.350 | 48.340 | 99.761 | 789.3 | 91.71% |
| By stage within each window | 47.559 | 47.494 | 99.749 | 794.2 | 97.41% |

The 30 [paired differences](out/paired.tsv) span 0.363–0.958 M cycles saved, median 0.851 M.
The control and staged loops retire almost the same number of instructions. Decoder ops
fall from 13.95 M to 4.49 M. The Op-Cache share exceeds the assumed 96%, while branch misses
rise by 4.9 K. The supply counters include speculative work and their sum changes.
They cannot isolate the cost of rereading the data.

**The 30% test is still open.** Stage batching passes on total cycles. The relative error on
the saving is 73%, a reminder that the total-cycle test alone can accept a poor estimate
of the gain. The other test needs an actual rule-batched matcher. If either prediction misses
by more than 30% of measured cycles, discard the rule for go/no-go decisions.

## What we could test about K-Match

[The proposal](https://github.com/buster14a/buster/issues/5678) describes a census and a
possible implementation. The stock matcher measures **11.123 M cycles and 192.9 K misses**
in the first block (39.43 cycles and 0.684 misses per input row), 11.051 M and 193.4 K in the
second. The **35.47 cycles and 0.363 misses per row** forecast is for the unbuilt replacement.
The control cannot score it.

The separate counting build confirms 161,434 actual dispatches across 282,115 input rows.
For each dispatch it records the opcode, type and sequence of emitted virtual opcodes
(213,705 emitted). These [grouping examples](out/batches.tsv) test the assumption of 50
dispatched rows per rule batch. The last column uses information only available after
matching. None of these groupings is a rule table.

| Window | Mean rows per opcode | Per opcode and type | Per opcode, type and emitted sequence |
|---|---:|---:|---:|
| One function | 5.52 | 4.43 | 3.74 |
| 64 functions, as forecast | 120.38 | 67.97 | 40.72 |
| 1 MiB stage windows | 67.04 | 39.54 | 24.17 |

In 64-function windows the last grouping gives 3,965 occupied batches, with a median of
only 9 rows. At the assumed two misses per batch, it would cost 7,930 misses in total,
versus 6,457 in the forecast. Reusing the 1 MiB windows would raise that estimate to 13,356.

### Which branches a key might remove

The [IBS Op profile](logs/profile.log) sampled dispatched operations (`cnt_ctl=1`, user mode,
period 400,003) over 1,800 iterations of `match` per placement, separately from timing.
The [reader](scripts/ibs.py) uses valid instruction addresses with both BrnRet and BrnMisp set.
Of 619,381 samples, 2,576 are mispredictions in the matcher and its helpers.
There were no lost or throttled records. We filtered by symbol because the
`match` process also runs liveness. This omits shared routines. The shares below
are sample estimates. The retired branch-miss totals come from `perf stat`.

| [Classification](out/shares.tsv) of [sampled sites](out/sites.tsv) | Miss samples | Share |
|---|---:|---:|
| Opcode dispatch, `wf_b2_soa_match+0x449` | 1,034 | 40.1% |
| Other tests on opcode, type width, direct operands' opcodes or immediate fit | 441 | 17.1% |
| State and loop control, including 505 at the remaining-rows test | 836 | 32.5% |
| Deeper operands, mixed tests or unresolved | 265 | 10.3% |

[The mapping](scripts/classify.py) uses offsets within each [stock function](https://github.com/buster14a/buster/blob/8d3fbe8878f42c9db6fbe06e35869a2509920f62/src/buster/compiler/c_wavefront_opt_b2_soa.c#L1535-L2816).
A fused compare and jump can report the compare or the jump. For example, the loop over
call arguments reports both `match_call+0x157` and `+0x15a`. Each sample counts once.
[Raw site counts](out/ibs.tsv) retain the instruction and source line for checking the assignments.

The key appears to determine **1,475 / 2,576 = 57.3%** of sampled misses
(56.5–58.3% by placement), above #5678's 50% screening threshold.
In the main symbol alone the share is 1,269 / 2,135 = 59.4%.
The forecast assumes 70% removable in that symbol. Knowing a branch's outcome does
not guarantee its removal. Even with the assumed five cycles of overhead per input and
two misses per batch, reaching 9.5 M cycles with 3,965 batches requires removing
`(11.123 M − 9.5 M + 5 × 282,115) / 27 + 2 × 3,965 ≈ 120.3 K` misses, or 62.4% of
the measured total. The unclassified sites leave this question open.

## What changed in the test

The [input build](logs/input.log) used Buster [8d3fbe8878](https://github.com/buster14a/buster/tree/8d3fbe8878f42c9db6fbe06e35869a2509920f62),
Clang 23.1.4 and the 9700X's SQLite corpus. It reproduced the [B2 record's](../wavefront-opt-b2-5523-2026-12-20/README.md)
`sqlite3.wfir` byte for byte (SHA-256 `927570613482a702271901686b35fd6a743aedd1cf79bb71bc60840d99df9046`).
The [build log](logs/build.log) gives the binary hashes and addresses. The stock executable
at pad 0 puts LiveDCE, Match and RA at `dc80`, `e660`, `ff00`, the [original addresses](../wavefront-opt-b2-5523-2026-12-20/meta/nm_armB_p0.txt).
Linking 512 or 1,024 bytes of padding moves each symbol by that amount.

[The harness](scripts/prepare.py) adds a runtime choice to a copy of the B2 test driver.
`control` runs the original per-function loop. `stage` calls the **same three kernel symbols in
the same binary** in [window order](scripts/schedule.h). It computes liveness for every function
in the window, matches every function and finally allocates registers, in source order each time.
It keeps the intermediate buffers until the window ends and reuses the register allocator's
scratch after each function. Neither the timed kernels nor the compiler checkout changed.

An untimed [sizing pass](scripts/plan.h) gives this emulation the advantage of knowing the
allocation sizes in advance. [Greedily append](scripts/windows.py) consecutive functions while
their padded columns, CFG and auxiliary arrays, function and result structures, combined liveness
and matching arenas, and the window's **largest** RA arena fit in 1 MiB. This counts allocated
capacity, including unused space. It excludes shared setup, machine code and stack frames.
[80 windows](out/windows.tsv) cover 2,544 functions. The largest multi-function window occupies
1,048,336 bytes. Six functions with 39,473 rows in total exceed the cap and run alone.
The comparison charges for executing the schedule. A production scheduler would also need
to find the boundaries.

[Verification](logs/verify.log) runs the original B2 verifier and compares each schedule's
actual timed-mode dump with its output at every placement. All nine comparisons reproduce
`85efbedc9bbaf4133d12bc0a9f5659c11d81bb02ee943c32b85004f70585cb56` (WFMOP1).
That establishes equivalence on this input to the historical B2 output only.

## Scoring and reproduction

[One interleaved comparison](scripts/measure.py) ran under the 9700X lock on CPU 2 with
its SMT sibling offline, `performance` governor. Each `perf stat` process executes the selected mode
ten times or loads once. For each counter and mode separately, average five fresh processes
per placement, then take the median across 0/512/1024. As in B2 §3, use `(all − load)/10`
for the three stages and `(match − live)/10` for K-Match. This excludes the input load
and row conversion. Score the first block. The second reverses order as a sensitivity check.
Also [pair by round and placement](out/paired.tsv) to show the spread. Positive savings
mean the staged schedule took fewer cycles. [Raw counters](out/pmu.csv) include running
percentages, the driver's count sums and its internal times. We [rejected the initial attempt](logs/rejected-six-events.log)
at its first sample because the cycle counter ran only 38% of the time. The [completed run](logs/pair.log)
used separate processes for the four core events and the two supply events (`r02aa` for Op-Cache,
`r01aa` for decoder). All 480 processes reported 100% counter running time.

Run from a fresh issue directory on benchpress with a copy of `scripts/`, Python 3.11+
and the paths in [job.sh](scripts/job.sh). Set `BUSTER` to a clone containing the revision
below, or transfer the source archive made with the first command.
[hold.sh](scripts/hold.sh) takes the lock separately for each run, records exit status and
host activity, and omits the lock waiter's private metadata. Keep the logs and raw tables
with the summaries. The large files under `bin/` are disposable.

```bash
git -C "$BUSTER" archive --format=tar.gz 8d3fbe8878f42c9db6fbe06e35869a2509920f62 src tools/wavefront > source.tar.gz
mkdir srcroot
tar -xzm -f source.tar.gz -C srcroot
for step in input build verify pair profile; do
    bash scripts/hold.sh "$step" "$step" || exit 1
done
python3 scripts/summarize.py
python3 scripts/classify.py
```
