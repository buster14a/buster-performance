# Grouped function declarators in the vector parser

The parent is buster14a/buster@cc7d4ffb449c1f57d8d867c2ad2bf6dc6bfebc7f. The K6 body check reads declarations backwards in blocks of sixteen. A declarator containing one ordinary name in parentheses immediately followed by the function’s parameter list can take the vector path. The scan continues to the preceding declaration boundary to check for a comma, typedef or another group. More complicated declarators can still reach the fallback.

## Aligned parser inputs

All 557 parser snippets ran at each of 64 preceding token alignments in the parent and candidate. For all 35,648 parses, the token counts, errors, diagnostics with their recovery fields, and all available tree and traversal columns for accepted inputs had matching byte representations. Only snippet 259 changed its route. It defines `int (q)(int x)` and `int *(r)(void)`. Across the alignments the candidate removed 128 fallback items and 1,664 reparsed tokens. The sole change in the parser suite’s frozen digests is the alignments row, which also includes the K6 flags and fallback counts. The full locked 9700X parser suite passed, including all 557 Clang syntax cases, the manually checked trees, and the tiled and borrowed-scratch checks.

The standalone Release-optimized native probes also compared nine parser issue fixtures. Their serialized trees and diagnostics matched. A further 768 generated declarations varied grouping, pointer and array forms, parameters, malformed bodies and declarations.

| Fixture | Tokens | Parent fallback items | Candidate fallback items | Parent fallback tokens | Candidate fallback tokens |
| --- | ---: | ---: | ---: | ---: | ---: |
| alignas | 11 | 1 | 1 | 7 | 7 |
| asm | 27 | 2 | 2 | 27 | 27 |
| availability | 19 | 1 | 1 | 19 | 19 |
| c23 | 18 | 1 | 1 | 8 | 8 |
| generic | 22 | 1 | 1 | 22 | 22 |
| group | 12 | 1 | 0 | 12 | 0 |
| knr | 20 | 2 | 2 | 17 | 17 |
| localtypedef | 19 | 0 | 0 | 0 | 0 |
| restrict | 31 | 2 | 2 | 31 | 31 |

[Candidate, fixture sources, per-snippet hashes, Clang suite and native logs](grouped-oracles.tar.xz)

## Fallback declarations on compiler sources

The parent compiler parsed each preprocessed translation unit on the locked 9700X. The probe recorded every flagged token in the ordinary item path and compared the vector roles, depths and parents with the columns after scalar repair. The tree comparison excludes whole-unit kernel failures. A matching tree alone does not establish that a fallback can be removed, since parsing also checks diagnostics and type-name visibility.

| Corpus | Files | Tokens | Files reparsed | Items reparsed | Tokens reparsed | Items with changed tree columns | Items with identical columns | Whole units | Files with errors | Items with a flagged asm keyword |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| lua | 34 | 571,903 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| sqlite | 1 | 716,136 | 1 | 6 | 8,391 | 5 | 1 | 0 | 0 | 0 |
| musl | 1,336 | 5,039,561 | 553 | 7,570 | 398,386 | 0 | 7,570 | 0 | 0 | 6,982 |

| Flagged input kind | Kind index | Occurrences |
| --- | ---: | ---: |
| STRING | 5 | 45,753 |
| R_PAREN | 9 | 31,952 |
| L_PAREN | 8 | 31,945 |
| COLON | 47 | 20,191 |
| COMMA | 51 | 19,760 |
| ASM | 61 | 6,982 |
| QUALIFIER | 55 | 6,236 |
| NUMBER | 3 | 597 |
| STORAGE | 58 | 587 |
| L_BRACE | 10 | 12 |
| GENERIC | 66 | 5 |
| QUESTION | 46 | 5 |
| TYPE | 52 | 5 |
| STAR | 17 | 5 |
| DEFAULT | 75 | 5 |
| IDENTIFIER | 2 | 5 |
| R_SQUARE | 7 | 5 |

[Source inputs, native commands and per-token and declaration records](source-census.tar.xz)

## File-scope and block assembly statements

The candidate recognizes file-scope assembly with string templates and block assembly statements whose operands and clobbers fit one 64-token window. It checks the statement boundary, modifier, parenthesis, strings, up to three operand sections and the terminator. An unresolved flag elsewhere in a declaration still sends that declaration to the repair parser.

Four builds parsed every translation unit in the pinned Lua, SQLite and musl inputs using the same headers and predefines. The probes serialized all returned tree columns and diagnostics. Their SHA-256 hashes matched in each workload. The table counts top-level reparses and their tokens. The assembly operand checks removed 6,791 reparses in musl beyond the grouped-declarator change.

| Corpus | Files | Input tokens | Parent items | Grouped names | File-scope asm | With block asm | Parent tokens reparsed | Final tokens reparsed |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| lua | 34 | 571,903 | 0 | 0 | 0 | 0 | 0 | 0 |
| sqlite | 1 | 716,136 | 6 | 6 | 6 | 6 | 8,391 | 8,391 |
| musl | 1,336 | 5,039,561 | 7,570 | 7,561 | 7,561 | 770 | 398,386 | 35,230 |

The block candidate also matched the grouped-name revision on all 557 snippets at 64 token alignments, including their route counters. Separate differential cases covered 1,440 file-scope inputs and 6,076 block inputs in each of six C and GNU dialects. All serialized results matched their respective controls. Six faults in syntax validation changed a tree or diagnostic. Disabling either recognition path changed the positive fixtures' reparse counts. Both candidates passed the complete Clang-backed parser suite on the Ryzen 7 9700X.

These are coverage and correctness measurements. The native per-size and whole-compile measurements run separately.

[Production patch, probe and fixture generators, corpus hashes, per-file counters, fault results and native parser logs](assembly-statements.tar.xz)

## Static parameter bounds and pointer casts in asm operands

The parent flagged the initial `static` and first constant in named array parameters such as `char buf[static 15 + 3 * sizeof(int)]`. The candidate verifies the parameter and its brackets, then checks every token in the constant expression using packet masks. Only those first two flags are covered by that check. An independent change handles memory operands such as `"m"(*(void *volatile *)p)`. After validating the pointer type, the parser compresses the remaining token kinds into the same operand checker used for plain dereferences.

| Corpus | Files | Parent reparses | Plain asm | With array bounds | With pointer casts | Parent tokens reparsed | Final tokens reparsed |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| lua | 34 | 0 | 0 | 0 | 0 | 0 | 0 |
| sqlite | 1 | 6 | 6 | 6 | 6 | 8,391 | 8,391 |
| musl | 1,336 | 7,570 | 770 | 198 | 7 | 398,386 | 4,294 |

