# A seven-launch burst is easier to detect than seven scattered faults

[Issue #7187](https://github.com/buster14a/buster/issues/7187#issuecomment-8302016465) · [Frozen design](https://github.com/buster14a/buster-performance/blob/ad4086f4e93725b188d6ca94734b2eafa9bf0588/docs/measurements/intermittent-7187-2027-01-02/PLAN.md) · [Every case and control, with intervals](tables/controls.md) · [Offline replay](REPLAY.md)

**Keep t7s stopped.** None of these comparisons reliably detects an extra
minor fault on seven scattered launches out of 28. The proposed mean
reduced false alarms from 111 to 2 in 198 valid screens. For a seven-launch
burst it still missed 74–82% of affected cases. Adding a seven-launch scan
cut that to 27–29% with one additional false alarm. Scattering the same
seven faults raised the scan's miss rate to 67–74%. These ranges span
the five cases. The intervals below reflect uncertainty within each case.

This is an offline stress test of three rules on previously published A/A
data. The original qualification, the #6915 hold and all gates stand. No
Benchpress access, new launches, relinks, timing or production changes.

## False alarms on identical copies

A screen alarms if any of its 25 comparisons flags. A row for one case
uses just its five comparisons. Entries show screens flagged out of 198.
[Each individual control](tables/controls.md) and the [all-200 check](tables/false.tsv)
have their own denominators and pointwise 95% intervals.

| File and mode | Pad | Median | Proposed mean | Scan |
|---|---:|---:|---:|---:|
| 00162.c -O0 | 0 | 41 | 0 | 0 |
| 00162.c -O0 | 3168 | 47 | 0 | 0 |
| 00162.c -O0 | 3696 | 49 | 1 | 2 |
| 00129.c --wf-opt -O2 | 1584 | 1 | 1 | 1 |
| 00129.c --wf-opt -O2 | 3696 | 0 | 0 | 0 |
| **Any case, counted once** | | **111** | **2** | **3** |
| **Screen rate, % [95% interval]** | | **56.06 [49.10, 62.79]** | **1.01 [0.28, 3.61]** | **1.52 [0.52, 4.36]** |

The mean flagged A055 against t5p at direct 3696 and A062 against t5s
at optimized 1584. Both sums were +15. The scan also flagged
[A072](../startup-position-7187-2027-01-01/records/A072) against t5p at
direct 3696. The 28-launch totals were 2,240 and 2,226, exactly the +14 tie.
The first seven candidate counts summed to 564, averaging 80.571
against 79.500 over the full control. The paired cost of adding the scan
was 1/198 screens, 0.51 percentage points [0.09, 2.80].
[Unmodified decisions](tables/null.tsv)

## What changed in the replay

Use the [pinned archive](https://github.com/buster14a/buster-performance/tree/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-position-7187-2027-01-01)
at `17d835408a81b1615703522ba4b08997b1f7bf2a`. This is the 1 January 2027
Ryzen 7 9700X sample of 200 separately acquired five-case screens.
A008 and A187 had [launcher major faults](../startup-position-7187-2027-01-01/tables/exceptions.tsv).
Exclude each whole screen in the primary analysis. No child had a major fault.
Each slot used identical t7s bytes per pad. The names t4p, t4s, t5p, t5s and
t6p identify voting slots 0–4. Slot 5 is the candidate and t6s in slot 6
never votes. Use only child minor counts in original round order.

For each control Y and candidate X, both with 28 launches, the rules are

* **Median** flags a positive difference of medians. Average ranks 14 and
  15 separately. A half-fault excess flags.
* **Proposed mean** flags a sum of matched differences greater than 14.
  Adding k faults raises the sum by k regardless of placement. At k = 7
  a flag needs at least +8 initially. At k = 14 it needs at least +1.
* **Scan** retains the mean flag and adds one condition. Flag if any of the
  22 consecutive seven-launch candidate windows averages more than one
  fault above the same control's full 28-launch mean. The full control
  supplies a steadier reference. Searching many windows risks extra alarms.
  Both thresholds were [fixed before this replay](PLAN.md) with the original
  data and uniform-shift results already public.

Add one to each of k distinct candidate launches in **one case at a time**.
Each mask is shared by all controls and rules. No other case contributes to
detection. No offset or clipping. **Clustered** weights every nonwrapping
run equally. **Scattered** weights every other k-subset equally, including
those with smaller clumps. The counts below are exact per screen and case.

| k | Clustered masks | Scattered masks | Evenly spaced check |
|---:|---:|---:|---:|
| 7 | 22 | 1,184,018 | 4 phases |
| 14 | 15 | 40,116,585 | 2 phases |
| 21 | 8 | 1,184,032 | 4 phases |
| 28 | 1 | Same mask | Same mask |

## Misses when the affected case escapes all five controls

Each cell gives a percent and pointwise 95% interval. Direct is `00162.c -O0`,
optimized is `00129.c --wf-opt -O2`. At 28 the two patterns coincide.
[Exact counts](tables/miss.tsv) · [All five named controls](tables/controls.md)

| Mode | Pad | +1 launches | Median | Proposed mean | Scan |
|---|---:|---|---:|---:|---:|
| Direct | 0 | 7 clustered | 77.34 [68.65, 84.69] | 81.82 [75.86, 86.57] | 27.30 [19.32, 36.38] |
| Direct | 0 | 7 scattered | 77.30 [68.61, 84.66] | 81.82 [75.86, 86.57] | 74.11 [65.13, 81.90] |
| Direct | 0 | 14 clustered | 66.20 [56.75, 74.85] | 15.15 [10.82, 20.81] | 4.44 [1.53, 9.58] |
| Direct | 0 | 14 scattered | 67.38 [57.98, 75.93] | 15.15 [10.82, 20.81] | 13.20 [7.60, 20.61] |
| Direct | 0 | 21 clustered | 20.39 [13.40, 28.84] | 1.01 [0.28, 3.61] | 0.51 [0.00, 3.27] |
| Direct | 0 | 21 scattered | 19.15 [12.36, 27.45] | 1.01 [0.28, 3.61] | 0.87 [0.04, 4.00] |
| Direct | 0 | 28 both | 1.52 [0.52, 4.36] | 0.00 [0.00, 1.90] | 0.00 [0.00, 1.90] |
| Direct | 3168 | 7 clustered | 76.26 [67.47, 83.77] | 81.31 [75.31, 86.13] | 28.72 [20.58, 37.90] |
| Direct | 3168 | 7 scattered | 76.26 [67.47, 83.77] | 81.31 [75.31, 86.13] | 73.19 [64.14, 81.10] |
| Direct | 3168 | 14 clustered | 68.05 [58.68, 76.53] | 23.23 [17.89, 29.59] | 5.96 [2.44, 11.63] |
| Direct | 3168 | 14 scattered | 69.05 [59.74, 77.43] | 23.23 [17.89, 29.59] | 18.86 [12.12, 27.12] |
| Direct | 3168 | 21 clustered | 21.97 [14.72, 30.59] | 0.00 [0.00, 1.90] | 0.00 [0.00, 1.85] |
| Direct | 3168 | 21 scattered | 24.87 [17.20, 33.76] | 0.00 [0.00, 1.90] | 0.00 [0.00, 1.85] |
| Direct | 3168 | 28 both | 1.01 [0.28, 3.61] | 0.00 [0.00, 1.90] | 0.00 [0.00, 1.90] |
| Direct | 3696 | 7 clustered | 74.24 [65.27, 82.02] | 78.79 [72.57, 83.91] | 27.30 [19.32, 36.38] |
| Direct | 3696 | 7 scattered | 74.24 [65.28, 82.02] | 78.79 [72.57, 83.91] | 70.81 [61.59, 79.00] |
| Direct | 3696 | 14 clustered | 66.60 [57.17, 75.22] | 20.71 [15.65, 26.88] | 3.94 [1.25, 8.87] |
| Direct | 3696 | 14 scattered | 67.47 [58.07, 76.00] | 20.71 [15.65, 26.88] | 18.14 [11.53, 26.32] |
| Direct | 3696 | 21 clustered | 25.44 [17.70, 34.39] | 0.00 [0.00, 1.90] | 0.00 [0.00, 1.85] |
| Direct | 3696 | 21 scattered | 24.35 [16.76, 33.20] | 0.00 [0.00, 1.90] | 0.00 [0.00, 1.85] |
| Direct | 3696 | 28 both | 2.02 [0.79, 5.08] | 0.00 [0.00, 1.90] | 0.00 [0.00, 1.90] |
| Optimized | 1584 | 7 clustered | 90.06 [83.31, 94.84] | 74.24 [67.73, 79.83] | 27.75 [19.73, 36.87] |
| Optimized | 1584 | 7 scattered | 89.44 [82.56, 94.39] | 74.24 [67.73, 79.83] | 66.60 [57.17, 75.22] |
| Optimized | 1584 | 14 clustered | 34.58 [25.86, 44.06] | 19.19 [14.31, 25.24] | 6.13 [2.55, 11.85] |
| Optimized | 1584 | 14 scattered | 34.98 [26.23, 44.48] | 19.19 [14.31, 25.24] | 16.43 [10.14, 24.36] |
| Optimized | 1584 | 21 clustered | 3.35 [0.94, 8.02] | 1.52 [0.52, 4.36] | 1.01 [0.06, 4.28] |
| Optimized | 1584 | 21 scattered | 2.85 [0.70, 7.28] | 1.52 [0.52, 4.36] | 1.47 [0.17, 5.08] |
| Optimized | 1584 | 28 both | 0.51 [0.09, 2.80] | 0.00 [0.00, 1.90] | 0.00 [0.00, 1.90] |
| Optimized | 3696 | 7 clustered | 93.57 [87.76, 97.26] | 80.81 [74.76, 85.69] | 29.25 [21.05, 38.46] |
| Optimized | 3696 | 7 scattered | 93.02 [87.04, 96.90] | 80.81 [74.76, 85.69] | 71.61 [62.44, 79.71] |
| Optimized | 3696 | 14 clustered | 35.29 [26.51, 44.79] | 21.21 [16.09, 27.43] | 4.61 [1.63, 9.81] |
| Optimized | 3696 | 14 scattered | 36.75 [27.85, 46.30] | 21.21 [16.09, 27.43] | 16.61 [10.29, 24.57] |
| Optimized | 3696 | 21 clustered | 2.21 [0.43, 6.30] | 0.51 [0.09, 2.80] | 0.00 [0.00, 1.85] |
| Optimized | 3696 | 21 scattered | 1.84 [0.29, 5.70] | 0.51 [0.09, 2.80] | 0.19 [0.00, 2.53] |
| Optimized | 3696 | 28 both | 0.00 [0.00, 1.90] | 0.00 [0.00, 1.90] | 0.00 [0.00, 1.90] |

## Why a case can look safer than a single comparison

* **Credit for a pre-existing alarm.** The primary miss counts use the
  archived definition, even when the unmodified case already flagged.
  At direct 3168 the median flagged 47/198 before any change. Of the 151
  remaining cases it missed all 3,322 seven-launch clusters, 100%
  [97.59, 100] over 151 screens. The apparent 23.74% detection came
  entirely from those original alarms. [Conditional rates](tables/given-pass.tsv)
  use each rule's own baseline passes, so their samples differ.
* **Control dependence.** For seven clustered faults the scan missed
  45.78–53.81% of individual comparisons across the 25 cells. At optimized
  3696 the miss rate was 52.78% [43.16, 62.26] against t6p, 29.25%
  [21.05, 38.46] for escaping all five and 71.21% [62.02, 79.36] for
  missing at least one. With seven scattered faults the individual
  scan rates were 83.64–92.38%. A loss visible against only one control
  deserves the [named row](tables/controls.md).
* **Even a uniform shift can escape a control.** The mean and scan missed
  zero cases at every pad for k = 28, with 95% upper limit 1.90% per
  case. Each missed at least one comparison in 0, 2, 0, 4 and 4 screens
  in case order. At [A144, optimized 1584](tables/k28.tsv), only t5s
  exposed the shift to either. The median missed all five comparisons
  there. Eight optimized comparisons across six screens began at −14,
  so +28 landed exactly at the mean tie.
* **The scan mainly helps bursts.** At direct pad 0 it recovered 54.52
  percentage points of case misses for seven clustered faults [44.89, 63.93]
  and 7.71 for seven scattered faults [3.59, 13.90]. The paired
  `scan_gain` rows count the extra detections on the same screens and
  masks. Even spacing every fourth launch gave scan case misses of
  71.09–78.66% over the five cases. Small clumps within the scattered
  sample sometimes help the scan.
* **Exceptions.** Keeping all 200 as recorded gives 112, 2 and 3 false
  alarms respectively. Across the two primary patterns, four k values,
  five cases and three rules, no case miss estimate moved more than 0.35
  percentage points. Assigning both excluded screens arbitrary outcomes
  spans at most one percentage point for any unconditional rate on 200.

## Optimized strict win, scored separately

On unchanged A/A data the candidate had to beat **both t4p and t5p**
on median at **each** optimized pad. A tie fails. The separate ceiling
was 138. Neither enters false alarms or misses.

| Optimized pad | Failed strict win | Median above 138 |
|---|---:|---:|
| 1584 | 197/198 · 99.49% [97.20, 99.91] | 0/198 [0, 1.90%] |
| 3696 | 198/198 · 100% [98.10, 100] | 0/198 [0, 1.90%] |
| Either pad | 198/198 · 100% [98.10, 100] | 0/198 [0, 1.90%] |

A144 at 1584 was the sole strict win at one pad, 137 against 138 and 138.
No valid screen won both. The [all-record result](tables/guard.tsv)
was also 200/200 strict failures, with no ceiling breach. Requiring an
improvement from identical copies explains this outcome.

## What the intervals mean

Each acquired screen contributes one value in [0,1] per estimate, the
fraction of placements missed or the indicator of an alarm. All placements
have equal weight within a scenario. Binary outcomes, including the mean
at fixed k, use two-sided 95% Wilson score intervals. For mask averages
we invert the conservative Chernoff bound for bounded independent screen
values, allocating 2.5% to each tail. For observed mean p, retain q when
`n × D(p || q) ≤ log(40)` with binary relative entropy and n screens.
The two constructions give slightly different limits at zero. The
millions of masks add no independent observations.

These pointwise intervals assume stable, independent screens within one
host session. The same acquisitions, cases and candidate vectors recur
throughout. There is no simultaneous coverage claim. A real fault could
move other counts or change their dependence. The scan compares a short
window to a whole control and can respond to shared drift. Neither the
additive model nor the five-case false alarm rate establishes performance
on the larger qualification panel. The historical measured increases
remain [separate evidence](../startup-position-7187-2027-01-01/RULE.md).
Use the scan as a diagnostic for bursts only. The results leave short
scattered damage unresolved.

---
Agent session: 6b38aa48-9b44-83eb-9f01-4b78b711c066 (Codex thread ID, no share URL exposed)<br>
Model: OpenAI / GPT-6
