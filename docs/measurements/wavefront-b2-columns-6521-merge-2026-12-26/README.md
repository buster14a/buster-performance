# B2 column conversion with the register allocation changes from #6485

**The optimizing compiler used 0.80% less time on average, with 58 of 64 comparisons faster. Both drivers passed the 1% gate.** On 26 December 2026, [buster#6521](https://github.com/buster14a/buster/pull/6521) merged as [`f0289bb56`](https://github.com/buster14a/buster/commit/f0289bb5638cddb1c3482ed5a09d99097b0aa74a) while the hardware tests were in progress. The two parents of that merge are the exact revisions compared here. The merge and the reviewed head have the same Git tree.

| Revision | Git object |
| --- | --- |
| First parent, including #6485 and #6518 | [`2949fc9c4bf41a5468369591d468cceeb22deae9`](https://github.com/buster14a/buster/commit/2949fc9c4bf41a5468369591d468cceeb22deae9) |
| Second parent, the PR head | [`3e2d5e34e6c44ad421ec985dfa6f4a9329397fdd`](https://github.com/buster14a/buster/commit/3e2d5e34e6c44ad421ec985dfa6f4a9329397fdd) |
| Merged tree | [`9e5aa3ed82d8284b130079ec1c18066eee42ac53`](https://github.com/buster14a/buster/tree/f0289bb5638cddb1c3482ed5a09d99097b0aa74a) |

[Source review](https://github.com/buster14a/buster/pull/6521#issuecomment-8100548642) · [PR checks](https://github.com/buster14a/buster/actions/runs/51991799361) · [Merge queue checks](https://github.com/buster14a/buster/actions/runs/51993136396) · [Host and parent driver hashes](logs/prep.log)

The compiler keeps B1's instruction rows for their existing readers. `wf_b2_soa_build_func` now reserves the nine B2 columns together and transposes up to 16 instructions at a time. The conflict resolution kept the column round trip and all five new pricing and write-block checks. The [earlier measurements](https://github.com/buster14a/buster-performance/blob/39733a12a333554a3d7f56b20afa7d70c3602c67/docs/measurements/wavefront-b2-columns-5620-2026-12-26/README.md) cover an older base. This comparison uses fresh binaries, inputs checked against the pinned hashes, and new samples throughout.

## Compile time on the Ryzen 7 9700X

The tables give elapsed time for a complete compile divided by the time at the first parent. Lower is faster. `wf_bench --sweep` ran on CPU 2 of `benchpress` with its SMT sibling offline. Each round visited the base, head, head and base, with two copies per visit and two consecutive compiles per copy. The ratio uses each copy's median on its second compile. The last two columns check how the base compared with itself and how far its copies spread.

A cell can stop after an odd round from 13 through 23 only when every possible 25-round completion stays below 1.0075 and within 0.50 percentage points of the estimate. The slowest ratio decides the 1% gate. A cell above 1.01 gets another 25 rounds with eight fresh copies per build, and the second result decides. Both reports used the [sweep reader from this revision](https://github.com/buster14a/buster/blob/3e2d5e34e6c44ad421ec985dfa6f4a9329397fdd/tools/wavefront/wf_bench_sweep.c) to check the receipts, sample order and early stopping bounds.

### Optimizing compiler at `-O2`

Sweep `e826f58b7c438b20` finished all 64 comparisons in nine exclusive holds. The mean of the 64 unrounded ratios was **0.991961**, giving each corpus and pad equal weight. Six corpora were faster at every placement, including SQLite at **1.20% less compile time** on average. For musl and c-testsuite the sign varied across placements. The slowest ratio was **1.0043** on c-testsuite at p1584. All 64 cells met the early stopping bound after 13–19 rounds. No retest was needed.

The [standard placement check](logs/placement.log) stopped before timing. On the base, p0 and p3168 gave the same page offsets for `wf_handle_directive` and `wf_warp_inactive_if`. Following [an earlier measurement](https://github.com/buster14a/buster-performance/blob/3d45c917a426cb75e6e18f8ab63ded5858e1d0ab/docs/measurements/wavefront-4961-strict-10x-2026-12-26/README.md#where-to-resume), I moved that pad one 64-byte cache line to p3232 on both builds. That keeps the offset within the cache line. The [rebuild log](logs/sweep-build.log) includes the complete change to the scratch copy of the runner, limited to its pad list and table header. Its self-tests passed. Both builds had eight distinct page offsets and at least four positions within a line for every one of the eight checked symbols. The two functions above also moved between builds, so one placement alone cannot isolate the effect of this change.

[Manifest](sweep/manifest) · [Raw samples](sweep/raw) · [Exclusive holds](logs/sweep-holds.log)

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3232 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9884 (17 rounds) | 0.9896 (15 rounds) | 0.9865 (15 rounds) | 0.9909 (15 rounds) | 0.9866 (15 rounds) | 0.9890 (15 rounds) | 0.9849 (15 rounds) | 0.9879 (15 rounds) | **0.9880** | 0.9909 | 1.0010 | 0.86% |
| shell | 0.9884 (19 rounds) | 0.9914 (15 rounds) | 0.9869 (15 rounds) | 0.9880 (15 rounds) | 0.9882 (15 rounds) | 0.9892 (15 rounds) | 0.9866 (15 rounds) | 0.9892 (15 rounds) | **0.9885** | 0.9914 | 1.0009 | 1.07% |
| lua33 | 0.9938 (17 rounds) | 0.9972 (15 rounds) | 0.9960 (15 rounds) | 0.9920 (15 rounds) | 0.9914 (15 rounds) | 0.9937 (15 rounds) | 0.9967 (15 rounds) | 0.9908 (15 rounds) | **0.9939** | 0.9972 | 1.0007 | 0.99% |
| musl1336 | 0.9950 (19 rounds) | 0.9957 (17 rounds) | 1.0017 (17 rounds) | 1.0001 (17 rounds) | 1.0017 (15 rounds) | 1.0002 (17 rounds) | 0.9961 (17 rounds) | 1.0036 (17 rounds) | **0.9993** | 1.0036 | 1.0004 | 1.24% |
| ctest220 | 0.9952 (15 rounds) | 0.9927 (17 rounds) | 0.9992 (17 rounds) | 1.0043 (17 rounds) | 0.9948 (17 rounds) | 0.9934 (19 rounds) | 0.9960 (15 rounds) | 0.9969 (17 rounds) | **0.9966** | 1.0043 | 0.9994 | 1.55% |
| raddbg | 0.9874 (15 rounds) | 0.9840 (13 rounds) | 0.9868 (15 rounds) | 0.9899 (15 rounds) | 0.9887 (15 rounds) | 0.9882 (15 rounds) | 0.9868 (15 rounds) | 0.9879 (17 rounds) | **0.9874** | 0.9899 | 1.0017 | 1.39% |
| radbin | 0.9920 (15 rounds) | 0.9934 (15 rounds) | 0.9903 (15 rounds) | 0.9926 (15 rounds) | 0.9916 (15 rounds) | 0.9912 (17 rounds) | 0.9945 (17 rounds) | 0.9921 (17 rounds) | **0.9922** | 0.9945 | 1.0008 | 0.70% |
| lnk | 0.9897 (15 rounds) | 0.9873 (17 rounds) | 0.9904 (15 rounds) | 0.9917 (15 rounds) | 0.9900 (15 rounds) | 0.9917 (17 rounds) | 0.9893 (13 rounds) | 0.9881 (15 rounds) | **0.9898** | 0.9917 | 0.9997 | 0.53% |

### Unoptimized compiler control

The [control build](logs/control-build.log) used the standard pads. For each of the eight pads the two executables had identical SHA-256 hashes, and all seven checked symbols had matching page offsets. Sweep `6bc04a0939fa471c` used the same ordering as the optimizing compiler. The slowest of the 16 ratios was 1.0055. The spread here shows the variation possible even with identical code.

[Manifest](control/manifest) · [Raw samples](control/raw) · [Exclusive hold](logs/control-holds.log)

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9998 (15 rounds) | 0.9988 (19 rounds) | 1.0001 (15 rounds) | 1.0055 (17 rounds) | 0.9995 (15 rounds) | 0.9951 (15 rounds) | 1.0002 (15 rounds) | 0.9983 (15 rounds) | **0.9997** | 1.0055 | 1.0010 | 1.65% |
| shell | 0.9998 (17 rounds) | 0.9993 (17 rounds) | 0.9975 (15 rounds) | 0.9988 (17 rounds) | 1.0020 (17 rounds) | 1.0024 (17 rounds) | 0.9980 (15 rounds) | 1.0011 (17 rounds) | **0.9999** | 1.0024 | 1.0001 | 1.51% |

### SQLite hardware counters

The [counter run](logs/counters.log) measured the same driver binaries in a separate exclusive hold. At `-O2`, a full SQLite compile retired **9.10 million fewer user-mode instructions** and used **2.96 million fewer user-mode cycles** on average. Both counts fell at all eight placements. For each driver the object hash stayed constant across all 32 observations.

| Build and event | Base mean, millions | Head mean, millions | Mean ratio | Range over pads |
| --- | ---: | ---: | ---: | ---: |
| `-O2` instructions | 416.577 | 407.473 | 0.9781 | 0.9781–0.9781 |
| `-O2` cycles | 197.170 | 194.212 | 0.9850 | 0.9796–0.9905 |
| Control instructions | 107.738 | 107.738 | 1.0000 | 1.0000–1.0000 |
| Control cycles | 47.492 | 47.423 | 0.9986 | 0.9898–1.0023 |

`wf_bench --perf-reps 5` ran the complete driver in base, head, head, base order at each placement. For each event, average each build's two counts at a pad, divide the head average by the base average, then give each pad equal weight. All 384 event readings reported 100% running time. These counters cover the whole compile. The sweep above decides the wall-time gate.

## Correctness

- [All 14 default gates](logs/gates.log) passed in 187.81 seconds with both parent drivers and QEMU required. The hashes printed for the parent drivers match [the builds from the first parent](logs/prep.log). All 1,837 objects at each of `-O0` and `-O2` matched byte for byte. Across 3,185,704 inputs, all 41,818 functions agreed with the IR. The ASan and UBSan checks passed. The existing advisory for diagnostic locations still reports 0/6 for `buster-wf-cc` (#5636), with all six diagnostic pairs recognized.
- [MemorySanitizer and equivalence](logs/msan.log) and [ThreadSanitizer, number and generator tests](logs/tsan.log) passed under the repository's existing exception lists. Each driver produced zero unexpected results. The wide generator recorded 44 listed refusals per driver.
- [Csmith](logs/csmith.log) covered seeds 1–160 with the gate's `wf_opt_diff` settings and `--csmith-include` pointing to the unpacked headers. The 133 comparable programs matched Clang at all four levels from `-O0` through `-O3`. The reference ran out of time for 26 programs, and one exceeded the limit without optimization.
- [Host checks](logs/host.log) passed 4,081,248 comparisons of 246 operations. The AVX2 and AVX-512 builds agreed on 56 unoptimized objects, 29 optimized objects, 16 diagnostics, C++ token and declaration tests, and host selection.
- [The M0 suite](logs/m0.log) passed 8 harness self-tests, 28 kernels, Track 2 legality and guard-page checks, the SQLite speedtest1 verification hash, and 33 Lua units in three link orders on five scripts. M0 checks the unoptimized driver's output against Clang.
- The [additional development checks](logs/development.log) ran in the Cloud workspace. The B2 self-test passed on both host targets. The [guard-page test](scripts/guard.c) passed 21,588 cases and two count overflows in each of the AVX-512, AVX2 and sanitizer builds. It puts the inputs and destination against inaccessible pages, varies home counts and branch operands, and retries with the arena one byte short. A deliberate use of the metadata permutation for the alias column failed on one row. An unmasked tail load in a scratch copy tripped the guard page.

## Reproduce the results

Use a fresh private job directory on `benchpress` with the pinned Clang 23.1.4 and input caches. See [the exact commands and paths](scripts/run.sh) and [the preparation log](logs/prep.log). Put a clean checkout of the second parent in `repo`. Set its `origin/main` to the first parent in that disposable checkout, then extract `git -C repo archive origin/main` into `baseline/`. Copy [scripts](scripts) here. Unpack [these packages](packages.sha256) for QEMU, Csmith and its headers into `tools/` and copy `packages.sha256` to `tools/selected`. The package hashes were checked against Debian's signed trixie index. Use a fresh owner label and link for a new run.

```sh
bash scripts/hold.sh prep 165 prepare
bash scripts/checks.sh
bash scripts/sweep.sh control
# On this pair the first optimizing build stops at the documented collision.
bash scripts/sweep.sh sweep
grep 'placement COLLISION' logs/sweep-build.log
mv sweep initial-build
mv logs/sweep-build.log logs/placement.log
REPLACE_PAD=3232 bash scripts/sweep.sh sweep
bash scripts/hold.sh counters 120 counters
```

[hold.sh](scripts/hold.sh) requests exclusive time for each job. The two sweep controllers use the standard admission queues and request separate [exclusive holds](scripts/in-hold.sh) through `wf_bench --sweep run`. The timing logs retain the start and end snapshots, settlement messages, input hashes, round counts and hold lengths. The builds ran on the host, so the controllers could use those directories directly. The raw files and manifests match the host byte for byte. The build and sanitizer logs omit trailing whitespace. The Cloud workspace fetched the samples through Tailscale with `wf_bench --sweep report`.

### Verify the tables offline

Run the following from the record directory with `BUSTER` set to the absolute path of the measured checkout. [report.c](scripts/report.c) calls the original reader and printer directly on the saved samples. The optimizing reader needs the same pad substitution as the runner. Both outputs matched the corresponding online reports.

```sh
work=$(mktemp -d)
git -C "$BUSTER" archive 3e2d5e34e6c44ad421ec985dfa6f4a9329397fdd tools | tar -x -C "$work"
wf="$work/tools/wavefront"
clang -O2 -I"$wf" scripts/report.c -lm -o "$work/read-control"
"$work/read-control" control
sed -i 's/3168/3232/g' "$wf/wf_bench_sweep.c"
clang -O2 -I"$wf" scripts/report.c -lm -o "$work/read-opt"
"$work/read-opt" sweep
```

### Repeat the boundary checks

From the same record directory on a machine that supports both targets, use Bash and the pinned Clang.

```bash
work=$(mktemp -d)
zen=(-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5)
flags=(-std=c17 -O3 -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function -I"$BUSTER/src" -I"$BUSTER/tools/wavefront")
for target in zen v3; do
    arch=("${zen[@]}")
    if [ "$target" = v3 ]; then arch=(-march=x86-64-v3 -maes); fi
    clang "${flags[@]}" "${arch[@]}" "$BUSTER/tools/wavefront/wf_opt_b2_test.c" -lm -o "$work/test"
    "$work/test" --self-test
    clang "${flags[@]}" "${arch[@]}" scripts/guard.c -o "$work/guard"
    "$work/guard"
done
clang "${flags[@]}" "${zen[@]}" -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer scripts/guard.c -o "$work/san"
"$work/san"
```
