# Review of Wavefront-Opt, buster #4964

**Recommendation — keep the Wavefront direction, revise the design before implementation.** Approve a prototype of the shared semantics and two end-to-end loop optimizations. Keep the 7.5–13.5 ms compile and 10–100× runtime numbers as hypotheses until those experiments establish how much work is required and how much performance is available.

I reviewed [#4964](https://github.com/buster14a/buster/issues/4964) against the amended [Wavefront plan](https://github.com/buster14a/buster/issues/4961), [the engine at `4c2484d6b`](https://github.com/buster14a/buster/tree/4c2484d6bb7a24ee1e9e16ca03ea2165a35e7893), and 9700X records in [buster-performance](https://github.com/buster14a/buster-performance/tree/5c6f598540ad3ae6ce7d526fdede07736588001c/docs/measurements). The issue describes an unbuilt optimizer. I inspected Clang output and ran semantic checks on an EPYC host. All Ryzen numbers below come from the project’s existing records or explicit calculations.

## 1. Fix the handoff before freezing C1

**Blocking · §§2, 6, W0.** M1 is a comparison of standalone prototypes on recordings. M3 integrates the winner. The [M0 report](https://github.com/buster14a/buster/issues/4961#issuecomment-7651929405) counts 61,719 events for 549,647 SQLite body tokens. The amended issue explains that these omit leaves and control records, among others. This recording cannot validate a complete SSA builder or establish the claimed 41% record saving. Constants and local references still have to appear somewhere in C1.

C1 gives evaluation order and structure. C2 determines value, address, branch and unevaluated contexts. C3 does type conversions and pointer scaling. B3 deliberately skips member names. For `p[i].x`, C1 can preserve the subscript and spelling of `x`, while the type of the base determines which field it means. The [current member lookup](https://github.com/buster14a/buster/blob/4c2484d6bb7a24ee1e9e16ca03ea2165a35e7893/src/buster/compiler/c_wavefront_lower.c#L634-L643) uses a 13-bit struct ID and a 19-bit identifier. An 8-bit `arr_dim` cannot encode that field identity directly. Give the row a stable reference to a field path.

Two examples show why the existing metadata needs work.

- [`amp_mask` and its consumer](https://github.com/buster14a/buster/blob/4c2484d6bb7a24ee1e9e16ca03ea2165a35e7893/src/buster/compiler/c_wavefront_lower.c#L9038-L9081) identify token positions and recognize `&x` and `&(x)`. The consumer misses `&((x))`. In `int x = 1; int *p = &((x)); *p = 7; return x;` the last read must see 7. Use resolved declarations and addressable lvalue roots. Account for shadowing, array decay and inline assembly.
- [`WfType`](https://github.com/buster14a/buster/blob/4c2484d6bb7a24ee1e9e16ca03ea2165a35e7893/src/buster/compiler/c_wavefront_base.h#L275-L300) has no volatile bit. [The declaration parser](https://github.com/buster14a/buster/blob/4c2484d6bb7a24ee1e9e16ca03ea2165a35e7893/src/buster/compiler/c_wavefront_lower.c#L1615-L1628) consumes `volatile` and `restrict` without carrying those facts there. Two reads of `*p` for `volatile int *p` must survive load forwarding. A scalar with no address taken may itself be volatile.

**Proposed interface.** Factor the semantic parts of C2/C3 into shared routines or small tables. Each consumer can fuse them into its own traversal. Resolve casts, conversions, evaluation context, qualifiers, effects, object identity, field paths and subscript strides while the tile exists. Keep register choices and machine forms private to each backend. Verify the same typed facts and observable effects for both consumers. Measure any extra work on the fast path.

**Blocking · §§2, 4, phase order.** Phase 1 discards tokens and promises context-sensitive replay inlining. Phase 2 first decides which calls to inline. A caller in tile one can refer to a callee defined in the last tile. The tiny-unit shortcut can also skip the phase containing code generation.

I would order the work as follows.

1. Build unit-owned typed SSA and call-site summaries. Include [deferred inline bodies](https://github.com/buster14a/buster/blob/4c2484d6bb7a24ee1e9e16ca03ea2165a35e7893/src/buster/compiler/c_wavefront.c#L1318-L1326) in the reachable set. Keep stable IDs independent of token storage.
2. Compute the call graph and conservative recursive summaries. Choose bounded inlining and specialization. Clone from retained SSA and locally refold changed regions. Update uses, effects, dominators and loop classifications.
3. Run the common lowering and encoding path for every surviving function. Tiny units can bypass global analysis.

Test a forward call, recursive pair, address-taken inline, caller gaining a loop and a one-function file at every tile size. Charge all copying and refolding to compile time. [#4340 §2](https://github.com/buster14a/buster/issues/4340) explains why its earlier replay scheme could decide first.

## 2. Budget the work that actually runs

**High · §§3, 4, 7–8.** I joined the [#4400 SQLite function census and two work reports](https://github.com/buster14a/buster-performance/tree/5c6f598540ad3ae6ce7d526fdede07736588001c/docs/measurements/tier1-instruments-4400-2026-12-07) by unique function name and checked matching entry counts for all 2,602 functions. Groups use the original function’s loop count. Inlining can change the eventual classification.

| Input group | Functions | Input entries | Rows without inlining | Rows with inlining | Back-end instructions with inlining |
|---|---:|---:|---:|---:|---:|
| Acyclic | 1,810 (69.6%) | 115,258 | 110,732 | 207,345 (28.65%) | 23.2% |
| With loops | 792 (30.4%) | 256,257 | 240,443 | 516,358 (71.35%) | 76.8% |
| Total | 2,602 | 371,515 | 351,175 | 723,703 | 100% |

The five functions with irregular loops alone account for **11.4% of back-end instructions** with inlining. Include them in the first performance experiment. A fast result on acyclic functions leaves most of the cost untested.

Applying §4’s 18–35 and 60–120 cycles per row to the two inlined groups gives **34.7–69.2 M cycles**. At the proposed 450,000 rows and the same mix it gives **21.6–43.0 M**, against a 22–40 M base budget. This is a sensitivity check on older IR. Measure new counts before and after inlining, and define exactly which stages those rates include.

| Budget item | Correction |
|---|---|
| Front end | #4961’s M3 13.5 M cycles cover body binding through buckets. Its M2/M3 rows before body work already sum to 11 M. C1 alone at the 8-cycle guide adds 4.40 M before B3 costs. Time A1–C1 directly. The M5 7.2 M is a speculative whole fast compile. |
| Row storage | Four byte columns and four 32-bit columns cost 20 bytes per row. At 450k rows that is 9.0 MB before side tables. Consider a separate lifetime for `uses`. A 48 KiB e-graph also leaves no L1D space for the other live data. |
| Phase 1 | W0 asks for ≤7 M cycles where §7.1 budgets 8–14 M. Define identical scopes and a baseline that exists. [#4337](https://github.com/buster14a/buster/issues/4337) is a design. |
| Expensive work | At 5.45 GHz, 10 ms buys 54.5 M cycles, enough for 27 kernels at 2 M each. If 5% of the 2,602 functions each consume that allowance the bill is 47.7 ms. Give the unit a deterministic total work limit, rank candidates, and retain the best legal base result on exhaustion. |

For the 9700X, compare one, two and four independent streams over identical functions. The proposed register state occupies six ZMMs per stream, so four streams would use 24 of 32 before tables, masks in vector form and temporaries. Measure useful lane occupancy, spill traffic, refills, misses and total cycles including fallback. #4961’s token occupancy does not tell us SSA occupancy. The project’s [measured sweep work](https://github.com/buster14a/buster/issues/4410#issuecomment-7544672909) is a useful code-quality control.

## 3. Replace the universal speedup gates with measured comparisons

**High · §§1, 4, 7.2, W3–W5.** The most promising wins remove a serial dependence, unpredictable branches or repeated memory traffic. Test those mechanisms before building all five engines.

I compiled the [frozen #2743 kernels](https://github.com/buster14a/buster-performance/blob/5c6f598540ad3ae6ce7d526fdede07736588001c/docs/measurements/tier1-array-loops-2743-2026-11-14/src/kernels.c#L171-L234) and small probes with Clang 19.1.7 and 22.1.8 at `-O3 -march=znver5`. For each compiler, the individual `.text` sections at `-O2` and `-O3` matched byte for byte for matrix multiply, prefix sum, byte search, byte count and table CRC. The [archived measurements](https://github.com/buster14a/buster-performance/blob/5c6f598540ad3ae6ce7d526fdede07736588001c/docs/measurements/tier1-default-2026-12-01/kernels.tsv) use [Clang 23.1.4 at -O2](https://github.com/buster14a/buster-performance/blob/5c6f598540ad3ae6ce7d526fdede07736588001c/docs/measurements/tier1-default-2026-12-01/README.md#L11-L18). Their four-placement medians below help screen targets. A fresh matched `-O3` run remains necessary.

| Candidate | Finding and decision |
|---|---|
| Bounded byte search and compaction | Both compilers left `k_find_u8` and a simple positive-integer filter scalar. Start here. The [frozen search](https://github.com/buster14a/buster-performance/blob/5c6f598540ad3ae6ce7d526fdede07736588001c/docs/measurements/tier1-array-loops-2743-2026-11-14/src/harness.c#L64-L74) places the only match at the last byte. Add first, middle, absent and short cases, and vary filter selectivity and predictability. |
| Byte reversal and population count | Both compilers emitted four ZMM `vgf2p8affineqb` operations per 256-byte main iteration for ordinary mask-and-shift C, and `popcnt` for the clear-lowest-bit loop. Matching those idioms provides no mechanism for the advertised 40–64× win. Keep as parity tests. |
| Prefix sum | The recorded 1.016 cycles/element leaves **1.63 cycles per 16 elements** at 10×. Four [ZMM `valignd` operations](https://github.com/buster14a/buster/blob/4c2484d6bb7a24ee1e9e16ca03ea2165a35e7893/src/buster/compiler/x86_zen5_rows.c#L1743) at 0.5 cycles each already need about 2 cycles of shuffle throughput. Carry propagation adds a dependency. Revisit the algorithm or the gate. |
| Matrix multiply | The frozen FP32 loop is `i-k-j` at [N = 32](https://github.com/buster14a/buster-performance/blob/5c6f598540ad3ae6ce7d526fdede07736588001c/docs/measurements/tier1-array-loops-2743-2026-11-14/src/harness.c#L11-L21). Clang emits four ZMM FMAs per main inner iteration. At the archived 0.336 cycles per scalar update, the ceiling is about **10.7×** at 32 updates/cycle for this math, or **8.1×** at 75% of peak. A 1024² `i-j-k` case is a separate experiment. Publish both orders, several sizes, rectangular tails, alias guards and packing costs. |
| Table CRC | The frozen kernel accepts a table pointer, and the harness initializes the table at runtime in a different translation unit. Constant-table recognition cannot fire on this input under separate compilation alone. Add a visible constant-table variant, or charge a guarded runtime check. |

The [5.3× byte-count result](https://github.com/buster14a/buster/blob/4c2484d6bb7a24ee1e9e16ca03ea2165a35e7893/docs/tier1-loop-vectorization.md#L316-L326) against Clang `-O2` is a useful precedent. In that same experiment the 19-loop geometric mean took **1.30× Clang’s time**. Report both the best cases and the full distribution. For applications, give profile coverage. Speeding a region up 10× needs it to consume 37% of baseline time to yield a 1.5× whole-program gain.

## 4. Correctness conditions for accepting rewrites

**Blocking · §4 and §9.** Add negative cases to each optimization’s entry criteria. A valid exported IR can still encode a wrong transformation.

- **FMA.** Preserving `k` order leaves contraction unresolved. With FP32 `a = 1 + 2⁻²³`, `b = 1 − 2⁻²³`, `c = −1`, I got **0** after two roundings and **−2⁻⁴⁶** from `fmaf`. Split contraction-permitted, contraction-disabled and observable floating-environment tests. Preserve allowed exception behavior and prove dependence safety before changing loop order. Use FMA peak only where legal.
- **CRC.** Take the reflected CRC-32 table `T` and define `U[i] = T[i] ^ (i & 1)`. I checked all 65,536 pairs. `U` is linear and has the same `U[128]`, which determines the reflected polynomial, yet `U[1]` differs. Regenerate and compare all 256 entries from the candidate polynomial and verify the actual update, width, initialization and finalization.
- **Search and compaction.** Aligning down proves a page property. Prove that extra reads are unobservable and safe under the target contract. Initially require a readable bounded span, ordinary memory and a pure predicate. For compaction, prove byte ranges and strides, avoid speculating trapping work on discarded lanes, and write exactly the selected elements. Test sentinel, guard-page, overlap and one-element cases.
- **Layout and loop motion.** Field identity alone cannot justify splitting objects. Check escapes, external ABI, bytewise observations, unions and unknown calls. Require dependence proofs or guarded fallback for aliases and unknown distances. A write-free loop can still make a hoisted load fault on a zero-trip input.

## 5. Treat the cost model as a ranking heuristic

**High · §§3–5.** Fix the following before using Engine E to choose code.

- The project’s [measured rows](https://github.com/buster14a/buster/blob/4c2484d6bb7a24ee1e9e16ca03ea2165a35e7893/src/buster/compiler/x86_zen5_rows.c#L1140-L1144) give two independent plain ZMM loads per cycle, one indexed load or one ZMM store per cycle for those forms. Measure mixed kernels before assuming three loads and two stores. [Pipe bits describe contention with blockers](https://github.com/buster14a/buster/blob/4c2484d6bb7a24ee1e9e16ca03ea2165a35e7893/docs/x86-zen5.md#L203-L209). They cannot assign exact physical ports. The [encoder](https://github.com/buster14a/buster/blob/4c2484d6bb7a24ee1e9e16ca03ea2165a35e7893/src/buster/compiler/x86_64_encoder.c#L2953-L2964) supports GFNI and VPCLMULQDQ, but their cost rows are absent at this revision.
- Divide by unroll factor only after modeling the transformed dependence graph and normalizing all terms to the same amount of work. Four serial updates of one accumulator still have four dependent operations. Only truly independent chains hide that latency.
- The advertised three-instruction victim selection compiled to **14 instructions through `tzcnt`** in the standalone probe, including four `vpmaxud` instructions. Inlining can change the count. Measure the complete allocator. The [encoder also looks up three columns](https://github.com/buster14a/buster/blob/4c2484d6bb7a24ee1e9e16ca03ea2165a35e7893/src/buster/compiler/c_wavefront_encode.c#L180-L184). One permute covers one 128-byte column.

## 6. The next decision

1. **During M1**, agree on typed semantics and a complete trace. Freeze matched inputs, flags, outputs and negative tests. Keep `-O0` independent of optimizer-only storage.
2. **Before committing to the schedule**, run one complete path on real bodies including `sqlite3VdbeExec`, `yy_reduce` and `luaV_execute`. Compare stream counts at equal coverage. Publish rows, bytes, retries, spills, fallbacks and cycles for each stage. For each stage compare its best isolated kernel, its cost in the full pipeline and a lower bound from its limiting resource. A 50% retiring share alone cannot establish peak useful throughput. Follow [#4961’s cold launch-through-exit protocol](https://github.com/buster14a/buster/issues/4961) and report warm timings separately.
3. **Alongside the prototype**, establish the available gain with hand-written AVX-512 controls for bounded search and compaction. Compare identical C inputs with pinned Clang `-O3 -march=znver5`, matching FP, aliasing and link visibility. Compare the optimizer against both Clang and the controls. If the hand-written version cannot reach the target, revisit that target before building search infrastructure.
4. **Expand selectively.** Keep measured wins from the sweep back end. Add deeper search only when direct recognition leaves a demonstrated gap. Track compile time, generated runtime and code size separately, with regressions and coverage visible. Use static estimates to limit compiler work and actual profiles to establish runtime coverage.

### Reproducing the checks

[checks.py](checks.py) contains the original C probes, the CRC counterexample and the function-level calculation. It verifies the seven input blobs against the linked performance snapshot. The standalone probes work without a checkout. For the full run, point `--performance` at [this revision](https://github.com/buster14a/buster-performance/tree/5c6f598540ad3ae6ce7d526fdede07736588001c) or a checkout with identical inputs.

```sh
python3 checks.py --clang clang-22 --objcopy llvm-objcopy-22 --performance /path/to/buster-performance
```