The candidate matched every returned tree, traversal column and diagnostic in the three corpora. Seven musl declarations in seven files still reached the repair parser. SQLite retained its six reparses. The two changes also preserved the results and route counts of all 35,648 aligned parser snippets.

The bounds tests covered 5,705 sources and the asm operand tests covered 10,885 sources, each in six dialects. The parent and candidate produced byte-identical serialized results. The 9700X parser suite passed with Clang, including eleven fixed trees. Eight mutations to the bound checks, pointer grammar, unresolved-flag handling or positive coverage changed the expected results. Four changed a tree or diagnostic and the other four changed route counts.

[Compiler patch, positive and negative cases, source generators, per-file counters and result hashes](bounds-and-casts.tar.xz)

## End-to-end compilation with grouped function names

Each cell compares five paired rounds of three ordinary compiler processes on the locked 9700X. The table gives the median change in user cycles for a single-lane debug build relative to the parent. All 2,742 objects, standard output and diagnostics matched.

| Corpus | Tier 0 | Tier 1 |
| --- | ---: | ---: |
| lua | +0.171% | +0.332% |
| sqlite | +0.075% | +0.232% |
| musl | -0.081% | +0.034% |

[Native compiler runs, input commands and object manifests](compile-grouped.tar.xz)

## Generic selections, qualified parameters and grouped function definitions

The vector parser validates qualifier-only parameter arrays, addressed pointer compound literals and grouped function definitions. The secondary operator pass pairs a generic association’s colon at its own nesting level and retains nested conditional-expression pairs. The bounded selection check recognizes the type or default at each association, checks the raw closing punctuation, and verifies operand adjacency and the final operand. Other forms still reach the existing parser. Two new diagnostics freeze the closing punctuation for inline assembly, and two more cover malformed generic selections.

| Corpus | Translation units | Tokens | Original declaration reparses | Static bounds and asm casts | Qualified parameters and pointer forms | With generic selections |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| lua | 34 | 571,903 | 0 | 0 | 0 | 0 |
| sqlite | 1 | 716,136 | 6 | 6 | 5 | 0 |
| musl | 1,336 | 5,039,561 | 7,570 | 7 | 0 | 0 |

No declaration or whole unit reached the scalar parser in these three corpora. Each corpus retained the original serialized tree and diagnostics. The five SQLite function bodies that previously needed reparsing have three corrected roles and seven corrected parent links each. Other real sources and error-recovery views may still use the fallback.

The 9700X Clang-backed suite passed 561 snippets, sixteen fixed trees, 35,904 aligned inputs, generated streams, deep nesting and the driver checks. The old and new parsers gave byte-identical results on the original 557 snippets at all 64 alignments. The four new negative snippets were checked at all alignments against the parent before recording the revised alignment digest. The other frozen batches retained their digests.

The qualifier, compound literal and function-pointer matrix covered 32,055 sources per dialect across six dialects. The generic selection matrix covered 28,870 per dialect across eight dialects. All 2,736 delimiter mutations retained their trees and diagnostics. A separate matrix included 14,742 cases per dialect at packet boundaries and in surrounding declaration and expression contexts, comparing preprocessing status and diagnostics as well as parser outputs. Ten deliberate faults changed trees, diagnostics or fallback counts.

[Compiler patches, source generators, per-file counters and digests, fault results and native suite logs](generic-selections-and-delimiters.tar.xz)

## Parser cycles for each declaration and expression size

The parent (`cc7d4ffb4`) and parser draft (`f6af8f9cf`) compiled with the same Zen 5 release options. The driver preprocesses all 108 inputs, then calls the production vector parser benchmark separately for each file, keeping its timing region and hardware counters intact. Each input contains 32 declarations. Size counts array parameters, pointer expressions, generic associations or terms according to the workload. The ratios divide the candidate by its paired parent, taking the median of three rounds and 21 parsing samples per input in each round. Lower is faster. The candidate matched or improved 108 of 108 sizes in core cycles per token.

