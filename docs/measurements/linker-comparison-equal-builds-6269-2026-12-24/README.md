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

## Runs

| | Tool | Builds | Holds | Machine time |
| --- | --- | --- | ---: | ---: |
| `first` | buster `45aa98eda` | `98cfd653d` and `c43eb09ba` | 29 | 35 min, the longest hold 83 s |

`first/report-median.md` is what that tool printed. `first/report.md` is the present tool's report of the same samples.

- **`scripts/pass_rates.py`** computes the widths, the swing and the table above from raw samples; `scripts/pass-rates-first.txt` is its output.
- **Raw samples** are in `ARCHIVED.tsv` with the commit that holds them.
- **Machine:** 15 of 16 CPUs online (CPU 10, the sibling of CPU 2, is off on purpose), clang 23.1.1 for the inputs.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnwopECUoiUQdLnFiXL)
