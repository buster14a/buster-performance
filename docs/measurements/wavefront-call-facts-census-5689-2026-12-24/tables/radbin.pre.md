
## radbin.pre

| | count | weighted |
| --- | ---: | ---: |
| functions with code | 528 | |
| static | 522 | |
| address taken | 9 | |
| variadic | 5 | |
| **inner: all calls in the unit** | 508 | |
| of these, with one call | 201 | |
| rows | 147804 | 373371801 |
| rows of inner functions | 138859 | 371322754 |
| rows of those with one call | 110144 | 370380908 |
| rows on objects that #6315 takes apart | 7043 | 5797049 |
| calls | 6663 | 9098094 |
| calls of a function of the unit | 6262 | 8850202 |
| calls of an inner function | 5870 | 8360336 |
| calls through a pointer | 18 | 945 |

| parameters of inner functions: 1174, of which 465 in functions with one call | shown, several calls | shown, one call | fixed point, several calls | fixed point, one call |
| --- | ---: | ---: | ---: | ---: |
| the same integer or null | 21 | 15 | 21 | 25 |
| the same floating constant | 0 | 0 | 0 | 0 |
| the same function | 0 | 5 | 2 | 7 |
| the same address of data | 0 | 1 | 0 | 7 |
| 2 to 4 integers | 18 | 0 | 29 | 13 |
| a range | 7 | 1 | 10 | 7 |
| 2 to 4 symbols | 0 | 0 | 0 | 0 |
| a non-null address | 48 | 34 | 66 | 47 |
| nothing | 498 | 340 | 464 | 290 |
| a structure | 117 | 69 | 117 | 69 |

Fields of passed structures that are the same constant at every call: 0 shown, 0 fixed point.
Arguments of calls of inner functions: 13066 (19916386 weighted). Needn't be passed: 94 (209326) shown, 116 (209366) fixed point.

| part | bound | rows gone | weighted | in dead blocks | folded | unused | branches | memory | calls | on #6315's objects | in functions with one call | functions | pointer calls direct (weighted) | to at most 56 rows |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| constants | shown | 353 (0.24%) | 0.00% | 159 | 194 | 0 | 39 | 15 | 7 | 6 (0.00% weighted) | 170 | 30 | 0 (0) | 0 (0) |
| constants | fixed point | 464 (0.31%) | 0.00% | 193 | 271 | 0 | 49 | 17 | 11 | 8 (0.00% weighted) | 281 | 38 | 0 (0) | 0 (0) |
| callbacks | shown | 5 (0.00%) | 0.00% | 0 | 5 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 5 | 3 | 2 (2) | 1 (1) |
| callbacks | fixed point | 9 (0.01%) | 0.00% | 0 | 9 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 7 | 5 | 5 (23) | 4 (22) |
| addresses of data | shown | 1 (0.00%) | 0.00% | 0 | 1 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 1 | 1 | 0 (0) | 0 (0) |
| addresses of data | fixed point | 58 (0.04%) | 0.00% | 3 | 55 | 0 | 3 | 0 | 0 | 0 (0.00% weighted) | 58 | 7 | 0 (0) | 0 (0) |
| small ranges | shown | 33 (0.02%) | 0.00% | 7 | 26 | 0 | 6 | 0 | 0 | 0 (0.00% weighted) | 0 | 4 | 0 (0) | 0 (0) |
| small ranges | fixed point | 130 (0.09%) | 0.00% | 72 | 58 | 0 | 13 | 0 | 2 | 0 (0.00% weighted) | 79 | 16 | 0 (0) | 0 (0) |
| non-null | shown | 15 (0.01%) | 0.00% | 0 | 15 | 0 | 5 | 0 | 0 | 0 (0.00% weighted) | 6 | 5 | 0 (0) | 0 (0) |
| non-null | fixed point | 21 (0.01%) | 0.00% | 0 | 21 | 0 | 7 | 0 | 0 | 0 (0.00% weighted) | 6 | 7 | 0 (0) | 0 (0) |
| returned facts | shown | 16 (0.01%) | 0.00% | 0 | 16 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 0 | 1 | 0 (0) | 0 (0) |
| returned facts | fixed point | 50 (0.03%) | 0.00% | 4 | 46 | 0 | 6 | 0 | 0 | 0 (0.00% weighted) | 33 | 4 | 0 (0) | 0 (0) |
| all together | shown | 423 (0.29%) | 0.00% | 166 | 257 | 0 | 50 | 15 | 7 | 6 (0.00% weighted) | 182 | 42 | 2 (2) | 1 (1) |
| all together | fixed point | 732 (0.50%) | 0.00% | 278 | 454 | 0 | 78 | 17 | 14 | 8 (0.00% weighted) | 456 | 71 | 5 (23) | 4 (22) |
| all, and fields of structures passed | shown | 423 (0.29%) | 0.00% | 166 | 257 | 0 | 50 | 15 | 7 | 6 (0.00% weighted) | 182 | 42 | 2 (2) | 1 (1) |
| all, and fields of structures passed | fixed point | 732 (0.50%) | 0.00% | 278 | 454 | 0 | 78 | 17 | 14 | 8 (0.00% weighted) | 456 | 71 | 5 (23) | 4 (22) |
| ceiling: no pointer parameter is null | shown | 192 (0.13%) | 0.00% | 18 | 174 | 0 | 52 | 2 | 1 | 0 (0.00% weighted) | 47 | 29 | 0 (0) | 0 (0) |
| ceiling: no pointer parameter is null | fixed point | 192 (0.13%) | 0.00% | 18 | 174 | 0 | 52 | 2 | 1 | 0 (0.00% weighted) | 47 | 29 | 0 (0) | 0 (0) |

Functions that no call reaches at the fixed point: 1, with 9 rows.

| results of the unit's functions: 299 that return an integer or an address | shown | fixed point |
| --- | ---: | ---: |
| the same integer or null | 3 | 3 |
| the same function | 0 | 0 |
| the same address of data | 1 | 1 |
| 2 to 4 integers | 4 | 32 |
| a range | 21 | 50 |
| 2 to 4 symbols | 0 | 3 |
| a non-null address | 0 | 1 |
| nothing | 270 | 209 |

Comparisons of such a call's result: 797 (2515514 weighted); something is known of it at 193 (1574140) shown, 641 (2312255) fixed point.
