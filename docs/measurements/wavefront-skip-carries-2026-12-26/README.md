# Finding conditional directives across blank runs in a skipped group

This is a strict single-threaded cold-process measurement of the wavefront C compiler on the Ryzen 7 9700X. The compiler builds standalone objects, with no state shared between invocations. The timing comparison is buster `ba27ff7473df1051d9c6a1013205b3fcfb414b51` (main) against `6705daa78354c4b5a4333fbb995c88a972b69eb6`. The two drivers have the same compile and link options. The driver in counter logs named `ready1` is the change. All times of the Zen 5 build are from CPU 2 on the shared 9700X, one lock hold per run, with resident input files.

## Cycle budget and experiment

Start with the unpadded drivers. [counts.tsv](counts.tsv) gives measured hardware events for every corpus. `perf stat -r 9` ran a cold compiler per sample and counted one set of four events per pass. The denominator is `toks_expanded` of the baseline trace driver's separate census in [census/](census/). This normalizes batch totals by a common count. The trace driver need not perform the same amount of header replay or token work. The rates below are per reference token. Cycle and instruction counts used for IPC are user-space events. The kernel column is the task's kernel cycles and omits part of process teardown.

| SQLite | Instructions | Branch misses | IPC | User cycles | L1I tag misses | Op cache misses | L2 data reads¹ | Kernel cycles |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| main | 152.517 | 0.94614 | 2.263 | 67.396 | 5.446 | 9.382 | 0.23784 | 4.866 |
| change | 153.575 | 0.93493 | 2.301 | 66.739 | 5.395 | 9.391 | 0.21312 | 4.537 |

¹ `l2_cache_req_stat.ls_rd_blk_c`, the specified load/store read-block event. See [the counter names and raw readings](counters/ready1-cache.log). The instruction-cache tag and op-cache miss events count hardware lookups. They do not measure unique instructions or independent stalls.

At an ideal eight instructions per cycle the baseline instruction stream alone would take 19.06 cycles per token, holding its instruction count fixed. At 25.6–35 cycles per miss, the baseline branch misses represent 24.22–33.11 cycles per token before overlap. The new path buys 0.01121 fewer misses per token for 1.058 more instructions on SQLite. That prices the saved misses at 0.29–0.39 cycles per token against at least 0.13 cycles per token for the additional instructions. These are scale estimates. They share front-end slots, and speculative work, load latency and code placement matter. Their difference does not predict the observed 0.66 cycles per token.

The single owner is LEX. We targeted the branches before a conditional is recognized, keeping the exact handling of nested conditionals, phase-2 splices, comment boundaries, header guards, error reporting and macro state in place. The plan was to spend a fixed amount of vector work for one block and issue no per-marker branch for rejected names. A [prior profile](../wavefront-4961-ceiling-2026-12-21/README.md) measured `wf_warp_inactive_if` at about 3.15% of user cycles on average, which limits the gain from changing this function alone. Its symbol grew from 2,524 to 2,820 bytes in the unpadded driver. This is a material cost in a 32 KiB L1I. It made sense to check both front-end counters and multiple layouts.

## How it works

The source of the wasted work showed up in a [diagnostic build](census/local-counts.log). For example, on `lnk` it visited 17,692 markers. In 8,530 visits there were blanks and then an irrelevant name. On Lua that was 6,671 of 19,007. A filter on the byte immediately after the marker lets all those cases through.

Number the positions of a 64-byte block from 0. Let M mark each `#` or `%`. Bit k of B says byte k+1 is a space or tab, except that B's high bit is always clear. Then

```text
T = (B + M) & ~B
```

has one set bit for the first nonblank after each marker. A carry cannot catch another marker because that marker's byte stops it in the preceding bit. If the run reaches the high bit, keep the bit unconditionally and finish the run there. Each surviving position is paired with the closest preceding marker by masking off the higher bits of M and finding the highest remaining set bit. A `%` always rechecks for an immediate colon with only splices removed.

