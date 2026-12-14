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

## Qualified revision

Revision `7dc828cdea869b8873ac446d67a1de9941123711` marks the rare handler cold. It passed the exact native parser suite and hosted CI. The native width sweep improved all 192 cells, with a slowest ratio of 0.7699. Seven ordinary pairs per mode and corpus reproduced all 2,742 debug objects and both compiler streams. The linked benchmark exercised the full K1 stage.

| Input | Parent cycles per token | Candidate cycles per token |
| --- | ---: | ---: |
| Deep fixture | 4.213 | 2.354 |
| Lua | 1.794 | 1.763 |
| SQLite | 1.787 | 1.757 |

The 11-round `time-runs` checks used two copies of the same baseline executable and the candidate. The table reports the median change for each round’s candidate relative to the mean of its two baseline samples. The identical-executable control is the median difference between the two named baseline copies.

| Tier 1 | Corpus | Candidate wall | Control wall | Candidate user cycles |
| --- | --- | ---: | ---: | ---: |
| Default | Lua | +0.079% | +0.088% | +0.060% |
| Default | SQLite | −0.460% | −0.343% | −0.006% |
| Default | musl | −0.100% | +0.097% | +0.263% |
| All | Lua | −0.003% | +0.045% | −0.018% |
| All | SQLite | −0.052% | −0.274% | +0.001% |
| All | musl | +0.558% | +0.613% | −0.114% |

The two positive wall medians were smaller than the shifts between identical baseline copies. Default musl used more user cycles in every round of `time-runs`. Retired instructions fell in every workload. The archive includes these ranges, the ordinary pairs, the same-binary control run and the earlier variant. [PR #3788](https://github.com/buster14a/buster/pull/3788)

A 200,000-case seeded multi-packet test with ASan and UBSan found a stale
depth-stack slot in the first version. A malformed shallow packet can write
its surviving openers into padding. When a later deep packet reaches depth
zero, the original scalar handler returns no opener regardless of padding.
The corrected vector handler explicitly masks those lookups. It matched the
baseline in all 200,000 multi-packet cases and the earlier 786,432-case
differential sweep. The locked timing comparison cleared all 192 deep
width-and-shape cells, with a worst median ratio of 0.7776.

The first regression fixture expected the shallow packet after that deep
packet to behave the same way. Both the baseline and the candidate read
stale padding in that unchanged shallow case. The revised fixture expects
that existing result and separately checks the corrected deep lookup.

The submitted revision `980512472843fae71ee329de003438cdec9c3d0a`
passed the native Clang parser suite and hosted correctness. Three paired
rounds per configuration again matched the 2,742 objects and both streams
across Lua, SQLite and musl. The complete K1 stage used 2.390 cycles per
token on the deep fixture versus 4.218, 1.759 versus 1.797 on Lua and
1.758 versus 1.789 on SQLite.

Eleven-round controlled whole-compiler medians reported wall-time changes
of −0.091%, +0.923% and +1.168% for default Lua, SQLite and musl, and
+0.053%, +0.062% and +0.404% for all-pass. User cycles changed by
−0.168%, −0.038% and +0.094% for default, and +0.049%, +0.011% and
+0.064% for all-pass. All wall-time medians were within the respective
same-binary spreads. Retired instructions fell in all six workloads.
