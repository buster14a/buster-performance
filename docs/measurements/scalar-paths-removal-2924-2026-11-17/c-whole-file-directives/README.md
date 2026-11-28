# Scanning directives once for whole files and windows

The default preprocessor scans a whole file or refines it in windows. The whole-file implementation counts directive tokens and then reads their kinds again to publish positions. The candidate collects start-of-line and directive masks together while reading each 64-token block, allocates the final table, and emits positions from those masks. The reach counters below came from the ordinary preprocessor process on the native Ryzen 7 9700X. They count each prepared file including included headers.

| Mode | Corpus | Whole files | Whole tokens | Whole directives | Whole files below 64 tokens | Windowed files | Windowed tokens | Windowed directives |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| default | lua | 3,135 | 1,551,479 | 169,017 | 1,404 | 0 | 0 | 0 |
| default | sqlite | 159 | 68,425 | 8,589 | 71 | 1 | 1,166,437 | 12,548 |
| default | musl | 23,502 | 16,498,273 | 2,168,328 | 6,773 | 0 | 0 | 0 |
| whole | lua | 3,135 | 1,551,479 | 169,017 | 1,404 | 0 | 0 | 0 |
| whole | sqlite | 160 | 1,234,862 | 21,137 | 71 | 0 | 0 | 0 |
| whole | musl | 23,502 | 16,498,273 | 2,168,328 | 6,773 | 0 | 0 | 0 |

## Size and density comparisons

The whole-file harness checked token counts 0–130 and 28 additional boundaries through 16,384 tokens. Seven directive distributions and both page placements give 2,226 comparisons. Each candidate was checked against independently generated positions and line masks. Each size entry uses the median of three seeded candidate/baseline ratios. Baseline and candidate were interleaved in nine rounds per seed.

| Whole-file scan | Sizes meeting baseline | Median ratio | Slowest ratio |
| --- | ---: | ---: | ---: |
| Shared eight-word extractor | 684/2,226 | 1.346 | 55.041 |
| Per-word masks | 1,912/2,226 | 0.882 | 26.826 |
| Single-marker shortcut | 2,141/2,226 | 0.756 | 26.965 |
| Dense compressed stores | 2,112/2,226 | 0.730 | 27.473 |
| Bounded stores | 2,200/2,226 | 0.536 | 1.164 |
| Four-position groups | 1,662/2,226 | 0.859 | 60.118 |
| Compact one- and two-marker emission | 2,222/2,226 | 0.523 | 1.164 |
| Local masks with per-word emission | 2,011/2,226 | 0.514 | 1.200 |
| Local masks with bounded stores | 1,912/2,226 | 0.524 | 1.159 |

The compact one- and two-marker implementation met baseline on all 2,212 nonempty-token comparisons. Four zero-token cases exceeded baseline. The complete compiler bypasses scratch acquisition on empty files.

A separate gate compares equivalent extraction from retained window masks with the shipping grouped vector compressor. It covered 57 word counts through 4,096, all 65 popcounts, three mixed distributions, and both ends of protected mappings.

| Window extraction | Cases meeting shipping | Median ratio | Slowest ratio |
| --- | ---: | ---: | ---: |
| Per word, exact output | 3,194/7,752 | 1.300 | 3.700 |
| Grouped nonzero words, vector compression | 1,080/7,752 | 1.188 | 1.925 |
| Grouped nonzero words, exact output | 2,945/7,752 | 1.288 | 3.934 |

## Complete preprocessor commands

The second compiler keeps up to eight mask pairs in local storage and obtains scratch for longer files. Each version passed the native Clang-backed preprocessor tests. Both versions matched the complete output and diagnostics in all nine mode and corpus combinations. For each command the table gives the median ratio across five paired rounds of three fresh invocations. Positive values mean more user cycles.

| Mask storage | Corpus | Default | Whole files forced | 4,096-byte windows | Isolated scan, baseline → candidate cycles/token |
| --- | --- | ---: | ---: | ---: | ---: |
| Scratch | lua | +0.290% | +0.168% | +0.481% | 0.126 → 0.076 |
| Scratch | sqlite | +0.735% | +0.296% | +1.042% | 0.140 → 0.085 |
| Scratch | musl | +0.141% | -0.149% | +0.163% | 0.423 → 0.164 |
| Local buffer and scratch | lua | -0.260% | -0.323% | +0.417% | 0.127 → 0.075 |
| Local buffer and scratch | sqlite | +0.488% | -0.002% | +0.350% | 0.152 → 0.083 |
| Local buffer and scratch | musl | +0.430% | +0.497% | +0.692% | 0.426 → 0.159 |

