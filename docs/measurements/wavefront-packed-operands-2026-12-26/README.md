# Use the information already packed into expression operands

## Cost on the Ryzen 7 9700X

The [pilot baseline](pilot/parent2b.log), pinned to CPU 2, took 67.081 user cycles per SQLite reference token. That covers 153.575 instructions at 2.289 IPC and 0.939 branch misses. At eight instructions per cycle this much work needs at least 19.20 cycles. At 25.6–35 cycles per miss, recovering from the misses takes 24.04–32.86 cycles before overlap. The [second group](pilot/parent2b-cache.log) counted 5.599 L1I tag misses, 9.366 Op Cache misses and 0.239 L2 data read events per reference token. The kernel added 4.737 cycles, excluding part of process exit. The common denominator is the [689,270 expanded tokens](https://github.com/buster14a/buster-performance/tree/d9e30029d0edeb0e2b0a64839243eb4e7f7ad715/docs/measurements/wavefront-name-bounds-2026-12-26/counts.tsv) in the earlier SQLite census. These are counts for reference, since a trace driver can do different work.

[The December 22 lowerer study](../wavefront-4961-body-mispredicts-2026-12-22/) found that eliminating one syntactic decision could move its misses to the next branch. The two changes here leave those decisions alone. They shorten the work **after** the parser knows it has a member or a binary operator. Both belong to FUNC_BODY. On SQLite the evaluator retired 19.19 M instructions in a compile with 105.85 M. Saving one instruction in twenty here would save 0.91% of all instructions. At unchanged IPC that would save 0.61 cycles per token. There is no reason to assume IPC stays fixed.

## The two operations

A member lookup supplies an lvalue with a clear register and stack flag. Its displacement occupies the high 32 bits. With `.` keep the old displacement, stack flag and register. With `->` keep only the pointer register, using the new register on a load. An unsigned 64-bit add sets the old low bits and sums the high halves. The fields below bit 32 have no overlapping set bits, so the low half cannot carry, and the high half still wraps modulo 2³².

For an integer binary operation the two seven-bit lookups can start independently. A row gives the promoted type, the class for a load and a mask for the full type. Integer rows promote the two narrow widths to signed int. A pointer compares as unsigned long and loads as long. Only a pointer comparison can ignore type bits above 2, and it must still check the array bit. Every other case tests all of bits 3 to 23 in the type. The only allowed width mismatch has a signed int immediate on the right, which is already narrow.

The table takes 512 bytes, eight cache lines. The evaluator shrinks from 4,176 to 4,055 bytes, saving 121 bytes or 0.37% of the 32 KiB L1I.

## Tests of the cost model

The pilot used [c107157f8](https://github.com/buster14a/buster/commit/c107157f8182e09d4709a30cc589d6bdbf39ff30) and the equivalent prototype in that tree. For the cold comparison [7b7c81d0a](https://github.com/buster14a/buster/commit/7b7c81d0a91fcd162c4428dadeed119c34592afe) includes later linker and optimizer changes, and [e6877905c](https://github.com/buster14a/buster/commit/e6877905c0d1f841be8fc97a5bc5e2b1cf303722) adds the test and cleans up the source. In each arm [only the same two bytes differ](proof/pilot.log) in the unpadded driver. They are in the startup code for the host CPU. The evaluator disassemblies match within each arm.

The first three columns after the project come from a separate local instrumented driver, counting the path through the evaluator on these inputs. The other four come from the whole uninstrumented process [before](pilot/parent2b.log) and [after](pilot/fWT.log) on the 9700X. All deltas are candidate minus baseline.

| Project | Evaluator instructions Δ | Δ % | Evaluator stack references Δ | Instructions Δ | Branch misses Δ | User cycles Δ | Δ % |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | -1085702 | -5.66 | -364612 | -1085732 | -1349 | +78401 | +0.17 |
| shell | -333189 | -5.55 | -110715 | -333158 | -418 | -20920 | -0.13 |
| lua33 | -467900 | -6.18 | -128980 | -467878 | -3940 | -154232 | -0.40 |
| musl1336 | -668873 | -5.45 | -240081 | -670855 | -15606 | -526268 | -0.46 |
| ctest220 | -62547 | -5.11 | -25058 | -62558 | -132 | -28404 | -0.29 |
| raddbg | -3591153 | -6.46 | -1115578 | -3590905 | -1093 | +102661 | +0.06 |
| radbin | -608646 | -5.50 | -213468 | -607881 | -1370 | +36698 | +0.08 |
| lnk | -1053483 | -5.90 | -353163 | -1052553 | -695 | +81103 | +0.13 |

The evaluator accounts for the change in retired instructions to within 2,000 instructions on each project. On SQLite it saved 1.575 instructions per reference token. The IPC fell to 2.262 and user cycles rose 0.114 per token. The two added lookups can delay a use even when the code does less work. This pilot alone cannot establish that cause or a time gain. User cycle differences range from −0.46% to +0.17%, with different runs for the two arms. The full cold comparison below uses fresh processes, interleaved arms and eight placements.

[blocks.c](src/blocks.c) counts visits to each assembly block and to the fall-through edge of conditional jumps. [Base](pilot/parent2b.tsv) and [candidate](pilot/fWT.tsv) tables weight the instruction counts from assembly by the number of visits. The stack column counts explicit references to the stack pointer. The minority column counts how often a branch took the less common outcome. It is unrelated to predictor state. No timing comes from those builds.

## Cold single-threaded compilation

The [official report](sweep/report.log) gives head/main time ratios at every pad. Each arm ran with two copies in main, head, head, main order for 25 rounds. The repeated arms used fresh copies. Within each copy the harness uses the median after itself. These are fresh process launches throughout.

| Project | Main ms | Head ms | Mean time ratio | Throughput | Range of time ratios | Faster pads |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite | 8.8716 | 8.8391 | 0.99634 | +0.37% | 0.9889–0.9998 | 8/8 |
| Shell | 3.3750 | 3.3687 | 0.99814 | +0.19% | 0.9957–1.0005 | 7/8 |
| Lua | 7.6324 | 7.6238 | 0.99887 | +0.11% | 0.9968–1.0007 | 7/8 |
| musl | 25.4863 | 25.4638 | 0.99912 | +0.09% | 0.9972–1.0006 | 5/8 |
| c-testsuite | 2.4455 | 2.4447 | 0.99968 | +0.03% | 0.9969–1.0015 | 3/8 |
| RAD Debugger | 35.2819 | 35.2134 | 0.99806 | +0.20% | 0.9959–0.9993 | 8/8 |
| radbin | 9.9030 | 9.8958 | 0.99928 | +0.07% | 0.9963–1.0008 | 5/8 |
| lnk | 12.7157 | 12.6951 | 0.99838 | +0.16% | 0.9952–1.0026 | 7/8 |

[wall.tsv](wall.tsv) averages the two absolute times and the time ratio separately over eight pads. The throughput column is the reciprocal of the mean time ratio relative to 1. The geometric mean of those eight throughput factors is 1.00152× with equal project weights. 50 of 64 ratios are below 1. No cell required a second timing. [wall.c](src/wall.c) checks its times against the ratios read by the harness. The [manifest](sweep/manifest) and [raw samples](sweep/raw/) are included.

`buster-wf-cc`, head `e6877905c` over its base `7b7c81d0a` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `535b3d9d776f43b9`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9980 | 0.9975 | 0.9973 | 0.9981 | 0.9998 | 0.9889 | 0.9957 | 0.9956 | **0.9963** | 0.9998 | 0.9970 | 4.27% |
| shell | 0.9974 | 0.9957 | 0.9984 | 0.9995 | 1.0005 | 0.9972 | 0.9976 | 0.9989 | **0.9981** | 1.0005 | 1.0001 | 1.15% |
| lua33 | 0.9996 | 0.9983 | 0.9982 | 0.9998 | 0.9984 | 1.0007 | 0.9991 | 0.9968 | **0.9989** | 1.0007 | 0.9992 | 0.47% |
| musl1336 | 1.0006 | 0.9982 | 0.9972 | 1.0002 | 0.9999 | 1.0003 | 0.9975 | 0.9990 | **0.9991** | 1.0006 | 0.9998 | 1.01% |
| ctest220 | 0.9969 | 1.0015 | 0.9982 | 1.0001 | 1.0005 | 1.0010 | 1.0006 | 0.9986 | **0.9997** | 1.0015 | 1.0019 | 0.82% |
| raddbg | 0.9993 | 0.9988 | 0.9972 | 0.9968 | 0.9989 | 0.9986 | 0.9959 | 0.9991 | **0.9981** | 0.9993 | 0.9998 | 0.62% |
| radbin | 0.9998 | 0.9983 | 1.0006 | 0.9989 | 1.0004 | 1.0008 | 0.9963 | 0.9991 | **0.9993** | 1.0008 | 0.9996 | 0.94% |
| lnk | 0.9979 | 0.9993 | 0.9952 | 0.9986 | 0.9984 | 1.0026 | 0.9972 | 0.9980 | **0.9984** | 1.0026 | 1.0001 | 1.11% |

Within the 1% gate: the slowest placement reads 1.0026.

## Controls and interpretation

The [checked build](sweep/build.log) used GNU ld 2.44. The arms match page offsets for all seven checked functions at every pad. Each arm exercises eight distinct page offsets and at least four line offsets for each function.

[Split the pairs](split.tsv) and the equal-weight gains are 0.159% for the first head against the first main and 0.145% for the second head against the second main. Timing after the other build gives 0.154%. All three are from the same raw observations. [split.c](src/split.c) computes these ratios.

The measured gain is small. As a sensitivity check, recomputing from the four-decimal ratios shown above and leaving out one pad at a time gives 0.137–0.167% more throughput. Leaving out one project at a time gives 0.121–0.168%. Keeping everything and using the unrounded samples gives 0.152%.

Seven projects improved on a majority of pads. The c-testsuite result changed sign between pairings, and the control difference was larger than the mean candidate difference. SQLite and RAD Debugger improved at all eight placements. SQLite's baseline copies also have the widest spread, 4.27%. Its 0.37% mean gain is too small to separate from that spread at an arbitrary single placement.

## Correctness

The local gate suite built the [drivers](proof/drivers.sha256) for Zen 5 and checked refusals under QEMU on Haswell and Nehalem. I used staged X11 headers, `--rad-system-headers` and [one local timeout change](proof/gate3-time.diff). The B2 execution test under sanitizers had 480 s instead of 120 s. [It passed](proof/san_opt_b2_test.log). No time limit or test selection changed in the product.

All 14 default groups passed across the runs below. In the [final build and self run](proof/g3fresh.log), I rebuilt the gate runner from unmodified sources, used a new directory and kept other heavy local work off this machine. Both groups passed with the default limits, including [values](proof/fresh-values.log) and the 211 optimized fixtures. Both rebuilt compiler binaries [matched the earlier hashes](proof/fresh.sha256).

- [Build and first self run](proof/gates3.log). The [Clang reference](proof/self-values.log) for `atomic_rmw` ran into the 120 s limit. The compiled test exited zero.
- [Second self run](proof/gates3again.log). The concurrent `--fixture values` group hit its 300 s limit. The other checks passed, including 211 optimized value fixtures. The [optimized and reference output checks](proof/fixture-outputs.log) include the 49 bytes of `atomic_rmw` and all 620 lines of `empty_asm`. The related changes to the harness are in [#6488](https://github.com/buster14a/buster/pull/6488).
- [Values alone](proof/g3values.log). With the same binaries and original limits, this took 90.702 s for the 228 units, 1,214 rejection rows, 65 tile targets and 39 feature macros. The [hashes](proof/pre-retry.sha256) of the compiler and sanitizer binaries [still matched](proof/verify.sha) after the other groups.
- [Other 12 groups](proof/gates3rest.log). All passed. Every one of 1,835 objects matched its parent at each of -O0 and -O2. The object checker left one function unfollowed per level, as recorded there. Across 41,964 call pairings, 50 signatures showed the listed differences between Clang and GCC. There were zero unexpected results.

The [style check](proof/style3.log) passed. The [module table](proof/modules3.log) in the parent was missing the new linker file. [With its table entry and the associated function assignments](proof/modules.diff) the check against the previous table [passed](proof/modules-icf.log). That correction also lives in #6488.

The `lazy_member` fixture now uses a nested member of a stack object, a member through a pointer and a member through a loaded pointer in mixed-width arithmetic and comparisons. A [separate check](proof/lazy.log) compared Clang, GCC and both versions of the two Buster drivers and varied the tile target from 16 to 80. The objects matched between parent and head and across the tile targets.

Two independent source extractions check the algebra with undefined-behavior sanitization. The [member check](src/field-check3.sh) compares 38,469,632 results including 9,321,378 displacement wraps ([Clang](proof/check-clang.log), [GCC](proof/check-gcc.log)). The [operator check](src/bin-check3.sh) compares 104,857,600 cases including 13,838,470 fast paths ([Clang](proof/compare-clang.log), [GCC](proof/compare-gcc.log)). It checks acceptance, emitted operations, result and stack state. Both vary all 24-bit type values. The binary check covers every such value on each side against selected partners, plus combinations of low bytes. It does not enumerate the Cartesian product of two 24-bit types.

## Reproduction

Use the repository's pinned Clang 23.1.4 and its `tools/ci/fetch-pinned.c wavefront` inputs. Run the following in a checkout of the tested commit, with `record` the absolute path of this directory and `inputs` the absolute path of the inputs. Use an absolute, new path for `work`. Set `base` to the parent drivers' directory and `base_sha` to the base commit in the manifest. The default linker was GNU ld 2.44. The official send and report commands assume access to the shared 9700X. The harness takes the host lock separately for each hold.

```sh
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

For the separate checks set `parent` to an absolute path to the parent sources, `base` and `candidate` to absolute paths to the unpadded driver directories and `tmp` to an empty scratch directory. Run from the candidate sources on a host supporting the target instructions. The checks use Bash, GNU tools and both Clang and GCC. The standalone self rerun used the stock runner with `--arch vector --require-qemu --rad-system-headers --inputs "$inputs" --only self` and a new `--tmp` directory.

```sh
set -eu
cp tests/wavefront/values/lazy_member*.c "$tmp/"
bash "$record/src/tile-check.sh" "$base" "$candidate" "$tmp"
bash "$record/src/field-check3.sh" "$parent" src/buster/compiler/c_wavefront_walk_expr.c > "$tmp/field.c"
bash "$record/src/bin-check3.sh" "$parent" src/buster/compiler > "$tmp/bin.c"
for test in field bin
do
    for cc in gcc clang
    do
        "$cc" -std=gnu17 -O3 -march=native -fsanitize=undefined -fno-sanitize-recover=all "$tmp/$test.c" -o "$tmp/$test-$cc"
        "$tmp/$test-$cc"
    done
done
bash "$record/src/count.sh" "$parent" "$PWD" "$inputs" "$tmp/count"
cmp "$tmp/count/base/driver-check" "$base/buster-wf-cc"
cmp "$tmp/count/head/driver-check" "$candidate/buster-wf-cc"
cmp "$tmp/count/base.tsv" "$record/pilot/parent2b.tsv"
cmp "$tmp/count/head.tsv" "$record/pilot/fWT.tsv"
```

I ran [count.sh](src/count.sh) again with the two commits in the sweep manifest. All four comparisons matched. The count script checks 1,594 local object hashes, with fixed date and time macros to make the two runs comparable. The [patch for this local check](src/parity.diff) affects only that invocation. The wall and hardware counter measurements use the standard inputs and flags.

For the counter pilot build [observe.c](src/observe.c) with `clang -O2 -Itools/wavefront` and link with `-lm`. In a campaign directory containing `wavefront-inputs/`, unpadded drivers and a private output directory on tmpfs, set `BUSTER_CAMPAIGN_DIRECTORY` to the absolute path of that directory. The first line of each [pilot log](pilot/) specifies the command after the word `run`. Run each under the shared lock on the 9700X with CPU affinity set by `taskset -c 2`. The logs start inside the lock. The counted processes ran nine times per group. The official sweep sets the 1% gate on each placement.
