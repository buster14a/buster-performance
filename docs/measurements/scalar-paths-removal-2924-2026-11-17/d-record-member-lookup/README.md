# Record-member lookup after index exhaustion

On cc7d4ffb4, a shared-memory compiler-worker census counted the ordinary member lookup's direct, indexed and exhausted routes. Lua had 7,391 direct and 1,929 indexed lookups, SQLite 19,822 and 14,932, and musl 7,374 and 1,920. The initializer added 484 direct and 121 indexed lookups on musl. Every ordinary corpus recorded zero walks. The native type suite reached 767,741 explicit or routed walks and visited 63,345,732 member rows.

The candidate scans names in 16 lanes, removes unnamed bit-fields and preserves declaration order when a direct name and a promoted name compete. It saves pending siblings and spills its visited-type set into scratch after eight distinct nonleaf types. Access qualifiers and byte offsets follow the accepted declaration path.

## One-bucket qualification

TypeCapacity interprets zero lookups as the default capacity. The initial direct-walk experiment called the walk explicitly on default-capacity records. The repeated experiment reserved exactly one bucket and asserted that every record wider than 16 routed to the exhausted-index walk. Of the 360 constructed records, 324 selected that walk and 36 qualified for the direct small scan. Each record had six requests. Both versions of the explicit walk were timed on all 360 records.

On the 9700X the candidate met the existing walk in 2,160 of 2,160 cases across three seeded runs. Widths ranged from 0 to 8,192. The median candidate/baseline ratio was 0.1593, and the slowest was 0.9989. The independent compiler oracle covered declaration-order shadowing, qualifying anonymous fields, a 64-deep shared graph, 100,000-member records and constrained scratch. Guarded name and flag columns cover every tail through 65 members. The native member suite passed 447,656 checks, and its separate Clang comparison passed 6,025 checks. Eight changes to precedence, bit-field filtering, qualifiers, offsets, sibling traversal, lane coverage and scratch handling each failed the independent oracle.

The initializer needs the outer field in which to continue brace elision. On the same one-bucket fixtures the three experimental initializer replacements satisfied 1,820, 1,899 and 1,908 of 2,160 timings. The compiler change leaves the initializer's separate capacity fallback in place.

## Complete compilation

All 1,371 objects and both output streams matched at each optimization tier. The table reports the median paired change in user cycles across five rounds of three compiles. The ordinary corpora take the indexed and small-scan paths described above.

| Corpus | Tier 0 | Tier 1 |
| --- | ---: | ---: |
| lua | -0.032% | +0.120% |
| sqlite | -0.174% | -0.009% |
| musl | +0.010% | +0.052% |

[Source changes, runner, saturation counts, per-case timings, object hashes and mutation receipts](record-member-evidence.tar.xz)

## Repeated whole-compile controls

Each of eight rounds launched two aliases of each Release executable. The launch order rotated across rounds. Each alias contributed its median user cycles from four complete compilations. The table shows the median of the eight ratios of the two candidate cycle counts combined to the two baseline counts combined.

| Tier | Corpus | Complete compile cycles |
| --- | --- | ---: |
| tier0 | lua | +0.018% |
| tier0 | sqlite | -0.156% |
| tier0 | musl | +0.078% |
| tier1 | lua | +0.108% |
| tier1 | sqlite | -0.060% |
| tier1 | musl | -0.002% |

Three of the six medians increased. The whole-compile gate remains open.

[Round-level counters, complete process records and runner](four-label-compile-control.tar.xz)

## Initializer designators with an exhausted index

These comparisons measure the initializer's distinct lookup rule. A direct name takes precedence over names promoted from anonymous members, and a successful promoted lookup returns its outer member. The fixture spans 90 widths through 8,192 fields, five record layouts, and seven requests including a zero name, a miss and a duplicate in a promoted child. Each candidate matched the baseline for all 3,150 cases. Every record over 16 fields used the exhausted-index path. The last column is the median candidate/baseline cycle ratio on those records. Each cell uses the median of three seed ratios on the 9700X.

