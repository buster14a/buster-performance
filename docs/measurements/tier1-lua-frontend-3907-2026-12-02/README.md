# Lua front-end placement on the Ryzen 7 9700X (#3907)

[Compiler issue #3907](https://github.com/buster14a/buster/issues/3907) asks why `luaD_precall`'s added bytes speed up `calls.lua` and why shortening `OP_IDIVK` slows `arithmetic.lua`. The original pairs use Buster `33996a14e2fe36821bc7cd9e8d9ebb2423eeee87`'s `--tier1 -S` output, GNU `as`, and the [#3895 assembly and padding](https://github.com/buster14a/buster-performance/tree/35e98ef21/docs/measurements/tier1-unowned-sites-3895-2026-12-01). The independent compiler experiment starts at Buster `7d7620708c8d1553f5a73e8bb85c86c091609029`, which includes [#3912's noreturn change](https://github.com/buster14a/buster/pull/3912).

## Controls

The original `ppnop` has two nine-byte insertions. It adds three `nopl (%rax)` before the first jump after the prologue, and three more on the rarely entered stack-growth path. `entry9` and `body9` keep one insertion each. `tail18` places all 18 bytes after the function's final unconditional jump. All four keep identical addresses for the following function `ccall` in each of the 33 orders. `entrydead9`, `entrywide9` and `entrywhole9` distinguish padding after the entry jump, one long NOP before that jump and shifting the entire function. Each has the same 18-byte total footprint as `ppnop`.

`rmxp` removes the executed spill store and reload and the other arm's reload, uses `r10` for the dividend and puts the 24 bytes after the handler's closing jump. `idivsame` substitutes an eight-byte NOP at each removed instruction's position. All eight recorded `OP_IDIVK` labels match the base addresses for `idivsame` at all 33 orders. For `rmxp`, the pre-handler tag guard, integer-entry label and labels after the handler also match at all 33 orders. The other division controls move the compensating NOPs within the handler while keeping them off the common positive-integer path.

The 33 object orders are those in #3895. In each, `pad.py` inserts the same hashed per-function prefix of 0–63 bytes in both variants. Each run is pinned to CPU 2 and rotated by order and round under benchpress's shared lock. The initial check covers five scripts across 363 binaries, with every timed run checking its own stdout again. `perf stat` uses at most five user-mode counters per process because the NMI watchdog reserves the sixth counter. Means are paired log percentages across link orders. Raw counter files, held-run logs and the address manifest are in `9700x`. [Reproduction commands](REPRODUCE.md)


## Results on the original pairs

| Workload | Variant vs `base` | Cycle change | 95% interval | Slower orders |
| --- | --- | ---: | ---: | ---: |
| `calls` | `ppnop` | −3.97% | −4.59% to −3.34% | 1/33 |
| `arithmetic` | `rmxp` | +2.02% | +1.45% to +2.60% | 32/33 |
| `arithmetic` | `idivsame` | +2.08% | +1.78% to +2.37% | 33/33 |

These are the medians of three repeats per order in the `source` group. `rmxp` retires 6.98 million fewer instructions per run. `idivsame` preserves branch locations and the number of retired instructions. Its paired cycle difference from `rmxp` is +0.05% (−0.60% to +0.71%).

### Calls

The three entry NOPs explain most of the original gain. Against `tail18`, `entry9` takes −3.18% cycles (−4.06% to −2.29%) and `ppnop` takes −3.28% (−4.07% to −2.49%). `body9` takes +0.36% (−0.60% to +1.33%). The executed three-NOP sequence adds 5.72 million retired instructions to either variant.

The `delivery` group places the cycle difference alongside 33.77 million fewer slots blocked by back-end stalls (`ppnop` 246.57 million, base 280.34 million). Back-end blocked slots fall in all 33 orders. Front-end-empty slots are effectively flat (−0.73%, 95% interval −4.86% to +3.40%), as are cycles with an empty op queue. The decoder accounts for about 0.03% of dispatched ops on both sides. The broad predictor and cache events do not show a corresponding effect. In the dedicated resource group, cycles stalled for ALU scheduler tokens fall from 28.03 million to 23.62 million (`ppnop`) and 23.30 million (`entry9`), in all 33 orders. Address-generation, load queue, store queue and integer register-file event magnitudes do not account for the saved cycles. The counters locate the measured gain at ALU dispatch, and the matched-address NOPs isolate a change in the executed op form. The internal dispatch grouping that links those observations remains unobserved.

The nine-byte encoding control isolates the operation stream. `entrywide9` and `entry9` use the same addresses for the entry and body, the same nine-byte slot, and identical jumps. One long NOP is +2.53% slower than three short NOPs (95% interval +2.03% to +3.03%, slower at 31/33 orders). Against `tail18`, the long NOP is +0.05% (±0.87), skipping the nine bytes after the jump is +0.77% (±1.22), and moving the whole function is +0.09% (±0.83). The gain depends on the executed form inside the fixed-size slot.

The alignment round gives +0.01% (±0.51) at 16 bytes, −0.07% (±0.73) at 32 and −0.27% (±0.88) at 64. Moving the entry target directly after the prologue saves the entry jump on every call and gives −0.16% (±0.82). In the same round the `ppnop` control gives −3.54% (±0.65).

### Integer division

The `opcache` group gives 3.61 million cycles with all eight slots empty in base, 5.36 million in `rmxp` and 5.20 million in `idivsame`. Both controls raise this count in all 33 orders. The difference in completely empty dispatch cycles is about half of the 3.25 million extra total cycles in the `source` group. The raw front-end-empty slots in `delivery` and the independent empty op-queue cycle count move in the same direction. Back-end-blocked slots rise by 8.77 million in `rmxp` and 3.09 million in `idivsame`.

Op-cache miss counts have overlapping intervals for both arithmetic comparisons. The decoder accounts for about 0.11% of delivered ops. Together with the same-address intervention, the measurements locate the slowdown at op delivery and show it survives restoration of the branch spacing. The four controls move the compensating NOPs off the positive path, changing the layout while preserving the number of retired instructions. Relative to `rmxp`, these alternatives are −0.03%, −0.09%, +0.02% and −0.15%, with intervals of ±0.37% to ±0.47%. Each retains roughly the original slowdown.

The matched-address operation controls restore the stack store and both reload forms (`idivrename`) or use eight-byte address-preserving LEAs (`idivlea`). They use the same dividend register as `idivsame`. Across three repeats, `idivrename` takes −0.01% cycles (−0.15% to +0.13%) versus base, with 35.70 million front-end-empty slots against 36.79 million in base. `idivlea` takes +2.29% (+2.06% to +2.53%) with 50.69 million empty slots. The number of retired instructions is the same. The decoded-op rate changes from about 0.07% to 0.11% when the stack forms are replaced, alongside the larger change in front-end delivery.

| Same-address control vs `base` | Cycle change | 95% interval | Front-end-empty slots |
| --- | ---: | ---: | ---: |
| Three NOPs (`idivsame`) | +1.96% | +1.20% to +2.72% | 50.84 M |
| Store and reloads (`idivrename`) | +0.23% | −0.49% to +0.95% | 35.87 M |
| Store with NOPs for both reloads (`idivstoreonly`) | +0.10% | −0.49% to +0.70% | 37.07 M |
| Store and reload into the dead dividend (`idivdeadreload`) | −0.16% | −0.75% to +0.43% | 35.51 M |

This separate 33-order round has 34.96 million front-end-empty slots in `base`. Retaining just the store recovers baseline delivery within the measurement interval. The spill store is sufficient on this workload. The reload into the dead dividend also runs near baseline. These controls establish which instruction matters at fixed branch addresses. They leave open how Zen 5's internal scheduling couples that store to op delivery.

## Fetch samples

IBS fetch sampling used a randomized period of 16,000, ASLR off, three sampling runs per binary at orders 0, 5, 11 and 24. The site bounds are `luaD_precall` through the start of `ccall` and the second integer guard in `OP_IDIVK` through the start of the floating-point arm. These boundaries use the linked label addresses for the matching order and variant. The executable mapping in `decode-example.txt` confirms the load bias of `0x555555554000`.

| Workload | Variant | Site fetches | Completed | L1i misses | Op-cache misses |
| --- | --- | ---: | ---: | ---: | ---: |
| `calls` | `base` | 4,101 | 3,682 | 0 | 0 |
| `calls` | `ppnop` | 3,728 | 3,377 | 0 | 0 |
| `calls` | `tail18` | 4,201 | 3,718 | 0 | 1 |
| `arithmetic` | `base` | 3,412 | 3,350 | 0 | 0 |
| `arithmetic` | `rmxp` | 4,196 | 4,033 | 0 | 0 |
| `arithmetic` | `idivsame` | 3,542 | 3,395 | 0 | 0 |

These are sampled fetches, including fetches that did not complete. They constrain the local instruction- and op-cache miss hypotheses. Cache-hit delivery, the grouping of resident ops and dispatch resource usage can still vary. AMD describes the 64-byte fetch windows, BTB pairing conditions and op-cache entry limits in sections 2.8 and 2.9. [AMD Zen 5 Software Optimization Guide](https://docs.amd.com/v/u/en-US/58455_1.00)

## Compiler experiment

`entry-edge.patch` prefers the function-entry fall-through when a competing layout predecessor is a natural-loop backedge whose source contains a call. It removes the unconditional transfer from the `luaD_precall` prologue to the type checks. Five Lua assembly files change (`ldblib`, `ldo`, `lfunc`, `lparser`, `lzio`). The unpadded executable's `.text` shrinks by 16 bytes, from 273,636 to 273,620. Three SQLite functions change (`unsetJoinExpr`, `whereApplyPartialIndexConstraints`, `whereIndexedExprCleanup`) and speedtest1's `.text` stays at 1,441,293 bytes.

The compiler trial uses three repeats per layout. Lua total sums the five script medians within each order. speedtest1 uses 32 independently padded builds per variant. All 64 speedtest1 binaries pass the reference verification hash.

| Workload | Cycle change | 95% interval | Slower orders |
| --- | ---: | ---: | ---: |
| `calls` | +0.13% | -0.49% to +0.76% | 18/33 |
| `tables` | -0.01% | -0.54% to +0.52% | 17/33 |
| `strings` | -0.31% | -1.01% to +0.39% | 13/33 |
| `arithmetic` | -0.63% | -1.26% to +0.00% | 12/33 |
| `closures` | -0.23% | -0.54% to +0.08% | 13/33 |
| `speedtest1` | -0.14% | -0.34% to +0.06% | 10/32 |
| Lua total | -0.23% | -0.48% to +0.01% | 12/33 |

The candidate retires 1.91 million fewer instructions in `calls.lua` and the cycle interval includes zero. `test-ir-optimize` reports 397,840 checks with zero failures on the baseline. The experiment reports one frozen memory value-numbering digest mismatch (`0x5a7a0cae11744e6d`, expected `0x74c13bdafd078a9f`). The experimental patch remains in this record.

## What qualifies

The measured `calls` gain requires the short executed operations in the tested nine-byte slot and tracks ALU scheduler stalls. In the division handler, retaining the stack store is sufficient to keep op delivery near baseline at fixed branch addresses. The 16-, 32- and 64-byte alignments, the assembly fall-through and the compiler fall-through rule all fall short of the required `calls` gain. The remaining hardware question is how the specific op forms affect scheduling inside Zen 5.

`9700x/perf-stat.tar.gz` contains all 7,881 counter captures. `9700x/analysis.txt` contains the per-bundle summaries, and `9700x/run-logs.tar.gz` contains the locked-run logs, verification outputs and executable checksums. Waiting notices omit command lines from unrelated sessions. The fixture logs `test-ir-optimize-base.log` and `test-ir-optimize-correct-cwd.log` contain the comparison above.
