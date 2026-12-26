# Classifying name bytes with a single lower bound

These measurements compare buster `64f3782a4e04f185cc39c6ec90ffc563e1651b24` (main) and `4542a2085485ff9f6c0aff1250eceec505f02b38` on a Ryzen 7 9700X. Both arms build complete standalone objects in fresh single-threaded invocations, with the input files resident. Timings and counters are from CPU 2 under the shared lock. The counter driver named `ready2` contains this change.

## Cost model

The lexer and the preprocessor both scan directive names. A bounded name scan previously formed separate masks for letters, digits and two special characters. The idea is to replace that arithmetic with a single 64-byte lookup and signed comparison. For the start of a name the same lookup works with a saturating decrement in parallel. This saves instructions each time the masks are formed. It also needs a constant in a vector register and does little to address branch prediction. At 2.26 IPC, fewer instructions are only useful to the extent that they shorten dependencies or relieve pressure on the front end or execution units.

[Hardware counters](counts.tsv) give per-project totals normalized to a common denominator of `toks_expanded` from the baseline trace driver's separate [census](census/). The trace run can do different work, especially for batches with header replay. Each [counter log](counters/) uses `perf stat -r 9` for one set of four events per pass. These are unpadded drivers. IPC is for user space. The kernel count covers the task and misses some of process exit.

| SQLite per reference token | Instructions | Branch misses | IPC | User cycles | L1I tag misses | Op cache misses | L2 data reads¹ | Kernel cycles |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| main | 152.517 | 0.94614 | 2.263 | 67.396 | 5.446 | 9.382 | 0.23784 | 4.866 |
| change | 152.137 | 0.94628 | 2.262 | 67.250 | 5.611 | 9.419 | 0.21464 | 4.783 |

¹ `l2_cache_req_stat.ls_rd_blk_c`, the specified load/store read-block event. See [the counter names and raw readings](counters/ready2-cache.log). Instruction-cache tag and op-cache misses count hardware lookups. A lookup can overlap other work.

On SQLite the original instruction count costs at least 19.06 cycles per reference token at eight instructions per cycle. At 25.6–35 cycles per miss, the branch misses cost 24.22–33.11 cycles per token before overlap. The saved 0.380 instructions per reference token cost 0.0475 cycles at that peak rate or about 0.168 at the original IPC. The observed change was −0.146 user cycles per token with almost unchanged branch misses. Six [affected functions](proof/function-bytes.txt) together shrink from 26,437 to 25,710 bytes, a reduction equivalent to 2.2% of the 32 KiB L1I. The SQLite L1I tag event actually rose.

## Encoding two predicates

If the six-bit index is i, the two nonnegative bytes mapping to it are i and i+64. Each digit and the dollar sign share a slot with a valid letter. Every other name byte is at least 65. Thus the set of valid bytes at a given index is an upper interval in signed order. A bound of 127 rejects all values, 63 picks the upper half, 0 admits both '$' and 'd', and a digit minus one admits the digit and the letter 64 above it. All bytes with bit 7 set are negative.

Only digits clear their bound by one. Every other name byte clears it by at least two. So comparing the signed saturating decrement of the input with the very same bound selects name starts. Saturation keeps −128 negative. The callers already have the padding for one unaligned vector load, and the final length is bounded by the logical end. The shared loop can read a full vector even for very short names.

In the same directive paths the mask through the first backslash is all ones if there is no backslash. Newline and backslash cannot occupy the same lane. Intersecting that mask with the newlines therefore answers whether there is a newline before any backslash. Its complement gives the existing conservative test for a possible splice.

## Counter checks

The [stage measurements](counters/ready2-stages.log) use seven warm iterations of the trace driver. Changes in the lexer and preprocessor are counted together below. The sum is for these two disjoint stages alone.

| Unit | Main M instructions | Change M instructions | Main M cycles | Change M cycles | ENCODE cycles |
| --- | ---: | ---: | ---: | ---: | ---: |
| SQLite | 29.388 | 29.120 | 14.522 | 14.498 | −1.12% |
| Shell | 13.405 | 13.239 | 6.325 | 6.322 | −1.10% |
| RAD Debugger | 139.701 | 138.670 | 49.022 | 48.913 | +0.29% |
| radbin | 53.715 | 53.205 | 20.389 | 20.348 | +0.20% |
| lnk | 54.318 | 53.831 | 21.074 | 21.020 | −1.18% |

Combined instructions fall on all five. Cycle differences are smaller than the variation in the untouched ENCODE control, whose displayed instruction counts stay the same. In the unpadded cold runs instructions fall on all eight projects, ranging from 77,727 fewer on c-testsuite to 1,398,552 fewer on musl. The latter also had 6,402 more branch misses and 0.77% more user cycles. This is a reason to check end-to-end times across placements.

