# Raw string literal decoding (#3446)

## Raw byte strings in the full checker and on guarded inputs

The checker’s old raw narrow and u8 readers decode each character separately. The candidate validates UTF-8 and raw-string terminators in bounded packets, then copies the valid prefix. It preserves the length and the committed output when a character is invalid or a 64-bit output length overflows. Each of three guarded sweeps compared 173,520 cases. An independent enumeration checked 2,236,416 byte-pair and boundary cases.

The complete Release compiler passed 838,341 checker checks and 107 Clang corpus symbol comparisons. The 96-symbol fixture agrees with GCC in all 18,864 data bytes, including empty, UTF-8, wide and ordinary strings. Another 216 compilations checked adjacent raw and extended ordinary literals, including invalid escapes. All 1,371 production objects and diagnostic streams matched main. Instrumentation found no raw narrow or u8 literals in those project files.

The 9700X size matrix covers 220 lengths from zero to 2,049 bytes, seven input shapes, two encodings and both measure and write passes. Each comparison uses the median of three seed ratios against the historical character reader. Random malformed inputs missed most sizes.

| Input shape | Ordinary buffer at parity | Median cycle ratio | Protected edge at parity | Median cycle ratio |
| --- | ---: | ---: | ---: | ---: |
| ASCII | 873/880 | 0.0751 | 695/880 | 0.6062 |
| UTF-8 sequence | 873/880 | 0.1023 | 699/880 | 0.5796 |
| Closing parentheses | 873/880 | 0.0479 | 864/880 | 0.0297 |
| Backslashes | 873/880 | 0.0754 | 690/880 | 0.6021 |
| Random bytes | 3/880 | 1.1759 | 66/880 | 1.0370 |
| Isolated continuation | 852/880 | 0.1578 | 660/880 | 0.6396 |
| Embedded closing sequence | 814/880 | 0.2255 | 545/880 | 0.8980 |


[Counter samples, output comparisons, tests and measurement scripts](raw-byte-validity-and-widths.tar.xz)

## Bounded raw-string delimiters on ordinary and protected buffers

The vector delimiter scanner classifies at most 17 opening bytes and compares the closing delimiter in a bounded load. All 615,301 guarded delimiters agreed with the original span reader. Three seeds also checked 173,520 payload and length cases each, plus an independent 2,236,416 byte-pair and boundary enumeration. Each table cell covers 220 lengths, two encodings and both measurement and writing passes, relative to the scalar reader.

| Input | Ordinary buffer sizes at parity | Median ratio | Protected edge sizes at parity | Median ratio |
| --- | ---: | ---: | ---: | ---: |
| ASCII | 879/880 | 0.0729 | 688/880 | 0.5946 |
| UTF-8 | 879/880 | 0.1034 | 698/880 | 0.5699 |
| Closing parentheses | 879/880 | 0.0461 | 858/880 | 0.0299 |
| Backslashes | 879/880 | 0.0731 | 687/880 | 0.5964 |
| Random bytes | 593/880 | 0.9809 | 584/880 | 0.9886 |
| Isolated continuation | 880/880 | 0.1129 | 662/880 | 0.5980 |
| Embedded closing delimiter | 880/880 | 0.1747 | 568/880 | 0.8665 |


[Counter samples, output comparisons, tests and measurement scripts](bounded-opening-and-closing-delimiters.tar.xz)

## Direct packet stores on ordinary buffers and protected tails

The checker stores the accepted vector prefix directly into the destination, including a masked final packet. The comparison uses the historical character reader on ordinary buffers and on buffers ending at an unreadable page. Each row comprises 220 lengths, two encodings and both sizing and writing. Each ratio is the median of three runs on the locked 9700X.

| Payload | Ordinary sizes at parity | Median cycles / scalar | Protected-end sizes at parity | Median cycles / scalar |
| --- | ---: | ---: | ---: | ---: |
| ASCII | 878/880 | 0.0705 | 711/880 | 0.5197 |
| UTF-8 | 876/880 | 0.1212 | 708/880 | 0.5659 |
| Closing parentheses | 877/880 | 0.0525 | 860/880 | 0.0287 |
| Backslashes | 876/880 | 0.0699 | 714/880 | 0.5144 |
| Random bytes | 866/880 | 0.9209 | 539/880 | 0.9697 |
| Invalid continuation | 875/880 | 0.1066 | 670/880 | 0.5502 |
| Embedded delimiter | 873/880 | 0.1620 | 596/880 | 0.8206 |