| Family | Size | Tokens | Core cycles/token ratio | Instructions/token ratio |
| --- | ---: | ---: | ---: | ---: |
| associations | 0 | 576 | 0.2737 | 0.1671 |
| associations | 1 | 768 | 0.9716 | 1.0043 |
| associations | 2 | 960 | 0.9866 | 1.0045 |
| associations | 3 | 1152 | 0.9863 | 1.0045 |
| associations | 4 | 1344 | 0.9813 | 1.0046 |
| associations | 7 | 1920 | 0.9908 | 1.0047 |
| associations | 8 | 2112 | 0.9976 | 1.0048 |
| associations | 9 | 2304 | 0.9974 | 1.0048 |
| associations | 15 | 3456 | 0.9915 | 1.0031 |
| associations | 16 | 3648 | 0.9903 | 1.0032 |
| associations | 17 | 3840 | 0.9861 | 1.0033 |
| associations | 31 | 6528 | 0.9900 | 1.0040 |
| associations | 32 | 6720 | 0.9967 | 1.0040 |
| associations | 33 | 6912 | 0.9894 | 1.0040 |
| associations | 63 | 12672 | 0.9887 | 1.0045 |
| associations | 64 | 12864 | 0.9922 | 1.0045 |
| associations | 65 | 13056 | 0.9911 | 1.0045 |
| associations | 127 | 24960 | 0.9903 | 1.0047 |
| selection | 0 | 704 | 0.2831 | 0.1694 |
| selection | 1 | 768 | 0.2829 | 0.1687 |
| selection | 2 | 832 | 0.2895 | 0.1697 |
| selection | 3 | 896 | 0.2911 | 0.1697 |
| selection | 4 | 960 | 0.2894 | 0.1699 |
| selection | 7 | 1152 | 0.2959 | 0.1701 |
| selection | 8 | 1216 | 0.2965 | 0.1703 |
| selection | 9 | 1280 | 0.2961 | 0.1697 |
| selection | 15 | 1664 | 0.3078 | 0.1706 |
| selection | 16 | 1728 | 0.3071 | 0.1707 |
| selection | 17 | 1792 | 0.3039 | 0.1703 |
| selection | 31 | 2688 | 0.9952 | 0.9993 |
| selection | 32 | 2752 | 0.9942 | 0.9993 |
| selection | 33 | 2816 | 0.9919 | 0.9993 |
| selection | 63 | 4736 | 0.9961 | 0.9997 |
| selection | 64 | 4800 | 0.9931 | 0.9997 |
| selection | 65 | 4864 | 0.9934 | 0.9997 |
| selection | 127 | 8832 | 0.9947 | 0.9999 |
| ordinary | 0 | 352 | 0.9237 | 0.8725 |
| ordinary | 1 | 416 | 0.9622 | 0.8864 |
| ordinary | 2 | 480 | 0.9422 | 0.8966 |
| ordinary | 3 | 544 | 0.9382 | 0.9055 |
| ordinary | 4 | 608 | 0.9439 | 0.9126 |
| ordinary | 7 | 800 | 0.9483 | 0.9297 |
| ordinary | 8 | 864 | 0.9453 | 0.9336 |
| ordinary | 9 | 928 | 0.9486 | 0.9375 |
| ordinary | 15 | 1312 | 0.9655 | 0.9534 |
| ordinary | 16 | 1376 | 0.9769 | 0.9552 |
| ordinary | 17 | 1440 | 0.9694 | 0.9570 |
| ordinary | 31 | 2336 | 0.9789 | 0.9722 |
| ordinary | 32 | 2400 | 0.9558 | 0.9727 |
| ordinary | 33 | 2464 | 0.9545 | 0.9732 |
| ordinary | 63 | 4384 | 0.9473 | 0.9838 |
| ordinary | 64 | 4448 | 0.9490 | 0.9840 |
| ordinary | 65 | 4512 | 0.9456 | 0.9842 |
| ordinary | 127 | 8480 | 0.9426 | 0.9911 |
| qualifiers | 0 | 192 | 0.9815 | 1.0005 |
| qualifiers | 1 | 320 | 0.2419 | 0.1283 |
| qualifiers | 2 | 512 | 0.2526 | 0.1356 |
| qualifiers | 3 | 704 | 0.2697 | 0.1430 |
| qualifiers | 4 | 896 | 0.2801 | 0.1457 |
| qualifiers | 7 | 1472 | 0.2962 | 0.1509 |
| qualifiers | 8 | 1664 | 0.2971 | 0.1515 |
| qualifiers | 9 | 1856 | 0.3002 | 0.1525 |
| qualifiers | 15 | 3008 | 0.2999 | 0.1537 |
| qualifiers | 16 | 3200 | 0.2999 | 0.1537 |
| qualifiers | 17 | 3392 | 0.3008 | 0.1538 |
| qualifiers | 31 | 6080 | 0.3010 | 0.1543 |
| qualifiers | 32 | 6272 | 0.3048 | 0.1543 |
| qualifiers | 33 | 6464 | 0.3047 | 0.1544 |
| qualifiers | 63 | 12224 | 0.3021 | 0.1547 |
| qualifiers | 64 | 12416 | 0.3014 | 0.1546 |
| qualifiers | 65 | 12608 | 0.3020 | 0.1547 |
| qualifiers | 127 | 24512 | 0.3020 | 0.1548 |
| literal | 0 | 672 | 0.2608 | 0.1507 |
| literal | 1 | 736 | 0.2666 | 0.1514 |
| literal | 2 | 800 | 0.2717 | 0.1516 |
| literal | 3 | 864 | 0.2717 | 0.1508 |
| literal | 4 | 928 | 0.2679 | 0.1510 |
| literal | 7 | 1120 | 0.2729 | 0.1499 |
| literal | 8 | 1184 | 0.2726 | 0.1501 |
| literal | 9 | 1248 | 0.2753 | 0.1496 |
| literal | 15 | 1632 | 0.2829 | 0.1494 |
| literal | 16 | 1696 | 0.2838 | 0.1494 |
| literal | 17 | 1760 | 0.2815 | 0.1490 |
| literal | 31 | 2656 | 0.2879 | 0.1477 |
| literal | 32 | 2720 | 1.0000 | 0.9985 |
| literal | 33 | 2784 | 0.9928 | 0.9985 |
| literal | 63 | 4704 | 0.9891 | 0.9990 |
| literal | 64 | 4768 | 0.9942 | 0.9990 |
| literal | 65 | 4832 | 0.9894 | 0.9990 |
| literal | 127 | 8800 | 0.9893 | 0.9993 |
| parameters | 0 | 512 | 0.2580 | 0.1305 |
| parameters | 1 | 544 | 0.2670 | 0.1385 |
| parameters | 2 | 640 | 0.2581 | 0.1310 |
| parameters | 3 | 736 | 0.2622 | 0.1332 |
| parameters | 4 | 832 | 0.2545 | 0.1289 |
| parameters | 7 | 1120 | 0.2555 | 0.1280 |
| parameters | 8 | 1216 | 0.2532 | 0.1254 |
| parameters | 9 | 1312 | 0.2560 | 0.1268 |
| parameters | 15 | 1888 | 0.2552 | 0.1236 |
| parameters | 16 | 1984 | 0.2521 | 0.1222 |
| parameters | 17 | 2080 | 0.2531 | 0.1232 |
| parameters | 31 | 3424 | 0.2420 | 0.1170 |
| parameters | 32 | 3520 | 0.2389 | 0.1156 |
| parameters | 33 | 3616 | 0.2400 | 0.1159 |
| parameters | 63 | 6496 | 0.2247 | 0.1108 |
| parameters | 64 | 6592 | 0.2262 | 0.1104 |
| parameters | 65 | 6688 | 0.2257 | 0.1107 |
| parameters | 127 | 12640 | 0.2180 | 0.1077 |

The inputs contain 576 declarations per family. Some measurements still include scalar reparsing. The counts below sum the 18 distinct sizes once.

| Family | Parent reparses | Draft reparses |
| --- | ---: | ---: |
| associations | 576 | 544 |
| selection | 576 | 224 |
| ordinary | 0 | 0 |
| qualifiers | 544 | 0 |
| literal | 576 | 192 |
| parameters | 576 | 0 |

[Source, input generator outputs and all native measurements](generic-parser-sizes.tar.xz)

## Generic selections, pointer literals and minimum array bounds across packets

At `1c111388e` the recognizers carry expression state across 64-token packets. Tagged `struct`, `union` and `enum` types can appear in associations and casts. A type beginning in one packet and ending in the next is removed from the expression masks at both ends. The pointer initializer carries the preceding string or operator. Minimum bounds track numbers and the stages of `sizeof(type)` across packet boundaries.

The previous revision reparsed 544 tagged-association declarations, 224 long generic expressions and 192 long pointer literals across the 108 sizes. This revision reparsed zero declarations in all six families. Their parser outputs were byte-identical to the original compiler. The 1,371 source files also retained their complete trees and diagnostics with zero fallback declarations and whole units.

The frozen native parser suite passed against Clang, including 561 snippets and 35,904 alignments. A permanent 653-token fixture exercises all three recognizers and a malformed 89-token expression requires the original diagnostic at token 86. An additional 5,004 generated sources crossed packet boundaries in valid and malformed expressions under three language modes. Each had 2,779 rejected sources, and 2,225 fewer declarations needed scalar reparsing. All diagnostic and tree streams matched. The 28,870 generic variants under eight language modes and 14,742 boundary/context cases under three modes also retained their outputs. Five independent mutations discarded the previous value, a spanning type, a string, a `sizeof` opener or an operator at a packet boundary. Each broke the expected routing on a fixed witness.

