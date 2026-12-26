# Integrated qualification for [Buster PR #6482](https://github.com/buster14a/buster/pull/6482)

The [review](https://github.com/buster14a/buster/pull/6482#issuecomment-8090355351) asked for qualification after the periodic loop pass landed. Both comparisons in this directory use the same pair on the Ryzen 7 9700X. The base is [`d4857bbeb`](https://github.com/buster14a/buster/commit/d4857bbebb88a166be6c184e5cadcd216c98a71e), which includes #6473, #6477 and #6478. The candidate is [`11112b980`](https://github.com/buster14a/buster/commit/11112b980a3dd9c8349c09c253684ad538dfee60), including the new tests in `wf_opt_b2_graphs.c`. As [requested in review](https://github.com/buster14a/buster/pull/6482#issuecomment-8091991100), this pair does not include #6484 or #6485. The [original record](../README.md) covers the earlier revisions.

## K-LiveDCE

**The integrated pair passed the 6 M cycle gate.** RAD Debugger saved 9.037 M, 8.959 M and 8.629 M user cycles per iteration at pads 0, 512 and 1,024 respectively. The 54-second comparison ran from 11:29:20 to 11:30:14 UTC on 26 December 2026. A positive saving means the candidate used fewer events.

| Corpus and event | Base | Candidate | Paired saving | Control spread |
|---|---:|---:|---:|---:|
| RAD Debugger cycles | 59,569,873 | 50,633,482 | **8,958,963** | 189,726 |
| RAD Debugger branch misses | 557,010 | 561,219 | −4,088 | 1,204 |
| SQLite cycles | 20,858,358 | 20,416,873 | 470,613 | 71,047 |
| SQLite branch misses | 319,996 | 316,909 | 3,170 | 626 |
| Lua cycles | 466,087 | 437,982 | 27,890 | 1,431 |
| Lua branch misses | 351.4 | 342.4 | 5.9 | 11.9 |

SQLite and Lua cleared both regression checks at every placement. Lua’s branch-miss difference was smaller than the control spread. RAD Debugger retired 21.076 M fewer instructions per iteration. Its branch misses rose beyond the same-copy spread at every placement. [#5692](https://github.com/buster14a/buster/issues/5692) gates that counter on SQLite and Lua. The candidate’s stage text including order helpers and cold paths totaled 26,520 bytes at all placements, up from 24,976 and within 32 KiB.

[Paired results](kernel/head-results.txt) · [Raw counters](kernel/head-perf.txt) · [Symbol sizes](kernel/sizes.txt)

Clang 23.1.4 and LLD from the project’s pinned toolchain built both runners on the Cloud worker with [the same Zen 5 release flags](../build.sh). The 9700X received the six executables and the three [unchanged IR files](kernel/inputs.sha256). The [checksums](kernel/bench.sha256) were verified on arrival and after timing. The [measurement harness](../measure.c) interleaved six rounds of base, candidate and a second copy of base on CPU 2 in a single exclusive hold. It rotated arms, placements and corpora. The [reader](../read.c) divides the difference between long and short counts by the number of extra iterations. It takes the median paired difference per placement and the median of those three results. The same-copy spread uses absolute differences between the matching baseline copies. Each column uses its own median. The raw counters are unchanged. The lock wait omits unrelated jobs.

## Correctness

GitHub’s test merge `710aef75b` combined `4f7314b1d` and `11112b980` for [the PR run](https://github.com/buster14a/buster/actions/runs/51941976586). The [three B2 executables](kernel/merged.sha256) from that merge were byte-identical to the candidate’s at each pad. This is a separate check of the kernel build. The driver ratios below use `d4857bbeb` as their baseline.

The [verifier and hashes](kernel/head-verify.txt) show byte-identical WFMOP1 outputs. [Live-in comparisons](kernel/live-all.txt) include all reachable rows with a live-in table, live masks and cross-block numbering. All files also matched the earlier comparison byte for byte.

| Input | Rows | WFMOP1 bytes | Peak arena bytes, base | Peak arena bytes, candidate |
|---|---:|---:|---:|---:|
| RAD Debugger | 92,845 | 14,986,996 | 6,964,992 | 7,006,016 |
| SQLite | 43,956 | 5,038,847 | 1,143,360 | 1,143,360 |
| Lua | 1,460 | 189,826 | 877,504 | 896,704 |

The [B2 self-test](https://github.com/buster14a/buster/blob/11112b980a3dd9c8349c09c253684ad538dfee60/tools/wavefront/wf_opt_b2_graphs.c#L532-L723) compares all five rows of each parsed loop with an independent fixed point. The SSA loop uses the small-function path. The other loop reads a mutable home directly on the backedge of a phi. The nested graphs use homes 0 and 64 at both widths. In a separate scratch build, adding an extra phi bit at the latch failed the row comparison. Forcing the optimized path for a phi that takes a home failed the solver check. Reading only the first word of the home table failed both widths.

## Optimizing driver

**The [driver comparison](sweep/report.md) passed the 1% gate.** The slowest ratio of candidate to base time was 1.0011 for the shell at pad 1,056, a 0.11% increase. All 16 cells finished in two holds (99.38 and 67.45 seconds). No repeats were needed. The mean changes were smaller than the largest spreads between baseline copies. The data support the regression check without establishing an end-to-end speedup.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9973 | 0.9991 | 0.9978 | 0.9989 | 0.9979 | 0.9985 | 0.9962 | 0.9973 | **0.9979** | 0.9991 | 1.0000 | 0.69% |
| shell | 0.9989 | 1.0004 | 1.0011 | 0.9994 | 0.9992 | 0.9956 | 0.9985 | 0.9975 | **0.9988** | 1.0011 | 0.9997 | 0.36% |

The [build log](sweep/build.log) records the placement checks, and the [manifest](sweep/manifest) identifies all inputs and binaries for sweep `77958f11756ce95c`. The [raw files](sweep/raw/) each end with a receipt. The [hold log](sweep/holds.log) contains the harness’s timing and progress lines. Each placement used 25 rounds in the order base, candidate, candidate, base, with four fresh copies per build. A ratio above 1.01 triggers a repeat at that placement with eight copies, whose ratio decides the gate.

## Reproduction

Use the [original commands](../README.md#how-to-reproduce) with `base` and `head` from the exact commits above. Omit the pilot and use the same [IR hashes](kernel/inputs.sha256). Run the build, verifier, size and [direct live-in comparison](../README.md#correctness) commands on the build host. The timing step runs on the 9700X under the shared lock. For the driver follow [the sweep guide](https://github.com/buster14a/buster/blob/11112b980a3dd9c8349c09c253684ad538dfee60/docs/commands/wavefront-timing.md) with `BUSTER_SWEEP_DRIVER=buster-wf-opt`, the default inputs and the base above. Build on the 9700X under the lock, then use `wf_bench --sweep send` and `report`.

To replay both tables from this directory offline, set `BUSTER` to a checkout of `11112b980`.

```sh
clang -std=c17 -O2 -Wall -Wextra -Werror ../read.c -lm -o /tmp/read-6482
/tmp/read-6482 head < kernel/head-perf.txt | cmp - kernel/head-results.txt
clang -O2 -I"$BUSTER/tools/wavefront" ../sweep/replay.c -lm -o /tmp/replay-6482
(cd sweep && /tmp/replay-6482 | cmp - report.md)
```
