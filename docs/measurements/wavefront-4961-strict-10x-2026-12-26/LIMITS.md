# What ten times faster would require

**The measured compiler cannot get there by filling its pipeline.** Its native commands already retire more work than a tenfold shorter execution could dispatch, even with no kernel overhead. A replacement could do much less work. The rest of the analysis asks how much less, and which constraints survive replacement. [Method](METHOD.md) defines the clocks, denominators, counters and controls. [Designs](DESIGNS.md) explains what the experiments actually remove.

The workload is eight projects and 1,594 object files. `batch` is implicit in unprefixed rows. `strict` repeats compilation work within one process. `cold` also repeats process setup. The five singleton commands are the same in all three views. The sum of the reference wall medians is **106.454 ms native, 195.366 ms independent, 468.352 ms cold**. The aggregate targets are 10.645, 19.537 and 46.835 ms. I also test each individual project against its own 10% time budget.

## Measured work

The first table counts physical work. k is 1,000 and MB is 1,000,000 bytes. Fixed denominators charge every header in each independent TU. PP positions exclude resubmitted tails. Source, active text and the compiler's internal token count are quite different measures. In particular `raddbg` enters 32.35 MB through a 44,272 B top-level file and represents 1,264,538 literal bytes with six packs. `sqlite3` has 25,837 positions of overlap and `raddbg` 1,021,860. [Full inventory](tables/work.tsv) includes maxima, symbol and relocation counts, tiles and output digests.

| Project | MB entered | MB fixed | k lex | k pp | k fixed pp | k body | k mops | MB ELF |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 10.204 | 10.204 | 671.7 | 689.3 | 689.3 | 545.3 | 294.0 | 1.570 |
| shell | 2.623 | 2.623 | 164.0 | 199.3 | 199.3 | 150.1 | 83.1 | 0.628 |
| lua33 | 1.503 | 13.810 | 150.4 | 554.9 | 554.9 | 196.0 | 82.9 | 0.593 |
| musl1336 | 2.392 | 73.018 | 781.5 | 2243.6 | 5015.3 | 299.7 | 253.7 | 3.372 |
| ctest220 | 0.548 | 9.957 | 40.3 | 87.2 | 254.3 | 38.1 | 20.5 | 0.460 |
| raddbg | 32.349 | 32.349 | 2935.3 | 3796.1 | 3796.1 | 1446.5 | 854.9 | 7.564 |
| radbin | 7.055 | 7.055 | 613.6 | 1020.3 | 1020.3 | 309.8 | 176.5 | 1.052 |
| lnk | 7.952 | 7.952 | 766.0 | 1195.2 | 1195.2 | 481.0 | 285.6 | 1.621 |
| strict lua33 | 13.810 | 13.810 | 387.7 | 554.9 | 554.9 | 196.0 | 82.9 | 0.593 |
| strict musl1336 | 73.018 | 73.018 | 3902.2 | 5015.3 | 5015.3 | 299.0 | 253.3 | 3.372 |
| strict ctest220 | 9.957 | 9.957 | 204.3 | 254.3 | 254.3 | 38.1 | 20.5 | 0.460 |
| cold lua33 | 13.810 | 13.810 | 387.7 | 554.9 | 554.9 | 196.0 | 82.9 | 0.593 |
| cold musl1336 | 73.018 | 73.018 | 3902.2 | 5015.3 | 5015.3 | 299.0 | 253.3 | 3.372 |
| cold ctest220 | 9.957 | 9.957 | 204.3 | 254.3 | 254.3 | 38.1 | 20.5 | 0.460 |

For example, normal musl enters 2.392 MB. Independent musl enters 73.018 MB. Both write 3,372,328 B of objects with the same digest. The difference is part of the baseline. Converting between the commands to claim a compiler gain would change the compilation work.

### Costs on CPU 2

Cycles include launch and kernel. K is the fraction spent in kernel mode. Instructions, branches and misses are the user events. B is an entered byte, lex is a lexer position, pp a consumed position after preprocessing. The [full per-byte and per-token table](tables/metrics.tsv) includes kernel instructions and branches, counters per top-level, entered and fixed byte, both kinds of token, and per output byte. The [additional table](tables/additional.tsv) gives cache, translation and control flow detail. Exact values take precedence over rounded displays here.

| Project | ms | M cycles | K % | cy/B | cy/lex | cy/pp | ins/pp | br/pp | miss/pp |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 8.995 | 49.84 | 7.5 | 4.884 | 74.2 | 72.3 | 152.5 | 20.8 | 0.941 |
| shell | 3.418 | 19.00 | 13.3 | 7.247 | 115.9 | 95.4 | 189.7 | 27.8 | 1.093 |
| lua33 | 7.767 | 43.14 | 9.0 | 28.704 | 286.9 | 77.7 | 159.6 | 25.6 | 0.876 |
| musl1336 | 25.454 | 141.46 | 19.3 | 59.136 | 181.0 | 63.0 | 127.4 | 18.8 | 0.461 |
| ctest220 | 2.460 | 13.68 | 28.2 | 24.943 | 339.3 | 156.9 | 256.3 | 42.2 | 1.223 |
| raddbg | 35.536 | 197.16 | 15.0 | 6.095 | 67.2 | 51.9 | 135.1 | 18.7 | 0.348 |
| radbin | 10.004 | 55.42 | 14.6 | 7.856 | 90.3 | 54.3 | 131.5 | 19.5 | 0.452 |
| lnk | 12.820 | 71.11 | 13.2 | 8.943 | 92.8 | 59.5 | 138.3 | 20.0 | 0.556 |
| strict lua33 | 17.390 | 96.42 | 14.4 | 6.982 | 248.7 | 173.8 | 338.4 | 57.4 | 1.801 |
| strict musl1336 | 98.015 | 542.95 | 17.8 | 7.436 | 139.1 | 108.3 | 332.6 | 57.4 | 0.418 |
| strict ctest220 | 9.188 | 51.01 | 21.5 | 5.123 | 249.7 | 200.6 | 545.1 | 95.5 | 0.682 |
| cold lua33 | 27.797 | 154.37 | 34.8 | 11.178 | 398.1 | 278.2 | 346.1 | 58.3 | 2.359 |
| cold musl1336 | 335.574 | 1863.93 | 59.7 | 25.527 | 477.7 | 371.7 | 362.3 | 61.0 | 1.171 |
| cold ctest220 | 34.209 | 190.09 | 65.8 | 19.091 | 930.4 | 747.6 | 499.3 | 86.5 | 1.880 |