[Production changes, raw size trees, corpus manifests, fixtures and mutant results](multi-packet-generic-literals-and-bounds.tar.xz)

## Native cycles for multi-packet declarations

The multi-packet parser at `1c111388e` met all 108 size comparisons against `cc7d4ffb4` on the 9700X. Both sides ran alternately in three paired rounds with 21 parser samples per input per round. Each candidate file reported zero fallback declarations and tokens. These figures measure the complete vector parser after preprocessing. All ratios divide candidate cycles per token by parent cycles per token.

| Family | Sizes at parity or faster | Minimum ratio | Median ratio | Maximum ratio |
| --- | ---: | ---: | ---: | ---: |
| associations | 18/18 | 0.2799 | 0.2973 | 0.3042 |
| selection | 18/18 | 0.2896 | 0.3047 | 0.3196 |
| ordinary | 18/18 | 0.9500 | 0.9697 | 0.9957 |
| qualifiers | 18/18 | 0.2456 | 0.3029 | 0.9959 |
| literal | 18/18 | 0.2693 | 0.2834 | 0.2945 |
| parameters | 18/18 | 0.2212 | 0.2524 | 0.2680 |

| Family | Size | Tokens | Core cycles/token ratio | Instructions/token ratio |
| --- | ---: | ---: | ---: | ---: |
| associations | 0 | 576 | 0.2799 | 0.1714 |
| associations | 1 | 768 | 0.2859 | 0.1719 |
| associations | 2 | 960 | 0.2916 | 0.1738 |
| associations | 3 | 1,152 | 0.2955 | 0.1743 |
| associations | 4 | 1,344 | 0.2980 | 0.1750 |
| associations | 7 | 1,920 | 0.3042 | 0.1759 |
| associations | 8 | 2,112 | 0.3020 | 0.1762 |
| associations | 9 | 2,304 | 0.3037 | 0.1758 |
| associations | 15 | 3,456 | 0.3032 | 0.1754 |
| associations | 16 | 3,648 | 0.3035 | 0.1749 |
| associations | 17 | 3,840 | 0.2992 | 0.1744 |
| associations | 31 | 6,528 | 0.2966 | 0.1724 |
| associations | 32 | 6,720 | 0.3004 | 0.1735 |
| associations | 33 | 6,912 | 0.2986 | 0.1732 |
| associations | 63 | 12,672 | 0.2931 | 0.1714 |
| associations | 64 | 12,864 | 0.2948 | 0.1720 |
| associations | 65 | 13,056 | 0.2958 | 0.1718 |
| associations | 127 | 24,960 | 0.2925 | 0.1708 |
| selection | 0 | 704 | 0.2905 | 0.1740 |
| selection | 1 | 768 | 0.2896 | 0.1731 |
| selection | 2 | 832 | 0.2937 | 0.1739 |
| selection | 3 | 896 | 0.2952 | 0.1736 |
| selection | 4 | 960 | 0.2938 | 0.1737 |
| selection | 7 | 1,152 | 0.2970 | 0.1733 |
| selection | 8 | 1,216 | 0.2995 | 0.1734 |
| selection | 9 | 1,280 | 0.3000 | 0.1727 |
| selection | 15 | 1,664 | 0.3021 | 0.1730 |
| selection | 16 | 1,728 | 0.3086 | 0.1731 |
| selection | 17 | 1,792 | 0.3073 | 0.1726 |
| selection | 31 | 2,688 | 0.3194 | 0.1742 |
| selection | 32 | 2,752 | 0.3182 | 0.1739 |
| selection | 33 | 2,816 | 0.3196 | 0.1734 |
| selection | 63 | 4,736 | 0.3155 | 0.1693 |
| selection | 64 | 4,800 | 0.3131 | 0.1692 |
| selection | 65 | 4,864 | 0.3120 | 0.1689 |
| selection | 127 | 8,832 | 0.3091 | 0.1660 |
| ordinary | 0 | 352 | 0.9605 | 0.8727 |
| ordinary | 1 | 416 | 0.9500 | 0.8865 |
| ordinary | 2 | 480 | 0.9582 | 0.8967 |
| ordinary | 3 | 544 | 0.9642 | 0.9057 |
| ordinary | 4 | 608 | 0.9680 | 0.9128 |
| ordinary | 7 | 800 | 0.9701 | 0.9298 |
| ordinary | 8 | 864 | 0.9693 | 0.9338 |
| ordinary | 9 | 928 | 0.9770 | 0.9377 |
| ordinary | 15 | 1,312 | 0.9640 | 0.9536 |
| ordinary | 16 | 1,376 | 0.9687 | 0.9555 |
| ordinary | 17 | 1,440 | 0.9691 | 0.9573 |
| ordinary | 31 | 2,336 | 0.9708 | 0.9724 |
| ordinary | 32 | 2,400 | 0.9815 | 0.9729 |
| ordinary | 33 | 2,464 | 0.9739 | 0.9735 |
| ordinary | 63 | 4,384 | 0.9890 | 0.9841 |
| ordinary | 64 | 4,448 | 0.9926 | 0.9843 |
| ordinary | 65 | 4,512 | 0.9899 | 0.9845 |
| ordinary | 127 | 8,480 | 0.9957 | 0.9914 |
| qualifiers | 0 | 192 | 0.9959 | 1.0006 |
| qualifiers | 1 | 320 | 0.2456 | 0.1289 |
| qualifiers | 2 | 512 | 0.2561 | 0.1363 |
| qualifiers | 3 | 704 | 0.2680 | 0.1437 |
| qualifiers | 4 | 896 | 0.2806 | 0.1464 |
| qualifiers | 7 | 1,472 | 0.2941 | 0.1516 |
| qualifiers | 8 | 1,664 | 0.2959 | 0.1523 |
| qualifiers | 9 | 1,856 | 0.2997 | 0.1533 |
| qualifiers | 15 | 3,008 | 0.3025 | 0.1545 |
| qualifiers | 16 | 3,200 | 0.3019 | 0.1545 |
| qualifiers | 17 | 3,392 | 0.3033 | 0.1547 |
| qualifiers | 31 | 6,080 | 0.3076 | 0.1552 |
| qualifiers | 32 | 6,272 | 0.3078 | 0.1551 |
| qualifiers | 33 | 6,464 | 0.3085 | 0.1552 |
| qualifiers | 63 | 12,224 | 0.3038 | 0.1555 |
| qualifiers | 64 | 12,416 | 0.3064 | 0.1555 |
| qualifiers | 65 | 12,608 | 0.3070 | 0.1555 |
| qualifiers | 127 | 24,512 | 0.3062 | 0.1557 |
| literal | 0 | 672 | 0.2693 | 0.1535 |
| literal | 1 | 736 | 0.2705 | 0.1540 |
| literal | 2 | 800 | 0.2733 | 0.1541 |
| literal | 3 | 864 | 0.2738 | 0.1532 |
| literal | 4 | 928 | 0.2715 | 0.1532 |
| literal | 7 | 1,120 | 0.2760 | 0.1519 |
| literal | 8 | 1,184 | 0.2760 | 0.1520 |
| literal | 9 | 1,248 | 0.2721 | 0.1514 |
| literal | 15 | 1,632 | 0.2863 | 0.1508 |
| literal | 16 | 1,696 | 0.2858 | 0.1508 |
| literal | 17 | 1,760 | 0.2856 | 0.1504 |
| literal | 31 | 2,656 | 0.2908 | 0.1488 |
| literal | 32 | 2,720 | 0.2945 | 0.1509 |
| literal | 33 | 2,784 | 0.2923 | 0.1496 |
| literal | 63 | 4,704 | 0.2848 | 0.1425 |
| literal | 64 | 4,768 | 0.2858 | 0.1439 |
| literal | 65 | 4,832 | 0.2854 | 0.1431 |
| literal | 127 | 8,800 | 0.2821 | 0.1382 |
| parameters | 0 | 512 | 0.2595 | 0.1305 |
| parameters | 1 | 544 | 0.2680 | 0.1386 |
| parameters | 2 | 640 | 0.2564 | 0.1310 |
| parameters | 3 | 736 | 0.2636 | 0.1332 |
| parameters | 4 | 832 | 0.2518 | 0.1289 |
| parameters | 7 | 1,120 | 0.2540 | 0.1281 |
| parameters | 8 | 1,216 | 0.2517 | 0.1254 |
| parameters | 9 | 1,312 | 0.2529 | 0.1268 |
| parameters | 15 | 1,888 | 0.2540 | 0.1236 |
| parameters | 16 | 1,984 | 0.2531 | 0.1222 |
| parameters | 17 | 2,080 | 0.2529 | 0.1232 |
| parameters | 31 | 3,424 | 0.2418 | 0.1170 |
| parameters | 32 | 3,520 | 0.2394 | 0.1156 |
| parameters | 33 | 3,616 | 0.2403 | 0.1160 |
| parameters | 63 | 6,496 | 0.2263 | 0.1109 |
| parameters | 64 | 6,592 | 0.2277 | 0.1104 |
| parameters | 65 | 6,688 | 0.2275 | 0.1107 |
| parameters | 127 | 12,640 | 0.2212 | 0.1077 |