The lookup on byte k+1 folded to six bits has a second job besides recognizing blanks exactly. Its value is a mask of permitted bits after subtracting the byte value of backslash from byte k+2 modulo 256. The allowed mask for `e` is 18, so both `l` (16) and `n` (18) pass. For `i` it is 10, so `f` (10) passes but `n` (18) fails. This drops `#include` even after intervening blanks. Zero passes for either splice. Gaps and the colon admit any byte. Some aliases survive, so a separate exact table checks the two unmodified bytes before any effect on the skip state. The hard cases still reach the existing phase-aware scanner.

The change runs this computation even for a block with no markers. Skipping those blocks with a branch (G) was compared with computing the mask unconditionally (I). [The paired control](controls/GI.tsv) favored I in seven projects at one placement, though differences here were small and often within same-build spread. [Exploratory diffs](exploration/) and counters cover returning to the marker mask with PEXT/PDEP (A, E, F), using the name mask (B, C), adding the second-byte filter (G), different exact tests (H, J) and removing the empty-block branch (I, J). The final refactor of I changed register choices. Its own counters and the official sweep below are the evidence for the shipped source.

## Stage check

The separate trace driver ran `--perf-stages 7`. These are warm user counters for the five single-unit projects. The LEX columns alone own the effect being tested. Do not add them to the cold deltas.

| Project | LEX cycles, M, main → change | Instructions, M | Branch misses, K |
| --- | ---: | ---: | ---: |
| SQLite | 9.138 → 8.955 | 18.551 → 19.279 | 120.76 → 114.71 |
| Shell | 4.814 → 4.611 | 9.920 → 10.043 | 63.10 → 57.95 |
| RAD Debugger | 26.933 → 26.546 | 69.565 → 69.640 | 234.01 → 222.93 |
| radbin | 10.635 → 10.367 | 23.662 → 23.646 | 130.49 → 123.44 |
| lnk | 11.038 → 10.690 | 24.810 → 24.765 | 132.02 → 124.45 |

As controls, ENCODE instructions held at 5.777, 1.820, 16.742, 3.372 and 5.692 million in the same order. ENCODE cycles changed by −0.91%, −0.32%, −0.23%, −0.20% and −1.18%. FUNC_BODY instructions also held at the displayed precision, with cycles down 0.59–2.62%. These are untouched stages. Layout and run conditions can move cycles across the compiler. The LEX branch event change, and the repeated cold comparisons across placements, carry more weight than any single warm cycle count.

Branch misses fell in all eight [cold runs](counts.tsv). Task user cycles fell in seven, with lnk up 0.25% at this one placement. The larger differences in kernel time between those two passes are outside the change's scope.

## Fresh-process wall time

The first build with GNU ld 2.44 [stopped before timing](proof/ld-bfd-placements.log). On this Debian 13 builder, offsets 0 and 3168 of unchanged main put `wf_warp_inactive_if` at 0xf00 and `wf_handle_directive` at 0x0c0 in both binaries. The zero pad puts the warm section before the aligned hot sections. Positive pads declare the hot sections first. That makes the warm section's zero-pad page offset dependent on which code the linker put before it. With the pinned toolchain's `ld.lld` as `ld` for both arms, those two offsets of `wf_warp_inactive_if` are 0x8e0 and 0xf00. All seven functions have eight distinct positions in [each arm](sweep/build.log), including the shipping pad of zero. `wf_handle_directive` follows the changed function and moved by 304 bytes relative to main at every pad. Read the results across placements and use the stage counters as a second check. None of the eight pads, compiler flags, benchmark code, samples or thresholds changed. The unpadded counter builds and the normal gate builds use GNU ld. The two LLD binaries at pad zero and the changed build at pad 3168 were also checked locally against the original 1,594 objects. Their [lists of hashes](proof/local-parity.txt) matched.

