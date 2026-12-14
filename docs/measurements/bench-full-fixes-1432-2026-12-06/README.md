# Fixes for the failed `/bench full` of buster#1432 (2026-12-06)

The `/bench full` acceptance run of buster#1432 ([run 47635530106](https://github.com/buster14a/buster/actions/runs/47635530106),
record [`bench-full-acceptance-1432-2026-12-06`](../bench-full-acceptance-1432-2026-12-06/)) failed in two blocks. This record
holds the checks behind their fixes, all on Benchpress (Ryzen 7 9700X) under `exclusive.sh`, each build and each
measurement holding the lock for itself alone.

## Block-1: the collector's counters (buster#4285)

[buster#4285](https://github.com/buster14a/buster/pull/4285) adds `time-runs --uncounted`, which opens no counters.
`tools/ci/bench-run.sh` passes it to the collector that wraps each requested group. [c074-ab.sh](c074-uncounted/c074-ab.sh)
built the pull request's head `68485a3af872fa5dcaf58179a6f44708dc5af95d` natively (`./build.sh --config Release`) and
ran c074's `measure-tier1-rows` (with `--runs 3`) nested as a requested group nests it:

`time-runs` → `sh -c` → `measure-tier1-rows` → each lexer program, which counts itself.

The run took one warm-up and one measured run on CPU 2, once with the collector counting, as main's does now, and once
with `--uncounted`.

| Collector | Lexer rows rejected | `measure-tier1-rows` status | Collector's own counts |
| --- | ---: | ---: | --- |
| counting (main's) | all 3 in each run, `FAILED (status 0, counted 0)` in the warm-up | 1 | 0 (multiplexed) |
| `--uncounted` | 0 | 0 | none opened |

- **Counting.** In each run, all three lexer rows were rejected in the warm-up, including clang -O2's, which escaped in block-1
  ([rows](c074-uncounted/c074-counted-rows.txt), [timing](c074-uncounted/c074-counted-timing.txt)).
- **`--uncounted`.** Every row was counted, with user instructions the same across runs: Tier 0 920.03 M,
  `--tier1` 240.54 M, clang -O2 145.24 M ([rows](c074-uncounted/c074-uncounted-rows.txt),
  [timing](c074-uncounted/c074-uncounted-timing.txt)).
- **The lexers' own counters** read the same in both: 45.4, 2.2 and 0.76 cycles/B. So the programs ran the same way;
  only the nested counters changed.
- [ab.log](c074-uncounted/ab.log) is the script's summary, and [build-pr-tail.txt](c074-uncounted/build-pr-tail.txt) the
  build's last lines.

## Block-2: sqlite3.c's count (c077)

### Method

[sqlite-count-bisect/](sqlite-count-bisect/) counts the default compile of the frozen `sqlite3.c` (corpus
`391e729af658`, SHA-256 checked first) at main's merges, each built from a clone with `./build.sh --config Release`
(native).
- **Command.** [count-sqlite.sh](sqlite-count-bisect/count-sqlite.sh) runs c077's own `measure-compile --runs 3` on
  CPU 2: `--tape -c` before #4132's switch, plain `-c` from it on.
- **Scripts.** [bisect-bp.sh](sqlite-count-bisect/bisect-bp.sh) runs main's line and
  [bisect-branch.sh](sqlite-count-bisect/bisect-branch.sh) #4132's branch, each a lock per build and per count.
- **Logs.** Each count's log is in [counts/](sqlite-count-bisect/counts/), the runs' summaries in `run*.log` and
  `branch*.log`.
- **Agreement with CI's readings.** #4147's tree read 158,646,865 (the file stated 158,648,585), and main `a8dcf3e14`
  read 156,991,639 (the file's history says 156,992,251).

### Main's first-parent line

| Merge | Commit | Count | Move |
| --- | --- | ---: | ---: |
| #4147 | `07eb8e2c0` | 158,646,865 | |
| to #4190 (12 merges) | `d6b09dc50` | 159,461,025 | +0.51% |
| **#4132**, #3820 step 1's switch | `4ac7e36c0` | 165,552,947 | **+3.82%** |
| #4141, #4178 | `3866c56df` | 165,552,769 | 0.00% |
| #4187 | `fe606dc70` | 165,615,614 | +0.04% |
| #4192, #4138, #4238 | `591953a4e` | 165,602,087 | -0.01% |
| **#4200**, callee-saved homes | `bd9bf13a9` | 173,266,509 | **+4.63%** |
| #4267, #4272, #4259, #4266 | `1c77ae52a` | 173,379,578 | +0.07% |
| to #4275 (8 merges) | `403b06848` | 173,370,812 | -0.01% |
| #4257, #4276, #4236, #4254 | `f644c7c3e` | 173,836,149 | +0.27% |
| #4278 | `4f96aa2a2` | 173,850,541 | +0.01% |
| #4260 | `bc83b54a6` | 174,034,036 | +0.11% |

Notes on the plain and `--tape` counts:
- `--tape -c` at `4ac7e36c0` read 165,555,110, the same as plain `-c`.
- At the switch commit `be9387997`, plain `-c` read 165,057,119 and `--tape -c` 165,059,289.
- So the switch to plain `-c` moved nothing. The rise is the tape path's own work.

### #4132's branch

The branch merged main several times, so its points carry main's moves too. The pairs below separate them:

| Point | Count | Against | Move |
| --- | ---: | --- | ---: |
| `a8dcf3e14` (main) | 156,991,639 | | |
| `594fb0a06` (the branch through `a06232fd7`, with main `a8dcf3e14`) | 160,761,348 | `a8dcf3e14` | **+3.77 M** |
| `d8e707a1a` (-Wunsequenced: `efd89e5b1` to `d8e707a1a`) | 162,352,136 | `594fb0a06` | **+1.59 M** |
| `2270b88f1` (main `eeb388824` merged, with #4147) | 164,376,254 | `d8e707a1a` | +2.02 M (#4147's +1.66 M and main) |
| `c84011a1f` (to `0e4c808d3`, main `4d46c0431` merged) | 165,059,536 | `2270b88f1` | +0.68 M |
| `be9387997` (plain `-c`) | 165,057,119 | `c84011a1f` | 0.00 M |
| `bd2a275ea` (main `10815399a` merged) | 165,528,744 | `be9387997` | +0.47 M |
| `bfe5a75c4` (main `59edac948` merged) | 165,552,953 | `bd2a275ea` | +0.02 M |

Against main's own +0.81 M over the same span, the branch's net is the +6.09 M that `4ac7e36c0` adds over `d6b09dc50`:
- **Before -Wunsequenced, +3.77 M:** leaving the path where clang refuses a declared name, a pointer's and records'
  own const, values that are no object, unevaluated strings, UCNs, visibility, `__alignof__`, const divisors,
  initializer overrides, literal ranges, null arguments and type-name attributes.
- **-Wunsequenced, +1.59 M.**
- **The rest, +0.73 M.**

The commits themselves, each counted against the commit before it on one main base:

| Commit | What it adds | Count | Move |
| --- | --- | ---: | ---: |
| `8ebde6365` | main, the branch's base | 155,873,406 | |
| `c471518d7` | leaves where clang refuses a declared name; musl's warnings gated on `-w` | 155,917,448 | +0.04 M |
| `bd0991aca` | **a pointer's own const and records' const fields kept on the path** | 157,722,306 | **+1.80 M** |
| `29e75a058` | main, merged at `b869170c2` (157,840,269) | 155,983,624 | |
| `d88d78353` | leaves where a value that is no object is assigned or addressed | 158,193,155 | +0.35 M |
| `bf7e9eb50` | unevaluated strings, UCNs, visibility, `__alignof__`, const divisors | 158,874,976 | +0.68 M |
| `a06232fd7` | initializer overrides, literal ranges, null arguments, type-name attributes | 159,844,926 | +0.97 M |
| `594fb0a06` | main `a8dcf3e14` (156,991,639) merged | 160,761,348 | |
| `efd89e5b1` | **-Wunsequenced** | 162,777,524 | **+2.02 M** |
| `d8e707a1a` | -Wunsequenced's first look by pairs, and its own-operand rule | 162,352,136 | -0.43 M |

`bd0991aca`'s code is a flags byte on values, an extra shift and OR in the const check, and a record bit tested on
assignment. None of that is new work in a loop, so its 1.80 M is probably the hot functions' code (`tape_cc_member`,
`tape_cc_reduce`, `tape_cc_assign`), which a profile would show.

The hosted proxy, `tools/ci/compile-count.sh`, counts front-end blocks in an instrumented build. It read the branch
as -0.02%. -Wunsequenced's full-expression bookkeeping is written as "no branch, no call", so that the proxy's count
stays the same where nothing is looked at (`c_tape_sequence.c`'s header). The 9700X's user instructions still pay
for it. #3817 holds step 1's moves to zero or less, so this +3.82% is a regression.

### Main's count as c077 reads it

[c077-main.sh](sqlite-count-bisect/c077/c077-main.sh) built main `dc89a09ff` as `9700x.yml` does
(`BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release`; `build/compiler` SHA-256
`a214a343be9ec6703f9479d7e68a2c0687ed81fe01a9f1b84da0da3eb823a063`). It ran c077's step as written
([c077-step.sh](sqlite-count-bisect/c077/c077-step.sh)) twice, each under the lock alone. The medians were
**174,222,426** and 174,221,973 (+9.817%), with runs between 174,222,396 and 174,222,522
([round 1](sqlite-count-bisect/c077/c077-dc89a09ff-1.log), [round 2](sqlite-count-bisect/c077/c077-dc89a09ff-2.log)).

The owner chose to state that count with each move attributed, so that the step holds main again. #3820's step 1 and
#4200's homes are to win theirs back and state the counts they read.