[All native samples and the exact source and inputs](multi-packet-parser-sizes.tar.xz)

## End-to-end compilation with inline assembly

Each cell compares five paired rounds of three ordinary compiler processes on the locked 9700X. The table gives the median change in user cycles for a single-lane debug build relative to the parent. All 2,742 objects, standard output and diagnostics matched.

| Corpus | Tier 0 | Tier 1 |
| --- | ---: | ---: |
| lua | +0.179% | +0.296% |
| sqlite | +0.047% | +0.237% |
| musl | -1.447% | -0.796% |

[Native compiler runs, input commands and object manifests](compile-inline.tar.xz)

## Inline assembly fields across packet boundaries

The candidate checks inline-assembly templates, output and input operands, pointer casts and clobbers across packet boundaries. An operand’s predecessor distinguishes an outer dereference from stars inside a type name. The validator checks the complete operand and its separator even when those tokens occupy different 64-token packets.

Each of 5,724 independently generated files ran under GNU17, C23 and C89. Complete parse results, diagnostics, tree columns and traversal matched the preceding parser. In each dialect 1,612 declarations no longer required reparsing. The cases included 3,566 rejected inputs under GNU17 and C23 and 3,555 under C89. All 1,371 Lua, SQLite and musl inputs kept the same result and zero fallback declarations. The normal native parser suite passed its Clang-backed checks.

The permanent 454-token fixture spans the template, output operands, input pointer cast and clobbers. One inserted number in the pointer cast produced one expected-right-parenthesis diagnostic at token 318, as on the parent. Four deliberate faults were detected. Thirteen malformed cases exposed a dropped separator when a new packet began. The three remaining faults each changed 137 cases.

[Complete results, pinned input trees, native test log and candidate source](asm-field-crossings.tar.xz)

## Per-size cost of parsing multi-packet assembly

Compiler `c87d5ac1a` matched or improved every one of the 203 native comparisons against `cc7d4ffb4`. The 95 assembly inputs varied template strings, output and input operands, cast qualifiers and clobbers from 1 to 129 elements. The other 108 inputs cover declarations and expressions. Every candidate input reported zero reparsed declarations and tokens. Ratios divide candidate by parent. The table uses the median paired ratio over three rounds of 21 parser samples per file under the 9700X lock.

| Input family | Sizes | Minimum cycles/token ratio | Median ratio | Maximum ratio |
| --- | ---: | ---: | ---: | ---: |
| associations | 18 | 0.2772 | 0.2981 | 0.3049 |
| cast | 19 | 0.3566 | 0.3838 | 0.4373 |
| clobbers | 19 | 0.2772 | 0.3507 | 0.4892 |
| inputs | 19 | 0.2709 | 0.2975 | 0.4550 |
| literal | 18 | 0.2652 | 0.2824 | 0.2948 |
| ordinary | 18 | 0.9512 | 0.9754 | 0.9898 |
| outputs | 19 | 0.2668 | 0.3187 | 0.4936 |
| parameters | 18 | 0.2200 | 0.2531 | 0.2692 |
| qualifiers | 18 | 0.2411 | 0.3015 | 0.9886 |
| selection | 18 | 0.2883 | 0.3070 | 0.3214 |
| templates | 19 | 0.3309 | 0.4237 | 0.5278 |

