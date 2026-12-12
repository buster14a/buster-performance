Tracking issue for the optimizing path once the wavefront engine (#4961) is the front end: how the optimizer gets its input, how fast it compiles, and where its code passes clang's. It is a design: the session that wrote it builds nothing. A session that takes a milestone claims it in a comment here or on the sub-issue first (`AGENTS.md`, "Issue ownership").

**This replaces the first version** ("Wavefront-Opt", [kept as reviewed](https://github.com/buster14a/buster-performance/blob/main/docs/measurements/wavefront-opt-review-2026-12-12/issue-4964-as-reviewed.md)), which two reviews found not ready and whose author accepted the corrections ([reviews, checks and response](https://github.com/buster14a/buster-performance/tree/main/docs/measurements/wavefront-opt-review-2026-12-12)). What changed is under "Dropped from the first version".

## The answer to the prompt, measured

The owner asked for an optimizer path at one Zen 5 thread's full throughput whose code is orders of magnitude better than clang's. Measured on the 9700X against Clang 23.1.4 at `-O3 -march=znver5`:

- **Orders of magnitude exist for a few loop shapes clang leaves scalar**, on inputs that favour the transform: 43× to 120× on strict floating-point sums in a nest (the matrix product, with the same bits), 15× to 46× on a FIR filter, up to 127× on a table CRC, up to 280× on compaction, up to 61× on an early-exit scan, 28× to 54× on small tables. Each has inputs where the gain is small ("Track 2").
- **They do not exist for whole programs.** SQLite and Lua hold almost none of those loops: clang reports no strict floating sum in `sqlite3.c`, and Tier 1's vectorizer takes 4 of 2,190 loops in speedtest1's build. Today's best optimizing path is 1.09 times clang -O2's cycles on speedtest1 and 1.045 on Lua. The honest program target is parity, then a measured lead.
- **Compile time is open.** Today's optimizing compile of `sqlite3.c` is 450 ms; #4336's gate is 45 ms; no stage has a kernel that shows its floor ("The ladder").

## Decisions taken with the owner (2026-12-12)

1. **A bake-off decides how the optimizer gets its input from wavefront**, on `sqlite3VdbeExec`, `yy_reduce` and `luaV_execute`, before anything is locked.
2. **Two tracks from the start**: the programs, and loop transforms past clang.
3. **This issue is rewritten in place.** The wavefront typed output (#4966) and each loop transform (#4967 to #4971) are sub-issues. #4336 to #4340 keep their text and claims.

Kept from #4961 and #4336 without change: #4961 is throughput only and gets no hook from here; #4410's milestones stand. The typed output's variant unit touches the lowering's files, which #4961's M2 also may: K2 is agreed with that track before it starts.

## Where things stand

| | measured | record |
| --- | --- | --- |
| `-c sqlite3.c`, wavefront, no optimization | 55.4 M user cycles warm, 12.1 ms a cold process | `wavefront-m0-2026-12-12` |
| #4961's M1: that lowering rebuilt as five passes over records | refuted today: 62 to 87 cycles a body token, where the fused loop above takes 49.2; M3 is skipped and the lowering stays as it is | `wavefront-m1-2026-12-12` |
| `--tier1 -c sqlite3.c`, one lane | 6,733.7 M instructions, 2,923 M cycles, 544.5 ms | `tier1-sweeps-m1a-4410-2026-12-09` |
| the same with `--tier1-sweeps=back` | 5,123.4 M instructions, 2,392 M cycles, 450.1 ms | the same |
| of which before the tiers (full pipeline's front end, checker, lowering) | 121.8 ms | `tape-stream-handover-4191-2026-12-05` |
| speedtest1, Lua: sweeps' code over clang -O2's cycles | 1.09, 1.045 | the M1a record |
| 19 array loops over clang -O2 | 1.32 on 2026-11-23 (#4336's 3.37 is older) | `tier1-vectorize-default-2743-2026-11-23` |
| the compiler built by itself over clang's | 2.53 to 2.88 on 2026-11-12, before unit inlining; nothing newer | `docs/tier1-unit-inlining.md` |

What exists of the optimizer: legacy Tier 1, and the sweeps' back half on legacy IR (`tier1_sweep.c`, 1,237 instructions a row for emission). Not built: Sweep 1, `Tier1Ir`, the prescan, the unit stage, the loop engine (#4337, #4340), and any typed output from wavefront. Tape's stream sink (#4191) takes integer and pointer scalars only and nothing reads it.

## 1. The optimizer's input: one row format, a sink on today's lowering, a bake-off

#4961's M1 was refuted while this was written, so there is no C1 record stream to build on: wavefront's lowering stays the fused loop over tokens it is today. The typed output is therefore **a second sink at that loop's reductions**, the form #4191 gave the tape path.

**Shared by both candidates, so nothing else waits for the bake-off:**

- **A sink variant of the lowering.** The lowering's files compiled a second time with hooks at the reductions, as `c_tape_stream.c` does for tape, so that plain `-c` keeps its code. Where the engine writes micro-ops, the variant writes typed entries.
- **What the engine does not keep today, kept by the variant:** exact integer rank and signedness, qualifiers, pointee, struct or union, function type, explicit conversions and lvalues, resolved declarations. A construct it cannot type refuses its function with a reason; it is never given a default. (Today every `fail_reason` is a capacity limit: an unknown name is an `int` in a register, an unknown member is offset 0.)
- **The typed stream** (`Tier0Function`, `typed_stream.h`) as what leaves a function. It makes `tier0_validate`, `interpreter_typed_run`, Tier 0, legacy Tier 1 and the sweeps consumers of wavefront's output, and the full pipeline's lowering its oracle, function by function. That oracle is how the engine's approximations get found.
- **One row format**, #4337's `Tier1Ir`, from one builder. Folding, numbering, forwarding and replay are the builder's and are written once.
- **Unit order.** A unit's streams exist before the unit stage decides inlining; tokens go tile by tile. (The first version discarded what replay needs.)

**The candidates differ in how a function's first build reaches the builder.** A: the sink writes the stream and the builder reads it. B: the sink calls the builder's entry points as it reduces; the stream is still written, for replay into callers and for `--verify`.

| | work | where | needs | gate |
| --- | --- | --- | --- | --- |
| K1 | The builder with the stream reader, on the three functions from the full pipeline's streams | main; it is #4336 Step 2's first slice | nothing | Rows exported to `IrFunction` agree with legacy by the interpreter. The reader's share of the builder's cycles reported, and cycles and mispredicts a row for the reader as #4337 has it, table-driven, and two and four functions at once |
| K2 | The sink for the three functions | the engine's lowering, as a variant unit | agreement with #4961's M2 on the files both touch | `tier0_validate` passes; the stream equals the lowering's, or behaves the same in the interpreter; each difference is filed as a gap of the engine; plain `-c` retires the same instructions |
| K3 | The sink driving K1's builder directly | the same variant | K1, K2 | Rows identical to candidate A's |
| K4 | The decision | a record | K3 | B only if it saves 25% of the cycles from reduction to rows and 1 M user cycles on `sqlite3.c` by a whole-input estimate (uncovered functions charged at A's cost). Otherwise A |

- **The three functions** hold 38,874 typed entries (18,143, 8,471 and 12,260) and need atomics, jump tables, aggregates by value, volatiles and address-taken labels: the hard families first. `sqlite3VdbeExec` and `luaV_execute` have 6 and 84 irregular loops.
- **What B can save is small by construction**: replay reads callees' streams, and 94% of `sqlite3.c`'s direct calls are to the same file, so the stream is written either way. K1's first number, the reader's share, may settle K4 before K3 is built.
- **Refuted if** K2 cannot match the lowering on these functions without a type table the engine does not have: then the typed output is a second front end in cost, and the owner chooses among building it, keeping tape's sink for optimizing compiles ("Owner's options"), and the full pipeline's front end (121.8 ms).
- Details, the engine's gaps and the order of families: #4966.

## 2. Track 1: the programs

- **Gates: #4336's, unchanged.** speedtest1 ≤ 1.00, Lua ≤ 0.98, the 19 array loops ≤ 1.05, the compiler built by itself ≤ 1.05, each over clang -O2; no Lua script slower than legacy. #4410's milestones 1b to 1d keep their claims.
- **Baselines first (P0):** the array loops on current main; the self-built compiler on the AVX-512 host; a `gap.c` attribution after M1a. Three figures above are too old to gate on.
- **No target past those gates** until an attribution names a mechanism and its size. The one such effect measured so far, a dispatch loop that straddles a line, is 0.5% of speedtest1 (#3909).
- **The form of each loop is chosen by a prototype, and M1 is the first evidence.** #4961's M1 split a lowering into passes over records: on `sqlite3.c` mispredicts fell from 0.87 to 0.27 a token, instructions rose to about 195 a token with their table loads, and the passes took 62 to 87 cycles a token across the corpora where the fused loop takes 49.2. Four functions at once ran 1.3 to 1.5 times faster than one and still lost. So the builder starts as #4337 has it, one ordered pass; K1 measures a table-driven reader and two and four functions at once against it before either is adopted. The repository's batching of whole stages (−2.8%, `docs/tier1-one-allocation.md`) points the same way.
- **Where the rows are.** Functions without a loop are 69.6% of `sqlite3.c`'s functions, 28.65% of its inlined rows and 23.2% of the back end's work; 144 functions of 1,024 rows or more hold 61.5% of the rows. A fast path for acyclic functions is worth that much.

### The ladder

`--tier1 -c sqlite3.c`, one lane, user instructions in millions (723,703 rows with legacy inlining).

| stage | legacy | sweeps today | #4336's plan |
| --- | ---: | ---: | ---: |
| before the tiers | 1,354 (full pipeline) | 1,354 | tape 165, wavefront 114 for a whole unoptimized compile |
| rows built: unit stage, summaries, lowering, expansion, passes | 2,021.1 | 2,021.1 | 42 to 87 |
| loop passes | in the row above | in the row above | 3 to 8 |
| selection | 792.8 | 792.8 | 25 to 50 |
| emission and publishing | 2,566.0 | 955.6 | 50 to 100 |
| **the pipeline** | **5,379.9** | **3,769.5** | **120 to 245** |

- Every cell of the last column is a plan with no kernel behind it. A stage's figure becomes a gate when a prototype on real rows has measured it, as #4961's rule 6 says. K1 is the builder's; #4410's 1b and 1c are the back half's.
- No bound is given yet. Each prototype reports its kernel alone, its cost in the pipeline, and the limit that bounds it, as #4961's M5 does.
- An optimizing compile also pays for the typed output and its reader; K4 measures both.

## 3. Track 2: loop transforms past clang

Built in today's loop passes (`ir_vectorize_loops.c`, with the interpreter as oracle), ported when #4340's loop engine exists. A transform is admitted only with all of these: clang's assembly for the plain loop; a hand-written ceiling on the 9700X with the inputs that lose; a census (its recognizer in report-only mode is its first milestone); legality conditions with tests that fail without them; the cost of its guards.

Ceilings: plain loop's cycles over the hand-written form's, medians ([first set](https://github.com/buster14a/buster-performance/tree/main/docs/measurements/wavefront-opt-review-2026-12-12), [second set](https://github.com/buster14a/buster-performance/tree/main/docs/measurements/optimizing-path-design-2026-12-12)).

| | transform | ceiling | where it is small |
| --- | --- | --- | --- |
| T1, #4967 | Strict floating sums in a nest, vectorized across the outer loop with each sum's order kept | Matrix product without allocation: 43× to 120×, 73% to 98% of two fused multiply-adds a cycle, same bits; 36× to 66× with contraction off; 37× to 52× for `double`. FIR: 15× to 46× | 3.4× to 4.8× over the same product written i-k-j; 3.2× to 3.4× where the outer dimension is not contiguous (matrix times vector); nothing for a single sum |
| T2, #4968 | Compaction: register compress and a masked store | `uint8` 280×, `uint32` 71×, `uint64` 35×, at half kept | 5.7× (`uint32`) and 3.1× (`uint64`) at 1% kept; 4.8× over a source already written without the branch |
| T3, #4969 | Early-exit scans by aligned blocks | 61× with the hit at byte 4,095 | 1.8× at byte 7, 8.6× at byte 63 |
| T4, #4970 | Small tables in registers | 52× (16 entries), 54× (64), 28× (256) | |
| T5, #4971 | Table CRC by carry-less multiplication | 127× at 65,536 bytes, 70× at 1,024 | 3.0× at 16 bytes, 7.8× at 64 |

- **Census so far.** Clang's own remarks on `sqlite3.c`: 2,252 loops, 50 vectorized, no strict floating sum, 321 not countable, 635 with a value carried out. On the compiler's main unit: 3,005 loops and one strict floating sum, in a measurement tool. Those are upper bounds for T2, T3 and T5, and T1 has no instance in either. The corpora for each census: `sqlite3.c`, Lua, musl, RAD, the compiler's sources, and a numeric set chosen in #4967. A transform with no instance outside the suite waits for the owner's word.
- **Gate for each:** the compiler's code for the plain loop within 1.25 times the hand-written form's cycles on the stated inputs; no more than 3% slower than today's code on the losing inputs; the plain loop's bytes; guards and compile time reported.
- **The suite** gets these loops beside #2743's, with their hand-written forms as a third build.

## 4. Correctness

- **Oracles:** the stream validator and interpreter; the full pipeline's lowering against wavefront's records; unoptimized against optimized code on the corpora; Csmith and YARPGen; `--bisect-fn`.
- **Negative tests a transform must fail without its condition:** a guard page after the last byte a plain loop reads; contraction on and off; `volatile` and atomics; overlapping operands; zero-trip and one-element loops; NaN and −0.0; a table that is linear but not the polynomial's.
- **Budgets in work units** (candidates, rounds), never host cycles, so objects stay byte-identical.
- **Two faults the reviews found are fixed by construction:** early exits read aligned blocks only, and compaction stores under a mask.

## Dropped from the first version

- **A second optimizer inside wavefront**, its row format and strata: the sweeps are the optimizer; only the reader is in question.
- **Hooks on #4961's M1**, and forking after C1: C1 had no types, and M1 has since been refuted.
- **Rules clang already applies**: `vgf2p8affineqb` bit reversal, `vpternlogd`, the bit-count loop, closed forms, `strlen`. They stay as parity tests.
- **Measured under their claims:** histogram privatization (0.9× to 1.8×), 32-bit prefix sums (3.1×), sorting networks (0.7× on sorted input, integer keys only).
- **Without a kernel or a census:** outer-loop vectorization over gathers, AoS to SoA, the e-graph, an exact cost solver, profile-free layout.
- **The program gates** 0.85× and 0.80×, and every compile-time row that was a plan on a plan.

## What would refute this plan

- **K2 fails** as above: the optimizing path keeps another front end until wavefront has a type table.
- **No builder form reaches #4336's row for it** (42 to 87 M instructions on `sqlite3.c`): the ladder is restated before anything else is built on it.
- **A transform's census finds nothing** in real code: it is a benchmark feature, and the owner decides whether to carry it.
- **The gap to clang on the programs stays in the back end** after 1b to 1d: Track 1's order changes to follow the attribution.

## Owner's options (not in the plan unless chosen)

- **Tape's sink for optimizing compiles.** #4191 has three slices merged against exact semantics (Lua: 478 of 1,104 functions taken, all equal to the lowering's). Wavefront's sink starts from none and needs a type table first. Keeping the tape path's front end behind `--tier1` while `-c` moves to wavefront is the cheaper road to a fast optimizing compile; it keeps two front ends alive.
- **Building a transform whose census finds nothing**, as a demonstration.

## Provenance

- **Sub-issues:** #4966 (the typed output), #4967 to #4971 (T1 to T5).
- **Records:** [the review](https://github.com/buster14a/buster-performance/tree/main/docs/measurements/wavefront-opt-review-2026-12-12) (first ceilings, clang's output, both reviews, the first author's response) and [this design's](https://github.com/buster14a/buster-performance/tree/main/docs/measurements/optimizing-path-design-2026-12-12) (second ceilings, the census, a script that recomputes this body's arithmetic).
- **First version:** OpenCode session `ses_d9596223affeN394Vup4j53w52`, Gemini 4 Neon. **Reviews:** this session's, and GPT 6.3 Astra's as the owner relayed it (no session identifier given): its census join by function, the phase-order fault, the CRC counterexample and the contraction case are used above.
- **Rewritten on 2026-12-12** at the owner's direction ([claim](https://github.com/buster14a/buster/issues/4964#issuecomment-7654801204)).

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnuzeJ4BKzRe1HPXDyD)
Model: Anthropic / claude-fable-5-2

---
_Generated by [Claude Code](https://claude.ai/code)_
