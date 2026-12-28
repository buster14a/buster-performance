### GCC torture execute slice (opt-in)

GCC 13.2.0, 1680 programs, 6 compilers; original and patched results are kept separately.

| Compiler | Kind | pass | fails | refused | not-c17-or-gnu-only | reference-fails | expected-fails | unexpected-pass | abnormal | harness-error | Total |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `parent-cc` | driver | 900 | 13 | 765 | 1 | 1 | 0 | 0 | 0 | 0 | 1680 |
| `parent-opt` | driver | 898 | 20 | 760 | 1 | 1 | 0 | 0 | 0 | 0 | 1680 |
| `buster-cc` | driver | 900 | 13 | 765 | 1 | 1 | 0 | 0 | 0 | 0 | 1680 |
| `buster-opt` | driver | 898 | 20 | 760 | 1 | 1 | 0 | 0 | 0 | 0 | 1680 |
| `clang` | reference | 1610 | 16 | 53 | 1 | 0 | 0 | 0 | 0 | 0 | 1680 |
| `gcc` | reference | 1675 | 0 | 4 | 1 | 0 | 0 | 0 | 0 | 0 | 1680 |

| Compiler | original pass | patched pass | original refused | patched pass after refusal | expected failures | unexpected passes | abnormal original | harness errors original |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `parent-cc` | 900 | 1561 | 766 | 661 | 0 | 0 | 0 | 0 |
| `parent-opt` | 898 | 1539 | 761 | 641 | 0 | 0 | 0 | 0 |
| `buster-cc` | 900 | 1561 | 766 | 661 | 0 | 0 | 0 | 0 |
| `buster-opt` | 898 | 1539 | 761 | 641 | 0 | 0 | 0 | 0 |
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
