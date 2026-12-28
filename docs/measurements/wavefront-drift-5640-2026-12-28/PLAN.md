# Fixed-anchor drift, buster issue 5640

Freeze the record selection and alert rule before looking at the cold series.
Use buster-performance `41acd1e6701336642fb6cdc014b2a648ed1e2474`
and buster `1c4e6c05de1031a2c9f0b822fff075fa416a6d90`. Only offline reads.
Do not update a baseline, run the compiler on a workload or change the gate.

- Order by buster first parent, never receipt date. `main.tsv` is the full revision and PR from
  `git log --first-parent --reverse --format='%H %s' c4a534a^..1c4e6c05d | awk '{print $1 "\t" $5}'`.
- Check the warm December 17 and 21 endpoints, later stock stage observations and the separate
  fixed-flag RAD trace ledger. Keep absolute stage contributions and the unassigned residual.
  Mark input, trace instrumentation and build breaks. Never translate instruction deltas into elapsed time.
- Recover the proposed December 22 anchor `c03ccb0` from the enum and header-cache records.
  Compare nominal p0 only as historical context. These pairs predate the eight-pad sweep.
- `sweeps.tsv` lists the manifest SHA-256 prefix and relative path for the full default C eight-corpus
  order on input digest `ce1d858d12981bfd678ca4a05393fe2bfdbfc0e74be04d4ddd052db15481dc9c`.
  Include trials, controls and failed changes. Recover archived samples and require all 64 initial
  receipts. Record gaps. Do not select by head outcome or replace original cells with conditional retests.
- Compare **base** against the earliest complete main base within this panel, per corpus. Average
  copy medians after self, then take geometric means over the eight nominal pads. Give repeat sweeps
  at one revision equal log weight within that revision. Keep after-other and both main slots visible.
  Do not compound unrelated PR ratios. These are historical screens with unpaired sessions, varying
  tool builds and nominal placements. No inference of a per-merge wall-time verdict.
- Flag a lead when both main slots separately exceed the fixed reference by 1% for the same corpus
  at two successive distinct observed builds. Contrast a single crossing. Check slow-copy and
  placement sensitivity, replay same-binary controls and inject known sub-percent steps.
  Simulate whole eight-corpus vectors with a shared fixed reference and count any false alert
  across the whole trajectory. Report the limitations of within-run noise and independent evidence.

## Secondary checks added after inspecting the eight-corpus panel

- Keep the original result. Also check the first 13 rounds, a third crossing and the null without
  each repeated-binary pair. These checks are exploratory.
- Separately replay the two-corpus SQLite and shell panels in `pairs.tsv` as a sensitivity check
  on the early gaps and endpoints. Require first-parent bases and input digest
  `0045ff81ffaf9471289d7b159b754e03118791e392e82b70d457cecbf8b6f320`.
  Hold out the first sweep (an archived planted delay) as a positive control.
  Anchor on `010fbb96b` again, using this panel's own timings. Keep the two histories separate.
  Share neither observations nor calibration draws between panels.
