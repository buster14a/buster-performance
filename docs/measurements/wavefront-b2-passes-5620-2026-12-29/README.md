# B2's compile time, item 3 of #5620: what an unfinished session left (2026-12-29)

**No arm of item 3 was timed.** An OpenAI Codex session (thread `6b32f255-7ccc-83ed-9d33-9395758a1060`) prepared the comparison
of K5, W9 and other ways to schedule or store B2's liveness for
[buster#5620](https://github.com/buster14a/buster/issues/5620), and stopped before the first run on the 9700X. This
record was recovered from its exported transcript, which has its commands and prose but no command output.

"Reported" below means that only the transcript's prose says so. "Checked" was run again on 2026-12-29 on
buster `43a150288` in a cloud container.

## Arms

Base: buster `4f3f37c27` (arm A, with #6521). `new` is `1c0dde194`. W6, W8, W9 and K5 are the patches of
`wavefront-opt-5520-handoff-2026-12-26/kit`, the others those of `wavefront-b2-schedules-5620-2026-12-27/kit`.

| Arm | What | Result |
|---|---|---|
| K5 | reverse search for operands | reported: same bytes as A at all four points; 41,868 functions agree with the IR on 3,197,196 inputs. Checked: applies to `43a150288`, passes B2's self-test with the new cases |
| W9 | loop summaries and pushes for more than 64 homes | reported: same bytes at all four points; visits of the wide solver 122,551 -> 19,895 over the three captures. Checked: applies, passes the self-test |
| WK | W9 and K5 | reported: same bytes at all four points. Checked: applies, passes the self-test |
| D, H | dense, and dense then dirty ranks | **rejected** (reported): the same live sets by value, but other numbers for cross-block values in 6 functions of RAD and 3 of SQLite |
| A0, S, W6, W8, P, U | A's schedule in the same source, read-seeded, two older ones, compact rows, reused vector | built and copied to the 9700X. The transcript has no result for each |
| X | read call metadata and constants from B1's rows instead of copying them (`kit/X-aux.patch`) | reported: same bytes at all four points on fresh captures. Checked: no longer applies to main |
| Y | the same for metadata and alias numbers only (`kit/Y-extra.patch`) | no result named. Checked: no longer applies to main |
| L | build a block's liveness in the result's own rows (`kit/L-inplace.patch`) | reported: same bytes at all four points on fresh captures. Checked: applies, also on top of the arena fix, and with that passes the self-test |
| Z | X, L and the arena fix (`kit/Z-aux-inplace-guard.patch`) | no result named. Checked: no longer applies to main |

The four points are the live state, the virtual operations, the machine operations (WFMOP1) and the encoder's input.
The patches of X, Y, L and Z are new: `kit/variant.py` made them again from `1c0dde194`.

## The arena fault

`wf_b2_soa_dce_homes_le64` wrote past the arena's limit with 64 homes and 18 branch copies. Checked: the test fails on
`43a150288` ("wrote past 8000 bytes") and passes with the guard. The fix and the tests are on buster's branch
`claude/elegant-fermi-z2mzj6` ([buster#6906](https://github.com/buster14a/buster/pull/6906)). The fix alone was timed
on the 9700X: `buster-opt -O2` takes 1.0007 of the base for sqlite3 and 0.9993 for shell, 1.0019 at the slowest
placement (`sweep-6906/report.md`).

Two DeepSeek workers were to write tests for K5 and W9. Both ran out of time. The one for K5 left
`kit/flash-ties-original.patch`, which doesn't compile; the repaired cases are on the branch. The one for W9 left nothing.

## Going on

- `kit/compare`, `hold` and `pilot` are the paired runner for the 9700X, with the lock. It was never started.
  `~/buster-fast-bench/5620-codex-6b32f255/stage` on `benchpress` still had the binaries on 2026-12-29; `hashes` lists them.
- `kit/prepare`, `build`, `check`, `qualify`, `history` and `diagnose.c` build the arms and compare them. Their paths
  start with `/workspace/scratch`, the old container's; `kit/env` sets them.
- `kit/variant.py` is a set of text replacements that needs `1c0dde194`'s sources. Use the patches instead.