The current extractor still wins on most window distributions. The complete preprocessor also uses more cycles for several workloads. The replacement remains experimental.

[Harnesses, patches, per-size measurements, process logs, Clang results and output hashes](native-directive-measurements.tar.xz)

## Directive masks, column placement and eight-lane line ends

The retained-mask implementation scans the token kinds once and shares position extraction with the windowed compiler. It also records which directive kinds occurred. A file with no conditionals can finish without visiting the pairing and note scans. The second layout places the byte-sized kinds between the 32-bit end and link columns. The third layout resolves eight line ends at a time.

The timing driver compared all table fields, notes and guard results at 159 lengths and nine token distributions. Each cell is the median paired candidate/baseline timing ratio for three seeds. In this four-way run, two layouts met baseline at all 1,431 cells. The earlier two-way run of the retained-mask layout missed two alternating inputs at 4,095 and 4,096 tokens.

| Layout | Cells meeting baseline | Median cycle ratio | Slowest cycle ratio |
| --- | ---: | ---: | ---: |
| Retained masks and adjacent 32-bit columns | 1431/1,431 | 0.5852 | 0.9602 |
| Kinds between end and link columns | 1431/1,431 | 0.5899 | 0.9637 |
| Eight simultaneous line-end searches | 1340/1,431 | 0.7166 | 3.8360 |

The first layout also ran in the complete compiler. All nine preprocessing configurations matched the original's output SHA-256 and diagnostics. Each percentage is the median of five paired rounds with three processes per binary. The last two columns give the median complete directive-table benchmark over three runs.

| Corpus | Default | Forced whole file | 4 KiB windows | Parent cycles/token | Retained cycles/token |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | -1.255% | -1.152% | -0.803% | 0.424 | 0.334 |
| sqlite | +0.103% | -0.442% | +0.326% | 0.329 | 0.248 |
| musl | -0.847% | -0.825% | -0.405% | 2.681 | 2.195 |

[Source, native table sweep, Clang-backed suite, compiler outputs and cycle logs](retained-masks-and-line-ends.tar.xz)

## Line ends at the final unsigned token

When a directive has no later line start in the last bitmap word, the line cursor can advance past the largest 32-bit token position. The updated implementation widens the cursor. A sparse-bitmap fixture checks the last marked line, exhaustion in the same word and a directive on the last logical token. The native Clang suite passed its 240 windowed sources, 24 complete units and 64 generated C17 and C23 cases each. A second table oracle passed 52 fixed fixtures and rejected nine deliberate changes to positions, ends, kinds, links, notes and guards.

The updated table builder met baseline at 1,431 of 1,431 cells, across 159 lengths and nine distributions on the 9700X. The median paired ratio over three seeds was 0.5851 and the slowest was 0.9637.

[Compiler patches, native Clang and fixed-oracle results, mutation outcomes and all per-size samples](directive-tables-unsigned-cursor.tar.xz)

## Interleaved directive columns in complete preprocessing

Each configuration matched the untouched parent’s preprocessor output and diagnostics. The first three columns give the median paired change in complete preprocessing user cycles over five rounds with three fresh processes per executable. The last two columns time the directive-table benchmark in cycles per token across three runs.

| Corpus | Default | Forced whole file | 4 KiB windows | Parent table | Candidate table |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | -0.040% | -0.131% | +0.047% | 0.422 | 0.334 |
| sqlite | +1.024% | +0.605% | +0.954% | 0.328 | 0.247 |
| musl | +0.465% | +0.328% | +0.890% | 2.687 | 2.204 |

[Compiler source, output digests, directive-table measurements and process logs](interleave-preprocessing.tar.xz)

## Interleaved columns with an unsigned line cursor in complete preprocessing

Each configuration matched the untouched parent’s preprocessor output and diagnostics. The first three columns give the median paired change in complete preprocessing user cycles over five rounds with three fresh processes per executable. The last two columns time the directive-table benchmark in cycles per token across three runs.

| Corpus | Default | Forced whole file | 4 KiB windows | Parent table | Candidate table |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | -0.784% | -0.944% | -0.552% | 0.422 | 0.331 |
| sqlite | +0.137% | -0.221% | +0.199% | 0.333 | 0.249 |
| musl | -0.490% | -0.334% | +0.023% | 2.683 | 2.180 |

[Compiler source, output digests, directive-table measurements and process logs](bounded-preprocessing.tar.xz)

## Complete bitmap words and an end-of-file line marker in complete preprocessing