Each of three protected sweeps passed 173,520 validity, prefix and length comparisons. The independent byte-pair sweep checked 2,236,416 cases and the bounded delimiter tests checked 615,301. Some ordinary and protected-end lengths still exceed scalar.

[Counter samples, output comparisons, tests and measurement scripts](direct-packet-stores.tar.xz)

## Protected tails, invalid UTF-8 leads and matching closing quotes

Two protected-load implementations were compared across every size. Using an aligned source packet when a masked load would straddle a page improved protected ASCII. The random-byte shape remained above parity at many lengths. Each cell counts 880 comparisons with the historical character reader. The table also shows two subsequent implementations on ordinary buffers.

| Reader and placement | ASCII | UTF-8 | Closing parentheses | Backslashes | Random bytes | Invalid continuation | Embedded delimiter |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Page-aligned tail ordinary | 871 | 871 | 872 | 871 | 426 | 871 | 843 |
| Page-aligned tail protected | 869 | 869 | 873 | 869 | 204 | 860 | 584 |
| Bounded suffix ordinary | 875 | 875 | 876 | 875 | 724 | 873 | 865 |
| Bounded suffix protected | 714 | 711 | 856 | 714 | 451 | 668 | 595 |
| Early invalid lead ordinary | 880 | 880 | 880 | 880 | 880 | 880 | 879 |
| Paired closing quotes ordinary | 878 | 878 | 879 | 878 | 878 | 880 | 880 |

The full paired-quote compiler passed 838,341 checker checks, the independent Clang symbol comparison on 107 translation units, 216 mixed acceptance and diagnostic cases and the GCC object comparison on 96 symbols totaling 18,864 bytes. It reproduced the 1,371 project objects. The native fixture sweeps each covered 173,520 guarded comparisons per seed, 2,236,416 independent byte-pair cases and 615,301 delimiters.

[Counter samples, output comparisons, tests and measurement scripts](guarded-loads-and-early-invalid-bytes.tar.xz)

## Paired closing quotes on ordinary buffers and protected ends

Each cell counts the input lengths, encodings and sizing or writing calls at or below the historical character reader’s median cycle count on the 9700X. Each placement has 6,160 comparisons. Parentheses in the payload can mark the end of a raw literal only when the closing quote follows at the exact delimiter distance. Reusing quote bits from the same packet reduces additional loads reaching an unreadable page.

| Reader and placement | ASCII | UTF-8 | Parentheses | Backslashes | Random bytes | Invalid continuation | Embedded delimiter |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Early invalid lead ordinary | 880/880 | 880/880 | 880/880 | 880/880 | 880/880 | 880/880 | 879/880 |
| Early invalid lead protected | 880/880 | 880/880 | 880/880 | 880/880 | 880/880 | 880/880 | 769/880 |
| Paired closing quotes ordinary | 878/880 | 878/880 | 879/880 | 878/880 | 878/880 | 880/880 | 880/880 |
| Paired closing quotes protected | 880/880 | 880/880 | 880/880 | 880/880 | 880/880 | 880/880 | 880/880 |

The paired-quote reader met scalar on all 6,160 protected comparisons and 6,151 ordinary comparisons. Seven ordinary misses had a one-byte UTF-8 payload. The other two were random-byte inputs of 40 and 385 bytes. The protected maximum ratio across the seven shapes was 0.8405. The separate guard and exhaustive checks for each implementation are included.

[Counter samples, output comparisons, tests and measurement scripts](protected-embedded-delimiters.tar.xz)

## Raw delimiter windows and whole literal groups

Each raw part was measured in sizing and writing modes, in ordinary and UTF-8 encodings, over seven payload shapes and 220 payload lengths up to 2,049 bytes. The 9700X ran each reader over the same input in seven interleaved passes and three seeded runs under the host lock. Each ratio is the median of the three paired cycle ratios against the historical character reader.

