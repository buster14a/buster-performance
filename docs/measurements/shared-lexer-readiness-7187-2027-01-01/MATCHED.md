# Sharing cost against an equally trained private scanner

**Both routes passed all 128 corpus and placement comparisons.** The direct maximum was 1.005725 and the optimized maximum was 1.005531. The [startup comparison](STARTUP.md) also passed. All four startup workloads had fewer faults per launch at each of the eight pads. This resolves the specific regression measured in the [preceding experiment](../shared-lexer-7187-2027-01-01/MATCHED.md) for the frozen inputs, profiles, kernel and hardware.

## What was held constant

Both sides are built by [one recipe](build/release.mk). They use the same direct object at each offset, the same optimization flags within each route, the same direct ordering including ties, direct calls into the same late-libc implementation, the same policy for ordering the optimizer's hot functions and constants, and the same separation of the two text regions from libc. The private control has a scanner in each translation unit. Its optimizer uses [the block profile trained on that version](build/paired-profile). The shared optimizer uses [its own profile](build/lean-profiles). Both profiles were inherited from the earlier experiment. The placement checker inspects the active optimizer symbols in the measured image.

The [independent layout generator](tools/layout.c) derives the section selections from the direct edges and data references in the relocatable objects. Names from each compiled scanner contribute to the lexer region. The [private control](build/release/pair.ld) therefore contributes tables from both objects. The [shared link](build/release/cand.ld) contributes them from just the owner. The optimizer order follows its own ranking. There is no separate recipe for any of the eight offsets. The primary pair isolates sharing under this common policy. Changing the policy can change the relative costs. In the [isolated private-data experiment](FAULTS.md) the apparent direct-mode fault advantage largely disappeared.

### Executable sizes

At pad zero the shared executable occupies 7,116,024 bytes. The two original files together occupy 8,161,288 bytes. [The size records](build/sizes.tsv) preserve the variation with placement.

| Reference | Bytes at pad zero | Shared minus reference at zero | Difference across all pads |
|---|---:|---:|---:|
| Matched private | 7,398,360 | −282,336 | −282,400 to −282,336 |
| Frozen paired | 7,332,600 | −216,576 | −216,648 to −216,576 |
| Frozen packed | 7,050,272 | +65,752 | +65,752 at all eight |
| Sum of original drivers | 8,161,288 | −1,045,264 | −1,061,944 to −1,045,264 |

In particular the new links use more file space than the previous shared image. The size of an executable on disk does not tell how many of its pages a job will touch. The [event traces](COUNTERS.md) locate the actual accesses. The two original drivers remain distinct executables.

## Deciding comparisons

Linux on a Ryzen 7 9700X, CPU 2, its sibling offline. Each row gives the worst wall ratio over the eight placements for that corpus, after applying the published retest rule. The main and head are the two-lexer and shared programs, respectively.

| Corpus | Direct ratio | Pad | Optimized ratio | Pad |
|---|---:|---:|---:|---:|
| SQLite | 1.002613 | 3696 | 1.005531 | 3168 |
| Shell | 1.005725 | 2640 | 1.004393 | 3168 |
| Lua 33 | 1.002139 | 2112 | 1.005236 | 3168 |
| musl 1336 | 1.000922 | 0 | 1.005511 | 2640 |
| ctest220 | 1.005591 | 2112 | 1.003228 | 1584 |
| Raddbg | 1.003235 | 2640 | 1.001872 | 528 |
| Radbin | 1.002005 | 1056 | 1.004067 | 2640 |
| lnk | 1.004560 | 2640 | 1.004177 | 3696 |

[Direct report](sweeps/tuned0/report-final.txt) · [Optimized report](sweeps/tuned2/report-final.txt) · [All cells](tables/cells.tsv) · [Unrounded maxima](tables/sweeps.tsv) · [Calibration and coverage](verified.txt)

Every matched cell met the controller's bound before round 25 and none needed a four-set retest with eight copies per build. The largest upper bounds for completing all rounds were 1.006926 and 1.007371, respectively. These are deterministic early-stop bounds for the observed series. They do not predict variation across future files or hosts. The maximum absolute deviations for the base against itself were 0.996% direct and 0.930% optimized. The largest spreads among base copies were 2.006% and 1.531%. This is sufficient to pass the specified rule on these data. It gives little basis for inferring tiny throughput improvements from these small differences.

## Faults after startup

The [startup measure](tables/startup.tsv) runs one compilation process per input. The [sweep](tables/resources.tsv) runs each corpus in a new process and uses batches for multi-file corpora. The sweep counts faults across the entire compilation. They include code and data first reached well after startup.

No direct sweep cell had more faults against the matched control. **Fifty of 64 optimized sweep cells had more whole-process faults.** The extra counts per optimized ctest220 batch were 1.25–3.50 versus the [previously reported 8.5–13.25](../shared-lexer-7187-2027-01-01/MATCHED.md). These are separate runs with different placements of code and data. For musl, Raddbg, Radbin and lnk the increases ranged from 1 to 2.5 per batch. Do not divide any of these numbers by 220 to substitute for the unbatched launch test. The changes do not eliminate every fault increase in optimized compilation.

The [individual child probes](FAULTS.md) also show increases on some inputs within the unbatched workload. The achievement is bounded to the requested cost per launch at each placement, under the preceding report's decision rule. There is no claim of a universal fault reduction or permission to change production.