The logical end of the token stream is a marked line start. This also gives the final complete bitmap word its own terminating slot. The full-width scanner uses ordinary loads for complete words and a masked load for the last partial word. A fixed-answer table oracle checked 52 fixtures and rejected 13 changes, including a load that crossed the protected end of its input. The Clang comparisons passed. The table gives median paired ratios across three seeds on the 9700X.

| Scanner | Cells meeting parent | Median ratio | Slowest ratio |
| --- | ---: | ---: | ---: |
| Bounded cursor | 1431/1,431 | 0.5873 | 0.9662 |
| End marker | 1431/1,431 | 0.5289 | 0.9672 |
| End marker and unmasked complete words | 1431/1,431 | 0.5053 | 0.9697 |

Each configuration matched the untouched parent’s preprocessor output and diagnostics. The first three columns give the median paired change in complete preprocessing user cycles over five rounds with three fresh processes per executable. The last two columns time the directive-table benchmark in cycles per token across three runs.

| Corpus | Default | Forced whole file | 4 KiB windows | Parent table | Candidate table |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | -0.979% | -1.158% | -0.672% | 0.425 | 0.297 |
| sqlite | +0.889% | +0.092% | +0.464% | 0.324 | 0.233 |
| musl | -0.534% | -0.584% | -0.377% | 2.678 | 1.986 |

[Compiler source, output digests, directive-table measurements and process logs](fullscan-preprocessing.tar.xz)

## Directive ends from consecutive line ranks

The line-rank experiments derive each directive end by projecting marked hashes into ordered line-start bits, shifting by one and projecting back. An outstanding directive carries across empty bitmap words. The paired implementations materialize the position and end columns together.

Fourteen token distributions span 159 lengths, including zero, every packet boundary in the original matrix, and 16,384 tokens. Each candidate was checked at every cell against the parent for positions, ends, kinds, conditional links, notes and the include guard. Per-cell times are the median of three paired ratios from the locked Ryzen 7 9700X.

| Builder | Original distributions | Five mixed line-start distributions | All | Median ratio | Slowest ratio |
| --- | ---: | ---: | ---: | ---: | ---: |
| Current PR, rank experiment | 1,431/1,431 | 794/795 | 2,225/2,226 | 0.7200 | 1.0398 |
| Ends during scan | 1,429/1,431 | 756/795 | 2,185/2,226 | 0.5650 | 1.2750 |
| Ends after scan | 1,429/1,431 | 765/795 | 2,194/2,226 | 0.5866 | 1.2937 |
| Sparse line ranks | 1,431/1,431 | 751/795 | 2,182/2,226 | 0.5637 | 1.2201 |
| Current PR, paired experiment | 1,431/1,431 | 794/795 | 2,225/2,226 | 0.7069 | 1.0352 |
| Paired words | 1,430/1,431 | 778/795 | 2,208/2,226 | 0.5780 | 1.0724 |
| One-bit fast path | 1,422/1,431 | 773/795 | 2,195/2,226 | 0.5755 | 1.1261 |
| Enumerated bits | 1,419/1,431 | 771/795 | 2,190/2,226 | 0.7026 | 1.1465 |

The current PR builder exceeded scalar in the following expanded-harness cells. Shape 11 places a line start every 521 tokens and marks two of each three starts as directives.

- line-ranks, 16,384 tokens, shape 11, ratio 1.0398.
- paired-lines, 16,384 tokens, shape 11, ratio 1.0352.

[Source, commands, checks and every timing sample](directive-line-ranks.tar.xz)

## Word-level successor queries and full token blocks

The line successor first examines the remaining bits of the current word, then searches eight line words together. The token scan compares full blocks without a tail mask and masks the final partial block.

Fourteen token distributions span 159 lengths, including zero, every packet boundary in the original matrix, and 16,384 tokens. Each candidate was checked at every cell against the parent for positions, ends, kinds, conditional links, notes and the include guard. Per-cell times are the median of three paired ratios from the locked Ryzen 7 9700X.

| Builder | Original distributions | Five mixed line-start distributions | All | Median ratio | Slowest ratio |
| --- | ---: | ---: | ---: | ---: | ---: |
| Current PR | 1,431/1,431 | 782/795 | 2,213/2,226 | 0.7109 | 1.0427 |
| Masked line-word successor | 1,431/1,431 | 795/795 | 2,226/2,226 | 0.6538 | 0.9776 |
| Full unmasked token blocks | 1,431/1,431 | 795/795 | 2,226/2,226 | 0.7100 | 0.9581 |
| Both changes | 1,431/1,431 | 795/795 | 2,226/2,226 | 0.6507 | 0.9666 |

