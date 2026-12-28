# Follow-up decision before the second seed range

The [initial plan](PLAN.md) predates the policy trials. The first six
policies in [main.tsv](results/main.tsv) and the [overtaking grid](results/grid.tsv)
use a fresh queue for each arm. At 25% markers even retirement without
priority lost passes in six windows. I inspected those cases in
[witness.tsv](results/witness.tsv). Additional full opt work consumed
capacity before the cutoff in all six. I then explored a different
constraint for **offline** use. No retained grant, outside job, wanted
receipt or class admission may occur later than in the continuing reference.

The appointment experiments use the *reference run's entire grant list*,
including its drain. This is extra information, unavailable at live
dispatch. The continuing reference is independent of the marker choices.
The scheduling key still has no access to the pending turn's duration,
outcome, future marker or future repeat count. Only the gap to the earliest
unserved appointment can license another turn, with a fixed 120 s allowance.
Check the premise across the whole archive and reject the comparison on any
violation. No such cold-cell guarantee exists in general.

The first simple compression preserved completions but moved long waits
from admission into the machine queue. Retaining class positions avoided
most of this. Advancing a ready turn into a spare interval helped throughput.
Allowing an already older sweep to go ahead of a queued outside request,
still protecting every reference appointment, reduced long waits further.

## Freeze

Use seeds 1–128 only for the [age and weighting search](results/appointments.tsv).
At 25% markers the highest yield was 6,359. Of the tied choices take the
one with the lowest maximum machine wait and then the smallest finite age.
This is **aged**, opt weight four and age 600 s. This age changes priority
among eligible advances. It cannot promise a maximum wait.

For a separate check use seeds 129–1,152, the same eight arrival generators
and four rates. Compare continuing, FCFS cell retirement and the frozen
offline candidate. Test the same invariants, count individual delays and
window losses, and distinguish full, subset and paired credit. Include
a comparison against the highest-yielding member of the initial dynamic
priority grid at 25% (eight passes, 600 s) to check its losses. Do not select
between schedules based on their outcomes or re-tune the chosen rule on
these seeds. These draws test repeatability under these assumptions. They
are not a new host trace.

Also bound the remaining opportunity analytically. Allow an optimistic
scheduler to skip unwanted work for free and use the known service and
outcomes only to bound the number of possible passes **after** replay.
This calculation cannot drive dispatch. Keep the original caution about
tail regressions or losses. No live change follows from a synthetic win.

## Second experiment after the holdout

On seeds 129–1,152 at 25%, the frozen policy left 224.06 idle s vs 87.40
in the reference. The linked-replacement stress also showed little paired
progress. Test one structural change. When choosing the next grant, drop
all already retired class positions whose retirement has become effective,
even if that grant rank has not been reached. Admit the next controller in
that class as soon as these positions have passed. Keep the 120 s envelope,
age, weight, external priority, exact marker and every no-delay check.
This may expose more ready work to the scheduler. It can also increase
the wait of a controller admitted far ahead of its original appointment.

Keep the original held-out result intact. Compare the new rule
(`release`) on seeds 1,665–2,688 at all four rates and separately by
family at 25%. Check rapidly replaced pairs on seeds 2,689–3,200. Use
the same pass, evidence, current, pair and tail metrics. Do not select
per window. Report idle time and tradeoffs even if the change fails.

## Spare time before outside grants

The early-release test reduced idle time but shifted service into long
opt sweeps. In the 25% run, `aged` served 67 s more outside work by the
cutoff per window on average relative to the continuing schedule. Check
whether reserving each outside grant at its original time, with less
acceleration, can recover more passes without increasing outside waits
relative to continuing.

Freeze a single further variant, `slack`. Start with `aged`, including
the class reservations and full 120 s guard. Allow a ready sweep to advance
even when an ordinary older outside request is waiting. Do not grant that
exception when **any nightly request is waiting**. Keep the existing
outside order and every individual no-delay check through drain. The
outside appointment still has to start by its original grant. The
reference calendar is still an offline input.

Use seeds 3,201–4,224, all four marker rates, all eight families and the
same cutoff. Compare to `keep` and `aged` on these same draws. Report
positive and negative evidence, losses, outside and machine waits and
pairs. Do not choose different policies for individual windows. The
earlier results and the two earlier seed ranges remain unchanged.

## Confirmation and wait tradeoff

With 25% markers the spare-time policy gave 52,602 passes against 51,134
for the original protected policy and 46,491 continuing. The worst served
wait increased to 1,411 s, and 78 windows lost passes relative to the
original protected policy. Do two effects interact, and can preserving
another turn of spare time reduce that cost?

Use 8,192 new windows (seeds 4,225–5,248, 25% markers). Compare the four
combinations of the original versus earlier class release and the original
versus more flexible outside ordering. Also keep a spare 120 s when using
the extra permission to cross a waiting ordinary outside request. Use
the same class reservations as `slack` for this last alternative. All
retain the regular 120 s guard and the same protection for nightly work.
Check the new alternatives against `keep` and also against `slack`.

Repeat the time and arrival sensitivity for `slack` on seeds 1–128.
Stop policy selection here. Report the yield, the cost in waits, and
any lost work under each comparison. The timetable remains retrospective.
