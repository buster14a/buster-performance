# Reproducing the loss

**Verdict for the published `packed` versus `paired` pair — fail.** The problem recurs on fresh physical copies with byte-identical executables. The [earlier report](../shared-lexer-7187-2027-01-01/RESULTS.md) found a pass against the original drivers and Embed. Its [additional matched test](../shared-lexer-7187-2027-01-01/MATCHED.md) failed on optimized startup. That distinction matters when attributing any gain to sharing.

## Rebuilt programs

The [handoff](https://github.com/buster14a/buster/issues/7187#issuecomment-8280244199) pins [Buster f52284f647](https://github.com/buster14a/buster/tree/f52284f6477a5f5e152c898d10e7bf29f80410f1) and [the measurement package at ec0f610c085e](https://github.com/buster14a/buster-performance/tree/ec0f610c085e/docs/measurements/shared-lexer-7187-2027-01-01). The original [offline reader](checks/old-replay.log) restored 1,279 files at `ba65b1dd99d12e3a3afcd7c12f2888ab3d5ddd4d` and reproduced all 23 of its tables. Everything below comes from new builds and new samples.

| Arm | Composition | Clean result |
|---|---|---|
| [packed](build/packed.sha256) | Direct lexer, separate optimizer engine, lazy libc, two placement profiles, startup order | All eight SHA-256 values match, as does the alternative CRT executable |
| [paired](build/paired.sha256) | Same new plain objects, private lexer restored only to the optimizer, its own optimizer profile | All eight match |
| [cc, opt, base, embed, embed2](build/control-binaries.sha256) | Original drivers, #7195 A6 and both Embed pad policies | All 40 match |

Both profiles remain tied to the old training set. [The direct and shared profiles](build/lean-profiles.sha256) and [the private optimizer profile](build/paired-profile.sha256) identify the exact inputs. The control restores a second copy, compiled using optimizer flags. The shared copy is compiled with the direct flags, which include IPRA. This comparison therefore combines code generation, call boundaries and placement.

The [packed build](build/packed.log) matched the executables and failed a further check of unstripped compiler objects. [Three control objects](build/refs.log) also differed. These files contain absolute DWARF compilation directories. A [two-directory rebuild](build/relink-check.log) at pad zero measured different raw object hashes but identical stripped direct and optimizer objects and an identical executable. For the private build I first checked every linked packed hash, recorded [the actual objects](build/packed-objects.sha256), and had the recipe verify them before reuse. The [private log](build/paired.log) and [reference verification](build/references.log) check the published executable digests again. This says nothing yet about objects produced by a new candidate.

## Fresh startup measurements

The [machine](holds/setup-inputs.log) was the Ryzen 7 9700X on CPU 2, its sibling offline, through the shared lock. Clang 23.1.4 and LLD 23.1.4 built the compilers on the separate build host. The [timer and launcher](build/tiny-tools.sha256) match the published versions. The [input tree](checks/inputs.sha256) matches too. [Both active paths](holds/places-match.log) cover eight page offsets and at least four cache-line offsets per required symbol. The private check follows the private scanner.

| Mode | Job | Worst time ratio | Pad | Time misses | Pads with more faults | Highest increase per file |
|---|---|---:|---:|---:|---:|---:|
| Direct | `int x;` | 1.004869 | 0 | 0 | 0 | 0 |
| Direct | ctest220 | 1.000965 | 2640 | 0 | 3 | 0.005682 |
| Optimized | `int x;` | 1.016044 | 528 | 5 | 8 | 1.125000 |
| Optimized | ctest220 | 1.011345 | 1584 | 4 | 8 | 1.042898 |

The comparisons are [replay0](small/replay0.tsv) and [replay2](small/replay2.tsv). There were 32 first attempts and nine required retests. The [ledger](small/locks-ledger.tsv) and [per-placement table](tables/tiny-cells.tsv) give the first and deciding results, both 95% intervals and whole-core cycle estimates. The interval across files has only one degree of freedom on first attempts. Neither interval substitutes for the specified point estimate. Direct ctest220 has a negative mean difference across pads but fails at 0, 2640 and 3168. The check compares the unrounded fault difference to zero at each placement, including differences smaller than sampling variation.

[Independent child counts](tables/match-file-faults.tsv) check 28,160 executions on pad zero, with no major faults. For each of the 220 units, each program has 16 observations across four copies. The [mean of child medians](tables/match-file-groups.tsv) rose from 149.589 to 150.459 at `-O2`. Subtracting the two rows gives +2.254 for the 63 files with a literal include and +0.315 for the remaining 157. Individual medians and the timed launcher's per-workload fault difference are different observations. The latter includes launcher work. The untimed [tiny traces](faults) and [four source traces](match-trace) preserve the first accesses by address in the static image. They locate faults and do not decide ratios.

All controls here are disposable. No speed from the previous sweeps is carried over to a new program. The [replay](REPLAY.md) describes the two build environments, raw format and exact decision.