The current PR builder exceeded scalar in the following expanded-harness cells. Shape 11 places a line start every 521 tokens and marks two of each three starts as directives.

- word-search, 513 tokens, shape 12, ratio 1.0134.
- word-search, 767 tokens, shape 12, ratio 1.0136.
- word-search, 1,023 tokens, shape 12, ratio 1.0024.
- word-search, 1,024 tokens, shape 12, ratio 1.0083.
- word-search, 1,025 tokens, shape 12, ratio 1.0123.
- word-search, 2,047 tokens, shape 12, ratio 1.0412.
- word-search, 2,048 tokens, shape 12, ratio 1.0427.
- word-search, 2,049 tokens, shape 12, ratio 1.0358.
- word-search, 8,191 tokens, shape 12, ratio 1.0211.
- word-search, 8,192 tokens, shape 12, ratio 1.0130.
- word-search, 8,193 tokens, shape 12, ratio 1.0161.
- word-search, 16,384 tokens, shape 11, ratio 1.0263.
- word-search, 16,384 tokens, shape 12, ratio 1.0066.

[Source, commands, checks and every timing sample](line-word-successors.tar.xz)

## Checking the exhausted line cursor

The complete-block scanner and the eight-word successor search were rerun with the successor returning immediately if its caller has reached the end. This preserves the original empty-input and out-of-range contract before the first bitmap read.

Fourteen token distributions span 159 lengths, including zero, every packet boundary in the original matrix, and 16,384 tokens. Each candidate was checked at every cell against the parent for positions, ends, kinds, conditional links, notes and the include guard. Per-cell times are the median of three paired ratios from the locked Ryzen 7 9700X.

| Builder | Original distributions | Five mixed line-start distributions | All | Median ratio | Slowest ratio |
| --- | ---: | ---: | ---: | ---: | ---: |
| Current PR | 1,431/1,431 | 775/795 | 2,206/2,226 | 0.7144 | 1.0463 |
| Masked line-word successor | 1,431/1,431 | 795/795 | 2,226/2,226 | 0.6573 | 0.9806 |
| Full unmasked token blocks | 1,431/1,431 | 795/795 | 2,226/2,226 | 0.7182 | 0.9652 |
| Complete blocks and guarded successor | 1,431/1,431 | 795/795 | 2,226/2,226 | 0.6722 | 0.9922 |

The current PR builder exceeded scalar in the following expanded-harness cells. Shape 11 places a line start every 521 tokens and marks two of each three starts as directives. Shape 12 takes three out of four pseudorandom line-start values.

- guarded-search, 511 tokens, shape 12, ratio 1.0146.
- guarded-search, 512 tokens, shape 12, ratio 1.0099.
- guarded-search, 513 tokens, shape 12, ratio 1.0300.
- guarded-search, 767 tokens, shape 12, ratio 1.0188.
- guarded-search, 768 tokens, shape 12, ratio 1.0051.
- guarded-search, 769 tokens, shape 12, ratio 1.0130.
- guarded-search, 1,023 tokens, shape 12, ratio 1.0239.
- guarded-search, 1,024 tokens, shape 12, ratio 1.0178.
- guarded-search, 1,025 tokens, shape 12, ratio 1.0008.
- guarded-search, 2,047 tokens, shape 12, ratio 1.0463.
- guarded-search, 2,048 tokens, shape 12, ratio 1.0440.
- guarded-search, 2,049 tokens, shape 12, ratio 1.0432.
- guarded-search, 4,095 tokens, shape 12, ratio 1.0287.
- guarded-search, 4,096 tokens, shape 12, ratio 1.0223.
- guarded-search, 4,097 tokens, shape 12, ratio 1.0183.
- guarded-search, 8,191 tokens, shape 12, ratio 1.0225.
- guarded-search, 8,192 tokens, shape 12, ratio 1.0320.
- guarded-search, 8,193 tokens, shape 12, ratio 1.0336.
- guarded-search, 16,384 tokens, shape 11, ratio 1.0267.
- guarded-search, 16,384 tokens, shape 12, ratio 1.0244.

[Source, commands, checks and every timing sample](guarded-line-successors.tar.xz)

## Integrating the table builder with conditional pairing

Main at 5f5302828 includes conditional pairing and shared note storage from PR #3694. The integrated candidate keeps the early return for tables without conditionals and uses the destination arena when acquiring scratch for the pairing stack. The complete compiler passed 422 fixed cases, 256 generated Clang comparisons and all 176 header configurations. Window preparation matched on 240 sources, 119,628 cuts and 1,051 directive-position checks.

