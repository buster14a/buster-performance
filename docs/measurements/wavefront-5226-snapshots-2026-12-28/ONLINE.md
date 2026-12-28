# How much is discovery order costing?

**A bound on an eight-core design is different from a measured speedup.** There is no approved multicore build to time. The first two sections below use only the recorded Zen 5 job durations. The final section uses only the newer, local output sizes and counts. Keep these experiments separate.

## A schedule-independent upper bound

[bounds.c](bounds.c) asks how quickly even an ideal scheduler could finish **given the fixed December 17 job durations**, a fixed release policy and serial publication. It assumes zero discovery overhead, perfect frequency scaling at those durations, no extra copying, ready workers, no invalidations and no new cache or memory stalls. This is an upper bound on speedup under those assumptions. There need not be a schedule that attains it.

| Whole-compile speedup, 8 lanes, free publication, 256 slots | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Wait for parent publication | ≤1.217× | ≤1.197× | ≤1.311× |
| Release on any recorded caller's completion | ≤1.337× | ≤1.275× | ≤1.442× |
| Know the exact reachable set immediately | ≤1.403× | ≤1.299× | ≤1.442× |

With an unlimited queue the second row for RAD Debugger rises to 1.344×. These numbers include the fixed cold remainder from [the historical replay](README.md#what-the-actual-job-traces-allow). Crediting an extra parallel encoder stage here would count work twice.

**One core for the coordinator, seven workers, 256 slots, 500 ns assumed per publication**

| Upper bounds | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Committed parent, deferred phase | 1.850× | 2.313× | 2.094× |
| Committed parent, cold reduction | 15.08% | 14.91% | 18.30% |
| Any caller completion, deferred phase | 3.536× | 4.328× | 4.686× |
| Any caller completion, cold reduction | 23.54% | 20.20% | 27.55% |
| Exact set in advance, cold reduction | 27.71% | 21.95% | 27.78% |

Under these assumptions committed release **cannot meet both decision tests on two inputs**. RAD Debugger falls short of a 2× phase even in this relaxation. Radbin falls just short of 15% cold savings, by 8.3 µs, a smaller difference than many sources of measurement drift. Only lnk remains possible under the bound. The service threshold search found the last constant service times that the committed-parent relaxation still permits at approximately 267 / 483 / 565 ns, respectively. These are necessary limits within the model and give no assurance of success below them. The corresponding bounds with completion hints are about 2,124 / 1,712 / 1,298 ns. Schedule quality can consume most of that gap.

### Derivation and checks

The recorded order fixes ranks 1 through N. Let cᵢ be a job duration, rᵢ its earliest release, Cᵢ a lower bound on its publication finish, d serial publication service, w worker lanes and K held slots. A held slot survives until publication completes. Start with C₀ = 0.

- With committed-only discovery use rᵢ = C of the first naming parent. A root starts at zero. With completion hints use the shortest path from any root, charging c of the source at each edge. A later caller may offer an earlier hint. Cycles are allowed. The exact-set control releases everything at zero.
- Publication j starts no earlier than Cⱼ₋₁ or rⱼ + cⱼ. For each distinct release t in the prefix through j, it must also wait until at least t + ceil(sum of cᵢ for i ≤ j with rᵢ ≥ t, divided by w). This work cannot start earlier than t.
- At publication i, at most K−1 later jobs can have started already. For each i < j, optimistically grant the K−1 largest jobs in (i, j] their entire durations free. The rest need at least their total work divided by w, and at least their largest duration, after Cᵢ. Take the larger and add Cᵢ. This relaxes the choice independently at every cut.
- Take the maximum of all these lower bounds and add d to get Cⱼ. `bounds.tsv` converts Cₙ ticks to the cold estimate using 3,800 ticks/µs. Binary search finds the last d satisfying both Cₙ ≤ W/2 and Cₙ ≤ W − 0.15T, with total traced work W and cold baseline T in ticks.

[exhaustive.h](exhaustive.h) enumerates dispatch subsets at event times, including waiting for the next event, on five-job graphs. It tests all 120 first-parent assignments, three cost and extra-edge patterns, three policies, 1–3 workers, 1–5 slots and 0–2 ticks of publication service. Across 48,600 cases the lower bound never exceeded the best enumerated schedule and was tight in 41,611. All 132 matching historical online schedules satisfied the bound. One slot recovered the serial total plus service. These are checks on the calculation, not timing evidence.

### Checking how close the bounds are

[witness.c](witness.c) searches offline using the entire historical graph, final ordinals and exact job weights. It varies priority for long remaining paths, earlier ordinals and space reserved for upcoming jobs. A second search can admit selected distant jobs and their predecessor chains. The 45 schedules use 256 slots. Each row reports the lower bound on ticks, the feasible duration and their gap. These are controls with advance knowledge. An online implementation has no access to those weights or future edges.

With eight lanes, free publication and the exact set known, the feasible durations are within **0.125 / 0.065 / 0.083 µs** of the ideal work bounds for RAD Debugger, radbin and lnk. With seven workers and 500 ns publication service, all three completion-hint schedules attained the model bound exactly. The online cursor policy pays a separate scheduling penalty.

[certify.c](certify.c) checks the start times independently of the search. It recomputes publication as Cᵢ = max(Cᵢ₋₁, startᵢ + cᵢ) + d, checks eligibility against the parent's publication or earliest caller finish where required, assigns free workers in start order and counts slots held from dispatch through publication. It accepted 68,745 starts and rejected 165 perturbed cases. Use `make witnesses` with the [same input and output settings](README.md#reproduce-the-research). A zero gap certifies optimality only under these fixed costs and constraints.

## Online scheduling without the next serial ID

[online.c](online.c) keeps one bitmap for committed eligibility and one for dispatchable work. It selects by raw definition ID in circular descending order. Completion can offer work, but only publication changes the authoritative set and cursor. The last slot is reserved when the next authorized job has yet to start. The recorded sequence, pass and first parent are assertions after selection. No choice uses the serial ordinal of a future job. Longest-first uses token counts and circular ties. The model still assumes correct edge hints and recorded jobs only.

The 660 historical cases reproduce all 60 matching cursor makespans in ticks and all 18 matching coordinator ratios to their recorded precision. At the same seven-worker, 500 ns, 256-slot setting the following are concrete simulated schedules, distinct from the upper bounds.

| Modeled phase / cold reduction | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Committed parent, cursor | 1.751× / 14.08% | 2.298× / 14.84% | 1.883× / 16.42% |
| Completion hints, cursor | 2.208× / 17.96% | 3.876× / 19.50% | 3.396× / 24.71% |
| Completion hints, longest by tokens | 1.812× / 14.71% | 3.868× / 19.48% | 2.381× / 20.31% |

## Pressure from actual fragment sizes

The [local replay](observation/README.md) supplies a different graph. It has **no clock observations**. Weighting jobs by body tokens or machine operations gives two stress tests. Each assumes seven equal lanes, zero service, 256 slots, completion hints and no CPU cost for discovering or inspecting hints. No cold-time prediction follows from these rows.

`capacity.tsv` charges each admissible speculative job 192 bytes + 4, 6 or 8 bytes per input token, rounded to 64 bytes. Actual need here is the observed payload plus the row-change log. Overflow consumes a full attempt, then waits for the authorized cursor. The cursor has a separate 1 MiB progress area sufficient for every observed job. A zero arena column disables byte accounting entirely. `growth.tsv` permits a completed fragment to shrink or expand its reservation from spare space, with no copying or fragmentation cost. This is an optimistic segmented-storage control.

At validation, a result older than the last observed change to a lexical name in its body or parameter list is retried once at the cursor. This includes some irrelevant changes and misses hidden reads. Hints already sent from stale work remain correct in this model. Real false hints, invalidation of descendant work, copying, scratch and synchronization must be charged separately.

| 1 MiB speculative arena + 1 MiB progress, 6 bytes/token, lexical validation | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Token weights, fixed quota spills → elastic spills | 149 → 2 | 31 → 0 | 98 → 0 |
| Token weights, stale retries with elastic space | 136 | 73 | 191 |
| Token work / span, fixed → elastic | 1.63 → 1.97 | 1.94 → 2.12 | 2.72 → 3.00 |
| Machine-operation work / span, fixed → elastic | 1.63 → 1.97 | 1.89 → 2.16 | 2.79 → 2.96 |

**Design implication** — Price a pre-touched segmented output arena separately from private scratch. Guarantee progress for the next publication even when all other bytes are pinned. In the trace, more memory alone does little for radbin once growth is allowed. Its elastic run repeats 109,942 of 308,578 token units, mostly because observed state changed. The largest affected function's declaration dependencies warrant an exact read audit before expanding the queue.
## When should a changed declaration make a result stale?

[The supplemental observer](observation/access.h) at [560d650c9](https://github.com/buster14a/buster/tree/560d650c9f636f49f7e87ac10687f62c8c5779d1) uses Clang's scalar load and store callbacks on the unchanged emitter, from before the parameter list to the definition's return. The observer excludes itself. For each of the 13 recorded tables it marks individual bytes read before the first local store, over the row extent present at entry. It walks the earlier revision chain for changes affecting those bytes, including newly allocated rows.

**This is a diagnostic sample.** Vector operations, memory intrinsics, inline assembly, uninstrumented fields, changes undone inside the job and optimization can hide dependencies. A wide load can also include irrelevant bytes. A table move fails the test. The sampled driver must still match the production objects and the unsampled job and edge traces. The [Makefile](observation/Makefile) uses a separate `-O1`, `-fsanitize-coverage=func,trace-loads,trace-stores` arm for this experiment.

| Retained jobs with earlier changes | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Lexical name projection | 306 | 127 | 276 |
| Observed binding, tag, type-extra and prototype bytes | 293 | 124 | 277 |
| Above plus observed declaration/type state | 938 | 231 | 694 |
| Of which, original rows / appended rows, possibly both | 881 / 487 | 224 / 110 | 652 / 348 |
| ABI plans or member index flags | 921 | 111 | 459 |
| Symbol index changes | 2,226 | 540 | 1,550 |
| Any observed category | 2,231 | 541 | 1,552 |

The `.reads.tsv` columns contain the latest earlier writer ordinal, or zero. `state` excludes symbol indices, plan-only signature updates and flag-only member indexing. `witness_table` is the one-based index into the 13 table columns, starting at `binds`. `witness_row` identifies one row responsible for the maximum `state` epoch. Fields `initial` and `appended` classify state by extent at entry to the deferred walk. The `.access` files also include check-only jobs. Counts from different categories overlap.

[revisions.h](revisions.h) evaluates 1,200 sensitivity cases on the real job graph, using the last relevant writer only when the job reaches publication. This policy retries a changed input even if it was later restored or could have been resolved locally. Each row identifies the largest stale job and the writer that would force its retry. The scheduler cannot look ahead at that information.

| Seven workers, completion hints, 256 slots, 1 MiB elastic + 1 MiB progress | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Token model retries, lexical → observed state → all | 136 → 460 → 1,364 | 73 → 187 → 523 | 191 → 413 → 1,045 |
| Token work / span, observed state → all | 1.454 → 1.085 | 1.363 → 1.017 | 1.467 → 1.153 |
| Machine-operation work / span, observed state → all | 1.471 → 1.118 | 1.414 → 1.012 | 1.587 → 1.195 |

This illustrates how a conservative validation policy can destroy overlap. It does **not** show that any particular retry is necessary. For example, radbin's largest stale job weighs 35,095 tokens and sees changes at ordinal 188. Private lowering with independent materialization and symbol rebasing still produced identical bytes. Conversely, RAD Debugger's position 825 has no changed lexical name. It failed when the private prologue ignored the raw relocation buffer. [The independent tests](ISOLATION.md) show why identity assignment, private cache state, source semantics and layout have to be handled separately.
