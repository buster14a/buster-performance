
## sqlite3.pre

| | count | weighted |
| --- | ---: | ---: |
| functions with code | 2543 | |
| static | 2276 | |
| address taken | 337 | |
| variadic | 12 | |
| **inner: all calls in the unit** | 1927 | |
| of these, with one call | 610 | |
| rows | 241885 | 9997624 |
| rows of inner functions | 205464 | 9079896 |
| rows of those with one call | 69798 | 1122510 |
| rows on objects that #6315 takes apart | 140 | 2435 |
| calls | 13090 | 372226 |
| calls of a function of the unit | 12189 | 360399 |
| calls of an inner function | 10217 | 335405 |
| calls through a pointer | 253 | 4132 |

| parameters of inner functions: 4757, of which 1406 in functions with one call | shown, several calls | shown, one call | fixed point, several calls | fixed point, one call |
| --- | ---: | ---: | ---: | ---: |
| the same integer or null | 16 | 14 | 23 | 16 |
| the same floating constant | 0 | 0 | 0 | 0 |
| the same function | 0 | 4 | 0 | 4 |
| the same address of data | 0 | 4 | 0 | 4 |
| 2 to 4 integers | 104 | 0 | 141 | 18 |
| a range | 52 | 25 | 99 | 40 |
| 2 to 4 symbols | 12 | 0 | 14 | 0 |
| a non-null address | 131 | 79 | 216 | 110 |
| nothing | 3033 | 1276 | 2855 | 1210 |
| a structure | 3 | 4 | 3 | 4 |

Fields of passed structures that are the same constant at every call: 0 shown, 0 fixed point.
Arguments of calls of inner functions: 25869 (990489 weighted). Needn't be passed: 70 (268) shown, 89 (287) fixed point.

| part | bound | rows gone | weighted | in dead blocks | folded | unused | branches | memory | calls | on #6315's objects | in functions with one call | functions | pointer calls direct (weighted) | to at most 56 rows |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| constants | shown | 48 (0.02%) | 0.00% | 0 | 48 | 0 | 1 | 0 | 0 | 0 (0.00% weighted) | 24 | 23 | 0 (0) | 0 (0) |
| constants | fixed point | 53 (0.02%) | 0.00% | 0 | 53 | 0 | 1 | 0 | 0 | 0 (0.00% weighted) | 26 | 27 | 0 (0) | 0 (0) |
| callbacks | shown | 4 (0.00%) | 0.00% | 0 | 4 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 4 | 4 | 1 (10) | 1 (10) |
| callbacks | fixed point | 4 (0.00%) | 0.00% | 0 | 4 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 4 | 4 | 1 (10) | 1 (10) |
| addresses of data | shown | 4 (0.00%) | 0.00% | 0 | 4 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 4 | 3 | 0 (0) | 0 (0) |
| addresses of data | fixed point | 4 (0.00%) | 0.00% | 0 | 4 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 4 | 3 | 0 (0) | 0 (0) |
| small ranges | shown | 0 (0.00%) | 0.00% | 0 | 0 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 0 | 0 | 0 (0) | 0 (0) |
| small ranges | fixed point | 0 (0.00%) | 0.00% | 0 | 0 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 0 | 0 | 0 (0) | 0 (0) |
| non-null | shown | 0 (0.00%) | 0.00% | 0 | 0 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 0 | 0 | 0 (0) | 0 (0) |
| non-null | fixed point | 0 (0.00%) | 0.00% | 0 | 0 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 0 | 0 | 0 (0) | 0 (0) |
| returned facts | shown | 19 (0.01%) | 0.00% | 0 | 19 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 12 | 6 | 0 (0) | 0 (0) |
| returned facts | fixed point | 19 (0.01%) | 0.00% | 0 | 19 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 12 | 6 | 0 (0) | 0 (0) |
| all together | shown | 75 (0.03%) | 0.00% | 0 | 75 | 0 | 1 | 0 | 0 | 0 (0.00% weighted) | 44 | 33 | 1 (10) | 1 (10) |
| all together | fixed point | 80 (0.03%) | 0.00% | 0 | 80 | 0 | 1 | 0 | 0 | 0 (0.00% weighted) | 46 | 37 | 1 (10) | 1 (10) |
| all, and fields of structures passed | shown | 75 (0.03%) | 0.00% | 0 | 75 | 0 | 1 | 0 | 0 | 0 (0.00% weighted) | 44 | 33 | 1 (10) | 1 (10) |
| all, and fields of structures passed | fixed point | 80 (0.03%) | 0.00% | 0 | 80 | 0 | 1 | 0 | 0 | 0 (0.00% weighted) | 46 | 37 | 1 (10) | 1 (10) |
| ceiling: no pointer parameter is null | shown | 3975 (1.64%) | 0.17% | 2195 | 1745 | 35 | 654 | 201 | 184 | 0 (0.00% weighted) | 470 | 365 | 0 (0) | 0 (0) |
| ceiling: no pointer parameter is null | fixed point | 3975 (1.64%) | 0.17% | 2195 | 1745 | 35 | 654 | 201 | 184 | 0 (0.00% weighted) | 470 | 365 | 0 (0) | 0 (0) |

Functions that no call reaches at the fixed point: 0, with 0 rows.

| results of the unit's functions: 1610 that return an integer or an address | shown | fixed point |
| --- | ---: | ---: |
| the same integer or null | 103 | 107 |
| the same function | 0 | 0 |
| the same address of data | 8 | 8 |
| 2 to 4 integers | 201 | 302 |
| a range | 92 | 181 |
| 2 to 4 symbols | 2 | 3 |
| a non-null address | 0 | 1 |
| nothing | 1204 | 1008 |

Comparisons of such a call's result: 2822 (89186 weighted); something is known of it at 508 (18292) shown, 1020 (47523) fixed point.
