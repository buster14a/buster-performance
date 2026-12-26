# Packed expression operands after the preprocessor update

## Cost on the Ryzen 7 9700X

In the [baseline counter run](pilot/parent4-core.log), SQLite took 67.536 user cycles per [reference token](https://github.com/buster14a/buster-performance/tree/d9e30029d0edeb0e2b0a64839243eb4e7f7ad715/docs/measurements/wavefront-name-bounds-2026-12-26/counts.tsv) at 2.278 instructions per cycle. The denominator is 689,270 expanded tokens from the earlier SQLite census. Executing 153.818 instructions at a maximum of eight per cycle takes at least 19.23 cycles. The 0.942 branch misses per token cost 24.11–32.97 cycles at 25.6–35 each, before overlap. The [cache event group](pilot/parent4-cache.log) counted 5.562 L1I tag misses, 9.588 Op Cache misses and 0.219 L2 data reads per token. The kernel added 4.663 measured cycles. These counts miss part of process exit. The floor, recovery estimate and cache costs overlap.

The earlier [expression operand study](https://github.com/buster14a/buster-performance/tree/79fe69651681305810c01b9e8002a1d3f7a90e37/docs/measurements/wavefront-packed-operands-2026-12-26) used the compiler from before [#6476](https://github.com/buster14a/buster/pull/6476). That preprocessor change moved code in the driver. This run measures the same two operand changes again on top of it.

The changes belong to the expression evaluator in the direct, single-threaded compiler. They reuse the packed member lvalue returned by lookup, and a 512-byte table indexed by the operand type supplies the promoted type, load class and rejection mask. No syntax or semantic test was dropped. The instructions removed from the SQLite evaluator work out to 1.575 per reference token. That is about 0.69 cycles if they had the process's average IPC or 0.20 cycles at peak retirement. Dependent loads, branch recovery and the 32 KiB L1 instruction cache limit the savings.

## Which revisions were measured

The local integration tree was made by merging [a4b60ac0f](https://github.com/buster14a/buster/commit/a4b60ac0fd49a2683be47e66b524fc857cc36589) into [8e930eafa](https://github.com/buster14a/buster/commit/8e930eafac15f6ac6a540d781643093f1d35e51b), the reviewed head of [#6503](https://github.com/buster14a/buster/pull/6503). The [tracked contents](proof/revisions.log) match tree `ae8fa028b810e0ce7cc988ba5f80065113c26eb9`. The [manifest](sweep/manifest) names local commit `5b543f9d4`. Its tree can be recreated with `git merge-tree --write-tree 8e930eafa a4b60ac0f` in buster.

[The upstream merge](https://github.com/buster14a/buster/commit/8671b803caeeabb82d07de577e7214394ef0c2b3) followed [#6502](https://github.com/buster14a/buster/pull/6502), an optimizing compiler change. I also built the ordinary compiler from the upstream merge and [its first parent](https://github.com/buster14a/buster/commit/bdc89fb0c617d4a5f397be3c681f6b76a40c6cfe). Both [unpadded binaries](proof/integration.sha256) match the ones from this experiment byte for byte. The optimizer correctness tests below apply to the local integration tree. The timings apply to the direct compiler only.

## Instruction counts and hardware counters

The first three columns after each project are differences from [local basic block counts](pilot/base.tsv) to [the new counts](pilot/head.tsv) for `wf_eval_expr`. The rest come from whole-process [baseline](pilot/parent4-core.log) and [candidate](pilot/fNow-core.log) measurements on the 9700X. A negative value means fewer instructions, stack references, misses or cycles in the candidate.

| Project | Evaluator instructions Δ | Δ % | Stack references Δ | All instructions Δ | Branch misses Δ | User cycles Δ | Δ % |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | -1085702 | -5.66 | -364612 | -1085733 | -2225 | -199467 | -0.43 |
| shell | -333189 | -5.55 | -110715 | -333170 | -629 | -63618 | -0.39 |
| lua33 | -467900 | -6.18 | -128980 | -467818 | -3187 | -43545 | -0.11 |
| musl1336 | -668873 | -5.45 | -240081 | -669662 | -3291 | +42268 | +0.04 |
| ctest220 | -62547 | -5.11 | -25058 | -62557 | -352 | +933 | +0.01 |
| raddbg | -3591153 | -6.46 | -1115578 | -3591574 | -867 | -770668 | -0.46 |
| radbin | -608646 | -5.50 | -213468 | -608224 | -674 | -49200 | -0.10 |
| lnk | -1053483 | -5.90 | -353163 | -1053264 | -9096 | -406382 | -0.65 |

The [evaluator](proof/variants.log) shrank from 4,176 to 4,055 bytes. Across one job per project it executed 7,871,493 fewer instructions, including 2,551,655 fewer instructions with a stack reference. The measured process retired 7,872,002 fewer instructions. All eight branch-miss counts fell. User cycles rose slightly on musl and c-testsuite. The official cold timings below determine whether the differences survive code placement.

## Cold single-threaded compilation

The [official report](sweep/report.log) gives head/main time ratios at every pad. The harness used four fresh copies per build and 25 rounds. Each round ran main, head, head, main. The primary metric uses medians of fresh processes that followed the same build.

| Project | Main ms | Head ms | Mean time ratio | Throughput | Range of time ratios | Faster pads |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 8.9738 | 8.9482 | 0.99714 | +0.29% | 0.9932–0.9987 | 8/8 |
| shell | 3.3821 | 3.3737 | 0.99751 | +0.25% | 0.9953–1.0000 | 8/8 |
| lua33 | 7.6237 | 7.6239 | 1.00003 | -0.003% | 0.9980–1.0014 | 4/8 |
| musl1336 | 25.4141 | 25.4339 | 1.00078 | -0.08% | 0.9989–1.0040 | 4/8 |
| ctest220 | 2.4488 | 2.4459 | 0.99883 | +0.12% | 0.9948–1.0013 | 5/8 |
| raddbg | 35.1407 | 35.0762 | 0.99817 | +0.18% | 0.9917–1.0050 | 6/8 |
| radbin | 9.9290 | 9.9293 | 1.00003 | -0.003% | 0.9953–1.0028 | 4/8 |
| lnk | 12.7422 | 12.7298 | 0.99903 | +0.10% | 0.9967–1.0017 | 5/8 |

[wall.tsv](wall.tsv) averages the two absolute times and the time ratio separately over eight pads. Each throughput change is the reciprocal of the mean time ratio minus one. The geometric mean of the eight throughput factors is 1.001061×, or +0.106% with equal project weights. 44 of 64 comparisons favored the candidate and 5 project means were lower. [wall.c](src/wall.c) checks its times against the ratios read by the harness. The [manifest](sweep/manifest) and [raw samples](sweep/raw/) are included.

`buster-wf-cc`, head `5b543f9d4` over its base `a4b60ac0f` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ff4589b59221af6d`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9932 | 0.9975 | 0.9965 | 0.9983 | 0.9973 | 0.9987 | 0.9986 | 0.9970 | **0.9971** | 0.9987 | 1.0021 | 2.91% |
| shell | 0.9953 | 0.9979 | 0.9956 | 1.0000 | 0.9968 | 0.9984 | 0.9976 | 0.9986 | **0.9975** | 1.0000 | 1.0007 | 1.06% |
| lua33 | 0.9994 | 1.0014 | 0.9992 | 1.0011 | 1.0006 | 1.0010 | 0.9981 | 0.9996 | **1.0000** | 1.0014 | 0.9994 | 0.76% |
| musl1336 | 0.9991 | 0.9999 | 1.0012 | 1.0013 | 0.9989 | 1.0026 | 0.9992 | 1.0040 | **1.0008** | 1.0040 | 0.9995 | 0.84% |
| ctest220 | 0.9996 | 1.0004 | 0.9980 | 0.9983 | 1.0007 | 1.0013 | 0.9976 | 0.9948 | **0.9988** | 1.0013 | 1.0032 | 1.60% |
| raddbg | 0.9991 | 0.9917 | 0.9930 | 1.0050 | 0.9975 | 0.9974 | 0.9974 | 1.0042 | **0.9982** | 1.0050 | 1.0007 | 1.38% |
| radbin | 1.0008 | 0.9953 | 0.9988 | 1.0014 | 1.0019 | 1.0028 | 0.9997 | 0.9996 | **1.0000** | 1.0028 | 1.0001 | 0.74% |
| lnk | 1.0007 | 0.9992 | 0.9986 | 1.0006 | 0.9978 | 0.9967 | 0.9970 | 1.0017 | **0.9990** | 1.0017 | 0.9999 | 1.09% |

Within the 1% gate: the slowest placement reads 1.0050.

## Controls and interpretation

The [two pairings](split.tsv) gave +0.048% for the first candidate against the first main and +0.163% for the second candidate against the second main. Timing after the other build gave +0.102%. [split.c](src/split.c) reads the same samples in all three cases. Recomputing the equal-project gain from the unrounded ratios and leaving out one project at a time gives +0.080% to +0.132%. Omitting one pad at a time gives +0.087% to +0.132%.

The [seven monitored entry addresses](proof/placement.tsv) matched exactly at every pad. Other instruction addresses can still move within a function. The slowest head/main ratio was 1.005042 for raddbg at p1584. No comparison needed a retime.

SQLite and shell improved at all eight pads. Lua and radbin each lost about 0.003% on average. Musl lost 0.078%. Five of eight projects improved on average after the preprocessor update, down from eight in the first measurement. The smaller gain seen here has the same sign in both pairings. Individual changes are generally within the spread of copies of main. The instruction counts establish the amount of work removed more clearly than the elapsed times establish a gain on any one project.

## Correctness

All 14 gate groups passed. The [build and self checks](proof/gates3b-orig.log) used the original runner with QEMU required. The driver produced the expected results across [230 ordinary value fixtures](proof/self-values.log) and 213 optimized fixtures. The focused case prints the same results with [Clang](proof/lazy_member.clang.out) and with [the optimizing compiler](proof/lazy_member.opt.out).

The [remaining groups](proof/gates3b-rest.log) used a [local test runner](proof/gate-time.diff) that gives the B2 sanitizer execution test 480 seconds instead of 120. The [test and its 40 inputs](proof/san_opt_b2_test.log) were unchanged. The production compiler is separate from the runner. Its [checksum](proof/drivers.sha256) matches the [uninstrumented build](proof/variants.log).

The parent and candidate produced identical objects for all 1,837 units at each of `-O0` and `-O2`. The control-flow check left one function unfollowed at each level. The check compared the bytes of every object. The exported sources have no `.git` directory, which caused the git diagnostics while the runner was recording metadata. The [tree check](proof/revisions.log) separately checked the tracked files. The [ABI test](proof/gates3b-rest.log) ran 41,964 pairings with 50 known signature discrepancies and no surprises.

[Style](proof/style.log) passed. The baseline module table lacks the new linker module. With [the pending correction](proof/modules.diff) from [#6488](https://github.com/buster14a/buster/pull/6488), the [module checker](proof/modules-icf.log) found zero problems. The [first study](https://github.com/buster14a/buster-performance/tree/79fe69651681305810c01b9e8002a1d3f7a90e37/docs/measurements/wavefront-packed-operands-2026-12-26) includes the independent tests of the packed expressions and member operations.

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

Return to the candidate source root for the local checks. Set `parent` to an absolute path to the parent sources, `candidate` to the directory containing the unpadded candidate driver and `tmp` to a new scratch directory. The local checks require Bash and GNU tools. Use a host that supports the target instructions.

```sh
set -eu
mkdir "$tmp"
bash "$record/src/count.sh" "$parent" "$PWD" "$inputs" "$tmp/count"
cmp "$tmp/count/base/driver-check" "$base/buster-wf-cc"
cmp "$tmp/count/head/driver-check" "$candidate/buster-wf-cc"
cmp "$tmp/count/base.tsv" "$record/pilot/base.tsv"
cmp "$tmp/count/head.tsv" "$record/pilot/head.tsv"
```

The [local object comparison](src/count.sh) fixes date and time macros using the [local patch](src/parity.diff). Source paths can be embedded in the resulting objects. Compare the two arms from the same directory. The standard sweep and counter measurements use the original inputs and flags. The local integration tree can be exported from the tree ID given above. The standard commands show the unmodified gate. The change to the B2 test deadline is recorded separately.

For the counter pilot build [observe.c](src/observe.c) with `clang -O2 -Itools/wavefront` and link with `-lm`. In a campaign directory containing `wavefront-inputs/`, unpadded drivers and a private output directory on tmpfs, set `BUSTER_CAMPAIGN_DIRECTORY` to the absolute path of that directory. The first line of each [pilot log](pilot/) specifies the command after the word `run`. Run each under the shared lock on the 9700X with CPU affinity set by `taskset -c 2`. The logs start inside the lock. The counted processes ran nine times per group. The official sweep sets the 1% gate on each placement.
