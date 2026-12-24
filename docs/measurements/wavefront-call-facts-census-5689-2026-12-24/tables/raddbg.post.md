
## raddbg.post

| | count | weighted |
| --- | ---: | ---: |
| functions with code | 1492 | |
| static | 1387 | |
| address taken | 174 | |
| variadic | 27 | |
| **inner: all calls in the unit** | 1186 | |
| of these, with one call | 320 | |
| rows | 904299 | 3667837623 |
| rows of inner functions | 799007 | 3515566154 |
| rows of those with one call | 355548 | 1409363274 |
| rows on objects that #6315 takes apart | 63967 | 65870041 |
| calls | 23341 | 65089012 |
| calls of a function of the unit | 20333 | 61901264 |
| calls of an inner function | 18690 | 55435290 |
| calls through a pointer | 215 | 419489 |

| parameters of inner functions: 2833, of which 796 in functions with one call | shown, several calls | shown, one call | fixed point, several calls | fixed point, one call |
| --- | ---: | ---: | ---: | ---: |
| the same integer or null | 41 | 38 | 49 | 44 |
| the same floating constant | 1 | 0 | 1 | 0 |
| the same function | 1 | 3 | 1 | 3 |
| the same address of data | 2 | 4 | 2 | 4 |
| 2 to 4 integers | 51 | 0 | 70 | 6 |
| a range | 16 | 6 | 32 | 20 |
| 2 to 4 symbols | 2 | 0 | 5 | 0 |
| a non-null address | 137 | 106 | 206 | 191 |
| nothing | 1246 | 516 | 1131 | 405 |
| a structure | 540 | 123 | 540 | 123 |

Fields of passed structures that are the same constant at every call: 6 shown, 6 fixed point.
Arguments of calls of inner functions: 43233 (109115106 weighted). Needn't be passed: 254 (554411) shown, 356 (690494) fixed point.

| part | bound | rows gone | weighted | in dead blocks | folded | unused | branches | memory | calls | on #6315's objects | in functions with one call | functions | pointer calls direct (weighted) | to at most 56 rows |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| constants | shown | 1040 (0.12%) | 0.01% | 801 | 229 | 10 | 70 | 152 | 16 | 82 (0.00% weighted) | 822 | 62 | 0 (0) | 0 (0) |
| constants | fixed point | 1129 (0.12%) | 0.01% | 860 | 259 | 10 | 80 | 155 | 17 | 85 (0.00% weighted) | 859 | 69 | 0 (0) | 0 (0) |
| callbacks | shown | 4 (0.00%) | 0.00% | 0 | 4 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 3 | 4 | 8 (53) | 8 (53) |
| callbacks | fixed point | 4 (0.00%) | 0.00% | 0 | 4 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 3 | 4 | 8 (53) | 8 (53) |
| addresses of data | shown | 29 (0.00%) | 0.00% | 0 | 29 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 7 | 3 | 0 (0) | 0 (0) |
| addresses of data | fixed point | 29 (0.00%) | 0.00% | 0 | 29 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 7 | 3 | 0 (0) | 0 (0) |
| small ranges | shown | 70 (0.01%) | 0.00% | 56 | 14 | 0 | 6 | 9 | 3 | 0 (0.00% weighted) | 54 | 4 | 0 (0) | 0 (0) |
| small ranges | fixed point | 244 (0.03%) | 0.00% | 198 | 45 | 1 | 13 | 69 | 3 | 75 (0.00% weighted) | 206 | 11 | 0 (0) | 0 (0) |
| non-null | shown | 267 (0.03%) | 0.00% | 137 | 130 | 0 | 39 | 0 | 22 | 0 (0.00% weighted) | 215 | 41 | 0 (0) | 0 (0) |
| non-null | fixed point | 973 (0.11%) | 0.00% | 587 | 386 | 0 | 119 | 0 | 97 | 0 (0.00% weighted) | 726 | 68 | 0 (0) | 0 (0) |
| returned facts | shown | 106 (0.01%) | 0.00% | 16 | 90 | 0 | 14 | 0 | 0 | 0 (0.00% weighted) | 96 | 2 | 0 (0) | 0 (0) |
| returned facts | fixed point | 148 (0.02%) | 0.00% | 21 | 127 | 0 | 21 | 0 | 0 | 0 (0.00% weighted) | 126 | 6 | 0 (0) | 0 (0) |
| all together | shown | 1516 (0.17%) | 0.01% | 1010 | 496 | 10 | 129 | 161 | 41 | 82 (0.00% weighted) | 1197 | 109 | 8 (53) | 8 (53) |
| all together | fixed point | 2527 (0.28%) | 0.01% | 1666 | 850 | 11 | 233 | 224 | 117 | 160 (0.00% weighted) | 1927 | 148 | 8 (53) | 8 (53) |
| all, and fields of structures passed | shown | 1526 (0.17%) | 0.01% | 1010 | 503 | 13 | 129 | 165 | 41 | 89 (0.00% weighted) | 1198 | 109 | 8 (53) | 8 (53) |
| all, and fields of structures passed | fixed point | 2537 (0.28%) | 0.01% | 1666 | 857 | 14 | 233 | 228 | 117 | 167 (0.00% weighted) | 1928 | 148 | 8 (53) | 8 (53) |
| ceiling: no pointer parameter is null | shown | 2842 (0.31%) | 0.01% | 1795 | 1030 | 17 | 362 | 151 | 221 | 107 (0.00% weighted) | 920 | 142 | 0 (0) | 0 (0) |
| ceiling: no pointer parameter is null | fixed point | 2842 (0.31%) | 0.01% | 1795 | 1030 | 17 | 362 | 151 | 221 | 107 (0.00% weighted) | 920 | 142 | 0 (0) | 0 (0) |

Functions that no call reaches at the fixed point: 0, with 0 rows.

| results of the unit's functions: 590 that return an integer or an address | shown | fixed point |
| --- | ---: | ---: |
| the same integer or null | 22 | 25 |
| the same function | 0 | 0 |
| the same address of data | 0 | 0 |
| 2 to 4 integers | 33 | 116 |
| a range | 28 | 72 |
| 2 to 4 symbols | 0 | 1 |
| a non-null address | 0 | 3 |
| nothing | 507 | 373 |

Comparisons of such a call's result: 2425 (6856564 weighted); something is known of it at 232 (1310245) shown, 1714 (5214028) fixed point.