| Closing delimiter reader | Buffer | At or below scalar | Median ratio | Maximum ratio |
| --- | --- | ---: | ---: | ---: |
| Word comparisons | ordinary | 6,157/6,160 | 0.0891 | 1.0074 |
| Word comparisons | protected end | 6,160/6,160 | 0.0690 | 0.4279 |
| 16-byte window with short-word case | ordinary | 6,160/6,160 | 0.0924 | 0.9837 |
| 16-byte window with short-word case | protected end | 6,160/6,160 | 0.0748 | 0.4470 |

The second comparison calls the complete decoder and includes the group-wide validation, allocation, sizing, writing and terminator. Single parts cover the same lengths and seven payload shapes. The concatenation test uses one to 65 independently backed parts. The two variants below cache the first validated span. Both reproduced the public results, failing part index, arena position and all output bytes in 126,016 protected calls per seed. The table reports ordinary-buffer command-internal calls on the 9700X.

| Closing delimiter reader | Group | At or below scalar | Median ratio | Maximum ratio |
| --- | --- | ---: | ---: | ---: |
| Word comparisons | single part | 3,080/3,080 | 0.0860 | 0.5429 |
| Word comparisons | concatenated | 910/910 | 0.2131 | 0.7833 |
| 16-byte window with short-word case | single part | 3,080/3,080 | 0.0888 | 0.5373 |
| 16-byte window with short-word case | concatenated | 910/910 | 0.2151 | 0.8070 |

Commit `83694b264` uses a single bounded suffix window even for the shortest delimiters. Its new permanent test froze 198 expected results across the first 66 byte offsets. Both the parent and the submitted implementation passed all 198. Independently removing the embedded-delimiter check, omitting the fourth UTF-8 byte check, and assigning the wrong failing part caused 66, 66 and 132 failures respectively. Three native seeds each reproduced 126,016 complete protected calls with the submitted functions. The local integrated checker also reproduced 216 mixed and extended command-line results, 1,371 project objects, and all 96 GCC fixture-symbol payloads (18,864 bytes). The tables above describe the two measured design iterations. The submitted uniform-window source has its own native width and complete-compiler runs.

[Counter samples, output comparisons, tests and measurement scripts](raw-delimiter-windows-and-group-decoding.tar.xz)

## Complete submitted groups and independently encoded wide code units

On the 9700X, the complete decoder from PR #3741 sizes the group, allocates it and writes its bytes on each call. All ordinary-buffer single-part and concatenation medians used fewer cycles than the historical scalar entry. Each table entry combines three native seeds, each with seven interleaved passes. The one-part group sizes span zero to 2,049 payload bytes and the concatenated groups contain one to 65 parts.

| Group | Combinations at parity | Median cycle ratio | Maximum cycle ratio |
| --- | ---: | ---: | ---: |
| Single part | 3,080/3,080 | 0.0862 | 0.5223 |
| Concatenated | 910/910 | 0.2058 | 0.7009 |

For the wide raw-string follow-up, the production reach counters found zero wide raw parts in the 1,371 Lua, SQLite and musl files. The dedicated source produced 32 raw-part visits in each of UTF-16, UTF-32 and wide mode at the part entry, with 32 more in each at the historical character reader. Each group includes sizing and writing.

An initial vector writer matched Python’s independent UTF-16LE and UTF-32LE encoders on all 1,112,063 nonzero Unicode scalar values in 8,757 groups in all three output encodings. On the 9700X, three seeds each compared the validity, committed prefix and length in 433,800 protected part cases and the return fields, arena position and bytes on 283,966 complete calls. The local Release compiler matched all 462 independently generated GCC symbol payloads (213,444 bytes), 216 mixed and extended compilations, all 1,371 project objects and 107 Clang translation units. It also passed all 838,539 existing checker checks. The new 396 frozen wide-packet expectations passed on the narrow PR and the first wide implementation. Losing a surrogate, truncating a 32-bit code point, and assigning the wrong failing part caused 66, 132 and 99 failures, respectively. The wide per-size measurements are in progress.

[Counter samples, output comparisons, tests and measurement scripts](submitted-groups-and-wide-code-units.tar.xz)

## Submitted wide raw writer and checker expectations

