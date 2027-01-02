# How often does a short run of extra faults escape?

[Offline slice of buster#7187](https://github.com/buster14a/buster/issues/7187#issuecomment-8302016465).
Freeze this design before computing the intermittent results. The
[original results](../startup-position-7187-2027-01-01/RULE.md), including
the noise, exceptions, null and uniform shift, are already public. This
is a sensitivity analysis on reused measurements. No fresh holdout,
Benchpress, compiler change, timing, gate change or qualification.

## Inputs and decisions

Use only the 200 A/A screens A000–A199 in
[startup-position](https://github.com/buster14a/buster-performance/tree/17d835408a81b1615703522ba4b08997b1f7bf2a/docs/measurements/startup-position-7187-2027-01-01)
at `17d835408a81b1615703522ba4b08997b1f7bf2a`.
Remove whole A008 and A187 from the primary analysis because of the recorded
launcher major faults. Repeat with all 200 as recorded. Check the original
decisions, exceptions and +1 full shifts against that record.

Keep the five singleton cases in order, 00162.c at -O0 pads 0, 3168 and
3696, then 00129.c at --wf-opt -O2 pads 1584 and 3696. Use child minor
counts in round order for t7s against each of t4p, t4s, t5p, t5s and t6p.
These are slot names for identical bytes per pad. Read t6s but give it no vote.
For each candidate vector X and control Y of length 28, flag on

1. **Median** when ranks 14 + 15 of X exceed ranks 14 + 15 of Y, sorting
   each separately.
2. **Proposed mean** when sum(X − Y) > 14. Equality survives.
3. **Scan** when the proposed mean flags or any consecutive seven X average
   more than one fault above the full Y mean. Equivalently, test whether
   4 × max seven-launch X sum − sum(Y) > 28, with 22 nonwrapping windows.
   This single alternative preserves the proposed test for sustained damage.
   The shortest burst in the question fixes the window. Double the mean
   threshold for the shorter span and use all control rounds to reduce
   noise in the reference. This is a heuristic. Assess the cost of searching
   the windows on unmodified data. No tuning after scoring.

## Perturbations

Add exactly one to k distinct t7s rounds of **one** case, in turn. Use
k = 7, 14, 21, 28. No adjustment of other cases, controls or launch order.
Use the same masks for every method and control. Average equally over

* **Clustered** — every start of a single run, 0 through 28 − k, no wrap.
* **Scattered** — every k-subset except those single runs. Several shorter
  runs may occur. At 28 use the sole full mask in both columns, once per
  estimate. It is the same experiment.
* **Even spacing**, a check on the second definition — each of four phases
  for every fourth launch, both alternating phases, each of four phases
  for omitting every fourth launch, then the full mask.

Count exactly, including by combinatorial methods. No random seed, early
stop or best-position selection.

## Denominators

* On untouched screens report a false alarm for each comparison, for any
  control at each case, for each control across cases and for any of the
  25 votes in a screen. Count the screen only once in each estimate.
* For shifts report misses by named control, no controls flagging at the
  affected case (case miss), and at least one of its five failing to flag
  (any pair missed). Unrelated cases cannot rescue a miss. Also condition
  on no baseline flag at the corresponding comparison or case, so an
  existing false alarm cannot earn credit for sensitivity. Report the
  additional catches and false alarms of scan over mean.
* Report the unchanged optimized strict win (median below **both** t4p
  and t5p) and ceiling (median ≤ 138) separately at each pad and across
  pads on the original screens. Neither enters any error count.
* A whole acquired screen is one unit. Compute the mean of within-screen
  error fractions. Give pointwise two-sided 95% Wilson intervals for
  single binary outcomes (including the placement-invariant mean) and
  conservative 95% bounded-mean intervals for mask averages. For the latter
  invert n D(p || q) ≤ log(40), where D is binary relative entropy,
  p the observed mean and n the number of screens. This Chernoff bound
  applies to independent [0,1] variables and covers the endpoints. Assume
  stable independent screens on this host. Never count masks, launches,
  controls or cases as independent replications. No simultaneous or
  larger-screen guarantee.

---
Agent session: 6b38aa48-9b44-83eb-9f01-4b78b711c066 (Codex thread ID, no share URL exposed)<br>
Model: OpenAI / GPT-6