Take SQLite. The 49.838 M cycle median includes 3.738 M kernel cycles. It retires 105.128 M user instructions and 14.351 M branches including 0.649 M misses. Divide each user count by 10,204,409 and the result is 10.302 instructions, 1.406 branches and 0.0636 misses per entered byte. At the same measured frequency 10× means **4.984 M cycles in all**, or 7.23 per pp token. Leaving today's kernel cost would allow only 1.81 cycles per pp token in user mode. RAD Debugger's kernel alone already exceeds its entire 19.716 M cycle target.

### Front end of the processor and control flow

IPC is user instructions per user cycle. Retired, lost to speculation, empty for front end and empty for back end are percentages of eight **dispatch slots** per user cycle. Dir is the ratio of direction mismatches to all missed branches. I90 is the instruction-start lines covering 90% of mapped dynamic instructions, expressed as KiB. RSS is peak resident memory per process, including executable pages. Neither metric is a simultaneous L1 working set.

| Project | IPC | Ret % | Lost % | FE % | BE % | Dir % | I90 KiB | RSS MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 2.28 | 26.6 | 14.5 | 47.1 | 11.8 | 98.2 | 101.8 | 22.4 |
| shell | 2.30 | 26.6 | 13.2 | 48.9 | 11.1 | 97.8 | 118.8 | 12.0 |
| lua33 | 2.26 | 25.8 | 11.3 | 50.0 | 12.7 | 98.6 | 143.8 | 14.9 |
| musl1336 | 2.51 | 29.2 | 7.5 | 46.4 | 16.9 | 97.3 | 162.9 | 31.9 |
| ctest220 | 2.28 | 26.4 | 8.7 | 53.3 | 11.5 | 95.2 | 171.7 | 14.4 |
| raddbg | 3.06 | 35.4 | 8.6 | 33.9 | 22.0 | 98.1 | 142.1 | 72.8 |
| radbin | 2.83 | 32.7 | 10.4 | 40.5 | 16.3 | 97.6 | 149.6 | 25.4 |
| lnk | 2.68 | 30.9 | 10.9 | 44.1 | 14.0 | 97.9 | 146.3 | 28.8 |
| strict lua33 | 2.28 | 26.0 | 12.4 | 50.1 | 11.6 | 95.0 | 113.1 | 11.8 |
| strict musl1336 | 3.75 | 42.5 | 5.2 | 30.4 | 21.9 | 88.5 | 63.8 | 10.4 |
| strict ctest220 | 3.48 | 39.6 | 3.9 | 38.5 | 18.0 | 83.8 | 83.6 | 11.9 |
| cold lua33 | 1.91 | 22.1 | 12.5 | 54.6 | 10.6 | 95.8 | 113.5 | 6.9 |
| cold musl1336 | 2.43 | 28.6 | 7.6 | 47.7 | 15.5 | 90.7 | 60.5 | 11.8 |
| cold ctest220 | 1.96 | 23.7 | 5.8 | 56.3 | 12.9 | 87.1 | 90.1 | 5.8 |

The slot closure check ranges from 0.986 to 1.001 over the 14 rows. SQLite retires 26.6% of slots. Recovering every unused and misspeculated slot at the same retired macro-op count gives roughly 3.76× on *user* work. Native RAD already retires 35.4%. In the native suite, direction mismatches are 95–99% as numerous as misses. Indirect misses are only about 1% of the total. Converting a predictable path into an indirect threaded interpreter can move the cost. The compiler's 32 KiB L1I must accommodate activity from multiple phases, helper functions and the kernel. Frequent instruction fills are real even when a particular loop fits.

### Data movement and output

All B columns below are per pp position. The first two are mapped dynamic operand bytes in the compiler. L1D and L1I fills count user-mode 64 B lines brought in from lower levels. DRAM is the background-adjusted socket estimate for reads plus writes. An asterisk marks unstable background in the [controller table](tables/dram.tsv). ELF bytes are new logical file contents written on each invocation. None of these traffic columns should be added to any other. [Per-source and per-lexer values](tables/operands.tsv), [instruction cache fills](tables/redirects.tsv) and [data origin](tables/metrics.tsv) are also available.