| Method | All cells meeting baseline | Exhausted records over 16 fields meeting baseline | Median ratio over 16 fields |
| --- | ---: | ---: | ---: |
| Retain the first eligible child mask | 2,419/3,150 | 2,190/2,555 | 0.2238 |
| Retain the first unnamed group | 2,420/3,150 | 2,190/2,555 | 0.2121 |
| Test promoted children while scanning | 2,414/3,150 | 2,190/2,555 | 0.2478 |

For each method, 365 of the 2,555 cells over 16 fields still lost. Hits in the first member were sensitive to the cost of setting up the vector comparison. [Complete samples, population counts by lookup route and fixture](initializer-designator-gates.tar.xz)

## First-packet latency and tag descriptors

The direct packet variants change how the first names are loaded. Three other variants cache the first direct member name in the tag’s existing lookup word and use the exponent byte to distinguish an exhausted index. The experiment materialized a second descriptor view of the same records for the candidate. The baseline kept the original table. The three tagged runs used three different name ranges, including identifiers with the top bit set. Each result matched the original initializer rule, including a query for name zero.

| Method | All sizes and shapes meeting baseline | All exhausted-index cases meeting baseline | Exhausted records above 16 fields meeting baseline |
| --- | ---: | ---: | ---: |
| Full vector first packet | 2,421/3,150 | 2,415/2,884 | 2,190/2,555 |
| Right-aligned short packet | 2,397/3,150 | 2,390/2,884 | 2,190/2,555 |
| Four-name opening packet | 2,414/3,150 | 2,414/2,884 | 2,190/2,555 |
| Cached name and first eligible child mask | 2,826/3,150 | 2,826/2,884 | 2,555/2,555 |
| Cached name and first unnamed group | 2,827/3,150 | 2,827/2,884 | 2,555/2,555 |
| Cached name and eager promoted lookup | 2,824/3,150 | 2,824/2,884 | 2,553/2,555 |

Caching the first name removed the 365 losses previously observed above 16 fields in two variants. Exhausted records with one through five fields still had losses, and ordinary direct scans also paid for the additional descriptor check. These measurements time lookup on prebuilt descriptors. They exclude construction, replay and whole-compiler costs.

[Native data for all six variants, descriptor construction and timing drivers](first-name-and-packet-comparisons.tar.xz)

## Resolving direct names before promoted records in balanced whole compilations

In each of eight rounds, two baseline labels and two candidate labels each ran four fresh compilations. The launch order rotated. The candidate column is the median ratio of the two candidate cycle counts combined to the two baseline counts combined. The last two columns compare the paired labels of the same executable and show variation within this experiment.

| Tier | Corpus | Candidate user cycles | Rounds meeting baseline | Baseline label 2 vs. 1 | Candidate label 2 vs. 1 |
| --- | --- | ---: | ---: | ---: | ---: |
| tier0 | lua | +0.016% | 3/8 | +0.051% | +0.116% |
| tier0 | sqlite | -0.082% | 5/8 | -0.051% | +0.125% |
| tier0 | musl | -0.355% | 8/8 | -0.035% | +0.073% |
| tier1 | lua | +0.160% | 0/8 | +0.053% | -0.009% |
| tier1 | sqlite | +0.112% | 1/8 | -0.007% | -0.017% |
| tier1 | musl | -0.045% | 7/8 | +0.066% | +0.027% |

This alternative checks a direct name before visiting a promoted record. Both executables produced identical debug objects and diagnostics for all 1,371 translation units at each tier. The candidate median met baseline in three of the six configurations. All 48 process groups finished successfully.

[Implementation patches, native type checks, five-round compilations and output hashes](resolved-lookup-source-and-outputs.tar.xz)

[Round medians, complete process records and runner](resolved-lookup-balanced.tar.xz)

