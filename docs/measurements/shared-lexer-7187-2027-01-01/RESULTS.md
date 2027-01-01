# One lexer with a statically specialized plain driver

**One compiled C lexer meets the requested limits against the two frozen drivers.** The reviewed `packed` executable on the Ryzen 7 9700X passed all **128** corpus and placement comparisons with the original drivers. Worst wall-time ratios were **1.004116** against `buster-cc -O0` and **1.005075** against `buster-opt -O2`. Both tiny workloads passed at both levels, with fewer faults per file at every pad. A separate [placement-matched two-lexer control](MATCHED.md) exposes a remaining optimized startup cost.

The first regression was **before lexing**. [#7195 Embed](https://github.com/buster14a/buster-performance/blob/aa5ca94d29/docs/measurements/dormant-optimizer-7195-2027-01-01/RESULTS.md) forces glibc initialization on the optimized handoff. Its tiny `int x;` job reached 1.542932 against the original optimizer. Deferring startup removed most of this loss. The straightforward shared lexer still missed batched ctest220 at `-O2`, **1.010473** on retest, and had poor tiny-file performance. **The pass is for the combined build.** It introduces profile-guided block placement and function ordering to the optimizer, retrains the direct code and groups startup code and state. With the original optimizer flags the straightforward build missed 1.01. The 0.985915 mean optimized ratio against the original cannot be credited to sharing.

[Mechanism and controlled changes](MECHANISM.md) · [Source and build review](review/REVIEW.md) · [Disposable patch](build/lexer.patch) · [Rebuild and replay](REPLAY.md) · [Archived samples](ARCHIVED.tsv)

## Which comparisons decide

The source is frozen at [f52284f647](https://github.com/buster14a/buster/tree/f52284f6477a5f5e152c898d10e7bf29f80410f1). All 32 archived program hashes for the original two drivers, A6 and Embed reproduced. The historical Embed placed only the direct code eight ways. Its optimizer [failed the placement check](checks/embed-O2-rejected.txt). For `-O2` we varied both objects with the same Embed source. [Pad zero matches](build/control-binaries.sha256). The same eight [candidate binaries](build/packed.sha256) served both levels.

The primary references are the committed plain driver (`cc`) and the original standalone optimizer (`opt`). Every combined optimizer command adds `--wf-opt`. The copied-binary probes [reject a bare `-O2` on the combined executable](checks/mode-probes.txt), which retains the original direct driver's behavior. There is no new `buster cc` command.

| Experiment | Plain worst | Optimized worst | Decision |
|---|---:|---:|---|
| Embed / original | 1.004532 · Lua 0 | 1.008902 · ctest220 0 | Both corpus sweeps pass with two lexers |
| Shared, inherited layout (`lean`) / original | 1.009411 · shell 2112 | 1.010473 · ctest220 2112 | Optimized miss |
| **Shared, final (`packed`) / original** | **1.004116 · shell 528** | **1.005075 · SQLite 3696** | **Both pass** |
| Final / Embed directly | 1.006904 · Lua 2640 | 1.005583 · SQLite 3696 | Both pass |
| Final / A6, #7195's freshly ordered direct driver | 1.004342 · radbin 528 | — | Pass |

Each entry is the maximum over eight corpora at eight verified pads. [Full precision](tables/cells.tsv) decides. The [direct](checks/packed-O0.places) and [optimized](checks/packed-O2.places) hot lists have seven and ten symbols respectively. Every symbol has eight distinct page offsets and four cache-line phases. The two programs can have different absolute addresses at the same pad.

**Placement is an experimental variable.** The original optimizer, Embed's optimizer and `lean` have no optimizer block profile or optimizer function order. The `order` and `packed` builds apply AutoFDO block placement from `opt.layout`, `-DBUSTER_WF_ORDERED=1`, `-ffunction-sections -fdata-sections`, and the optimizer's `opt.order` within the link order. The plain side already used ordered sections. Its A6 comparison cannot control for adding those optimizer flags. We did not time a profiled version of the unmodified standalone optimizer or the historical Embed. SQLite's worst optimized ratios of 1.005075 and 1.005583 are specific to those frozen references. A newly ordered original might change that conclusion.

**Additional control after review.** [Restore the private scanner while matching the placement method](MATCHED.md). Both corpus sweeps still pass, worst 1.006537 plain and 1.007267 optimized. The mean optimized ratio is 1.001462 against this control and 0.985915 against the original optimizer. Against the trained private scanner the shared build incurs [more faults per optimized batch](tables/resources.tsv) and misses the optimized startup limits. The worst `int x;` and unbatched ctest220 ratios are **1.015852 and 1.011310** respectively. A [separate two-table test](MATCHED.md#change-just-the-table-positions) brings the former inside the time limit at all eight positions, while ctest220 still reaches 1.010204 on retest. These later experiments leave the original verdict unchanged.

| Final over original | `-O0` worst | Pad | `-O2` worst | Pad |
|---|---:|---:|---:|---:|
| SQLite | 1.000966 | 528 | 1.005075 | 3696 |
| shell | 1.004116 | 528 | 0.993925 | 2112 |
| Lua | 1.002105 | 1584 | 0.981041 | 3696 |
| musl | 0.997879 | 0 | 0.971101 | 3696 |
| ctest220, batched | 1.000825 | 1056 | 0.977307 | 1584 |
| raddbg | 1.001397 | 1584 | 0.995315 | 3696 |
| radbin | 1.003179 | 2112 | 0.998593 | 3696 |
| lnk | 1.001563 | 528 | 1.000145 | 3696 |

These are fresh compiler processes in the [alternating-sets sweep](https://github.com/buster14a/buster/blob/f52284f647/docs/commands/wavefront-timing.md), with one batch per corpus where applicable. Each copy runs twice in succession. The ratio compares the two means of per-copy median times from the second runs. The initial four copies per side can finish early under the stock rule. A value above 1.01 requires a new 25-round comparison with eight copies per side. Its unrounded value decides. Of the original nine sweeps, only `lean2` missed after retests. Both primary sweeps passed without retesting. Even the largest upper bounds for completing 25 rounds on those same copies were 1.006631 and 1.007466. These are deterministic completion bounds, with no inference about new copies. The [plain](sweeps/packed0/report-final.txt) and [optimized](sweeps/packed2/report-final.txt) reports are disposable `sweep-v2` comparisons and confer no PR clearance.

**How much the reference moved.** The “main again” column of the printed sweep reports is a corpus mean. The largest absolute self-comparison deviations among [individual cells](tables/cells.tsv) were 0.781% for `packed0` and 0.500% for `packed2`, with maximum base-copy spreads of 1.51% and 1.26%. In `embed2`, musl at pad 2640 had a 1.010937 control against a 0.989165 deciding estimate. In `fresh0`, SQLite at 1584 had 2.46% spread and a 0.990773 control. These are reasons for caution about small differences. The rule uses the original unrounded ratios.

## One process per file

These are separate fresh-output measurements for `int x;` and 220 compiler launches for ctest220. We take the worst deciding **between-files** wall estimate across eight pads, using #7195's two orders, 25 rounds and two sets of four files. A first estimate above 1.01 requires a fresh four-set run. An integer comparison makes that decision before rounding. We also check the fault change at **each pad**, averaging the two sides' per-copy medians and dividing the ctest220 difference by 220. Increases count even when small.

| Pair and level | Job | Worst | Pad | Retests | Time misses | Pads with more faults | Mean Δ faults/file | Highest Δ at any pad |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| Embed / cc `-O0` | `int x;` | 1.006984 | 2640 | 0 | 0 | 0/8 | +0.0000 | +0.0000 |
| Embed / cc `-O0` | ctest220 | 1.003043 | 0 | 0 | 0 | 5/8 | +0.0113 | +0.0483 |
| Embed / opt `-O2` | `int x;` | 1.542932 | 1584 | 8 | 8 | 8/8 | +32.7188 | +34.1875 |
| Embed / opt `-O2` | ctest220 | 1.159961 | 0 | 8 | 8 | 8/8 | +25.5139 | +26.4361 |
| lean / cc `-O0` | `int x;` | 1.005743 | 1584 | 0 | 0 | 0/8 | −0.0156 | +0.0000 |
| lean / cc `-O0` | ctest220 | 1.004928 | 0 | 0 | 0 | 0/8 | −0.0384 | −0.0222 |
| lean / opt `-O2` | `int x;` | 1.147843 | 2640 | 8 | 8 | 8/8 | +8.9688 | +10.0625 |
| lean / opt `-O2` | ctest220 | 1.055925 | 3168 | 8 | 8 | 8/8 | +9.6898 | +10.1239 |
| **packed / cc** `-O0` | `int x;` | 0.970592 | 2112 | 0 | 0 | 0/8 | −1.9844 | −1.8750 |
| **packed / cc** `-O0` | ctest220 | 0.993736 | 1584 | 0 | 0 | 0/8 | −1.2332 | −1.0705 |
| **packed / opt** `-O2` | `int x;` | 0.912755 | 2640 | 0 | 0 | 0/8 | −7.5469 | −6.7500 |
| **packed / opt** `-O2` | ctest220 | 0.953107 | 528 | 0 | 0 | 0/8 | −7.1724 | −6.3085 |

Both final routes pass all 32 primary startup comparisons and fault checks with lower faults per file at all eight pads for each job. Embed alone had small positive fault differences on five plain ctest220 pads. Its optimized route and the straightforward shared build both need separate startup work. The largest ratios across both tiny jobs in the separate control comparisons were 0.996202 against plain Embed, 0.827045 against optimized Embed, 0.993661 against A6 in default mode.

[All startup results](tables/tiny.tsv) include the direct Embed comparisons and the extra default-mode check against A6. The older #7195 tiny measurement used the default mode against A6. Explicit `-O0` against cc is a new comparison. [Per-pad times, cycles and both 95% intervals](tables/tiny-cells.tsv) expose the copy and round variation.

With two sets the between-files 95% interval has one degree of freedom. Its upper limit exceeded 1.01 at four plain `int x;` pads, three plain ctest220 pads and one optimized `int x;` pad. There is also a secondary estimate above 1.01 in the earlier `lean` build. On `int x;` at plain pad 1056, between rounds reads 1.010805 while the deciding between-files estimate reads 1.005590. The [supplemental checks](tables/supplement.tsv) use fresh copies at the original worst placements and every other primary placement whose original interval crossed 1.01. They test sensitivity to physical copies and leave each primary decision intact. We used eight sets except for the slowest optimized ctest220, capped at four sets to keep the grant short. That gives seven and three degrees of freedom respectively. Each of the ten follow-ups had both upper bounds below 1.01 and fewer faults per file. The intervals describe each comparison, with no simultaneous guarantee across pads.

| Job | Pad | Sets | Between files, 95% | Between rounds, 95% |
|---|---:|---:|---|---|
| `-O0` `int x;` | 2112 | 2 | 0.970592 [0.863881, 1.090485] | 0.965921 [0.955020, 0.976946] |
| `-O0` `int x;` | 2112 | 8 | 0.961544 [0.948859, 0.974398] | 0.961081 [0.957531, 0.964645] |
| `-O0` ctest220 | 1584 | 2 | 0.993736 [0.968351, 1.019787] | 0.992928 [0.991555, 0.994303] |
| `-O0` ctest220 | 1584 | 8 | 0.991949 [0.990905, 0.992994] | 0.991884 [0.991080, 0.992688] |
| `-O2` `int x;` | 2640 | 2 | 0.912755 [0.884636, 0.941768] | 0.910265 [0.905661, 0.914891] |
| `-O2` `int x;` | 2640 | 8 | 0.911618 [0.905547, 0.917729] | 0.914176 [0.911164, 0.917198] |
| `-O2` ctest220 | 528 | 2 | 0.953107 [0.937374, 0.969104] | 0.953650 [0.952358, 0.954944] |
| `-O2` ctest220 | 528 | 4 | 0.950603 [0.947398, 0.953819] | 0.951399 [0.950863, 0.951935] |

The no-increase check applies to each workload at each placement. It does **not** imply fewer faults on every individual translation unit. At pad zero a separate [per-child diagnostic](tables/file-groups.tsv) found higher medians on 1 of 220 plain files and 26 of 220 optimized files, with a maximum optimized increase of seven. At optimized pad 2112 the count was 13. [Two fault traces and a relink](MECHANISM.md#which-small-files-still-fault-more) locate most of the residual difference on read-only pages that Embed also touches.

## What is actually shared

- **One scanner.** Clang emits [194 pre-optimization definitions](checks/ir-owners.txt) from `lex.c` into the direct translation unit and none into the optimizer. Both see 16 small inline primitives from `lex_leaf.h`. [After optimization](checks/linked-lexer.tsv), 132 named lexer functions remain, each defined once, with no out-of-line definitions of the 16 inline helpers. The optimizer imports all 56 interface names, including data. There is one [tile core, directive path and inactive-branch scanner](checks/packed-symbols.txt) per linked file. The two [runtime probes](checks/packed-entry.tsv) stop at the very same entry and core on every pad. At zero these are `0x54abc0` and `0x544080`. The engine pointers, callers and subsequent walks differ. [Embed has two entries](checks/embed2-entry.tsv).
- **Plain specialization survives.** The original direct driver, A6, Embed and packed refer to `wf_cc_front` from the same [1,428 functions](checks/front.tsv). There are 20,041 direct relocations in cc and 20,044 in packed. The extra three occur in `wf_lower_local_decl_loop_cold`. No fixed-front reference overlaps the [504 named functions](checks/closure) reached by the direct-edge check from the shared interface. The direct evaluator, lowering and encoder retain references to fixed storage. There is no new mode test per walk step. This makes no claim of byte-identical compiler text.
- **A common layout, separate state.** Seven fields occupy an existing 48-byte alignment gap. The engine remains 506,624 bytes, the micro-op ring starts at byte 64, and all 860 original top-level fields [keep their offsets](checks/abi-final.txt). Jump rows remain 32 bytes. Only the optimizer allocates a separate whole-array column, indexed by row. The optimizer still owns its state. The [first extraction](checks/reject-first.txt) lost the optimizer's installed `spmd.h` lookup. The final cold paths preserve header resolution and speculative refusal.
- **Measured size.** At pad zero the file shrinks from 7,265,808 to 7,050,272 bytes against Embed. The more controlled `twin` to `lean` link removes 165,184 bytes of `.text` and 30,176 bytes from the optimizer constant section. [All sizes](checks/sizes.tsv) include the rejected builds.

## Equal output and remaining limits

1. **On the 9700X**, [the native manifests](checks/native) agree for 1,594 objects across eight corpora per placement per level. That is 25,504 matched outputs for the final candidate. Status, object manifest and both streams matched each original. Startup preflight and postflight each check 3,536 outputs per comparison.
2. **Six projects, three routes.** At pad zero each [release matrix](checks/matrix/packed-results) compares 424 invocations with warnings and again with `-w`. There are 401 accepts and 23 refusals per 424. All 2,544 comparisons matched for direct `-O0` and explicit optimizer `-O0` and `-O2`, including status, object presence, bytes and messages. All 19 comparator controls passed for each route. The historical [43 differences](https://github.com/buster14a/buster/issues/7195#issuecomment-8265675830) between the two original `-O0` routes remain outside this equivalence claim.
3. **Generated code.** At all eight pads the [37 runtime inputs](checks/runtime.tsv) matched the optimized reference byte for byte for both `lean` and `packed`, 592 comparisons in total. These include SQLite with speedtest1, Lua including luac, and radbin. The generated-object rule is satisfied without a runtime speed claim.
4. **Review and checks.** All [16 standard Wavefront gates](checks/gates) passed across four invocations. The standalone, installed-header, warm-batch and error-path checks passed. The module checker has the same 34 findings as the frozen tree after normalizing line numbers. An extra combined ASan/UBSan matrix reproduced a [pre-existing token-paste defect](checks/review/ub-compare.log) on libpng's `pngrutil.c`. The `lean` and `packed` instrumented builds each matched 2,538 of 2,544 under strict sanitizers. A [diagnostic-only patch](checks/paste-diagnostic-only.patch) carries the matching flags column through token-table growth. Both isolated controls matched all 2,544. No timed binary includes this change.

**Scope.** This establishes one shared C lexer with two engines on one frozen build and CPU. Names, remaining preprocessing, declarations, object writing and the walks still have separate compiled code. The result gives no speed budget for the next component. No production changes, merges, shared walks, debug work or changes to #6915.

---
Agent session: 6b375f34-4c50-83eb-9ebc-90b2ee08507c (Codex thread ID, no share URL exposed)
Model: OpenAI / GPT-6

Agent session: mcp:ce42779f-dab7-44af-b6dc-c973751ba082 (T3 thread ID, no share URL exposed)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
