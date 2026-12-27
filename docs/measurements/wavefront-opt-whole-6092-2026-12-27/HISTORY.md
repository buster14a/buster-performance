# What the published samples establish

The [December 26 handoff results](HANDOFF.md) include all seven completed sweeps and the fourth pair of layouts for J6. They apply to the revisions in their own manifests.

[Issue #5520](https://github.com/buster14a/buster/issues/5520) puts whole programs first. These are recalculations of earlier 9700X measurements. A faster build of one program on a specific revision is evidence about that pair only. The inputs, placement rules, measurement units and compiler revisions change between the rows below.

## Single-threaded compiler work on Zen 5

The [paired compiler profile for #6502](../wavefront-opt-6075-branch-exits-2026-12-26/compiler/paired-p1.log) has one compiler placement, cold processes and [686,546 expanded tokens](../wavefront-opt-6075-branch-exits-2026-12-26/compiler/sql-census) in SQLite. Each column below belongs to the whole compiler. The kernel events came from their own group. All event groups show 100% running time.

| Per expanded token unless indicated | Earlier main | p1 |
|---|---:|---:|
| User cycles | 285.48 | 280.59 |
| Retired user instructions | 591.41 | 578.66 |
| User instructions per user cycle | 2.072 | 2.062 |
| Mispredicted branches | 3.992 | 3.949 |
| Instruction-cache miss event | 31.30 | 31.78 |
| Op-cache miss event | 50.35 | 50.38 |
| L2 data accesses / hits | 7.54 / 6.79 | 7.31 / 6.58 |
| Kernel cycles | 14.81 | 13.98 |

With the same instruction stream, ideal delivery of eight instructions per cycle would take 72.33 cycles per token for p1. At 25.6–35 cycles per miss, the branch count represents 101.11–138.23 cycles per token of potential recovery cost. Pipeline work can overlap, so adding those numbers would overstate what can be recovered. The named [instruction and op-cache events](../wavefront-opt-6075-branch-exits-2026-12-26/compiler/p1.sqlite.attrs) rose while user cycles fell. These counts do not measure the resident working set in the 32 KiB L1I. The profile establishes a cost scale for this pair only.

## How far back the comparisons reach

The [December 22 baseline](../wavefront-opt-stage0-5520-2026-12-22/) is [`2f5b6515f`](https://github.com/buster14a/buster/commit/2f5b6515fc7dce6dda0df547e5394d77a433ea2e). The fixed `sqlite3.c` compiler budget is **227.6 M user + 24.3 M kernel cycles**. Its [source-to-object medians](../wavefront-opt-stage0-5520-2026-12-22/results/r2.wall1.txt) were 46.122 ms for Buster and 6,089.859 ms for Clang, both at `-O2`. Generated code took 1.679 times Clang's cycles for the geometric mean of speedtest1 and the five Lua scripts, counting each script separately. The separate `radbin` ratio was 6.81 for the optimizer and 4.03 at `-O0`. Keep this score's weighting and inputs attached to its date.

The [December 26 comparison for #6502](../wavefront-opt-6075-branch-exits-2026-12-26/) uses six programs. Below are **wall milliseconds**, geometric means over eight layouts, with the median of four readings in each. Lua sums the five script medians in a layout, so the interpreter has the same weight as each other program. The compiler named p1 is [`f61b4e865`](https://github.com/buster14a/buster/commit/f61b4e865b590fbbd3dd2dcfac12bba8445adfe8). See the [build and link choices](../wavefront-opt-6075-branch-exits-2026-12-26/REPRODUCE.md) and [program results](../wavefront-opt-6075-branch-exits-2026-12-26/time/p1.programs.tsv). The first four target x86-64-v3. The two RAD programs use x86-64 with CX16 and relaxed alias analysis.

| Program | p1 | Clang 2 | GCC 2 | Clang 3 | GCC 3 | p1 / Clang 2 | p1 / GCC 2 |
|---|---:|---:|---:|---:|---:|---:|---:|
| SQLite | 286.28 | 214.26 | 215.78 | 216.10 | 216.54 | 1.3362 | 1.3267 |
| Lua | 231.72 | 169.02 | 164.83 | 164.33 | 165.75 | 1.3709 | 1.4058 |
| bzip2 | 67.88 | 61.42 | 58.27 | 61.79 | 59.63 | 1.1051 | 1.1648 |
| zlib | 99.60 | 82.47 | 85.19 | 83.61 | 82.86 | 1.2077 | 1.1691 |
| radbin | 150.12 | 72.52 | 84.66 | 72.49 | 75.50 | 2.0701 | 1.7733 |
| radlink | 476.08 | 293.23 | 308.62 | 287.62 | 297.96 | 1.6236 | 1.5426 |

Across the six, p1 took 1.4205 and 1.3814 times Clang and GCC `-O2` wall time, and 1.4252 and 1.4152 times their `-O3` time. The two RAD programs had the largest ratios. The [later frame-address comparison](../wavefront-frame-places-6292-2026-12-26/revised/) measured a six-program time ratio of 0.9902 against its own base. That record also shows why the compiler restricts frame-address folding in functions with a shared computed goto.

[Across placements](history/branch.tsv), omitting any one of the eight gives a six-program wall ratio of 1.4197–1.4211 to Clang 2. On the old speedtest1 plus five scripts weighting the p1 cycle ratio to Clang 2 is 1.3320. The changed target and inputs prevent interpreting the difference from 1.679 as one measured improvement.

On radbin, p1 used 2.535 times Clang 2's instructions and 2.124 times its cycles. For radlink the corresponding ratios are 2.185 and 1.760. The [radbin application counts](../wavefront-opt-6075-branch-exits-2026-12-26/counts/p1.rad.classes) include 488.4 M stack-source operations, versus [94.2 M](../wavefront-opt-6075-branch-exits-2026-12-26/counts/clang2.rad.classes) for Clang 2. These are counts of instructions using RBP or RSP addressing under [the published classifier](../wavefront-opt-6075-branch-exits-2026-12-26/kit/insn.c). They include ordinary local storage and arguments. Only a separate allocator trace can attribute them to spills.

### Why the old gap is a poor forecast

The [structure-copy study](../wavefront-struct-copies-6086-2026-12-24/) has the following two-placement means of median user cycles. With its change, radbin went from 636.96 M to 297.42 M and radlink from 4,906.35 M to 2,888.80 M. On radbin the [separate single-placement count](../wavefront-struct-copies-6086-2026-12-24/raw/final/waiting-loads.txt) of loads waiting on an earlier store fell from 35.83 M to 7.94 M. The latter is already below the 8.87 M reported for Clang on that input. Counting those events alone cannot explain the remaining runtime difference.

The [small-function inliner](../wavefront-small-functions-6090-2026-12-24/) compares runtime at `b240baccc` and `0270139dd` with different builds for the compiler-cost study. At the two program placements its radbin cycles went from 275.93 M to 226.30 M, radlink from 2,727.11 M to 2,380.11 M, SQLite from 1,768.93 M to 1,595.50 M and the five Lua scripts together from about 1,400 M to 1,301 M. The four compiler placements of `ce300e63e` give 219.2 M user plus kernel cycles for `sqlite3.c`. The two placements of `717997137` give 190.4 M. Only p0 and p2112 are common to both.

The [#5520 handoff](../wavefront-opt-5520-handoff-2026-12-26/) has several independent experiments. I reproduced their eight-layout program tables. The figures below divide each candidate's wall time by its own control. Lower is faster.

| Published arm | Six programs | What limits the inference |
|---|---:|---|
| M5, frame operands | 0.9897 | Followed by the restricted frame change, #6531 |
| A3, address checks | 0.9884 | Earlier pilot, different from A6 and the #6525 promotion pass |
| D1, integer selection | 1.0012 | radbin time grew 1.97% despite 4.77% fewer branches |
| F6, byte copies and fills | 0.9979 | Across all six, instructions fell only 0.04% |
| T5, predicate reuse | 0.9940 | Overlaps the work already in #6536 |
| [N1, narrow comparisons](../wavefront-opt-6075-compare-width-2026-12-26/) | 0.9926 | The Clang and GCC columns must come from a fresh matched comparison |

In the narrow comparison, bzip2 took 0.9752 of the time and 0.9464 of the instructions. Zlib took 0.9941 and 0.9656. Both were faster at eight of eight layouts. The N1 and N6 linked code hashes match across all 64 entries, as do the respective controls. The original 11.89% slowdown on closures at layout 4 fell to 0.23% with sixteen samples per binary. Another 64 layouts gave 0.43% longer on average, with [an individual ratio of 1.0678](../wavefront-opt-6075-compare-width-2026-12-26/time/lua-extra.tsv). The [YARPGen log](../wavefront-opt-6075-compare-width-2026-12-26/checks/n6.yarpgen) records exit 142 at seed 1018. These historical signals alone do not qualify the change.

## Static executables from C

The [December 26 FTLC comparison](../ftlc-comparison-2026-12-26/) built [FTLC 0.4.24](https://github.com/rysana-os/ftlc/commit/2233c5577e30965c7735b2ea15bb3e5c34c0a0a5) and [Buster `f7c7ae062`](https://github.com/buster14a/buster/commit/f7c7ae062df2dae6f00dfeb1e7bdd1b482c7a701). This table keeps one-thread source-to-static-executable wall time separate from cycles of the resulting executable. FTLC builds its C library into the program. Buster links a prebuilt libc. The run columns use the original median over link orders of per-order medians, in user cycles divided by Clang `-O2`. The Lua run column is the geometric mean of five ratios.

| Compiler | SQLite build ms | Lua build ms | speedtest1 run | Lua run |
|---|---:|---:|---:|---:|
| Buster 0 | 14.473 | 31.642 | 1.800 | 1.954 |
| Buster 2 | 41.843 | 46.107 | 1.238 | 1.373 |
| FTLC 0 | 122.161 | 45.418 | 2.128 | 2.349 |
| FTLC 3 | 716.129 | 212.930 | 0.993 | 0.863 |
| Clang 2 | 8292.362 | 2047.770 | 1.000 | 1.000 |
| GCC 2 | 14166.054 | 3238.543 | 0.965 | 1.022 |

There are 15 compile observations per Buster or FTLC entry, three for Clang and GCC here. The runtime receipts cover 234 speedtest1 runs and 1,950 Lua runs across all published variants. All have zero status. The [original record](../ftlc-comparison-2026-12-26/README.md) reports output agreement. Status alone cannot establish that.

## The register design

[PR #6548](https://github.com/buster14a/buster/pull/6548) records the [combined comparison for #5620](../wavefront-registers-closing-5620-2026-12-27/). The [finished design](https://github.com/buster14a/buster/blob/69c57d1c6b800185c0e62993bb03ede6bc409b85/docs/wavefront-registers.md) includes steps 1, 4 and 2. The owner dropped steps 3 and 5. **Step 1 is on both sides.** The pair changes steps 4 and 2, including #6536's separate header saving. The [revisions](../wavefront-registers-closing-5620-2026-12-27/sweep/y1/revisions) give the head tree `290f453d1d8a842c0e867ae769655fbf0d4051d6`, the tree of [`045c85cb7`](https://github.com/buster14a/buster/commit/045c85cb75d188cb2ddffb9374ada9a1042a6361). The comparison commit `39fb45c46` and the reverted control `aaff18e11` are local to the original experiment. The control's tree is `864336efa718a74435140c1b32a9574bca8c8570`. This check uses the published receipts and samples. I could verify the head tree in main, but I could not independently reproduce the unpublished control tree.

| User cycles, with / without minus one | Plain | Seeded |
|---|---:|---:|
| speedtest1 | −4.91 ±0.19% | −4.97 ±0.13% |
| Lua, sum | −4.09 ±0.24% | −4.49 ±0.20% |
| radbin | −2.22 ±0.16% | −1.52 ±0.30% |
| radlink | −0.55 ±0.24% | −0.28 ±0.21% |

Each entry is the mean of twelve paired percentage changes ± one standard error across the twelve builds. Each arm uses the mean of six samples per build. The seeded builds also change the number of stores. [All script estimates, instruction counts and ranges](history/paired.tsv) include plain strings at −0.43 ±0.74%. The direction there is uncertain. All 2,304 statuses were zero. There are two stdout digests for the linker, attributed in the source record to the order of the notices. The three recorded file digests agree throughout.

The compile sweep used **13–21 observed rounds** per cell under the bounded stopping rule, with a cap of 25. I recomputed all 64 entries from the three sets of raw files. The `sqlite3` mean was 0.9953. The worst cell, `raddbg` at p528, was 1.0008. This qualification belongs to the published pair.

The [ongoing B2 schedule experiments](../wavefront-b2-schedules-5620-2026-12-27/) concern compiler cost. I keep K5 and W9 out of the measured baseline. See [the scope of the next trials](https://github.com/buster14a/buster/issues/5620#issuecomment-8126014303).

## Promotion and static label storage

**Promotion.** The [December 26 receipts](../wavefront-6315-aggregate-promotion-2026-12-26/) name `7b7c81d0a` and `a832d435b`. The latter SHA was unavailable from the compiler repository when I checked. [PR #6525](https://github.com/buster14a/buster/pull/6525) was at `77a32f95a` at the time of this review. A new review needs that revision's own evidence. The archived sweep lacks its machine file. Using the reported machine description for display only, the samples give **1.0113 on `lnk` at p0** on both the original and the recheck. The other 63 cells were within 1%. The exception recorded for that PR has no bearing on the gate here.

I could reproduce the four-program runtime entries from the old pair by discarding round zero, taking each pad's median and dividing the arithmetic means of the two medians. That gives head / base cycle ratios of 0.9942 on `sql`, 1.0056 on `rad` and 0.9829 on `link`. The five Lua ratios have geometric mean 1.0056. The `calls` ratio ranges from 1.0035 at p0 to 1.0638 at p16, and the unchanged second control on `tables` gives 1.0352 over both pads. Two such placements cannot qualify the current PR against the three-layout guard. These inputs also differ from the six-program comparison.

**Static labels.** [PR #6539](https://github.com/buster14a/buster/pull/6539) merged as [`1e570ee17`](https://github.com/buster14a/buster/commit/1e570ee17efc568b7b071835f5d5306ec1f1231b). The [runtime samples](../wavefront-static-labels-6065-2026-12-27/runtime/data/) compare `9dbbb6926` and `8347a33c3`. For `6f836b4da`, the [comparison log](../wavefront-static-labels-6065-2026-12-27/runtime/final-comparison) reports a matching rebuild except for build-time digits in radlink. The [linked code digests](../wavefront-static-labels-6065-2026-12-27/runtime/text-hashes) differ on Lua in all eight layouts. They match on the other five programs in all eight.

| Recalculation | Head / base, wall time |
|---|---:|
| Eight layouts, four rounds, Lua sum | 0.9733, faster in 8/8 |
| Same study, six programs | 1.0007 |
| Same study, radbin, identical linked code | 1.0212 |
| Guard arithmetic, layouts 0 / 3 / 6 | 0.9810 / 1.0240 / 1.0239 |
| Arithmetic, 64 additional layouts, 25 pairs | 1.0087, log SE 0.0019, 20/64 over 1.02 |

At layout 0, `tables` retired 175,510,132 fewer user instructions and `closures` retired 49,800,178 fewer. [Omitting one layout](history/labels.tsv) puts the Lua sum between 0.9710 and 0.9774, while the six-program result ranges from 0.9979 to 1.0021. The three-layout geometric mean for arithmetic was 1.0094 and hides two readings above the 1.02 line. The controls in [the original study](../wavefront-static-labels-6065-2026-12-27/) shift neighboring instructions along with the jump. They establish sensitivity to layout without isolating one branch.

The integrated sweep had a rechecked `musl1336` ratio of 1.0113 at p2112. The [subsequent sweep on the merged PR head](https://github.com/buster14a/buster-performance/tree/3a07e72b4c8a80213785be275137ed0f28431968/docs/measurements/wavefront-static-labels-6065-2026-12-27/sweep) also **exceeded the 1% gate** at this cell. The first reading was 1.0165 and the deciding 25-round, eight-copy result was 1.01044. The base-again control was 1.00125. The 0.99813 mean across musl placements cannot override the slowest placement. The PR merged before the author reported the retest.

### Three separate cold-compile comparisons

These are elapsed milliseconds in the deciding cell of each published comparison. `main_ms` in the linked tables denotes the control, including the reverted register build. There are two labels per arm in a round, each with two copies initially or four on retest. The absolute figures average the copies' after-itself medians. The [local procedure](RECHECK.md) checks the reports against raw samples.

| Study | Slowest ratio at | Control ms | Head ms | Ratio | Counts within 1% |
|---|---|---:|---:|---:|---:|
| [Registers](history/registers.cold.tsv) · [placements](history/registers.pads.tsv) | raddbg p528 | 104.848 | 104.929 | 1.00077 | 64/64 |
| [Promotion, old pair](history/promotion.cold.tsv) · [placements](history/promotion.pads.tsv) | lnk p0 | 49.621 | 50.182 | 1.01132 | 63/64 |
| [Static labels, revised](history/labels.cold.tsv) · [placements](history/labels.pads.tsv) | musl1336 p2112 | 68.323 | 69.036 | 1.01044 | 63/64 |

### Promotion after the move

On December 27 [`7588e0617`](https://github.com/buster14a/buster/commit/7588e061728073cd2a6cef31e28b70e8f75ee42f) carried the promotion work across Mod 2. [Both sides of the comparison](https://github.com/buster14a/buster/blob/7588e061728073cd2a6cef31e28b70e8f75ee42f/src/tests/compiler/gates_opt.c#L1286-L1293) now disable strict aliasing. [The padding test](https://github.com/buster14a/buster/blob/7588e061728073cd2a6cef31e28b70e8f75ee42f/src/samples/compiler/opt/exec/promote.c#L207-L237) still requires bytes one through three to be zero after stores to the members. C17 6.2.6.1 paragraph 6 leaves those padding bytes unspecified. That limits the test's use as a cross-compiler oracle. The [open review](https://github.com/buster14a/buster/pull/6525#issuecomment-8124457589) also asks for current qualification. I kept this work out of the main baseline.

## What was measured for computed goto

The [earlier #6534 experiment](../ftlc-comparison-2026-12-26/scripts/patchjmp.py) rewrote direct branches that already led to an indirect register jump. It filled unused instruction bytes with `int3` to hold addresses fixed. The [issue](https://github.com/buster14a/buster/issues/6534) reports 77 sites in `luaV_execute`. Its object predates the static-label fix. I reproduced the cycles from the receipts. They do not contain the old object for an independent count of those sites.

I could count the sites independently in the handoff's [base](../wavefront-opt-5520-handoff-2026-12-26/assembly/ba4.luaV_execute), [static-label pilot](../wavefront-opt-5520-handoff-2026-12-26/assembly/j6.luaV_execute) and [address pilot](../wavefront-opt-5520-handoff-2026-12-26/assembly/a6.luaV_execute). Each has one `jmp rcx` with 77 direct jumps to it and a fallthrough. In all 234 sequences, an indexed load into RCX is followed by a move into R15 before the jump. In the static-label pilot, for example, the load is at `432fda`, `mov r15,rax` at `432fde`, and the direct jump to `432fa3` at `432fe1`. The table load and the jump are separated by a live state update.

I used nine-sample medians from each arm at the same build index and paired the results before summarizing across the twelve builds. All 1,080 statuses were zero.

| Lua measure | Mean user-cycle change ± SE | Range | Faster | Mean instruction change |
|---|---:|---:|---:|---:|
| Sum of script medians in each arm | −1.13 ±0.61% | −7.00 to +1.36% | 9/12 | −0.80% |
| Equal-weight geometric mean of script ratios | −1.65 ±0.57% | −6.81 to +0.08% | 10/12 | −0.82% |
| `tables` alone | +0.24 ±2.13% | −14.82 to +18.90% | 6/12 | −0.56% |

The first row weights by the time the original interpreter spends in each script. The second reproduces the issue's equal weights. Under both measures instructions fall. The range on `tables` and the later change in the cost of entering the interpreter limit what either estimate can tell us about code generated on main.
