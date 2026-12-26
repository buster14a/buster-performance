# Two-pass SSA liveness on the Ryzen 7 9700X

**[Integrated PR #6482 results](integrated/README.md)** compare `d4857bbeb` with `11112b980` after the review tests and main-branch integration. RAD Debugger saved 8.959 M user cycles per iteration. The slowest optimizing driver ratio was 1.0011, within the 1% limit. The earlier experiments follow.

## Initial comparison

**[Buster #5692](https://github.com/buster14a/buster/issues/5692) passes on the 26 December 2026 comparison.** The median paired saving for RAD Debugger was **8.837 million user cycles per K-LiveDCE iteration**. The slowest of the three placement gains was 8.790 million, above the 6.0 million gate. SQLite and Lua took fewer cycles and had fewer branch misses at every placement. All three WFMOP1 files matched byte for byte.

## Paired results

Six rounds ran in one 55-second hold on `benchpress`, 09:26:11 to 09:27:06 UTC. Values are events per iteration. A positive saving means the candidate used fewer events. The last column estimates same-copy noise. See the [complete table](raw/head-results.txt) and [raw counters](log/head-perf.txt).

| Corpus and event | Base median | Candidate median | Paired saving | Control spread |
|---|---:|---:|---:|---:|
| RAD Debugger cycles | 59,796,910 | 50,867,164 | 8,837,013 | 145,892 |
| RAD Debugger branch misses | 559,155 | 560,512 | −1,757 | 780 |
| SQLite cycles | 20,853,551 | 20,355,777 | 501,146 | 54,299 |
| SQLite branch misses | 320,222 | 316,873 | 2,693 | 533 |
| Lua cycles | 467,505 | 438,159 | 29,895 | 2,294 |
| Lua branch misses | 383.0 | 331.8 | 46.0 | 16.4 |

| Placement | RAD Debugger cycles saved | SQLite cycles saved | SQLite misses saved | Lua cycles saved | Lua misses saved |
|---|---:|---:|---:|---:|---:|
| 0 | 8,790,306 | 490,436 | 2,693 | 29,895 | 73.9 |
| 512 | 9,151,485 | 504,826 | 1,595 | 30,088 | 33.0 |
| 1,024 | 8,837,013 | 501,146 | 3,518 | 29,344 | 46.0 |

RAD Debugger retired 21.08 million fewer instructions per iteration. Its branch misses rose by about 1,757 in paired samples, beyond the control spread. The issue gates branch misses on SQLite and Lua. The experiment measures K-LiveDCE alone. It does not measure end-to-end compiler speed or qualify a PR for the separate driver sweep.

[Symbol sizes](log/sizes.txt) put the candidate at **26,520 bytes (25.90 KiB)** against 24,976 for the base. This counts K-LiveDCE's own text, order, dominators, allocation helpers and cold paths together, a conservative upper bound on the stage's hot symbols. The [symbols](log/head-0.text) fit the [32 KiB per hot sweep target in #5520](https://github.com/buster14a/buster/issues/5520) at all placements. [#5620](https://github.com/buster14a/buster/issues/5620) has since replaced its original budget table.

## What changed

B2 retains the enclosing header of each block when its loop sweep proves the graph reducible. The first backward pass starts with empty SSA bits. In the original order every header then receives its parent's incoming bits before its members read it. Header phi results stay separate. Homes keep the worklist fixed point that DCE already computes. The code seeds only headers with those bits and masks them out of the SSA propagation. Multi-entry cycles, including cycles B1 misses, and phis that directly take homes keep the general fixed point. Acyclic graphs keep their single pass.

The [strip-only trial](raw/pilot-results.txt) saved 8.176 million cycles on RAD Debugger. Lua's branch misses increased by 41.6 against a control spread of 13.0 at pad 512. The final implementation records the source block for propagation during loop placement, removing the per-block header test from the second pass. It also shares a single transfer routine between the two 64-bit paths. Both decisions are in the measured patch. The results compare each version to baseline in its own hold, so the two changes' individual effects are unknown.

## Builds and inputs

Both arms start at [ba27ff747](https://github.com/buster14a/buster/commit/ba27ff7473df1051d9c6a1013205b3fcfb414b51). Apply [5692.patch](5692.patch) only to the candidate. The earlier [strip-only trial](pilot-source.patch) used the same base with its own patch. All executable timings here are from the project's Ryzen 7 9700X, Linux 6.18.50-2-lts, CPU 2. Clang 23.1.4 and LLD came from the pinned benchpress toolchain. [build.sh](build.sh) compiles the uninstrumented B2 test runner at `-O3` with the project's x86-64-v4 and Zen 5 tuning flags. At each placement the control is a separate file copied from that placement's baseline binary. [log/](log/) includes the binary hashes and symbol addresses.

The 21 December census used a different IR, compiler and baseline. The present comparison measures the issue's required saving on the same revision and inputs for both arms. The historical 44.25 M example does not set the absolute time for this tree.

B1 produced the three version 4 dumps once, from the pinned SQLite, Lua 5.4.8 and RAD Debugger 5b0d5f6 sources. Both arms read those files. SQLite used the host's frozen SQLite tree and RAD Debugger used the host's system headers. See [source hashes](raw/inputs.sha256), [commands](dumps.sh), [generation log and IR hashes](log/b1.txt) and [verification and output hashes](log/head-verify.txt).

| Input | Functions | IR rows | Reachable rows with a live-in table | WFMOP1 bytes |
|---|---:|---:|---:|---:|
| RAD Debugger | 3,455 | 980,304 | 92,845 | 14,986,996 |
| SQLite | 2,544 | 276,829 | 43,956 | 5,038,847 |
| Lua | 32 | 17,311 | 1,460 | 189,826 |

## How to reproduce

Use a fresh scratch directory with three source trees named `base`, `pilot` and `head`. Each needs Buster's `src` and `tools/wavefront` at the revision and patch above. Put the scripts and C files here beside those trees. Use `fetch-pinned wavefront` to populate `inputs` and create `inputs/raddebugger/build`. Put the pinned toolchain's bin directory first on PATH. The B1 build uses the same optimization, include and host flags as B2. Each build, check and paired comparison takes its own lock.

```sh
export EXCLUSIVE_OWNER=codex-5692
export EXCLUSIVE_TITLE='Two-pass SSA liveness for B2'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5692
lock=$HOME/buster-fast-bench/exclusive.sh
mkdir -p log inputs/raddebugger/build
(cd base && "$lock" timeout -k 5 115 clang -std=c17 -O3 -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function -Isrc -Itools/wavefront tools/wavefront/wf_opt_b1_test.c -o ../b1 -lm)
"$lock" timeout -k 5 115 bash dumps.sh >log/b1.txt 2>&1
"$lock" timeout -k 5 115 bash build.sh base >log/base-build.txt 2>&1
"$lock" timeout -k 5 115 bash build.sh pilot >log/pilot-build.txt 2>&1
"$lock" timeout -k 5 115 bash bench.sh pilot 5 >log/pilot-perf.txt 2>&1
"$lock" timeout -k 5 115 bash build.sh head >log/head-build.txt 2>&1
"$lock" timeout -k 5 115 bash verify.sh head >log/head-verify.txt 2>&1
"$lock" timeout -k 5 115 bash bench.sh head 6 >log/head-perf.txt 2>&1
bash sizes.sh base pilot head >log/sizes.txt
clang -std=c17 -O2 -Wall -Wextra -Werror read.c -lm -o read
./read head <log/head-perf.txt
```

[measure.c](measure.c) interleaves the baseline, candidate and control in a single hold across all three placements. It rotates the order of the corpora, placements and arms. Each sample uses `perf stat -x, -e cycles:u,instructions:u,branch-misses:u` around `wf_opt_b2_test --kernel live --quiet`. For each arm the difference between long and short runs divided by the extra iteration count removes one-time loading costs. Their order alternates. The short and long counts are 5 and 45 for RAD Debugger, 10 and 70 for SQLite, and 100 and 1,300 for Lua. The counters exclude kernel execution. The raw logs include the lock wait, before/after process snapshots and load, timestamps, CPU, toolchain and hashes.

[read.c](read.c) checks the pairs and counter running percentages. At each placement it takes the median of each arm, the median of paired savings (base minus candidate), and the median absolute paired difference between baseline and identical control as the spread. The headline values are the medians of those three placement results. The difference of independently rounded arm medians can differ from the median paired saving. Every placement is shown so a regression at one address remains visible.

## Correctness

- The [9700X verification](log/head-verify.txt) runs B2's verifier and compares each complete WFMOP1 file with `cmp`. All three match. [Local x86-64-v3 and native builds](raw/outputs.sha256) produced the same bytes.
- [compare.c](compare.c) serializes the live masks, cross-block value numbering and every reachable live-in row for a direct byte comparison against the baseline. All [138,261 rows](raw/live-all.txt) agree. Peak arena use after K-LiveDCE went from 6,964,992 to 7,006,016 bytes on RAD Debugger and 877,504 to 896,704 on Lua. SQLite's peak stayed at 1,143,360 bytes.
- [stress.c](stress.c) checks the new paths against reachability on all 39,178 entry-reachable labelled graphs of up to four blocks with at most one edge per ordered pair. It exercises 9,353,316 nonempty-use home cases and both widths for strict SSA. The [mismatches printed](raw/stress.log) are counterexamples to applying an unconditional natural-loop fill. The candidate itself passed every path check.
- B2's [graph tests](raw/all-self-test.log), [execution tests](raw/all-exec.log), [sanitized execution](raw/all-san-exec.log), all three corpus verifications under ASan and UBSan, seeded faults and the [220 C tests](raw/all-ctest.log) passed. Local checks used Clang 22.1.8. The C tests used a temporary read-only mount of the staged compiler's resource directory at `/usr/lib/clang/22`. Local runs supply correctness evidence only.

To repeat the direct live-set check, build `compare.c` twice, once against each tree. Build the reachability test against the candidate. Place the three unchanged WFIR files in the current directory.

```sh
flags='-std=c17 -O3 -march=native -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function'
clang $flags -Ibase/src -Ibase/tools/wavefront compare.c -lm -o base-live
clang $flags -Ihead/src -Ihead/tools/wavefront -DCANDIDATE compare.c -lm -o head-live
for d in raddbg sqlite3 lvm; do
    ./base-live "$d.wfir" > "base-$d.bits"
    ./head-live "$d.wfir" > "head-$d.bits"
    cmp "base-$d.bits" "head-$d.bits"
done
clang $flags -Ihead/src -Ihead/tools/wavefront stress.c -lm -o stress
./stress
```

## End-to-end driver comparison

The [eight-placement report](sweep/report.md) measures the optimizing driver at `-O2` on SQLite and its shell. It compares [1ddb37edc](https://github.com/buster14a/buster/commit/1ddb37edc713020b4f1896cc5f138817dfd163ff) with [cee521df8](https://github.com/buster14a/buster/commit/cee521df8eaa73af05f2bd5156e19d800c877084) on the same Ryzen 7 9700X. The [PR](https://github.com/buster14a/buster/pull/6482) subsequently added [473768678](https://github.com/buster14a/buster/commit/4737686783d49c37ccbc358b48f53b640369b843), which changed only the optimizer guide. The ratios divide candidate time by baseline time. Values below 1 mean the candidate is faster. **The 1% gate passed.** The slowest ratio was 0.9992. Mean ratios of 0.9962 for SQLite and 0.9955 for the shell are within the largest baseline copy spreads (0.86% and 0.69%). These results support the regression check. The kernel results above give the more precise estimate of the liveness improvement.

Each placement used 25 rounds in the order base, candidate, candidate, base, with four fresh copies per build. If the first ratio exceeds 1.01, the harness measures that placement again with eight copies per build. The second ratio decides the gate. No placement required a repeat. The two lock holds lasted 99.45 and 67.55 seconds. The [build log](sweep/build.log) shows the placement checks. The [manifest](sweep/manifest) identifies the harness, both sets of drivers and the input tree. Each file in [raw/](sweep/raw/) ends with a receipt for sweep `e10b6746a115523d`. The [hold log](sweep/holds.log) contains the harness's progress and timing lines.

To reproduce the table offline, set `BUSTER` to a checkout of `cee521df8`. From this record's directory, run the measured harness's own reader on the saved samples. It checks every round, copy and receipt and returns the same exit status as `wf_bench --sweep report`.

```sh
cd sweep
clang -O2 -I"$BUSTER/tools/wavefront" replay.c -lm -o /tmp/replay-5692
/tmp/replay-5692 > /tmp/5692-report.md
cmp report.md /tmp/5692-report.md
```

For fresh timings use the [project sweep procedure](https://github.com/buster14a/buster/blob/cee521df8eaa73af05f2bd5156e19d800c877084/docs/commands/wavefront-timing.md) with `BUSTER_SWEEP_DRIVER=buster-wf-opt`, `BUSTER_SWEEP_BASE=1ddb37edc713020b4f1896cc5f138817dfd163ff` and the default `sqlite3,shell` inputs. Use the shared host lock for the build and the standard `send` and `report` commands for the timing.

## Provenance

The two patches apply to the Buster tree above. The implementation and fixtures are original Buster contributions under Apache-2.0 WITH LLVM-exception. The experiments use that tree's B2 and graph helpers. No external source or compiler binaries are bundled. The IR, WFMOP1 files and raw bitsets are regenerated from the referenced inputs. Unrelated lock holders' identities and commands have been removed from the queue messages. The counters and executable hashes are unchanged.

The compiler branch fast-forwarded to `1ddb37edc` before committing this exact patch as `cee521df8`. The intervening change touched the test and benchmark harnesses. The kernel comparison above is pinned to `ba27ff747`.
