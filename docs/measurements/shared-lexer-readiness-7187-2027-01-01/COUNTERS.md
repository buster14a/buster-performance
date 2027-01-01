# Which work changed on the 9700X

## Direct compilation, one process, one core

The measured direct SQLite compile retired about **151.67 user instructions per preprocessing token**, with 0.746 branch mispredictions per token and user IPC of 2.31. On the [earlier token census](checks/work-reference.tsv), the observed 48.23 M whole cycles correspond to a 1% budget of **0.70 cycles/token**. The kernel alone used 2.99 M cycles. An ideal 8 retired operations per cycle gives 18.30 cycles/token for the same operation count. Charging 25.6–35 cycles per miss gives 19.09–26.09 cycles/token of branch exposure. Those are overlapping bounds and sensitivities. They cannot be added to each other or to observed cycles, or used to assign a speedup to a stage.

| Direct, shared | Prior PP tokens | Instructions/token | Misses/token | IPC | Kernel cycles | Whole cycles | 1% cycles/token |
|---|---:|---:|---:|---:|---:|---:|---:|
| SQLite | 689,270 | 151.67 | 0.746 | 2.310 | 2.991 M | 48.233 M | 0.700 |
| Shell | 199,255 | 184.21 | 0.872 | 2.325 | 1.706 M | 17.492 M | 0.878 |

Zen 5 has a 32 KiB L1 instruction cache. Grouping functions to avoid touching additional 64 KiB file regions cannot guarantee instruction-cache residency. For direct SQLite the matched and shared medians for instruction-cache misses are 4.200 M and 4.147 M. Op-cache misses are 6.534 M and 6.536 M. Data requests to L2 are 1.371 M and 1.374 M. Direct shell instruction counts agree within 0.001 instruction/token. On optimized shell the median misprediction rate changed from 3.069 to 3.040 per token and op-cache misses from 8.950 M to 8.778 M. These are whole-program measurements at pad zero. The primary evidence for the 1% decision remains the [sweep](tables/cells.tsv).

[All arms, raw-event medians and quartiles](tables/counts.tsv) · [Per-token arithmetic, including L2 hit counts](tables/cost.tsv) · [Counter manifests](counters) · [Raw event streams](https://github.com/buster14a/buster-performance/tree/ac3fffd36e/docs/measurements/shared-lexer-readiness-7187-2027-01-01/counters)

## The cold cost of `int x;`

Each row has 32 observations. The launch uses an existing output, an equalized stack and flags before the input. The [startup experiments](STARTUP.md) use fresh outputs. The two samples answer different questions. In these counters the combined kernel and user count is the median of sums, which can differ from the sum of medians.

| Route and program | User instructions | User cycles | Kernel cycles | Whole cycles | Faults |
|---|---:|---:|---:|---:|---:|
| Direct, frozen paired | 7,589 | 35,942 | 174,731.5 | 211,246 | 40 |
| Direct, matched private | 7,586 | 34,504 | 166,978.5 | 201,291.5 | 37 |
| Direct, shared | 7,585 | 34,320.5 | 164,449.5 | 198,293.5 | 36 |
| Optimized, frozen paired | 20,780 | 58,575.5 | 254,435.5 | 312,602 | 63 |
| Optimized, matched private | 20,961 | 56,476 | 239,658 | 298,244 | 58 |
| Optimized, shared | 20,793 | 56,430.5 | 235,657.5 | 292,171.5 | 56.5 |

The matched optimized comparison has 168 fewer median user instructions. The kernel accounts for most observed cycles in both images. Instruction placement, code size and read-only placement changed together. These counts do not identify a fixed per-fault cost.

## Where the loads landed

The [reproduced packed trace](faults/packed-2.txt) shows the two scanner faults at `0x423394` and `0x410880` that were absent from the [private baseline](faults/paired-2.txt). They were the vector mask and the low ASCII classification table, respectively. The [release disassembly](checks/fault-origin.txt) places the same `df df df df` mask at `0x400880` and the 128-byte table at `0x402100`. The two instruction addresses vary over all eight pads. The data addresses stay in the 64 KiB file region already touched by the header at `0x400040`. On this kernel the [previous mapping test](../shared-lexer-7187-2027-01-01/MATCHED.md) found that a first fault also maps neighboring resident pages within this region. A different fault-around policy could change the result.

In the new [optimized shared sample](faults/t4s-2.txt) neither table produced a fault at the scanner. [The control](faults/t4p-2.txt) recorded six read-only and four executable faults, versus five and four for the shared program. The earlier paired and packed samples were eight and seven versus ten and six. These are single event traces, with totals that can differ from the counter medians above. See [the full attribution table](tables/fault-attribution.tsv) and the [LOAD ranges](checks/loads.tsv).

The 12 separate source comparisons under [release-trace](release-trace) compare the optimized reference and both new programs on unbatched inputs. They preserve differences that the tiny source misses. [The outlier investigation](outliers/README.md) describes the include and directive helpers. The full [per-file distribution](FAULTS.md) limits any inference about unchanged startup on every source.

## Accounting and replay

[Four PMU groups](../shared-lexer-7187-2027-01-01/tools/profile) cover SQLite and shell, and the general group also covers the tiny source. Each of the 18 jobs has 8 cycles of a 4-program rotation, with 4 copies of each program. The reader validates all 2,304 slots, perf event values, coverage and postflight. All 512 L2 slots balance. The division by PP tokens uses the two published counts for the frozen inputs. The PMU run does not instrument the scanner or attempt a new token census.
