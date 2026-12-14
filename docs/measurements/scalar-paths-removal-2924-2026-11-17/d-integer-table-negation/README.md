# Negated integer literals in initializer tables

The old batch reader decoded up to sixteen small magnitudes together, then sent each negated value through ordinary integer-literal parsing and unary negation. On the production Tier 1 debug build the instrumented reader encountered the following number of eligible negated literals.

| Corpus | Integer table lanes | Eligible negated lanes |
| --- | ---: | ---: |
| fixture | 23,556 | 13,987 |
| lua | 513 | 0 |
| sqlite | 9,790 | 439 |
| musl | 31,188 | 1 |

The candidate reads the sign with the spelling and applies signed negation, range checks and sign extension in vectors. Other spellings retain the original literal reader. The comparison executes both batch functions with the same checker state, checks the result, all written bytes, surrounding canaries, and scratch marks, and requires rejected batches to leave the destination intact. Each cell sums the median of five paired core-cycle samples for each batch in the full input, after warmup, with 31 calls per side. The 41 sizes for each family include every tail from 128 to 159, and neighbors of 256, 512 and 1,024.

| Input family | No slower than the old batch | Median ratio | Maximum ratio |
| --- | ---: | ---: | ---: |
| char | 41/41 | 0.225 | 0.238 |
| charbad | 40/41 | 0.421 | 1.015 |
| long | 41/41 | 0.789 | 0.858 |
| ordinary | 41/41 | 0.902 | 0.926 |
| short | 41/41 | 0.201 | 0.216 |
| uchar | 41/41 | 0.354 | 0.368 |
| unsignedbad | 41/41 | 0.735 | 0.766 |

Of the 287 populated Tier 1 debug comparisons, 286 won. The signed-char out-of-range input with 131 elements used 1.5% more cycles. Across 539 input files in each of two compilation modes, the original and candidate objects and both compiler streams matched. All 1,078 initialized globals also matched Clang byte for byte, including zero-filled objects. The complete checker passed 838,461 checks.

All 2,742 ordinary debug objects and both compiler streams matched. Five paired rounds of three complete compiles measured these changes in user cycles.

| Tier | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| tier0 | +0.181% | -0.208% | +0.261% |
| tier1 | -0.117% | -0.147% | -0.008% |

[Raw native counters, source census, compiler manifests, test inputs and implementations](signed-table-values.tar.xz)

## Reusing spelling buffers across numeric conversions

The first version writes byte, word and dword results directly to the destination. Its first process run met all 287 sizes. Across three independent processes the median ratio exceeded one at `charbad-131` by 0.020%. The follow-up gives each lane eight bytes for spelling transformations and obtains larger buffers from the existing scratch arena. Every lane retains its spelling until the batch has finished validating.

Both versions matched the original compiler's objects and both output streams across 539 generated sources in each of three runs. The initialized global values also matched Clang. The instrumented batch verified its success flag, destination bytes and canaries and its exact scratch mark on every paired invocation. The production builds passed all 838,461 checker checks on the locked 9700X.

| Family | Direct stores at parity | Per-lane buffers at parity | Buffers median cycle ratio | Buffers slowest cycle ratio |
| --- | ---: | ---: | ---: | ---: |
| char | 41/41 | 41/41 | 0.187 | 0.196 |
| charbad | 40/41 | 41/41 | 0.348 | 0.822 |
| long | 41/41 | 41/41 | 0.772 | 0.789 |
| ordinary | 41/41 | 41/41 | 0.745 | 0.754 |
| short | 41/41 | 41/41 | 0.163 | 0.171 |
| uchar | 41/41 | 41/41 | 0.290 | 0.301 |
| unsignedbad | 41/41 | 41/41 | 0.624 | 0.648 |

A per-size ratio uses the median of three independent compiler runs. Each run sums five-pair median core-cycle measurements over the batches in one source file. Every measurement repeats the individual batch 31 times on both implementations. The individual process results were as follows.

