
## lnk.post

| | count | weighted |
| --- | ---: | ---: |
| functions with code | 844 | |
| static | 820 | |
| address taken | 93 | |
| variadic | 18 | |
| **inner: all calls in the unit** | 709 | |
| of these, with one call | 231 | |
| rows | 355988 | 707272589 |
| rows of inner functions | 287075 | 545652866 |
| rows of those with one call | 171590 | 424481459 |
| rows on objects that #6315 takes apart | 46390 | 68606680 |
| calls | 8983 | 9745786 |
| calls of a function of the unit | 8032 | 9191290 |
| calls of an inner function | 7260 | 9015585 |
| calls through a pointer | 71 | 149021 |

| parameters of inner functions: 2059, of which 701 in functions with one call | shown, several calls | shown, one call | fixed point, several calls | fixed point, one call |
| --- | ---: | ---: | ---: | ---: |
| the same integer or null | 44 | 37 | 46 | 36 |
| the same floating constant | 0 | 0 | 0 | 0 |
| the same function | 0 | 2 | 0 | 2 |
| the same address of data | 1 | 4 | 1 | 4 |
| 2 to 4 integers | 39 | 0 | 48 | 3 |
| a range | 8 | 10 | 23 | 15 |
| 2 to 4 symbols | 3 | 0 | 4 | 0 |
| a non-null address | 79 | 42 | 97 | 45 |
| nothing | 884 | 478 | 839 | 468 |
| a structure | 300 | 128 | 300 | 128 |

Fields of passed structures that are the same constant at every call: 15 shown, 17 fixed point.
Arguments of calls of inner functions: 20119 (23720800 weighted). Needn't be passed: 272 (176015) shown, 278 (176039) fixed point.

| part | bound | rows gone | weighted | in dead blocks | folded | unused | branches | memory | calls | on #6315's objects | in functions with one call | functions | pointer calls direct (weighted) | to at most 56 rows |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| constants | shown | 1258 (0.35%) | 0.00% | 901 | 345 | 12 | 91 | 175 | 23 | 130 (0.00% weighted) | 209 | 57 | 0 (0) | 0 (0) |
| constants | fixed point | 1307 (0.37%) | 0.00% | 930 | 365 | 12 | 97 | 180 | 23 | 130 (0.00% weighted) | 248 | 59 | 0 (0) | 0 (0) |
| callbacks | shown | 35 (0.01%) | 0.00% | 23 | 12 | 0 | 6 | 3 | 2 | 0 (0.00% weighted) | 35 | 2 | 1 (10) | 1 (10) |
| callbacks | fixed point | 35 (0.01%) | 0.00% | 23 | 12 | 0 | 6 | 3 | 2 | 0 (0.00% weighted) | 35 | 2 | 1 (10) | 1 (10) |
| addresses of data | shown | 28 (0.01%) | 0.00% | 0 | 28 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 1 | 2 | 0 (0) | 0 (0) |
| addresses of data | fixed point | 29 (0.01%) | 0.00% | 0 | 29 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 2 | 3 | 0 (0) | 0 (0) |
| small ranges | shown | 45 (0.01%) | 0.00% | 13 | 32 | 0 | 8 | 0 | 1 | 0 (0.00% weighted) | 0 | 4 | 0 (0) | 0 (0) |
| small ranges | fixed point | 92 (0.03%) | 0.00% | 39 | 53 | 0 | 13 | 9 | 1 | 12 (0.00% weighted) | 23 | 8 | 0 (0) | 0 (0) |
| non-null | shown | 40 (0.01%) | 0.00% | 2 | 38 | 0 | 11 | 0 | 0 | 0 (0.00% weighted) | 18 | 10 | 0 (0) | 0 (0) |
| non-null | fixed point | 43 (0.01%) | 0.00% | 2 | 41 | 0 | 12 | 0 | 0 | 0 (0.00% weighted) | 18 | 11 | 0 (0) | 0 (0) |
| returned facts | shown | 38 (0.01%) | 0.00% | 4 | 34 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 30 | 4 | 0 (0) | 0 (0) |
| returned facts | fixed point | 83 (0.02%) | 0.00% | 13 | 70 | 0 | 8 | 0 | 1 | 0 (0.00% weighted) | 68 | 8 | 0 (0) | 0 (0) |
| all together | shown | 1560 (0.44%) | 0.00% | 1027 | 521 | 12 | 127 | 182 | 32 | 130 (0.00% weighted) | 295 | 73 | 1 (10) | 1 (10) |
| all together | fixed point | 1995 (0.56%) | 0.01% | 1381 | 602 | 12 | 162 | 219 | 34 | 142 (0.00% weighted) | 665 | 85 | 1 (10) | 1 (10) |
| all, and fields of structures passed | shown | 1618 (0.45%) | 0.00% | 1061 | 538 | 19 | 132 | 195 | 35 | 150 (0.00% weighted) | 338 | 74 | 1 (10) | 1 (10) |
| all, and fields of structures passed | fixed point | 2053 (0.58%) | 0.01% | 1415 | 619 | 19 | 167 | 232 | 37 | 162 (0.00% weighted) | 708 | 86 | 1 (10) | 1 (10) |
| ceiling: no pointer parameter is null | shown | 903 (0.25%) | 0.00% | 449 | 444 | 10 | 152 | 82 | 16 | 44 (0.00% weighted) | 169 | 57 | 0 (0) | 0 (0) |
| ceiling: no pointer parameter is null | fixed point | 903 (0.25%) | 0.00% | 449 | 444 | 10 | 152 | 82 | 16 | 44 (0.00% weighted) | 169 | 57 | 0 (0) | 0 (0) |

Functions that no call reaches at the fixed point: 2, with 356 rows.

| results of the unit's functions: 386 that return an integer or an address | shown | fixed point |
| --- | ---: | ---: |
| the same integer or null | 3 | 6 |
| the same function | 0 | 0 |
| the same address of data | 2 | 2 |
| 2 to 4 integers | 41 | 76 |
| a range | 35 | 67 |
| 2 to 4 symbols | 0 | 0 |
| a non-null address | 0 | 0 |
| nothing | 305 | 235 |

Comparisons of such a call's result: 2567 (7621319 weighted); something is known of it at 820 (2833948) shown, 1720 (4637674) fixed point.