Seven projects were faster at every placement. The equal-weight geometric mean throughput gain over all eight was 0.77%, with 61 of 64 comparisons faster and none requiring retiming. The largest gains were shell (+1.41%), Lua (+1.30%) and c-testsuite (+1.03%). Treat musl as flat. Its mean time ratio of 0.9980 is the same as the main-again control, with three slower placements and a worst ratio of 1.0038.

The [official report](sweep/report.log) gives head/main time ratios at every pad. Each arm ran with two copies in main, head, head, main order for 25 rounds. The repeated arms used fresh copies. Within each copy the harness uses the median after itself. These are fresh process launches throughout.

| Project | Main ms | Head ms | Mean time ratio | Throughput | Range of time ratios | Faster pads |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite | 8.9776 | 8.9323 | 0.99496 | +0.51% | 0.9928–0.9963 | 8/8 |
| Shell | 3.4236 | 3.3760 | 0.98610 | +1.41% | 0.9828–0.9899 | 8/8 |
| Lua | 7.7461 | 7.6463 | 0.98712 | +1.30% | 0.9840–0.9908 | 8/8 |
| musl | 25.4587 | 25.4084 | 0.99804 | +0.20% | 0.9882–1.0038 | 5/8 |
| c-testsuite | 2.4847 | 2.4593 | 0.98980 | +1.03% | 0.9860–0.9968 | 8/8 |
| RAD Debugger | 35.2154 | 35.0967 | 0.99663 | +0.34% | 0.9943–0.9994 | 8/8 |
| radbin | 10.0297 | 9.9586 | 0.99292 | +0.71% | 0.9890–0.9962 | 8/8 |
| lnk | 12.8160 | 12.7310 | 0.99336 | +0.67% | 0.9903–0.9981 | 8/8 |

[wall.tsv](wall.tsv) averages the two absolute times and the time ratio separately over eight pads. The throughput column is the reciprocal of the mean time ratio relative to 1. The geometric mean of those eight throughput factors is 1.00770× with equal project weights. 61 of 64 ratios are below 1. No cell required a second timing. [wall.c](src/wall.c) checks its times against the ratios read by the harness. The [manifest](sweep/manifest) and [raw samples](sweep/raw/) are included.

`buster-wf-cc`, head `6705daa78` over its base `ba27ff747` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `3cb105b5cd0fc712`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9928 | 0.9950 | 0.9949 | 0.9951 | 0.9963 | 0.9951 | 0.9949 | 0.9955 | **0.9950** | 0.9963 | 0.9995 | 0.60% |
| shell | 0.9871 | 0.9899 | 0.9863 | 0.9836 | 0.9839 | 0.9828 | 0.9870 | 0.9881 | **0.9861** | 0.9899 | 1.0016 | 0.90% |
| lua33 | 0.9892 | 0.9840 | 0.9908 | 0.9843 | 0.9851 | 0.9888 | 0.9886 | 0.9861 | **0.9871** | 0.9908 | 1.0015 | 0.94% |
| musl1336 | 1.0007 | 1.0012 | 0.9996 | 0.9882 | 0.9962 | 1.0038 | 0.9991 | 0.9955 | **0.9980** | 1.0038 | 0.9980 | 1.11% |
| ctest220 | 0.9887 | 0.9894 | 0.9874 | 0.9968 | 0.9860 | 0.9869 | 0.9885 | 0.9948 | **0.9898** | 0.9968 | 1.0045 | 0.97% |
| raddbg | 0.9983 | 0.9965 | 0.9950 | 0.9967 | 0.9995 | 0.9943 | 0.9965 | 0.9963 | **0.9966** | 0.9995 | 1.0001 | 0.65% |
| radbin | 0.9937 | 0.9938 | 0.9926 | 0.9962 | 0.9919 | 0.9890 | 0.9920 | 0.9942 | **0.9929** | 0.9962 | 1.0002 | 1.13% |
| lnk | 0.9903 | 0.9907 | 0.9948 | 0.9981 | 0.9928 | 0.9925 | 0.9920 | 0.9957 | **0.9934** | 0.9981 | 1.0010 | 1.18% |