| Variant | Run | Comparisons at parity | Maximum cycle ratio |
| --- | ---: | ---: | ---: |
| Direct stores | 1 | 287/287 | 0.993 |
| Direct stores | 2 | 285/287 | 1.011 |
| Direct stores | 3 | 286/287 | 1.000 |
| Per-lane buffers | 1 | 287/287 | 0.876 |
| Per-lane buffers | 2 | 287/287 | 0.856 |
| Per-lane buffers | 3 | 287/287 | 0.830 |

[All three rounds of per-size counters, conversion checks, executable sources and Clang comparisons](signed-table-packed-and-stack-spellings.tar.xz)

## Complete compiler processes with per-lane spelling buffers

Each version reproduced 2,742 debug objects and both compiler streams at the two optimization tiers. The complete PR build passed 838,461 checker assertions with Clang 23.1.4 and its resource headers. Its regression fixture also exercises independent line-spliced spellings in the same batch and an integer spelling larger than the local buffer. These changes in user cycles use five paired rounds of three compiler processes.

### Direct narrowing stores

| Tier | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| tier0 | -0.004% | -0.497% | -0.129% |
| tier1 | +0.080% | -0.084% | +0.030% |

### Direct stores and per-lane spelling buffers

| Tier | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| tier0 | +0.099% | -0.093% | -0.229% |
| tier1 | +0.026% | -0.020% | -0.103% |

[Counter samples, output comparisons, tests and measurement scripts](ordinary-compiles-with-spelling-buffers.tar.xz)

## Decoding full-width integer spellings in table batches

The table producer reads digits and separators in 64-byte packets. It discards leading zeroes, combines digit pairs and groups of four in SIMD, and checks the remaining accumulation for unsigned overflow. The destination range is checked after unary negation in the literal's source type. This replaces calls to the scalar integer literal reader and scalar unary checker for the remaining table spellings. The earlier census observed 1,881 of these spellings in SQLite and 14,404 in musl.

Each of three independent runs compared 908 generated C sources against the original compiler's debug objects and both streams and compared the initialized data with Clang. Across both suites 656 sizes had a measurable batch. The five-pair median core cycles per batch are summed per file, and the table gives the median of three process ratios. All 656 medians met parity. The worst original-suite ratio was 0.80943 and the worst extended-suite ratio was 0.99841.

| Suite | Family | Sizes at or below scalar | Median ratio | Slowest ratio |
| --- | --- | ---: | ---: | ---: |
| Original | char | 41/41 | 0.1930 | 0.2009 |
| Original | charbad | 41/41 | 0.3487 | 0.8094 |
| Original | long | 41/41 | 0.5415 | 0.5690 |
| Original | ordinary | 41/41 | 0.7597 | 0.7659 |
| Original | short | 41/41 | 0.1695 | 0.1739 |
| Original | uchar | 41/41 | 0.3027 | 0.3145 |
| Original | unsignedbad | 41/41 | 0.6196 | 0.6529 |
| Extended | binary | 41/41 | 0.3850 | 0.3937 |
| Extended | decimal | 41/41 | 0.8300 | 0.8448 |
| Extended | hex | 41/41 | 0.8745 | 0.8836 |
| Extended | leading | 41/41 | 0.1217 | 0.1247 |
| Extended | narrow | 41/41 | 0.6701 | 0.9317 |
| Extended | octal | 41/41 | 0.5380 | 0.5617 |
| Extended | separator | 41/41 | 0.6507 | 0.6688 |
| Extended | suffix | 41/41 | 0.6129 | 0.6531 |
| Extended | wrap | 41/41 | 0.6654 | 0.9984 |

| Suite | Run | Sizes at or below scalar | Slowest ratio |
| --- | ---: | ---: | ---: |
| Original | 1 | 287/287 | 0.80943 |
| Original | 2 | 287/287 | 0.81270 |
| Original | 3 | 287/287 | 0.82507 |
| Extended | 1 | 368/369 | 1.03015 |
| Extended | 2 | 368/369 | 1.07301 |
| Extended | 3 | 369/369 | 0.99841 |

