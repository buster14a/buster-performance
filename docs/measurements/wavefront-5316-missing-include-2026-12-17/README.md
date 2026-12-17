# #5316: a missing active `#include` fails (buster PR #5339)

Raw evidence for [buster14a/buster#5339](https://github.com/buster14a/buster/pull/5339), part of
[#5316](https://github.com/buster14a/buster/issues/5316). Base: main `972214c8`. Head: tree `b564cb39`, identical to
the PR head `1e62acb8`, which only rewords its commit messages. Everything below ran on benchpress (Ryzen 7 9700X)
under `exclusive.sh`, one hold per run, built with the pinned clang
(`~/.cache/buster/benchpress-clang/efdd1dbd…/bin/clang`). `acceptance.sh` ran in a cloud container.

## Files

- `gates.log`, `gates2.log`: `wf_gates` at the first commit and at the final tree, both `ALL PASS` 9/9 (`run-gates.sh`
  gives the corpus flags; the default `~/buster-fast-bench/wf-*` corpora are gone from benchpress).
- `ident.sh`, `ident.log`: `buster-wf-cc` objects from base vs head, 1,391 units (SQLite, shell, 33 Lua, 1,356 musl):
  all identical, no failures.
- `acceptance.sh`: the card's acceptance tests 1–6 (16 checks, all PASS; see the PR body).
- `bench/build.sh`: base and head `buster-wf-cc` at `WF_PAD_BYTES` 64, 1040 and 2600, plus `wf_bench`;
  `binaries.sha256`, `bench/bin/*.nm` (hot symbols per binary).
- `bench/bench.sh`, `bench/logs/{sqlite,hdrs,musl}.{log,raw}`, `bench/run-*.out`: `wf_bench --pair`, six arms
  interleaved, `--repeat 2` (after-itself state), 21/31/15 counted rounds.
- `bench/hdrs.c`: the header-heavy unit (64 glibc/POSIX headers, `_GNU_SOURCE`).
- `bench/stages.sh`, `bench/logs/stages.log`: `buster-wf --perf-stages 9`, base, head, head, base.

## Timing: main vs head (after-itself medians, ms)

| unit | main p64 / p1040 / p2600 | head p64 / p1040 / p2600 | mean main → head | per placement | main's spread |
|---|---|---|---|---|---|
| `sqlite3.c` (9.5 MB) | 8.513 / 8.546 / 8.491 | 8.522 / 8.544 / 8.504 | 8.517 → 8.523 (+0.08%) | +0.11%, −0.02%, +0.15% | 0.65% |
| `hdrs.c` (64 headers) | 2.269 / 2.272 / 2.266 | 2.264 / 2.261 / 2.277 | 2.269 → 2.267 (−0.07%) | −0.22%, −0.48%, +0.49% | 0.26% (head 0.71%) |
| musl batch (1,336 units) | 25.229 / 25.131 / 25.026 | 25.054 / 25.085 / 25.076 | 25.129 → 25.072 (−0.23%) | −0.69%, −0.18%, +0.20% | 0.81% |

Every difference is within an arm's own placement spread. On `--perf-stages`, instructions are identical in
every stage: `sqlite3.c` 99.370M total and 10.276M in PP, `hdrs.c` 20.185M and 5.182M, musl `vfprintf.c` 3.707M and
0.318M. PP cycles on `sqlite3.c` read 5.008/5.002 M (base) vs 5.044/5.060 M (head). The untouched LEX stage reads
9.797/9.780 vs 9.784/9.832, so the shift is the same size as placement noise. `hdrs.c`'s PP reads 1.638/1.644 vs
1.643/1.645. The change adds no instructions on these inputs, since the new branch runs only when a header is
missing. No regression.
