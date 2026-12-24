
## lnk.pre

| | count | weighted |
| --- | ---: | ---: |
| functions with code | 1522 | |
| static | 1498 | |
| address taken | 101 | |
| variadic | 18 | |
| **inner: all calls in the unit** | 1379 | |
| of these, with one call | 563 | |
| rows | 322825 | 659441245 |
| rows of inner functions | 263417 | 514362740 |
| rows of those with one call | 157361 | 387172139 |
| rows on objects that #6315 takes apart | 22363 | 13550038 |
| calls | 12626 | 14180705 |
| calls of a function of the unit | 11938 | 13834777 |
| calls of an inner function | 11136 | 13279602 |
| calls through a pointer | 82 | 149077 |

| parameters of inner functions: 3434, of which 1415 in functions with one call | shown, several calls | shown, one call | fixed point, several calls | fixed point, one call |
| --- | ---: | ---: | ---: | ---: |
| the same integer or null | 53 | 54 | 58 | 70 |
| the same floating constant | 0 | 0 | 0 | 0 |
| the same function | 0 | 11 | 8 | 11 |
| the same address of data | 1 | 1 | 2 | 2 |
| 2 to 4 integers | 49 | 0 | 69 | 22 |
| a range | 20 | 20 | 41 | 34 |
| 2 to 4 symbols | 5 | 0 | 6 | 0 |
| a non-null address | 105 | 72 | 133 | 96 |
| nothing | 1379 | 993 | 1295 | 916 |
| a structure | 407 | 264 | 407 | 264 |

Fields of passed structures that are the same constant at every call: 15 shown, 22 fixed point.
Arguments of calls of inner functions: 25510 (29899102 weighted). Needn't be passed: 260 (175931) shown, 318 (176025) fixed point.

| part | bound | rows gone | weighted | in dead blocks | folded | unused | branches | memory | calls | on #6315's objects | in functions with one call | functions | pointer calls direct (weighted) | to at most 56 rows |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| constants | shown | 617 (0.19%) | 0.00% | 230 | 377 | 10 | 61 | 20 | 12 | 3 (0.00% weighted) | 346 | 83 | 0 (0) | 0 (0) |
| constants | fixed point | 880 (0.27%) | 0.00% | 414 | 456 | 10 | 84 | 55 | 29 | 23 (0.00% weighted) | 462 | 98 | 0 (0) | 0 (0) |
| callbacks | shown | 44 (0.01%) | 0.00% | 23 | 21 | 0 | 6 | 3 | 2 | 0 (0.00% weighted) | 44 | 6 | 3 (12) | 1 (10) |
| callbacks | fixed point | 52 (0.02%) | 0.00% | 23 | 29 | 0 | 6 | 3 | 2 | 0 (0.00% weighted) | 44 | 10 | 9 (54) | 7 (52) |
| addresses of data | shown | 28 (0.01%) | 0.00% | 0 | 28 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 1 | 2 | 0 (0) | 0 (0) |
| addresses of data | fixed point | 32 (0.01%) | 0.00% | 0 | 32 | 0 | 0 | 0 | 0 | 0 (0.00% weighted) | 2 | 4 | 0 (0) | 0 (0) |
| small ranges | shown | 39 (0.01%) | 0.00% | 8 | 31 | 0 | 7 | 0 | 0 | 0 (0.00% weighted) | 0 | 5 | 0 (0) | 0 (0) |
| small ranges | fixed point | 178 (0.06%) | 0.00% | 93 | 85 | 0 | 20 | 0 | 4 | 0 (0.00% weighted) | 109 | 22 | 0 (0) | 0 (0) |
| non-null | shown | 47 (0.01%) | 0.00% | 2 | 45 | 0 | 14 | 0 | 0 | 0 (0.00% weighted) | 30 | 13 | 0 (0) | 0 (0) |
| non-null | fixed point | 58 (0.02%) | 0.00% | 2 | 56 | 0 | 17 | 0 | 0 | 0 (0.00% weighted) | 38 | 18 | 0 (0) | 0 (0) |
| returned facts | shown | 101 (0.03%) | 0.00% | 36 | 65 | 0 | 8 | 6 | 6 | 2 (0.00% weighted) | 40 | 14 | 0 (0) | 0 (0) |
| returned facts | fixed point | 268 (0.08%) | 0.00% | 133 | 135 | 0 | 30 | 16 | 11 | 5 (0.00% weighted) | 91 | 21 | 0 (0) | 0 (0) |
| all together | shown | 878 (0.27%) | 0.00% | 299 | 569 | 10 | 97 | 29 | 20 | 5 (0.00% weighted) | 463 | 117 | 3 (12) | 1 (10) |
| all together | fixed point | 1533 (0.47%) | 0.00% | 704 | 819 | 10 | 161 | 79 | 49 | 28 (0.00% weighted) | 811 | 163 | 9 (54) | 7 (52) |
| all, and fields of structures passed | shown | 878 (0.27%) | 0.00% | 299 | 569 | 10 | 97 | 29 | 20 | 5 (0.00% weighted) | 463 | 117 | 3 (12) | 1 (10) |
| all, and fields of structures passed | fixed point | 1551 (0.48%) | 0.00% | 718 | 823 | 10 | 163 | 83 | 50 | 33 (0.00% weighted) | 818 | 165 | 9 (54) | 7 (52) |
| ceiling: no pointer parameter is null | shown | 809 (0.25%) | 0.00% | 353 | 448 | 8 | 150 | 56 | 22 | 19 (0.00% weighted) | 198 | 77 | 0 (0) | 0 (0) |
| ceiling: no pointer parameter is null | fixed point | 809 (0.25%) | 0.00% | 353 | 448 | 8 | 150 | 56 | 22 | 19 (0.00% weighted) | 198 | 77 | 0 (0) | 0 (0) |

Functions that no call reaches at the fixed point: 1, with 11 rows.

| results of the unit's functions: 800 that return an integer or an address | shown | fixed point |
| --- | ---: | ---: |
| the same integer or null | 14 | 22 |
| the same function | 0 | 0 |
| the same address of data | 5 | 5 |
| 2 to 4 integers | 53 | 129 |
| a range | 92 | 150 |
| 2 to 4 symbols | 0 | 1 |
| a non-null address | 1 | 0 |
| nothing | 635 | 493 |

Comparisons of such a call's result: 3711 (11497692 weighted); something is known of it at 1391 (5298512) shown, 2722 (8464648) fixed point.
