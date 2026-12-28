# Work removed from K-Emit on SQLite

[Buster #5993](https://github.com/buster14a/buster/issues/5993) • [PR #6571](https://github.com/buster14a/buster/pull/6571) • December 27, 2026

**K-Emit fell from 15.72 to 11.06 million sampled user cycles per SQLite compile, down 29.7%.** The two revisions emitted the same 229,008 operations. That is **68.64 to 48.28 cycles per output op**. The largest saving was sizing the op buffers and the frame. Only 608 of 228,485 input rows needed individual stack checks.

One placement of the production `buster-opt -O2`, fresh processes, CPU 2 under the Ryzen 7 9700X lock. The [symbol receipts](profile/README.md) include all six hardware events. The [replay guide](REPLAY.md) covers the builds, inputs, checks and perf commands. The encoder and relaxation budget belong to the separate part of #5993.

| Revision | Commit | Tree |
| --- | --- | --- |
| Merge base | [`44984253b`](https://github.com/buster14a/buster/commit/44984253b78fc8c52df1d770e010955903999858) | `0413da480d46049b1fbdde23e3a4531d470b95b9` |
| PR head | [`c33ce4333`](https://github.com/buster14a/buster/commit/c33ce43333341ccb471ef68c267d802968b35ec0) | `c688206ea9bb4611fffd052781365911fb56bc14` |

The [December 22 profile](../wavefront-opt-stage0-5520-2026-12-22#4-where-the-compiles-cycles-go) attributed 16.2 M user cycles to K-Emit on an earlier compiler. The original issue's 18.5 M came from time stamps around the stage, including kernel work. This comparison uses each revision's own executable and the same SQLite input, `14a3058d7a4e2831`. Both the driver and the number of ops have changed since that earlier record. All ratios here use the new pair.

## Where the cycles went

Samples inside the full compiler, 360 runs of each arm, period 120,011 user cycles. Instructions and missed branches were sampled separately over 300 runs per arm. The [address ranges](profile/windows.tsv) cover the indicated loops and their immediate setup. The first nine rows are disjoint, with `wf_ke_one` inlined into `wf_ke_ops`. The final row checks the specific function to which the alloca condition moved.

| Part | Base M cycles | Head M cycles | Base K branch misses | Head K branch misses |
| --- | ---: | ---: | ---: | ---: |
| Check whether the function is supported | 0.512 | 0.001 | 4.1 | 0.0 |
| Size the stream and frame | 2.730 | 0.362 | 53.6 | 3.7 |
| Find indirect branch stubs | 0.297 | 0.041 | 2.0 | 0.6 |
| Search incoming edges | 1.019 | 0.083 | 13.0 | 1.2 |
| Enter op runs, classify and copy batches | 3.187 | 2.828 | 44.3 | 40.4 |
| Rest of `wf_opt_emit_func` | 3.327 | 3.456 | 46.0 | 50.8 |
| Rest of `wf_ke_ops`, including expansion | 3.353 | 3.114 | 46.8 | 47.4 |
| `wf_ke_copies` | 1.220 | 1.087 | 15.4 | 18.7 |
| Other K-Emit helpers | 0.074 | 0.084 | 1.0 | 1.6 |
| **K-Emit** | **15.719** | **11.056** | **226.2** | **164.5** |
| `wf_b2_soa_match` | 10.832 | 10.796 | 190.7 | 186.5 |

The size range accounts for about half the saving, the incoming search another fifth. A hardware sample can land after the event. In particular the 0.041 M in the indirect range include the guard even though the body now runs zero times. Moving code can change neighboring bins. Treat small shifts such as the ones in `wf_ke_copies` or K-Match cautiously. The copy resolver's algorithm did not change.

## Why the work could go

The [emitter](https://github.com/buster14a/buster/blob/c33ce43333341ccb471ef68c267d802968b35ec0/src/buster/compiler/opt/x86_64/emit.c) receives a function allocated by [B2](https://github.com/buster14a/buster/blob/c33ce43333341ccb471ef68c267d802968b35ec0/src/buster/compiler/opt/b2_soa.c). A separate count build recorded 1,692 functions, 45,481 reachable blocks and 228,485 physical ops before expansion. The stage must know the stack requirements before it emits the prologue. It still has to examine every header.

| Work on the same input | Base | Head |
| --- | ---: | ---: |
| IR rows checked again for over-aligned locals | 295,469 | 0 |
| Iterations in sizing, 1 row then up to 16 | 228,485 | 15,109 |
| Rows considered individually for stack space | 228,485 | 608 |
| Blocks examined for indirect branches | 45,481 | 0 |
| Successor IDs tested for single-predecessor targets | 190,040 | 0 |
| Parameter prefix scans | 3,384 | 1,692 |
| Edge move requests | 50,013 | 22,356 |
| Edge operations actually requested | 647 | 647 |
| Op runs, including empty ones | 95,494 | 39,194 |
| Empty op runs | 56,300 | 0 |
| Four-row stores in the plain copy loop | 86,423 | 53,637 |
| Valid rows loaded by that loop | 239,067 | 146,628 |
| Expansion dispatches | 47,254 | 47,254 |
| **Final ops** | **229,008** | **229,008** |

1. **Check fixed locals where B2 already sees them.** K-LiveDCE records all alloca opcode bits. K-Match checks the alignment of the 894 fixed locals including dead ones. Liveness still controls frame allocation. The initial parameter-limit refusal still wins over an excessive alignment.
2. **Size from the headers.** Four bounded loads, two `vpermt2q`, a `vpermt2d` and a `vpermt2b` bring together the first word of each row and look up its flags. Masked `vpaddd` counts the old 0, 1 or 3 expansion units. `vptestmd` and `tzcnt` select just the stack-sensitive rows. Their arithmetic still accounts for outgoing copies, the minimum stack-argument width, wide conversions, varargs and the frame limit. A width-16 parameter is detected by its two header bytes. A table comparison across all 128 opcodes found the same 61 expansions and the same weights. The five stack-sensitive opcodes are `STK_ARG`, `COPY`, `MEMCPY`, `WIDE` and `VA_START`. Inactive rows are masked off for the count, and a zero header cannot be that parameter.
3. **Use control-flow facts.** K-RA creates moves only for live phis. None of the 28,944 single-predecessor blocks had phis. There were 27,657 matched incoming edges and none carried a move. With no indirect targets or no moves a computed goto cannot need a stub. A single critical conditional edge still falls through, and two critical edges still put the taken one's moves in a stub. Only two of 19,117 conditional branches on this input had either critical edge, so synthetic tests matter here.
4. **Skip stores with no useful prefix.** In 32,786 batches the first op went straight to expansion, including functions where wide values or masks require checking each op. Skipping those stores avoids issuing 2,098,304 bytes of stores in the copy loop. That is an instruction-level count. It gives no direct measure of DRAM traffic. The four-slot capacity check remains before either path. For a short plain run, a zero-filled inactive lane classifies as NOP and terminates the run.
5. **Leave unused label capacity alone.** The stage used 46,098 labels out of 365,143 reserved. All reachable blocks receive a position. When there are unreachable blocks their initial positions remain zero, as do newly allocated labels. Op and label capacities, arena consumption and the order seen by the encoder are unchanged.

## Complete driver at this placement

The [counter medians](profile/medians.tsv) come from `perf stat` on 31 alternating pairs per set. Every event reports 100% scheduled. Driver and stage counters are separate observations. Sampling adds overhead and whole-process statistics also include work in library routines.

| Median per fresh compile | Base | Head |
| --- | ---: | ---: |
| User cycles, M | 188.392 | 184.152 |
| Instructions, M | 394.270 | 379.615 |
| Branches, M | 54.482 | 51.247 |
| Branch misses, M | 2.570 | 2.502 |
| Kernel cycles, M | 10.563 | 10.680 |
| Minor faults | 1,000 | 1,000 |
| Instruction-cache tag misses, M | 22.850 | 22.362 |
| Op-cache misses, M | 35.190 | 34.524 |
| L2 data misses, K | 519.3 | 513.3 |

User cycles fell 2.25% and instructions fell 3.72%. The separate user/kernel set also shows fewer user cycles, 188.87 to 184.92 M. The difference in whole-driver cycles need not equal the sum of changes attributed by IP.

Using the [542,541 body-token reference](../wavefront-semantics-6202-5564-2026-12-26/events.tsv) for that corpus hash, the complete driver's medians give 726.7 to 699.7 instructions per token, 4.737 to 4.611 branch misses per token, and 2.09 to 2.06 instructions per user cycle. The varied periods below put K-Emit at 66.4 to 39.3 instructions per body token and 2.29 to 1.93 instructions per user cycle. As a scale check, one dispatch slot per retired instruction and eight slots per cycle would give 4.51 to 2.67 M cycles for that instruction mix. Fusion, multi-op instructions and stalls limit that model. The measured cost includes all three effects. The stage samples put branch misses at 0.417 to 0.303 per token. At the project's 25.6–35 cycle range that is 5.79–7.92 M versus 4.21–5.76 M cycles of branch pressure. This estimate overlaps execution and memory latency and cannot be added to them.

The stage's instruction-cache tag, op-cache and L2 data miss samples fell from 1.354 to 1.138 M, 2.068 to 1.550 M and 10.6 to 9.2 K respectively. These events count requests, not bytes. The two largest symbols together went from 65.4 to 63.7 KiB and still exceed the 32 KiB L1 instruction cache. Only part of that code is hot. These observations leave expansion and the control flow among short runs as plausible next places to measure. There is no K-Emit budget in #5993.

## Sensitivity to the sampling interval

Sampling every 570,007 instructions [estimated](profile/parts.tsv) 37.39 M instructions in K-Emit on the base and 21.52 M on the head. The same event period can repeatedly land on the same addresses in a deterministic compile. To check for this effect I made [96 more recordings](profile/vary.log) with different periods and two compiles per side in each recording. Weighting each hit by its own period gives the following [estimates](profile/instructions-varied.tsv) from the [per-period samples](profile/vary.tsv).

| Millions of retired instructions per compile | Base | Head | Decrease |
| --- | ---: | ---: | ---: |
| K-Emit | 36.041 | 21.345 | 14.696 |
| K-Match symbol | 20.085 | 19.866 | 0.219 |
| Driver, sampled | 394.206 | 379.507 | 14.700 |
| Driver, `perf stat` median | 394.270 | 379.615 | 14.655 |

All 96 recordings put fewer instructions in K-Emit on the head. I use **14.70 M fewer instructions** as the stage estimate. It agrees more closely with the independent whole-driver reduction than the fixed period's 15.88 M. The stage and driver results come from different measurements. Small differences between the rows can reflect changes outside K-Emit as well as sampling error. This check is for retired instructions only. The cycle estimates above use the original cycle samples.

## Byte identity

- The default vector gates compared the release drivers on **1,837 objects at each of `-O0` and `-O2`**, including 241 value fixtures. No object differed. All 14 default gates passed across two invocations. The first stopped at the RAD link for missing X11 development symlinks. Supplying them fixed the environment, and the remaining gates ran with the same source. The optimizer matched 41,868 functions on 3,197,196 inputs. ASan, UBSan and LeakSanitizer passed.
- A separate build wrote the emitter's result before any encoding. The [eight corpora](checks/corpora.txt) gave **1,594 translation units, 7,702 functions, zero K-Emit refusals and 1,576,447 operations** per mode. Both objects and streams matched byte for byte with and without `--opt-verify`, comparing each mode to itself. The 27,752,856 stream bytes per mode include the frame, capacities, arena usage, op data, block labels, label positions, constants, switch tables and entries. The SHA-256 of the sorted object hash list is `97aebb4bac0741b4ed024bf92410d4d7e6c37650d4d4ddb25d79629544a7ca3e` on all four runs. See the [comparisons](checks/comparisons).
- [Additional target checks](checks/march.tsv) with `--opt-verify` compared `x86-64-v3`, `x86-64-v4` and `znver5`. Each target produced 1,589 identical objects per arm and five identical failures. Both drivers reject the FMA assembly in musl's `fma.c` and `fmaf.c` and vector conversions in the RAD debugger, radbin and lnk units under these flags. All five produce matching objects in the default comparison.
- [Synthetic emitter checks](kit/exercise.c) compared 3,072 conditional edge cases and 33,792 batches, including 17,891 refusals with restricted buffers. The original implementation, the head and the head on the AVX2 host path wrote the same bytes, including the refusal text. The B2 tests also check every tail from 0 to 33, stack-argument and parameter sizing, frame-bias adjustment and a dead over-aligned local.
- The [hosted PR run](https://github.com/buster14a/buster/actions/runs/52173656892) passed on `22a95ad5321bc102f9ee048e9598ae31f372b9cd`, with first parent `efa06771c645c3a8c8e7e46de0f3f26d1d9bf397` and second parent `c33ce43333341ccb471ef68c267d802968b35ec0`. The [host comparison](https://github.com/buster14a/buster/actions/runs/52173656892/job/161334813896) reported 56 `-O0` objects, 29 `-O2` objects and 16 diagnostics identical between Zen 5 and AVX2. [Execution and sanitizer checks](https://github.com/buster14a/buster/actions/runs/52173656892/job/161334813902) passed on that integrated revision.

## From the samples to the estimates

The [six events](profile/events.tsv) each have a recording log, symbol hits for the whole driver and per-address K-Emit hits. For cycles these are [cycles.log](profile/cycles.log), [cycles.syms](profile/cycles.syms) and [cycles.tsv](profile/cycles.tsv). The [reducer](kit/parts.c) checks the total of the nine K-Emit ranges against the symbol hits before producing [all part estimates](profile/parts.tsv). The [base](profile/census-base.tsv) and [head](profile/census-head.tsv) work counts came from separate untimed builds. [Whole-process readings](profile/stat.tsv) are independent of sampling.

The earlier [selected counts](profile/selected-census.tsv) and [part extract](profile/selected-parts.tsv) agree with the corresponding rows of those files. In the first extract the hit counts were recovered from rounded estimates, periods and run counts. They match the original samples exactly. The full gate logs are [the first run](checks/gates-1.log) and [the continuation](checks/gates-2.log).

## Placement qualification

**Both sweeps are within the 1% gate.** `wf_bench --sweep` timed the whole `buster-opt -O2` driver on eight corpora at eight placements, once for the PR's own pair and once for GitHub's integration revision. Both ran on after the Codex session that started them had stopped, and were read with `wf_bench --sweep report` on December 28.

| Corpus | PR pair, mean | PR pair, slowest | Integrated pair, mean | Integrated pair, slowest |
| --- | ---: | ---: | ---: | ---: |
| sqlite3 | 0.9757 | 0.9787 | 0.9744 | 0.9752 |
| shell | 0.9786 | 0.9804 | 0.9781 | 0.9807 |
| lua33 | 0.9880 | 0.9905 | 0.9872 | 0.9887 |
| musl1336 | 0.9946 | 0.9990 | 0.9959 | **1.0095** |
| ctest220 | 0.9929 | 0.9961 | 0.9916 | 0.9958 |
| raddbg | 0.9819 | 0.9834 | 0.9807 | 0.9831 |
| radbin | 0.9802 | 0.9836 | 0.9797 | 0.9823 |
| lnk | 0.9793 | 0.9818 | 0.9787 | 0.9813 |

- PR pair: `44984253b` and `c33ce4333`, manifest `5d2cec78acd09d7b`, [report](sweep/report.md), [samples](sweep/raw).
- Integrated pair: `efa06771c` and `22a95ad53`, manifest `d501f30091d0c1b0`, [report](integration/sweep/report.md), [samples](integration/sweep/raw).

musl1336 at pad 1584 of the integrated pair is the one cell of 128 above 1. It ran all 25 rounds and stayed under the 1.01 that asks for a retest. The integrated sweep's largest spread between copies of main's own driver was also on musl1336, 3.09%, and the same pad read 0.9944 in the PR pair.

## Trials that led to the patch

These are exploratory: one placement, 180 compiles an arm, two arms a hold, period 120,011 user cycles. Compare a trial with the other arm of its own hold first. [All twelve](profile/trials.tsv), with [logs and K-Emit symbols](profile/trials).

| Trial | Built on | Change | K-Emit, M cycles |
| --- | --- | --- | ---: |
| `needs` | merge base | size the stream from headers in batches | 12.85 |
| `edges` | `needs` | skip the search of edges into blocks without phis | 12.05 |
| `lead` | `edges` | find where a run of plain ops ends, first version, kept | 11.25 |
| `stop` | `edges` | the same, second version, dropped | 11.66 |
| `pending` | `stop` | track pending register copies while the group is built, dropped | 11.95 |
| `outline` | `stop` | `wf_ke_one` out of line | 11.51 |
| `short` | `lead` | `wf_ke_one` out of line | 11.31 |
| `foldcall` | `short` | handle calls together with argument setup, dropped | 11.42 |
| `fixed` | `short` | place reachable labels directly | 11.25 |
| `lean` | `fixed` | a further simplification | 11.25 |
| `inline` | `lean` | `wf_ke_one` inline again, kept | 11.14 |
| `compact` | `inline` | skip the four-op load and store when the first op needs expansion, kept | 10.98 |

Two ideas did not pay. Tracking pending copies made `wf_ke_copies` cheaper and its callers dearer by more. Folding calls into argument setup gained nothing. The trials' sources were lost with the session's workspace, so the changes are described from its notes and the order of its file copies; `lead`, `fixed` and `lean` are the least certain. Only the last state was committed.

## With main and the open pull requests that touch K-Emit

On December 28 the patch was compared again on newer code: `main` at `653e79c27` and three open pull requests that change the same files. For each, the base is that revision and the head is the same with this patch merged in.

| Base | Merge | Objects compared, each mode | Emitted ops, each mode | Result |
| --- | --- | ---: | ---: | --- |
| `main` `653e79c27` | clean, tree `0a6bfd4aa` | 1,594 | 1,576,419 | identical |
| #6525 `814cf3b4d` (aggregate promotion) | two conflicts, resolved in [this patch](integration/later/onto-6525.patch), tree `f1e48bc0c` | 1,594 | 1,540,722 | identical |
| #6609 `f226b1e70` (computed gotos) | clean, tree `0ccb1bf56` | 1,594 | 1,576,419 | identical |
| #6603 `86c0dd739` (unwinding) | clean, tree `384c1bd98` | 1,594 | 1,576,419 | identical |

Objects and emitter streams were compared with and without `--opt-verify` ([hashes](integration/later/comparisons.tsv), [revisions](integration/later/pairs.txt), [script](kit/pair.sh)). B2's self-test passed under ASan, UBSan and LeakSanitizer on both sides of all four. As a control, `main` against #6609 does show differences. These runs were in a cloud container with an Intel AVX-512 processor and Clang 23.1.8. They say nothing about speed, and `wf_gates` was not run on these four.

The conflicts with #6525 are only neighbours in the text: `wf_ke_results` stands where `wf_ke_places` changes its parameters, and both add calls to B2's self-test list. The patch keeps all of them, and its added and removed lines in `emit.c` are the ones of `c33ce4333`. The first session found that an earlier head of #6525 (`a53284bb0`) failed B2's self-test under UBSan with and without this patch, because Clang reads eight bytes before a JIT page to check the function's type. #6525 has since fixed that itself in `814cf3b4d`.

The first session also ran the 14 default gates and the comparison above on `22a95ad53`. It reported that all passed, but those logs were lost with its workspace. The [hosted run](https://github.com/buster14a/buster/actions/runs/52173656892) covers that revision.
