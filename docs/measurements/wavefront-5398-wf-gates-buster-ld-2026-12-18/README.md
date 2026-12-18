# wf_gates linking with buster-ld (buster#5398)

`tools/wavefront/wf_gates.c` at buster `c4cd90d5` (branch `claude/clever-knuth-yh7yt6-5398`), on `benchpress`
(Ryzen 7 9700X), 2026-12-18. `gates.sh` ran each gate in its own `exclusive.sh` hold, with the same `wf_gates`
binary, tree and `--tmp` directory, under `--linker built` (the new default: `buster-ld` compiled from the tree by
the `build` gate) and `--linker clang` (the previous `clang -no-pie` links, `ld.bfd`). Corpora: c-testsuite
`4332-claude/build/c-testsuite/tests/single-exec`, Lua `census-5321-5287/corpora`, RAD
`census-5254-5282-5289/corpora/rad`, the default preprocessor corpus. Clang: the benchpress pinned clang 23.

Every gate passes under both linkers (`run.log`, `logs/`). Gate wall times, as `wf_gates` prints them:

| Gate | `--linker built` (s) | `--linker clang` (s) |
| --- | ---: | ---: |
| build | 29.85 | 29.49 |
| self | 6.33 | 6.31 |
| tile | 0.20 | 0.19 |
| ctest | 0.34, 0.32 | 2.68, 2.68 |
| sqlite | 1.31 | 1.32 |
| lua | 0.48 | 0.50 |
| musl | 0.11 | 0.11 |
| rad | 6.25 | 6.26 |
| san | 0.51 | 0.51 |
| **sum (first runs)** | **45.38** | **47.37** |

- c-testsuite's 220 links: the gate goes from 2.68 s to 0.33 s (8.1x); `clang -###` runs once for the 220 links,
  which then reuse its command with each test's object and output.
- The `build` gate compiles `buster-ld` (about 33-40 s of one core in a cloud container) beside the three drivers;
  on the 9700X it adds 0.36 s to the gate's wall time.
- The other gates link the clang -O0 references with `clang -no-pie` in both arms (by design: the oracle doesn't
  depend on `buster-ld`), so only their wavefront links (tens of milliseconds) change.

`run-run1.log` and `logs-run1/` are the first attempt, which stopped at the musl gate under `buster-ld`: its run
set passed a `.c` harness to the link, so `clang -###` printed a compile job and a link reading the job's temporary
object. The fix (compile the harness first; refuse a multi-job command) is in `c4cd90d5`.