| Project | Load B | Store B | L1D fill B | L1I fill B | DRAM B | DRAM GB/s | ELF B | ELF GB/s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 303.5 | 151.8 | 114.7 | 143.8 | 9.5 | 0.72 | 2.28 | 0.175 |
| shell | 390.3 | 193.3 | 123.5 | 247.1 | 10.4 | 0.60 | 3.15 | 0.184 |
| lua33 | 314.2 | 166.6 | 121.5 | 227.4 | 4.5* | 0.32* | 1.07 | 0.076 |
| musl1336 | 290.9 | 177.5 | 188.9 | 223.7 | 22.8 | 2.01 | 1.50 | 0.132 |
| ctest220 | 508.4 | 299.6 | 195.7 | 560.0 | 17.7* | 0.62* | 5.28 | 0.187 |
| raddbg | 263.2 | 150.5 | 102.7 | 89.8 | 43.8 | 4.68 | 1.99 | 0.213 |
| radbin | 271.2 | 143.4 | 84.8 | 123.8 | 14.0 | 1.44 | 1.03 | 0.105 |
| lnk | 276.3 | 149.1 | 90.0 | 154.4 | 18.4 | 1.71 | 1.36 | 0.126 |
| strict lua33 | 793.1 | 327.7 | 188.6 | 554.2 | 16.5 | 0.52 | 1.07 | 0.034 |
| strict musl1336 | 815.2 | 344.9 | 251.9 | 287.0 | 9.2 | 0.47 | 0.67 | 0.034 |
| strict ctest220 | 1199.2 | 589.8 | 440.3 | 642.1 | 22.8 | 0.63 | 1.81 | 0.050 |
| cold lua33 | 821.2 | 335.5 | 201.4 | 694.6 | 21.9 | 0.44 | 1.07 | 0.021 |
| cold musl1336 | 893.3 | 356.2 | 231.1 | 518.4 | 95.6 | 1.40 | 0.67 | 0.010 |
| cold ctest220 | 1108.6 | 472.5 | 295.0 | 1043.2 | 222.4 | 1.67 | 1.81 | 0.013 |

* In SQLite the instruction map implies 209.21 MB read and 104.64 MB written, or 20.50 and 10.25 B per source byte. About 57.88 and 50.92 MB respectively are RSP-relative. Only about 6.5 MB crosses the memory controllers during the interval after the background correction. Cache and instruction traffic can therefore matter without saturating DRAM.
* In RAD, keeping all movement at 10× speed would require about **46.8 GB/s** net at the controllers. Repeated 128 MiB sequential reads measured about 54 GB/s and non-temporal writes about 27 GB/s in [the conversion check](tables/sanity.tsv). Those are distinct streams with different read/write mixes. An unchanged RAD memory pattern at 10× would be a serious concern. The same calculation gives only about 7.2 GB/s for SQLite. A uniform DRAM limit would be a poor explanation.
* [pressure.tsv](tables/pressure.tsv) divides today's operation and traffic counts by each 10% budget. SQLite would dispatch about 6.40 loads and 3.39 stores per target cycle and access 42.0 and 21.0 architectural operand bytes/cycle. RAD needs 6.53, 3.42, 50.7 and 29.0 respectively. Operation counts, dependency latency and speculation can bite long before raw byte bandwidth. These figures are required rates at unchanged counts, not guaranteed issue rates.
* The 16.861 MB of actual objects would need only 1.58 GB/s in the aggregate native target. The most demanding individual row is RAD at 2.13 GB/s. The cost of **220 separate tiny files** is a different question from the bandwidth of one large write. Encoding arithmetic, final fixups and the per-file system calls all matter independently of the size.

## Algorithmic sensitivity within a compiler

[stages.tsv](tables/stages.tsv) has the independent readings and rescaling. The instrumented sum of stage medians is 1.012–1.083 times the corresponding plain user count. Treat a tenth of a percent of a total as especially uncertain. On SQLite, the body alone costs an estimated 22.37 M cycles, the lexer including directive work 9.21 M, expansion 5.29 M, interning 3.75 M and encoding 1.78 M. On RAD, bodies are 30.65% of elapsed cycles versus 44.88% on SQLite. With independent musl files 45.45% goes to lexing, including directives, and 4.85% to function bodies. Cold musl spends only 2.81% on bodies. A very different distribution of work has to be attacked on each.

For a domain costing D cycles in a C-cycle command, replacing it at fraction q of its cost gives `C′ = C − (1−q)D`. The table gives projected **summed speedup** for q = ½ and q = 0. I convert each row to time by its own wall/cycle ratio before totaling. In the zero column the entire named set of stages disappears without fallback, conversion, any representation construction or any other replacement cost. This is intentionally generous. Interactions outside the domain are held constant. The executable [model](lab/model.c) emits per-project **cycles per byte, lex position, pp position, fixed byte and fixed pp position** at 10%, 25%, 50%, 75% and 100% cost reduction in [domains.tsv](tables/domains.tsv). The [totals](tables/domain_totals.tsv) include equal-weight geometric means and worst cases.

