# Continuing the runs

[Issue handoff](https://github.com/buster14a/buster/issues/5520#issuecomment-8096614075) · [Branches, gate logs and collecting a sweep](README.md) · [Predicates](../wavefront-opt-6075-predicate-values-2026-12-26) · [Like-width comparisons](../wavefront-opt-6075-compare-width-2026-12-26) · [Stage and program pilots](PILOTS.md).

## Cold compiles

The existing official jobs on benchpress are independent of this checkout. At 15:40 UTC on December 26 the raw directories held the following counts. These are progress indicators. The official command validates the receipts, decides whether any cell needs another pass, and reports the gate. Do not infer a ratio from an incomplete directory.

| Tag | Completed-file count at snapshot | Manifest identity |
|---|---:|---|
| t5 | 63 | b146280fecaf59b5 |
| n6 | 44 | 7d88b29c0891e0aa |
| m5 | 31 | 361bb3aa72dbfbae |
| f6 | 23 | fb7c41f238e3442d |
| a6 | 6 | 705cce00e0156d44 |
| j6 | 12 | 117004be2cde6119 |
| h6 | 47 | 51ec4f224d99be88 |

I verified that a clean temporary directory with only `sweep/t5/manifest` and `sweep/t5/owner` retrieves 63 original receipts and returns status 3, next cell `p3696-lnk`. Use the same [report procedure](README.md#collect-a-running-sweep-from-another-checkout) for each row. H6 is a control for other work. Keep each qualified change on its own branch and coordinate claims before resuming.

## Additional diagnostics

These have their own run names on benchpress in `~/buster-fast-bench/5520-codex-6b2f7f`. They are independent of the official sweeps. Check for completion before using any file. The SSH session running a series can end between lock holds. A log has an ISO UTC line before and after the command inside the lock. Check the command's status, data counts, exact arm set and oracles too. Collect existing results first. If a pair stopped or timed out, rebuild or rerun only the missing comparison in a separate directory under your own identity using the same inputs. Do not overwrite another run. All tests, builds, profiling and measurement on this machine require the shared lock and single-thread runs use CPU 2.

- `whole-jlabels-{04,15,26,37}` pairs layouts 0 and 4, 1 and 5, 2 and 6, 3 and 7 respectively. The seven arms in order are `ba4 j6 a5 clang2 gcc2 clang3 gcc3`. The base, J6 and A5 are independent. [The .text hashes](time/all8.tsv) match A5 with A6 across the eight layouts, and J1q with J6. Preserve the A5 label for the timing data. The first three pairs are in [time](time), with 560 observations each. Require all four pairs before reporting a mean. `kernels-jlabels` separately uses `ba4 j6 a5`, eight layouts, four repeats and 42 cases.
- `whole-lines-{04,15,26,37}` uses `ba4 r6 r7 r8 r9 r10 r11`. The [three-repeat kernel measurements](time/lines.kernels.tsv) are already available. Do not project those speedups to applications.
- `emit3` is the isolated K-Emit comparison. Check `logs/emit3` for five rounds with three placements and three units. It interleaves `ba4 g1 g2 g3 e1 e2 ba4`. Its fresh processes are instrumented. [The separate compiler pilot](compiler/emit/trial-emit3.tsv) has no such instrumentation.
- `yp-n6-again` is the CPU 2 follow-up to the [N6 YARPGen run](../wavefront-opt-6075-compare-width-2026-12-26/checks/n6.yarpgen). Read the individual level counts, including the expected refusals. The earlier `yp-repeat-n6` wrapper could not execute the script. The correct invocation passes it to Bash. The [local direct replay](../wavefront-opt-6075-compare-width-2026-12-26/checks/n6-1018-rerun) of 1018 is separate.

The commands below show the original arm order. Each campaign uses the shared lock separately for each pair. Restrict its last arguments to any missing pair. Run a whole set only when reproducing from scratch with [the setup](REPRODUCE.md).

```bash
kit/campaign 'ba4 j6 a5 clang2 gcc2 clang3 gcc3' jlabels '0 4' '1 5' '2 6' '3 7'
kit/lock kernels-jlabels kit/kernels kernels-jlabels 'ba4 j6 a5' '0 1 2 3 4 5 6 7' 4
kit/campaign 'ba4 r6 r7 r8 r9 r10 r11' lines '0 4' '1 5' '2 6' '3 7'
kit/lock emit3 emitkit/run 5 g1 g2 g3 e1 e2
kit/lock yp-n6-again bash kit/yp-repeat n6 1018 86 108 979 1003 1391
```

For the emit comparison, copy the contents of `kit/emitkit` to `emitkit` and `kit/b2kit` to `b2kit` at the working directory root. Use the dump setup from [the stage procedure](REPRODUCE.md#stage-checks) and `bash build NAME SOURCE_TREE` from `emitkit` with the original ba4 build first. Check each local `.rows` output against its base for transformations that should preserve code. Use the N6 record's `kit/yp-repeat` and the common YARPGen setup for the seed replay.

After receiving the original TSV files and logs, summarize locally. Use only complete interleaved pairs. A mismatch or missing observation should fail the readers.

```bash
cat data/whole-jlabels-{04,15,26,37}.tsv | ./whole-report data/jlabels ba4 j6 a5 clang2 gcc2 clang3 gcc3
cat data/whole-lines-{04,15,26,37}.tsv | ./whole-report data/lines ba4 r6 r7 r8 r9 r10 r11
./kernel-wide ba4 j6 a5 <data/kernels-jlabels.tsv >data/jlabels.kernels.tsv
clang -std=c17 -O2 "$R/kit/emitkit/read.c" -lm -o read-emit
i=0
for arm in g1 g2 g3 e1 e2; do
    i=$((i+1))
    awk -v x="$i" '/^RUN /{take=($5==0||$5==6||$5==x);$5=$5==0?0:($5==x?1:2)}take{print}' logs/emit3 |
        ./read-emit ba4 "$arm" >"data/$arm.tsv"
done
```

Keep the timing records in buster-performance. When publishing run logs, remove waiting messages about other users before the first timestamp. Preserve the test command, machine and load metadata, raw samples, exclusions and failures.
