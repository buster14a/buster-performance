# `buster-ld`: read-only words that hold a library variable's address (buster#6147)

Timing of [buster#6630](https://github.com/buster14a/buster/pull/6630), which gives such a word a copy relocation in a `-no-pie`
link. The Ryzen 7 9700X, 2026-12-28 and 29.

**Result:** the merged head `b419be935c` is within 1% of its base `e0c6b1fbe1` in all 35 rows of `wf_bench --linker`: 20 whole links
and 15 relinks through the daemon. The means are 0.997 on the default lanes and 0.999 on one lane. Both builds wrote the same
files. The tables are in `report.md`.

## Three comparisons, of which one is complete

| | What | Holds | State |
| --- | --- | ---: | --- |
| First | `16d851445d` against `c9324994aa`, before main was merged in | 86 | stopped: ten of 35 rows undecided |
| Second | the merged pair, with the tool that takes 100 minutes | 10 | stopped after 8 hours in line, one hold for each of 22 rows |
| **Final** | the merged pair, with the tool of [buster#6709](https://github.com/buster14a/buster/pull/6709) | 26 | complete |

**Why the first was stopped.** Main got two other changes to the linker, which the pull request had to have, and a commit that won't
land isn't worth the machine's time. It wasn't a pass: four rows on the default lanes leaned slower after six holds, by the estimate
of `partial.py` (`first-partial.txt`), which gives each hold the same weight:

| Row | Head over main | Each hold, % |
| --- | ---: | --- |
| `synth_o-default` | +0.90% | +0.44 +1.72 +1.03 +0.94 +0.83 +0.45 |
| `synthcpp_o-default` | +0.79% | +1.69 +1.56 +1.57 -0.22 +0.39 -0.25 |
| `buster_self-default` | +0.76% | +0.71 +0.52 +1.37 +0.46 +0.68 +0.83 |
| `synth_g-default` | +0.66% | +1.08 +0.35 +1.04 +0.16 +0.82 +0.50 |

The other six were `hello_static-default` and `shared-synth_o` (+0.45% each), `letter-buster_self` (+0.38%), `fde-synth_o` (+0.15%),
`text-buster_self` (+0.07%) and `text-synth_o` (-0.13%).

**Why the second was stopped.** At its rate it needed a day and a half more. I stopped it before I had looked at any sample
(`second-partial.txt` was made after the final one ended). The final one's executables are the same bytes.

## Why the first doesn't describe the merged head

I timed both pairs in the same three holds: `synth_o` on the default lanes, `buster-ld --time`, each build at four places of its code,
639 rounds, new copies of the executables every five (`phases/phases3.sh`, `phases/tot.py`).

| Pair | Head over its base | Each hold | The writer's count phase | The relocation phase |
| --- | ---: | --- | ---: | ---: |
| Before the merge | +0.52% ±0.65 | +1.72 +0.35 -0.34 | +21.4 ±3.0 us | +3.7 ±1.6 us |
| Merged | -0.48% ±0.60 | -0.88 -0.64 +0.05 | -14.4 ±3.0 us | +8.8 ±1.6 us |

- **The count phase moved without this change.** Between the two bases, which don't have it, it moved by +18.3 ±3.0 us. So I think that
  most of the difference is where the linker's code ends up in memory. I haven't shown that: no build here has the same code at main's
  addresses.
- **The relocation phase** has the new mark for each word that names a library's variable. It costs about 9 us in the merged pair, 0.05%
  of the link.
- **Neither total is significant by itself.** The holds differ by 2%, more than what is to be found.

A build with the new helpers out of line (`trial` in `phases/totals.txt`) wasn't faster, so the pull request doesn't have it.

## Instructions

User instructions on one lane, the lowest of three runs (`counts/`): the head has 0.19% fewer to 0.07% more than its base, in ten
inputs and both pairs. It says nothing about the default lanes, where the first comparison leaned slower with 0.19% fewer.

## Files

- `report.md`: the final comparison's tables and evidence lines; `manifest`: the hashes of what it compared.
- `first-partial.txt`, `second-partial.txt`, `partial.py`: the stopped ones, a mean for each hold. Not the tool's verdicts.
- `phases/`: the scripts, `totals.txt` (whole links), `phases-a.txt` (the first pair, four links, one copy of each build) and
  `phases-c.txt` (both pairs).
- `counts/`: the script, the counts and the executables' hashes. `linkers.sha256`: those of all timed builds.
- `raw/`: every sample, off main's tree. `ARCHIVED.tsv` says how to get it. `partial.py` reads the directory `raw` that an unpacked `first.tar.xz` or
  `second.tar.xz` leaves.
