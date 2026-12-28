# Buster iteration time, December 28, 2026

[Base 5f6794715e](https://github.com/buster14a/buster/tree/5f6794715e) · [Vector change and tools](https://github.com/buster14a/buster/tree/1d29f6e3da) · [AVX2 follow-up](https://github.com/buster14a/buster/tree/45bb767db1)

This record covers local tests, a replay of GitHub history and hosted timings. The local tests ran
on a Cloud AMD EPYC 9V74 guest with four CPU equivalents and Buster's Clang
23.1.4. The tests made no requests for the 9700X. There is no estimate of
compiler throughput or of PR time saved per developer.

## Final hosted checks

The [iteration changes](https://github.com/buster14a/buster/actions/runs/52279871139)
and the [daemon test change](https://github.com/buster14a/buster/actions/runs/52279108294)
both used base `5f6794715e`. The latter changes only a linker test and retains
the original Wavefront schedule. These independent PR runs started five
minutes apart. The [job records](hosted-jobs.tsv) are from attempt 1 of each
run, including setup and cleanup. The [gate extracts](hosted-gates.log)
show all 15 default gates passing on each target, with 24 secondary compiles
on w1. The table gives job durations. The gaps are absolute differences
between finish times, so they also reflect staggered starts.

| PR | w1 | w2 | Vector gap | v3-1 | v3-2 | AVX2 gap |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| #6663, original split | 522 s | 322 s | 200 s | 361 s | 371 s | 12 s |
| #6662, revised split | 458 s | 438 s | 20 s | 397 s | 399 s | 1 s |

In #6662 the generated calls took 95.91 s on w2 and the C++ tests took
32.00 s on v3-2. w1 finished last, 64 s sooner relative to its own start
than w1 in #6663. The slower AVX2 job took 28 s longer in #6662. Both workflows passed.

[Workflow start to last successful job](hosted-runs.tsv) took 9 min 39 s
on #6662 and 11 min 37 s on #6663. Of that 118 s gap, 54 s elapsed before
w1 started (64 s after the start of #6662 and 118 s after the start of
#6663). Runner speeds vary and the jobs overlap. These are single
observations on separate runners. They establish coverage and show
the split in use. They cannot isolate the effect of scheduling or
predict PR latency.

## A local edit and test

[edits.tsv](edits.tsv) gives wall seconds on CPU 3. The quick path ran
`./build.sh --target wf-edit --jobs 1`. Its conditional preprocessing fixture
exercises 26 malformed units and valid inputs alone and in batches. The
optimized comparison built the native C driver from scratch using the
`buster-cc` lines of `src/buster/app/drivers.flags`, then ran the same
already-built fixture runner. The optimized driver keeps the shipping
optimization level. Edit binaries use the same flags with a final `-O0`.

| Path | Wall seconds | Median |
| --- | --- | --- |
| Optimized compile, link and fixture | 27.294, 26.140, 24.916 | 26.140 |
| Edit target after changing an engine include | 4.093, 6.155, 4.706 | 4.706 |
| Edit target with no changes | 0.654, 0.569, 0.589 | 0.589 |

Use a disposable tree of the head. Configure once, build the edit target from
clean objects (4.723 s), and time each command using Bash `time` with
`TIMEFORMAT='%3R'`. The first repeat is after the clean build. For each of
the six runs append a comment to `src/buster/compiler/unit.c`. Run the edit,
optimized, optimized, edit, edit and optimized commands in that order. In
the TSV the optimized row and the following fixture row form one observation.

```sh
./build.sh configure
dir=$(dirname "$(./build.sh print-output)")
read -ra compile <<< "$(sed -n 's/^buster-cc compile //p' src/buster/app/drivers.flags)"
read -ra link <<< "$(sed -n 's/^buster-cc link //p' src/buster/app/drivers.flags)"
taskset -c 3 ./build.sh --target wf-edit --jobs 1
taskset -c 3 clang -march=native "${compile[@]}" -Isrc src/buster/app/cc.c -o build/buster-cc "${link[@]}"
taskset -c 3 "$dir/wf-edit-gates" --fixture cond "$PWD/build/buster-cc" "$(command -v clang)"
```

The first fixture edit came after an optimized command had left an outstanding
engine edit. Both targets rebuilt (5.969 s). With the engine current, another
comment in `src/tests/compiler/gates_fixtures.c` rebuilt the runner alone
(1.521 s). Adding a test define to the C driver's flags rebuilt only the driver
(4.910 s). The last two repeats compiled no units. File timestamps confirmed
which executable changed. Neither `build/compiler` nor `build/buster-ld` was
published. The compilation database had no edit targets. The other three
drivers built separately and the pragma and names fixtures passed.

## Check for a conflict before a PR, and compare before refreshing

[refresh.tsv](refresh.tsv) covers 95 updates on PRs merged December 21–27 UTC
in [Buster](https://github.com/buster14a/buster). Match the PR runs of
`9700x.yml` by branch during the PR's lifetime. Keep an update started after
the previous run passed and before the first queue entry, with the previously
tested head as first parent and a commit on main's first-parent history as
second parent. Compare those two heads against that second parent.
The run numbers link to `https://github.com/buster14a/buster/actions/runs/RUN`.

```sh
clang -std=c17 -O2 -Wall -Wextra -Werror src/buster/tools/ci/queue-conflicts.c -o build/queue-conflicts
build/queue-conflicts --self-test
build/queue-conflicts --compare MAIN POSTED UPDATE
```

Of these 95 updates, **21 on 20 PRs gave exactly the same merge tree**.
The other 74 yielded a conflict, with the affected paths in
[conflicts.tsv](conflicts.tsv) from `git merge-tree --write-tree --name-only --no-messages MAIN POSTED`.
Of the 21, 19 subsequent workflows passed and two were cancelled. These are
candidates for avoiding a refresh, subject to history, review, base and
measurement requirements. Their elapsed times overlap other work.
The replay does not establish whether the conflicts were visible at PR opening.

## Moving generated calls to the second vector job

[ci-sample.tsv](ci-sample.tsv) has the 37 of 40 sampled successful PR and merge
group runs on December 26–27 that ran the comparison. Take the GitHub job
timestamps for the two successful `Run the wavefront gates` steps. Identify
w1 by its cross-host comparison step. Job numbers link to
`https://github.com/buster14a/buster/actions/runs/RUN/job/JOB`.
Compare the job finishes, excluding verdict, qualification and coverage jobs.
The gate steps took medians of 294 s (w1) and 199 s (w2). **w2 finished
228 s earlier** at the median. The last other job doing work finished 78 s
before w1 at the median. w1 finished last in 35 runs.

The first change moves only the generated calls. It adds two static C driver builds
to w2. Both items still run the build gate. At this point the AVX2 split and the
cross-host comparison were unchanged. The earlier gap sets a limit on recoverable time.
The sample predates the change, and the runner mix varies.

The two local invocations covered all 15 default gates. [w1.log](w1.log)
used `--except opt,san,calls --keep-tmp` and passed in 303.42 s.
[w2-build.log](w2-build.log) shows the build from `--only build,opt,san,calls`.
That run failed in opt because the guest lacked the pinned Clang headers
under `/usr/lib/clang/23`. With those headers visible in the test environment,
[the remaining gates](w2-resume.log) passed with the same built executables
and `--only opt,san,calls`. Common arguments were `--arch vector --inputs DIR
--clang CLANG --tmp WORK --keep-tmp --require-qemu`. The two jobs used
separate work directories. The guest used the pinned corpora from
`fetch-pinned wavefront DIR`, staged Debian development headers and QEMU.
Some runs shared CPU time with other validation. Generated calls took 58.28 s
and exercised 2,700 signatures, with 0 unexpected results. The local times
cannot establish a before/after hosted workflow result.

[avx2.log](avx2.log) covers the secondary build with the same toolchain
and `--only build --arch v3 --linker clang --require-qemu`. It ran all 24
compiles in 213.22 s. `wf_host_diff` matched all 85 objects and the
diagnostic and C++ outputs. The ISA comparison passed all 4,087,520 checks.
Adding the separately observed steps gives 516.64 s for the two w1 gate
invocations and 450.06 s for w2's build and remaining gates. Those sums
exclude setup, the failed opt attempt and hosted scheduling.

## Hosted vector split and the AVX2 jobs

[Attempt 1 of run 52275126455](https://github.com/buster14a/buster/actions/runs/52275126455/attempts/1)
tested [1d29f6e3da](https://github.com/buster14a/buster/tree/1d29f6e3da).
The [four job extracts](vector-first.log) include the gate clocks. The
workflow step times below use the jobs API, with whole-second precision.

| Job | Gate step | Extra comparison step | Job ended, UTC |
| --- | ---: | ---: | --- |
| [w1](https://github.com/buster14a/buster/actions/runs/52275126455/job/161661885348) | 203 s | 117 s | 10:30:37 |
| [w2](https://github.com/buster14a/buster/actions/runs/52275126455/job/161661885234) | 259 s | | 10:29:36 |
| [v3-1](https://github.com/buster14a/buster/actions/runs/52275126455/job/161661885093) | 427 s | | 10:32:27 |
| [v3-2](https://github.com/buster14a/buster/actions/runs/52275126455/job/161661885012) | 291 s | | 10:30:25 |

The 70.52 s generated-call gate fit on w2. w1 finished 61 s later.
All four jobs passed. The separate [linker test](daemon/README.md)
failed, then passed on a retry of the failed jobs. The AVX2 split was still
the old one, and v3-1 finished 110 s after w1. This one run cannot establish
a median or an improvement in the whole workflow.

[AVX2 job timings](avx-sample.tsv) use the same 37 runs as [ci-sample.tsv](ci-sample.tsv).
Here a job's duration includes setup. The gap columns compare job end times.
The remaining work column excludes w1, w2, v3-1, v3-2, assignments, verdicts,
qualification and coverage records. The median durations were 405 s and 281 s.
**v3-1 finished later in 35 runs. The median gap was 113 s.** In
[every sixth run starting with the first](avx-extract.log), the C++ gate
itself took 25.14 to 34.09 s, median 29.35 s. This excludes the three
compilations, which overlap other builds.

[45bb767db1](https://github.com/buster14a/buster/tree/45bb767db1) moves
`cxx` from v3-1 to v3-2. Only `cxx` needs the static and sanitized C++ drivers
and the checker. The AVX2 generated-call tests stay with the two C drivers.
The [workflow selector](ci-policy-avx.log) rejects missing and repeated C++
checks. The comparison on w1 still builds all 24 secondary products.

The local AVX2 gate runs used separate clean directories, the pinned Clang
headers and the same inputs as the vector test. Run these with `BUSTER_HOST_ARCH=v3`
and `BUSTER_HOSTED_LLVM_LIBRARIES=0` set in the environment.

```sh
taskset -c 0-3 build/wf_gates --only build,opt,san,cxx --arch v3 --linker clang \
  --inputs "$inputs" --clang "$(command -v clang)" --tmp "$second" --require-qemu --rad-system-headers --keep-tmp
taskset -c 0-3 build/wf_gates --except opt,san,cxx --arch v3 --linker clang \
  --inputs "$inputs" --clang "$(command -v clang)" --tmp "$first" --require-qemu --rad-system-headers --keep-tmp
```

[v3-2](new-v3-2.log) ran 15 compiles, optimizer tests, sanitizers and C++
in 435.59 s. [v3-1](new-v3-1.log) ran 5 compiles and the other gates
in 302.87 s. [The inventory](avx-coverage.tsv) compares these runs with the
[original build lists](before-avx-builds.log) and [gate logs](vector-first.log).
The two jobs retain 20 compiles in total, with only
`wf_opt_corpus_test` in both. [Product hashes](avx-products.tsv) compare the
executables of both build gates to those with the same names in the local
24-compile standalone AVX2 build above. All 20 matched byte for byte.
This check is specific to these files on this guest. Each hosted job
continues to build its own binaries.

The runs checked coverage. They ran one at a
time on the guest, with some concurrent linker testing. Use the actual
hosted jobs to assess how the work divides there.

## Input verification during a sweep

[inputs.tsv](inputs.tsv) compares eight blocks of eight cell checks with both
implementations. Each command is a fresh process pinned to CPU 3. Load all
eight descriptors and check the selected corpus, as a cell does, measuring
that part with `CLOCK_MONOTONIC_RAW`. Alternate which implementation goes
first by the parity of the block plus the corpus index. The probe in
[check-cost.c](check-cost.c) includes an argument check added for publication.

```sh
clang -O2 -Wall -Wextra -Werror -I"$BASE/src/buster/tools/dev" check-cost.c -o check-before
clang -O2 -Wall -Wextra -Werror -I"$HEAD/src/buster/tools/dev" check-cost.c -o check-after
# From the fetch-pinned wavefront output, for IDs 0 through 7
taskset -c 3 /path/to/check-before 0
taskset -c 3 /path/to/check-after 0
qemu-x86_64 -cpu max,-sha-ni /path/to/check-after 2
```

Totals were **14.175 s and 3.476 s**. All 64 corpus IDs matched. The new
path was faster in 62 pairs. The controls in [corpus-checks.txt](corpus-checks.txt)
include the byte-identical output of both `wf_bench --corpora check` runs,
the emulated fallback, and the shared rejection after appending a newline to a
copy of Lua's `src/lapi.c`. The sweep self-test also checks the full digest
including the terminator for lengths 0 to 256 on unaligned data.

The times cover repeated verification, including directory and file access.
They exclude the separately verified manifest, settling, sample collection,
retiming and waiting. Queue pressure on Benchpress is a different measurement.
The [earlier on-host study](https://github.com/buster14a/buster-performance/tree/480b4a540e/docs/measurements/benchpress-clocks-6528-2026-12-27)
estimates the size of that opportunity there. No locks, sample counts, stopping
rules or thresholds changed.

[checks.txt](checks.txt) collects the policy, queue, fixture and benchmark
self-test summaries.
