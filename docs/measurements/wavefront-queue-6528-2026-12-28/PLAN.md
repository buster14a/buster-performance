# Offline comparison for [buster#6528](https://github.com/buster14a/buster/issues/6528)

## Question and decision rule

Can a policy deliver more **wanted, complete, within-gate results per elapsed
machine-hour** on the same offered work without withholding negative evidence,
starving another queue or weakening qualification? Treat each distinct exact
single-driver manifest as one result at most. Separate full and subset results,
controls, over-limit evidence and incomplete work. A driver or subset alone
cannot certify an entire change. Compare total wanted terminal evidence as well
as passes. Never use a future verdict, future retirement or the actual duration
of a pending turn to decide which request to serve.

Keep the denominator fixed, including unrelated work and idle time. Report the
outstanding queue at the cut and also drain the same arrivals. A shorter wait
or a saving in machine-seconds does not imply another completion. Compare p50,
p95, oldest served and outstanding waits, admission separately, turns per
completion, holds above 120 s, stale service and useful completions. A verdict
mismatch or starvation disqualifies a policy. Flag any loss of qualified or
completed work, worse tails or new long holds. Report counterexamples and
sensitivity, even if a candidate wins on average. No deployment decision or
change to a live command, lock, hook or qualification rule is part of this test.

## Inputs frozen before policy trials

* Buster `1c4e6c05de1031a2c9f0b822fff075fa416a6d90` and performance
  `41acd1e6701336642fb6cdc014b2a648ed1e2474`.
* Regenerate the [Dec 27 study](../benchpress-clocks-6528-2026-12-27/README.md)
  from its receipts. Reconcile all 133 owner intervals and the fixed 6,120 s
  window. Keep missing waits censored and carry-in separate. Preserve the
  outside work. Use the actual observed order as a reference. A simulated
  first-come queue is an assumption, since the locks offer no ordering guarantee.
* Check the later published clock files for #5238, #5763 and #5993 separately.
  Join only within the source run, with its exact manifest and controller.
  Request to entry includes wrapper and settling. Without kernel evidence it
  cannot establish a lock wait. Neither a changed head nor a newer base is a
  retirement. Keep the queue-only marker separate from a recorded hold.
* Use the archived complete workloads and clocked cells as cost and outcome
  templates in deterministic queue fixtures. Treat every synthetic submission
  as distinct unless it explicitly resumes the same work. Never issue or
  transfer a receipt. Use the unchanged production reader offline, including
  its slowest-placement 1% gate, checked early stops and mandatory full
  25-round eight-copy repeats. Compare accepted cells, printed output and
  status for identical samples, including over-limit and incomplete sets.

## Comparisons

Start from one active controller per driver and size, a common exclusive
machine, unchanged turn boundaries and 1 s success / 30 s failure pauses.
Compare continuing marked work, retiring only on an explicit scoped signal,
and bounded priority for small remaining jobs with and without retirement.
A pending machine request still pays through entry. Check before verification
and between indivisible cells. Preserve a cell already in flight and every
earlier receipt. Reaching a safe boundary cannot qualify a retired generation.
Retain the three-failure stop, and distinguish an explicit resume.

Use identical arrivals, costs, background requests, markers and cutoffs for
each arm. Include no churn, overload, bursty changes, partial progress,
mixed driver and subset contention, a nightly contender and adversarial timing.
Vary load, retirement frequency, waiting bounds and observation length.
Test cold starts, very different cell costs, oversized first and last cells,
exact release and marker boundaries, interruption, retries, duplicate and
invalid identities, wanted work on an old head and retained negative evidence.
Keep observations, conditional replays and synthetic results in separate rows.