An independent integer oracle checked 138,125 spellings at both signs and signednesses across four destination widths, for 2,210,000 comparisons. The permanent guard-page fixture exercises 150 spellings and combinations, including separator carry, mixed-case suffixes, signed minima, unsigned wrap and multiplication overflow. Five independent mutations each failed this fixture. The native production comparison passed 838,461 checker assertions. The PR executable with the added fixture passed 838,611 assertions.

[Raw counter samples, object and Clang checks, census, generators and mutation harness](full-width-integer-spellings.tar.xz)

## Keeping significant digits in a SIMD register

The decoder at `b0cb699e4` retains up to 64 significant digits in a SIMD register. It reduces them into groups of eight digits, checks the upper prefix for multiplication and addition overflow, and avoids a memory round trip for spellings of up to 16 significant digits. The destination range is checked after unary negation in the literal's source type. This replaces calls to the scalar integer literal reader and scalar unary checker for the remaining table spellings. The earlier census observed 1,881 of these spellings in SQLite and 14,404 in musl.

Each of three independent runs compared 908 generated C sources against the original compiler's debug objects and both streams and compared the initialized data with Clang. Across both suites 656 sizes had a measurable batch. The five-pair median core cycles per batch are summed per file, and the table gives the median of three process ratios. All 656 medians met parity. The worst original-suite ratio was 0.81029 and the worst extended-suite ratio was 0.91506.

| Suite | Family | Sizes at or below scalar | Median ratio | Slowest ratio |
| --- | --- | ---: | ---: | ---: |
| Original | char | 41/41 | 0.1954 | 0.2036 |
| Original | charbad | 41/41 | 0.3529 | 0.8103 |
| Original | long | 41/41 | 0.5515 | 0.5664 |
| Original | ordinary | 41/41 | 0.7592 | 0.7676 |
| Original | short | 41/41 | 0.1702 | 0.1751 |
| Original | uchar | 41/41 | 0.3036 | 0.3126 |
| Original | unsignedbad | 41/41 | 0.6305 | 0.6468 |
| Extended | binary | 41/41 | 0.2998 | 0.3053 |
| Extended | decimal | 41/41 | 0.6949 | 0.7071 |
| Extended | hex | 41/41 | 0.7195 | 0.7306 |
| Extended | leading | 41/41 | 0.1112 | 0.1126 |
| Extended | narrow | 41/41 | 0.6701 | 0.8990 |
| Extended | octal | 41/41 | 0.5159 | 0.5245 |
| Extended | separator | 41/41 | 0.5564 | 0.5634 |
| Extended | suffix | 41/41 | 0.6162 | 0.6371 |
| Extended | wrap | 41/41 | 0.6495 | 0.9151 |

| Suite | Run | Sizes at or below scalar | Slowest ratio |
| --- | ---: | ---: | ---: |
| Original | 1 | 287/287 | 0.80938 |
| Original | 2 | 287/287 | 0.87762 |
| Original | 3 | 287/287 | 0.83153 |
| Extended | 1 | 369/369 | 0.91637 |
| Extended | 2 | 369/369 | 0.93564 |
| Extended | 3 | 369/369 | 0.94005 |

An independent integer oracle checked 138,125 spellings at both signs and signednesses across four destination widths, for 2,210,000 comparisons. The permanent guard-page fixture exercises 150 spellings and combinations, including separator carry, mixed-case suffixes, signed minima, unsigned wrap and multiplication overflow. Five independent mutations each failed this fixture. The native production comparison passed 838,461 checker assertions. The PR executable with the added fixture passed 838,611 assertions.

[Raw counter samples, object and Clang checks, census, generators and mutation harness](register-integer-spellings.tar.xz)

## Whole compiler with packet-decoded integer spellings

