# Count braces and parentheses with byte sums

## Cost on the Ryzen 7 9700X

In the [baseline counter run](pilot/parent4-core.log), SQLite took 67.536 user cycles per [reference token](https://github.com/buster14a/buster-performance/tree/d9e30029d0edeb0e2b0a64839243eb4e7f7ad715/docs/measurements/wavefront-name-bounds-2026-12-26/counts.tsv) at 2.278 instructions per cycle. The denominator is 689,270 expanded tokens from the earlier SQLite census. Executing 153.818 instructions at a maximum of eight per cycle takes at least 19.23 cycles. The 0.942 branch misses per token cost 24.11–32.97 cycles at 25.6–35 each, before overlap. The [cache event group](pilot/parent4-cache.log) counted 5.562 L1I tag misses, 9.588 Op Cache misses and 0.219 L2 data reads per token. The kernel added 4.663 measured cycles. These counts miss part of process exit. The floor, recovery estimate and cache costs overlap.

The full-block scan in `wf_structure_tile` executed 1,520,520 of the baseline's 106,022,067 instructions on SQLite. Even removing every instruction in that function would save only 1.43% of the instruction count. The aim here was to shorten the chain of vector shuffles and additions between blocks while leaving the token, depth and mask arrays intact. The tile stage has other consumers of those arrays.

## Count two depths together

Each token contributes 0, 1 or 2 to its biased depth, depending on whether it closes, does neither or opens. Multiplication by a word of eight 1 bytes gives the inclusive sums in a group of eight. Each sum is at most 16. The last bytes from the eight groups give eight totals, which fit with the other counter's totals in one 128-bit register. A second multiplication in each half gives sums up to 128. No sum can carry across a byte in either multiplication.

Shift the group sums one byte within each half to get the prefix before each group. Add the previous block's depth and broadcast the result to the tokens in that group. The result at position *i*, counting from 1, includes *i* extra units. Subtract *i* in byte arithmetic. The low eight bits agree even for unbalanced or wrapped input. The final group totals minus 64 advance both counters. On a partial last block only the last live token supplies the outgoing carry. The deferred declaration path uses the same calculation with a zero initial depth.

## Measurements from the two drivers

[Parent a4b60ac0f](https://github.com/buster14a/buster/commit/a4b60ac0fd49a2683be47e66b524fc857cc36589) and [candidate a862d7354](https://github.com/buster14a/buster/commit/a862d735434391bca3d3fc540de7db113778e01c) used the same compiler and flags. The [driver hashes](proof/variants.log) match between direct compilation and assembly of the uninstrumented listings. The [pilot](pilot/depth5-core.log) used `perf stat -r 9` on CPU 2 under the 9700X lock with no placement padding. Deltas are candidate minus parent. Negative values mean fewer instructions, stack references, misses or cycles.

| Project | Structure loop instructions Δ | Δ % | Stack references Δ | All instructions Δ | Branch misses Δ | User cycles Δ | Δ % |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | -390393 | -25.67 | -86919 | -420044 | -216 | -190975 | -0.41 |
| shell | -111312 | -25.68 | -24780 | -116927 | +166 | -25148 | -0.15 |
| lua33 | -312646 | -25.55 | -70031 | -327403 | -3741 | -176233 | -0.46 |
| musl1336 | -1233705 | -23.96 | -293739 | -1314274 | +12913 | +603376 | +0.53 |
| ctest220 | -42668 | -21.64 | -11094 | -47923 | +19 | +57900 | +0.59 |
| raddbg | -3436501 | -25.03 | -785337 | -3527810 | +26 | -2232897 | -1.32 |
| radbin | -803018 | -24.95 | -183984 | -837182 | +335 | -613436 | -1.29 |
| lnk | -902341 | -23.96 | -215293 | -961380 | -8051 | -523110 | -0.84 |

[blocks.c](src/blocks.c) counts visits to each assembly block and to the fall-through edge of conditional jumps. [Base](pilot/base.tsv) and [candidate](pilot/head.tsv) tables weight the instruction counts from assembly by the number of visits. The stack column counts explicit references to the stack pointer. The minority column counts how often a branch took the less common outcome. It is unrelated to predictor state. No timing comes from those builds.

Only the dynamic counts in the first three columns are specific to `wf_structure_tile`. They exclude the separate tail and deferred declaration routines. That function shrank from 1,830 to 1,754 bytes and the tail from 1,255 to 1,176. On SQLite the loop saved 0.566 instructions per reference token. Across one run per project the loop saved 7,232,584 instructions and 1,671,177 stack references. The full compiler retired fewer instructions on every project. User cycles rose on musl and c-testsuite. On musl 12,913 extra branch misses alone price at 0.331–0.452 million cycles before overlap. The full compilation has branches outside the scan and changed function addresses. The placement sweep below is the wall-time test.

## Earlier stage check

A [prototype](pilot/prototype.diff) on [7b7c81d0a](https://github.com/buster14a/buster/commit/7b7c81d0a91fcd162c4428dadeed119c34592afe) changed the full blocks and tail and left deferred declarations alone. The following **warm** STRUCT rows come from the per-iteration averages in `--perf-stages 7` of [the parent](pilot/parent3-stages.log) and [the prototype](pilot/depthReady-stages.log) on the five single-unit projects. The tracing driver and revision differ from the cold sweep. Values are in millions.

| Project | User cycles before | After | Instructions before | After |
| --- | ---: | ---: | ---: | ---: |
| sqlite3 | 0.730 | 0.638 | 2.093 | 1.691 |
| shell | 0.214 | 0.187 | 0.598 | 0.484 |
| raddbg | 4.269 | 3.648 | 15.265 | 12.556 |
| radbin | 0.846 | 0.698 | 2.986 | 2.340 |
| lnk | 0.902 | 0.745 | 3.158 | 2.475 |

## Cold single-threaded compilation

The [official report](sweep/report.log) gives head/main time ratios at every pad. Each round ordered the builds main, head, head, main. The harness used four fresh copies per build and 25 rounds. It used the medians after the same build. These are fresh process launches throughout.

| Project | Main ms | Head ms | Mean time ratio | Throughput | Range of time ratios | Faster pads |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 8.9713 | 8.9538 | 0.99806 | +0.20% | 0.9936–1.0020 | 6/8 |
| shell | 3.3798 | 3.3784 | 0.99961 | +0.04% | 0.9933–1.0027 | 5/8 |
| lua33 | 7.6279 | 7.6351 | 1.00095 | -0.10% | 0.9977–1.0061 | 4/8 |
| musl1336 | 25.3542 | 25.3886 | 1.00136 | -0.14% | 0.9975–1.0064 | 3/8 |
| ctest220 | 2.4591 | 2.4592 | 1.00006 | -0.01% | 0.9927–1.0078 | 4/8 |
| raddbg | 35.0534 | 34.8554 | 0.99435 | +0.57% | 0.9925–0.9965 | 8/8 |
| radbin | 9.9688 | 9.9104 | 0.99415 | +0.59% | 0.9891–0.9972 | 8/8 |
| lnk | 12.7202 | 12.6489 | 0.99441 | +0.56% | 0.9848–0.9987 | 8/8 |

[wall.tsv](wall.tsv) averages the two absolute times and the time ratio separately over eight pads. Each throughput change is the reciprocal of the mean time ratio minus one. The geometric mean of the eight throughput factors is 1.002140×, or +0.214% with equal project weights. 46 of 64 comparisons favored the candidate and 5 project means were lower. [wall.c](src/wall.c) checks its times against the ratios read by the harness. The [manifest](sweep/manifest) and [raw samples](sweep/raw/) are included.

`buster-wf-cc`, head `a862d7354` over its base `a4b60ac0f` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `2ad2927e0aee0a6c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9960 | 0.9971 | 1.0008 | 0.9993 | 0.9936 | 0.9974 | 0.9984 | 1.0020 | **0.9981** | 1.0020 | 1.0011 | 1.22% |
| shell | 1.0015 | 0.9933 | 1.0000 | 1.0027 | 0.9991 | 0.9996 | 0.9997 | 1.0011 | **0.9996** | 1.0027 | 1.0016 | 0.58% |
| lua33 | 1.0000 | 0.9986 | 1.0057 | 0.9977 | 1.0061 | 1.0000 | 0.9984 | 1.0011 | **1.0009** | 1.0061 | 1.0013 | 1.28% |
| musl1336 | 1.0023 | 1.0001 | 0.9991 | 1.0064 | 0.9975 | 0.9999 | 1.0030 | 1.0026 | **1.0014** | 1.0064 | 0.9991 | 0.74% |
| ctest220 | 1.0035 | 1.0078 | 0.9927 | 1.0004 | 0.9981 | 1.0002 | 0.9984 | 0.9995 | **1.0001** | 1.0078 | 1.0042 | 1.06% |
| raddbg | 0.9958 | 0.9947 | 0.9928 | 0.9965 | 0.9936 | 0.9933 | 0.9925 | 0.9956 | **0.9944** | 0.9965 | 0.9999 | 0.52% |
| radbin | 0.9972 | 0.9945 | 0.9927 | 0.9972 | 0.9915 | 0.9955 | 0.9891 | 0.9956 | **0.9941** | 0.9972 | 0.9980 | 1.66% |
| lnk | 0.9848 | 0.9987 | 0.9934 | 0.9965 | 0.9938 | 0.9969 | 0.9946 | 0.9965 | **0.9944** | 0.9987 | 0.9986 | 3.01% |

Within the 1% gate: the slowest placement reads 1.0078.

## Controls and interpretation

The [two pairings](split.tsv) gave +0.177% for the first candidate against the first main and +0.251% for the second candidate against the second main. Timing after the other build gave +0.177%. [split.c](src/split.c) reads the same samples in all three cases. Recomputing the equal-project gain from the unrounded ratios and leaving out one project at a time gives +0.161% to +0.264%. Omitting one pad at a time gives +0.197% to +0.239%.

The largest and most consistent effect was on RAD. The three related projects were faster in all 24 comparisons and their geometric mean improved by 0.573%. The other five together were flat (−0.001% using the values in [wall.tsv](wall.tsv)). SQLite improved in both pairings. Shell and c-testsuite changed sign between the two pairings. Lua and musl were slightly slower on average. All 64 placements passed the 1% gate. The worst time increase was 0.78% on c-testsuite, which had 1.06% spread across its main copies.

The [layout check](sweep/build.log) matched the page offsets of five of seven monitored functions on all pads. Both `wf_handle_directive` and `wf_warp_inactive_if` moved back by 256 bytes without padding and by 80 bytes modulo the page at every other placement. Pad 1584 moved the seven functions back a whole page as well. The [symbol addresses](proof/placement.tsv) come from `nm -n` on the 16 sweep drivers. Code placement remains a possible source of variation. The two pairings and the other-predecessor samples share the same drivers and host.

## Correctness

All 14 gate groups passed across the recorded runs. The [build and self suite](proof/gates5-orig.log) used stock deadlines and required QEMU. The [ordinary value checks](proof/self-values.log) covered 230 units and 65 tile targets. The optimized driver matched the expected output across 213 units. The [first run of the remaining groups](proof/gates5-san.log) reached the 120-second limit for the sanitizer IR test under concurrent load. [The retry](proof/gates5-retry-san.log) passed all 25 IR groups with that same 120-second limit. Both runs used [one local change](proof/gate-time.diff) extending a separate B2 sanitizer execution deadline from 120 to 480 seconds. The [B2 test](proof/san_opt_b2_test.log) still used 40 inputs. [C++ and calling conventions](proof/gates5-tail.log) passed.

The parent and candidate produced identical objects for all 1,837 units at each of `-O0` and `-O2`. The control-flow check left one function unfollowed at each level. The check compared the bytes of every object. The exported sources have no `.git` directory, which caused the git diagnostics while the runner was recording metadata. The [tree check](proof/revisions.log) separately checked the tracked files. The [ABI test](proof/gates5-tail.log) ran 41,964 pairings with 50 known signature discrepancies and no surprises.

[An extracted C17 check](src/scan.sh) tested all 65,536 pairs of initial depths, 512 consecutive opening or closing delimiters of each kind, all 390,625 patterns over eight positions in a five-symbol alphabet and mixed blocks of arbitrary bytes. Each [run](proof/check.log) checked 849,377 calls covering 226,326,592 tokens. A [second check](src/lazy.sh) compared 196,992 slices against the prior implementation. It checked the entire result including the two depth arrays, five masks, padding and end markers. Both checks passed with Clang and GCC on the native host and with Clang through the AVX2 layer under UndefinedBehaviorSanitizer.

The [instrumented](proof/variants.log) and [AVX2](proof/v3.log) drivers matched all 1,594 local baseline objects. [Style](proof/style.log) passed. The baseline module table lacks the new linker module. With [the pending correction](proof/modules.diff) from [#6488](https://github.com/buster14a/buster/pull/6488), the [module checker](proof/modules-icf.log) found zero problems.

## Reproduction

Use the repository's pinned Clang 23.1.4 and its `tools/ci/fetch-pinned.c wavefront` inputs. Run the following in a checkout of the tested commit, with `record` the absolute path of this directory and `inputs` the absolute path of the inputs. Use an absolute, new path for `work`. Set `base` to the parent drivers' directory and `base_sha` to the base commit in the manifest. The default linker was GNU ld 2.44. The official send and report commands assume access to the shared 9700X. The harness takes the host lock separately for each hold.

```sh
mkdir -p build
clang -O2 tools/wavefront/wf_bench.c -lm -o build/wf_bench
clang -O2 tools/wavefront/wf_gates.c -o build/wf_gates
build/wf_gates --arch vector --require-qemu --rad-system-headers --inputs "$inputs" --parent-cc "$base/buster-wf-cc" --parent-opt "$base/buster-wf-opt"
export BUSTER_SWEEP_BASE="$base_sha"
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
build/wf_bench --sweep build "$work" "$inputs"
build/wf_bench --sweep send "$work" "$owner" "$title" "$link"
build/wf_bench --sweep report "$work"
clang -O2 -Wall -Wextra -Werror -Itools/wavefront "$record/src/wall.c" -lm -o /tmp/wf-times
clang -O2 -Wall -Wextra -Werror -Itools/wavefront "$record/src/split.c" -lm -o /tmp/wf-split
cd "$record"
/tmp/wf-times sweep
/tmp/wf-split sweep
```

Set `parent` to an absolute path to the parent sources, `candidate` to the directory containing the unpadded candidate driver and `tmp` to a new scratch directory. The local checks require Bash and GNU tools. Use a host that supports the target instructions.

```sh
set -eu
mkdir "$tmp"
here=$PWD
(cd "$tmp" && bash "$record/src/scan.sh" "$parent" "$here")
(cd "$tmp" && bash "$record/src/lazy.sh" "$parent" "$here")
bash "$record/src/count.sh" "$parent" "$PWD" "$inputs" "$tmp/count"
cmp "$tmp/count/base/driver-check" "$base/buster-wf-cc"
cmp "$tmp/count/head/driver-check" "$candidate/buster-wf-cc"
cmp "$tmp/count/base.tsv" "$record/pilot/base.tsv"
cmp "$tmp/count/head.tsv" "$record/pilot/head.tsv"
```

The [local object comparison](src/count.sh) fixes date and time macros using the [local patch](src/parity.diff). Source paths can be embedded in the resulting objects. Compare the two arms from the same directory. The standard sweep and counter measurements use the original inputs and flags. The original gate command uses stock time limits. The earlier stage comparison can be reproduced by applying [the prototype](pilot/prototype.diff) at the indicated parent and building the tracing driver with its normal flags.

For the counter pilot build [observe.c](src/observe.c) with `clang -O2 -Itools/wavefront` and link with `-lm`. In a campaign directory containing `wavefront-inputs/`, unpadded drivers and a private output directory on tmpfs, set `BUSTER_CAMPAIGN_DIRECTORY` to the absolute path of that directory. The first line of each [pilot log](pilot/) specifies the command after the word `run`. Run each under the shared lock on the 9700X with CPU affinity set by `taskset -c 2`. The logs start inside the lock. The counted processes ran nine times per group. The official sweep sets the 1% gate on each placement.
