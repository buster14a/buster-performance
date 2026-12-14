# Lexer output for prefixed literals and unknown tokens

This record covers the rare scalar writes after token-kind compression in the normal lexer at cc7d4ffb4. The byte lookup classifies the L, u and U lanes together, overrides u8 from the second byte, uses the quote to select string versus character, and applies unknown and start-of-line masks before compression. The nine-vector deferred source snapshot provides the two lookahead bytes at the end of a chunk.

## Reach in the preprocessor

The unmodified dispatch was instrumented first. Windowing can split a literal and change the number of unknown lanes presented to a single write. The dense input contains 65 of each of the eight named literal kinds.

| Corpus | Default chunks | Prefixes | Unknown | 4 KiB chunks | Prefixes | Unknown |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| lua | 26942 | 170 | 0 | 27869 | 170 | 0 |
| sqlite | 19788 | 10 | 2 | 20506 | 10 | 20 |
| musl | 191548 | 3356 | 0 | 199261 | 3356 | 3 |
| dense | 37 | 520 | 0 | 39 | 520 | 0 |

## Source boundaries and token output

Three seeded comparisons each checked 3,600 complete token streams over 90 source lengths and ten input shapes. The unmodified scalar tokenizer supplies the expected token kinds, starts and ends. The source ends at an inaccessible page. A separate 2,560-case test checks the eight named literal classes and two malformed spellings, on every byte lane at two vector boundaries and with both start-of-line states. The expected kinds, spellings and columns were verified by Clang's raw token dump. Changing the UTF-8 kind or suppressing string kinds makes this test fail.

The replay captures real chunk classifications and reuses the identical source vectors and token masks in all implementations. Its checks compare the kind bytes and both independently sized start and end streams. Measurements ran on CPU 2 of the locked Ryzen 7 9700X. Each cell uses the median of nine alternating measurements per seed, followed by the median of the three candidate/parent ratios. Each entry gives the number of cells at least as fast as the parent and the median ratio. Only cells reached on all three seeds enter this table. The archive includes every seed's reached cells.

| Implementation | All nonempty captured inputs | Inputs with a captured prefix or unknown lane |
| --- | ---: | ---: |
| Mask comparisons | 799/859, 0.671× | 501/501, 0.356× |
| Byte lookup | 840/859, 0.627× | 501/501, 0.328× |
| Quote offset | 840/859, 0.636× | 501/501, 0.334× |

| Source shape | Complete tokenizer | All captured chunks | Affected chunks only |
| --- | ---: | ---: | ---: |
| Spaces | 68/90, 0.999× | 89/89, 0.906× | — |
| Ordinary C tokens | 79/90, 0.997× | 89/89, 0.949× | — |
| Wide strings | 89/90, 0.963× | 89/89, 0.148× | 88/88, 0.148× |
| Eight literal kinds | 89/90, 0.964× | 89/89, 0.158× | 87/87, 0.155× |
| Sparse prefixes | 90/90, 0.996× | 89/89, 0.944× | 24/24, 0.630× |
| Unterminated literals | 90/90, 0.994× | 89/89, 0.671× | 89/89, 0.673× |
| Shifted prefixes | 89/90, 0.978× | 89/89, 0.270× | 74/74, 0.205× |
| Similar identifiers and dot-numbers | 73/90, 0.997× | 70/89, 0.957× | 4/4, 0.825× |
| Comment delimiters | 58/90, 0.998× | 58/58, 0.417× | 47/47, 0.416× |
| Mixed lines | 90/90, 0.966× | 89/89, 0.384× | 88/88, 0.384× |

The Release compiler passed the C, C++, raw-string and C99 raw-string lexer suites with 200,000 fuzz inputs on each of three seeds in each mode. The preprocessing oracle passed all 419 fixtures, 128 Clang fuzz comparisons and the 1/2/3/8-lane determinism suite.

## Production preprocessing and lexing

Five paired rounds of three processes per executable measured complete preprocessing in default, whole-file and 4 KiB modes. The outputs and diagnostics matched for every row shown. The final column separately compares three pairs of 21-pass complete tokenizer benchmarks on Lua's sources, the SQLite amalgamation or musl's public headers.

| Corpus | Default -E | Whole-file -E | 4 KiB -E | Complete lexer cycles/byte |
| --- | ---: | ---: | ---: | ---: |
| lua | +0.562% | +0.238% | +0.359% | -0.092% |
| sqlite | -0.204% | +0.107% | +0.070% | -0.213% |
| musl | -0.132% | -0.150% | -0.117% | +0.469% |

[Source changes, census, correctness controls, locked benchmark drivers and raw results](lexer-literal-kinds.tar.xz)

## Keeping the ordinary token write small

The inline combined mask tests for either prefixes or unknown lanes before calculating literal classes. The out-of-line candidate puts that same operation in a separate function, and the third candidate calculates a per-chunk literal mask. All three produced the same bytes on the protected tokenizer inputs and captured writes. Timing uses the same seeds, widths, rotations and reach criteria as above. Each cell gives the number of paired ratios at or below one and the median ratio.

| Implementation | Full tokenizer | All captured inputs | Affected chunks only |
| --- | ---: | ---: | ---: |
| Out-of-line literal helper | 768/900 · 0.995× | 807/859 · 0.871× | 451/501 · 0.481× |
| Inline combined literal mask | 572/900 · 0.996× | 859/859 · 0.679× | 501/501 · 0.357× |
| Separate chunk literal mask | 815/900 · 0.994× | 660/859 · 0.675× | 501/501 · 0.361× |

