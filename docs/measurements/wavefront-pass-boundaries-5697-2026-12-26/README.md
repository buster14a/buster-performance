# When to split a Wavefront pass

[buster#5697](https://github.com/buster14a/buster/issues/5697) · 26 December 2026 · Ryzen 7 9700X, one core.
This analysis uses existing records only. **Keep the body parser fused, the encoder and B2
split, and the unconditional lexer stores.** After a split the parser still has to follow its
stack. A packed micro-op carries enough information to encode it alongside 15
others. Both the encoder and B2 save instructions even after paying for their buffers.

## One rule

Compare schedules on the same input. Count per original item, including items that fall back.
For each schedule let `H` count the instructions to pack, write, read and unpack the state.

```text
I = H + ordered work + guards + Σ (items processed per input × instructions per group / useful lanes)
useful lanes = independent width × occupancy
Δcycles = 0.185 ΔI + 27 Δm + ΔX                 (candidate minus baseline)
```

`m` counts branch misses, including dispatch and fallback. Credit a removed branch only where the
consumer can use the answer without testing it again. A recurrence allows one lane per independent
stream. For a first estimate of `H`, divide bytes written and read by useful bytes per transfer,
then add packing and unpacking. `X` covers changes in exposed stalls from instruction supply
and data locality. Check bytes per item times the window size. A sequential buffer that stays
hot pays through `H` alone. **Split only if the saving clears the proposed gate**, including
any coverage requirement.
At equal locality one avoided miss buys about 146 extra instructions.

## Fit to the five decisions

SQLite throughout. The arrows give baseline → candidate. Bytes describe the values crossing the
cut, excluding padding. The counters do not isolate register lifetimes or all of `H`. The table
distinguishes source estimates and partial counts from measured totals. Never add `H` to those totals.

| Boundary and item | State and handoff instructions per item | Misses per item | Downstream width and dependence |
|---|---|---:|---|
| [M0] → [M1], body token | 15 B of token slots + 32 B × 0.554 records = 32.7 B. About 3.66 transfer instructions for the main stores and record reads alone (estimate below). | 0.869 → 0.280 | B3b classifies 64 tokens. C1-T4 runs four functions, one dependent token stream each. C2/C3 use eight lanes. |
| [V4-B], body token, 41 Fast-Type shapes | [Analyzer] outputs 1 B shape + 2 B descriptor per statement. At 73,579 statements / 542,731 tokens that is 0.407 B and 0.542 instructions for two scalar stores and two loads per statement, assuming known spans. | [0.671][stock body] → 0.464 at best in the dispatch model | Up to 64 tokens per mask, one statement. Parsing, types and fallback still depend on prior state. No engine arm. |
| [V4-C], micro-op, `direct_opt` → `stock_unpacked` | 8 B packed in a 64 KiB ring. [Producer] attributes 2.5535 M engine instructions to pack/store, 8.72 per mop. [Two 64 B reads and two shuffles] per full group add 0.25 before field decoding. | 0.332 → 0.115 | 1 → 16 independent encodings. Byte positions use a prefix sum. |
| [B2], IR row, A → B | 32 B of [IR columns]. [Stage state] adds 8.25 B for block, use count, live and barrier bits, then 32 B × 213,705 virtual mops / 282,115 rows = 24.24 B. Ideal full-width store and reload of those 32.49 B costs 1.02 instructions. | 9.48 → 2.81 | 64 independent opcode bytes or 16 dwords. Graph liveness, folds and register choices retain order. |
| [LEX] → INTERN, raw token, stock → [guard16] | 6 B (kind, length, 32-bit offset). Clean block estimate, 25 pack/store instructions × 57,271 emissions / 671,739 tokens = 2.13, including 0.34 vector stores. Guarding the second offset store with `ntok > 16` saves 0.296 instructions measured. | 0.159 → 0.177 | 64 kinds or 16 offsets at once. Independent lanes after boundary repair. Rewinds and interning collisions need order. |

[M1 layout] reserves value, tag, class, skips and packed class/skip (8+1+1+1+2+2 B, some sparse or
duplicated). Record, tree, children and C2 destination each take 8 B × 299,705 records.
Count four B3b stores per 64 tokens, three C1 writes per record, four C2 transfers per eight
and three C3 reads per record.
That omits token reloads, scratch, tails and retries. The [M1 sum] adds `b3, b3b, c1_t4, c23`
once (151,817 misses, 105,291,015 instructions / 541,408 covered tokens). [M0] covers all 549,647.
These are standalone passes versus a stage, with [one M1 layout] and partial semantic agreement.

Both B2 arms run liveness, matching and allocation. Their difference includes layout and algorithm
changes. The 1.02 counts only the main internal buffers at 64 B per transfer. It omits per-block
tables, other scratch and the initial row conversion. [V4-C replay] starts from unpacked
fields on both sides. Prepacking its input drops the split arm from 54.09 to 33.60 instructions
per mop, a difference that also includes the change in input format.

Fix the mixed instruction price from the [payoff fit]. B2's change implies
`(87.10 − 0.185 × 193.18) / 1.8818 = 27.29` cycles per miss, rounded to 27.
This effective price absorbs other differences between arms. It lies within the
[body estimate] of 26–31. The following sign check sets unisolated ΔX to zero.

| Boundary | Total instructions per item | Model Δcycles per item | Recorded cycles per item or census result |
|---|---:|---:|---|
| M1 | 81.46 → 194.48 | +5.03 | 49.24 → 72.67. The rule underprices the dependent work. Retired operations rose 2.8×. |
| V4-B | 85.14 → unknown | At most 5.60 saved from branches | Even branch-free handlers miss [both gates]. Fast-Type covers 47.85% against 60%. After dispatch the [net] saving is 112.5 K of 364.18 K (30.9%), short of 120 K and 35%. |
| V4-C | 87.30 → 54.09 | −12.00 | 26.99 → 12.84 on the same 292,944 unpacked events. |
| B2 | 1,038.2 → 353.4 | −306.8 | 479.47 → 170.71 (135.26 → 48.16 M user cycles). Row conversion separately costs 10.25 M instructions (36.33/row) and 4.44 M cycles. B wins either way, still above the 31 M target. |
| LEX only | 27.33 → 27.03 | +0.44 | 12.72 → 13.51. Segments holding 54% of tokens fit in 48 KiB L1D. The largest fits in L2 (184.1 KiB). Even dropping the second store unconditionally in isolation saves just 0.0464 M cycles. |

This is a fit to decisions. V4-B has no timed split, and #5221 changes stores, keeping both passes.
At 25.6–35 cycles per miss all four signs hold. The magnitudes for M1 and LEX are poor.
At 27 cycles the misses M1 avoids pay for 86 extra instructions per token. It adds 113.

## Predictions fixed before timing

These two points extend the [earlier estimates]. Use the [B2] frozen `sqlite3.wfir` and Arm B
at `8d3fbe8878`, 282,115 input rows, unchanged `WFMOP1`. Score each change alone on the 9700X
using §3's medians of `cyc:u` and `bmiss:u` across placements 0/512/1024, ten iterations per
process (one for `load`). Exclude loading and conversion.

**[#5678] K-Match batched by rule — 35.47 cycles and 0.363 branch misses per IR row**
(10.01 M cycles, 102.5 K misses, `(match − live)/10`). Faster than 11.04 M, short of the 9.5 M goal.

- [Symbol samples] put 17.45% of B2's 793.8 K misses in the matcher itself. Assume a key removes
  70% of those, leaving helper and fold tests. Assume two misses per rule batch of 50 dispatched rows
  (roughly 80 occupied rules per 64 functions). Use #5701's [visit count] of 161,434 after skips
  and folds as a proxy for this revision.
- Budget five cycles per input for 64-wide keys, lookup, compression and restoring output order
  (net `0.185 ΔI`, about 27 extra instructions per row).
  `Δm = (2 × 161434/50 − 0.70 × 0.1745 × 793800) / 282115 = −0.321`.
  Add `5 + 27 Δm` to 39.13 cycles. Reaching 9.5 M needs 84% of the matcher's misses removable.
  At 70%, keys explain 97.0 K of 193.0 K misses, barely above #5678's 50% census gate.

**[#5620] Cross-function stage batching — 47.95 M cycles** (169.95/row, `(all − load)/10`).
Expect a 0.21 M saving, below the 1.2 M required to proceed. Run each unchanged stage across
a window of functions fitting 1 MiB including scratch, oversized functions alone. Assume flat
branch misses.

- [B2] §3.1 gives 156.80 M Op-Cache and 14.17 M decoder ops after load subtraction. Assume the
  12/10/16 KiB stages run separately and Op-Cache supply rises from 91.7% to 96%. That moves
  `14.17 − 0.04 × 170.97 = 7.33 M` ops. Use the [synthetic test]'s 0.07 cycles per instruction
  as a proxy per op, saving 0.513 M. Give no separate credit to the [unreliable 0x81] L1I count.
- Budget one extra read of 32 + 8.25 + 24.24 B/row, about 284 K lines, at one exposed cycle each (assume
  90% overlap of [ten extra cycles] from L2). Allow 32 scheduling instructions per function.
  `48.16 − 0.513 + 0.284 + 0.185 × 32 × 2544 / 10⁶ = 47.95 M`. At two cycles per line it loses.

**Falsifier.** For either prediction, if `abs(predicted − measured) / measured > 0.30` in
cycles, **discard this rule for go/no-go decisions**. Keep the points fixed even if the census
changes the assumptions. Also report the paired saving and which side of each gate it lands on.
A no-op could pass both absolute-cycle tolerances. An unbuilt arm remains untested.

[M0]: ../wavefront-m0-2026-12-12/perf_stages_sqlite3.txt
[M1]: ../wavefront-m1-2026-12-12/README.md
[M1 layout]: https://github.com/buster14a/buster/blob/fc0c4bf724b63e9648e690acf6de119eca3cff5d/tools/wavefront/wf_kernels.c#L715-L748
[M1 sum]: ../wavefront-m1-2026-12-12/raw/sqlite3_p0.json
[one M1 layout]: ../wavefront-engine-review-2026-12-12/README.md#one-code-layout-not-three
[V4-B]: ../wavefront-5484-v4b-stream-entropy-census-2026-12-18/raw/v4b_analysis/sqlite3_summary.txt
[stock body]: ../wavefront-5484-v4b-stream-entropy-census-2026-12-18/raw/hw_stock/sqlite3/perf_stages.txt
[both gates]: ../wavefront-5484-v4b-stream-entropy-census-2026-12-18/README.md
[Analyzer]: ../wavefront-5484-v4b-stream-entropy-census-2026-12-18/scripts/wf_v4b_analyze.c#L1063-L1064
[net]: ../wavefront-5484-v4b-stream-entropy-census-2026-12-18/raw/report/synthesis_full.md
[V4-C]: ../wavefront-5484-v4c-direct-lut-census-2026-12-18/summary/part2_replay_med3.tsv
[V4-C replay]: ../wavefront-5484-v4c-direct-lut-census-2026-12-18/README.md
[Producer]: ../wavefront-5484-v4c-direct-lut-census-2026-12-18/summary/part1_attr_ins.tsv
[Two 64 B reads and two shuffles]: ../wavefront-5484-v4c-direct-lut-census-2026-12-18/scripts/wf_v4c_replay.c#L397-L400
[B2]: ../wavefront-opt-b2-5523-2026-12-20/README.md
[IR columns]: https://github.com/buster14a/buster/blob/8d3fbe8878f42c9db6fbe06e35869a2509920f62/src/buster/compiler/c_wavefront_opt_b2.h#L333-L420
[Stage state]: https://github.com/buster14a/buster/blob/8d3fbe8878f42c9db6fbe06e35869a2509920f62/src/buster/compiler/c_wavefront_opt_b2_soa.c#L1256-L1307
[LEX]: ../wavefront-5221-lex-intern-store-census-2026-12-20/README.md
[guard16]: ../wavefront-5221-lex-intern-9700x-2026-12-20/summary_lex_only_4way.tsv
[payoff fit]: ../simd-payoff-model-2026-12-21/README.md#fit-and-validation
[body estimate]: https://github.com/buster14a/buster/issues/4961
[#5678]: https://github.com/buster14a/buster/issues/5678
[Symbol samples]: ../wavefront-opt-b2-5523-2026-12-20/logs/perf_top_armB_bmiss.txt
[visit count]: ../wavefront-leaf-rows-price-5701-2026-12-21/summary/kmatch_counts.txt
[earlier estimates]: https://github.com/buster14a/buster/issues/5697#issuecomment-7909092600
[#5620]: https://github.com/buster14a/buster/issues/5620
[synthetic test]: ../tape-supply-3743-2026-12-06/README.md#why-what-code-costs-by-where-it-is-and-what-a-misprediction-costs
[unreliable 0x81]: ../wf-bench-copies-5789-2026-12-21/README.md
[ten extra cycles]: ../wavefront-5687-data-movement-2026-12-21/README.md#what-moving-costs-the-bottom-up-terms
