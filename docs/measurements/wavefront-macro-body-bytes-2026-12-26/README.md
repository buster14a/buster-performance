# Classifying bytes in macro replacement lists

## Cost on the Ryzen 7 9700X

In the [baseline counter run](pilot/parent4-core.log), SQLite took 67.536 user cycles per [reference token](https://github.com/buster14a/buster-performance/tree/d9e30029d0edeb0e2b0a64839243eb4e7f7ad715/docs/measurements/wavefront-name-bounds-2026-12-26/counts.tsv) at 2.278 instructions per cycle. The denominator is 689,270 expanded tokens from the earlier SQLite census. Executing 153.818 instructions at a maximum of eight per cycle takes at least 19.23 cycles. The 0.942 branch misses per token cost 24.11–32.97 cycles at 25.6–35 each, before overlap. The [cache event group](pilot/parent4-cache.log) counted 5.562 L1I tag misses, 9.588 Op Cache misses and 0.219 L2 data reads per token. The kernel added 4.663 measured cycles. These counts miss part of process exit. The floor, recovery estimate and cache costs overlap.

In the SQLite job the original macro-body parser alone executed 1,402,000 instructions to the nearest thousand. The experiment removed 138,720 of them, about 0.201 per reference token. At the overall IPC that would save 0.088 cycles per token if the removed instructions were representative. That leaves very little room for extra data loads, code growth in a 32 KiB L1 instruction cache or changes in branch recovery. On RAD Debugger the parser has more work and the saving is 951,193 instructions.

## What changed

The [patch](src/macro-change.diff) applies to [a4b60ac0f](https://github.com/buster14a/buster/commit/a4b60ac0fd49a2683be47e66b524fc857cc36589). It uses one 256-byte table to recognize identifier starts, whitespace and ten punctuation bytes that cannot combine with a following byte. A replacement token can consume its leading blank in the same step. A second blank enters a 64-byte SIMD scan. The bytes after the logical end are within the existing padding of either the source buffer or the splice buffer. The parser clamps the scan to the replacement list.

For ordinary punctuation the parser can store the token directly. Inside `__VA_OPT__` it takes the original path so parentheses still affect the nesting state. The extra fixture combines a comment, a long gap, a splice, nested parentheses and present and absent variadic arguments.

## Why this looked promising

The first three columns after each name are changes in `wf_pp_parse_macro_body_cold`, measured with [local block counts](pilot/base.tsv) and the [instrumented candidate](pilot/head.tsv). They exclude callees. The remaining columns are from whole-process [baseline](pilot/parent4-core.log) and [candidate](pilot/bdyReady-core.log) counter runs on the 9700X with unpadded drivers. Negative values mean fewer events for the candidate.

| Project | Parser instructions Δ | Δ % | Stack references Δ | All instructions Δ | Branch misses Δ | User cycles Δ | Δ % |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | -138720 | -9.89 | -1273 | -146946 | -1961 | -18877 | -0.04 |
| shell | -57706 | -11.81 | -1222 | -60086 | -1027 | -38576 | -0.23 |
| lua33 | -233227 | -12.85 | -11529 | -240764 | -5698 | -111588 | -0.29 |
| musl1336 | -181826 | -11.00 | -9849 | -186051 | -1981 | -286804 | -0.25 |
| ctest220 | -21633 | -12.04 | -963 | -22324 | -648 | -1203 | -0.01 |
| raddbg | -951193 | -13.81 | -5775 | -973531 | -1327 | -1598395 | -0.95 |
| radbin | -722289 | -15.04 | -10946 | -738477 | -2319 | -335851 | -0.71 |
| lnk | -596312 | -14.66 | -13147 | -614512 | -8146 | -297585 | -0.48 |

Across one job per project the parser executed 2,902,906 fewer instructions. The process retired 2,982,691 fewer instructions and had 23,107 fewer branch misses. Even the unpadded user-cycle counts favored the candidate on all eight projects. The [function](proof/variants.log) grew by 201 bytes. The placement sweep tests whether this result generalizes.

## Cold single-threaded compilation

The [official report](sweep/report.log) gives head/main time ratios at every pad. Each arm ran with two copies in main, head, head, main order for 25 rounds. The repeated arms used fresh copies. Within each copy the harness uses the median after itself. These are fresh process launches throughout.

| Project | Main ms | Head ms | Mean time ratio | Throughput | Range of time ratios | Faster pads |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 8.9649 | 8.9663 | 1.00016 | -0.02% | 0.9984–1.0026 | 4/8 |
| shell | 3.3788 | 3.3761 | 0.99920 | +0.08% | 0.9968–1.0028 | 6/8 |
| lua33 | 7.6304 | 7.6333 | 1.00038 | -0.04% | 0.9952–1.0035 | 2/8 |
| musl1336 | 25.3848 | 25.3785 | 0.99975 | +0.03% | 0.9981–1.0010 | 4/8 |
| ctest220 | 2.4576 | 2.4550 | 0.99894 | +0.11% | 0.9913–1.0033 | 6/8 |
| raddbg | 34.9423 | 35.0035 | 1.00175 | -0.17% | 0.9980–1.0070 | 2/8 |
| radbin | 9.9333 | 9.9618 | 1.00287 | -0.29% | 1.0000–1.0054 | 1/8 |
| lnk | 12.7304 | 12.7392 | 1.00069 | -0.07% | 0.9984–1.0029 | 2/8 |

[wall.tsv](wall.tsv) averages the two absolute times and the time ratio separately over eight pads. Each throughput change is the reciprocal of the mean time ratio minus one. The geometric mean of the eight throughput factors is 0.999534×, or -0.047% with equal project weights. 27 of 64 comparisons favored the candidate and 3 project means were lower. [wall.c](src/wall.c) checks its times against the ratios read by the harness. The [manifest](sweep/manifest) and [raw samples](sweep/raw/) are included.

`buster-wf-cc`, head `a541b3cb2` over its base `a4b60ac0f` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `72b73559513518cc`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9998 | 1.0014 | 0.9992 | 0.9991 | 1.0004 | 1.0003 | 1.0026 | 0.9984 | **1.0002** | 1.0026 | 1.0002 | 0.31% |
| shell | 1.0028 | 0.9968 | 1.0011 | 0.9970 | 0.9999 | 0.9993 | 0.9979 | 0.9988 | **0.9992** | 1.0028 | 0.9997 | 1.11% |
| lua33 | 0.9980 | 0.9952 | 1.0010 | 1.0026 | 1.0006 | 1.0019 | 1.0002 | 1.0035 | **1.0004** | 1.0035 | 1.0004 | 0.64% |
| musl1336 | 0.9981 | 0.9982 | 0.9994 | 1.0011 | 1.0006 | 1.0000 | 1.0010 | 0.9996 | **0.9998** | 1.0011 | 1.0008 | 0.93% |
| ctest220 | 0.9964 | 1.0023 | 1.0033 | 0.9989 | 0.9995 | 1.0000 | 0.9913 | 0.9999 (first 1.0115) | **0.9989** | 1.0033 | 1.0019 | 1.74% |
| raddbg | 1.0027 | 0.9995 | 1.0000 | 1.0013 | 1.0070 | 1.0053 | 1.0003 | 0.9980 | **1.0018** | 1.0070 | 0.9995 | 0.77% |
| radbin | 1.0032 | 1.0051 | 1.0039 | 1.0000 | 1.0022 | 1.0000 | 1.0054 | 1.0032 | **1.0029** | 1.0054 | 0.9989 | 1.21% |
| lnk | 1.0029 | 1.0002 | 1.0017 | 1.0009 | 0.9984 | 0.9991 | 1.0010 | 1.0014 | **1.0007** | 1.0029 | 1.0002 | 0.80% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| ctest220 at p3696 | 0.9999 | 0.9996 | 0.88% |

Within the 1% gate: the slowest placement reads 1.0070.

## Controls and interpretation

The [two pairings](split.tsv) gave -0.112% for the first candidate against the first main and +0.018% for the second candidate against the second main. Timing after the other build gave -0.089%. [split.c](src/split.c) reads the same samples in all three cases. Recomputing the equal-project gain from the unrounded ratios and leaving out one project at a time gives -0.068% to -0.012%. Omitting one pad at a time gives -0.056% to -0.036%.

The harness retimed c-testsuite at p3696 after an initial ratio of 1.0115. It used the longer comparison, with a ratio of 0.9999. The underlying [build](sweep/build.log) used GNU ld 2.44. The arms matched page offsets on five of the seven checked functions. The other two, `wf_handle_directive` and `wf_warp_inactive_if`, moved forward by 192 bytes.

**Decision.** Leave this change out of the compiler. Although it passed the one-percent slowdown gate, both pairings were slower on all three RAD jobs. The apparent c-testsuite gain changes sign between pairs. Shell alone was faster on a majority of pads and in both pairs and the opposite-predecessor check. Layout and run order matter enough here that one unpadded counter comparison would have given the wrong recommendation.

## Correctness

The [patch](src/macro-change.diff) reproduces the [candidate tree](proof/revisions.log). The [extracted checks](proof/probe.log) under Clang and GCC with AddressSanitizer and UndefinedBehaviorSanitizer covered all 65,536 pairs of starting bytes and 3,584,128 scans per compiler. They vary the leading gap length from 0 to 193 and the starting alignment over all 64 positions. The [fixture](proof/tile.log) matched Clang and GCC and all 65 tile targets. All 1,594 local object hashes matched with the [AVX-512 and AVX2 drivers](proof/variants.log).

The [first gate run](proof/gates4-busy.log) passed build and timed out during the ordinary value suite. [Clang's atomic fixture](proof/busy-values.log) hit its time limit. The [second self run](proof/gates4-orig.log) hit [the same fixture](proof/retry-values.log) and the reference group deadline under concurrent load. Both runs passed all 213 optimized value fixtures. The [busy](proof/busy-drivers.sha256) and [second](proof/drivers.sha256) builds have the same compiler hashes. Running the two affected fixture groups separately with those drivers passed [230 value units](proof/g4values.log) and [26 refusal and 186 compile references](proof/g4references.log). The original combined self run remains a timeout. The independent fix to the atomic fixture is part of [#6488](https://github.com/buster14a/buster/pull/6488).

The [other groups](proof/gates4-san.log) passed with [one local runner adjustment](proof/gate4-time.diff) allowing 480 seconds for the B2 sanitizer execution instead of 120. The [test](proof/san_opt_b2_test.log) still used all 40 inputs. The parent and candidate produced identical objects for all 1,837 units at each of `-O0` and `-O2`. The control-flow check left one function unfollowed at each level. The check compared the bytes of every object. The exported sources have no `.git` directory, which caused the git diagnostics while the runner was recording metadata. The [tree check](proof/revisions.log) separately checked the tracked files. The [ABI test](proof/gates4-san.log) ran 41,964 pairings with 50 known signature discrepancies and no surprises.

[Style](proof/style.log) passed. The baseline module table lacks the new linker module. With [the pending correction](proof/modules.diff) from [#6488](https://github.com/buster14a/buster/pull/6488), the [module checker](proof/modules-icf.log) found zero problems.

## Recreate the local candidate

Apply `git apply "$record/src/macro-change.diff"` at `a4b60ac0fd49a2683be47e66b524fc857cc36589` and commit locally before using the sweep builder. The candidate commit ID will depend on the commit metadata. Check the tree ID against the [tree log](proof/revisions.log).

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
cp tests/wavefront/values/va_opt*.c "$tmp/"
bash "$record/src/tile-check.sh" "$base" "$candidate" "$tmp"
here=$PWD
(cd "$tmp" && bash "$record/src/scan.sh" "$here")
bash "$record/src/count.sh" "$parent" "$PWD" "$inputs" "$tmp/count"
cmp "$tmp/count/base/driver-check" "$base/buster-wf-cc"
cmp "$tmp/count/head/driver-check" "$candidate/buster-wf-cc"
cmp "$tmp/count/base.tsv" "$record/pilot/base.tsv"
cmp "$tmp/count/head.tsv" "$record/pilot/head.tsv"
```

The [local object comparison](src/count.sh) fixes date and time macros using the [local patch](src/parity.diff). Source paths can be embedded in the resulting objects. Compare the two arms from the same directory. The standard sweep and counter measurements use the original inputs and flags. The standard command uses the original time limit.

For the counter pilot build [observe.c](src/observe.c) with `clang -O2 -Itools/wavefront` and link with `-lm`. In a campaign directory containing `wavefront-inputs/`, unpadded drivers and a private output directory on tmpfs, set `BUSTER_CAMPAIGN_DIRECTORY` to the absolute path of that directory. The first line of each [pilot log](pilot/) specifies the command after the word `run`. Run each under the shared lock on the 9700X with CPU affinity set by `taskset -c 2`. The logs start inside the lock. The counted processes ran nine times per group. The official sweep sets the 1% gate on each placement.