| Domain | Native ½ | Native 0 | Strict ½ | Strict 0 | Cold ½ | Cold 0 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| rank | 1.044 | 1.091 | 1.043 | 1.091 | 1.024 | 1.049 |
| feed | 1.143 | 1.335 | 1.277 | 1.766 | 1.153 | 1.360 |
| guard | 1.181 | 1.441 | 1.286 | 1.800 | 1.156 | 1.369 |
| front | 1.254 | 1.682 | 1.369 | 2.167 | 1.192 | 1.476 |
| circuit | 1.161 | 1.383 | 1.083 | 1.181 | 1.039 | 1.082 |
| plane | 1.171 | 1.414 | 1.089 | 1.196 | 1.043 | 1.089 |
| words | 1.011 | 1.022 | 1.006 | 1.012 | 1.003 | 1.005 |
| packet | 1.241 | 1.635 | 1.130 | 1.300 | 1.065 | 1.140 |
| whole_back | 1.249 | 1.663 | 1.134 | 1.310 | 1.067 | 1.144 |
| all_compute | 1.658 | 4.852 | 1.625 | 4.337 | 1.286 | 1.802 |
| user | 1.738 | 6.646 | 1.719 | 6.115 | 1.317 | 1.926 |
| kernel | 1.081 | 1.177 | 1.089 | 1.195 | 1.351 | 2.080 |

The masks are explicit in the C file. Rank and quotient cover all interning. Feed covers lexing and interning. Guard, ledger, defer and ordinal are credited the entire lexer and expansion stages. Catalog and pending also get the entire name stage. Front adds interning and structural indexing. Circuit, frames, descent and stripe are credited all body work. Plane adds structure. Words is the full encoder. Packet includes the entire file-scope, body and encoding work, since a producer change could theoretically remove more than the encoder. Whole back adds object assembly. All compute includes lexing through encoding, with the input, object assembly, other driver work and kernel left in place. The user and kernel rows delete those domains separately. **Rows overlap.** The domain for a new allocation strategy also includes other driver work and all kernel time, even time for unrelated file operations. Only the measured changes can confirm its reach.

An Amdahl test for an arbitrary change is `local speedup ≥ D/(D − 0.9C)` for D larger than 0.9 C. An equal or smaller D cannot deliver 10× at finite speed. Only one native project, SQLite, clears that 90% condition even when deleting all compute. Its D/C is 0.91096. It would take **83.1× on those stages** to reach 10× end to end. Deleting all of `wf_eval_expr` without replacement saves at most 14.91% on SQLite under the sampled attribution, for 1.175×. The corresponding factor for RAD is 1.088× and for native musl 1.044×. The earlier attempts at changing the expression walk have to be judged in that context.

### Which existing work already exceeds the entire target?

The [phase accounting](tables/phases.tsv) provides a stronger test than giving names to passes. For **each** user stage divide its estimated retired macro-ops by eight and by the actual pp count. This gives cycles per pp at perfect dispatch with exactly the same work, every branch predicted and no memory delays. Other includes the input reader and the remainder. The last column is the entire command budget including the kernel, at the same clock. Compare a **single cell** or a sum with that budget. This does not impose a minimum work count on a new algorithm.

| Project | Lex | Names | Expand | Index | File | Body | x86 | ELF | Other | 10× total |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 3.16 | 2.03 | 1.80 | 0.38 | 0.99 | 8.05 | 1.12 | 0.16 | 0.07 | 7.23 |
| shell | 5.73 | 2.09 | 1.97 | 0.37 | 1.27 | 8.91 | 1.20 | 0.27 | 0.19 | 9.54 |
| lua33 | 4.13 | 0.90 | 5.19 | 0.31 | 2.17 | 4.36 | 0.39 | 0.13 | 0.63 | 7.77 |
| musl1336 | 2.80 | 1.32 | 2.32 | 0.35 | 2.61 | 2.84 | 0.31 | 0.22 | 2.02 | 6.31 |
| ctest220 | 6.07 | 1.80 | 7.31 | 0.42 | 3.12 | 6.85 | 0.76 | 0.65 | 2.63 | 15.69 |
| raddbg | 2.20 | 2.35 | 2.02 | 0.51 | 2.26 | 5.28 | 0.59 | 0.10 | 0.29 | 5.19 |
| radbin | 2.62 | 1.87 | 3.22 | 0.36 | 1.75 | 4.46 | 0.44 | 0.05 | 0.40 | 5.43 |
| lnk | 2.48 | 1.91 | 2.73 | 0.33 | 1.50 | 5.88 | 0.64 | 0.07 | 0.46 | 5.95 |
| strict lua33 | 20.19 | 3.18 | 6.46 | 0.31 | 2.32 | 4.35 | 0.39 | 0.13 | 1.24 | 17.38 |
| strict musl1336 | 23.25 | 3.59 | 2.50 | 0.34 | 2.62 | 1.28 | 0.14 | 0.09 | 3.84 | 10.83 |
| strict ctest220 | 35.15 | 3.74 | 6.56 | 0.35 | 3.13 | 2.37 | 0.26 | 0.22 | 10.23 | 20.06 |
| cold lua33 | 21.16 | 3.51 | 6.52 | 0.33 | 2.45 | 4.40 | 0.39 | 0.13 | 1.03 | 27.82 |
| cold musl1336 | 27.71 | 4.33 | 2.62 | 0.38 | 2.88 | 1.43 | 0.14 | 0.10 | 2.93 | 37.17 |
| cold ctest220 | 38.65 | 4.96 | 6.73 | 0.56 | 3.57 | 2.83 | 0.37 | 0.29 | 2.23 | 74.76 |