This variant accumulates significant digits in a local byte array and folds groups of four before the scalar overflow check. All 2,742 debug objects, diagnostics and standard output matched the reference over both configurations. Each entry gives the change in user cycles on the locked Ryzen 9700X. Each of five paired rounds compared the median of three fresh compiler processes.

| Configuration | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| tier0 | +0.238% | -0.410% | +0.410% |
| tier1 | -0.038% | +0.074% | +0.293% |

[Counter samples, output comparisons, tests and measurement scripts](whole-compiler-radixtables.tar.xz)

## Whole compiler with significant digits in registers

Compiler revision `b0cb699e4`. This is the integer-table decoder that accumulates the significant digits in SIMD registers. All 2,742 debug objects, diagnostics and standard output matched the reference over both configurations. Each entry gives the change in user cycles on the locked Ryzen 9700X. Each of five paired rounds compared the median of three fresh compiler processes.

| Configuration | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| tier0 | -0.074% | -0.254% | -0.094% |
| tier1 | -0.081% | +0.049% | -0.023% |

[Counter samples, output comparisons, tests and measurement scripts](whole-compiler-registertables.tar.xz)

## Reading integer table spellings from a verified source span

The checker finds the clean source span once for each integer array or record table. A numeric token can use its original bytes when both endpoints lie in that span. Synthetic integers and tokens with transformed spellings go through the existing preprocessor spelling routine. No new scratch storage is needed.

On the locked 9700X, every one of 656 measured sizes used fewer core cycles per batch than the original decoder in **each** of three runs. The worst three-run median ratio was 0.41030 across the original families and 0.52845 across the full-width literal families. Each run verified both compiler streams and the original debug object on 908 generated sources. Their initialized data matched Clang. These batch ratios exclude the once-per-table span check. Separate complete compiler runs include this work.

| Suite | Family | Sizes at or below reference | Median ratio | Slowest ratio |
| --- | --- | ---: | ---: | ---: |
| Original | char | 41/41 | 0.0728 | 0.0762 |
| Original | charbad | 41/41 | 0.1364 | 0.3218 |
| Original | long | 41/41 | 0.4003 | 0.4103 |
| Original | ordinary | 41/41 | 0.2932 | 0.3004 |
| Original | short | 41/41 | 0.0687 | 0.0723 |
| Original | uchar | 41/41 | 0.1175 | 0.1224 |
| Original | unsignedbad | 41/41 | 0.2275 | 0.2367 |
| Extended | binary | 41/41 | 0.2190 | 0.2223 |
| Extended | decimal | 41/41 | 0.4916 | 0.4960 |
| Extended | hex | 41/41 | 0.5227 | 0.5285 |
| Extended | leading | 41/41 | 0.0817 | 0.0832 |
| Extended | narrow | 41/41 | 0.3622 | 0.3885 |
| Extended | octal | 41/41 | 0.3919 | 0.3982 |
| Extended | separator | 41/41 | 0.3951 | 0.4049 |
| Extended | suffix | 41/41 | 0.4865 | 0.4994 |
| Extended | wrap | 41/41 | 0.3223 | 0.3498 |

Another 180 C17 and GNU23 compilations cover token pasting, macro-definition locations, synthetic integers, reverse source order, concatenated tokens, included files, splices, trigraphs and invalid constants. All three Buster binaries agreed on status, diagnostics, standard output and debug objects. All 130 accepted initializers matched Clang's symbol bytes and both compilers rejected the same 50 cases. The submitted Release compiler passed 838,603 checker assertions, including compact versus ordinary checking of a source with both original and preprocessed spellings.

[Counter samples, output comparisons, tests and measurement scripts](integer-table-source-spans.tar.xz)

## Whole-compiler controls for the table reader

The earlier five-round comparison found increased Tier 1 user cycles on SQLite for the register-input table reader at `b0cb699e4`. The later source-span revision has a separate executable and separate measurements. In eight further locked rounds, four labels rotated the two executables through different launch orders. Each label contributed the median of four complete compiler processes. The paired ratio uses the sum of the two candidate medians divided by the sum of the two original medians. The two same-executable columns quantify repeatability.

