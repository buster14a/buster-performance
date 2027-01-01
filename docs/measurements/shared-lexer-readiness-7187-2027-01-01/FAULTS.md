# Faults on individual files

**The per-placement workload test and the individual-file question give different answers.** The [timed test](tables/startup.tsv) divides a launcher's fault change by 220. Its numerator uses repeated-run medians from both file orders. Like the preceding [matched experiment](../shared-lexer-7187-2027-01-01/MATCHED.md), it applies the zero limit to each job at each placement. It never uses an average over placements to clear a positive one.

This separate check uses `wait4` on every child, so the launcher's own faults are excluded. It recorded **689,920 compiler executions**, each of 220 files × 8 placements × 2 modes × 7 programs × 28 observations. No child had a major fault. Each row below summarizes 1,760 file-placement pairs. Each difference is the selected program’s median minus the reference median for that same input and position. Positive rows remain visible.

| Mode | Reference | Fewer | Equal | More | Largest increase | Mean Δ faults/file |
|---|---|---:|---:|---:|---:|---:|
| Direct | Original cc | 1662 | 71 | 27 | 2.5 | −2.626 |
| Direct | Embed | 1660 | 72 | 28 | 2 | −2.645 |
| Direct | packed | 1177 | 403 | 180 | 3 | −1.394 |
| Direct | paired | 1174 | 403 | 183 | 2 | −1.399 |
| Direct | Matched Trial 4 | 485 | 1203 | 72 | 1 | −0.241 |
| Direct | Isolated data | 106 | 1551 | 103 | 1 | +0.001 |
| Optimized | Original opt | 1760 | 0 | 0 | 0 | −14.731 |
| Optimized | Embed, both objects shifted | 1760 | 0 | 0 | 0 | −40.229 |
| Optimized | packed | 1760 | 0 | 0 | 0 | −7.575 |
| Optimized | paired | 1759 | 1 | 0 | 0 | −6.604 |
| Optimized | Matched Trial 4 | 1348 | 289 | 123 | 2 | −1.778 |
| Optimized | Isolated data | 1348 | 295 | 117 | 2 | −1.771 |

[All direct files](tables/release-files-O0.tsv) · [All optimized files](tables/release-files-O2.tsv) · [Per-placement groups](tables/release-groups.tsv) · [Raw records](https://github.com/buster14a/buster-performance/tree/55ec31c202/docs/measurements/shared-lexer-readiness-7187-2027-01-01/units)

No single direct input was higher than the matched private scanner at all eight positions. Nine optimized inputs were higher at every position. They are 00056, 00125, 00129, 00131, 00165, 00167, 00188, 00194 and 00199. Eight contain a literal include. At this level, 111 of the 123 positive rows came from the 63 files with an include. Their average change was −0.046, and the other 157 files averaged −2.473. Under a requirement of no increase **on each individual unit** the candidate fails. Neither the distribution of medians nor a fixed-address diagnostic replaces the declared paired statistic.

### Does the result repeat across copies?

We grouped those same observations by executable inode. Each of four independent files per side has seven observations per input and pad. For each file we used its median. The [copy table](tables/stability.tsv) retains all 3,520 matched input-placement comparisons in both modes. A positive `separation` means even the lowest shared copy median exceeded the highest private copy median. A positive `delta` alone only says the two medians over all 28 launches differed. The [reader](tools/stability.c) also pairs launches by rotation and cycle. This pairs the same copy number even though the programs run in different slots.

| Matched private vs shared | Higher shared median of 28 | Lowest shared copy median above highest private | All 28 paired launches higher |
|---|---:|---:|---:|
| Direct | 72 | 1 | 0 |
| Optimized | 123 | 44 | 4 |

In the direct case with separated copy medians, 00149 at pad 3696, the shared image had 5 lower counts, 10 equal and 13 higher. Within the same direct image, medians varied by copy in 981 of 1,760 private rows and 986 shared rows. In contrast, optimized 00129 at 1584 and 3696, 00176 at 1584 and 00168 at 3168 were higher on **every one of 28 paired observations**. The all-launch result refers to those specific file-position pairs. This shows why we keep the individual observations despite a clean workload-level result. No new timing, filtering or change in the acceptance rule is involved.

## How much depends on data placement

The matched policy assigns tables reached from each compiled scanner to the lexer region, then places the other direct constants. A second scanner changes which regions a direct compile touches. To separate this effect we re-linked the private control with its own scanner tables left with the optimizer's constants. [The other link inputs](build/release) stay fixed, including the deterministic direct order prefix. Using the same isolated rule on the shared side yields the selected program byte for byte at each placement. This check is an additional sensitivity test. It is not the frozen `paired` control.

The direct difference largely disappears. Four of eight isolated-data pads had a positive mean of child-median differences. The largest was +0.0364 per file. The optimized workload retained a reduction of at least 1.686 child faults per file at each placement. This limits the causal claim. The direct advantage over the jointly placed two-scanner control depends on the positioning of the data. The experiment does not establish a universal saving from eliminating one scanner.

## Replay the child probe

Starting from the [release build](REPLAY.md), `make -f "$rec/build/release.mk" isolated` verifies the [extra program hashes](build/isolated.sha256). The [linker rules](build/alternatives/xp.ld) differ from the matched control by the ownership of the second scanner's tables. Use the same frozen binaries, lists and tools as for the main comparisons. Stage the resulting `isolated/pPAD/buster-cc` under `bins` and the manifest at the stage root. Then run

```sh
set -eu
cp tools/child-faults tools/record-units
patch -s --fuzz=0 tools/record-units < "$rec/tools/record-units.patch"
bash tools/hold place-isolated bash places-script tools/places checks bins isolated:cc isolated:embed
for pad in 0 528 1056 1584 2112 2640 3168 3696
do
    for level in 0 2
    do
        bash tools/hold "children-$level-$pad" bash tools/record-units "$level" "$pad"
    done
done
```

The [reader](tools/reader.patch) checks the position of each arm in four rotations of all seven programs, the identity of four physical copies per program, the launch stack and input hashes, each exit through the launcher's success protocol, per-file object size, the aggregate byte count and the last object digest. Each set's 220 counts must sum to the child total in the launcher receipt. These data describe resource use. Full native byte and diagnostic comparisons are a separate step.

## Persistent increases

[The follow-up](outliers/README.md) examines directive helpers on these inputs. The most conservative of the three diagnostic reorders reduced positive optimized medians from 145 to 52 of 1,760 in a separate five-repeat measurement. Its absolute direct fault count rose slightly. No diagnostic outcome replaces Trial 4's measurements.

In [three further screens](successor/README.md), only the third series improved absolute counts for both routes on ctest220. S7c had ten positive optimized file-placement medians against its own control. The direct mode still lacked a consistent margin at every placement.