## Absence filters and bounded visible-name summaries

The filter stores five membership bits in the exhausted tag descriptor. The summary experiment precomputes up to eight direct or promoted names and their top-level owner. A partial child stops collection from later siblings whose names it could shadow. The fallback still checks an unrepresented name in an incomplete summary. All six lookup variants matched the existing designator rules on all 3,150 cases per seed. The experiment times lookup on prepared tables. The summary prototype uses 68 extra bytes per fixture tag and excludes the cost of constructing them.

| Candidate | All cases at or below baseline | Exhausted-index cases | Exhausted records above 16 fields |
| --- | ---: | ---: | ---: |
| Name filter with first-child mask | 2,471/3,150 | 2,418/2,884 | 2,190/2,555 |
| Name filter with first anonymous group | 2,510/3,150 | 2,419/2,884 | 2,191/2,555 |
| Name filter with eager promoted lookup | 2,445/3,150 | 2,382/2,884 | 2,156/2,555 |
| Eight summarized names | 2,713/3,150 | 2,464/2,884 | 2,190/2,555 |
| Eight names and a cached first query | 2,711/3,150 | 2,461/2,884 | 2,190/2,555 |
| Eight names and a direct first-member comparison | 2,712/3,150 | 2,468/2,884 | 2,197/2,555 |

Neither representation met the per-size requirement. The earlier first-name descriptor retained the best results on the records above 16 fields.

[Complete native cycles, data construction and lookup implementations](initializer-name-summaries.tar.xz)

## Packet counts and rounded record index allocation

The two builders reproduce every baseline bucket, promotion order and storage-exhaustion decision for 1,428 complete records, including 335 exhausted indexes. The locked 9700X compared the complete builders on 90 record widths, four layouts and two storage capacities. Every construction checked the installed index and its bytes. Each table cell uses the median of three seeded instruction-cycle ratios.

| Index builder | At or below original | Median ratio | Largest ratio (width, layout, capacity) |
| --- | ---: | ---: | ---: |
| Count direct names before rounded index allocation | 646/720 | 0.71036 | 2.19188 (1, 1, 0) |
| Count direct and promoted member names in packets | 656/720 | 0.70308 | 2.35216 (1, 1, 0) |

[Counter samples, output comparisons, tests and measurement scripts](rounded-member-index-counts.tar.xz)

## Complete compilation with three member-index implementations

A rebuild on main `7629bd533` compared the submitted exhausted-index lookup with two additional index builders. Each of the three compilers reproduced 2,742 debug objects and both output streams over two tiers and three projects. Each passed the native type tests, including 447,656 member-lookup checks and 6,025 Clang comparisons. The table gives the median within-round percent change in user cycles on five rounds of four complete processes per build. The exhausted lookup is never reached in these production sources. Complete compilations still showed increases in several cells.

| Build | Tier | Lua | SQLite | musl |
| --- | --- | ---: | ---: | ---: |
| submitted | tier0 | +0.922% | +0.353% | -0.923% |
| submitted | tier1 | +0.387% | +0.127% | +0.068% |
| membercounts | tier0 | +0.382% | +0.372% | -0.780% |
| membercounts | tier1 | +0.538% | +0.246% | +0.106% |
| memberbuckets | tier0 | -1.007% | -0.020% | -0.508% |
| memberbuckets | tier1 | -0.056% | +0.639% | -0.040% |

[Counter samples, output comparisons, tests and measurement scripts](rebuilt-member-compilers.tar.xz)

## Complete compilations at four executable placements

On revision `24b7d7241`, each round used the compiler harness’s overall median of 24 fresh process measurements per label across four linker placements and two binary copies. The unchanged control used all four parent placements. Each column reports the cycle change from the same round’s parent median. The last two columns take the median of the three round ratios.

