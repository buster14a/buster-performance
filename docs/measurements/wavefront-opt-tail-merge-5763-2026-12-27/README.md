# Which allocated tails can Wavefront share? — buster#5763

**Drop the transform.** The strongest of the three rules shares short return blocks and preserves threaded dispatch. It removes 9,008 bytes of SQLite code with no added transfers. Its slowest compile placement missed the 1% gate on retest (1.0120). The six-workload runtime ratio is 1.00162, and one Lua placement regresses by 5.77%. Only 945 bytes of the return code removed from `mix1` duplicated another copy that ran. Broader sharing without extra jumps saves just 992 more bytes on SQLite, costs another 3.18 M K-Emit cycles and misses a runtime guard.

This is the qualification for [#5763](https://github.com/buster14a/buster/issues/5763) under [#5520](https://github.com/buster14a/buster/issues/5520). The [recount](steps.md#repeating-the-count-on-newer-main) at `560d650c9f636f49f7e87ac10687f62c8c5779d1` reproduced the two censuses and every choice made by the prototypes. All 164 optimized objects and 48 linked programs agreed with the original measurements. Main at `703deb72c` differs from the recount revision only in documentation.

The [census](census.md) distinguishes all functions in the dump from the code that actually reaches K-Emit. [Reproduction](steps.md) includes the pins, patches, build and run commands and checks on the raw data. The comparisons use `efa06771c645c3a8c8e7e46de0f3f26d1d9bf397` and, for the short rule, local trial `1b45a1f8d910cf140386799f34f48a8f5c8bb21b` reconstructed by the [patch](kit/best.patch).

## Decision criteria

Start with the strict `-O2` driver on a cold, single-core compilation of `sqlite3.c`. The denominator here is the 547,629 function-body tokens in this B1 dump. The 9700X can retire up to eight instructions per cycle and has 32 KiB of L1 instruction cache. All counts below are p0 medians in millions except the ratios. Per-token values use user events.

| Build | User cycles | Kernel cycles | Instructions | Insns/token | Missed branches/token | IPC | Instructions / 8 | Mispredict exposure at 25.6–35 cycles |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Base | 189.07 | 10.47 | 394.58 | 720.52 | 4.715 | 2.087 | 49.32 | 66.10–90.37 |
| Short returns | 189.28 | 10.38 | 395.29 | 721.82 | 4.696 | 2.088 | 49.41 | 65.83–90.01 |
| No extra hop | 193.67 | 10.38 | 398.80 | 728.23 | 4.896 | 2.059 | 49.85 | 68.63–93.84 |
| Extra hop outside loops | 192.94 | 10.36 | 398.61 | 727.89 | 4.894 | 2.066 | 49.83 | 68.61–93.80 |

`insns/8` is an optimistic throughput reference for this amount of work. Misprediction exposure overlaps other costs. Do not sum those columns. For the base, short, no-extra and extra-hop builds, Op-Cache misses were 34.94 / 35.54 / 36.12 / 36.05 M, and L2 data-cache accesses were 5.154 / 5.149 / 5.250 / 5.251 M. Both general passes execute about four million more instructions and miss about 0.1 M more branches than the base. A separate comparison with `ic_tag_hit_miss.instruction_cache_miss` measured 22.735 / 22.809 / 23.271 / 23.232 M L1I misses. The legacy `L1-icache-load-misses` alias counts undocumented event 0x81 on this CPU. [The timing guide](https://github.com/buster14a/buster/blob/efa06771c645c3a8c8e7e46de0f3f26d1d9bf397/docs/commands/wavefront-timing.md) explains why that event cannot establish an L1I effect.

[The current plan](https://github.com/buster14a/buster/issues/5520) sets `2f5b6515f` as the fixed reference at 227.6 M user and 24.3 M kernel cycles. It assigns B2 to #5620 (51.9 M measured, 43 M planned, 32–36 M floor), K-Emit to #5993 (16.2 M measured, no separate target) and the encoder to #5993 (3.0 M measured, 2.8 M planned). Kernel time was planned at 15.5 M with a floor of 2.5–4 M above 6.6 M. These are the plan's reference figures. The current base-to-trial comparison only charges the new work. It cannot claim earlier savings.

| Measured stage, M user cycles | Base | Short | No extra | Extra outside loops |
|---|---:|---:|---:|---:|
| K-LiveDCE | 19.901 | 20.071 | 20.045 | 20.032 |
| K-Match | 18.370 | 18.610 | 18.555 | 18.563 |
| K-RA | 28.141 | 28.291 | 28.665 | 28.525 |
| B2, all three together | 66.408 | 66.934 | 67.278 | 67.134 |
| K-Emit | 15.634 | 16.124 | 19.303 | 19.312 |
| K-Enc | 2.984 | 3.000 | 3.055 | 2.970 |
| K-RA + K-Emit | 43.791 | 44.392 | 47.976 | 47.855 |
| K-RA + K-Emit + K-Enc | 46.769 | 47.404 | 51.039 | 50.827 |
| Consecutive counter reads, summed once per function | 0.125 | 0.125 | 0.125 | 0.125 |

The summed cold user and kernel medians are **199.618 / 199.699 / 204.073 / 203.239 M**. The ratios to the base are 1.0004 [0.9990, 1.0018], 1.0223 [1.0210, 1.0235] and 1.0181 [1.0173, 1.0199]. Those are medians after adding the two counts from each process. The intervals bootstrap the 28 paired rounds in [the cold samples](compile/cold.txt).

The changes live in K-Emit, after K-RA has produced the layout. The direct changes to that stage are **+0.490 / +3.669 / +3.678 M cycles**. The older Sweep 3 row covered register allocation, frame and layout, with hypotheses of 18 / 28 / 35 M for O1 / O2 / O3. Even K-RA alone is around 28 M on this base. Comparing a half-million-cycle increment with an entire 28 M row would hide the cost already there. The current plan supersedes those hypotheses and explicitly defers #5763 until runtime shows a need. No part of the old row constitutes a new allowance.

All samples used the Ryzen 7 9700X under `exclusive.sh`, CPU 2 alone in its sibling list, performance governor. There are 28 rounds per counter group per build in rotating order, separate fresh processes with identical output checks. All 1,344 cold event readings and 448 [additional counter readings](compile/icache.txt) had 100% scheduled time. These are counting runs, without sampling. The [stage measurements](compile/stages.txt) use separate instrumented drivers with a pinned user-cycle counter, read via RDPMC around the calls for the 1,692 emitted functions. No overhead subtraction. The grouped rows are medians of sums. Treat the stage boundaries as diagnostics, since probes and binary placement also move the timings. The earlier plan sampled by instruction address and has different stage boundaries. A p0 counter comparison cannot settle the 1% throughput gate.

### Full compile sweep

The [eight-placement comparison](sweep/report.txt) used production `buster-opt -O2` at both revisions. The [placement check](sweep/build.log) found eight distinct page offsets per hot symbol on each side. The change also moved some functions relative to the base at the same pad. Use the whole sweep. A single address cannot separate compiler placement from the change.

The official `wf_bench --sweep` run interleaves main, head, head and main. Each arm uses two fresh files for four copies per build, each run twice in succession. Only the second run counts. For each placement compare the means of the four per-copy medians. A first pass may stop before round 25 only if the remaining samples cannot change the gate decision within the runner's bound. Ratios above 1.01 require another comparison with eight copies per build, whose result replaces the original. The gate uses the **slowest** placement of any corpus.

**The short rule fails the compile gate.** Both flagged cells were measured again. At pad 1,584, `musl1336` went from 1.0109 to **1.0120**. Its second main against main was 0.9983 with 0.69% spread among main copies. At pad 2,112, `ctest220` went from 1.0103 to 1.0006. No other cell needed a retest. Here are the final head / main ratios over the 64 cells, including the two replacements.

| Corpus | Mean | Slowest | Main again |
|---|---:|---:|---:|
| `sqlite3` | 1.0011 | 1.0057 | 0.9984 |
| `shell` | 1.0013 | 1.0052 | 0.9998 |
| `lua33` | 1.0023 | 1.0081 | 0.9999 |
| `musl1336` | 1.0012 | **1.0120** | 1.0015 |
| `ctest220` | 1.0022 | 1.0083 | 1.0008 |
| `raddbg` | 0.9999 | 1.0044 | 0.9986 |
| `radbin` | 1.0009 | 1.0088 | 0.9997 |
| `lnk` | 1.0008 | 1.0064 | 0.9989 |

The means are close to one. The one loss that persisted on retest is enough to rule this trial out for the default path. The [saved report](sweep/report.txt) includes the revisions, each placement and both controls. It can be [regenerated offline](steps.md#compile-throughput) from the 66 raw files.

## What each trial does

* **Short returns** (`fast`, [patch](kit/best.patch)). During K-Emit, look up an already emitted, complete 2–4-op block ending in `RET`. The 16-slot table uses a fingerprint of the preceding op only for the lookup. Compare every bit of both sequences in one masked AVX-512 comparison. A collision can lose a match. Keep the entry, potential fall-ins, blocks with incoming work emitted before their first op, page guards, blocks in cycles and protected functions. Require equal loop depth. Whole-block identity includes any call operations. For an eligible match, bind the branch label to the earlier copy. The separate audit checked K-RA’s call hazard from the virtual operations on every observed match. That audit runs outside the timing measurements. The shared epilogue includes the same frame and restores. No extra jump, prepass or scratch allocation.
* **No extra hop** (`zero`, [patch](kit/plan.patch), [planner](kit/plan.h) with `BUSTER_TAIL_EXTRA=0`). Group by destination, depth and the last two rows. Compare backwards four rows at a time, checking the target and heat class on a hit. Forbid outgoing edge moves on jump candidates, dispatch, irreducible functions, cuts inside argument packs or at a detached result, and several special expansions. A complete block with no possible incoming fallthrough or required incoming moves may alias a suffix label. Otherwise redirect a taken jump only to a suffix whose owner falls through to the common destination. Preserve the source prefix. The owner keeps its own incoming work before that label. Both may be entered through their original branches.
* **Extra hop outside loops** (`wide`, same planner with `BUSTER_TAIL_EXTRA=1`). Also allow a jump to a shared return or a jump to an owner that jumps again, only for equal-weight blocks at depth zero with neither block marked in a cycle. This measures the tradeoff if the issue's no-extra-jump condition is relaxed. It does not qualify as a no-extra-jump rule.

Keep the reference count separate from these transformations. The general planner has a finite table and chooses one owner and one cut per group. It can miss matches the short path finds. No trial equates different register assignments, frame offsets, widths, immediates or flags. [The independent audit](kit/check.h) verifies all observed choices with a scalar byte comparison and recomputes their heat and edge conditions.

## Encoded sizes

| Unit | Base `.text` bytes | Short | No extra | Extra outside loops |
|---|---:|---:|---:|---:|
| SQLite | 905,909 | 896,901 (−9,008) | 895,909 (−10,000) | 888,357 (−17,552) |
| lvm | 31,846 | 31,782 (−64) | 31,574 (−272) | 31,555 (−291) |
| raddbg | 3,406,642 | 3,405,250 (−1,392) | 3,399,682 (−6,960) | 3,381,442 (−25,200) |

These are section sizes after encoding, branch sizing and padding. For example, the short trial saves 9,041 bytes of SQLite function bodies and adds 33 padding bytes. Counting physical ops alone misses both alignment and the expansion of a single `RET` into an epilogue.

| Unit | Short, blocks / ops | No extra, blocks / ops | Extra allowed, blocks / ops | Sites needing an extra jump in the last trial |
|---|---:|---:|---:|---:|
| SQLite | 384 / 801 | 467 / 1,183 | 851 / 2,529 | 385 |
| lvm | 4 / 8 | 11 / 41 | 21 / 47 | 14 |
| raddbg | 60 / 124 | 410 / 1,271 | 1,091 / 3,428 | 689 |

The original SQLite and Lua hotspots are unaffected. Across all four builds, `sqlite3VdbeExec` stays at 46,049 bytes and `luaV_execute` at 23,501. `yy_reduce` is 22,661 / 22,661 / 22,474 / 21,656. `rd_frame` is 475,833 / 475,833 / 475,659 / 475,659. See [the layout and dispatch checks](census.md#dispatch-and-layout) and [object sizes](bytes/text.tsv).

The [emitted operations](bytes/emitted.tsv) agree with the sum of the ELF symbol sizes on all 12 objects. The short rule removes 384 / 4 / 60 returns, expanded restores and one static direct call in SQLite’s `jsonArrayLengthFunc`. It changes no direct or indirect jump counts. The no-extra-hop trial changes direct unconditional jumps by −19 / 0 / −20. Permitting an extra hop changes them by +281 / +13 / +99. Counts of extra paths above differ from net jump counts because the same trial can also remove jumps. Neither jump tables nor their entries change in number.

The linked executables and the three individual units have different inputs. In particular `mix1` enables RTREE and MEMSYS5, the Lua executable includes 33 objects, and the RAD runtime program is `radbin`. The [linked sizes](runtime/programs.tsv) include the chosen padding. At order 0, the short rule saves 9,072 / 448 / 9,024 / 299 text bytes for `mix1` / Lua / `main` / `radbin` respectively.

## Paired runtime on the 9700X

The **short rule passes the workload guards**. No workload shows a speedup across all three placements. The six-task result moves slightly toward slower code, by about the size of the A/A control's uncertainty. Longer tails regress one or more workloads even by the median across placements.

Here and below, smaller ratios are better. Each cell gives the median over three placements of candidate median / base median in user cycles. Each placement has 25 interleaved pairs. A/A ran first using the same executable twice. The placements are the three link orders for Lua and 0, 1,040 and 2,096 bytes of leading padding for SQLite and RAD. **Bold** entries exceed [#5520](https://github.com/buster14a/buster/issues/5520)'s limit of 1.02 per Lua script or 1.01 for the other workloads. Elapsed time gives the same pass/fail decisions. Using the median within-pair ratio also gives the same decisions.

| Workload | A/A | Short | Longer, no extra jump | Extra jump allowed |
|---|---:|---:|---:|---:|
| SQLite `mix1` | 0.99963 | 1.00418 | 1.00107 | 1.00674 |
| Lua `arithmetic` | 0.99987 | 0.99943 | 1.00093 | 1.00077 |
| Lua `calls` | 0.99895 | 1.00141 | 0.99996 | **1.03220** |
| Lua `closures` | 0.99929 | 1.00729 | 1.01018 | 1.00965 |
| Lua `strings` | 0.99607 | 0.99094 | **1.04641** | 1.01217 |
| Lua `tables` | 0.99986 | 1.00659 | 1.00699 | **1.03289** |
| SQLite `main` | 1.00004 | 0.99596 | 1.00183 | 0.99442 |
| `radbin` | 1.00058 | 0.99569 | 1.00285 | **1.01539** |

The [#5521](https://github.com/buster14a/buster/issues/5521) geometric mean includes only `mix1` and the five scripts. `main` and `radbin` are additional checks. These are ratios with paired 95% bootstrap intervals conditional on the three placements.

| Comparison | Cycles | Elapsed time |
|---|---:|---:|
| Base vs itself | 0.99895 [0.99764, 1.00108] | 0.99941 [0.99779, 1.00091] |
| Short returns | 1.00162 [1.00055, 1.00277] | 1.00123 [1.00030, 1.00254] |
| Longer, no extra jump | 1.01079 [1.00921, 1.01260] | 1.00986 [1.00857, 1.01181] |
| Extra jump allowed | 1.01566 [1.01390, 1.01665] | 1.01436 [1.01283, 1.01571] |

The [per-placement table](runtime/by-order.tsv) includes absolute medians, interquartile ranges, paired intervals, signed-rank tests and within-pair ratios. [Per-workload](runtime/summary.tsv) and [geometric mean](runtime/geomean.tsv) tables use all runs. The 4,800 timed processes have 100% scheduled time on all four events. The [runner](kit/trial.c) compares against Clang at each placement, including the SQLite digest and the complete RDI file from `radbin`. Timed `mix1` omits verification as in the suite. All other answers are checked on each run. See [the reproduction notes](steps.md#runtime-builds-and-controls).

### How much depends on placement?

* The largest A/A departure from 1 on any workload at one placement was 0.58% in cycles. Even though the short rule leaves the interpreter body alone, `strings` at order 0 took **5.77% more cycles** [5.47%, 6.26%]. At orders 1 and 2 the ratios were 0.98500 and 0.99094. `closures` at order 2 took **4.08% more** [3.63%, 4.59%]. Both slowdowns have paired signed-rank p below 0.000001. The longer rules also move individual orders substantially. For example, `tables` at order 1 took 14.88% more cycles when another jump was allowed.
* [Relink the same 33 short-rule Lua objects](layout/by-order.tsv) with the base address for `luaV_execute` restored by padding. Against the short build, `strings` at order 0 runs at 0.94731 and `closures` at order 2 at 0.96058. This also moves the code around the interpreter. It isolates a placement effect without identifying the responsible function.
* [Keep every function start fixed](fill/by-order.tsv) at its base address while using the shortened bodies. The six-way [cycles ratio](fill/geomean.tsv) is 1.00081 [0.99868, 1.00284]. The two ratios against the base are now 1.00876 and 1.00294. Even this control leaves changed branch displacements and instruction positions inside the affected functions. For example, `arithmetic` at order 0 is 1.04285.
* [Vary the gaps](steps.md#holding-every-function-address-fixed-and-varying-the-gaps) before functions. Across [12 further layouts](seeds/summary.tsv), each with six interleaved pairs, the six-task geometric mean was 1.00760 [0.99947, 1.01717] in cycles, faster in five layouts. The `tables` median across the 12 was 1.00216. At [seeds 3 and 5](seeds/by-seed.tsv) the ratios were 1.21903 and 1.23411, with 2.774 and 2.742 times as many branch misses. All six pairs showed the effect in each case.

[The 16-byte placement control](steps.md#moving-only-the-lua-interpreter) is prepared, with locations, executable hashes and local answer checks. Its 9700X timing and indirect-miss counts were **not run** before handoff. The numbered layouts alone cannot assign the extra misses to dispatch.

### Six whole programs

A separate [eight-placement comparison](whole/README.md) using the #6092 workload definitions gave ratios of 0.99987 in user cycles and 0.99998 in elapsed time. The short build was faster on four of eight layouts. This comparison fixes the Lua hash seed and includes bzip2, zlib, RAD's linker and binary converter, and a different SQLite input.

### Which copies get used?

I counted visits to the original and the shared labels with [Callgrind](steps.md#visits-to-the-short-returns) on the first placement. Both reconstructions produced exactly the objects and executables used for timing. For **every group** in each of these runs, visits to the one remaining address equal the sum of visits to its original labels. These program counts are independent of the 9700X timing runs. The [computed jump](hits/indirect.tsv) in `luaV_execute` had exactly the same number of visits before and after in each script. It accounted for every register- or memory-indirect jump reached in this executable, excluding calls and returns.

| Workload | Removed copies reached / available | Visits to them | Redundant copies reached | 64-byte regions covering 99% of executable instructions, base → short |
|---|---:|---:|---:|---:|
| SQLite `mix1` | 64 / 387 | 99,853 | 43 | 3,724 → 3,709 |
| `arithmetic` | 4 / 25 | 80 | 1 | 50 → 50 |
| `calls` | 4 / 25 | 37 | 0 | 33 → 33 |
| `closures` | 4 / 25 | 64 | 1 | 249 → 252 |
| `strings` | 4 / 25 | 171 | 2 | 249 → 256 |
| `tables` | 4 / 25 | 61 | 2 | 162 → 163 |
| SQLite `main` | 30 / 384 | 12,235 | 17 | 1,075 → 1,074 |
| `radbin` | 0 / 13 | 0 | 0 | 515 → 514 |

A group has redundant copies in use only if at least two of its original labels execute. For example, on `calls` the four removed copies are each the only one reached in their group. Moving them saves no duplicate code on the executed paths. The 99% column counts regions containing instruction starts, ranked by frequency. It estimates concentration of execution. Actual cache misses also depend on order, associativity and conflicts.

**Equal static weight can hide a hot-to-cold redirection.** On [`mix1`](hits/mix1.tsv), 54 of 64 reached sources ran more often than their chosen owner. In `indexMightHelpWithOrderBy`, one pair had 16,868 visits versus 57. On [`strings`](hits/strings.tsv) the opposite happens in `luaH_getn`, 19 versus 39,969. The trial satisfies the allocator's static test. It gives no guarantee under a profile-based definition of cold. A stricter rule would need to choose or reject owners again using that information. See [all visits and coverage](hits/summary.tsv).

As a stricter check, discard each pair whose source ran more often than its owner on **any** of that executable's inputs. With the original owners fixed, `mix1` keeps 333 pairs but reaches only ten sources (2,651 visits). SQLite `main` keeps 356 and reaches two (three visits). Lua keeps 21 and reaches none. RAD keeps all 13 and reaches none. This is a count on the recorded profiles. It does not predict runtime after another relink or cover a different choice of owner.

### How much duplicated code actually runs?

[Disassemble each visited return](steps.md#bytes-on-paths-taken) from its label through `RET`, including restores. Every group had equal byte and instruction lengths, before and after sharing. The [group tables](bodies/summary.tsv) distinguish two quantities. A removed body may have run many times at its old address. Sharing it eliminates **duplicate** code on the executed paths only if at least one other copy also runs. For each group with any visits, count one less than the number of copies reached. Multiply by their length. This leaves 945 bytes of duplication on `mix1` and at most 29 on any Lua workload.

| Workload | Body bytes removed | Of those, reached | Repeated bytes on executed paths | Visits outside the busiest copy of each group |
|---|---:|---:|---:|---:|
| [`mix1`](bodies/mix1.tsv) | 9,041 | 1,364 | 945 | 18,295 |
| [`arithmetic`](bodies/arithmetic.tsv) | 446 | 55 | 6 | 2 |
| [`calls`](bodies/calls.tsv) | 446 | 55 | 0 | 0 |
| [`closures`](bodies/closures.tsv) | 446 | 55 | 6 | 14 |
| [`strings`](bodies/strings.tsv) | 446 | 55 | 29 | 41 |
| [`tables`](bodies/tables.tsv) | 446 | 55 | 13 | 5 |
| [`main`](bodies/main.tsv) | 8,966 | 610 | 371 | 3,428 |
| [`radbin`](bodies/rad.tsv) | 275 | 0 | 0 | 0 |

For example, on `strings` the two copies in `luaH_getn` ran 39,969 and 19 times. The less frequent path accounts for 19 visits to that 23-byte body. The 6 bytes in `getgclist` account for the other 22 visits. This calculation allows the busiest original copy in each observed group to survive, even when fallthroughs or the actual order would prevent that choice. Moving code can change its cache behavior regardless of how often the changed instructions execute. The byte counts exclude padding and changes to other instructions.

### Cache counters

Across the eight workloads the short rule's median ratios for retired instructions stay within 0.002% of 1. Individual runs vary. For example, Lua seeds its tables per process. Its `closures` count can vary even at one placement. The Callgrind coverage numbers above describe one run per executable. In a separate [28-round, four-build comparison](cache/summary.tsv) all four events again ran continuously. On `mix1`, the short rule gives 0.95520 of the L1I misses but 1.01472 of the Op-Cache misses. There is no corresponding reduction in elapsed time (1.00515). For `closures` at order 2, the L1I ratio is 0.94569 but Op-Cache misses are 1.22217 and time is 1.03842. Fewer static bytes or fewer misses on one counter cannot by themselves explain the elapsed-time differences. These are miss **counts**. [The raw per-order results](cache/by-order.tsv) also include accesses.

## Correctness

The [focused test](kit/returns.c) fails on the base, where the three returns have label positions 4, 9 and 12. The short trial gives 4, 9 and 9 on the positive case and preserves all three labels in the negative cases. The in-tree version also failed without the change and passed with it. K-RA's verifier sees the original allocation, so it cannot certify the transformed program by itself.

With each input ending at its own page boundary, the [isolated lookup](kit/guard.c) accepted all three lengths. It rejected [1,152 one-bit differences and 27 exclusions](checks/guard.log). Replacing either masked load with a full-width read caused the [expected fault](checks/without-mask.log). These cases test the lookup's memory accesses and label decisions separately from executing generated code.

The [short trial passed all 14 default `wf_gates` gates](checks/gates.log), including the 1,837-object optimized check, RAD's eight tests, SQLite, Lua, ASan/UBSan/LSan and B2 execution. Each prototype matched the IR on 41,868 generated functions over 3,197,196 inputs. The [MSan](checks/gates-msan.log) and [TSan, number, gen and first 160 Csmith](checks/gates-tsan.log) gates passed on the short trial. Base and short `buster-cc` objects were [byte-identical](checks/cc.sha). Each of the four builds passed `wf_objcheck` on all 7,792 functions across its 41 [objects](bytes/objects.sha).

The [independent audit](checks/gates-audit.log) and the ordinary short trial emitted byte-identical objects across 1,837 units at each of `-O0` and `-O2`. The `equiv` gate passed against its existing expectations.

The [computed-goto fixture](kit/threaded.c) has three two-row repeats into its indirect dispatch. All four builds produced the [same object and 65,536 correct results](checks/threaded.log) against a separate Clang switch oracle. In the actual interpreter, [the normalized code, calls, labels and relocations](checks/dispatch.sha) agree across all four builds.

### Differential runs and two independent faults

The [original YARPGen run](checks/yarpgen-before.log) compared 1,123 of 1,400 seeds. Clang could not produce a reference for 277. At each level from `-O0` to `-O3` there were 1,097 right answers, 26 refusals and no wrong or malformed output. All 104 refusal reasons matched the existing list after removing the new location prefix. The unmodified harness reported them as failures. The [serial rerun](checks/yarpgen-serial.log) with the matcher fix found 92 known refusals and no new failures. The harness rejected the run because three expected seeds exceeded Clang's five-second limit, leaving 12 entries untested. The [native range](checks/yarpgen-native.log) covered seeds 86 and 108 successfully. The [handoff](yarpgen/README.md) includes the remaining ranges. There is no claim of a clean full rerun.

In [Csmith 161–1000](checks/csmith-extra.log), the driver stopped without a diagnostic for seed 803 at `-O2` and `-O3`. Both versions of main and all three trials crashed in B1, before allocation or emission. With only the B1 fix added to the short trial, [all 716 comparable programs](checks/csmith-extra-fixed.log) matched Clang at each of the four levels, with no refusals or malformed objects. Both runs left out 108 programs for exceeding the optimized time limit, 14 for exceeding the unoptimized limit and two because Clang's answers differed between levels.

See [the two fixes and their regression tests](fixes/README.md). Neither correction was present for compiler or runtime timings of the three prototypes.

### Files

The [driver hashes](checks/driver.sha), [runtime executables](checks/binaries.sha), [inputs](checks/inputs.sha) and [placements](checks/placement.sha) identify the files used. A clean checkout reproduced every raw dump, census and merge choice, all eight compiler binaries, all 164 optimized objects and all 60 linked programs. The debug input also reproduced with the original build directory recorded in DWARF.

The table files are tab-separated aggregates from the census, ELF tools and PMU. `count` identifies the strict driver, `dump` the complete WFIR view. [Census totals](census/totals.tsv), [named functions](census/named.tsv), [limits](census/limits.tsv), [merge choices](bytes/merges.tsv), [symbol lengths](bytes/symbols.tsv), [compiler counter medians and intervals](compile/summary.tsv) and [stage medians](compile/stages.tsv) give the figures used here. `cold-rounded.tsv` and `checks/hashes.sha` retain the abbreviated tables from the initial publication.
