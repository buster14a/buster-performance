
## radbin.post

| | count | weighted |
| --- | ---: | ---: |
| functions with code | 288 | |
| static | 282 | |
| address taken | 5 | |
| variadic | 5 | |
| **inner: all calls in the unit** | 272 | |
| of these, with one call | 89 | |
| rows | 159870 | 400426059 |
| rows of inner functions | 148477 | 396601960 |
| rows of those with one call | 113587 | 395228221 |
| rows on objects that #6315 takes apart | 16846 | 20283019 |
| calls | 4160 | 6353939 |
| calls of a function of the unit | 3598 | 5830738 |
| calls of an inner function | 3207 | 5320866 |
| calls through a pointer | 13 | 922 |

| parameters of inner functions: 744, of which 234 in functions with one call | shown, several calls | shown, one call | fixed point, several calls | fixed point, one call |
| --- | ---: | ---: | ---: | ---: |
| the same integer or null | 19 | 8 | 19 | 8 |
| the same floating constant | 0 | 0 | 0 | 0 |
| the same function | 0 | 0 | 0 | 0 |
| the same address of data | 0 | 2 | 0 | 2 |
| 2 to 4 integers | 12 | 0 | 19 | 5 |
| a range | 5 | 0 | 8 | 2 |
| 2 to 4 symbols | 0 | 0 | 0 | 0 |
| a non-null address | 42 | 21 | 52 | 25 |
| nothing | 339 | 164 | 319 | 153 |
| a structure | 93 | 39 | 93 | 39 |

Fields of passed structures that are the same constant at every call: 0 shown, 0 fixed point.
Arguments of calls of inner functions: 9456 (16275120 weighted). Needn't be passed: 86 (270338) shown, 86 (270338) fixed point.

| part | bound | rows gone | weighted | in dead blocks | folded | unused | branches | memory | calls | on #6315's objects | in functions with one call | functions | pointer calls direct (weighted) | to at most 56 rows |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| constants | shown | 386 (0.24%) | 0.00% | 221 | 165 | 0 | 39 | 23 | 6 | 20 (0.00% weighted) | 57 | 21 | 0 (0) | 0 (0) |
| constants | fixed point | 386 (0.24%) | 0.00% | 221 | 165 | 0 | 39 | 23 | 6 | 20 (0.00% weighted) | 57 | 21 | 0 (0) | 0 (0) |
| callbacks | shown | 0 (0.00%) | 0.00% | 0 | 0 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 0 | 0 | 0 (0) | 0 (0) |
| callbacks | fixed point | 0 (0.00%) | 0.00% | 0 | 0 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 0 | 0 | 0 (0) | 0 (0) |
| addresses of data | shown | 7 (0.00%) | 0.00% | 0 | 7 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 7 | 1 | 0 (0) | 0 (0) |
| addresses of data | fixed point | 7 (0.00%) | 0.00% | 0 | 7 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 7 | 1 | 0 (0) | 0 (0) |
| small ranges | shown | 16 (0.01%) | 0.00% | 6 | 10 | 0 | 2 | 0 | 0 | 0 (0.00% weighted) | 0 | 1 | 0 (0) | 0 (0) |
| small ranges | fixed point | 72 (0.05%) | 0.00% | 41 | 31 | 0 | 11 | 0 | 0 | 0 (0.00% weighted) | 8 | 5 | 0 (0) | 0 (0) |
| non-null | shown | 12 (0.01%) | 0.00% | 0 | 12 | 0 | 4 | 0 | 0 | 0 (0.00% weighted) | 0 | 4 | 0 (0) | 0 (0) |
| non-null | fixed point | 18 (0.01%) | 0.00% | 0 | 18 | 0 | 6 | 0 | 0 | 0 (0.00% weighted) | 0 | 6 | 0 (0) | 0 (0) |
| returned facts | shown | 0 (0.00%) | 0.00% | 0 | 0 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 0 | 0 | 0 (0) | 0 (0) |
| returned facts | fixed point | 34 (0.02%) | 0.00% | 4 | 30 | 0 | 6 | 0 | 0 | 0 (0.00% weighted) | 22 | 3 | 0 (0) | 0 (0) |
| all together | shown | 421 (0.26%) | 0.00% | 227 | 194 | 0 | 45 | 23 | 6 | 20 (0.00% weighted) | 64 | 26 | 0 (0) | 0 (0) |
| all together | fixed point | 538 (0.34%) | 0.00% | 287 | 251 | 0 | 64 | 23 | 6 | 20 (0.00% weighted) | 94 | 35 | 0 (0) | 0 (0) |
| all, and fields of structures passed | shown | 421 (0.26%) | 0.00% | 227 | 194 | 0 | 45 | 23 | 6 | 20 (0.00% weighted) | 64 | 26 | 0 (0) | 0 (0) |
| all, and fields of structures passed | fixed point | 538 (0.34%) | 0.00% | 287 | 251 | 0 | 64 | 23 | 6 | 20 (0.00% weighted) | 94 | 35 | 0 (0) | 0 (0) |
| ceiling: no pointer parameter is null | shown | 147 (0.09%) | 0.00% | 15 | 132 | 0 | 39 | 2 | 1 | 0 (0.00% weighted) | 8 | 17 | 0 (0) | 0 (0) |
| ceiling: no pointer parameter is null | fixed point | 147 (0.09%) | 0.00% | 15 | 132 | 0 | 39 | 2 | 1 | 0 (0.00% weighted) | 8 | 17 | 0 (0) | 0 (0) |

Functions that no call reaches at the fixed point: 1, with 25 rows.

| results of the unit's functions: 145 that return an integer or an address | shown | fixed point |
| --- | ---: | ---: |
| the same integer or null | 2 | 2 |
| the same function | 0 | 0 |
| the same address of data | 0 | 0 |
| 2 to 4 integers | 3 | 12 |
| a range | 4 | 22 |
| 2 to 4 symbols | 0 | 1 |
| a non-null address | 0 | 1 |
| nothing | 136 | 107 |

Comparisons of such a call's result: 602 (1611350 weighted); something is known of it at 71 (680012) shown, 512 (1421594) fixed point.
