# Deep K1 bracket packets on Zen 5

Baseline `a52f71bc1f09ade27570233b019b3da4b9c7df77` walked a token at a time when an enclosing opener was outside the 16-entry carry window. Candidate `d8cfa60c97253ce3b0a21f17a05761665ff6c723` resolves the wider carry window with AVX-512 and computes the unmatched-closer mask from prefix minima. [Issue #3442](https://github.com/buster14a/buster/issues/3442)

The census patch recorded every K1 call and every packet entering the fallback during single-lane Tier 1 compilation. The archive contains the raw records.

| Corpus | K1 packets | Deep packets | Lanes below the carry window |
| --- | ---: | ---: | ---: |
| Lua | 9,023 | 1 | 11 |
| SQLite | 11,271 | 0 | 0 |
| musl | 79,802 | 0 | 0 |
| Deep fixture | 6 | 3 | 122 |

Clang 23.1.4 built the benchmark at `-O3 -march=znver5`. The benchmark ran on CPU 2 of the Ryzen 7 9700X under the lock. For every final packet width from 17 through 64, it compared enclosure, bracket views and balance over four shapes: deep closes, clamped closes, deep closes with mixed tokens, and clamped closes with mixed tokens. The 4,096 seeds per cell reproduced the parent. Nine alternating timed pairs of 12,000 calls per cell exercise the complete K1 kernel, including the opening packet.

The initial signed-relative gather met the parent in 106 of 192 cells. The padded lookup beat the parent in every cell. Its highest median paired ratio was 0.7927. `native.csv` records the complete per-width measurements.