Within the 1% gate: the slowest placement reads 1.0038.

## How much work would fit in one thousandth of today's time?

The [exit-only experiment](controls/empty.tsv) replaces one arm of `wf_bench --corpora` with a tiny static executable that performs the exit syscall immediately. It produces no output and performs no compilation. Its printed byte rate has no meaning. This control measures the price of launching and reaping a fresh process with that project's argument list, using the same sample protocol. The table gives the faster of the two exit-only arms to favor the target. Each arm is the mean of two copy medians after themselves, with 13 rounds. The main column uses the four full compiler copies from that experiment.

| Project | Main ms | Budget µs at 1,000× | Exit only µs | Distinct input bytes | Object bytes |
| --- | ---: | ---: | ---: | ---: | ---: |
| SQLite | 8.968 | 8.968 | 17.267 | 10,204,409 | 1,569,952 |
| Shell | 3.405 | 3.405 | 17.939 | 2,622,552 | 627,392 |
| Lua | 7.675 | 7.675 | 17.763 | 1,502,961 | 593,336 |
| musl | 25.247 | 25.247 | 83.397 | 2,391,158 | 3,372,328 |
| c-testsuite | 2.448 | 2.448 | 25.643 | 548,341 | 460,248 |
| RAD Debugger | 35.509 | 35.509 | 19.106 | 35,552,690 | 7,564,024 |
| radbin | 9.987 | 9.987 | 18.635 | 10,258,136 | 1,052,064 |
| lnk | 12.780 | 12.780 | 18.655 | 11,155,298 | 1,621,344 |

The [footprint pass](controls/footprint.log) used `-MD` separately and counted each source or header once by device and inode. It counted output files separately and required one per unit. It did not time anything. Seven projects miss the budget just launching the empty program. On the eighth, even a hypothetical full read of RAD Debugger's 35,552,690 bytes at two 64-byte loads per cycle and 5.6 GHz takes 49.6 µs before any other work. This is a conditional full-read model. Dependency files do not prove every byte must be read by every conceivable compiler, and the empty program is an observation on this system. Neither constitutes a universal impossibility proof. [Whole-core kernel measurements](../wavefront-5673-kernel-floor-2026-12-21/README.md) also put the current kernel cost alone far above a 100× budget for the large projects.

## Correctness and reproduction

The [gate logs](proof/) cover all 14 default gates with `--arch vector` and the parent drivers supplied to `objcheck`. The initial local RAD link lacked the X11 development link name. Exposing the ordinary development symlinks in the test mount namespace let the run resume from RAD with the same compiler binaries. The checked driver binaries and test inputs stayed the same. The local sanitizer run needed a [longer timeout](proof/gate1-time.diff) for `wf_opt_b2_test_san --exec --inputs 40`. The original alarm fired after the native-code checks, with zero mismatches at that point. Only this test's alarm in a scratch copy of the runner went from 120 to 480 seconds. The repository's runner is unchanged. QEMU was unavailable for the optional test on a non-AVX-512 CPU.

- The parent's 1,834 objects at each of -O0 and -O2 matched byte for byte, with no refusals. The earlier, separate local hash comparison (`local-parity.txt`) covered the eight corpora, 1,594 objects, with date and time fixed as in the object checker.
- The calling-convention test ran 41,964 pairings across 2,700 signatures. The 50 signatures with discrepancies were all on the reviewed lists and also differed between Clang and GCC. There were no unexpected results.
- The existing conditional fixture now tests 896 skipped groups at LF and CR LF, including more than a block of blanks, multiple markers, the non-digraph `% :` and a splice in a conditional.
- [check.c](src/check.c) checks the production helpers against the designated prefix set for all 65,536 pairs. It requires the surviving marker to be recoverable for 5,427,840 combinations of pair, position and blank length, and checks all 256 byte values for accidental blank aliases.
- The unpadded counter baseline was built from `dd18efec6`. A clean rebuild from `ba27ff747` gave the same SHA-256 for `buster-wf-cc`, recorded in [drivers.sha256](proof/drivers.sha256). Optimizer and documentation changes intervened. The sweep builds both arms from the stated commits. The exploratory patches apply individually to `dd18efec6`. The diagnostic count build is `skipcnt2.diff` with the local system headers.

