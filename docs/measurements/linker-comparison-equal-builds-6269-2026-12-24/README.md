# Two equal builds of buster-ld through `wf_bench --linker` (buster#6269), 2026-12-24

What the linker's comparison ([buster#6322](https://github.com/buster14a/buster/pull/6322),
[guide](https://github.com/buster14a/buster/blob/main/docs/commands/linker-comparison.md)) says when nothing has changed: the two builds of
`buster-ld` are the same file at each of the four places. On the Ryzen 7 9700X (`benchpress`), each hold under `exclusive.sh`.

## Result

- **No row and no edit was called slower,** in 20 rows of whole links and 15 edits through the daemon. All edits took the same path in both.
- **The first tool's gate still said no:** one row was open after four holds, 512 C objects with `-g` on the default lanes, at
  1.006 [1.001, 1.012]. That is no accident. Drawn anew from the samples, an equal build passes all 20 rows in only 27% of such comparisons.
- **The machine isn't the reason.** The holds of a row swing by 0.47% on the default lanes and 0.08% on one, and the rounds inside a hold explain
  0.45% and 0.20%. Before this harness, two holds of one row were 5% apart. So the rounds of all holds can be pooled, and what is missing is
  only exactness.
- **The tool now** compares the head with both of main's runs in a round, takes a trimmed mean instead of the median, and gives an open row up to
  eight holds instead of four. The same samples are then within the gate, with nothing open, and an equal build passes in all 400 draws. A change
  that makes every row 1% slower passed in none.

| Every row is slower by | First tool: all 20 rows pass | Tool now: a row passes | Tool now: all 20 rows pass |
| --- | ---: | ---: | ---: |
| 0 | 27% | 100% | 100% |
| 0.5% | 0% | 52% to 100% | 36% |
| 1% | 0% | 0% to 88% | 0% |
| 1.5% | 0% | 0% to 19% | 0% |
| 2% | 0% | 0% to 1% | 0% |

One noisy input alone can still hide 1%. From 2% on it doesn't.

## The estimate was unfair, and now isn't

A review asked how often one slow row gets through among 19 equal ones. At exactly 1% it did so in up to half of the comparisons, in the
noisiest rows, and that had a cause. The tool compared the head with the *mean* of main's two runs in a round, and then trimmed. Link times have
a long tail, of which one run has more than the mean of two. So for two equal builds the trimmed mean isn't 0: it read 0.35% too fast in one row
and 0.31% too slow in another. Buster's `3b016c3b1` compares the head with each of main's runs and takes the mean of both trimmed means. In a
round the head's run and that one of main's could have traded places, so equal builds read 0. The intervals stay as wide.

`scripts/power.py` draws equal builds from the samples by putting each round's three runs in random order, and judges them hold by hold as the tool
does. A hold may also favour a build as a whole. These samples don't show that clearly (0.15% on the default lanes and 0 on one lane), but they can't
exclude 0.47% and 0.10% (95%). So each rate is there twice. 2,000 comparisons a line, `scripts/power-first.txt`:

| One row is slower by | The gate passes, before | Now, if a hold favours nobody | Now, with the largest effect that is possible |
| ---: | --- | --- | --- |
| 0 | 99.9% | 99.9% | 98.5% |
| 0.5% | 38% to 99.9% by the row, on average 96% | 77% to 99.9%, on average 96% | 75% to 98.5%, on average 93% |
| 0.75% | 4% to 99.9%, on average 76% | 36% to 99.9%, on average 75% | 44% to 98.5%, on average 75% |
| 1% | 0.1% to 50%, on average 15% | 7% to 9%, on average 8% | 8% to 35%, on average 21% |
| 1.25% | up to 15% | up to 1.3% | up to 8% |
| 1.5% | up to 2.8% | up to 0.3% | up to 1.4% |
| 2% | up to 0.2% | 0 | up to 0.1% |

- **One interval, one look, one row:** that is what 95% means. When a row is decided, after up to seven looks, its interval has the truth in 94% to 96%
  of the cases (before: in 79% to 96%), and with the largest effect of a hold in 68% to 95%. All 20 rows have it at once in 39%, or in 2%.
- **These rates come from the samples that the estimate was made with.** They are no independent check. The second run is.

## Runs

| | Tool | Builds | Holds | Machine time |
| --- | --- | --- | ---: | ---: |
| `first` | buster `45aa98eda` | `98cfd653d` and `c43eb09ba` | 29 | 35 min, the longest hold 83 s |

`first/report-median.md` is what that tool printed. `first/report.md` is the report of the same samples by buster `0cc9e5ac6`, and
`first/report-each-run.md` that by `3b016c3b1`.

- **`scripts/pass_rates.py`** computes the widths, the swing and the first table from raw samples; `scripts/pass-rates-first.txt` is its output.
  `scripts/power.py` has the rates for one slow row.
- **Raw samples** are in `ARCHIVED.tsv` with the commit that holds them.
- **Machine:** 15 of 16 CPUs online (CPU 10, the sibling of CPU 2, is off on purpose), clang 23.1.1 for the inputs.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnwopECUoiUQdLnFiXL)
