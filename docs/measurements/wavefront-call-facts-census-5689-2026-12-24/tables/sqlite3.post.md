
## sqlite3.post

| | count | weighted |
| --- | ---: | ---: |
| functions with code | 1702 | |
| static | 1435 | |
| address taken | 337 | |
| variadic | 12 | |
| **inner: all calls in the unit** | 1086 | |
| of these, with one call | 253 | |
| rows | 278466 | 17391246 |
| rows of inner functions | 232864 | 15492085 |
| rows of those with one call | 71122 | 1871797 |
| rows on objects that #6315 takes apart | 676 | 14320 |
| calls | 11585 | 408179 |
| calls of a function of the unit | 10252 | 381070 |
| calls of an inner function | 8627 | 359987 |
| calls through a pointer | 488 | 6716 |

| parameters of inner functions: 3142, of which 715 in functions with one call | shown, several calls | shown, one call | fixed point, several calls | fixed point, one call |
| --- | ---: | ---: | ---: | ---: |
| the same integer or null | 11 | 3 | 16 | 3 |
| the same floating constant | 0 | 0 | 0 | 0 |
| the same function | 0 | 2 | 0 | 2 |
| the same address of data | 0 | 2 | 0 | 2 |
| 2 to 4 integers | 84 | 0 | 110 | 9 |
| a range | 43 | 13 | 77 | 21 |
| 2 to 4 symbols | 6 | 0 | 8 | 0 |
| a non-null address | 97 | 47 | 157 | 65 |
| nothing | 2183 | 646 | 2056 | 611 |
| a structure | 3 | 2 | 3 | 2 |

Fields of passed structures that are the same constant at every call: 0 shown, 0 fixed point.
Arguments of calls of inner functions: 24863 (1155020 weighted). Needn't be passed: 39 (201) shown, 56 (1217) fixed point.

| part | bound | rows gone | weighted | in dead blocks | folded | unused | branches | memory | calls | on #6315's objects | in functions with one call | functions | pointer calls direct (weighted) | to at most 56 rows |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| constants | shown | 42 (0.02%) | 0.00% | 10 | 29 | 3 | 1 | 5 | 0 | 0 (0.00% weighted) | 7 | 7 | 0 (0) | 0 (0) |
| constants | fixed point | 45 (0.02%) | 0.00% | 10 | 32 | 3 | 1 | 5 | 0 | 0 (0.00% weighted) | 7 | 9 | 0 (0) | 0 (0) |
| callbacks | shown | 2 (0.00%) | 0.00% | 0 | 2 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 2 | 2 | 1 (10) | 0 (0) |
| callbacks | fixed point | 2 (0.00%) | 0.00% | 0 | 2 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 2 | 2 | 1 (10) | 0 (0) |
| addresses of data | shown | 2 (0.00%) | 0.00% | 0 | 2 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 2 | 1 | 0 (0) | 0 (0) |
| addresses of data | fixed point | 2 (0.00%) | 0.00% | 0 | 2 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 2 | 1 | 0 (0) | 0 (0) |
| small ranges | shown | 0 (0.00%) | 0.00% | 0 | 0 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 0 | 0 | 0 (0) | 0 (0) |
| small ranges | fixed point | 0 (0.00%) | 0.00% | 0 | 0 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 0 | 0 | 0 (0) | 0 (0) |
| non-null | shown | 6 (0.00%) | 0.00% | 0 | 6 | 0 | 2 | 0 | 0 | 0 (0.00% weighted) | 0 | 2 | 0 (0) | 0 (0) |
| non-null | fixed point | 6 (0.00%) | 0.00% | 0 | 6 | 0 | 2 | 0 | 0 | 0 (0.00% weighted) | 0 | 2 | 0 (0) | 0 (0) |
| returned facts | shown | 0 (0.00%) | 0.00% | 0 | 0 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 0 | 0 | 0 (0) | 0 (0) |
| returned facts | fixed point | 0 (0.00%) | 0.00% | 0 | 0 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 0 | 0 | 0 (0) | 0 (0) |
| all together | shown | 52 (0.02%) | 0.00% | 10 | 39 | 3 | 3 | 5 | 0 | 0 (0.00% weighted) | 11 | 11 | 1 (10) | 0 (0) |
| all together | fixed point | 55 (0.02%) | 0.00% | 10 | 42 | 3 | 3 | 5 | 0 | 0 (0.00% weighted) | 11 | 13 | 1 (10) | 0 (0) |
| all, and fields of structures passed | shown | 52 (0.02%) | 0.00% | 10 | 39 | 3 | 3 | 5 | 0 | 0 (0.00% weighted) | 11 | 11 | 1 (10) | 0 (0) |
| all, and fields of structures passed | fixed point | 55 (0.02%) | 0.00% | 10 | 42 | 3 | 3 | 5 | 0 | 0 (0.00% weighted) | 11 | 13 | 1 (10) | 0 (0) |
| ceiling: no pointer parameter is null | shown | 4966 (1.78%) | 0.12% | 2943 | 1989 | 34 | 781 | 324 | 177 | 0 (0.00% weighted) | 652 | 364 | 0 (0) | 0 (0) |
| ceiling: no pointer parameter is null | fixed point | 4966 (1.78%) | 0.12% | 2943 | 1989 | 34 | 781 | 324 | 177 | 0 (0.00% weighted) | 652 | 364 | 0 (0) | 0 (0) |

Functions that no call reaches at the fixed point: 0, with 0 rows.

| results of the unit's functions: 1084 that return an integer or an address | shown | fixed point |
| --- | ---: | ---: |
| the same integer or null | 86 | 90 |
| the same function | 0 | 0 |
| the same address of data | 7 | 7 |
| 2 to 4 integers | 151 | 240 |
| a range | 35 | 70 |
| 2 to 4 symbols | 1 | 1 |
| a non-null address | 0 | 0 |
| nothing | 804 | 676 |

Comparisons of such a call's result: 2342 (95051 weighted); something is known of it at 305 (10871) shown, 654 (29148) fixed point.