Use the repository's pinned Clang 23.1.4 and its `tools/ci/fetch-pinned.c wavefront` inputs. Run the following in a checkout of the tested commit, with `record` the absolute path of this directory and `inputs` the absolute path of the inputs. Use an absolute, new path for `work` and set `base` to the parent drivers' directory. The official send and report commands assume access to the shared 9700X. The harness takes the host lock separately for each hold.

```sh
clang -O2 tools/wavefront/wf_bench.c -lm -o build/wf_bench
clang -O2 tools/wavefront/wf_gates.c -o build/wf_gates
build/wf_gates --arch vector --inputs "$inputs" --parent-cc "$base/buster-wf-cc" --parent-opt "$base/buster-wf-opt"
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
mkdir -p "$work.ld"
ln -s "$(command -v ld.lld)" "$work.ld/ld"
PATH="$work.ld:$PATH" build/wf_bench --sweep build "$work" "$inputs"
build/wf_bench --sweep send "$work" "$owner" "$title" "$link"
build/wf_bench --sweep report "$work"
clang -O2 -Wall -Wextra -Werror -Itools/wavefront "$record/src/wall.c" -lm -o /tmp/wf-times
clang -O2 -Wall -Wextra -Werror "$record/src/counters.c" -o /tmp/wf-counts
clang -O2 -march=native -fno-strict-aliasing -Isrc "$record/src/check.c" -lm -o /tmp/wf-check
/tmp/wf-check
cd "$record"
/tmp/wf-counts
/tmp/wf-times sweep
/tmp/wf-times controls/empty 13
/tmp/wf-times controls/GI 15
```

[observe.c](src/observe.c) includes the official corpus definitions. Build it on the same include path as `wall.c`. For an unpadded build, use the driver's exact options in `tools/wavefront/drivers.flags` and `BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags`. Put the drivers in `build/` or `ready1/` in a campaign directory containing the pinned inputs at `wavefront-inputs/`. Set `BUSTER_CAMPAIGN_DIRECTORY` to that directory. The first line of each [counter log](counters/) gives the arguments after the word `run`. For example, run `taskset -c 2 build/observe core build ram/base` inside the host lock, with `ram` a private tmpfs directory. For the footprint measurement apply `src/footprint.diff` to a separate copy of `src/observe.c` beside `src/touch.h`, compile as `build/footprint` and run `build/footprint deps build ram/footprint`. The same procedure with `parity.diff` gives the local `same` mode. Local comparisons used `LOCAL_INCLUDE="$(clang -print-resource-dir)/include"`. The cold measurements used the 9700X's headers.

The exit-only control was built with `clang -O3 -nostdlib -static -fno-pie -Wl,-s -Wl,--build-id=none -fno-asynchronous-unwind-tables src/start.c -o empty/buster-wf-cc`. For the two auxiliary comparisons, the environment of `wf_bench --corpora` selected all eight corpora, `BENCH_WAVEFRONT_MODE=balanced`, `BENCH_WAVEFRONT_COPIES=2` and `BENCH_WAVEFRONT_REPS` of 13 or 15, with `BENCH_BASE_BINARY` and `BENCH_HEAD_BINARY` naming a sibling in each driver's directory. The raw samples are in [controls/](controls/). All 9700X builds, checks, counters and timing runs use the shared lock. Auxiliary logs start inside the lock to exclude unrelated queue messages.
