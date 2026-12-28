# Protocol and interpretation

[Findings](README.md) · [Verification](VERIFY.md) · [Profile construction](inputs/README.md)

## Units of work

An offer has a machine, boot, owner, generation, controller run, exact profile
and arrival. The profile points to one manifest digest and one accepted index
(including both Git revisions). Repeated draws create distinct synthetic
jobs. The cost and reader outcome are fixed across arms. No raw file is issued
by the simulator or used as a receipt for a different manifest.

A completed job needs its whole first grid, eight pads per required corpus,
and all required second-grid cells. One slow pad controls. A first ratio
strictly above 1.01 requires its own full retest. Use the retest ratio at
that pad, even when the average would pass. The production reader determines
status. Status 0 earns one pass, 1 supplies negative evidence and 3 earns
neither. Controller status, progress, an early cell or a clock row cannot
supply qualification. Preserve main/head/head/main order, two copies per
arm on the first pass, four on the repeat, first runs, warm-up, controls and
both runs per slot. Only verified first-pass prefixes at 13, 15, 17, 19, 21 or
23 rounds may stop before 25. Repeats use all 25 rounds and eight fresh
copies per build. [The inputs](inputs/README.md) preserve actual measured
turn boundaries. No timing, packing or gate decision is optimized away.

A synthetic pass is wanted at publication if its receipt time is at most
the horizon and strictly before withdrawal. The nominal completion instant
is the final cell's publication, potentially before release. At equality the
marker wins, the last cell stays recorded and there is no credit. A withdrawal
after publication cannot transfer an old pass to a new revision. For that
reason `current` is a second, more restrictive view. No old receipt counts
toward the replacement even when the cost template is identical.

## Observations and conditional cuts

[trace.c](analysis/trace.c) reads the [owner intervals](../benchpress-clocks-6528-2026-12-27/live/holds.tsv),
[cell publications](../benchpress-clocks-6528-2026-12-27/live/events.tsv),
[turn accounts](../benchpress-clocks-6528-2026-12-27/live/accounts.tsv)
and [evidence ledger](../benchpress-clocks-6528-2026-12-27/live/evidence.tsv).
The window starts at 16:50:13.88 UTC on December 27 and lasts 6,120 s.
Carry-in counts only on completion. Logged turns for those completions include
their earlier turns. Only occupancy within the window enters machine seconds.
Missing kernel pairs stay missing. The oldest and p95 in [trace.tsv](results/trace.tsv)
describe served calls with usable pairs. All-call censoring is in the
[original sensitivity table](../benchpress-clocks-6528-2026-12-27/live/sensitivity.tsv).

The two hypothetical owner marks concern `49de802e9c4b0725`, turn 43. One
is at 1,779.12 s, between the latest attempt and earliest grant. The other
is midway between the first part file and its rename, at 1,867.008 s. For an
already submitted turn keep all wrapper time. With a mark in the first
cell, keep its whole interval and the original release tail. Drop all four
later requests in the retirement arm. The waiting cut uses the rounded
inner time, so individual millisecond digits in the owner accounting are
arithmetic detail. Charge all post-marker owner time in the continuing arm.
Never charge time spent merely waiting as machine service.

Keep the logged order and attempts. Preserve original gaps, propagate recovered
time only up to the next observed machine wait and stop propagation at an
unknown join. `lower` and `upper` select the respective input endpoints
together. These scenarios do not provide confidence limits.
Survivor populations can change. Preserve the completion ledger for other
jobs and never import a later completion into this closed observation.
In the observed row zero post-marker time means *none confirmed*.

## Offered work

[workloads.h](analysis/workloads.h) uses xorshift32 (13 left, 17 right,
5 left) initialized by the seed times 2654435761 modulo 2³². Scale the
high word of a widened product for each bounded draw. The first bucket is
at zero. Subsequent arrivals are jittered uniformly in the first half of
their bucket at millisecond resolution. Simultaneous jobs retain input
order. Always draw the marker roll and time, including on an unmarked job.
This keeps arrivals and service identical across probabilities and policies.
A successful roll schedules an explicit owner decision 30–1,500 whole seconds
after arrival. It may fall past the horizon or terminal receipt. Both drivers
of a pair share the roll but require two specific markers.

