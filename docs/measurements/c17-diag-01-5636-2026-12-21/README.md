# c17-diag-01: first report (buster#5636)

The first run of the C17 diagnostic pairs that
[buster#5636](https://github.com/buster14a/buster/issues/5636) asks for: six ids, each a `-bad` unit with one
constraint violation and a minimally changed `-ok` control, compiled alone and compile-only. Nothing was linked or
run. Advisory: Wavefront's results are reported, not gated.

| | Diagnostics | Refusals | Controls | Pairs | Location parity |
| --- | --- | --- | --- | --- | --- |
| Clang 23.1.8, `-std=c17 -pedantic-errors` (reference) | 6/6 | 6/6 | 6/6 | 6/6 | 6/6 |
| `buster-wf-cc -std=c17` | **0/6** | 0/6 | 6/6 | 0/6 | 0/6 |

`buster-wf-cc` compiled all twelve units with exit 0, no output and a fresh object and depfile. Each `-bad`
half reads `missing`, which is silent acceptance, not a wrong-stage failure. The engine fixes belong to
[buster#5564](https://github.com/buster14a/buster/issues/5564).

## Inputs

- Shard, checker and manifest: buster `46be95b1bebc62038279b4169290f0df144efc44` (branch `claude/tender-turing-2v6fmy`),
  `tests/wavefront/diag/`. `check_pairs.c` SHA-256
  `af69332b1b53a0890313f642d9b0c76451026329b8153bab3df5c43519a354b5`. `c17-diag-01/manifest.tsv` freezes
  each unit's SHA-256.
- `buster-wf-cc`: built from that commit's engine sources (unchanged from main `e5323c4`) in a cloud
  container (Intel Xeon with AVX-512, not the 9700X). This is a correctness run, so no timings were taken.
  Build command:
  `clang -O2 -march=native -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o build/buster-wf-cc`.
  SHA-256 `e788966e75ced21ce0901db432c23fcfd10d230255e8feea2514423bbf0562bf`.
- Reference: `Ubuntu clang version 23.1.8 (++20261215074230+8bd1f7f0e771-1~exp1~20261215074251.108)`.

## Files

- `check.log`: the output of `sh tests/wavefront/diag/check.sh build/buster-wf-cc clang report.tsv`, exit 0.
  It includes the self-test and the `true` control candidate.
- `report.tsv`: one row per run (Clang, then `buster-wf-cc`) with the actual argv, exit, diagnostic verdict,
  promise verdict, unit and pair verdicts, object and depfile states, location, severity, message, diagnostic
  count and the whole of standard error.