| Input family | Size | Tokens | Core cycles/token ratio | Instructions/token ratio |
| --- | ---: | ---: | ---: | ---: |
| cast | 1 | 31 | 0.4373 | 0.2997 |
| cast | 2 | 33 | 0.4333 | 0.2929 |
| cast | 3 | 35 | 0.4330 | 0.2862 |
| cast | 4 | 37 | 0.4259 | 0.2798 |
| cast | 7 | 43 | 0.4039 | 0.2622 |
| cast | 8 | 45 | 0.3920 | 0.2568 |
| cast | 9 | 47 | 0.3838 | 0.2516 |
| cast | 15 | 59 | 0.3622 | 0.2247 |
| cast | 16 | 61 | 0.3566 | 0.2207 |
| cast | 17 | 63 | 0.3593 | 0.2169 |
| cast | 31 | 91 | 0.4051 | 0.2509 |
| cast | 32 | 93 | 0.4013 | 0.2477 |
| cast | 33 | 95 | 0.3970 | 0.2447 |
| cast | 63 | 155 | 0.3813 | 0.2282 |
| cast | 64 | 157 | 0.3829 | 0.2263 |
| cast | 65 | 159 | 0.3779 | 0.2244 |
| cast | 127 | 283 | 0.3670 | 0.2061 |
| cast | 128 | 285 | 0.3655 | 0.2051 |
| cast | 129 | 287 | 0.3648 | 0.2040 |
| clobbers | 1 | 22 | 0.4874 | 0.3527 |
| clobbers | 2 | 24 | 0.4892 | 0.3364 |
| clobbers | 3 | 26 | 0.4691 | 0.3216 |
| clobbers | 4 | 28 | 0.4389 | 0.3079 |
| clobbers | 7 | 34 | 0.4125 | 0.2735 |
| clobbers | 8 | 36 | 0.4174 | 0.2636 |
| clobbers | 9 | 38 | 0.3997 | 0.2544 |
| clobbers | 15 | 50 | 0.3613 | 0.2094 |
| clobbers | 16 | 52 | 0.3469 | 0.2045 |
| clobbers | 17 | 54 | 0.3391 | 0.1990 |
| clobbers | 31 | 82 | 0.3558 | 0.2063 |
| clobbers | 32 | 84 | 0.3497 | 0.2026 |
| clobbers | 33 | 86 | 0.3507 | 0.1997 |
| clobbers | 63 | 146 | 0.3217 | 0.1694 |
| clobbers | 64 | 148 | 0.3136 | 0.1676 |
| clobbers | 65 | 150 | 0.3114 | 0.1662 |
| clobbers | 127 | 274 | 0.2804 | 0.1418 |
| clobbers | 128 | 276 | 0.2791 | 0.1409 |
| clobbers | 129 | 278 | 0.2772 | 0.1403 |
| inputs | 1 | 31 | 0.4550 | 0.2997 |
| inputs | 2 | 43 | 0.3785 | 0.2463 |
| inputs | 3 | 55 | 0.3495 | 0.2097 |
| inputs | 4 | 67 | 0.4000 | 0.2532 |
| inputs | 7 | 103 | 0.3327 | 0.1908 |
| inputs | 8 | 115 | 0.3121 | 0.1762 |
| inputs | 9 | 127 | 0.2975 | 0.1637 |
| inputs | 15 | 199 | 0.3213 | 0.1769 |
| inputs | 16 | 211 | 0.3127 | 0.1695 |
| inputs | 17 | 223 | 0.3017 | 0.1636 |
| inputs | 31 | 391 | 0.2966 | 0.1555 |
| inputs | 32 | 403 | 0.2930 | 0.1520 |
| inputs | 33 | 415 | 0.2875 | 0.1492 |
| inputs | 63 | 775 | 0.2818 | 0.1427 |
| inputs | 64 | 787 | 0.2785 | 0.1411 |
| inputs | 65 | 799 | 0.2750 | 0.1397 |
| inputs | 127 | 1,543 | 0.2745 | 0.1360 |
| inputs | 128 | 1,555 | 0.2724 | 0.1352 |
| inputs | 129 | 1,567 | 0.2709 | 0.1345 |
| outputs | 1 | 23 | 0.4936 | 0.3486 |
| outputs | 2 | 28 | 0.4477 | 0.3126 |
| outputs | 3 | 33 | 0.4152 | 0.2838 |
| outputs | 4 | 38 | 0.3944 | 0.2600 |
| outputs | 7 | 53 | 0.3496 | 0.2091 |
| outputs | 8 | 58 | 0.3281 | 0.1966 |
| outputs | 9 | 63 | 0.3187 | 0.1856 |
| outputs | 15 | 93 | 0.3472 | 0.1995 |
| outputs | 16 | 98 | 0.3352 | 0.1924 |
| outputs | 17 | 103 | 0.3258 | 0.1856 |
| outputs | 31 | 173 | 0.2970 | 0.1619 |
| outputs | 32 | 178 | 0.2921 | 0.1586 |
| outputs | 33 | 183 | 0.2879 | 0.1554 |
| outputs | 63 | 333 | 0.2873 | 0.1505 |
| outputs | 64 | 338 | 0.2831 | 0.1490 |
| outputs | 65 | 343 | 0.2820 | 0.1480 |
| outputs | 127 | 653 | 0.2707 | 0.1386 |
| outputs | 128 | 658 | 0.2691 | 0.1379 |
| outputs | 129 | 663 | 0.2668 | 0.1375 |
| templates | 1 | 18 | 0.5278 | 0.3830 |
| templates | 2 | 19 | 0.5198 | 0.3748 |
| templates | 3 | 20 | 0.5086 | 0.3670 |
| templates | 4 | 21 | 0.4973 | 0.3595 |
| templates | 7 | 24 | 0.4699 | 0.3386 |
| templates | 8 | 25 | 0.4652 | 0.3322 |
| templates | 9 | 26 | 0.4564 | 0.3260 |
| templates | 15 | 32 | 0.4364 | 0.2933 |
| templates | 16 | 33 | 0.4237 | 0.2888 |
| templates | 17 | 34 | 0.4255 | 0.2841 |
| templates | 31 | 48 | 0.3649 | 0.2316 |
| templates | 32 | 49 | 0.3737 | 0.2288 |
| templates | 33 | 50 | 0.3608 | 0.2259 |
| templates | 63 | 80 | 0.3713 | 0.2323 |
| templates | 64 | 81 | 0.3669 | 0.2305 |
| templates | 65 | 82 | 0.3656 | 0.2298 |
| templates | 127 | 144 | 0.3324 | 0.1953 |
| templates | 128 | 145 | 0.3321 | 0.1944 |
| templates | 129 | 146 | 0.3309 | 0.1942 |
| associations | 0 | 576 | 0.2772 | 0.1699 |
| associations | 1 | 768 | 0.2863 | 0.1706 |
| associations | 2 | 960 | 0.2921 | 0.1726 |
| associations | 3 | 1,152 | 0.2979 | 0.1733 |
| associations | 4 | 1,344 | 0.2978 | 0.1740 |
| associations | 7 | 1,920 | 0.3044 | 0.1750 |
| associations | 8 | 2,112 | 0.3027 | 0.1754 |
| associations | 9 | 2,304 | 0.3046 | 0.1751 |
| associations | 15 | 3,456 | 0.3049 | 0.1748 |
| associations | 16 | 3,648 | 0.3032 | 0.1743 |
| associations | 17 | 3,840 | 0.3005 | 0.1738 |
| associations | 31 | 6,528 | 0.2983 | 0.1718 |
| associations | 32 | 6,720 | 0.3010 | 0.1730 |
| associations | 33 | 6,912 | 0.2991 | 0.1727 |
| associations | 63 | 12,672 | 0.2937 | 0.1709 |
| associations | 64 | 12,864 | 0.2949 | 0.1715 |
| associations | 65 | 13,056 | 0.2959 | 0.1714 |
| associations | 127 | 24,960 | 0.2937 | 0.1704 |
| literal | 0 | 672 | 0.2652 | 0.1529 |
| literal | 1 | 736 | 0.2717 | 0.1534 |
| literal | 2 | 800 | 0.2757 | 0.1535 |
| literal | 3 | 864 | 0.2747 | 0.1527 |
| literal | 4 | 928 | 0.2738 | 0.1528 |
| literal | 7 | 1,120 | 0.2762 | 0.1515 |
| literal | 8 | 1,184 | 0.2766 | 0.1516 |
| literal | 9 | 1,248 | 0.2782 | 0.1510 |
| literal | 15 | 1,632 | 0.2861 | 0.1505 |
| literal | 16 | 1,696 | 0.2863 | 0.1505 |
| literal | 17 | 1,760 | 0.2853 | 0.1501 |
| literal | 31 | 2,656 | 0.2883 | 0.1484 |
| literal | 32 | 2,720 | 0.2948 | 0.1506 |
| literal | 33 | 2,784 | 0.2911 | 0.1493 |
| literal | 63 | 4,704 | 0.2832 | 0.1422 |
| literal | 64 | 4,768 | 0.2851 | 0.1436 |
| literal | 65 | 4,832 | 0.2854 | 0.1429 |
| literal | 127 | 8,800 | 0.2817 | 0.1380 |
| ordinary | 0 | 352 | 0.9512 | 0.8726 |
| ordinary | 1 | 416 | 0.9562 | 0.8865 |
| ordinary | 2 | 480 | 0.9646 | 0.8967 |
| ordinary | 3 | 544 | 0.9635 | 0.9056 |
| ordinary | 4 | 608 | 0.9636 | 0.9128 |
| ordinary | 7 | 800 | 0.9740 | 0.9298 |
| ordinary | 8 | 864 | 0.9760 | 0.9338 |
| ordinary | 9 | 928 | 0.9702 | 0.9376 |
| ordinary | 15 | 1,312 | 0.9720 | 0.9536 |
| ordinary | 16 | 1,376 | 0.9749 | 0.9554 |
| ordinary | 17 | 1,440 | 0.9764 | 0.9573 |
| ordinary | 31 | 2,336 | 0.9815 | 0.9724 |
| ordinary | 32 | 2,400 | 0.9797 | 0.9729 |
| ordinary | 33 | 2,464 | 0.9806 | 0.9735 |
| ordinary | 63 | 4,384 | 0.9881 | 0.9841 |
| ordinary | 64 | 4,448 | 0.9874 | 0.9843 |
| ordinary | 65 | 4,512 | 0.9876 | 0.9845 |
| ordinary | 127 | 8,480 | 0.9898 | 0.9914 |
| parameters | 0 | 512 | 0.2568 | 0.1305 |
| parameters | 1 | 544 | 0.2692 | 0.1386 |
| parameters | 2 | 640 | 0.2572 | 0.1310 |
| parameters | 3 | 736 | 0.2620 | 0.1332 |
| parameters | 4 | 832 | 0.2528 | 0.1289 |
| parameters | 7 | 1,120 | 0.2537 | 0.1281 |
| parameters | 8 | 1,216 | 0.2523 | 0.1254 |
| parameters | 9 | 1,312 | 0.2556 | 0.1268 |
| parameters | 15 | 1,888 | 0.2533 | 0.1236 |
| parameters | 16 | 1,984 | 0.2534 | 0.1222 |
| parameters | 17 | 2,080 | 0.2533 | 0.1232 |
| parameters | 31 | 3,424 | 0.2423 | 0.1170 |
| parameters | 32 | 3,520 | 0.2394 | 0.1156 |
| parameters | 33 | 3,616 | 0.2405 | 0.1160 |
| parameters | 63 | 6,496 | 0.2261 | 0.1109 |
| parameters | 64 | 6,592 | 0.2278 | 0.1104 |
| parameters | 65 | 6,688 | 0.2270 | 0.1107 |
| parameters | 127 | 12,640 | 0.2200 | 0.1077 |
| qualifiers | 0 | 192 | 0.9886 | 1.0005 |
| qualifiers | 1 | 320 | 0.2411 | 0.1278 |
| qualifiers | 2 | 512 | 0.2580 | 0.1346 |
| qualifiers | 3 | 704 | 0.2693 | 0.1418 |
| qualifiers | 4 | 896 | 0.2764 | 0.1443 |
| qualifiers | 7 | 1,472 | 0.2951 | 0.1493 |
| qualifiers | 8 | 1,664 | 0.2952 | 0.1499 |
| qualifiers | 9 | 1,856 | 0.2961 | 0.1508 |
| qualifiers | 15 | 3,008 | 0.3015 | 0.1519 |
| qualifiers | 16 | 3,200 | 0.3008 | 0.1519 |
| qualifiers | 17 | 3,392 | 0.3016 | 0.1520 |
| qualifiers | 31 | 6,080 | 0.3070 | 0.1524 |
| qualifiers | 32 | 6,272 | 0.3084 | 0.1524 |
| qualifiers | 33 | 6,464 | 0.3082 | 0.1525 |
| qualifiers | 63 | 12,224 | 0.3049 | 0.1527 |
| qualifiers | 64 | 12,416 | 0.3049 | 0.1527 |
| qualifiers | 65 | 12,608 | 0.3064 | 0.1527 |
| qualifiers | 127 | 24,512 | 0.3057 | 0.1529 |
| selection | 0 | 704 | 0.2883 | 0.1726 |
| selection | 1 | 768 | 0.2903 | 0.1718 |
| selection | 2 | 832 | 0.2937 | 0.1726 |
| selection | 3 | 896 | 0.2958 | 0.1724 |
| selection | 4 | 960 | 0.2946 | 0.1726 |
| selection | 7 | 1,152 | 0.3031 | 0.1724 |
| selection | 8 | 1,216 | 0.3006 | 0.1725 |
| selection | 9 | 1,280 | 0.2994 | 0.1718 |
| selection | 15 | 1,664 | 0.3075 | 0.1723 |
| selection | 16 | 1,728 | 0.3100 | 0.1724 |
| selection | 17 | 1,792 | 0.3066 | 0.1719 |
| selection | 31 | 2,688 | 0.3214 | 0.1738 |
| selection | 32 | 2,752 | 0.3197 | 0.1735 |
| selection | 33 | 2,816 | 0.3200 | 0.1730 |
| selection | 63 | 4,736 | 0.3191 | 0.1690 |
| selection | 64 | 4,800 | 0.3137 | 0.1689 |
| selection | 65 | 4,864 | 0.3126 | 0.1687 |
| selection | 127 | 8,832 | 0.3102 | 0.1659 |