| Family | Bucket s | Offers per bucket | Templates |
| --- | ---: | ---: | --- |
| `light` | 1,800 | 1 | early |
| `loaded` | 600 | 1 | early |
| `saturated` | 240 | 1 | early |
| `burst` | 1,800 | 5 | early |
| `four_classes` | 450 | 1 | early, cyclic class |
| `pairs` | 900 | 2 | full cc and opt with matching base and head |
| `later_full` | 600 | 1 | later full |
| `dedicated` | 240 | 1 | early, nightly jobs only as outside work |

Draw uniformly with replacement from 18 complete `historic` and `matched`
profiles or 10 complete `observed`, `after` and `late` profiles, conditional
on class where specified. The two A/A controls and a separate earlier
74-cell negative serve the audit and boundary checks only. The three
predefined pairs all have passing templates. This small set is useful to
separate driver counts from completed changes. It cannot estimate a real
pass probability. No policy receives a future outcome as a scheduling key.

The standard outside stream preserves the 107 non-sweep intervals in the
observed window, including the clipped edge intervals. For 93 bounded
attempts use their midpoints. For 14 left, orphan or unmatched records use
the observed owner start as a placeholder. This creates a *new synthetic
queue*, with outside jobs eligible first on a tie. Add two 90 s nightly
requests per period at 0 and 3,060 s. These are fixtures. The real trace
includes no identified live nightly hook. Repeat the 6,120 s template for
longer windows and truncate arrivals at the chosen cutoff. Admit no new
outside work during drain. [arrivals.tsv](results/arrivals.tsv) changes the
93 attempts to their low or high endpoints and puts all 14 unknowns at
zero or their logged starts respectively. It tests sensitivity to imputation.

## Machine and controller clocks

[model.h](analysis/model.h) uses integer nanoseconds and one exclusive
machine. The four admission classes (indices 0–3) are cc full, opt full,
cc subset and opt subset. Full means eight corpora. Each class keeps one
controller through all of its turns and pauses. The continuing reference
uses first come, first served (FCFS) both for admission and the machine.
The real file locks promise no such order. Admission begins at submission.
A machine request becomes eligible at admission or after an earlier release
and pause. Use a one-second pause after success, 30 s after failure, reset
the failure count on success and stop on the third consecutive failure.
An explicit restart is a fresh run of the same generation. It can keep its
own already verified cells. It cannot reuse a predecessor's work.

Charge 580 ms for settling and wrapper work per sweep grant before entry.
The two middle observed settling values were 578.675 and 581.145 ms.
Use the profile's verification and cell offsets after entry, retaining
the terminal release tail. A queued call pays through entry, including
after a marker. A mark during verification or a started cell takes effect
at its safe boundary. If the mark falls in a gap, check before the next
cell. Cleanup after the last started unit remains charged. A terminal
failure still increments the streak. A third failure takes terminal
precedence over retirement. During a pause, check before reissue and
preserve the configured pause. Only started machine service consumes
capacity. A zero-cost check cannot loop on an empty turn.

A marker here is a **fixture assumption of owner intent** bound to all
identity fields. Reject a duplicate, wrong owner, boot, machine, generation,
run, profile or time before submission. A real `superseded` row is an
observation. It neither signals a controller nor proves authorization. A
live implementation would separately need authenticated ownership and
coordination with the lock owner. No such mechanism is installed here.

## Dynamic policies

* `keep` continues marked work but excludes unwanted results from credit.
* `admit` drops a generation marked by its class admission.
* `entry` also checks before reissue and at holder entry. Once admitted
  into the turn it finishes that whole turn.
* `cell` additionally checks at verification and cell boundaries.
* `short` keeps work and permits one bypass per ready request until 120 s
  of age. `both` combines this with cell retirement. `bounded` varies the
  bypass and age limits. No one crosses an older or tied outside request,
  a saturated bypass counter or an aged predecessor.

