# Line splices between C tokens

A counter on compiler revision `cc7d4ffb4` recorded calls to `refine_gap_is_splices` by caller, trigraph mode, result and gap length. It used an atomic increment in a shared mapping so that counts from all driver workers were included. For these six commands every call came from the vector token refiner. The table counts gaps that did or did not consist entirely of line splices.

| Input | Ordinary rejected | Ordinary accepted | Trigraphs rejected | Trigraphs accepted |
| --- | ---: | ---: | ---: | ---: |
| Lua 5.4.8 | 1 | 0 | 0 | 0 |
| SQLite amalgamation | 35 | 1 | 0 | 0 |
| musl C files | 0 | 0 | 4,124 | 0 |
| Spelling fixture | 0 | 240 | 0 | 0 |
| Fixture with trigraphs | 0 | 0 | 0 | 480 |
| Fixture with trigraphs and 64-byte windows | 0 | 0 | 0 | 480 |

SQLite accepted one two-byte splice. Most of the real calls came from musl's preprocessing jobs with trigraphs enabled, and every one of those gaps contained other input. The fixture covers ordinary backslashes, trigraphs, optional whitespace and both orders of the two-byte newline. Its accepted counts agreed between the ordinary and the 64-byte window configurations when both used trigraphs.

[Counter patch, invocations, generated input and raw count arrays](native-reach.tar.xz)

## Classifying the bytes in a splice gap

Each candidate agreed with an independent recognizer on 599,026 inputs. They include all strings of up to six bytes from a seven-byte alphabet, cuts inside newline pairs, randomized substitutions, trigraphs, and horizontal whitespace across vector boundaries. The native driver also compared both ends of a protected mapping. It measured 156 lengths from zero to 8,192 bytes and sixteen spellings at each length on the 9700X. Each timing cell used the median of three seed ratios, each based on seven randomized-order measurements.

| Method | Widths and spellings meeting baseline | Median ratio | Slowest ratio |
| --- | ---: | ---: | ---: |
| Horizontal runs | 2,002/2,496 | 0.2849 | 8.7229 |
| Adjacent-byte masks | 2,418/2,496 | 0.1696 | 2.1688 |
| Shuffled byte classes | 2,417/2,496 | 0.1520 | 1.9417 |
| Permitted byte pairs | 2,420/2,496 | 0.1226 | 1.5996 |
| Classify the opening boundary | 2,395/2,496 | 0.1338 | 1.4775 |
| Classify both boundaries | 2,422/2,496 | 0.1380 | 1.5184 |

The passing count includes ties. Each candidate still had individual losses. The six implementations and the unchanged baseline are retained in the measurement archive.

[All native timings, implementations, guard-page driver and independent recognizer](gap-kernel-comparisons.tar.xz)

## Bounded packets and overlapping windows

Two scanners recognize splice markers, horizontal whitespace and newline pairs with AVX-512 masks. One validates a short splice with a single packet and uses the earlier boundary scanner beyond 64 bytes. The other uses two bytes of overlap on either side of the interior of each packet and handles all lengths. Both were also measured with a fast acceptance check for horizontal whitespace.

Each of the four candidates agreed with the independent recognizer on 599,026 inputs. The locked 9700X driver compared each candidate at both protected source ends and timed 156 lengths times 16 spelling families in three seeds. A cell uses the median of three ratios relative to the original scanner in the same run. Family numbers correspond to the generator in the attached driver.

| Scanner | Cells at or below original | Median ratio | Largest ratio (bytes, family) |
| --- | ---: | ---: | ---: |
| Single packet then boundary scanner | 2,455/2,496 | 0.1385 | 1.8311 (4, 11) |
| Single packet with horizontal shortcut | 2,452/2,496 | 0.1388 | 1.7755 (4, 13) |
| Overlapping windows | 2,425/2,496 | 0.1646 | 2.2261 (4, 11) |
| Overlapping windows with horizontal shortcut | 2,425/2,496 | 0.1713 | 2.2249 (4, 11) |

[Counter samples, output comparisons, tests and measurement scripts](bounded-and-overlapping-splices.tar.xz)

## Checking the opening marker before the gap packet

Both implementations recognize the opening marker and the physical spelling of the final newline before loading horizontal whitespace in AVX-512 packets. The second also consumes the first whitespace byte directly. A gap with an interior newline returns to the overlapping-window grammar. Each agreed with 599,026 independent recognizer results. The table includes 156 sizes through 8,192 bytes and 16 spellings under both source guards. Each cell is the median of three ratios of seven-sample medians.

The frequent early rejections were more expensive for both implementations. With this test binary, the optimizer outlined the common body of the two variants and gave each entry point an extra tail jump. The next comparison builds each candidate as an independent entry point.

| Scanner | Cells at or below original | Median ratio | Largest ratio (bytes, family) |
| --- | ---: | ---: | ---: |
| Recognize the opening marker | 1,808/2,496 | 0.1646 | 2.2957 (8, 13) |
| Also consume a leading horizontal byte | 1,804/2,496 | 0.1703 | 2.3301 (8, 13) |

[Counter samples, output comparisons, tests and measurement scripts](opening-marker-splices.tar.xz)

## Independently compiled splice recognizers

The two scanners have independent compiled entry points. Both reproduced 599,026 results from the reference recognizer. The 9700X measured each scanner on 156 widths and 16 spelling families in three rounds. The remaining worst cases contain trigraphs in four- and eight-byte gaps.

| Implementation | Cells meeting the original | Median ratio | Largest ratio (bytes, generator) |
| --- | ---: | ---: | ---: |
| Independent packet scanner | 2,390/2,496 | 0.12922 | 1.67193 (4, 13) |
| Independent atom scanner | 2,244/2,496 | 0.14299 | 1.47402 (8, 13) |

[Counter samples, output comparisons, tests and measurement scripts](independent-splice-scanners.tar.xz)

## Horizontal interiors and consecutive splice fields

The two implementations classify whitespace inside a complete backslash or trigraph splice. The second also validates consecutive two- or four-byte splice fields in a packet. Both matched the independent oracle on 599,026 inputs. The locked 9700X sweep covered 156 byte widths, sixteen spellings and three seeds, including protected source boundaries. Short malformed splices and short trigraph sequences still miss parity.

| Implementation | Cases at parity | Median ratio | Largest ratio |
| --- | ---: | ---: | ---: |
| Horizontal interior | 2194/2496 | 0.13423 | 1.62918 |
| Consecutive marker fields | 2247/2496 | 0.13561 | 1.63658 |

[Counter samples, output comparisons, tests and measurement scripts](interior-and-marker-fields.tar.xz)
