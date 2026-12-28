### GCC torture execute slice (opt-in)

GCC 13.2.0, 1680 programs, 6 compilers; original and patched results are kept separately.

| Compiler | Kind | pass | fails | refused | not-c17-or-gnu-only | reference-fails | expected-fails | unexpected-pass | abnormal | harness-error | Total |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `parent-cc` | driver | 560 | 8 | 1110 | 1 | 1 | 0 | 0 | 0 | 0 | 1680 |
| `parent-opt` | driver | 571 | 15 | 1092 | 1 | 1 | 0 | 0 | 0 | 0 | 1680 |
| `buster-cc` | driver | 560 | 8 | 1110 | 1 | 1 | 0 | 0 | 0 | 0 | 1680 |
| `buster-opt` | driver | 571 | 15 | 1092 | 1 | 1 | 0 | 0 | 0 | 0 | 1680 |
| `clang` | reference | 1610 | 16 | 53 | 1 | 0 | 0 | 0 | 0 | 0 | 1680 |
| `gcc` | reference | 1675 | 0 | 4 | 1 | 0 | 0 | 0 | 0 | 0 | 1680 |

| Compiler | original pass | patched pass | original refused | patched pass after refusal | expected failures | unexpected passes | abnormal original | harness errors original |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `parent-cc` | 560 | 1558 | 1111 | 998 | 0 | 0 | 0 | 0 |
| `parent-opt` | 571 | 1537 | 1093 | 966 | 0 | 0 | 0 | 0 |
| `buster-cc` | 560 | 1558 | 1111 | 998 | 0 | 0 | 0 | 0 |
| `buster-opt` | 571 | 1537 | 1093 | 966 | 0 | 0 | 0 | 0 |
| `clang` | 1610 | 1619 | 53 | 9 | 0 | 0 | 0 | 0 |
| `gcc` | 1675 | 1675 | 4 | 0 | 0 | 0 | 0 | 0 |

| Compiler | expect run | expect compile-xfail | expect run-xfail | expect unsupported | 
| --- | ---: | ---: | ---: | ---: |
| `parent-cc` | 1679 | 0 | 0 | 1 |
| `parent-opt` | 1679 | 0 | 0 | 1 |
| `buster-cc` | 1679 | 0 | 0 | 1 |
| `buster-opt` | 1679 | 0 | 0 | 1 |
| `clang` | 1679 | 0 | 0 | 1 |
| `gcc` | 1679 | 0 | 0 | 1 |
