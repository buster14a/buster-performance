# buster#7190 verification and diagnostic sweep evidence (`wf_bench` two-program / two-level sweeps)

- **Issue / PR:** [buster14a/buster#7190](https://github.com/buster14a/buster/issues/7190) / [PR #7203](https://github.com/buster14a/buster/pull/7203) (part of #7187)
- **Branch:** `neon/astra-7187-7190`
- **Base commit:** `121f20e2cd45f65504e7a6a24e8e15cac48b23d1`
- **Reviewed & timed head commit:** `c69cbb5c1330f8fa23b6ca1c4d49c6a9789ea191` (tree `a871eeae55434380dfd8c4148e4d96722c7caff5`)
- **Toolchain:** pinned upstream Clang 23.1.4 (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), Zen 5 Release flags

## One-revision diagnostic sweep (`buster-opt -O0` over `buster-cc -O0` on Ryzen 7 9700X)

**Diagnostic comparison only — not pull-request speed evidence** (0 `evidence result speed` lines). Executed once after REVIEW CLEAR on `c69cbb5c1330f8fa23b6ca1c4d49c6a9789ea191` (manifest `baa6cf2b5ab148bc`, CPU 2, standard line & `exclusive.sh`, two clean holds of 94.16 s and 31.52 s, quiet settle 0.00 busy CPUs):

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0383 | 1.0456 | 1.0376 | 1.0381 | 1.0386 | 1.0418 | 1.0391 | 1.0346 | **1.0392** | 1.0456 |
| shell | 1.0515 | 1.0588 | 1.0515 | 1.0485 | 1.0524 | 1.0527 | 1.0484 | 1.0462 | **1.0513** | 1.0588 |

All 16 first-pass cells read >1% and completed automatic 4-copy/arm (8 copies/build) 25-round retests (32 raw files total in `sweep-cc-vs-opt0/results/raw/`). Slowest placement: **1.0588** (`shell` at `p528`).

## Files

- `sweep-cc-vs-opt0/`: diagnostic sweep bundle — `report.md`, `manifest`, `revisions`, `build-and-placements.log`, `commands-and-statuses.log`, `line.log`, `results/machine`, `results/run.log`, and all 32 `results/raw/*.raw` files (16 first-pass + 16 retests).
- `receipt-control.log`: throwaway production `receipt check` control test with moved `buster-cc` `wf_eval_expr` at unequal revisions (`base != head`): normal `buster-cc` report passes (exit 0, 142/142), substituted mixed report fails (exit 1, 134/142), even with manually appended `evidence base/head/program/end` envelope (exit 1, 134/142).
- `wf-bench-self-test.log`, `equalize-stack-misuse.log`, `targeted-isolation.log`, `faults/fault-{A,B,C}.{diff,log}`, `replay-legacy.log`, `queue-and-checks.log`: pre-timing verification logs on `c69cbb5c1330f8fa23b6ca1c4d49c6a9789ea191`.
