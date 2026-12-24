# The harness for calls and its fixes (buster#6356, #6284, #6099)

`wf_bench --sweep` of `bcc76e502` over its merge base `6ffb083ca` on the 9700X, for both drivers. The change to the compilers is where
an aggregate argument goes on the stack.

- [`buster-wf-cc`](cc/report.md): within the 1% gate, the slowest placement 1.0028 (`sqlite3` at p0 timed again with twice the copies).
- [`buster-wf-opt -O2`](opt/report.md): within the 1% gate, the slowest placement 1.0052.

`cc/` and `opt/` have each sweep's `manifest` (revisions, flags and hashes) and its samples in `raw/`.

The harness, its list of known failures and the way to run it are in buster: `tools/wavefront/wf_calls.c`.