[Native counters, input files and benchmark sources](asm-field-crossing-sizes.tar.xz)

## Complete compiler processes with assembly and generic ranges

Both revisions reproduced all 2,742 debug objects, diagnostics and standard output over two tiers. Each cell is the change in user cycles relative to the parent, using five paired rounds of three complete compiler processes on the locked 9700X. Lua used slightly more cycles in both tiers at the assembly revision.

| Revision | Tier | Lua | SQLite | musl |
| --- | --- | ---: | ---: | ---: |
| `1c111388e` | tier0 | -0.048% | -0.397% | -2.250% |
| `1c111388e` | tier1 | +0.158% | +0.137% | -1.102% |
| `c87d5ac1a` | tier0 | +0.056% | -0.131% | -2.068% |
| `c87d5ac1a` | tier1 | +0.038% | -0.012% | -1.051% |

[Object manifests, compiler invocations and process counters](grouped-assembly-and-generic-compiler-processes.tar.xz)

## Flagged-declaration boundaries and GNU array ranges
 
Revision `7829a68a8` uses K6’s count to finish immediately when it flagged no tokens. When it flags a token, a packet search locates the enclosing declaration’s boundaries. The validator now diagnoses the ellipsis in array bounds and ordinary subscripts. GNU initializer and case ranges retain their previous trees.

