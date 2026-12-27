# Replaying the post-admission logs

The [admission logs](sources.tsv) yielded 16 manifests. Both production readers accepted the same 15 terminal sets. The separate placement experiment `e826f58b7c438b20` used p3232 in place of p3168. The standard readers recognized 56 of its cells and returned incomplete. I kept its result in [the index](checked.tsv) and excluded it from packing. I also found three distinct [published manifests](supplement.tsv) with matching sanitized logs from the host. See [the reproduction notes](../METHODS.md#historical-sample).

Across the 18 complete sets there were **16 within limit and two over**, 952 accepted cells, 916 bounded short first passes and eight required full retests. Both readers agreed on each printed report, status and accepted-cell index. There was no change to the checked early finish. A shortened first pass still includes the initial runs and warm-up. Retests use 25 rounds and four copies of each build.

| Scope | Manifests | Cells | Turns | Inner s | Verification s | Longest turn s | Modeled loader savings s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Full cc | 6 | 384 | 18 | 1,538.86 | 2.76 | 99.56 | 27.28 |
| Full opt | 7 | 455 | 70 | 5,546.95 | 11.21 | 96.76 | 31.90 |
| Subset cc | 1 | 16 | 1 | 29.38 | 0.39 | 29.38 | 0.86 |
| Subset opt | 4 | 97 | 10 | 648.04 | 1.42 | 94.16 | 3.65 |
| Total | 18 | 952 | 99 | 7,763.23 | 15.78 | 99.56 | 63.70 |

[Primary](archive-model.tsv) and [supplementary](adjacent-model.tsv) replay with the current budget reproduces **99 of 99 turn boundaries**, including the final turn of each run, and zero over 120 s. Checking each turn's files against the manifest took 0.20% of inner time. Reading existing samples took 0.16 s total. Outside the recorded processes the cells themselves used another 98.36 s. These are aggregate differences of clocks with different precision.

The last column is a separate sensitivity based on [an isolated comparison](../probe/profile.tsv). Keeping all checks and receipts, replacing only the repeated input digest cost gives an estimated 63.70 s (0.82%), including 1.77% for full cc and 0.58% for full opt. Using AB pairs alone gives 63.79 s and BA alone gives 63.60 s. Repacking these estimates through the same admission-era budget leaves 99 turns and none over 120 s, changes 20 end indices and gives an estimated maximum of 98.92 s. That is a reason to compare the actual placement controls again before deciding whether to adopt a faster implementation.

Each manifest has its own costs, including the number of corpora and retests. This sample has no elapsed host denominator. It cannot give completions per machine-hour or recover a lock wait from a log line. The [live window](../README.md) provides those clocks.