| Configuration | Round 1 | Round 2 | Round 3 | Candidate median | Parent control median |
| --- | ---: | ---: | ---: | ---: | ---: |
| tier0-lua | +0.515% | -0.051% | +0.355% | +0.355% | +0.079% |
| tier0-musl | -0.303% | +0.114% | -0.364% | -0.303% | -0.069% |
| tier0-sqlite | +0.406% | -0.269% | -0.190% | -0.190% | -0.082% |
| tier1-lua | -0.076% | -0.081% | -0.004% | -0.076% | +0.043% |
| tier1-musl | -0.016% | +0.063% | +0.062% | +0.062% | +0.093% |
| tier1-sqlite | -0.028% | -0.091% | -0.115% | -0.091% | -0.051% |

[Counter samples, output comparisons, tests and measurement scripts](four-compiler-placements-3683.tar.xz)

## Complete compilations with naturally exhausted record-member indexes

Four valid C17 translation units exercise member access through nested anonymous structs using the production compiler’s default capacities. An instrumented compiler counted every requested access on the exhausted-index route. The production index-building function has identical source in that instrumented revision and both timed compiler trees. The main and PR compilers emitted identical debug objects and diagnostics. The independently compiled GCC program and both objects linked with the same typed C driver all returned the expected field sums.

| Nesting depth | Fields | Queries routed to the walk | Visited member rows in the baseline |
| ---: | ---: | ---: | ---: |
| 16 | 257 | 64 | 9,347 |
| 32 | 513 | 96 | 27,333 |
| 64 | 1,025 | 192 | 110,729 |
| 96 | 257 | 256 | 57,242 |

Three locked rounds timed four fresh processes per executable alias and workload on a single 9700X core. The experiment created two new verified copies of each compiler in every round, rotated all three builds through every position, and included the unchanged timing driver under two labels. The tables give geometric means of paired round ratios against the fresh baseline copies. The final column reports the full range of the candidate’s three cycle changes.

| Workload | Elapsed time | User cycles | Retired instructions | Driver baseline cycles | Candidate cycle range |
| --- | ---: | ---: | ---: | ---: | ---: |
| d16-w257-u64 | +52.582% | +0.680% | -7.586% | -3.002% | -3.616% to +5.866% |
| d32-w513-u96 | +29.967% | +1.854% | -11.018% | -2.210% | -0.296% to +4.710% |
| d64-w1025-u192 | +7.383% | -4.958% | -16.689% | -6.185% | -7.830% to -1.216% |
| d96-w257-u256 | +3.560% | +13.143% | -7.559% | +0.037% | +10.069% to +15.085% |

[Counter samples, output comparisons, tests and measurement scripts](complete-default-capacity-inputs.tar.xz)

## Independent member flag loads in naturally exhausted indexes

The experimental walk loads the member flag bytes and name words independently. Both loads are masked by the number of live members. This removes the dependency of the flag load on the name comparison when traversing nested anonymous records. The alternate compiler passed the type suite, including 6,025 Clang comparisons. It produced the same four object files and compiler streams as main and passed each GCC-built execution check.

Two fresh copies of each compared compiler and the original main timing executable were rotated in three locked rounds. Each copy made four complete compilations per input per round. The following changes are paired against the two fresh main copies.

| Nesting depth | Leaf fields | Member reads | Median elapsed | Median user cycles | User cycles in each round |
| ---: | ---: | ---: | ---: | ---: | --- |
| 16 | 257 | 64 | -6.832% | -0.678% | -8.392%, -0.678%, +6.577% |
| 32 | 513 | 96 | -1.464% | -1.645% | +3.599%, -1.645%, -3.503% |
| 64 | 1025 | 192 | -1.902% | -2.163% | -1.711%, -3.285%, -2.163% |
| 96 | 257 | 256 | +6.538% | +12.477% | +12.477%, +8.555%, +14.983% |

[Counter samples, output comparisons, tests and measurement scripts](independent-member-flags.tar.xz)