* For SQLite the lexer, names, expansion and indexing already cost 7.37 cycles at peak. The body alone costs 8.05. Each side needs work removed even if the other side becomes free. Adding the two and allowing no kernel, file-level or output cost would require at least (7.37 + 8.05) / 7.23 = **2.13× fewer operations in those two domains**. All real front-end bottlenecks, branches, dependent loads and kernel work increase the required reduction.
* On RAD the analogous pair is 7.08 and 5.28 versus 5.19. The body margin alone is only 1.6%, within plausible attribution error. Their combined excess is much larger. The 0C encoder alone costs 0.59 at peak. Even for a perfectly predictable implementation, moving straight to final instruction bytes can only be decisive if it also removes considerable semantic and producer work.
* With independent TUs the lexer's work including directives costs 20.19, 23.25 and 35.15 at peak. That alone exceeds 17.38, 10.83 and 20.06. The heaviest cold-file cases instead have very little budget after process and file costs. Compare [per-domain residuals](tables/pressure_by_domain.tsv) for arbitrary deletions with the cheap kernel control below.

The [raw readings](tables/stages.tsv) show why this is an estimate. Total instrumented user operations are 1.001–1.029 times their uninstrumented counts before rescaling. The largest drift in **cycle** share in two repeat groups is 0.372 percentage points of total cycles. The instrumented misprediction counts have up to 28% excess before normalization. The stage table also includes load and store dispatches, instruction and data fills in bytes, estimated prices for retaining misses, and the historical linear model error. Very rare events, especially fills from DRAM, can vary by orders of magnitude. I use the uninstrumented whole-command measurements for the physical constraints.

## Challenge to the launch and file cost

I made the controls deliberately cheaper than a correct compiler. They are **never** speedups or entries in the ranking. The raw [original run](commands/io.cmd), [lightweight ELF controls](commands/traffic.cmd) and [directory, environment and creation tests](commands/bounds.cmd) feed [io.tsv](tables/io.tsv). The two C programs are [calibrate.c](lab/calibrate.c) and [directory.c](lab/directory.c). They process the real argv and private outputs. No standard library or dynamic loader is needed. The smallest exit control uses a single program load. The reader opens and consumes just the primary files. A write control starts from those reads and writes zeros, either a 64-byte prefix or the full original object length. Nothing here checks headers or generates working code.

I varied the exit system call, the process environment, directory prefix traversal, when descriptors close, file sizing with fstat or lseek, reusing or releasing existing pages and creation of fresh destinations. For `ctest220`, even the much cheaper commands miss the 10× target. Medians in ms are paired with main from the same run in this table.

| Run | Main | Budget | Exit only | Read only | Read + 64 B each | Read + full size |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 27 native, original paths | 2.480 | 0.248 | 0.055 | 0.203 | 0.317 | 0.331 |
| 25 native, directory fd | 2.482 | 0.248 | 0.033 | 0.158 | 0.276 | 0.301 |
| 25 native, minimal environment | 2.492 | 0.249 | 0.032 | 0.158 | 0.276 | 0.298 |
| 31 native, new destinations | 2.708 | 0.271 | 0.057 | — | 0.473 | — |
| 21 cold, original paths | 36.635 | 3.664 | 3.832 | 4.387 | 4.927 | 4.923 |
| 15 cold, directory control | 36.385 | 3.639 | 3.804 | 4.238 | 4.339 | 4.478 |
| 15 cold, minimal environment | 36.370 | 3.637 | 3.735 | 4.191 | 4.265 | 4.412 |
| 31 cold, new destinations | 36.856 | 3.686 | 3.833 | — | 4.716 | — |

The 64 B column uses `skim` or `closeat` for existing paths and `freshat` for new paths. Only native multi-input commands exploit the shared input directory descriptor. Fresh processes have no such sharing. The full-size column uses `seek` or `fullat`. The controls have different code and executable-page effects. An exit-only executable can even take longer than another executable which does some reading on a singleton. Do not treat differences between these columns as additive syscall latencies. In the most favorable existing-file test the fastest single native 64-byte observation was 0.269806 ms over 220 files, versus the 0.249188 ms median target. The fastest cold exit was 3.640400 ms versus 3.637037. That second margin is small. The **read and file-output** controls provide the stronger counterexample.

There is no analogous wall-time proof from those two operations for every project. For example, the minimal-environment native musl full-length run takes 2.026 ms versus a 2.498 ms budget. Under that cost it would have to do the remaining work in 472 µs, about 353 ns per TU, including all 19,405 independent header entries if it were starting over without reuse. The full-length cold musl control in the ordinary environment took 32.018 ms versus a 35.052 ms budget. A cheaper file path matters. Calling every current system cycle mandatory would overstate the case.

### Which calls are worth changing?