| Input | Earlier comparison | Four-label comparison | Rounds meeting baseline | Original label 2 vs. 1 | Candidate label 2 vs. 1 |
| --- | ---: | ---: | ---: | ---: | ---: |
| sqlite | +0.049% | +0.045% | 1/8 | -0.019% | +0.004% |

[Counter samples, output comparisons, tests and measurement scripts](register-whole-controls.tar.xz)

## Bounded word loads for short integer spellings

Three bounded loads were substituted for the variable-size copy of integer token spellings of at most four bytes. The fixed-word variant loads four bytes when the verified span has room. The overlapping variant shifts a word loaded inside the end of the verified span. The masked load reads only the bytes belonging to the current token and supplies zeroes in the other lanes.

The results compare each reader with the public verified-span implementation at `99e159027`. The locked Ryzen 7 9700X ran five timed samples of 31 batch evaluations per reader in rotating order, in each of three full runs. Each per-file cell first sums the median batch cycles on each side and then takes the median of the three paired ratios. The original 539-file group reached the packet decoder in 287 cases. All 369 extended radix files reached it.

| Reader | Input group | At or below published reader | Median ratio | Largest ratio |
| --- | --- | ---: | ---: | ---: |
| Fixed word | table | 287/287 | 0.8001 | 0.9692 |
| Final overlapping word | table | 287/287 | 0.8883 | 0.9916 |
| Masked load | table | 287/287 | 0.8405 | 0.9705 |
| Fixed word | extra | 124/369 | 1.0089 | 1.0506 |
| Final overlapping word | extra | 20/369 | 1.0283 | 1.1225 |
| Masked load | extra | 366/369 | 0.9909 | 1.0029 |

All four readers agreed on the values, acceptance and destination guard bytes for every batch. The 908 complete objects and compiler streams matched the reference, and Clang independently reproduced the target symbol's bytes in all 908. A separate check of the production source compared 2,125,000 lane cases per reader, or 8,500,000 comparisons in total at both guard pages and near the unsigned token span limit. The short-word reader timings exclude the once-per-array span validation and the rest of the compiler.

[Counter samples, output comparisons, tests and measurement scripts](bounded-token-words.tar.xz)

## Masked short spellings against the original integer reader

The masked reader copies one to four bytes of a short integer spelling with a masked byte load. It runs inside the verified-span implementation at `99e159027`. This experiment times the actual batch reader against the original decoder. Each file aggregates its batch medians on each side. A cell reports the median of its three paired file ratios. As in the preceding batch tests, the once-per-array span check is outside the timed interval.

| Input group | At or below original in rounds 1, 2 and 3 | Cells at or below original | Median ratio | Largest ratio |
| --- | --- | ---: | ---: | ---: |
| table | 287/287 · 287/287 · 287/287 | 287/287 | 0.11887 | 0.36192 |
| extra | 369/369 · 369/369 · 369/369 | 369/369 | 0.35420 | 0.54535 |

All 908 objects, diagnostics and compiler outputs matched the original compiler in each round. Clang independently matched their initialized symbol bytes. All 180 macro, splice and synthetic-input outcomes agreed in two dialects. All 130 accepted cases also matched Clang's target bytes. The uninstrumented Release build passed all 838,603 checker checks.

[Counter samples, output comparisons, tests and measurement scripts](masked-reader-vs-original.tar.xz)

## Whole compiler with the masked integer spelling reader

The masked byte reader at `f33e5644f` reproduced 2,742 debug objects and both streams across six configurations. The changes in user cycles below come from the median of five paired rounds with three fresh compiler processes per executable and round. The fixture benchmark and the Clang comparisons are reported in the preceding section.

| Tier | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| tier0 | -0.493% | -0.318% | -0.577% |
| tier1 | -0.852% | -1.425% | -1.320% |

[Counter samples, output comparisons, tests and measurement scripts](masked-reader-projects.tar.xz)
