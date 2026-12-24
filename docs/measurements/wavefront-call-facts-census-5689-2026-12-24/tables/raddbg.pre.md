
## raddbg.pre

| | count | weighted |
| --- | ---: | ---: |
| functions with code | 2372 | |
| static | 2267 | |
| address taken | 180 | |
| variadic | 27 | |
| **inner: all calls in the unit** | 2060 | |
| of these, with one call | 680 | |
| rows | 773101 | 3042960616 |
| rows of inner functions | 688659 | 2951818638 |
| rows of those with one call | 437050 | 2211465718 |
| rows on objects that #6315 takes apart | 22900 | 12243460 |
| calls | 33590 | 90587378 |
| calls of a function of the unit | 31377 | 88464297 |
| calls of an inner function | 29726 | 82058210 |
| calls through a pointer | 205 | 366073 |

| parameters of inner functions: 4210, of which 1450 in functions with one call | shown, several calls | shown, one call | fixed point, several calls | fixed point, one call |
| --- | ---: | ---: | ---: | ---: |
| the same integer or null | 62 | 43 | 74 | 78 |
| the same floating constant | 2 | 3 | 2 | 3 |
| the same function | 1 | 12 | 7 | 13 |
| the same address of data | 3 | 1 | 3 | 13 |
| 2 to 4 integers | 63 | 0 | 90 | 16 |
| a range | 25 | 11 | 56 | 29 |
| 2 to 4 symbols | 3 | 0 | 8 | 0 |
| a non-null address | 164 | 145 | 256 | 268 |
| nothing | 1737 | 946 | 1564 | 741 |
| a structure | 700 | 289 | 700 | 289 |

Fields of passed structures that are the same constant at every call: 2 shown, 4 fixed point.
Arguments of calls of inner functions: 56637 (130360662 weighted). Needn't be passed: 319 (610429) shown, 496 (716374) fixed point.

| part | bound | rows gone | weighted | in dead blocks | folded | unused | branches | memory | calls | on #6315's objects | in functions with one call | functions | pointer calls direct (weighted) | to at most 56 rows |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| constants | shown | 1010 (0.13%) | 0.01% | 731 | 277 | 2 | 72 | 116 | 19 | 10 (0.00% weighted) | 751 | 82 | 0 (0) | 0 (0) |
| constants | fixed point | 1223 (0.16%) | 0.01% | 813 | 408 | 2 | 92 | 119 | 22 | 13 (0.00% weighted) | 893 | 114 | 0 (0) | 0 (0) |
| callbacks | shown | 13 (0.00%) | 0.00% | 0 | 13 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 12 | 9 | 12 (57) | 10 (55) |
| callbacks | fixed point | 20 (0.00%) | 0.00% | 0 | 20 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 13 | 13 | 16 (79) | 14 (77) |
| addresses of data | shown | 10 (0.00%) | 0.00% | 0 | 10 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 1 | 4 | 0 (0) | 0 (0) |
| addresses of data | fixed point | 128 (0.02%) | 0.00% | 6 | 122 | 0 | 6 | 0 | 0 | 0 (0.00% weighted) | 119 | 16 | 0 (0) | 0 (0) |
| small ranges | shown | 76 (0.01%) | 0.00% | 49 | 27 | 0 | 9 | 9 | 3 | 0 (0.00% weighted) | 54 | 5 | 0 (0) | 0 (0) |
| small ranges | fixed point | 262 (0.03%) | 0.00% | 190 | 71 | 1 | 19 | 24 | 18 | 15 (0.00% weighted) | 205 | 22 | 0 (0) | 0 (0) |
| non-null | shown | 274 (0.04%) | 0.00% | 137 | 137 | 0 | 41 | 0 | 21 | 0 (0.00% weighted) | 228 | 43 | 0 (0) | 0 (0) |
| non-null | fixed point | 992 (0.13%) | 0.00% | 593 | 399 | 0 | 123 | 0 | 97 | 0 (0.00% weighted) | 742 | 72 | 0 (0) | 0 (0) |
| returned facts | shown | 356 (0.05%) | 0.00% | 77 | 279 | 0 | 53 | 6 | 1 | 0 (0.00% weighted) | 243 | 28 | 0 (0) | 0 (0) |
| returned facts | fixed point | 410 (0.05%) | 0.00% | 87 | 323 | 0 | 61 | 6 | 1 | 0 (0.00% weighted) | 296 | 34 | 0 (0) | 0 (0) |
| all together | shown | 1739 (0.22%) | 0.01% | 994 | 743 | 2 | 175 | 131 | 44 | 10 (0.00% weighted) | 1289 | 161 | 12 (57) | 10 (55) |
| all together | fixed point | 3074 (0.40%) | 0.01% | 1732 | 1339 | 3 | 304 | 155 | 138 | 28 (0.00% weighted) | 2307 | 247 | 16 (79) | 14 (77) |
| all, and fields of structures passed | shown | 1739 (0.22%) | 0.01% | 994 | 743 | 2 | 175 | 131 | 44 | 10 (0.00% weighted) | 1289 | 161 | 12 (57) | 10 (55) |
| all, and fields of structures passed | fixed point | 3074 (0.40%) | 0.01% | 1732 | 1339 | 3 | 304 | 155 | 138 | 28 (0.00% weighted) | 2307 | 247 | 16 (79) | 14 (77) |
| ceiling: no pointer parameter is null | shown | 2893 (0.37%) | 0.01% | 1767 | 1123 | 3 | 380 | 109 | 230 | 4 (0.00% weighted) | 1044 | 168 | 0 (0) | 0 (0) |
| ceiling: no pointer parameter is null | fixed point | 2893 (0.37%) | 0.01% | 1767 | 1123 | 3 | 380 | 109 | 230 | 4 (0.00% weighted) | 1044 | 168 | 0 (0) | 0 (0) |

Functions that no call reaches at the fixed point: 1, with 45 rows.

| results of the unit's functions: 1030 that return an integer or an address | shown | fixed point |
| --- | ---: | ---: |
| the same integer or null | 29 | 34 |
| the same function | 0 | 0 |
| the same address of data | 3 | 3 |
| 2 to 4 integers | 32 | 180 |
| a range | 91 | 167 |
| 2 to 4 symbols | 0 | 3 |
| a non-null address | 0 | 2 |
| nothing | 875 | 641 |

Comparisons of such a call's result: 3315 (7212171 weighted); something is known of it at 1025 (3542993) shown, 2316 (5981250) fixed point.
