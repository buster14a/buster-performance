# How far can independent function bodies take Wavefront?

**Research handoff, 2026-12-28. The real eight-core ceiling remains unmeasured.** [#5863](https://github.com/buster14a/buster/issues/5863) and [#5864](https://github.com/buster14a/buster/issues/5864) are still parked. [#5226](https://github.com/buster14a/buster/issues/5226) depends on both. No issue was claimed, no compiler code changed and no shared benchmark ran. The ordinary driver remains untouched. Its ≤1% comparison against any future implementation is open.

[Review responses](#review-dispositions) · [Remaining work after approval](#ordered-work-after-approval) · [Reproduction](#reproduce-the-research) · [Expected output hashes](expected.sha256)

| What the research establishes | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Retained definitions independently lowered from C | 2,293 | 558 | 1,592 |
| Complete object matches, 7 lowering orders × 3 tile sizes | 21/21 | 21/21 | 21/21 |
| Layout or relocation retries in a shuffled run | 6 | 2 | 1 |
| Earlier encoding-only checks, 6 orders × 3 tile sizes | 18/18 | 18/18 | 18/18 |
| Historical cold upper bound, 8 lanes, free publication, exact set | 1.403× | 1.299× | 1.442× |
| Same bound with caller completion and 256 slots | 1.337× | 1.275× | 1.442× |
| Historical simulation, 7 workers + 1 coordinator, 500 ns, completion hints | 17.96% less time | 19.50% less | 24.71% less |

The [independent lowering experiment](ISOLATION.md) at [560d650c9](https://github.com/buster14a/buster/tree/560d650c9f636f49f7e87ac10687f62c8c5779d1) takes a private Linux copy-on-write image per job. It invokes the unchanged C lowerer, assigns symbols as definitions become eligible, and seals a complete ELF **before the reference compiler starts deferred lowering**. Only one body executes at a time. This tests the dependency boundary on three specific inputs. The research tool would be far too expensive as a production fast path.

The [earlier object study](observation/README.md) at [e03e5b4b8](https://github.com/buster14a/buster/tree/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f) freezes 13 declaration tables, checks a versioned reader and re-encodes serially lowered operations. The [scaling study](ONLINE.md) verifies online scheduling, estimates replay pressure and gives conditional upper bounds from historical Zen 5 measurements. No timing comes from the local prototypes.

The [bounded publication tests](WINDOW.md) matched the whole object and walk in 135 cases. The [diagnostic tests](GUARDS.md) matched the first required error in 240 cases, even though the first private failure selected the wrong job 84 times. The [12 optimized controls](GUARDS.md#the-optimizing-driver-takes-a-different-path) used a different worklist. They establish stock parity only. [Offline schedules](ONLINE.md#checking-how-close-the-bounds-are) show how closely an ideal scheduler with advance knowledge can approach the bounds.

**Recommendation** — After approval, use the existing ready walk for publication. Test a one-thread reader that bypasses locals for lazy file-scope parsing. Price selective preparation against repeated private parsing. Preserve pending TLS relocation occupancy, first-use visibility and data alignment. Isolated lowering with an empty TLS relocation buffer lost **21 bytes** in `ui_push_squish`. A [two-function reproducer](observation/fixture/tls.c) catches that error. With a 500 ns publication cost in the historical model, waiting for committed parents cannot meet both targets on two inputs. Price a wider name scan as a hint. Reserve enough space for the next job to finish.

## Start with one core

The [independent check of the December 27 placement sweeps](FASTPATH.md) reproduced every published ratio from 35,904 samples. In the reviewed ready-set build, 1% of mean unoptimized compile time was **348 / 98 / 126 µs** on the three inputs. Just 25 µs of fixed overhead would exceed 1% on a fourth corpus, c-testsuite. The reviewed binary predates the merge used for isolated lowering. This establishes the scale of the gate only.

The [December 26 measurement](https://github.com/buster14a/buster-performance/tree/a4962dd3ba6c0fbb0a9389ede396a764739ed007/docs/measurements/wavefront-4961-strict-10x-2026-12-26) at compiler `1ddb37ed` is a separate, newer check. Each RAD input is one unit in a fresh process. Values below come from the native rows of `tables/{costs,metrics,stages}.tsv` and `LIMITS.md`. The stage counts rescale instrumented user cycles to the plain total. PP means one preprocessed token position.

| Measured on 9700X | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Cold time, ms | 35.536 | 10.004 | 12.820 |
| Total / kernel, million cycles | 197.16 / 29.65 | 55.42 / 8.11 | 71.11 / 9.37 |
| User instructions / PP | 135.10 | 131.51 | 138.30 |
| User IPC | 3.06 | 2.83 | 2.68 |
| Mispredictions / PP | 0.348 | 0.452 | 0.556 |
| Code covering 90% of samples, KiB | 142.1 | 149.6 | 146.3 |
| Op cache / decoder dispatch events per PP | 137.34 / 17.92 | 137.21 / 22.75 | 144.82 / 28.16 |
| Data L2 requests / hits per PP | 1.55 / 1.37 | 1.31 / 1.12 | 1.39 / 1.18 |
| Read through file scope, million user cycles | 96.11 | 30.89 | 33.85 |
| Body + encode, million user cycles | 65.44 | 15.03 | 25.93 |

At 25.6–35 cycles per miss, branch exposure is 8.9–12.2, 11.6–15.8 and 14.2–19.5 cycles/PP respectively. This overlaps measured work. Adding it to instructions/IPC would count stalls twice. The sampled code footprints exceed 32 KiB L1I. They do not measure simultaneous residency or the extra cost of an overlay. Keep the hot call signature and check generated instructions and cache events.

If **all** body and encode user cycles divided by eight while everything else stayed fixed, total cycles divided by (total minus 7/8 of that stage pair) gives 1.409×, 1.311× and 1.468×. This deliberately includes eager bodies and the final flush. There is no separate encoder dividend. Do not mix these stage weights with the older schedules below.

## What the actual job traces allow

[December 17 data](https://github.com/buster14a/buster-performance/tree/a4962dd3ba6c0fbb0a9389ede396a764739ed007/docs/measurements/wavefront-moonshot-b-census-2026-12-17) at compiler `bbaa943b`, same host. [replay.c](replay.c) uses the median of five intervals for each job, including any encoding inside it. The edge audit supplies graph structure only. It reproduces **every recorded ID and pass** from roots and edge sets by descending definition ID and wrapping when the pass ends. The walks cover 17,980 unique caller–callee pairs. The historical data has no labels distinguishing every root's cause.

| Quantity | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Roots / jobs / productive passes | 133 / 2,324 / 5 | 68 / 615 / 4 | 109 / 1,644 / 3 |
| Recorded stock cold ms | 34.573 | 9.745 | 12.221 |
| Sum of job medians, ms | 11.346 | 2.560 | 4.280 |
| Remaining time, ms | 23.227 | 7.185 | 7.941 |
| Largest job / first-parent chain, % of jobs' time | 8.78 / 22.59 | 9.18 / 17.94 | 5.72 / 7.50 |
| Ideal 8-way work bound, whole compile | **1.403×** | **1.299×** | **1.442×** |
| Release after ordered parent publication, whole compile | 1.213× | 1.194× | 1.306× |
| Release at first recorded parent's finish, whole compile | 1.312× | 1.266× | 1.441× |
| Release at any recorded caller's finish, whole compile | 1.312× | 1.266× | 1.441× |

For stock time T, traced work W and modeled makespan M in ms, modeled time is T − W + M. Divide invariant ticks by 3.800 million per ms. Work alone requires M ≥ W/8 and M ≥ the longest job at fixed durations. Only the first-parent policy also requires the recorded chain. Other callers can release the same target. Remaining time includes startup, front end, eager work, traversal, final flush, output and kernel time. T and W came from different runs. Instrumentation, frequency and workload drift limit precision. These are **conditional estimates**, with no universal compiler speed limit implied.

The issue amendment quotes 1.34/1.44, 1.30/1.33 and about 1.49 for discovery / advance knowledge. Those larger scenarios credit a broader stage share. The trace budget above credits only intervals that move. It reproduces the original unrestricted eight-lane phase ratios for prefix, first parent and known set to rounding. An eight-lane schedule with the exact emitted set and a zero-cost scan saves only another **1,704 / 193 / 5.5 µs** over any-caller completion for the same longest-first rule. That difference is the entire allowance for scanning and extra work under this comparison. A proposed 150 µs scan alone would lose on lnk.

## What a bounded queue changes

`schedules.tsv` covers 1/2/4/8/16 equal-speed lanes, with 16, 64, 256 or effectively unlimited (8,192) slots. A slot stays occupied from dispatch through ordered publication. Reserve the last slot for the next serial job if it has yet to start. A cap on slots does **not** bound bytes. The unconstrained any-caller eight-lane runs peak at 1,494 / 325 / 1,556 outstanding jobs.

- `prefix` waits for the recorded parent's publication. `parent` accepts its completion. `any` takes any recorded caller's completion. `oracle` knows the final reachable set. These four pick longest by tokens with serial ties.
- `cursor` takes the same hints as `any`, picking the next ready definition in reverse circular order from the last published ID. `mixed` switches from longest to cursor at half occupancy. Worker order has no authority over publication.
- This first model uses the eventual sequence to break ties and reserve progress. The [independent online replay](ONLINE.md#online-scheduling-without-the-next-serial-id) derives publication from committed state and reproduces all matching cursor rows. The historical schedules omit invalidation, wrong hints, queue traffic, first touch and capacity spills.

| Simulated phase speedup, 256 slots | 1 | 2 | 4 | 8 | 16 | 8 longest-first, any caller |
|---|---:|---:|---:|---:|---:|---:|
| RAD Debugger, cursor | 1.00 | 1.69 | 2.23 | 2.52 | 2.47 | 2.17 |
| radbin, cursor | 1.00 | 1.93 | 3.38 | 5.06 | 5.40 | 4.97 |
| lnk, cursor | 1.00 | 2.00 | 3.63 | 5.26 | 5.54 | 4.43 |

At 64 slots the RAD Debugger cursor achieves only 1.64×, against 1.76× longest-first. A small fixed window can lose the desired gain. Sixteen equal-speed lanes are an optimistic control for SMT. Even here 16 lose on RAD Debugger. Relative to eight physical cores, the 16-lane run would need a per-core aggregate multiplier above 2.04 / 1.87 / 1.90 under uniform sibling slowdown. The historical independent-process SMT measurements cannot establish that.

### Charge a coordinator to the eight cores

`coordinator.tsv` reserves one core, runs seven workers and serializes each next publication after both job completion and previous publication. It sweeps **assumed** service times from 0 to 2,000 ns. At 500 ns, 256 slots and cursor priority, the following headroom remains before either 2× phase or 15% cold reduction fails.

| Model only | Phase | Cold ms | Cold reduction | Additional exposed cost allowed | Five separate timing columns, cold reduction |
|---|---:|---:|---:|---:|---:|
| RAD Debugger | 2.21× | 28.365 | 17.96% | 535 µs | 17.77–18.55% |
| radbin | 3.88× | 7.845 | 19.50% | 438 µs | 19.40–20.41% |
| lnk | 3.40× | 9.202 | 24.71% | 880 µs | 24.62–25.29% |

Slack in ms is min(W/2 − M, 0.85T − (T − W + M)) for added critical-path cost charged to both tests. Negative means a miss. `runs.tsv` varies job times using each original column and holds the stock reference fixed. These ranges describe sensitivity across runs. Slower publication changes dispatch order, so the sweep can be nonmonotone. At 1,000 ns, RAD Debugger falls to 1.95× on the phase. At 500 ns, waiting for the committed prefix with longest-first priority gives 12.49%, 14.61%, 13.97% cold savings and misses all three cold targets.

Seven additional workers costing 0.28 M cycles each at an illustrative 5.5 GHz would use 356 µs if fully serialized, leaving just 82 µs on radbin for everything else in the 500 ns example. Overlap changes elapsed time, never the CPU charge. Measure it. No costs above are measured worker prices.

## Snapshot and fragment contract

Source references below use [e03e5b4b8](https://github.com/buster14a/buster/tree/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f). The older issue's `c_wavefront_lower.c` references now lead to `src/buster/compiler/lower.c`. [The later source review](ISOLATION.md#the-stock-traversal) covers the single-definition emitter and ready bitmaps added in #6564.

1. **Freeze declaration visibility.** [unit.c](https://github.com/buster14a/buster/blob/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f/src/buster/compiler/unit.c#L5159-L5177) enters deferred work before ELF construction. Keep `WfEngine*` direct. A snapshot identifies immutable pages and declaration versions, including absence, ordinary names, tags, type extras, linkage, signature, pack, and the definition clock. [wf_names_at_cold](https://github.com/buster14a/buster/blob/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f/src/buster/compiler/lower.c#L37603-L37635) currently rewinds later completions in reverse order. Represent that history in the reader. Pin the snapshot through the last reader. A generation check after a racy shared read cannot repair the race.
2. **Isolate lazy work.** [Scope suspension](https://github.com/buster14a/buster/blob/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f/src/buster/compiler/lower.c#L224-L263) overwrites live bindings and tags. Struct and prototype materialization still use it at lines 5554 and 35261. File-scope lazy parsing must bypass the body's local overlay. Give each job private undo, tag, temporary tile, parameter, signature/overflow, enum, structure/field, array, extra-type and member-cache state. Record reads and write preconditions. On unsupported work, spill or ambiguous identity, discard and replay at the serial cursor. Compare a coordinator-only reachable prepass with private lazy extensions. Eagerly materializing every declaration risks extra errors and changed numbering.
3. **Own the walk.** [The emitter](https://github.com/buster14a/buster/blob/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f/src/buster/compiler/lower.c#L37676-L37944) seeds aliases, kept names (including keep-all), C99 external definitions and named undefined symbols. Preserve forward and reverse walks, the current cursor and wrap, already-defined checks, packing, K&R parameter promotion, alignment and lazy parameter binding. A hint can authorize private work only. Retest eligibility after each commit. Keep a separate check-only pass with the original object mark, flush, rewind and first-error behavior. Never publish speculative diagnostics. A stale dependency invalidates derived hints as well as output.
4. **Publish one transaction.** Each worker owns label maps, mop storage, branch patches, private encoded text, local handles, ordered uses, literals, static data, zero-fill, data relocations, edges and diagnostics. Do not retain pointers into recycled tiles. On the coordinator, validate reads against the current source-position view before mutating anything. Preflight capacity. Intern symbols, literals, array types and local statics in serial first-use order. Remap local handles. Place sections with exact padding, rebase fixups and preserve relocation order, binding and addends. Keep weak, alias and external rules. Only then release storage and advance. On failure expose the first serial diagnostic alone.
5. **Account for batching.** [encode.c](https://github.com/buster14a/buster/blob/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f/src/buster/compiler/encode.c#L1503-L1558) batches across functions. A private flush per function may lose lane utilization. Include that loss, the final flush, label data and the existing [local text relocation fold](https://github.com/buster14a/buster/blob/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f/src/buster/compiler/encode.c#L1902-L1918) after layout. Preserve interposable, undefined and cross-section relocations. Reserve progress space in both slots and bytes. Use disjoint slices with proven lifetime or a separate destination. An overlapping move must never overwrite another live slice.

## Protocol fixture

[fragment.c](fragment.c) models six bodies with explicit effects. It tries 720 dispatch permutations × 64 early-execution subsets. Each subset runs against the same immutable view, then missing or stale work runs at the actual cursor. The roots are 4 and 1. Body 4 completes a declaration and discovers 3 before 1. Body 3 discovers 5 behind the cursor. Body 5 closes a cycle. Body 2 checks errors only. Body 6 is an erroneous false hint. The expected publication order is 4, 3, 1, 5.

All **46,080** outputs matched the no-speculation object state, with 46,080 stale retries in aggregate. Three diagnostic checks passed. For a fully speculative run, GNU as packaged the generated machine bytes, weak alias, first-use symbols, deduplicated literal references, static data, BSS and relocations. The entire ELF matched independent [serial.s](serial.s) by `cmp` with SHA-256 `4c933d7af9ec3a9446a448e58c36d51b63b5ecdceb6ad578cc8593b23cc54040`. Both C tools passed ASan and UBSan, and the tables reproduced byte for byte. Reproduce these comparisons with `make history`.

This fixture tests one versioned dependency and a small effect vocabulary on one thread. The synthetic assembly is never executed. The separate [real-input experiment](observation/README.md) uses the compiler's ELF writer and actual RAD job traces. Both experiments leave synchronization, race freedom and fast-path timing open.

## Review dispositions

All seven [#5226 comments](https://github.com/buster14a/buster/issues/5226) preceding this handoff are covered below. The [#6564 review follow-up](ISOLATION.md#follow-up-on-the-review-of-6564) also checks refresh of both ready sets across 24 cases. These responses document evidence and outstanding tests. They do not imply approval to resume implementation.

| Review | Disposition |
|---|---|
| [Pre-scan, ready bits, tails, lazy parameters](https://github.com/buster14a/buster/issues/5226#issuecomment-7801633660) | [Scanned packed tokens](observation/README.md#discovery-and-publication). Identifier closure covered all retained jobs with 60 / 50 / 60 extras. A calls-only scan missed hundreds. One bitmap takes up to 1,072 bytes. The new [stock walk](ISOLATION.md#the-stock-traversal) uses two plus a hash. Checked lazy lists separately. A shadowing fixture discards an erroneous speculation. Only the publisher authorizes output. Scan time still needs measurement. |
| [First wave and separate timing](https://github.com/buster14a/buster/issues/5226#issuecomment-7806954316) | Reconstructed all serial IDs and productive passes on both revisions. Compared committed, first-parent, any-caller completion and exact-set controls. Kept audit counts separate from timings. Start worker tests with two touched scratch areas. Call-site hints remain deferred per #5306. |
| [Encoding, layout and arenas](https://github.com/buster14a/buster/issues/5226#issuecomment-7807270744) | [Private C lowering and publication](ISOLATION.md) passed after preserving TLS occupancy and symbol visibility. Recorded flush and payload counts. [Tested a segmented arena model](ONLINE.md#pressure-from-actual-fragment-sizes). Charge encoding once. Measure compaction bandwidth on the target. Defer parallel ELF emission unless layout plus concatenation exceeds 1% of parallel wall time. |
| [Worker memory and critical path](https://github.com/buster14a/buster/issues/5226#issuecomment-7807324129) | Isolate first touch, faults, startup and tail. The historical 6.6 M kernel cycles include pipeline promotion and allocations. They cannot price a lightweight worker. |
| [Startup follow-up](https://github.com/buster14a/buster/issues/5226#issuecomment-7811839875) | The largest payload is 867,538 bytes before the declaration log. Separate output from per-worker scratch, reserve progress and test spill behavior. Compare serial provisioning with overlap during the front end, charging interference and CPU time. |
| [SMT sizing](https://github.com/buster14a/buster/issues/5226#issuecomment-7819022531) | Compared 8 and 16 equal-speed lanes. Even the current mop ring alone exceeds 20 KiB. Independent compiles cannot justify defaulting to logical CPUs. Keep the 8 versus 16 sibling comparison on the real host. |
| [Shared mutation audit](https://github.com/buster14a/buster/issues/5226#issuecomment-7820989627) | [Current audit](observation/README.md#what-has-to-be-immutable) found 1,020 / 465 / 806 suspensions including always-inline. Recorded transient swaps, tag changes, type and signature history, cache puts and the preamble dirty flag. [Tested private, selective and periodically refreshed declarations](ISOLATION.md#which-declarations-should-be-shared). Preamble reuse and non-RAD corpora need separate checks. |

## Ordered work after approval

1. Confirm scope and ownership first. Re-pin main, capture identical configuration, fixture and system-header hashes. Repeat the per-job audit separately from timing. Include failed, check-only and dead work, exact output sizes, first-use IDs, aliases, lazy side effects, diagnostics, largest job and chain. Trace a serial reference before changing the walk.
2. For #5863, compare direct serial, one-worker and shuffled completion with exact trace and byte comparisons. Exercise sparse graphs, recursion, chains, a giant body, duplicate hints, repeated redeclarations, shadowed tags, VLA/K&R, overflow, alignment, aliases, weak symbols and invalid code. Keep one thread free of pool startup, dispatch, extra allocation and indirect engine loads. Reject any fast-path regression over 1%.
3. Use current [object gates](https://github.com/buster14a/buster/blob/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f/docs/commands/wavefront-checks.md#the-corpora). Compare every unit against parent drivers at -O0 and -O2 with fixed date/time for parity, especially lnk. Run the full gates as well. The present inventory includes eight corpora, adding c-testsuite to the earlier seven. Use the [current sweep](https://github.com/buster14a/buster/blob/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f/docs/commands/wavefront-timing.md) with all eight selected, eight placements and four copies per build, including the prescribed retests. Keep clocks real for timing.
4. For #5864, measure creation, first and subsequent handoff, exit, spin versus futex at 1/2/4/8 physical cores. Compare ≤256 KiB pre-touched per worker against 2 MiB fresh with page policy recorded, including a no-huge-page arm. Avoid shared deferred closes or worker file mapping. Record elapsed, user and kernel cycles, faults, RSS and total core time. Apply its ≤0.28 M cycle go criterion and >1.4 M rejection for SQLite-sized work, with the middle range undecided.
5. Only after both prerequisites and permission to reopen #5226, run paired fresh-process Release comparisons under the shared 9700X lock. Include the coordinator in core counts. Measure 1/2/4/8 physical, then SMT control, across multiple schedules. Run race checks separately. Preserve runtime quality, C semantics, exact standalone objects and the default driver. Report per-input serial front end, readiness, waiting, invalidation, copying, merge, worker cost, memory, CPU time and whole elapsed time. Require ≥2× deferred and ≥15% less cold time on at least two inputs. Report the third regardless.

## Reproduce the research

[Object study build and checks](observation/README.md#reproduce-the-object-study) require the pinned toolchain and headers. [Online replay and bounds](ONLINE.md) run with the commands below. This source handoff omits captures and execution logs. The harness regenerates the data in the selected output directory and checks [model hashes](expected.sha256), [observer hashes](observation/expected.sha256) and [object hashes](observation/objects.sha256).

For the historical model alone, run `make history witnesses placements` here with GCC 14.2 and GNU binutils 2.44 on x86-64 Linux. In a checkout of buster-performance, the inputs are in the sibling records below. Elsewhere, point `D` at the [pinned sub1a directory](https://github.com/buster14a/buster-performance/tree/a4962dd3ba6c0fbb0a9389ede396a764739ed007/docs/measurements/wavefront-moonshot-b-census-2026-12-17/sub1a) containing `unity_1a.tsv` and `edges_1a.tsv`. [The two input hashes](inputs.sha256) are checked first. The reader expects these exact bounded fixtures, with assertions enabled.

```sh
D=../wavefront-moonshot-b-census-2026-12-17/sub1a
Q=../wavefront-6506-phase2-final-2026-12-27
out=$(mktemp -d)
make history witnesses placements D="$D" Q="$Q" OUT="$out"
```

For the additional online checks, run the [file-scope setup](observation/README.md#reproduce-the-object-study) and [independent lowering commands](ISOLATION.md#reproduce) first. Then return to this directory in the same shell. The `reads` target in `isolated` writes the job, edge and declaration-read tables used below.

```sh
make check D="$D" DATA="$study/refs/sealed" OUT="$out"
make check D="$D" DATA="$study/refs/sealed" OUT="$out/san" CFLAGS='-std=c17 -O1 -g -no-pie -Wall -Wextra -Werror -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all'
```
