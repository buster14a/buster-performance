| Compiler | Kind | pass | fails | refused | not-c17-or-gnu-only | reference-fails | expected-fails | unexpected-pass | abnormal | harness-error | Total |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `buster-cc` | driver | 907 | 10 | 762 | 1 | 0 | 0 | 0 | 0 | 0 | 1680 |
| `buster-opt` | driver | 903 | 17 | 759 | 1 | 0 | 0 | 0 | 0 | 0 | 1680 |
| `clang` | reference | 1610 | 16 | 53 | 1 | 0 | 0 | 0 | 0 | 0 | 1680 |
| `gcc` | reference | 1679 | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 1680 |
| Compiler | original pass | patched pass | original refused | patched pass after refusal | expected failures | unexpected passes | abnormal original | harness errors original |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `buster-cc` | 907 | 1570 | 762 | 663 | 0 | 0 | 0 | 0 |
| `buster-opt` | 903 | 1547 | 759 | 644 | 0 | 0 | 0 | 0 |
| `clang` | 1610 | 1619 | 53 | 9 | 0 | 0 | 0 | 0 |
| `gcc` | 1679 | 1679 | 0 | 0 | 0 | 0 | 0 | 0 |
| Compiler | expect run | expect compile-xfail | expect run-xfail | expect unsupported | 
| --- | ---: | ---: | ---: | ---: |
| `buster-cc` | 1679 | 0 | 0 | 1 |
| `buster-opt` | 1679 | 0 | 0 | 1 |
| `clang` | 1679 | 0 | 0 | 1 |
| `gcc` | 1679 | 0 | 0 | 1 |
| Compiler | Kind | pass | fails | refused | not-c17-or-gnu-only | reference-fails | expected-fails | unexpected-pass | abnormal | harness-error | Total |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| buster-cc | driver | 907 | 10 | 762 | 1 | 0 | 0 | 0 | 0 | 0 | 1680 |
| buster-opt | driver | 903 | 17 | 759 | 1 | 0 | 0 | 0 | 0 | 0 | 1680 |
| clang | reference | 1610 | 16 | 53 | 1 | 0 | 0 | 0 | 0 | 0 | 1680 |
| gcc | reference | 1679 | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 1680 |