The [exploratory patches](exploration/) apply individually to `ba27ff747`. The two larger lookup prototypes A and B have local parity checks only. C and D varied the treatment of very short names. E shares the padded name loop. F also changes ordinary token classification. G adds the backslash mask change to E. H tries a vector scan for short runs of spaces as well. G and the finished driver have [identical SHA-256 digests](proof/drivers.sha256). The G core log is the same run as the one labelled `ready2` in the summary. The diagnostic baseline from `dd18efec6` has the same driver digest as `64f3782a4`. Both arms of the sweep were built separately from the stated commits.

## Cold compile time


The [official report](sweep/report.log) gives head/main time ratios at every pad. Each arm ran with two copies in main, head, head, main order for 25 rounds. The repeated arms used fresh copies. Within each copy the harness uses the median after itself. These are fresh process launches throughout.

| Project | Main ms | Head ms | Mean time ratio | Throughput | Range of time ratios | Faster pads |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite | 9.0034 | 8.9852 | 0.99799 | +0.20% | 0.9943–1.0022 | 6/8 |
| Shell | 3.4255 | 3.4200 | 0.99840 | +0.16% | 0.9953–1.0013 | 6/8 |
| Lua | 7.7399 | 7.7065 | 0.99570 | +0.43% | 0.9903–1.0014 | 7/8 |
| musl | 25.4765 | 25.4347 | 0.99836 | +0.16% | 0.9940–1.0017 | 5/8 |
| c-testsuite | 2.4838 | 2.4719 | 0.99521 | +0.48% | 0.9911–1.0014 | 7/8 |
| RAD Debugger | 35.5609 | 35.5477 | 0.99963 | +0.04% | 0.9981–1.0023 | 6/8 |
| radbin | 10.0579 | 10.0253 | 0.99677 | +0.32% | 0.9921–1.0002 | 6/8 |
| lnk | 12.8304 | 12.7954 | 0.99728 | +0.27% | 0.9909–1.0022 | 6/8 |

[wall.tsv](wall.tsv) averages the two absolute times and the time ratio separately over eight pads. The throughput column is the reciprocal of the mean time ratio relative to 1. The geometric mean of those eight throughput factors is 1.00259× with equal project weights. 49 of 64 ratios are below 1. No cell required a second timing. [wall.c](src/wall.c) checks its times against the ratios read by the harness. The [manifest](sweep/manifest) and [raw samples](sweep/raw/) are included.

`buster-wf-cc`, head `4542a2085` over its base `64f3782a4` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `cc0a22cd63579cf0`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9993 | 0.9974 | 1.0022 | 0.9957 | 1.0010 | 0.9943 | 0.9949 | 0.9990 | **0.9980** | 1.0022 | 1.0013 | 1.58% |
| shell | 0.9966 | 0.9983 | 1.0008 | 0.9953 | 0.9982 | 0.9974 | 1.0013 | 0.9992 | **0.9984** | 1.0013 | 1.0014 | 0.70% |
| lua33 | 0.9963 | 0.9973 | 0.9942 | 0.9903 | 0.9940 | 0.9943 | 1.0014 | 0.9977 | **0.9957** | 1.0014 | 1.0019 | 0.55% |
| musl1336 | 1.0011 | 0.9996 | 0.9990 | 0.9950 | 0.9940 | 1.0017 | 1.0015 | 0.9951 | **0.9984** | 1.0017 | 1.0003 | 0.75% |
| ctest220 | 0.9914 | 0.9971 | 0.9911 | 0.9959 | 1.0014 | 0.9984 | 0.9943 | 0.9922 | **0.9952** | 1.0014 | 1.0052 | 1.09% |
| raddbg | 0.9997 | 0.9981 | 0.9996 | 0.9990 | 0.9984 | 1.0009 | 1.0023 | 0.9990 | **0.9996** | 1.0023 | 0.9995 | 0.75% |
| radbin | 1.0002 | 0.9921 | 0.9978 | 1.0001 | 0.9949 | 0.9944 | 0.9987 | 0.9960 | **0.9968** | 1.0002 | 1.0018 | 1.44% |
| lnk | 0.9959 | 0.9938 | 0.9995 | 0.9987 | 0.9963 | 0.9909 | 1.0022 | 1.0009 | **0.9973** | 1.0022 | 1.0003 | 1.52% |

Within the 1% gate: the slowest placement reads 1.0023.

The largest slowdown is 0.23%. All eight average times fell, with at least five of the eight placements faster on each project. No project won every placement. The equal-weight change is small and the controls put limits on that reading. The RAD Debugger difference of 0.04% is comparable to the main-again difference of 0.05%. On c-testsuite the 0.52% difference between the two runs of main exceeds the 0.48% apparent gain.