[In-process brackets](METHOD.md#timing-filesystem-and-virtual-memory-calls) cover the following costs with the original command, compared with a second run deleting each output before the timer. The last column is **all timed calls** with absent outputs. The percentages refer to the uninstrumented overwrite reference. The other columns describe the overwrite case. A mapped object has no write syscall for the mapped part. Its production includes stores and faults in addition to the setup here.

| Project | Input opens | Of which failed | In opens ms | Read ms | Write ms | Mapped out MB | Calls ms | % of time | New files ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 178 | 15 | 0.081 | 0.041 | 0.000 | 1.570 | 0.233 | 2.6 | 0.367 |
| shell | 183 | 16 | 0.079 | 0.033 | 0.000 | 0.628 | 0.193 | 5.6 | 0.236 |
| lua33 | 204 | 5 | 0.091 | 0.058 | 0.030 | 0.000 | 0.320 | 4.1 | 0.432 |
| musl1336 | 1799 | 134 | 1.110 | 0.440 | 0.481 | 0.000 | 3.720 | 14.6 | 4.936 |
| ctest220 | 314 | 5 | 0.119 | 0.072 | 0.043 | 0.000 | 0.443 | 18.0 | 0.662 |
| raddbg | 882 | 81 | 0.712 | 0.624 | 0.000 | 7.564 | 2.193 | 6.2 | 3.154 |
| radbin | 580 | 54 | 0.289 | 0.291 | 0.000 | 1.052 | 0.844 | 8.4 | 0.936 |
| lnk | 615 | 48 | 0.323 | 0.327 | 0.000 | 1.621 | 0.968 | 7.6 | 1.187 |
| strict lua33 | 2976 | 10 | 1.183 | 0.539 | 0.034 | 0.000 | 2.374 | 13.6 | 2.539 |
| strict musl1336 | 26527 | 5688 | 10.037 | 3.070 | 0.412 | 0.000 | 18.337 | 18.7 | 20.399 |
| strict ctest220 | 2163 | 9 | 0.906 | 0.372 | 0.044 | 0.000 | 1.810 | 19.7 | 2.061 |
| cold lua33 | 3380 | 286 | 1.396 | 0.571 | 0.048 | 0.000 | 4.197 | 15.1 | 4.339 |
| cold musl1336 | 72843 | 42857 | 24.939 | 4.126 | 0.943 | 0.000 | 63.615 | 19.0 | 67.468 |
| cold ctest220 | 2905 | 565 | 1.226 | 0.515 | 0.109 | 0.000 | 5.498 | 16.1 | 5.867 |

For fresh musl, opening inputs takes a median 24.94 ms. Some 42,857 attempts fail during search. Output writes take 0.943 ms for 3.37 MB, about 3.58 GB/s during those calls, or 0.010 GB/s over the full compile. The much larger opportunity is the allocation and search protocol. Populating pages via `madvise` and `process_madvise` takes 6.07 and 13.03 ms. Other advice and anonymous mapping calls take 4.43 and 1.87 ms. Saving all 25.40 ms of these calls, with faults and everything else unchanged, would give at most `335.57 / (335.57 − 25.40) = 1.082×` on this project. Changes to the number of faults can also affect initialization and teardown outside these intervals. The estimates [per syscall category](tables/syscalls.tsv) are independent medians, so small discrepancies when summing are expected.

Rebuilding all header and compiler state in the independent batch still shares directory descriptors, directory membership filters and failed-probe counts. The relevant state is in `pp_sys_dirs_inited`, `inc_dir_fds`, `inc_dir_has_bloom`, `cur_dir_blooms` and their companions. They describe the file system, not tokens or prior compilation outputs. Retaining them reduces unsuccessful opens from 42,857 to 5,688 for musl even though every header entry and position matches the fresh-process run. I added a [directory isolation control](patches/sealed.diff) to distinguish this from the effect of the compiler architecture. The control closes and resets those resources, restores the command-line include list and starts discovery afresh for each TU.

The [seven-run control](commands/phases.cmd) produced exactly the same 1,589 per-file work records, down to the last byte, and the same objects as fresh compilation. The independent-list columns below use plain executables. The last two columns come from separate syscall instrumentation. In particular open time is already partly present in kernel time.

| Independent list | ms | Reset ms | Δ kernel Mcy | Δ user Mcy | Δ failed opens | Δ open ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| lua33 | 17.496 | 18.456 | 4.144 | 1.542 | 276 | 0.165 |
| musl1336 | 97.946 | 116.224 | 87.897 | 10.332 | 37169 | 13.157 |
| ctest220 | 9.342 | 10.635 | 5.775 | 1.549 | 556 | 0.207 |

For musl the extra input opens alone account for about 72% of the 18.28 ms wall increase. Restoring those directory optimizations would buy 1.187× against the deliberately isolated list. They already exist in main. I count the gain as **zero** in the design ranking. I also do not count the much larger saving from retaining earlier parsed headers. Directory metadata, compiler state, main-file reads and process lifetime are separate questions.

## A replacement unconstrained by today's passes

Use C for today's all-in cycles, T for the positions in the particular pp workload, O for user macro-ops retired, M for user branch misses and K* for an assumed kernel cost. All-in budget `G = C / 10`. Remaining cycles per position `(G − K*) / T`. At eight dispatch slots the most macro-ops per pp position that could possibly fit would be `max(0, 8 × (G − K*) / T)`. This assumes a perfect stream, zero dependence stalls, zero wrong-path work and perfect data supply. The job still has to read the input and write the target objects. Nothing requires a replacement to explicitly construct those pp positions. T just normalizes the costs.

To give the alternative the benefit of the doubt, set K* to the **smallest median kernel cost of the full-length I/O controls**, including the small-environment variants. It excludes the reader's own user cycles and every single header operation. The independent list uses the same primary paths as the ordinary list. Among `replace`, `rewrite`, `seek` and `fullat` use the minimum separately per project and mode. Wall minima are independent. “Ops free K” assumes even these kernel cycles disappear. “% kept” divides remaining op capacity by the measured retired ops. “Iso-op ×” is the speedup at the same retired count if everything else in user space were ideal, `C / (K* + O / 8)`.

| Project | cy/B at 10× | cy/pp at 10× | Ops now | Ops free K | K* Mcy | cy/pp left | Ops left | % kept | Iso-op × |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 0.488 | 7.23 | 142.1 | 57.8 | 1.36 | 5.25 | 42.0 | 29.6 | 3.66 |
| shell | 0.725 | 9.54 | 176.0 | 76.3 | 0.39 | 7.60 | 60.8 | 34.6 | 3.98 |
| lua33 | 2.870 | 7.77 | 145.7 | 62.2 | 0.55 | 6.78 | 54.3 | 37.2 | 4.05 |
| musl1336 | 5.914 | 6.31 | 118.5 | 50.4 | 10.89 | 1.45 | 11.6 | 9.8 | 3.21 |
| ctest220 | 2.494 | 15.69 | 237.0 | 125.5 | 1.59 | -2.59 | 0.0 | 0.0 | 3.28 |
| raddbg | 0.609 | 5.19 | 124.8 | 41.5 | 1.57 | 4.78 | 38.2 | 30.6 | 3.24 |
| radbin | 0.786 | 5.43 | 121.4 | 43.5 | 0.34 | 5.10 | 40.8 | 33.6 | 3.50 |
| lnk | 0.894 | 5.95 | 127.9 | 47.6 | 0.54 | 5.50 | 44.0 | 34.4 | 3.62 |
| strict lua33 | 0.698 | 17.38 | 308.5 | 139.0 | 0.55 | 16.38 | 131.1 | 42.5 | 4.39 |
| strict musl1336 | 0.744 | 10.83 | 301.3 | 86.6 | 10.89 | 8.66 | 69.2 | 23.0 | 2.72 |
| strict ctest220 | 0.512 | 20.06 | 496.2 | 160.5 | 1.59 | 13.79 | 110.3 | 22.2 | 2.94 |
| cold lua33 | 1.118 | 27.82 | 319.4 | 222.5 | 3.83 | 20.91 | 167.3 | 52.4 | 5.94 |
| cold musl1336 | 2.553 | 37.17 | 340.2 | 297.3 | 160.58 | 5.15 | 41.2 | 12.1 | 4.99 |
| cold ctest220 | 1.909 | 74.76 | 481.6 | 598.1 | 24.02 | -19.69 | 0.0 | 0.0 | 4.83 |

The throughput target calls for a structural reduction in work. Native RAD needs less than 38.3 user macro-ops per pp position at K*. SQLite needs about 42. A single misprediction costing 25.6 serial cycles could consume the whole allowance of five SQLite positions. If 25% of just the measured SQLite misses survived, `0.25 × 648,816 × 25.6 = 4.152 M` cycles. K* plus that would already exceed the 4.984 M target with zero charge for useful ops. Conversely a predictor-free machine still has the op constraint. The [pressure table](tables/pressure.tsv) also evaluates the older 0.185 cycles/instruction + 27 cycles/miss rule from the historical studies. It accounts for only 56–82% of uninstrumented user cycles in these rows. I do not extrapolate that local delta rule into an absolute lower bound.

### Can unlimited movement and control fusion suffice?

[elision.c](lab/elision.c) takes the exact dynamic instruction stream counts in [the traffic study](METHOD.md) and deletes classes of work on paper. This tests designs that keep today's computations but hope to fuse all the transfers, calls, passes and dispatch. No real compiler receives a credit for skipping an instruction.

* **Memory** erases every mapped instruction with any architectural memory operand, including arithmetic on memory, stack accesses, masked accesses even when no lane was active, and implicit reads or writes on calls and returns. **Control** erases all branches, including calls and returns. **Both** takes the union only once.
* **Also moves** additionally erases every mnemonic containing `mov`, every `lea`, push, pop and exchange. The survivors and no-kernel columns use this same erasure. **Scalar-only** goes even farther and discards mnemonics beginning with `v` or `k` plus `cmp` and `test`. None of the erased work incurs even a data dependence, replacement instruction, startup or cache miss.
* For D remaining mapped instructions use `C′ = K* + D × (retired ops / retired instructions) / 8`, with the ratio taken from that project's plain PMU readings. The unmapped residual and all branch misses are free. The mixture of operations in a real replacement will differ. [elision.tsv](tables/elision.tsv) therefore also prices one op per survivor and the much less aggressive 0.185 cycles per survivor. Its last two sensitivity columns add 25.6 or 35 cycles per exposed miss assuming a quarter of misses survive when control is retained.

| Project | Memory × | Control × | Both × | Also moves × | Surviving ins/pp | With no K × | Scalar-only × |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 5.02 | 4.18 | 5.94 | 8.53 | 55.9 | 11.12 | 12.91 |
| shell | 5.57 | 4.61 | 6.73 | 9.82 | 67.1 | 12.26 | 15.31 |
| lua33 | 5.97 | 4.78 | 7.53 | 11.26 | 51.8 | 13.15 | 18.34 |
| musl1336 | 4.37 | 3.61 | 5.07 | 6.44 | 42.4 | 12.78 | 8.29 |
| ctest220 | 4.18 | 3.65 | 4.74 | 5.69 | 80.3 | 16.91 | 6.73 |
| raddbg | 4.59 | 3.75 | 5.57 | 8.50 | 49.3 | 9.12 | 14.88 |
| radbin | 5.12 | 4.10 | 6.37 | 9.70 | 45.7 | 10.31 | 17.23 |
| lnk | 5.25 | 4.22 | 6.46 | 9.82 | 48.5 | 10.61 | 17.04 |
| strict lua33 | 6.44 | 5.27 | 8.29 | 12.42 | 114.0 | 13.37 | 22.43 |
| strict musl1336 | 3.89 | 3.25 | 4.97 | 7.17 | 114.2 | 8.38 | 12.54 |
| strict ctest220 | 4.19 | 3.50 | 5.28 | 7.52 | 179.4 | 9.83 | 12.05 |
| cold lua33 | 8.25 | 6.95 | 10.09 | 13.70 | 116.2 | 20.76 | 20.05 |
| cold musl1336 | 6.14 | 5.53 | 6.88 | 8.03 | 121.4 | 26.09 | 9.48 |
| cold ctest220 | 5.56 | 5.19 | 5.97 | 6.54 | 164.5 | 37.70 | 7.15 |

For example, after all three deletions SQLite has 38.498 M mapped instructions left. At 0.9315 operations per instruction and eight per cycle, that is still 4.483 M cycles before 1.363 M of kernel work. This dismantles a claim about a **specific family of transformations**. A different algorithm can remove arithmetic too. The scalar-only column shows how extreme the arithmetic reduction would need to be and where even that example still falls short.

### How optimistic must an entirely different compiler be?

The following is a scenario grid, **not measured compiler speedups**. For a reduction factor D in user ops, dispatch width W, retained miss fraction F and exposed cost P, use `C′ = K* + O/(D × W) + M × F × P`. Only the explicit serial scenarios add a miss cost. The ideal case drops the term completely. No other stall or bandwidth terms are added. Convert to time using the measured wall time times `C′/C` in each project. I used W = 8 here and P = 25.6 from the [published register-ready branch experiment](../wavefront-4961-body-shapes-2026-12-14/README.md). Overlap and resolution latency can change that figure. [scenarios.tsv](tables/scenarios.tsv) varies W, P and the fixed cost. [prices.tsv](tables/prices.tsv) gives every constituent cost in millions of cycles and the derived cycles per byte and per pp token. [residual.tsv](tables/residual.tsv) also expresses remaining cycles per lexer position.

| Mode | Ops ÷ | Miss fraction | Modeled ms | Sum × | Geo × | Min × | Weakest | At 10× |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| batch | 1 | 0 | 31.28 | 3.40 | 3.56 | 3.21 | musl1336 | 0 |
| batch | 4 | 0 | 10.14 | 10.49 | 10.86 | 6.11 | ctest220 | 6 |
| batch | 4 | 0.25 | 15.84 | 6.72 | 6.49 | 4.68 | ctest220 | 0 |
| batch | 8 | 0 | 6.62 | 16.08 | 17.10 | 7.14 | ctest220 | 6 |
| batch | 8 | 0.25 | 12.32 | 8.64 | 8.21 | 5.26 | ctest220 | 2 |
| strict | 1 | 0 | 63.82 | 3.06 | 3.47 | 2.72 | musl1336 | 0 |
| strict | 4 | 0 | 18.28 | 10.68 | 12.01 | 9.21 | ctest220 | 6 |
| strict | 4 | 0.25 | 25.88 | 7.55 | 7.30 | 5.81 | sqlite3 | 0 |
| strict | 8 | 0 | 10.70 | 18.27 | 20.47 | 14.31 | ctest220 | 8 |
| strict | 8 | 0.25 | 18.29 | 10.68 | 9.80 | 7.07 | sqlite3 | 5 |
| cold | 1 | 0 | 99.73 | 4.70 | 4.14 | 3.24 | raddbg | 0 |
| cold | 4 | 0 | 50.94 | 9.19 | 11.48 | 6.83 | ctest220 | 6 |
| cold | 4 | 0.25 | 63.59 | 7.37 | 7.17 | 5.81 | sqlite3 | 0 |
| cold | 8 | 0 | 42.81 | 10.94 | 17.24 | 7.33 | ctest220 | 6 |
| cold | 8 | 0.25 | 55.46 | 8.45 | 8.88 | 6.56 | ctest220 | 3 |

* Holding work fixed, removing **every** kernel cycle in addition to perfect dispatch would give 3.78× in native summed time. Even halving the op count in that ideal gives 7.56×. Those projections impose no system cost at all.
* At K*, cutting three quarters of user operations and all misses gives 10.49× **in the native sum** while two projects fail. Reducing the effective width from eight to six gives 8.52×. At full width and one quarter of misses with 20, 25.6 or 35 exposed cycles, the answer is 7.29×, 6.72× or 5.94×, with zero native projects at 10×. Changing the control matters too. Using just `seek` instead gives 10.22× ideal and 6.61× at 25.6.
* The independent command has more work and a longer reference time. There is a mathematically open region at one eighth of current ops, perfect issue and no missed-branch cost. It needs a genuine **eightfold reduction in total dynamic work** to meet that example, with all costs of replacing the lexer, names, semantic decisions and output generation already charged. None of the tested mechanisms demonstrates that kind of reduction.
* The elapsed-time counterexample on c-testsuite stands separately from any miss penalty or macro-op assumption. It survives cheaper directory lookups and smaller launch environments. Other arrangements of the OS, process and file protocol could change those measurements. A faster kernel path than any of the probes would need to be demonstrated and must still deliver all required files, semantics and diagnostics.

This makes a scope distinction important. For the present command and machine there is **no defensible 10× plan across all projects**. The unchanged operation count excludes it on dispatch alone. The real launch and file experiments make it implausible even for a very different new compiler on the small-file cases. This is not a universal theorem about C compilation, nor an upper bound on the improvement obtainable on an isolated huge TU. The scenario grid contains counterexamples to such a theorem. The remaining question is which replacement has positive evidence when it must actually compile.
