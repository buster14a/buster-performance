# Static startup follow-up on the 9700X

The compact snapshot at [336cd8a2f](https://github.com/buster14a/buster/commit/336cd8a2f19d7510a1ca56dfab3dc663ee646fb7) puts naturally aligned columns in width order. The directory holds the size and member set of the CRT capacity closure, so the driver sizes only additional application dependencies. The parent record describes the prepared bindings and validation shared by all candidates. Each compressed source patch here is relative to the parent record's baseline, e4cb8961a.

## Timing

The archived fixed list uses 31 whole compiler processes per row. Eleven separate stage-clock processes supply the median of each run's sum of snapshot open, bind/check and write. The warm comparison is the same compiler's one-worker, four-unit direct link. All measurements used Release on CPU 2 under the benchpress lock. Baseline medians were 1.6584 ms for the static build, 0.425 ms for the fresh link and 0.2668 ms warm. The compact snapshot measured 1.5505 ms, 0.357 ms and 0.2696 ms respectively. The 0.0874 ms fresh-to-warm gap remains. The fixed dynamic control rose from 1.2292 to 1.2468 ms. The `coarse` experiment combined larger groups and a writer relocation specialization. Its fresh link measured 0.359 ms.

In the 48-round interleaved comparison, compact's archived static link measured 0.392 ms against its paired baseline of 0.494 ms. A distinct program calling `printf` measured 0.394 ms against 0.4945 ms. The executables ran and matched byte-for-byte in all three link modes. Separate tests with an unrelated cache primer verified static and static PIE links for interposition, TLS and a callback into the program. Cold whole-build medians in 15 alternating runs per compiler were 6.585 and 7.263 ms. The static snapshot grew from 8,812,092 to 8,985,360 bytes. The six native suites include the focused regression for an invalid application relocation through the accelerated checker.

## Which pages faulted

Ten separate compilers ran with stage clocks under `strace` and `perf`. Each run produced exactly one consecutive pair of `getrusage` deltas matching the reported executable and write stages. The syscall timestamps delimit those intervals in the realtime-clock fault stream. This diagnostic is separate from all wall and stage timing measurements.

| Stage and binary | Clock minor faults | Sampled faults | Static snapshot | Anonymous or unidentified |
| --- | ---: | ---: | ---: | ---: |
| Baseline bind/check | 73 | 73 | 53 | 20 |
| Compact bind/check | 31 | 7 | 1 | 6 |
| Baseline write | 83 | 83 | 0 | 83 |
| Compact write | 5 | 5 | 0 | 5 |

Every row held in all ten runs. Compact prefaults selected snapshot ranges using `MADV_POPULATE_READ`. Its bind-stage resource counter includes 24 faults without address samples. The mapping columns classify only the sampled faults. Anonymous or unidentified combines heap, anonymous and unresolved mappings. The issue's original 103-fault observation was on an earlier compiler.

An independent capture ran 20 compilers per version without stage clocks and classified the faulting instruction. Baseline bind/check instructions touched a median of 53 snapshot and 19 anonymous or unidentified pages. Compact bind/check instructions touched one and five respectively. The attribution by instruction and the attribution by stage have different boundaries.

## Reproduction

The parent directory contains the timing and correctness scripts. Extract `raw.tar.gz` beside the parent raw archive, then run `python3 ../scripts/summarize.py results baseline:1 src:4 src:5 src:7`. The output includes all fixed-list rows, individual stages, stage fault and resident-set deltas, and warm times. `candidates.tsv` identifies the results by candidate. `snapshot-base.txt` and `snapshot-fullcheck.txt` in the archive are auxiliary nine-run static snapshot benchmarks of the baseline and the parent record's candidate.

For native profiling, place `capture-faults.sh`, `stage-faults.sh`, `procbench`, and the two binaries beside the archived hello fixture. Run both scripts under the host lock for `base baseline` and `compact-bin compact`. For an offline replay, extract `fault-traces.tar.gz` and run `python3 stage-faults.py results/stage-faults-baseline base` and `python3 fault-summary.py results/faults-baseline/samples.gz base`. Use the compact directory and `compact-bin` for the other capture. The archived samples keep timestamps where needed, faulting instruction names and mapping names. Numerical addresses are omitted. Each replay was checked against its published TSV.
