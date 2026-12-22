# resolve.resolve against #4871's build (buster#6033, PR buster#6045)

2026-12-22, Ryzen 7 9700X, every run under `exclusive.sh`. Inputs: [linker-matrix-5842-2026-12-22](../linker-matrix-5842-2026-12-22/README.md).

## The gate

PR `ba365b6ff` against main `33c9b2e17`, each at four 16-byte offsets (`gate/`, `scripts/dealv.py`, `scripts/gatev.py`; the
binaries' SHA-256s are in `gate/binv.sha256`). Every round shuffles the builds and deals eight output files out anew. A
round's ratio is the geometric mean over the offsets; intervals are 95% bootstraps over rounds.

| Input | Lanes | Rounds | This PR / main, median | mean | Each offset |
| --- | --- | ---: | ---: | ---: | --- |
| hello_pie | 1t | 1291 | 0.995 [0.990, 1.001] | 1.002 [0.997, 1.008] | 1.000 1.001 0.997 0.995 |
| hello_pie | mt | 1291 | 0.999 [0.995, 1.004] | 1.005 [0.999, 1.012] | 0.996 0.995 0.998 1.008 |
| hello_static | 1t | 1070 | 0.998 [0.993, 1.003] | 1.003 [0.999, 1.007] | 1.002 1.004 1.001 1.005 |
| hello_static | mt | 1070 | 0.997 [0.992, 1.003] | 1.003 [0.998, 1.008] | 1.001 0.992 0.999 1.003 |
| sqlite_o | 1t | 1135 | 0.998 [0.993, 1.005] | 1.002 [0.997, 1.007] | 1.011 0.996 0.990 1.010 |
| sqlite_o | mt | 1135 | 1.000 [0.995, 1.009] | 1.009 [1.002, 1.015] | 1.017 1.011 1.006 0.998 |
| sqlite_g | 1t | 1051 | 0.999 [0.996, 1.003] | 1.001 [0.997, 1.004] | 0.995 1.002 1.008 1.000 |
| sqlite_g | mt | 1051 | 0.999 [0.991, 1.007] | 1.004 [0.998, 1.010] | 1.003 0.995 0.996 1.003 |
| raddbg | 1t | 936 | 0.999 [0.996, 1.002] | 1.000 [0.998, 1.002] | 1.001 1.000 1.000 1.003 |
| raddbg | mt | 936 | 1.003 [0.997, 1.009] | 1.001 [0.996, 1.005] | 0.997 0.991 1.000 1.005 |
| buster_self | 1t | 149 | 1.002 [0.995, 1.005] | 1.000 [0.998, 1.003] | 0.999 0.999 0.999 1.003 |
| buster_self | mt | 149 | 1.003 [0.988, 1.009] | 1.002 [0.994, 1.010] | 0.999 0.998 0.997 0.996 |
| synth_o | 1t | 372 | 0.993 [0.991, 0.994] | 0.993 [0.992, 0.995] | 0.995 0.994 0.993 0.990 |
| synth_o | mt | 372 | 0.999 [0.989, 1.006] | 0.999 [0.992, 1.007] | 0.997 0.990 0.999 0.999 |
| synth_g | 1t | 252 | 0.995 [0.993, 0.996] | 0.995 [0.993, 0.996] | 0.996 0.993 0.994 0.995 |
| synth_g | mt | 1081 | 0.997 [0.993, 1.001] | 1.000 [0.996, 1.003] | 0.991 0.997 0.998 0.999 |
| synthcpp_o | 1t | 259 | 0.994 [0.992, 0.995] | 0.993 [0.992, 0.995] | 0.993 0.996 0.992 0.998 |
| synthcpp_o | mt | 259 | 0.995 [0.985, 1.006] | 0.997 [0.987, 1.007] | 0.997 0.999 0.989 0.998 |
| synthcpp_g | 1t | 58 | 1.002 [0.993, 1.006] | 0.999 [0.995, 1.004] | 0.998 0.998 0.997 0.998 |
| synthcpp_g | mt | 708 | 1.000 [0.997, 1.002] | 1.000 [0.998, 1.002] | 1.002 1.001 1.000 0.999 |

The two `-g` inputs on default lanes were first over +1% by their upper bound (`*.1`, `*.2`: 1.005 [1.000, 1.012] and 1.008
[0.998, 1.017]), so they ran again on default lanes alone; the rows above pool all of it. The later holds by themselves
also pass.

## Cause

`foreign_fold`, a call for each symbol record, was inlined in #4871's build. #5025's and #5037's code in
`foreign_win_record` made clang stop. `variants/` has what each edit is worth, on one lane against #4871's build:

- `flags-inlining-old-body.txt`: #5827's flags change nothing; main with the old `foreign_win_record` is 4% faster than #4871.
- `fold.txt`: main 1.051 and 1.048 (C and C++ objects); with `foreign_fold` inlined and versions in a function of their own
  (`vfold`, the PR) 1.009 and 1.011.
- `more-inlining.txt`: inlining its callers too gains nothing.

## What failed on the way

- **The PR's first head, `47fb017e9`,** also set the reference flags with a shift. On default lanes `resolve.winners` then took
  0.7 ms more than its median in 11 to 14 of 100 links, not 3 to 6, and links of the C objects took 1.2% to 1.4% longer
  (`default-lanes-stalls.txt`, from `var.*.jsonl`, which keep three of its columns; `first-head-dealt.txt`). Why the shape of that loop brings stalls isn't known.
- **An output file of its own for each build** decided the C++ `-g` rows: three copies of one binary that share an output file
  agree to 0.1% in a hold, and the same binary moves by up to 6% between holds (`output-file.txt`). Deal the output files
  out by round. The gates of buster#5984 and buster#6022 didn't.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnvoWbXHPfhHiGrrCn4)
Model: Anthropic / claude-opus-5-6
