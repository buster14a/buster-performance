# Wavefront on Zen 5 · Stage timings and coverage after #5212

Review of [buster#5219](https://github.com/buster14a/buster/issues/5219) and #5213 through #5218. Source is [buster at c4a534a18](https://github.com/buster14a/buster/tree/c4a534a185ea4eca1fbf01f8c434d9a0bfcb1151), the merge of #5212. These are counts and diagnostic profiles. No proposed optimization has been timed.

The control and the counter build wrote **1,374 pairwise byte-identical objects** with the same arguments and input order. This checks the observations in this run. It does not test batch against individual compilation, other orders, runtime behavior or conformance. The control matches the published candidate p0 addresses of the three named functions in [the earlier measurements](https://github.com/buster14a/buster-performance/tree/e4c6ba1b7812706b724c33ec63dc1a1bc3e65569/docs/measurements/wavefront-4961-zen5-throughput-2026-12-16). The binaries and workloads are distinct. In particular SQLite here has 681,548 lexer tokens and 2,602 functions, versus 671,739 and 2,544 in that warm report. Use the earlier cold results only for an illustrative budget.

## Timings on one Ryzen 7 9700X core

Each row comes from the stock diagnostic driver's five warm repetitions at one layout. The first three numbers are the driver's uninstrumented reference. The six stage columns are **millions of cycles** from a separate pass. That pass also includes read, structure and ELF work in the [full results](stages.txt). Its cycle total differed from the reference by −1.90% to +0.51% across these inputs.

| Workload | Warm ms | Total M cycles | Branch misses (k) | Lex | Intern | PP | File scope | Body | Encode |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| sqlite3 | 8.388 | 43.092 | 635.4 | 9.757 | 3.712 | 4.979 | 1.801 | 20.683 | 1.609 |
| raddbg | 29.913 | 154.417 | 1241.7 | 25.534 | 20.474 | 22.418 | 16.883 | 57.954 | 4.784 |
| radbin | 8.221 | 43.878 | 447.8 | 9.167 | 5.734 | 9.902 | 3.233 | 13.782 | 1.033 |
| lnk | 10.552 | 56.070 | 631.7 | 9.869 | 6.379 | 10.153 | 3.825 | 22.821 | 1.618 |
| shell | 2.851 | 14.483 | 195.9 | 4.582 | 1.220 | 1.448 | 0.649 | 5.908 | 0.509 |

Function bodies took 20.683M cycles on SQLite and 57.954M on raddbg. For raddbg, 95.3% of lowered body tokens reached the deferred path. The existing regular function queue therefore misses most of the work a parallel scheduler would need to reach. The coverage counts below come from a different build with extra instrumentation.

## Batch measurements

| Workload | Matching objects | Pool reuses | Live captures | Actual restores | Same entry | System calls, fresh | Overwrite |
|---|---:|---:|---:|---:|---:|---:|---:|
| Lua | 33 | 23 | 7 | 20 | 4 | 1,235 | 1,235 |
| musl | 1,336 | 1,092 | 205 | 985 | 466 | 12,446 | 12,446 |

Pool reuses include live captures. Actual restores include four chained calls for Lua and 98 for musl. [Counts](counts.txt) cover one batch in a fresh process. [System calls](syscalls.txt) come from independent strace runs. Neither batch was timed in this series.

## Decisions and links

[GitHub index](https://github.com/buster14a/buster/issues/4961#issuecomment-7801016554) · [Budget review](https://github.com/buster14a/buster/issues/5219#issuecomment-7800342239) · [Budget calculator](budget.html) (download and open locally)

The most useful first experiments are eliminating repeated exact names in the same small group on raddbg and keeping a single pending operand in the expression evaluator on SQLite. The main multicore risk is that most of the unity builds' lowering takes place outside the ordinary function queue. Separately time the deferred walk and measure how quickly it discovers new work before building the worker pool.

| Contract | Proposal | Design review |
|---|---|---|
| Unchanged | [#5220](https://github.com/buster14a/buster/issues/5220) Coalesce duplicate identifier probes | [#5215](https://github.com/buster14a/buster/issues/5215#issuecomment-7800347191) |
| Unchanged | [#5221](https://github.com/buster14a/buster/issues/5221) Compact lexer offsets | [#5214](https://github.com/buster14a/buster/issues/5214#issuecomment-7800345717) |
| Unchanged | [#5222](https://github.com/buster14a/buster/issues/5222) Reuse PP windows | [#5214](https://github.com/buster14a/buster/issues/5214#issuecomment-7800345717) |
| Unchanged | [#5223](https://github.com/buster14a/buster/issues/5223) Retain dense expanded bodies | [#5213](https://github.com/buster14a/buster/issues/5213#issuecomment-7800344088) |
| Unchanged | [#5224](https://github.com/buster14a/buster/issues/5224) Keep the pending left operand local | [#5217](https://github.com/buster14a/buster/issues/5217#issuecomment-7800350134) |
| Unchanged | [#5225](https://github.com/buster14a/buster/issues/5225) Share state across related preambles | [#5216](https://github.com/buster14a/buster/issues/5216#issuecomment-7800348806) |
| Multiple cores | [#5226](https://github.com/buster14a/buster/issues/5226) Schedule deferred functions | [#5218](https://github.com/buster14a/buster/issues/5218#issuecomment-7800351561) |
| Persistent state | [#5227](https://github.com/buster14a/buster/issues/5227) Revalidate after a shared header edit | [#5218](https://github.com/buster14a/buster/issues/5218#issuecomment-7800351561) |
| Archive output | [#5228](https://github.com/buster14a/buster/issues/5228) Produce an indexed archive | [#5216](https://github.com/buster14a/buster/issues/5216#issuecomment-7800348806) |
| Closed executable | [#5229](https://github.com/buster14a/buster/issues/5229) Lower only link-reachable code | [#5218](https://github.com/buster14a/buster/issues/5218#issuecomment-7800351561) |
| Generated speed | [#5230](https://github.com/buster14a/buster/issues/5230) Simplify local placement | [#5217](https://github.com/buster14a/buster/issues/5217#issuecomment-7800350134) |
| Multiple cores | [#5231](https://github.com/buster14a/buster/issues/5231) Parallelize name and macro work | [#5218](https://github.com/buster14a/buster/issues/5218#issuecomment-7800351561) |

## Modeled scenarios using the earlier cold baseline

The [calculator](budget.html) starts with the published candidate cold median for each input and treats the warm stages as a proxy for the corresponding cold costs. It is a sensitivity analysis. The difference between the two runs includes unclassified work. Neither the cold–warm delta nor a count of system calls establishes an OS time floor.

For SQLite, saving 60% of lexing, 55% of preprocessing and 20% of the entire lowering and encoding bucket reduces 8.363 ms to 5.981 ms, or 1.40×. Adding a 60% interning cut leaves 5.594 ms, or 1.50×. The 2× target is 4.182 ms. These cuts are assumptions. For any measured speedup, compare the ordinary driver from launch to exit, vary verified hot symbol addresses, pair workload runs, and include the required writing or linking.

## A correctness check for #5213

The [inline example](inline-test.c) expands `__COUNTER__` in a body that is never emitted. Its [object inspection](inline-test.txt) shows no symbol for `first`, an eight-byte `after` array and a return value of 17 for `second`. A directive-free body can affect later declarations and its closing brace can come from a macro. The [plain static example](macro-test.c) and [inspection](macro-test.txt) provide a comparison for a small input where ordinary statics are emitted.

```bash
for test in macro-test inline-test; do
    "$lock" timeout 30 taskset -c 2 ./control -DVALUE=17 -c -w "$RECORD/$test.c" -o "$test.o"
    nm -S "$test.o"
    objdump -d "$test.o"
done
```

## Coverage in one compile per row

| Workload | Lexer tokens | ≤16 starts | No marker in segment | No marker in block | T1M repeats | Deferred body share | One value |
|---|---:|---:|---:|---:|---:|---:|---:|
| sqlite3 | 681548 | 78.0% | 2.5% | 18.7% | 34.9% | 0.1% | 60.5% |
| raddbg | 2883547 | 95.9% | 1.6% | 13.4% | 61.8% | 95.3% | 43.6% |
| radbin | 565488 | 93.1% | 3.7% | 18.2% | 41.0% | 94.6% | 49.7% |
| lnk | 717865 | 93.1% | 3.3% | 19.5% | 40.3% | 94.9% | 49.7% |
| shell | 163985 | 78.6% | 4.4% | 39.7% | 41.5% | 0.0% | 52.2% |
| lua33 | 150465 | 80.0% | 2.5% | 14.1% | 32.6% | 1.7% | 30.4% |
| musl1336 | 784723 | 57.1% | 45.7% | 63.5% | 36.0% | 11.1% | 46.1% |

Read [counts.txt](counts.txt) with [counts.patch](counts.patch). The denominators differ by column.

* Lexer tokens sum the returns of `wf_lex_tile` minus the starting count. The ≤16 column counts vector emission steps before possible endpoint rewind. `lex_store_bytes` sums widths of store instructions in the source, including overlapping writes and padding. It measures neither cache misses nor DRAM traffic. `lex_plain` uses the existing zero `hi_mask` test.
* The two marker columns weight raw PP input by tokens for calls to `wf_pp_expand_raw_to_tile` only. The first requires zero `WF_TOK_MACRO_IDENT` markers in the entire call. The second partitions each input into fixed groups of 64 including its tail. A marker can resolve cheaply. `pp_copy_windows` counts actual speculative vector copies of 64 slots each, including overwritten and padded lanes. `pp_direct` is separate.
* Deferred body share counts inclusive token spans in `wf_lower_function` while `emitting_deferred` is set over all lowered spans. `deferred_seen_tok` and `deferred_unused_tok` sum stored post-expansion lengths at the end of the deferred walk. This can include restored preamble definitions in multiple units. It cannot answer how many raw bytes are safe to skip.
* For each nonempty call to the regular function queue, `group_ceil8` adds max(largest job tokens, ceil(total tokens / 8)). This is an optimistic lower bound on work units along the critical path **if** all tokens cost the same, jobs are indivisible and each flush is a barrier. Add the deferred work separately if serial.
* One value counts entries to the precedence reduction loop that have one saved operand and zero operators below the top. It includes special operators. `spills` counts a specific target-value spill helper. The 84 lines containing `(%rsp` in the host disassembly refer to a different quantity.
* `pre_same_bytes` and `pre_other_bytes` are snapshot lengths summed at restore entry, before skipping clean fields. `pre_compile_tokens` is lexer work inside untimed preamble captures. The built-in pool report includes captures reused live. The counter build counts actual restore calls, including chaining.

## T1M spellings

| Workload | Requests | Unique | Keys for 90% | 95% | 99% | 256 KiB model | 512 KiB model |
|---|---:|---:|---:|---:|---:|---:|---:|
| sqlite3 | 55014 | 7001 | 3757 | 4838 | 6451 | 86.1% | 86.9% |
| raddbg | 635414 | 28822 | 4519 | 10551 | 22468 | 94.1% | 94.7% |
| radbin | 68129 | 13543 | 7351 | 10137 | 12862 | 77.2% | 79.1% |
| lnk | 90129 | 15397 | 8096 | 10891 | 14496 | 81.3% | 82.4% |
| shell | 13097 | 2471 | 1266 | 1817 | 2341 | 81.0% | 81.1% |
| lua33 | 14077 | 2396 | 1315 | 1693 | 2256 | 82.6% | 82.9% |
| musl1336 | 33496 | 3192 | 1204 | 1868 | 2858 | 90.2% | 90.4% |

The key is the length and exact bytes of a 9–24 byte name presented to the two-way interner. No key counter overflowed. Repeats count matches with any earlier lane in the same 24-entry group, including tail groups. The two illustrative models use 4,096 or 8,192 low-hash-indexed sets with two 32-byte slots per set, promotion on access, no invalidation and no lookup cost. They track spellings across a process. They do not model identity reuse, capacity pressure elsewhere, hardware hit rates or time saved.

## Independent diagnostic runs

[stages.txt](stages.txt) uses the stock diagnostic driver. [l2.txt](l2.txt) changes only the third event group and headings via [l2.patch](l2.patch). Each uses one layout, one warm run of five repetitions per event group, CPU 2 with sibling 10 offline, and 100% minimum reported running time. Groups are measured separately. Transition overhead, multiplexing and layout must be checked again for any speed claim.

| INTERN on Zen 5 | L2 data misses (M) | Data hits (M) | Miss fraction | Demand fills from local CCX (M) | Software prefetch from local CCX (M) |
|---|---:|---:|---:|---:|---:|
| sqlite3 | 0.031 | 0.196 | 13.7% | 0.013 | 0.015 |
| raddbg | 0.195 | 1.120 | 14.8% | 0.084 | 0.068 |
| radbin | 0.060 | 0.216 | 21.7% | 0.022 | 0.025 |
| lnk | 0.080 | 0.270 | 22.9% | 0.035 | 0.030 |
| shell | 0.007 | 0.042 | 14.3% | 0.003 | 0.003 |

Rates use the rounded counts. `perf list --details` on this host identifies event 0x64 with masks 0x08 and 0xf0 as data requests missing and hitting L2, excluding L2 prefetch. Events 0x43 and 0x59 with mask 0x02 count fills from L3 or another L2 in the same CCX. These events cover all of INTERN and can overlap. No per-table latency follows from them.

[syscalls.txt](syscalls.txt) counts calls under strace with the control, including startup, preamble statistics and failed probes. Each output directory started empty, then the compiler overwrote the same names. Both sets compared equal to the original control. Call counts alone cannot split kernel time, faults and user work.

## Reproduction on benchpress

Use a fresh directory outside the source checkout. The two small correctness examples above use the control and lock variables set up here. Set `BUSTER` to a source checkout with the commit, `RECORD` to this record, and `EXCLUSIVE_OWNER` to your own identity. The scripts use the resident preprocessor, Lua and RAD fixture paths recorded on this host. [provenance.txt](provenance.txt) records host, CPU 10 online state (0), clang, THP, CPU, hashes, symbols, a disassembly excerpt and the stack operand count. The directory hashes use `find . -type f -print0 | sort -z | xargs -0 sha256sum | sha256sum` from each listed directory and `sha256sum *.o | sha256sum` for output directories, with `LC_ALL=C`. The builds with debug info can change digest with the build path.

```bash
set -euo pipefail
export LC_ALL=C
export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?choose a lock owner}"
export EXCLUSIVE_TITLE="Wavefront coverage check"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5219
lock=$HOME/buster-fast-bench/exclusive.sh
mkdir original
git -C "$BUSTER" archive c4a534a185ea4eca1fbf01f8c434d9a0bfcb1151 \
    'src/buster/compiler/c_wavefront*' src/buster/compiler/host_isa.h \
    tools/wavefront/wf_cc.c tools/wavefront/wf_cc_start.c tools/wavefront/wf_driver.c | tar -x -C original
cp -R original probe
cp -R original l2
(cd probe && git apply -p2 "$RECORD/counts.patch")
(cd l2 && git apply "$RECORD/l2.patch")
(cd original && "$lock" timeout 90 $HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o ../control)
(cd probe && "$lock" timeout 90 $HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o ../counts)
(cd original && "$lock" timeout 90 $HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -g -Isrc tools/wavefront/wf_driver.c -o ../stages -lm)
(cd l2 && "$lock" timeout 90 $HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -g -Isrc tools/wavefront/wf_driver.c -o ../l2driver -lm)
sed 's|\$root/stages|$root/l2driver|g' "$RECORD/stages.sh" > l2.sh
for name in sqlite3 raddbg radbin lnk shell lua33 musl1336; do
    echo "=== $name ==="
    bash "$RECORD/census.sh" "$name"
done
for name in sqlite3 raddbg radbin lnk shell; do
    bash "$RECORD/stages.sh" "$name"
    bash l2.sh "$name"
done
for name in musl1336 lua33; do
    bash "$RECORD/syscalls.sh" "$name"
done
```

All results above came from separately locked invocations. These are exploratory checks. No independent run-to-run variance or per-invocation process snapshots were recorded for the first series. Fixture paths in the diagnostic and provenance logs use `$CORPUS` and `$FIXTURES` for the two roots called `c` and `fixtures` in the shell scripts. All numeric results are unchanged. Verify the record with `sha256sum -c SHA256SUMS` from this directory.

### Excluded run

I excluded a later optional repeat. At 09:17:14 UTC on December 17, the lock wrapper ran one SQLite compile after its wait was interrupted, while another job still held the lock. Any measurement overlapping that moment may have seen interference. The included series had already finished.

### Source attribution

The observation patch is for this study only and includes source context from the linked buster commit under its original terms (Apache-2.0 WITH LLVM-exception, copyright 2026 David Gonzalez Martin). No binaries or fixture sources are included.

---
Agent session: 6b239f91-e05c-83eb-a919-9f7dbc32005b (OpenAI Codex session ID, no share URL is exposed)
Model: OpenAI / GPT-6
