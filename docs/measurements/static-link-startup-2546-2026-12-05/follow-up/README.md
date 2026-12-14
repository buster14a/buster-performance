# Static startup follow-up on the 9700X

The final measured source is [d25ddb073](https://github.com/buster14a/buster/commit/d25ddb073842b95a389c43c2379f788c246da205). The archived fixed list ran under the shared lock on CPU 2 using the Release compiler. Both hello programs, the three independently primed application fixtures and the additional layout fixtures produced byte-identical runnable outputs. All six linker suites passed, including the focused checks for malformed application relocations and a runtime relocation whose final target becomes TLS.

| Median | Baseline | Final candidate |
| --- | ---: | ---: |
| Whole static build, 31 fresh processes | 1.6584 ms | 1.5097 ms |
| Whole dynamic build, 31 fresh processes | 1.2292 ms | 1.2459 ms |
| Fresh static link, 11 independent stage-clock processes | 0.425 ms | 0.313 ms |
| Snapshot open | 0.049 ms | 0.056 ms |
| Bind and check | 0.199 ms | 0.106 ms |
| Write | 0.176 ms | 0.151 ms |
| Minor faults in the three link stages | 175 | 66 |
| Increase in peak RSS across the stages | 4,828 KiB | 3,324 KiB |
| Warm one-worker, four-unit direct static link | 0.2668 ms | 0.2690 ms |
| First build with an empty cache, 15 runs per compiler | 6.640 ms | 7.573 ms |
| Static snapshot size | 8,812,092 bytes | 9,582,952 bytes |

The measured fresh-to-warm gap is 0.0440 ms using the original stage clocks. Each fresh link is the sum of open, bind/check and write in the same process, then the median across processes. The warm comparison is the original benchmark, which uses a generated program and the copying bind API. The archived source calls `puts`. A separate fixture calls `printf`.

In 48 interleaved rounds per compiler, the archived fixture's static link fell from 0.5015 to 0.3550 ms. The `printf` static link fell from 0.4930 to 0.3495 ms. The matched whole static build measured 1.7638 and 1.6412 ms. Its dynamic control measured 1.2609 and 1.2529 ms.

## Fixed-list repetitions

| Pair | Whole static baseline / PR, ms | Fresh link baseline / PR, ms | Warm direct PR, ms |
| --- | ---: | ---: | ---: |
| 1 | 1.6713 / 1.5052 | 0.432 / 0.560 | 0.2694 |
| 2 | 1.6595 / 1.5054 | 0.427 / 0.313 | 0.2682 |
| 3 | 1.6593 / 1.5012 | 0.430 / 0.315 | 0.2703 |
| 4 | 1.6606 / 1.5252 | 0.429 / 0.318 | 0.2661 |
| 5 | 1.6573 / 1.5010 | 0.428 / 0.319 | 0.2671 |
| 6 | 1.6654 / 1.4983 | 0.431 / 0.315 | 0.2695 |

Across the six repeated captures, the median of the fresh link medians was 0.3165 ms. The median of the corresponding warm one-worker benchmark results was 0.2688 ms. Each individual pair is shown above.

The PR’s first clocked repetition took 0.560 ms. Its individual static links ranged from 0.317 to 0.707 ms. The median whole process in that clocked capture took 2.499 ms static and 1.734 ms dynamic. The next two clocked captures took 1.703–1.718 ms static and 1.417–1.419 ms dynamic. All three had the same median link fault count (66) and peak-resident growth (3,324 KiB). The cause of the slower capture is undetermined. All captures are included.

## Comparing the same driver fresh and warm

The production binary linked the archived source with its original stage clocks in 0.297 ms warm (median of invocations 2–12 in one process). The fresh median was 0.313 ms in the primary fixed-list capture. The warm generated-input benchmark reported 0.2690 ms for the same binary. Repeated driver invocations used the same tmpfs for output and a primed per-binary cache. GDB called the original main function and the exit helper was disabled for the repeated driver.

A separately built diagnostic compiler placed six monotonic-clock reads around open, bind/check and write. The ordinary invocation used no stage-clock flag. A paired run enabled the original stage clocks and kept the six reads. The table shows medians of the per-invocation sums in milliseconds. Fresh cells have 31 processes each. Warm cells use invocations 2–12 of the same program in one process. Every output matched the primary binary byte for byte.

| Timed interval begins at | Run | Fresh, ordinary command | Fresh, stage clocks enabled | Fresh, original stage report | Warm, ordinary command |
| --- | ---: | ---: | ---: | ---: | ---: |
| Driver entry | 1 | 0.2868 | 0.2861 | 0.300 | 0.2908 |
| Driver entry | 2 | 0.2886 | 0.2853 | 0.298 | — |
| Driver entry | 3 | 0.2865 | 0.2845 | 0.297 | — |
| End of selection | 1 | 0.2848 | 0.2843 | 0.297 | 0.2886 |
| End of selection | 2 | 0.2867 | 0.2854 | 0.298 | 0.2842 |
| End of selection | 3 | 0.2852 | 0.2837 | 0.297 | 0.2838 |

The end-of-selection probe starts the open interval immediately after the selection mark, including the target-feature and alias checks before driver entry. Both probes include the same bind and write work. Their reads bracket productive work, and the original stage report also charges time spent collecting resource counters at the preceding marks. The production timings above use the unmodified stage reporter.

To reproduce the driver control, use the parent scripts to build the final source and prepare the tool directory described in the parent README. Run `warm-driver.sh` with the production compiler. `instrument-driver.py` adds the entry probe to the compiler, and `instrument-selection.py` moves its first timestamp back to the original selection boundary. `measure-plain.sh` runs the fresh commands. `measure-boundaries.sh` records the end-of-selection control and `diag-host.sh` records the driver-entry control. Each reported row has its individual stderr files and invocation list under `results/untimed-*` in the archive.

## What changed

Static snapshots place startup members together and store partial bindings for both 64-member and larger archive windows. A prepared group records which COMDAT signatures it expects and the capacity its original members would have needed. The binder checks membership, strong definitions, signature state and the original and prepared bytes before replaying a group. It rechecks final global target classes and validates all application fixups. Other selections follow the ordinary archive path. The directory also records the capacity closure and stores naturally aligned packet columns in width order.

The `coarse` trial used larger groups without preparing discarded COMDAT members, plus a writer relocation specialization. `compact` added the packed directory and capacity closure. `positions` saved static writer offsets during counting. `fragments` enabled the signature-aware groups. `combined` added the writer change to those groups. `columns` validated cumulative column widths and contiguous record intervals. `selected` used that directory check and limited eager page population to the spans of selected packets, with the original writer layout. All source patches are relative to e4cb8961a. The numbered timing captures correspond to `coarse` 5, `compact` 7, `positions` 8, `fragments` 9, `combined` 10, `columns` 11 and `selected` 12. The requested PR uses **columns**.

## Which pages faulted

Ten additional compilers per version ran under `strace` and `perf`. The stage's resource-counter deltas and the three trailing release marks locate the bind and write intervals between the compiler's own `getrusage` calls. The realtime timestamps place fault samples within those intervals. All performance medians above come from separate runs.

| Bind/check, median per compiler | Clock minor faults | Sampled faults | Static snapshot | Anonymous or unidentified |
| --- | ---: | ---: | ---: | ---: |
| baseline | 73 | 73 | 53 | 20 |
| compact | 31 | 7 | 1 | 6 |
| fragments | 41 | 8 | 2 | 6 |
| columns | 41 | 8 | 2 | 6 |

All 83 sampled faults during the baseline writer came from anonymous or unidentified mappings. The final writer had six sampled faults, one in the compiler image and five anonymous or unidentified. The static binder uses `MADV_POPULATE_READ`. Its resource counter includes faults without separate address samples, so only sampled faults can be assigned a mapping. The issue's original 103-fault observation used an earlier compiler.

An independent capture ran 20 compilers per version without stage clocks and classified the faulting instruction. Baseline bind/check instructions touched a median of 53 snapshot and 19 anonymous or unidentified pages. Compact bind/check instructions touched one and five respectively.

## Resident memory during binding

A separate GDB run read the compiler’s `/proc/PID/smaps` at the two original source marks that bracket binding. Each cell is a median of five fresh processes. Values are changes in current resident KiB between the marks. The production stage report measures the increase in the process-wide peak. All programs ran and matched the two reference executables byte-for-byte.

| Version | Snapshot | Anonymous and heap | Stack | Compiler image | Other files | Other mappings | All mappings |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| base | 3392 | 76 | 0 | 0 | 0 | 0 | 3468 |
| columns | 2144 | 20 | 0 | 0 | 0 | 0 | 2164 |

The `resident-raw.tar.gz` archive contains all ten GDB logs and the extracted TSV. The raw snapshots group private anonymous maps and the process heap together. The `resident-kib.tsv` file gives the two readings for every process, and `capture-resident.sh` and `resident.gdb` reproduce them. These runs are separate from the timing and fault-sampling runs.

## Reproduction

The parent directory contains the timing and correctness scripts. Extract its preceding raw archive and this directory's `raw.tar.gz` into the same directory. Run `python3 ../scripts/summarize.py results baseline:1 src:4 src:5 src:7 src:8 src:9 src:10 src:11 src:12`. `candidates.tsv` and `fixed-and-clocks.tsv` contain the summarized results. `interleaved-stages.tsv`, `new-inputs.tsv`, and the hashes in this directory belong to the final candidate. The raw archive includes the corresponding vectors and native test logs for each version.

`confirm-fixed.sh` repeats the unmodified fixed list, stage clocks and warm link three times per compiler. It alternates baseline-first, candidate-first and baseline-first pairs. Its per-replay tables are in the `confirm-*.tsv` files.

`layout-inputs.py` compares the actual driver against the baseline for ordered constructors, naturally and explicitly aligned data, named section bounds and a zero-fill area larger than two GiB. Each source is compiled and executed as both a static executable and a static PIE. `snapshot-base.txt` and `snapshot-fullcheck.txt` in the archive are auxiliary nine-run static snapshot benchmarks of the baseline and the parent record's candidate.

For native profiling, place `capture-faults.sh`, `stage-faults.sh`, `procbench` and the binaries beside the archived hello fixture. Run the scripts under the host lock. For an offline replay, extract `fault-traces.tar.gz` and run `python3 stage-faults.py results/stage-faults-baseline base` and `python3 fault-summary.py results/faults-baseline/samples.gz base`. Use the candidate's tag and binary name for its capture. The archived samples keep timestamps where needed, faulting instruction names and mapping names. Numerical addresses are omitted. Each replay was checked against its published TSV.
