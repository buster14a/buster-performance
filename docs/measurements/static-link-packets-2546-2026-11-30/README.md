# Runtime piece packets: local diagnostic evidence for #2546

Two balanced local campaigns found that contiguous runtime piece packets reduced the median fresh-process **static link-stage total by 10–12%**, with byte-identical output. Static binding/checking was about **18% faster**, with **28 fewer minor faults**; static PIE saved **29 faults**. The final implementation is [cfedede555033152bedbaf7e62d8bd5f1b052997](https://github.com/buster14a/buster/commit/cfedede555033152bedbaf7e62d8bd5f1b052997), based on `ad73e18c5`. Its exact tree, `a5f0ed8601eac4854b6d21f14cbfb6afadcedcdc`, is identical to tested local commit `f6648e5918e0b40e1487186b2a4409956be2c649`. The measured baseline is `cde94d260`.

These are internal-stage diagnostics on an AMD EPYC Zen 4 virtualized workspace. **The target 9700X was not measured, and these numbers are not full compiler or full-process timings.** The fresh-process fixture imports a real GCC object that calls `printf`; it does not parse or compile its C source during measurement.

## Main result

`link stage` below means the per-row sum of runtime open/validation, borrowed binding plus `link_check`, and executable writing. Preparation/import is timed separately. Values are medians, in milliseconds, calculated from complete per-row totals.

| Campaign | Output kind | Base fresh link stage | Packet fresh link stage | Change |
| --- | --- | ---: | ---: | ---: |
| 1: 80 processes per version/kind | Static | 1.598 | 1.412 | −11.6% |
| 1 | Static PIE | 1.684 | 1.494 | −11.3% |
| 1 | Dynamic PIE | 0.162 | 0.161 | −0.5% |
| 2: 48 processes per version/kind | Static | 1.539 | 1.381 | −10.2% |
| 2 | Static PIE | 1.564 | 1.381 | −11.7% |
| 2 | Dynamic PIE | 0.170 | 0.164 | −3.3% |

The component improvement is concentrated in binding:

| Campaign / kind | Base fresh bind/check | Packet fresh bind/check | Minor faults, base → packet |
| --- | ---: | ---: | ---: |
| 1 / static | 0.992 ms | 0.818 ms | 215 → 187 |
| 1 / static PIE | 1.004 ms | 0.820 ms | 216 → 187 |
| 2 / static | 0.986 ms | 0.804 ms | 215 → 187 |
| 2 / static PIE | 0.980 ms | 0.791 ms | 216 → 187 |

The tradeoffs are retained in the record. Opening and validating the packet snapshot costs roughly 10–25 µs more in most static cases (the second static-PIE campaign's increase is 7.4 µs). Warm dynamic total rises about **0.9 µs** in both campaigns: 40.294 → 41.216 µs, then 39.118 → 39.989 µs. Warm static totals improve from 0.687 → 0.665 ms and 0.678 → 0.644 ms; warm static PIE improves from 0.721 → 0.684 ms and 0.700 → 0.659 ms. The record does not claim that every path became faster.

The complete medians, p90 values, fault medians and work invariants are in [campaign-packets-summary.tsv](campaign-packets-summary.tsv) and [campaign-prefault-summary.tsv](campaign-prefault-summary.tsv). The second summary includes the rejected `prefault` experiment as a third version; the `head` rows are the packet implementation alone.

## What changed

Snapshot format 9 stores each runtime piece's 24 binding columns, name bytes and atom bytes in one contiguous packet. Binding validates the selected packet's hash before constructing its local view, then copies the needed binding data while retaining borrowed atom bytes. Global IDs and the selected member closure remain unchanged. The change reduces scattered reads and first-touch work for small static links; it does not remove snapshot identity, bounds or integrity validation.

The implementation also hashes complete 512-byte strides through eight independent VAES accumulator chains, leaving only the tail masked. [Assembly analysis](assembly/assembly-analysis.txt) and three instruction captures document the actual head measurement executable: the full-stride hash loop has no mask operations or vector spills, packet layout is unrolled without dynamic width-table dispatch, and hash comparison precedes the view call. These captures establish code shape and bounds, not target-machine throughput.

Snapshot sizes grow modestly: static 8,398,272 → 8,497,216 bytes, static PIE 8,397,664 → 8,496,632, and dynamic 3,281,600 → 3,293,984. Generated ELF sizes and content stay identical.

## Measurement design and limits

[fresh_link.c](fresh_link.c) includes the production linker/runtime modules and uses `bind_capacity_needed`, `bind_begin_borrowed`, `bind_end`, `link_check` and `executable_write`. [hello.c](hello.c) was compiled once by GCC 14.2.0 with `-O0 -fno-builtin -fPIE`; its only undefined symbol is `printf`. Both versions import those same bytes. The harness requires an already loaded snapshot on every iteration; priming occurs in separate processes for each binary. Every retained output write overwrites an existing regular file in place, as checked by the summarizer.

Each invocation performs ten iterations. Iteration 0 is the fresh-process observation; iterations 2–9 are the warm group. Iteration 1 remains in raw evidence but is omitted from both summary groups by a fixed rule. Thus campaign 1 has **80 fresh and 640 warm rows per kind/version**; campaign 2 has **48 fresh and 384 warm rows per kind/version**. These warm rows share process state and are not independent fresh processes.

Every iteration opens, maps and validates the snapshot anew, restores pristine writable input-object bytes, resets mutable arenas, imports, binds, checks, writes and releases the runtime mapping. Warm iterations reuse mutable arena pages, code and process state; they do not retain the runtime mapping. Input reading and initial undefined-symbol discovery, process startup, final cleanup, output execution and hashing are outside the timed stages. `all_stages_ns` also includes the separately timed preparation/import stage and supports the same direction of static improvement.

All timed processes ran sequentially on CPU 0 with one lane and `BUSTER_HUGE_PAGES=0`. Campaign 1 alternates base/head order; campaign 2 balances all six permutations of base/head/prefault. [ENVIRONMENT.md](ENVIRONMENT.md) retains exact commands, revisions, flags, sequence rules, host details and hashes. [HARNESS.md](HARNESS.md) preserves the original harness explanation.

No timing or fault outlier was filtered. **Every kind/version group in each campaign recorded one major fault in aggregate; those rows remain included.** The summaries explicitly report this rather than treating all samples as fault-free. The shared virtualized host produces wide timing tails, and no confidence interval, physical cold-cache claim, frequency control or hardware-counter qualification is supplied.

## Output equivalence and focused tests

Static, static PIE and dynamic outputs from base and head compare byte-for-byte identical. Repeated links also keep file size and build ID unchanged. All outputs execute with exit status 0 and exactly `hello, buster\n`. Prototype and forced-fallback outputs have the same hashes.

| Kind | ELF bytes | SHA-256 |
| --- | ---: | --- |
| Static | 699984 | `ef0ebeaa967e51a9b0ffe7931d023dce9b919baacb188820568afa0fabac7517` |
| Static PIE | 706808 | `f8952e91dbe7840947079eeeddc2141a424e2780a3ecdb69b6c17731df486b4d` |
| Dynamic PIE | 16488 | `af21c642f2c9c53e58cb122823549086dee02e7dbbf878e459b185c905ac8b04` |

The existing linker unity units were built with ordinary Release flags and a small retained dispatcher. Head checks completed as follows; the logs, dispatcher and exact build recipe are in [tests/release](tests/release/).

| Command | Checks | Failed |
| --- | ---: | ---: |
| `test-link` | 18024 | 0 |
| `test-executable` | 74981 | 0 |
| `test-static --cross-check` | 2018 | 0 |
| `test-dynamic --cross-check` | 85936 | 0 |
| `test-bind` | 2180 | 0 |
| `test-snapshot` | 29338 | 0 |
| `test-snapshot --seed 19` | 29338 | 0 |

Snapshot checks cover corruption, ranges, borrowed binding, old-format rejection, concurrent/atomic publication and the packet-specific mutation cases. Baseline snapshot checks total 7,239; expanded head coverage explains the larger count. The cross-checked `test-bind` logs have eight failures in both baseline and head because their GCC library-search end-to-end fixture tries to invoke `/proc/self/exe` as a full C compiler, which this dispatcher does not implement. Those logs are retained; they are not reported as a passing full-driver test.

The ASan/UBSan/bounds build passed snapshot (29,338 checks) and binding (2,180 checks) with leak detection disabled. The prior LSan-enabled attempt exited 86 because the environment prevented LeakSanitizer's required tracing, with its exact diagnostic retained. This is a documented coverage limit, not a successful leak check. [tests/sanitizer](tests/sanitizer/) contains the build/run scripts, dispatcher source, statuses and both attempts' logs.

The full local Release compiler build did not complete: its checker compilation was killed with exit 137, and the initial parallel attempt also encountered disk exhaustion. Focused ordinary Release units were then built successfully. No whole-compiler correctness or timing result is inferred from this workaround. The structural DCO audit for the local implementation commit is also retained.

## Larger workloads and the observed static-PIE concern

The existing `benchmark-link` was run twice per version, with AB/BA ordering, at 1, 2,000 and 102,400 generated workers, all three executable kinds, 11 repetitions and one CPU. All four commands exited 0 and their generated-program checks passed. These exercise larger binding/writing work and state restoration independently of the small imported-object harness.

The initial broad runs showed slower head totals for the largest static PIE: **15.9/18.7 ms versus 13.4/15.8 ms**. Much of the difference was in the writer, whose source this packet commit does not change; that observation was treated as a concrete risk, not discarded as irrelevant. Six additional balanced pairs, each restricted to 102,400 workers and static PIE with 21 repetitions, produced:

| Pair | Base direct path | Packet direct path |
| --- | ---: | ---: |
| 1 | 36.179 ms | 14.872 ms |
| 2 | 14.266 ms | 13.922 ms |
| 3 | 36.160 ms | 13.359 ms |
| 4 | 14.339 ms | 13.136 ms |
| 5 | 30.342 ms | 13.124 ms |
| 6 | 13.792 ms | 13.119 ms |

All twelve commands exited 0 and passed the generated-program checks. The original head slowdown was not reproduced in this follow-up. The baseline's much larger first-in-pair values in odd rounds show substantial order-sensitive variation, so these runs support correctness and investigation of the risk, not a precise large-workload speedup claim. All sixteen broad/targeted logs remain under [benchmark-link](benchmark-link/), including the original slower head results. No target-host regression qualification is claimed.

## Rejected staging-prefault experiment

**Do not land the prefault patch.** The final implementation is the packet change alone. The extra experiment advised only the actual 256 KiB-class staging allocation with `MADV_POPULATE_WRITE`, once per newly reached page-end high-water per lane per writer invocation. It did not populate an arena capacity estimate or change buffer lifetime.

In campaign 2, prefaulting improved fresh static totals another 27.4 µs (2.0%) and static PIE another 29.5 µs (2.1%) relative to packets alone. It worsened warm static by 7.7 µs (1.2%) and warm dynamic by 1.1 µs (2.8%); other changes were small or mixed. This limited extra benefit and added warm-path syscall cost did not justify adding it to the implementation.

The capability probe proves this host supports the advice: population returned 0/errno 0, caused 64 minor faults itself, and left zero faults for first writes to the 64 pages. The no-advice control and forced-`EINVAL` mode each faulted 64 times on first write. This explains why total writer-stage minor faults stay unchanged with successful population. Forced advice failure still generated byte-identical static, dynamic and static-PIE outputs. [PREFAULT.md](PREFAULT.md), the patch, C probe, failure-injection launcher and raw outputs retain this negative result in reproducible form.

## Evidence and reproduction

[campaigns.tar.gz](campaigns.tar.gz) holds all **912 original raw TSV files**, totaling 9,120 measured iteration rows. Its SHA-256 is `cfbeaa61b4095b7f7abe3ef841a31f80a2ff4fcfdc5f241fee6c7f0162608d5f`; [campaigns-members.txt](campaigns-members.txt) lists its members. Gzip integrity and comparison against original files were checked before archiving replaced the evidence-copy directories. Summaries remain separate for direct review.

```bash
sha256sum -c campaigns-sha256.txt
tar -xzf campaigns.tar.gz
cc -std=c17 -O2 -Wall -Wextra -Werror summarize.c -o summarize
./summarize campaign-packets/*.tsv > campaign-packets-summary.tsv
./summarize campaign-prefault/*.tsv > campaign-prefault-summary.tsv
```

The record includes sources and recipes, raw/summarized results, correctness witnesses, assembly captures and logs. It excludes toolchain binaries, runtime/ELF binaries, caches and the reproducible source overlay. Original measurements are attributable to the source revisions and executable hashes in [ENVIRONMENT.md](ENVIRONMENT.md); no unmeasured target-host result is substituted for them.
