# Completed measurements from the December 26 handoff

The [handoff](../wavefront-opt-5520-handoff-2026-12-26/CONTINUE.md) left seven compiler comparisons in progress. I retrieved the existing samples without restarting the jobs. The owner and manifest for each matched the originals byte for byte. The manifests give the measured base and head. A later branch tip can have a different hash.

## Cold compiles

There are 448 project and placement pairs, plus nine repeats. I used the pre-move reporter on those samples and checked the deciding medians separately. The CPU name used for display comes from the same 9700X on December 27. The original timing files have no CPU name field. Each table link gives the head / base ratios, copy controls and placements for just that experiment.

| Arm | Measured base → head | Largest ratio at | Base ms | Head ms | Ratio | Within 1% |
|---|---|---|---:|---:|---:|---:|
| [T5](handoff/t5/report.md) adjacent predicates | `64f3782a4` → `88abff206` | [musl p0](handoff/t5/pads.tsv) | 70.407 | 70.707 | 1.00426 | 64/64 |
| [N6](handoff/n6/report.md) narrow compares | `4f7314b1d` → `8bb2f530e` | [sqlite3 p3696](handoff/n6/pads.tsv) | 37.314 | 37.519 | 1.00549 | 64/64 |
| [M5](handoff/m5/report.md) frame addresses | `7b7c81d0a` → `7813a33e6` | [musl p3696](handoff/m5/pads.tsv) | 69.653 | 70.288 | 1.00911 | 64/64 |
| [F6](handoff/f6/report.md) copies and fills | `7b7c81d0a` → `f199a682d` | [ctest220 p0](handoff/f6/pads.tsv) | 6.299 | 6.448 | **1.02369** | 61/64 |
| [A6](handoff/a6/report.md) local addresses | `a4b60ac0f` → `ae7520d5b` | [musl p1056](handoff/a6/pads.tsv) | 69.536 | 70.100 | 1.00811 | 64/64 |
| [J6](handoff/j6/report.md) static labels | `a4b60ac0f` → `4d289ae59` | [ctest220 p2640](handoff/j6/pads.tsv) | 6.305 | 6.400 | **1.01517** | 62/64 |
| [H6](handoff/h6/report.md) home reads | `d4857bbeb` → `04e3a3acf` | [ctest220 p2112](handoff/h6/pads.tsv) | 6.304 | 6.328 | 1.00385 | 64/64 |

F6 also lost 1.077% on Lua p0 and 1.284% on musl p3696. J6 also lost 1.512% on ctest220 p1584. All five losses are after the repeat with four copies per label. Each fails its own gate. J6 predates the separate static-label PR #6539. A6 concerns address checks, a different change from promotion PR #6525.

The [later N6 check](handoff/n6-yarpgen-recheck) got the right result for YARPGen 1018 at all four levels. The original [timeout](../wavefront-opt-6075-compare-width-2026-12-26/checks/n6.yarpgen) remains in that record. Five other cases (86, 108, 979, 1003 and 1391) were refused at all four levels. Refusals count separately from answers.

## Whole programs

The [last J6 pair](handoff/whole-jlabels-37.tsv) completes [the first three](../wavefront-opt-5520-handoff-2026-12-26/time/). All three retrieved files matched the published samples. The four pairs have 2,240 observations. J6 over `ba4` took **0.97488** times the wall time for the Lua sum (228.211 versus 234.092 ms) and **0.99577** across six programs. [Lua won at all eight layouts](handoff/j6.tsv), including `tables` at 0.92404 times the wall time and 0.88135 times the instructions. Removing one layout at a time puts the Lua ratio between 0.97261 and 0.97765. This measures a static table. The shared indirect branch is still present.

The [layout](handoff/jlabels.layouts.tsv) and [program](handoff/jlabels.programs.tsv) tables keep the original A5 label. In [the handoff's text hashes](../wavefront-opt-5520-handoff-2026-12-26/time/all8.tsv), A5 matches A6 and J1q matches J6 on 64 of 64 entries each. The unrelated `whole-lines` comparison had only the 0/4 pair available. I omitted it from the scores.

## Cost inside the emitter

[The missing counters](handoff/emit3) cover all 315 combinations of five rounds, three compiler placements, three units and seven positions. Each round includes two copies of `ba4`. The paired median cycle changes in the emitter alone are below. The [patches and initial screen](../wavefront-opt-5520-handoff-2026-12-26/PILOTS.md) give the source and separate cold pilot.

| Change | sqlite3 | lvm | raddbg |
|---|---:|---:|---:|
| [G1](handoff/g1.tsv) | −1.245% | +2.460% | −5.403% |
| [G2](handoff/g2.tsv) | −13.288% | −7.801% | −11.408% |
| [G3](handoff/g3.tsv) | −14.792% | −13.858% | −15.185% |
| [E1](handoff/e1.tsv) | −4.885% | −2.215% | −10.370% |
| [E2](handoff/e2.tsv) | +0.217% | +1.826% | −8.032% |

G3 saved a paired median of 2.503 M cycles for SQLite and won all 15 emitter comparisons in each of the three units. The encoded row counts stayed the same. In the [earlier single-placement screen](../wavefront-opt-5520-handoff-2026-12-26/compiler/emit/trial-emit3.tsv) only SQLite cleared a 1% saving on the whole compile. That is the distinction that matters for the compiler budget.

## Recheck

Restore the archived raw files using the commands in `ARCHIVED.tsv` if needed. Use the pre-move tools and shell variables in [RECHECK.md](RECHECK.md). Set `h` to this record's `handoff` directory, `old` to the December 26 handoff directory and `reader` to the absolute path of the compiled `read-sweep`. Use the `cold` and `whole-report` executables from that procedure. Run in an empty scratch directory.

```sh
export BUSTER_SWEEP_DRIVER=buster-wf-opt
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
for t in t5 n6 m5 f6 a6 j6 h6; do
    cmp "$h/$t/manifest" "$old/sweep/$t/manifest"
    status=0
    "$reader" "$h/$t" >"$t.report" || status=$?
    case $t in f6|j6) test "$status" = 1;; *) test "$status" = 0;; esac
    cmp "$t.report" "$h/$t/report.md"
    "$cold" "$h/$t/raw" >"$t.cold" 2>"$t.pads"
    cmp "$t.cold" "$h/$t/cold.tsv"
    cmp "$t.pads" "$h/$t/pads.tsv"
done
cat "$old/time"/whole-jlabels-{04,15,26}.tsv "$h/whole-jlabels-37.tsv" |
    "$whole" jlabels ba4 j6 a5 clang2 gcc2 clang3 gcc3
"$compare" j6 ba4 a5 clang2 gcc2 clang3 gcc3 < jlabels.layouts.tsv > j6.tsv
cmp j6.tsv "$h/j6.tsv"
clang -std=c17 -O2 "$old/kit/emitkit/read.c" -lm -o read-emit
i=0
for arm in g1 g2 g3 e1 e2; do
    i=$((i+1))
    awk -v x="$i" '/^RUN /{take=($5==0||$5==6||$5==x);$5=$5==0?0:($5==x?1:2)}take{print}' "$h/emit3" |
        ./read-emit ba4 "$arm" >"$arm.tsv"
    cmp "$arm.tsv" "$h/$arm.tsv"
done
```
