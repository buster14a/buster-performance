# Inputs and audit trail

All files here belong to this one offline study. No controller, live wrapper,
owner, credential or command line is an input to the simulator.

* [later.tsv](later.tsv) lists additional Dec 27 and 28 clock records by
  manifest ID, manifest directory and results directory, pinned at performance
  `41acd1e6701336642fb6cdc014b2a648ed1e2474`. Two records store the manifest one
  level above the result. The earlier records, exact raw archive pins and trial
  generator come from [the clocks study](../../benchpress-clocks-6528-2026-12-27/METHODS.md)
  at the same performance revision.
* [reports.tsv](reports.tsv) gives SHA-256 of each complete manifest file, its
  accepted-cell index (including base and head) and the reader's printed
  report, including status 3 sets. The short ID is the first 16 hex digits
  of the manifest digest. Index and report bytes are identical across the
  pre-clock, instrumented and pinned current readers. Only the local
  `wfs_print` path runs. The production `report` command would fetch results.
* [audit.tsv](audit.tsv) counts the cells the production reader accepted.
  Status 0 is within, 1 over and 3 incomplete. An operational reader failure
  is not an over-limit decision. The accepted index must be present, end in
  a matching manifest row and agree with the other readers. Incomplete
  sets have zero **template** turns, even when they have valid cells or
  logged work. A missing duration is −1. The clock-only request-to-entry
  column includes settling and startup. It does not isolate a lock wait.
  The queued-to-marker column is a single censored observation from #5238.
* [profiles.tsv](profiles.tsv) has no header. Each line is a turn in its
  original order. Fields are manifest ID, source group, driver, number of
  corpora, terminal reader status, one-based turn, verification ns, held ns
  and count, followed by one triple per cell (zero-based sweep index,
  begin ns, end ns). Times are relative to holder entry. The second grid,
  offset by eight times the corpus count, holds the required full retests.
  No cell or service estimate from an incomplete result enters this file.
  A template models costs and an outcome. It cannot grant real evidence.
* [retirement.tsv](retirement.tsv) contains 21 hand-calculated expectations
  for a trial blocked behind a nightly job. Units are integer milliseconds.
  A marker of −1 means absent. See the queue tests for the exact sequence.

## Time reconstruction

For the two controls and five later complete controllers, keep the exact
within-turn offsets, verification and wrapper-independent held times. Check
each clock stream in isolation with the earlier `turns.c`, including its
start tick, run key, manifest and turn. Use each stream's own provenance as
its clock domain. No subtraction across machines, boots or separate streams.
Bind each measured cell index in order to the accepted index. A supersession
row is a statement of intent. It cannot authenticate itself or prove a grant.

The other complete records give centisecond hold logs. Match each cell name
in order and keep the full logged hold and verification. Split the remaining
time after verification and measured processes (first runs, warm-up and all
rounds) equally within that turn, assigning leftover nanoseconds in order to
the last cells. This residual includes reading, other cell costs and independent
log rounding. Its split only affects within-turn cutoff estimates.

For each nonfinal cell, compare 100 s with elapsed time plus the next
production budget from the accepted index. Use the same hold's longest cell
for a cold corpus, otherwise the pad-zero sample rate or the first pass of
the corresponding retest, allowing all 25 rounds and both extra rounds at
the planned copy count. Use the next start or logged end as the decision
time. Report any difference. Keep the actual turn boundaries for every arm.
The maximum is an observation over the selected records, not a cold bound.
