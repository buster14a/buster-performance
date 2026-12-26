# Directive name masks after the skipped-group change

The [first comparison](https://github.com/buster14a/buster-performance/tree/d9e30029d0edeb0e2b0a64839243eb4e7f7ad715/docs/measurements/wavefront-name-bounds-2026-12-26) measured 4542a2085 before the change to skipped groups. The [AVX2 implementation](https://github.com/buster14a/buster/commit/5ce09739fe6f40659a4369478335df9c2f264f59) then added the two signed byte operations to the host translation layer. Its unpadded Zen 5 driver still has the [same SHA-256](proof/v3/vector.sha256). Buster [main at c107157f8](https://github.com/buster14a/buster/commit/c107157f8182e09d4709a30cc589d6bdbf39ff30) now includes [#6481](https://github.com/buster14a/buster/pull/6481) and [#6483](https://github.com/buster14a/buster/pull/6483). The new comparison uses that base and [59d023781](https://github.com/buster14a/buster/commit/59d023781b52e613d28ffb3f413c1f60915ed6cf), which incorporates it into [#6487](https://github.com/buster14a/buster/pull/6487).

The original [cost model and counter data](https://github.com/buster14a/buster-performance/tree/d9e30029d0edeb0e2b0a64839243eb4e7f7ad715/docs/measurements/wavefront-name-bounds-2026-12-26#cost-model) apply to the initial comparison. The signed bound cuts instructions in name scans in the lexer and preprocessor. It leaves the dependency on the next directive. Changes this small are sensitive to placement, so this record repeats the entire cold comparison. The two comparisons use different baselines and should be read separately.

## Cold single-threaded compilation

The [official report](sweep/report.log) gives head/main time ratios at every pad. Each arm ran with two copies in main, head, head, main order for 25 rounds. The repeated arms used fresh copies. Within each copy the harness uses the median after itself. These are fresh process launches throughout.

| Project | Main ms | Head ms | Mean time ratio | Throughput | Range of time ratios | Faster pads |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite | 8.9649 | 8.9377 | 0.99697 | +0.30% | 0.9916–0.9990 | 8/8 |
| Shell | 3.3734 | 3.3613 | 0.99640 | +0.36% | 0.9902–0.9989 | 8/8 |
| Lua | 7.6322 | 7.6077 | 0.99679 | +0.32% | 0.9903–1.0002 | 6/8 |
| musl | 25.4000 | 25.3460 | 0.99789 | +0.21% | 0.9913–1.0025 | 6/8 |
| c-testsuite | 2.4544 | 2.4508 | 0.99856 | +0.14% | 0.9930–1.0068 | 7/8 |
| RAD Debugger | 35.0145 | 34.9459 | 0.99804 | +0.20% | 0.9964–0.9991 | 8/8 |
| radbin | 9.9191 | 9.8929 | 0.99736 | +0.27% | 0.9938–0.9998 | 8/8 |
| lnk | 12.7135 | 12.6890 | 0.99807 | +0.19% | 0.9958–1.0002 | 6/8 |

[wall.tsv](wall.tsv) averages the two absolute times and the time ratio separately over eight pads. The throughput column is the reciprocal of the mean time ratio relative to 1. The geometric mean of those eight throughput factors is 1.00250× with equal project weights. 57 of 64 ratios are below 1. No cell required a second timing. [wall.c](src/wall.c) checks its times against the ratios read by the harness. The [manifest](sweep/manifest) and [raw samples](sweep/raw/) are included.

`buster-wf-cc`, head `59d023781` over its base `c107157f8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `126bc6b4909b0ee3`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9955 | 0.9985 | 0.9970 | 0.9990 | 0.9975 | 0.9984 | 0.9984 | 0.9916 | **0.9970** | 0.9990 | 0.9990 | 2.38% |
| shell | 0.9902 | 0.9980 | 0.9989 | 0.9939 | 0.9963 | 0.9975 | 0.9986 | 0.9978 | **0.9964** | 0.9989 | 1.0016 | 0.79% |
| lua33 | 0.9958 | 1.0000 | 0.9961 | 0.9903 | 1.0002 | 0.9990 | 0.9981 | 0.9949 | **0.9968** | 1.0002 | 1.0003 | 0.83% |
| musl1336 | 0.9913 | 1.0025 | 0.9931 | 0.9976 | 1.0018 | 0.9985 | 0.9994 | 0.9989 | **0.9979** | 1.0025 | 0.9999 | 1.01% |
| ctest220 | 0.9930 | 0.9982 | 1.0068 | 0.9983 | 0.9988 | 0.9980 | 0.9990 | 0.9964 | **0.9986** | 1.0068 | 1.0037 | 0.90% |
| raddbg | 0.9979 | 0.9988 | 0.9977 | 0.9987 | 0.9991 | 0.9989 | 0.9964 | 0.9966 | **0.9980** | 0.9991 | 1.0001 | 0.76% |
| radbin | 0.9938 | 0.9998 | 0.9993 | 0.9942 | 0.9962 | 0.9997 | 0.9994 | 0.9964 | **0.9974** | 0.9998 | 0.9986 | 0.80% |
| lnk | 0.9976 | 1.0000 | 0.9979 | 0.9966 | 0.9958 | 0.9991 | 1.0002 | 0.9973 | **0.9981** | 1.0002 | 0.9993 | 0.80% |

Within the 1% gate: the slowest placement reads 1.0068.

## How consistent was the gain?

[Splitting the pairs](split.tsv) gives 0.176% more throughput for the first head against the first main, 0.323% for the second head against the second main, and 0.269% when a different build runs first. The last figure uses the other predecessor in the same measurements. No additional runs were selected. The [calculation](src/split.c) gives each project the same weight.

All eight projects had lower mean times. SQLite, Shell, RAD Debugger and radbin improved on all eight pads. SQLite and RAD Debugger improved in both pairings at every pad. The c-testsuite result is especially uncertain. It went in opposite directions in the two pairings and produced the slowest individual ratio, 1.0068. The evidence supports a small aggregate gain, with the exact per-project figures sensitive to copies and order.

The earlier comparison used LLD. Here [LLD repeated offsets on the unmodified baseline](sweep/attempt-lld.log). The [checked build](sweep/build.log) uses GNU ld 2.44 for both arms. All seven functions have eight distinct page offsets and at least four distinct line offsets per arm. Five functions share offsets across arms. `wf_handle_directive` and `wf_warp_inactive_if` moved on every pad. Read the times as including those placement changes. The stock checks, pads and timing thresholds are intact.

## Checks after updating the baseline

- All 14 [vector gate groups](proof/gates2b.log) passed. Comparing the [two compiler pairs](proof/drivers.sha256) produced 1,835 identical objects at each of -O0 and -O2. The calls check ran 41,964 pairings with 50 signatures on the discrepancy list and zero unexpected discrepancies. Both [fixtures of concern](proof/fixture-outputs.log) have matching nonempty output. The [module check](proof/modules2b.log) passed.
- QEMU tested that a start on a Haswell or a Nehalem is refused with a diagnostic. Builds used a private mount namespace to provide the local X11 header symlinks. The [scratch runner](proof/gate2b-time.diff) gave [this one sanitizer execution](proof/san_opt_b2_test.log) up to 480 seconds instead of 120. No change was made to the checked-in gate.

## AVX2 host checks

These checks use 5ce09739f, before updating the comparison base. The code at issue is the pair of AVX2 operations used to implement signed saturated byte subtraction and signed greater-than byte masks.

- The [host ISA check](proof/v3/check.log) made 4,087,520 comparisons across 248 operations against AVX-512 on silicon and audited 73 source files. [Driver hashes](proof/v3/drivers.sha256) and [1,594 matching object hashes summarized by the hash of the list](proof/v3/v3parity.log) cover the AVX2 driver on the same inputs as the first comparison.
- A combined build exceeded 8 GiB. Ran [build and 11 other gates](proof/v3/gatesv31.log) with `--except opt,san --arch v3 --linker clang --require-qemu`. Haswell and Nehalem startup checks passed under QEMU. The [optimizer run](proof/v3/gatesv3opt.log) passed with the original 120-second limits after two tests [timed out](proof/v3/gatesv3opt-time.log) under contention. The [sanitizer run](proof/v3/gatesv3san.log) passed using the [same binaries](proof/v3/san.sha256) after [an IR timeout](proof/v3/gatesv3san-time.log). The [local timing adjustment](proof/v3/gatev3-time.diff) gave the IR and B2 execution tests up to 480 seconds each. See the [IR](proof/v3/ir.log) and [B2](proof/v3/b2.log) logs. The PR leaves the repository time limits as they were.
- One exception to the reported self-test result matters. The older harness accepted matching failures from the two `empty_asm` executables linked by LLD. Rechecked [all 210 pairs](proof/v3/v3status.txt) for actual exit status and output. Columns give the name, Clang exit, Buster exit and output lines. Both programs in this one pair faulted with status 139 after 571 lines. During a separate run under contention the threaded fixture also exceeded its limit and was checked again without that contention. [#6488](https://github.com/buster14a/buster/pull/6488) fixes the checker and gives the three protected pages in the fixture one enclosing object. With that fixture the [outputs](proof/v3/agg.log) matched the original successful 620 lines with both GNU ld and LLD. The stricter checker also accepted the pair with the Zen 5 linker for both compiler tiers.

## Reproduction

Use the repository's pinned Clang 23.1.4 and its `tools/ci/fetch-pinned.c wavefront` inputs. Run the following in a checkout of the tested commit, with `record` the absolute path of this directory and `inputs` the absolute path of the inputs. Use an absolute, new path for `work`. Set `base` to the parent drivers' directory and `base_sha` to the base commit in the manifest. The default linker was GNU ld 2.44. The official send and report commands assume access to the shared 9700X. The harness takes the host lock separately for each hold.

```sh
clang -O2 tools/wavefront/wf_bench.c -lm -o build/wf_bench
clang -O2 tools/wavefront/wf_gates.c -o build/wf_gates
build/wf_gates --arch vector --require-qemu --inputs "$inputs" --parent-cc "$base/buster-wf-cc" --parent-opt "$base/buster-wf-opt"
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

The commands above use the repository's original limits. To use the local sanitizer allowance, apply the linked time diff before compiling the runner. To check the AVX2 operations use the host test in `.github/workflows/hosts.yml` at 5ce09739f. Build the v3 driver with `--arch v3 --linker clang --require-qemu`. The two additional groups used `--only opt` and `--only san` respectively.
