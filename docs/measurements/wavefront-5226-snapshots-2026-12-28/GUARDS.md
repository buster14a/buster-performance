# Two limits on when to publish

## A failed private job can be irrelevant

[The invalid-input suite](observation/fixture/errors.inc) gives different functions different errors. One invalid function is unreachable but a local variable has its spelling. Other functions refer directly or transitively to invalid code, sometimes only behind `if (0)`. Two controls exercise an undeclared label and a `break` outside a loop or switch. Both ends of the traversal have valid bodies with stateful local statics.

**All 240 comparisons matched the stock driver's first diagnostic byte for byte, including path and source line.** Every trial exited 1, left the requested object absent and matched the reference's ordered definition IDs and check-only status through failure. There were 24 combinations of two directions, two tile targets and six source variants. Each ran under seven unbounded orders and three bounded release policies. The bounded cases used four slots, 8 KiB of waiting storage and 256-byte blocks. Forty tests selected a check-only job as the first required failure.

| Failure chosen at first required job | Ascending | Descending |
|---|---|---|
| Direct references to both invalid names | `missing_left` | `missing_right` |
| Discover both inside the middle definition | `missing_right` | `missing_left` |
| References only in code that cannot run | `missing_left` | `missing_right` |
| Missing label | `missing_label` | `missing_label` |
| Left required before dead right is checked | `missing_left` | `missing_left` |
| Invalid break | `'break' statement not in loop or switch statement` | Same |

The first **private** failure was a different job in **84 of 240** trials, including 12 of the 72 bounded cases. In 164 trials an attempt hit the unreachable error. For example, when descending with name hints, both directions of the fixture have a case where discovering callees on opposite sides of the cursor changes the first error. At 49,152 tokens in descending variant 1, the coordinator requires IDs 9, 7, 6. ID 8 can fail privately before 9 is even considered. Reporting it would be incorrect.

[The collector](observation/collect.h) saves the reason by value plus whether it pointed into the engine's own diagnostic buffer. A child address cannot be published. [The coordinator](observation/isolate.h) retries a required failed body with the current section positions and checks the same reason. It keeps all object state private. Only then does it set the ordinary engine failure, run the stock diagnostic formatter and stop. A speculative failure outside that sequence gets no diagnostic. The [reference trace](observation/observe.c) is a separate invocation. It does not choose the candidate's next job.

An early experiment passed only the reason string to the stock formatter. It got the right words but lost the source line. The [formatter's condition](https://github.com/buster14a/buster/blob/560d650c9f636f49f7e87ac10687f62c8c5779d1/src/buster/compiler/cli_diagnostic.c#L329-L368) also checks the failed flag, file identity, nonempty source and equality of the reason pointer to the one on the engine. A diagnostic search can recompile prefixes. Preserve the message through those probes.

The negative driver is a dedicated test build, `DIAGNOSTIC_TRIAL`, which treats unexpected success as a test error. The fixture starts with a fresh output name. Existing outputs, manifest rows, cancellation, allocation failures, recovery from a changing error, speculative preparation errors and general fallback still need separate testing. The positive driver suppresses unreachable errors and rejects required failures outside these negative trials.

## The optimizing driver takes a different path

The single-definition emitter studied for [#5863](https://github.com/buster14a/buster/issues/5863) was called **zero times** in all 12 optimized controls. At `-O2`, [unit.c](https://github.com/buster14a/buster/blob/560d650c9f636f49f7e87ac10687f62c8c5779d1/src/buster/compiler/unit.c#L5155-L5172) hands captured functions to [the optimizing worklist](https://github.com/buster14a/buster/blob/560d650c9f636f49f7e87ac10687f62c8c5779d1/src/buster/compiler/opt/capture.c#L5263-L5429). It handles initial definitions, unreferenced statics, aliases, kept and C99 names, then deferred code and remaining checks. The unoptimized walk executes only if any ordinary deferred records remain. None remained for these three inputs.

| Observed at default tile target, `buster-opt -O2` | RAD Debugger | radbin | lnk |
|---|---:|---:|---:|
| Captured functions | 8,691 | 6,885 | 7,819 |
| Eager / deferred emitted | 118 / 1,366 | 6 / 281 | 24 / 812 |
| Check-left calls | 2 | 2 | 1 |
| Fallback functions | 0 | 0 | 0 |
| Optimizer `names_for` calls / name-log rows | 33,507 / 8 | 7,156 / 6 | 14,101 / 9 |
| Captured bytes per optimizer accounting | 12,165,826 | 5,604,791 | 6,681,277 |
| Text bytes | 3,406,642 | 610,169 | 1,313,536 |

The [instrumented control](observation/opt-route.c) never substituted a custom publisher. It compared each object against the stock optimizing drivers at both merge parent `e03e5b4b8` and merge `560d650c9` for the default tile target and 4,096, 24,576 and 49,152. All 12 matched. At 4,096, each input logged one extra declaration change and 32 more captured bytes without changing the object. The three default objects also matched the output with `--opt-verify`. Both compiler verification and independent object checking accepted all **2,607** functions with zero fallbacks. The control prints the object hashes. Object checking does not prove execution equivalence.

A snapshot prototype for the ordinary driver can preserve optimized output by keeping this distinct path intact. Any future attempt to extend worker scheduling to optimized functions would require its own dependency and state audit, including inlining, optimizer state and fallback edges. The ceiling calculated from unoptimized traces does not apply to this worklist.

## Reproduce

Use the [same two checkouts](ISOLATION.md#reproduce) from the `observation` directory. The negative tests launch only local diagnostics. The optimizer control uses the standard production flags on each checkout and a separate instrumented binary.

```sh
rev=560d650c9f636f49f7e87ac10687f62c8c5779d1
make -s errors STUDY="$study" SRC="$study/next/compiler" REV="$rev" OUT="$study/refs/rejects"
make -s opt-check STUDY="$study" SRC="$study/next/compiler" REV="$rev" OUT="$study/refs/route"
```