The table below compares against the current main table builder in the same optimized harness on the locked 9700X. All 2,226 cells matched for positions, line ends, kinds, conditional links, notes and include guards. Ratios compare three paired seeds.

| Table builder | Cells meeting main | Median ratio | Slowest cell |
| --- | ---: | ---: | ---: |
| Integrated draft | 2,224/2,226 | 0.7353 | 1.0376 |
| Guarded line-word search | 2,224/2,226 | 0.7168 | 1.0453 |
| Complete token blocks | 2,226/2,226 | 0.7325 | 0.9398 |
| Complete blocks and guarded search | 2,226/2,226 | 0.7079 | 0.9918 |

The guarded cursor and fixed-answer table oracle passed 65 cases on each of the prior block-scanner and guarded-search implementations. All nine block-scanner mutations and thirteen guarded-search mutations were detected. The protected inputs catch reads past the final token packet and the final line-bitmap packet, including an already-exhausted cursor.

### Complete preprocessing before conditional pairing landed

The guarded-search compiler was also compared against cc7d4ffb4. Every complete preprocessor output and diagnostic byte matched. The first three columns show median changes in user cycles over five paired rounds of three fresh processes per side. The last two give median table-builder cycles per token. The positive SQLite cells keep this version below the full acceptance gate.

| Corpus | Default | Forced whole file | 4 KiB windows | Parent table | Candidate table |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | -0.440% | -0.626% | -0.421% | 0.422 | 0.320 |
| sqlite | +0.047% | -0.201% | +0.535% | 0.323 | 0.248 |
| musl | -0.372% | -0.421% | -0.231% | 2.674 | 2.178 |

[Integrated source, guarded size matrix, fixed-answer mutations, whole-preprocessing samples and test logs](integrated-conditional-pairs.tar.xz)

## Unmasked full token blocks before conditional pairing

The parent is cc7d4ffb4. The scanner loads each complete 64-token packet directly and uses a mask for the tail. Each cell is the median paired change in user cycles over five rounds of three fresh processes. All nine output and diagnostic comparisons matched.

| Corpus | Default | Whole file | 4 KiB windows | Parent table cycles/token | Candidate table cycles/token |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | -1.044% | -0.818% | -0.733% | 0.421 | 0.312 |
| sqlite | +0.029% | -0.109% | -0.142% | 0.326 | 0.245 |
| musl | -0.329% | -0.155% | -0.019% | 2.671 | 2.164 |

[Native commands, per-round user cycles, table samples and output digests](blockscan-whole.tar.xz)

## Complete preprocessing with whole token blocks on integrated main

Against main `5f5302828`, the two complete-block implementations reproduced every byte of preprocessed output and diagnostics in all nine inputs and processing modes. Both passed the 422 fixed cases, 256 Clang-backed generated cases and 176 header configurations. Native timings use five paired rounds of three fresh processes on CPU 2 of the locked 9700X. The final two columns give table construction cycles per token from three separate runs.

| Implementation | Corpus | Default | Forced whole file | 4 KiB windows | Main table | Candidate table |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Previous draft | lua | -1.186% | -1.081% | -0.605% | 0.330 | 0.246 |
| Previous draft | sqlite | +0.004% | -0.975% | -0.271% | 0.280 | 0.214 |
| Previous draft | musl | -1.052% | -1.310% | -0.880% | 1.969 | 1.476 |
| Complete token blocks | lua | -1.170% | -1.125% | -0.820% | 0.331 | 0.226 |
| Complete token blocks | sqlite | -0.285% | -0.760% | -0.306% | 0.280 | 0.206 |
| Complete token blocks | musl | -1.096% | -1.222% | -0.928% | 1.968 | 1.465 |
| Complete blocks and guarded line search | lua | -0.953% | -1.127% | -0.556% | 0.330 | 0.231 |
| Complete blocks and guarded line search | sqlite | -0.321% | -0.735% | -0.759% | 0.281 | 0.208 |
| Complete blocks and guarded line search | musl | -1.379% | -1.522% | -1.179% | 1.967 | 1.482 |

The complete-token-block implementation at `452fa73ac` improved all nine whole-process comparisons and met the per-size requirement in all 2,226 cells. Its slowest paired size ratio was 0.9398. The guarded-search implementation also improved all nine whole-process comparisons and had a slowest paired size ratio of 0.9918.

[Compiler patches, complete-process counters, table costs, hashes and Clang oracles](integrated-token-blocks-whole-preprocessing.tar.xz)