[Variants, complete-tokenizer and writer runs](literal-mask-guards.tar.xz)

## Complete compiler qualification for the writer guard

Each executable ran against the same uninstrumented parent on CPU 2 of the locked Ryzen 7 9700X. The preprocessing values are paired changes in user cycles across five rounds of three processes. The lexer value is the median change in cycles per byte over three pairs. All token streams, preprocessed output hashes and diagnostics matched. Both compilers passed twelve seeded lexer runs with 200,000 fuzz inputs per run, 419 preprocessing fixtures, the lane determinism comparison and 128 Clang fuzz checks.

| Implementation | Corpus | Default preprocessing | Whole file | 4 KiB window | Lexer |
| --- | --- | ---: | ---: | ---: | ---: |
| lookup | lua | +0.562% | +0.238% | +0.359% | -0.092% |
| lookup | sqlite | -0.204% | +0.107% | +0.070% | -0.213% |
| lookup | musl | -0.132% | -0.150% | -0.117% | +0.469% |
| guarded | lua | +0.725% | +0.501% | +0.538% | +0.554% |
| guarded | sqlite | +0.226% | +0.032% | +0.317% | +0.107% |
| guarded | musl | -0.435% | -0.026% | -0.388% | +0.237% |

[Commands, fixed-seed results, comparison hashes and timings](writer-compiler.tar.xz)

## Single-lookup literal kinds across complete tokenization and captured writes

Three candidate writers distinguish the eight prefixed character and string forms in one 64-byte lookup. The first uses the existing weighted byte-pair index and the third quote for UTF-8. The second uses the XOR of the leading bytes. The third also evaluates the weighted key in packets containing unknown characters. Each seed checked the full token count, kinds and byte extents against the scalar lexer on protected inputs, and compared the output of each implementation on captured packets.

Each cell gives the count of lengths and shapes meeting the indicated reference, followed by the median paired ratio. The counts use the common inputs across all three seeds. Every affected captured packet group beat the original writer. The complete vector-tokenizer call includes setup and scanning, which dominate on the short inputs. Its comparison with the full scalar tokenizer does not qualify the lexer for wholesale replacement.

| Lookup | Complete tokenizer vs. parent | Complete tokenizer vs. scalar | All captured writes vs. parent | Affected writes vs. parent |
| --- | ---: | ---: | ---: | ---: |
| Weighted byte-pair key | 755/900 (0.983×) | 122/900 (12.203×) | 835/859 (0.627×) | 501/501 (0.332×) |
| XOR key | 746/900 (0.981×) | 122/900 (12.153×) | 829/859 (0.651×) | 501/501 (0.324×) |
| Weighted key for every exceptional packet | 745/900 (0.984×) | 122/900 (12.175×) | 806/859 (0.605×) | 501/501 (0.321×) |

[Counter samples, output comparisons, tests and measurement scripts](single-lookup-literal-kinds.tar.xz)

## A shared token-kind table for long punctuators and literal prefixes

The vector writer uses the existing table for long punctuators to classify all eight prefixed string and character token kinds. A UTF-8 prefix uses its third byte to distinguish the two quotes. The baseline and candidate scanners record their own packet representations before replay, so each writer sees exactly the masks its scanner generates.

At each of three seeds, the four full vector builds made 3,600 token-stream comparisons with scalar across 900 guarded inputs in the default lexer mode. Across three seeds, every writer also reproduced the token kinds, starts and ends of its captured packets. Each table cell gives the count of common inputs at or below the reference, followed by the median of the paired ratios. All candidates improved every affected writer group. The complete tokenizers still exceeded the scalar reference for 780 of the 900 width and shape combinations.

| Candidate | Complete tokenizer vs. parent | Complete tokenizer vs. scalar | All captured writes vs. parent | Affected writes vs. parent |
| --- | ---: | ---: | ---: | ---: |
| Combined lookup | 739/900 (0.993×) | 120/900 (13.098×) | 855/859 (0.607×) | 501/501 (0.294×) |
| Guarded third-byte lookup | 704/900 (0.996×) | 120/900 (13.108×) | 853/859 (0.575×) | 501/501 (0.278×) |
| Combined lookup with character override | 551/900 (0.996×) | 120/900 (13.261×) | 853/859 (0.599×) | 501/501 (0.288×) |

[Counter samples, output comparisons, tests and measurement scripts](combined-punctuation-and-literal-table.tar.xz)

## Padding masks in whole tokenization

The three alternatives reuse the known newline properties of padding in the 512-byte tokenizer. A direct comparison checked 524,288 consumed property and operator masks, then compared every emitted kind and byte range on 3,686,400 token streams under 512 language flag masks and both protected source placements. The complete tokenizer was measured against scalar on ten source generators at 90 lengths through 65,536 bytes. Each cell is the median of three seeded ratios.

| Padding implementation | Cells meeting scalar | Median ratio | Largest ratio (bytes, generator) |
| --- | ---: | ---: | ---: |
| Original lookup | 121/900 | 12.27801 | 142.22783 (1, 0) |
| Classify padding in lookahead | 121/900 | 12.15812 | 141.21146 (1, 0) |
| Classify padding in current and following blocks | 165/900 | 4.02960 | 33.73670 (1, 0) |
| Clear missing columns in bulk | 170/900 | 3.66734 | 31.99045 (1, 0) |

[Counter samples, output comparisons, tests and measurement scripts](classifying-absent-lexer-lanes.tar.xz)