For bounded priority, estimate unfinished work from the first-pass grid
and the number already published. Once the grid is complete an outstanding
repeat counts as two units. Use 4 s per cc unit and 12 s per opt unit.
Only the ordering matters. The scheduler has no advance knowledge of the
number of outstanding retests. Ties keep FCFS order. [grid.tsv](results/grid.tsv)
compares all 16 combinations of 1/2/4/8 bypasses and 60/120/240/600 s with
**cell** as its reference. The highest 25% count was 6,331 at 8 and 600 s,
with 16 windows losing passes relative to cell. In the holdout, all arms
compare to **keep**.

## Offline appointments

[ordered.h](analysis/ordered.h) first needs the continuing reference through
its drain. This gives five ordered streams, one per class and one for all
outside work. Retire only on the same scoped signal as `cell`. On every
retained turn check that request, grant and release are no later than their
reference times. Match outside identities and order exactly. Keep the
reference's full service for an unwithdrawn turn. Verify every wanted
receipt and admission individually, including over-limit evidence.

1. `ordered` consumes the recorded sequence, skipping effective retirements.
   Reissue naturally. A newly eligible controller may then spend a very long
   time waiting for its old position.
2. `reserved` holds the next admission in that class until the predecessor's
   last skipped position has passed. Charge this delay to admission.
3. `fill` can advance the first eligible sweep into an idle gap. `short_fill`
   also ranks eligible sweeps by estimated remaining work. Both leave a
   waiting outside request in front.
4. `guarded` lets a sweep already older than the oldest outside request
   compete in that gap. `aged` uses the [frozen settings](FOLLOWUP.md),
   opt weight four relative to cc and oldest first among eligible requests
   aged at least 600 s. This promotes a request only when an advance fits.
   Ties retain the reference rank.

Each advance requires a full **120 s** before the earliest unconsumed
reference grant. A later turn may start only after its own actual request.
A retired position cannot release successors before its marker takes effect.
Thus an advance finishes by the first protected appointment if the envelope
holds. In reference order, earlier release and unchanged pauses give no later
readiness, and dropping work cannot lengthen a retained turn. Induction
over the appointment list gives no later grants and publications. The
executable checks these inequalities through drain and rejects a breach.
The longest recorded inner turn was 99.56 s, at most 101.06 s including
the largest tested setup. A real cold cell could exceed the envelope.
The original timetable also encodes future contention. This is a retrospective
benchmark, with no transfer of either premise to the live scheduler.

The extra `mate` variant ranks a job ahead of unaged contenders when the
other driver already published its final receipt, independent of status.
It uses only the replacement experiment. [replacements.tsv](results/replacements.tsv)
uses 512 new seeds. `owners=0` is the ordinary paired workload with 25%
independent pair rolls. Otherwise use two periods, 14 reviewed revision
pairs per window, cycling through 1, 2 or 4 owners. In `replace=1` each
arrival explicitly withdraws both drivers of the same owner's preceding
generation. In `replace=0` earlier work stays wanted. The roll probability
is zero in these chain rows. Only the explicit replacements create marks.
The `slack` rows were added after the confirmation to check the same
chains with the highest-yielding rule. No parameters changed.