The submitted implementation at `b4cd711728bf50ef34a2845b3ae800e32247713e` shares its UTF-8 validity and raw delimiter scan with the narrow writer from #3741. UTF-16 supplementary characters commit as a pair even when the caller supplies a nearly exhausted length. The test fixture alternates which token supplies the group encoding and checks every byte offset through 65 at a protected page boundary.

| Local Release comparison | Result |
| --- | --- |
| Full checker | 838,935 passed |
| New protected expectations on parent and head | 396 passed on each |
| Dropped low surrogate, truncated 32-bit value, wrong failed part | 66, 132 and 99 failures |
| UTF-16LE and UTF-32LE against Python, including wide mode | All 1,112,063 nonzero scalar values across 8,757 groups |
| Object symbol payloads against independent GCC and Python outputs | 462 symbols and 213,444 bytes identical |
| Mixed and extended compiler calls | 216 matching statuses, objects and streams |
| Lua, SQLite and musl debug compiles | 1,371 matching objects |
| Independent Clang corpus | 107 translation units passed |
| Protected part and complete-group comparisons | 433,800 and 283,966 per seed, three seeds |

The native per-size and complete compiler measurements for the submitted commit are separate. An exploratory single native seed on the preceding implementation exposed losses among small multibyte writes. The draft remains subject to those comparisons.

[Counter samples, output comparisons, tests and measurement scripts](submitted-wide-raw-code-units.tar.xz)

## Complete raw literal calls on ordinary and protected buffers

The complete submitted decoder at `83694b264ad667ba9bd7b56529813fef1a3cb9d6` measures, allocates and writes each group. Each cell uses paired cycle ratios from three seeds on the locked 9700X. Protected inputs end immediately before an inaccessible page.

| Buffer | Group | At or below scalar | Median ratio | Worst ratio |
| --- | --- | ---: | ---: | ---: |
| Ordinary | Single part | 3,080/3,080 | 0.0862 | 0.5223 |
| Ordinary | Concatenated | 910/910 | 0.2058 | 0.7009 |
| Protected | Single part | 3,080/3,080 | 0.0407 | 0.2097 |
| Protected | Concatenated | 910/910 | 0.0594 | 0.1602 |

The independently rebuilt native checker passed all 838,539 checks. GCC and both compiler binaries agreed on 96 symbol payloads containing 18,864 bytes. The two compiler fixture objects and both streams matched. Complete-project clock and cycle measurements are separate.

[Counter samples, output comparisons, tests and measurement scripts](submitted-guarded-groups-and-gcc.tar.xz)

## Ordinary-buffer size comparisons for the submitted wide writer

The submitted wide raw-string revision `b4cd711728bf50ef34a2845b3ae800e32247713e` was measured over three native seeds. This table uses ordinary buffers, all payload lengths selected by the harness from zero through 2,049, and both sizing and writing calls. Each cell uses the median paired ratio.

| Measurement | At or below comparison | Median ratio | Maximum ratio |
| --- | ---: | ---: | ---: |
| Wide part against original default | 13,200/13,200 | 0.14606 | 0.95984 |
| Wide part against historical scalar | 13,105/13,200 | 0.15131 | 1.48026 |
| Complete wide group against original default | 8,550/8,550 | 0.16810 | 0.72079 |
| Complete wide group against historical scalar | 8,550/8,550 | 0.16825 | 0.72121 |
| Complete wide group against stacked parent #3741 | 8,462/8,550 | 0.16483 | 1.43213 |
| Narrow part against historical scalar | 6,160/6,160 | 0.08796 | 0.99240 |

The largest wide-part regression was a two-byte multibyte UTF-16 write. The complete call for that case also regressed against the immediate narrow-string parent. The wide draft is held on the size requirement.

[Counter samples, output comparisons, tests and measurement scripts](submitted-wide-ordinary-sizes.tar.xz)

## Project builds and all part sizes for the narrow raw-string decoder

PR #3741 at `83694b264ad667ba9bd7b56529813fef1a3cb9d6` and its parent `7806ca23b5b47bf72c9a522fab45d6a55ec4d93b` produced identical debug objects, standard output and diagnostics for every Lua, SQLite and musl translation unit at both tiers. The native manifests cover 2,742 objects.