As an order check, [split.c](src/split.c) reads the same [samples](sweep/raw/). It compares the first head with the first main and the second head with the second main separately. These [two comparisons](split.tsv) give geometric mean throughput gains of 0.131% and 0.387%. For c-testsuite the first pair is 0.08% slower and the second 1.05% faster, explaining much of that gap. Using the samples after the other arm instead of after itself gives 0.244% across all eight. These are secondary analyses of the same sweep. They support a small aggregate effect and do not resolve a speedup for every individual project.

The pinned Clang 23.1.4 toolchain's LLD is the linker for both sweep arms. [The previous comparison](../wavefront-skip-carries-2026-12-26/README.md) shows why the system's GNU ld 2.44 left only seven distinct warm-function offsets for the standard eight pads on an unchanged baseline. In this experiment [all seven tracked functions](sweep/build.log) have eight distinct page offsets per arm. The two warm functions move relative to main, `wf_handle_directive` (0xaa0 to 0x710 at pad zero) and `wf_warp_inactive_if` (0x8e0 to 0x650). Thus the comparison includes a placement effect. The regular builds used for diagnostics and gates use GNU ld. No pads or other build or timing settings were changed between arms.

## Correctness

- [namecheck.c](src/namecheck.c) checks every byte in every lane, 131,072 bounded scans and 8,322 newline/backslash masks. [All passed](proof/check2.txt). The driver's permanent checks compare the two SIMD masks with the existing lexical grammar for all 256 bytes in all 64 positions.
- All eight exploratory drivers matched the unmodified compiler on the [1,594 fixed-time object hashes](../wavefront-skip-carries-2026-12-26/proof/local-objects.sha256). Both changed sweep drivers at pads zero and 3168 did too. The unmodified pad-zero driver was identical to the already checked one in the previous comparison. [Digests of the lists](proof/local-parity.txt) and of the [compiler binaries](proof/drivers.sha256) are included.
- The [first run](proof/gates2.log) passed the build. With other builds active, both Clang and Buster programs in an atomic value fixture hit the optimized checker's 30 s limit. That particular check accepted two equal failed statuses and empty files. The ordinary value checker failed on its own 120 s alarm. The [Clang](proof/atomic.clang.solo) and [Buster](proof/atomic.opt.solo) programs exited successfully with matching output when run by themselves. The [second attempt](proof/gates2rest.log) passed the value checks but found an existing directory when setting up the weak-symbol batch fixture. The [object digests](proof/reused.sha256) are from the directories left over from the first attempt.
- After those three directories were moved aside the [run from self through calls](proof/gates2clean.log) passed. This covers all 14 default gates with the original build. The parent comparison had 1,834 identical objects at each of -O0 and -O2. There were 41,964 call pairings over 2,700 signatures, with 50 discrepancies on the known lists and zero unexpected ones.
- The test namespace supplies X11 development links to installed libraries. The [only local runner change](proof/gate2-time.diff) raises one alarm for `wf_opt_b2_test_san --exec --inputs 40` from 120 to 480 seconds, as in the previous comparison. The compiler and its tests are unchanged by this adjustment. QEMU was unavailable for the optional test on a non-AVX-512 CPU.

## Reproduction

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
clang -O2 -Wall -Wextra -Werror -Itools/wavefront "$record/src/split.c" -lm -o /tmp/wf-split
clang -O2 -Wall -Wextra -Werror "$record/src/counters.c" -o /tmp/wf-counts
clang -O2 -march=native -fno-strict-aliasing -Isrc "$record/src/namecheck.c" -lm -o /tmp/wf-check
/tmp/wf-check
cd "$record"
/tmp/wf-counts
/tmp/wf-times sweep
/tmp/wf-split sweep
```

[observe.c](src/observe.c) includes the official corpus definitions. Build it on the same include path as `wall.c`. For an unpadded build, use the driver's exact options in `tools/wavefront/drivers.flags` and `BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags`. Put the drivers in `build/` or `ready2/` in a campaign directory containing the pinned inputs at `wavefront-inputs/`. Set `BUSTER_CAMPAIGN_DIRECTORY` to that directory. The first line of each [counter log](counters/) gives the arguments after the word `run`. For example, run `taskset -c 2 build/observe core build ram/base` inside the host lock, with `ram` a private tmpfs directory. For the local parity mode apply `src/parity.diff` to a separate copy of `src/observe.c` beside `src/touch.h`. Local comparisons used `LOCAL_INCLUDE="$(clang -print-resource-dir)/include"`. The cold measurements used the 9700X's headers. Run builds, tests, timings and counters on the 9700X under its shared lock. Auxiliary logs start inside the lock to exclude unrelated queue messages.