The `release` experiment keeps the parameters of `aged` and the same
reference protection. At each decision, process all empty head positions of
already retired controllers before granting more work, including those
farther down the original order. Only positions whose release has actually
occurred are eligible. Admit the next job in that class when the final
position goes away. This allows more jobs to compete for the same slack.
The [separate follow-up](FOLLOWUP.md#second-experiment-after-the-holdout)
uses its own seed ranges. Its counts must be compared within that table.

The [next experiment](FOLLOWUP.md#spare-time-before-outside-grants)
keeps class reservations. In `slack`, allow a ready sweep to advance
in front of even an earlier or simultaneous ordinary outside arrival
when the 120 s guard holds. If a nightly request is already waiting
anywhere in the outside queue, revert to the original priority rule.
An older sweep can still go first. All outside jobs retain their order
relative to one another and their original latest start. The experiment
uses the `keep` timetable. Rows with `baseline=aged` compare the two
outcomes directly on the same inputs. They do not give `slack` the
other candidate's appointments to protect.

The [confirmation](FOLLOWUP.md#confirmation-and-wait-tradeoff) crosses the
two class release rules with these two outside priority rules. `combined`
uses the `release` class rule with the `slack` exception. `buffer` starts
from `slack`, requiring 240 s free to make that exception. A sweep that
was already older can still advance with 120 s free, just as in `aged`.
Rows with `baseline=slack` report the direct comparison. The continuing
reference still supplies the appointments for both policies.

## Upper bound and uncertainty

[ceiling.h](analysis/ceiling.h) is called only **after** both schedules have
run. It may inspect all outcomes. Its scope is the same fixed profiles, class
order and pauses, retaining each grant requested before a marker and starting
no later than the continuing reference.

1. For a deadline `t`, start with `t` machine seconds. Remove all outside
   occupancy by `t` in the reference. For each sweep already submitted
   before its mark, remove at least the reference service up to the mark,
   including settlement even when the mark came earlier. Clip once to the
   reference interval and `t`. Moving the grant earlier can only increase
   this obligation. This relaxation ignores remaining indivisible work
   after a mark. A full reference slot for an unmarked job stays mandatory.
2. Remove idle time before the first effective mark. Until that point the
   continuing FCFS reference already starts the earliest available job.
   A different job could go first only by delaying a mandatory grant. With
   no effective marks this gives an exact bound.
3. For each class and number of additional passes compute the minimum
   extra service through any prefix. Charge each job through its receipt,
   less the portion already charged at the horizon. Ignore its final
   release tail in the price. A culled job can be skipped for zero *extra*
   cost. An unmarked negative still has to run to reach its successor.
   A deadline test rules out passes impossible even on a dedicated machine
   including pauses. At each potential new pass reject a prefix cost above
   the available seconds by its deadline (the earlier of cutoff or one tick
   before its mark). The charge subtracted from the price at the horizon
   may be larger than the one due by that deadline, which is optimistic.
4. Combine the four price lists by minimizing the sum at each total count.
   Take the largest affordable extra count plus the reference passes. This
   ignores conflicts between different classes for the same short gaps.
   It is a ceiling, with no promise that an order achieving it exists.

[bounds.tsv](results/bounds.tsv) sums the bounds on separate windows.
`equal_bound` counts windows where the named policy attained that bound.
The paired gain at 25% for `aged` on seeds 129–1,152 was 0.334760/h. For each seed sum the
differences over all eight families and divide by their combined 13.6 h.
The median seed difference is 0.294118/h. Nearest-rank 5th and 95th
percentiles are 0 and 0.808824/h. `seed_se` is the sample standard deviation
of those differences divided by the square root of the seed count (0.007661/h).
For `slack` on seeds 3,201–4,224 the gain was 0.438807/h, with 5th, 50th
and 95th percentiles 0.073529, 0.367647 and 1.029412/h, and standard
error 0.009584/h. This describes variation under one synthetic generator. It says nothing
about how often live submissions become unwanted.

## Reading the tables

[compare.c](analysis/compare.c) uses the same columns across experiments.

| Table | What changes |
| --- | --- |
| [main](results/main.tsv) | Seeds 1–128 by family and pooled, four rates, all initial and follow-up policies |
| [grid](results/grid.tsv) | Dynamic priority parameters relative to cell retirement |
| [appointments](results/appointments.tsv) | 40 combinations of opt weight and age at 25%. A negative age disables promotion, zero always chooses the oldest eligible request |
| [holdout](results/holdout.tsv) | Seeds 129–1,152, four rates, four fixed arms. Also per family at 25% |
| [sensitivity](results/sensitivity.tsv) | Cutoffs of 3,600, 12,240 or 36,720 s, or setup of 250 or 1,500 ms, on the initial seeds at 25% |
| [arrivals](results/arrivals.tsv) | Alternative outside request times, initial seeds at 25% |
| [replacements](results/replacements.tsv) | Seeds 1,153–1,664, independent and linked pairs |
| [release](results/release.tsv) | Seeds 1,665–2,688 for ordinary queues and 2,689–3,200 for replacement chains |
| [slack](results/slack.tsv) | Seeds 3,201–4,224, all four rates and also by family at 25%. Check the baseline for direct comparisons |
| [confirmation](results/confirmation.tsv) | Seeds 4,225–5,248, four combinations of release and outside priority, extra reserve and continuing reference at 25% |

* `trials` counts windows. The denominator for `qualified_h`, `complete_h`
  and `pairs_h` is `seconds × trials / 3600`, even when idle. `jobs`
  includes every offered controller. `marks` counts markers by the cutoff,
  including ones after a valid terminal publication. `complete` is wanted
  terminal evidence. Subtract `qualified` for its negative part.
  `full` is its eight-corpus component and `full_pass` the positive part.
  `cc` and `opt` count full passes, `cc_sub` and `opt_sub` subset passes.
  `pairs` and `current_pairs` each require both passes on the same pair.
* `obsolete` counts full receipts completed by the cutoff at or after their
  marker, including a withdrawal during the last indivisible cell.
  `retired` counts canceled jobs closed by then without a final receipt.
  `open` covers all remaining jobs without a counted status, including work in progress.
  These three and `complete` sum to `jobs` in the policy tables.
* `grants` counts sweep turns starting before the cut. For
  `turns_per_complete` count just turns belonging to wanted completions.
  `long_sweeps` and `long_other` count released intervals strictly above
  120 s. `peak_s` is the largest released sweep interval including setup.
  `nightly_done` requires release by the cutoff. `nightly_max_s` includes
  all offered nightly requests through drain. `passes` counts individual
  queue bypasses before the cut. `max_passes` is the largest count suffered
  by one request through drain. `advanced` counts offline advancements.
* The four `mean_*_s` columns give sweep, outside, idle and stale time per
  window. Stale time is the overlap of sweep occupancy and time after an
  effective marker. It is included in busy time. Drain keeps the exact same
  arrivals and honors later marks. `drain_good_h` divides passes by the sum of
  elapsed hours through the later of cutoff or last close, never just busy time.
* Use `baseline` for all differences and matching work in a given row.
  A second baseline for the same policy repeats that policy's totals.
  `win/tie/loss` compare passes in each paired window against `baseline`.
  `net` sums differences. `worst` and `worst_seed` record the deepest loss
  and the first seed producing it in traversal order, or zeros. Separate
  loss counts flag lower evidence, full passes, pairs, drained passes or
  current passes, worse served p95 or maximum, and worse nightly maximum
  or fewer completed nightly jobs. `lost_jobs` counts individual missing
  reference passes at the cutoff even when another pass replaces one.
  `late_jobs` counts wanted reference reports through drain that are delayed
  or absent. `max_delay_s` uses comparable published receipts. `outside_jobs`
  and `outside_late` match all outside requests through drain by identity.
* For machine, admission and outside waits, `n` counts grants before the
  cut. Percentiles use nearest ranks on pooled served requests. `pending`
  and `pending_max_s` count and age requests still awaiting service at the
  cut, separately. A job withdrawn before admission never contributes a
  served admission wait. A wait with no served sample has percentile −1.

[witness.tsv](results/witness.tsv) records all jobs in the six losing
initial windows, with one-based job numbers, statuses at the cutoff,
admission, first start, final receipt and close through drain, plus in-window
turns and busy seconds. A missing time is −1. [tails.tsv](results/tails.tsv)
matches the same job and turn between `keep` and the named candidate. `served` identifies
the largest served wait, `pending` the largest unresolved age, `increase`
the largest increase among grants served in both schedules. `common` and
`longer` count those common grants and the ones whose waits grew. They
repeat on each of the three rows for that seed range and rate.