Each input was compiled under two aliases of each Release executable. Each table entry is the median over five exclusive 9700X rounds, each of which timed four processes per alias on the same core. Alias columns compare two labels for the identical executable.

| Workload | Elapsed time | User cycles | Unchanged baseline alias, cycles | Unchanged candidate alias, cycles |
| --- | ---: | ---: | ---: | ---: |
| Tier 0 Lua | -0.499% | -0.221% | -0.244% | -0.448% |
| Tier 0 SQLite | -3.270% | -0.181% | +0.056% | +0.028% |
| Tier 0 musl | -2.489% | -0.490% | -0.954% | -0.332% |
| Tier 1 Lua | -1.324% | -0.221% | -0.100% | +0.084% |
| Tier 1 SQLite | -0.113% | -0.061% | +0.038% | -0.026% |
| Tier 1 musl | +0.476% | -0.292% | -0.151% | +0.360% |

Tier 1 musl used fewer cycles in each of the five rounds. Its +0.476% elapsed-time change was within the differences between aliases of the same executables. The baseline aliases differed by −2.517% in median elapsed time and the candidate aliases by +6.016%.

The following results cover the individual sizing and writing calls. Ratios are the medians of three seeded ratios for each case.

| Buffer | At or below both baselines | Worst against default | Worst against scalar |
| --- | ---: | ---: | ---: |
| Ordinary | 6,160/6,160 | 0.64916 | 0.99609 |
| Protected | 6,160/6,160 | 0.28970 | 0.45218 |

Together with the 7,980 complete-group comparisons recorded above, the submitted source passed all 20,300 size cases against both baselines.

[Counter samples, output comparisons, tests and measurement scripts](submitted-narrow-landing.tar.xz)

## Protected-buffer size comparisons for the submitted wide writer

The same submitted wide-string revision `b4cd711728bf50ef34a2845b3ae800e32247713e` was timed on inputs ending immediately before a protected page. Each length, shape, encoding and operation uses the paired median from three native seeds. The original default and historical scalar measurements use the base before the narrow PR. The parent comparison includes the narrow PR’s delimiter and span improvements.

| Operation and baseline | At or below baseline | Median ratio | Maximum ratio |
| --- | ---: | ---: | ---: |
| Wide part, original default | 13,200/13,200 | 0.07136 | 0.25601 |
| Wide part, scalar | 13,200/13,200 | 0.10953 | 0.37858 |
| Wide group, original default | 8,550/8,550 | 0.06761 | 0.19397 |
| Wide group, scalar | 8,550/8,550 | 0.06762 | 0.19443 |
| Wide group, immediate #3741 parent | 8,302/8,550 | 0.16610 | 1.47234 |
| Narrow part, original default | 6,160/6,160 | 0.05008 | 0.29286 |
| Narrow part, scalar | 6,160/6,160 | 0.07023 | 0.45107 |

The submitted wide change missed 248 complete-group cases against its immediate parent on protected buffers. The ordinary-buffer misses are recorded in the preceding section.

[Counter samples, output comparisons, tests and measurement scripts](submitted-wide-protected-sizes.tar.xz)

## Two short wide-string writers on ordinary and protected inputs

Both short-input implementations matched the Python Unicode oracle for 1,112,063 Unicode scalar values in UTF-16, UTF-32 and wide literals. Each passed 433,800 guarded comparisons at each of three seeds. The performance sweep covered 1,560 combinations of length, spelling, output encoding and sizing or writing for each placement. Each cell uses the median of three paired candidate/scalar cycle ratios.

| Implementation | Input | Matched or beat historical scalar | Worst ratio |
| --- | --- | ---: | ---: |
| Leading bytes and packed surrogate output | Ordinary | 1,540/1,560 | 1.14286 |
| Leading bytes and packed surrogate output | Protected | 1,560/1,560 | 0.37215 |
| Aligned dword windows | Ordinary | 1,515/1,560 | 1.10266 |
| Aligned dword windows | Protected | 1,560/1,560 | 0.37118 |

Both variants still have short inputs above the scalar time.

[Counter samples, output comparisons, tests and measurement scripts](two-short-wide-writers.tar.xz)