Clang independently accepted 816 valid cases and rejected all 544 malformed cases at the ellipsis. The previous parser accepted all 544. The candidate preserved all 816 valid trees. Another 5,724 mixed inputs in each of GNU17, C23 and C89 matched the previous parse results. All 1,371 Lua, SQLite and musl trees matched. The native suite passed 565 Clang-backed snippets, 36,160 aligned inputs and its frozen stream and nesting digests. The alignment digest includes the four additional permanent fixtures.

The 9700X ran three alternating pairs of 21 passes on 203 input sizes. Values are the median paired ratios of core cycles per token against the original parser.

| Input family | Sizes | Minimum | Median | Maximum |
| --- | ---: | ---: | ---: | ---: |
| associations | 18 | 0.2905 | 0.2990 | 0.3055 |
| cast | 19 | 0.3490 | 0.3865 | 0.4374 |
| clobbers | 19 | 0.2795 | 0.3475 | 0.4903 |
| inputs | 19 | 0.2699 | 0.2979 | 0.4374 |
| literal | 18 | 0.2800 | 0.2850 | 0.2934 |
| ordinary | 18 | 0.9242 | 0.9438 | 0.9650 |
| outputs | 19 | 0.2670 | 0.3100 | 0.4925 |
| parameters | 18 | 0.2148 | 0.2419 | 0.2549 |
| qualifiers | 18 | 0.2629 | 0.2991 | 0.9799 |
| selection | 18 | 0.2993 | 0.3043 | 0.3172 |
| templates | 19 | 0.3357 | 0.4204 | 0.5215 |

[Native measurements, syntax checks and source](flagged-declaration-search-and-array-ranges.tar.xz)

## Complete compiler processes with two flagged-declaration searches

Both revisions reproduced all 2,742 debug objects, diagnostics and standard output over two tiers. Each cell is the change in user cycles relative to the parent, using five paired rounds of three complete compiler processes on the locked 9700X. The source and inputs were identical within each paired experiment.

| Search | Tier | Lua | SQLite | musl |
| --- | --- | ---: | ---: | ---: |
| Search from each flagged packet | tier0 | +0.128% | -0.312% | -2.096% |
| Search from each flagged packet | tier1 | +0.050% | +0.026% | -1.086% |
| Consult the existing count first | tier0 | +0.271% | -0.071% | -2.261% |
| Consult the existing count first | tier1 | +0.297% | +0.097% | -0.699% |

[Object manifests, compiler invocations and process counters](flag-search-compiler-processes.tar.xz)

## Compiler processes with corrected array bounds

The revised parser reproduced all 2,742 debug objects, diagnostics and standard output over two tiers. Each cell is the change in user cycles relative to the parent, using five paired rounds of three complete compiler processes on the locked 9700X.

| Revision | Tier | Lua | SQLite | musl |
| --- | --- | ---: | ---: | ---: |
| `7829a68a8` | tier0 | -0.084% | -0.324% | -2.383% |
| `7829a68a8` | tier1 | +0.024% | -0.038% | -1.232% |

[Object manifests, compiler invocations and process counters](array-ranges-compiler-processes.tar.xz)

## Validating function bodies during the block pass

The block pass validated function body roles as it traversed their grammar packets. The separate body scan disappeared. All 203 sizes used fewer cycles per token than the scalar reference. The slowest ratio was 0.9908. All 1,371 production trees and diagnostics matched, as did 408 boundary inputs in each of GNU17, C23 and C89. All 2,742 debug objects and both compiler streams matched over two tiers. Tier 0 Lua used 0.002% more user cycles in five paired rounds of three processes.

| Tier | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| tier0 | +0.002% | -0.074% | -2.338% |
| tier1 | -0.133% | -0.107% | -1.303% |

[Native counters, compiler manifests, tree hashes and patch](function-bodies-in-grammar-blocks.tar.xz)

## Checking parameter masks in grammar blocks

Commit `b595fc279` validates function bodies in the existing grammar-block pass and skips the parameter-role load and store for empty parameter masks. All 203 call sizes used fewer cycles per token than scalar. The slowest median ratio was 0.98863, over three paired runs of 21 passes. All 1,371 production trees and diagnostic streams matched. Another 408 boundary inputs per dialect matched in GNU17, C23 and C89. The native Clang-backed parser suite passed against the PR's frozen tree digests.

All 2,742 debug objects and both compiler streams matched across two tiers. The table gives the change in user cycles over five paired rounds of three complete compiler processes.

| Tier | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| tier0 | -0.057% | -0.434% | -2.156% |
| tier1 | -0.067% | -0.069% | -1.281% |

[Counter samples, output comparisons, tests and measurement scripts](grammar-block-parameter-masks.tar.xz)

## Parser cycles on complete projects

The Release parser at `b595fc279` used fewer core cycles per token on each production project. Each cell compares three paired processes on the locked 9700X. Each process takes the median of seven interleaved passes per group. The total weights each group by its input token count.

| Project | Tokens | Change in cycles per token |
| --- | ---: | ---: |
| lua | 571,903 | -0.863% |
| sqlite | 716,136 | -5.740% |
| musl | 5,039,561 | -20.945% |

[Source samples, checks and reproduction commands](parameter-masks-on-complete-projects.tar.xz)
