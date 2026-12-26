# Wavefront -O2 handoff on the Ryzen 7 9700X

[Tracking issue #5520](https://github.com/buster14a/buster/issues/5520). The first change, [#6502](https://github.com/buster14a/buster/pull/6502), is in main. See its [separate report](https://github.com/buster14a/buster-performance/tree/bf8ba4680a744cbab3666ad3eb03b9dc5d881d21/docs/measurements/wavefront-opt-6075-branch-exits-2026-12-26) for the full program, kernel and cold compiler scorecards, hot assembly, exact inputs and measurement code. That qualification applies only to that diff.

**[Resume from another checkout](CONTINUE.md)** with the in-flight comparison names, a progress snapshot, and exact commands for collecting all sweeps and diagnostics. See also the independent [predicate](../wavefront-opt-6075-predicate-values-2026-12-26) and [narrow comparison](../wavefront-opt-6075-compare-width-2026-12-26) records.

## Independent branches

The seven branches below preserve the original experiments. Each sweep measures the version of main at the start of that experiment. The manifest's first line gives the full revisions and all eight project names. Later edits on these branches were to tests, documentation or the equivalence checker. They did not change the measured compiler. Do not add independent speedups or treat them as one build. The follow-ups are handed off **pending cold qualification** unless a completed report is explicitly linked.

| Run | Issue | Branch and handoff tip | Sweep base → compiler | Scope |
|---|---|---|---|---|
| [t5](sweep/t5) | [#6075](https://github.com/buster14a/buster/issues/6075) | [codex/wf-pred-20261226](https://github.com/buster14a/buster/tree/codex/wf-pred-20261226) @ [47f3c39cf](https://github.com/buster14a/buster/commit/47f3c39cf7f4a4df647cfd85a271c7372db993cb) | `64f3782a4` → `88abff206` | Reuse adjacent predicates and invert including unordered |
| [n6](sweep/n6) | [#6075](https://github.com/buster14a/buster/issues/6075) | [codex/wf-compare-width](https://github.com/buster14a/buster/tree/codex/wf-compare-width) @ [f56868bb7](https://github.com/buster14a/buster/commit/f56868bb7a43ee2835e000707fb5220767e96946) | `4f7314b1d` → `8bb2f530e` | Compare narrow operands of like type, prove the widening identity |
| [m5](sweep/m5) | [#6292](https://github.com/buster14a/buster/issues/6292) | [codex/wf-frame-places](https://github.com/buster14a/buster/tree/codex/wf-frame-places) @ [7813a33e6](https://github.com/buster14a/buster/commit/7813a33e65309c2fc0e0780b4e2cb925e948808a) | `7b7c81d0a` → `7813a33e6` | Use frame displacements directly, including copies and fills |
| [f6](sweep/f6) | [#5520](https://github.com/buster14a/buster/issues/5520) | [codex/wf-forward-strings](https://github.com/buster14a/buster/tree/codex/wf-forward-strings) @ [f199a682d](https://github.com/buster14a/buster/commit/f199a682dd2448321cc71e9a9d88f9b11b7b66e3) | `7b7c81d0a` → `f199a682d` | Lower ordered forward byte copies and integer fills |
| [a6](sweep/a6) | [#5759](https://github.com/buster14a/buster/issues/5759) | [codex/wf-local-addresses](https://github.com/buster14a/buster/tree/codex/wf-local-addresses) @ [5afcfc514](https://github.com/buster14a/buster/commit/5afcfc514aaa33380c305facac0cca9c8e33ef7f) | `a4b60ac0f` → `ae7520d5b` | Use existing scope and address masks before allocating locals |
| [j6](sweep/j6) | [#6065](https://github.com/buster14a/buster/issues/6065) | [codex/wf-static-labels](https://github.com/buster14a/buster/tree/codex/wf-static-labels) @ [bb0b8a486](https://github.com/buster14a/buster/commit/bb0b8a4869e285e8b9e67d5959a32077cc72ced6) | `a4b60ac0f` → `4d289ae59` | Relocate static label tables to the final indirect edge |
| [h6](sweep/h6) | [#5620](https://github.com/buster14a/buster/issues/5620) | [codex/wf-home-reads-20261226](https://github.com/buster14a/buster/tree/codex/wf-home-reads-20261226) @ [04e3a3acf](https://github.com/buster14a/buster/commit/04e3a3acf18434f8d850644d7ed024452f90c654) | `d4857bbeb` → `04e3a3acf` | Historical control only. Overlaps #6482 and #6485 |

## Collect a running sweep from another checkout

Each [sweep](sweep) subdirectory contains the **original** manifest and owner file. Together they identify an existing run. Preserve their bytes. The local report command fetches the results over Tailscale. It does not need the sixteen binaries or another send. Copy these two files to a fresh directory, since the tool replaces its local results directory. With a build of `wf_bench` from the measured revision, an authenticated connection to the shared host and this record in `$R`, run

```bash
export BUSTER_SWEEP_DRIVER=buster-wf-opt
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
tag=t5
d=$(mktemp -d)
cp "$R/sweep/$tag"/{manifest,owner} "$d/"
clang -std=c17 -O2 -Wall -Wextra -Werror "$R/kit/cold.c" -lm -o "$d/cold"
rc=0
build/wf_bench --sweep report "$d" >"$d/report.md" || rc=$?
printf 'report status %s\n' "$rc"
if [ "$rc" = 0 ] || [ "$rc" = 1 ]; then
    "$d/cold" "$d/results/raw" >"$d/cold.tsv" 2>"$d/pads.tsv"
fi
```

Status 3 means unfinished. Repeat only the report. Status 1 can indicate a gate failure. Inspect diagnostics, every slow placement and any automatic repeat. On a completed report preserve the raw samples, manifest, machine, controls, report and [absolute-time summary code](kit/cold.c). Exclude other sessions' wait notices from public logs. The gate uses the official report. A faster mean does not excuse a placement over 1%.

The [common build and qualification procedure](https://github.com/buster14a/buster-performance/tree/bf8ba4680a744cbab3666ad3eb03b9dc5d881d21/docs/measurements/wavefront-opt-6075-branch-exits-2026-12-26/REPRODUCE.md) includes the host tools, scripts, target flags, CPU 2 lock protocol, fresh processes, full checks and standalone objects. If the measured source or its base changes in a way that can affect timings, build a **new** comparison using `BUSTER_SWEEP_BASE` and the new head. The existing sweeps and the direct tests use a single thread. No cache or previously compiled input substitutes for compiling a project.

## Correctness and integration

[Logs](checks) cover the default wavefront gates, ABI and native checks, sanitizers, Csmith, generator, equivalence and the separate strict optimizer M0 run. Keep these details with the results.

- N6 originally reported two new SQLite differences in the equivalence checker. Its two checker commits cap recursive inlining and normalize comparisons with identical extensions. The [full equivalence rerun](checks/n6-eq.gates) passed with the existing known outcomes.
- M5's first run exposed a missing frame-fill fault in the test. The next commit corrected the test, then [the remaining gates](checks/m5-tail.gates) passed.
- The [first J6 run](checks/j6.gates) hit a time limit in the atomic fixture. The [repeat](checks/j6again.gates) passed. The first M0 command used a nonexistent driver alias. [M0 with the correct driver](checks/m0-j6) passed.
- Extra YARPGen campaigns for T5 and N6 returned nonzero. Keep the timeouts and reruns with each record. They are separate from the successful mandatory gates.
- The first six changes applied cleanly in separate temporary trees with main `8671b803caeeabb82d07de577e7214394ef0c2b3`, which includes #6502. The B1 suites `uT`, `uN`, `uA` and `uJ` each passed 30/30 on those trees. These are compatibility checks. They do not measure performance on that new base.
- H6 is kept to evaluate design history. The narrow solver competes with the work in #6485 and the SSA liveness baseline has moved. Coordinate before taking it further. Keep the separate wide solver independent.

Open a separate Buster PR for each qualified change with its exact base, head, full report, limitations and a permanent link to evidence. Keep unfinished or failed experiments as such. Do not merge as part of this handoff.

The six provisional integration builds also passed the full local program oracles, including the loop suites. `checks/oracle-u*`, `checks/integration-trees` and the matching build logs identify them.

## Experiment archive

[Program and stage measurements, regressions and open design questions](PILOTS.md) · [Reproduction and patch bases](REPRODUCE.md) · [Prototype patches](kit) · [Raw program runs](time) · [Assembly](assembly) · [Compiler counters](compiler)
