# Further startup screens with private data isolated

**These are diagnostic fault counts.** The measured release and its launch and corpus decisions remain frozen. These extra probes test whether placing macro expansion, directive helpers and startup code differently can reduce faults on particular files. The first three screens cover 463,680 individual compilations. They do not measure throughput.

## What the probes show

The [plan](plan) gives the number of rotations and the programs in each one. The private control comes first in each new pair. Both original Trial 4 images and the [isolated private-data control](../FAULTS.md) participate in every rotation. In the new designs only direct data occupy the first lexer region. The optimizer's own scanner tables stay with that object. The direct driver benefits from improved code placement on both sides. A lower absolute count by itself does not establish a saving against an equally improved private program.

* **Screens 1 and 2 have an invalid link for release purposes.** The early diagnostic generator dropped `-Wl,-T,src/buster/app/cc.ld` when substituting a new order file. That script provides the original startup-data layout and assertions. These links also changed the placement of direct jump tables and the optimizer's constants. Do not assign their observed differences to an individual change. The omitted flag is reproduced only for those four rejected alternatives.
* **Screen 3 restores the linker script.** The S7 layouts preserve the direct constants and jump tables and split the ranked optimizer constants into startup, warm and remaining references. The startup group uses the first 75 ranked functions and the warm group extends through rank 1,000. Source-arena helpers move with their startup callers. S7c further groups the ranked expansion and directive paths with small ABI entries at the optimizer boundary. The same profile inputs and link rule apply to all eight offsets.

The following numbers are means of the five-observation medians for the 220 distinct files at all eight positions. The three variants have their own matched two-scanner controls. The 32 positions in the tiny list each repeat the same seven-byte source and should not be read as 32 independent inputs.

| S7c vs its private scanner | Private | Shared | Mean Δ | Pads with higher mean | Higher file-pad medians |
|---|---:|---:|---:|---:|---:|
| Direct ctest220 | 48.702 | 48.672 | −0.030 | 1 | 284 |
| Optimized ctest220 | 143.983 | 141.454 | −2.529 | 0 | 10 |

Both absolute shared counts improved over the concurrent Trial 4 shared image on ctest220. The differences were −0.373 direct and −1.350 optimized. The [full table](table.tsv) also shows the simple average of fault differences across launches. The distinction matters. On direct ctest220 the mean of file medians increased by 0.0091 at pad 3696. The mean across launches increased by 0.0145 at pad 2640. On direct tiny launches the mean across launches increased at four pads. Neither statistic is the prespecified launcher measurement. S7c has no robust direct-mode fault margin against its own private scanner in this screen.

## A stricter test of the optimized outliers

The fourth screen used **nine observations per program and input** at each pad. It added 326,592 child records. The same three references ran in each rotation. S7d extends the optimizer's read-only ordering beyond the rank 1,000 cutoff. S8a and S8b group non-profiled functions by caller rank, size and name, separate small helpers used by the shared path and arrange the remaining functions by their role in expansion. They use distinct order files for the planner and directive helpers. All three kept the ordinary direct link script. [All 48 additional links](relink4.log) reproduced.

| Pair over its private control | Direct Δ on ctest220 | Direct pads up, ctest220 | Direct pads up, 32 tiny files | Optimized Δ on ctest220 | Higher optimized file-pad medians |
|---|---:|---:|---:|---:|---:|
| S7d | −0.0017 | 4 | 5 | −2.5364 | 1 |
| S8a | +0.0102 | 3 | 4 | −2.5415 | 0 |
| S8b | −0.0205 | 1 | 6 | −2.5335 | 0 |

These are again means of file medians, with counts of positive pads for that statistic. Both S8 pairs had no increases in the optimized medians across the 1,760 file-placement combinations, and none on the 32 tiny launches per pad. The direct counts moved both ways for these independently placed private scanners. On the direct route S8a had 247 positive ctest220 file-placement medians. S8b had 222. The screens do not establish an all-input improvement. They use fewer observations than the main child study, so the numbers of positives should not be compared as if measured in the same experiment. These runs did not replace any primary observations.

### Matched input order and linked bytes

S8a uses a common 2,574-line direct order prefix. We independently compared [the actual ELF sections](sections-s8a.txt) after linking. At every pad the two programs have the same section sizes but 1,080 differing bytes in `.lexer_ro`, 1,383 in `.cc_ro` and 19,831 in `.text`. For example, at zero the shared tile entry is at `0x5433c0` and the private program’s direct entry is at `0x5533c0`. Link-time addresses can differ under the same ordering. Neither the common prefix nor the observations prove an exact tie in the fault distributions. We apply the unrounded rule even to a small positive difference.

The section rows give pad, section, shared size, private size, count of differing bytes and both SHA-256 digests. To repeat the comparison, use GNU `objcopy --dump-section .lexer_ro=FILE INPUT TEMPORARY_OUTPUT`, likewise for `.cc_ro` and `.text`, and count the output lines of `cmp -l`. The accompanying symbol rows are from `nm -nS`.

## Replay

After [the clean build](../REPLAY.md), run `make -f "$rec/successor/Makefile" relink` from the directory containing `t4s`, `t4p` and `src`. The Makefile consumes the recorded [orders and scripts](orders), checks the direct prefixes and number of scanners, compares program hashes to both sets of [placement checks](places) and does not change any original image. [The first 112 images reproduced](relink.log). The corrected release recipe always preserves `cc.ld`.

The [original probe](run_screen.sh) needs the campaign staging path, the same input hash and a private `neon/successor/bins` directory under the stage with the added images. Its arguments are the tag, level (`0` or `2`), repeat count and ordered arm names from the plan. Use one exclusive hold for each tag and level. The probe verifies the placements under the direct hold, copies images to equal-length paths and verifies the hashes of the lists and the count of launched processes. See the [hold receipts](logs).

The raw files are split only at line boundaries. Concatenating each numbered set in lexical order recovers the original output byte for byte. The [reader](groups.c) checks each slot, rotation, stack shape, list identity, reported kernel totals, object lengths, zero major faults and complete source coverage. The main `make replay` verifies the per-stream hashes, replays these groups and compares the resulting table. `delta_medians` compares averages of within-file medians. `delta_launch_mean` divides the difference of raw sums by the total number of launches. `positive_medians` counts file and pad combinations with a higher median. The final two columns count files with increases on at least five pads or on all eight.

## Formal comparison of S8a with its private scanner

**S8a fails the direct startup limit.** This is a separate follow-up to the diagnostic screens, with the original launcher, ordinary ASLR, fresh files, both orders and the same exact 1% and zero-increase conditions. The [measured control](../build/s8ap.sha256) and [shared program](../build/s8as.sha256) match the independently reproduced links above. The primary comparison list and release identities did not change.

| Route and workload | Worst ratio | Pad | Highest Δ faults per launch | Positive pads |
|---|---:|---:|---:|---:|
| Direct, `int x;` | 1.009154 | 1584 | +0.125000 | 1 |
| Direct, ctest220 | 1.000306 | 3168 | +0.002273 | 3 |
| Optimized, `int x;` | 0.987548 | 0 | −0.750000 | 0 |
| Optimized, ctest220 | 0.992687 | 1056 | −2.514773 | 0 |

The exact excess on `int x;` was 1/8 at pad 2640. Unbatched ctest220 had increases of 4/1,760 at 2640 and 3696, and 1/1,760 at 3168. The sum over placements is favorable for ctest220. The [per-placement condition](../tables/startup.tsv) rejects every positive difference. The optimized route passed all 16 positions. All 32 startup timing decisions were within 1%, with no retests. There is no full S8a sweep because the direct fault check failed.

To repeat after `relink`, copy the 16 `s8as` and `s8ap` programs under `bins` in the same kind of fresh 9700X stage as the main study. Put the two SHA-256 files at the stage root and use the [original controller setup](../REPLAY.md). These commands perform their own individual holds.

```sh
bash tools/hold places-s8a bash places-script tools/places checks bins s8as:cc s8as:shared s8ap:cc s8ap:embed
WORKLOADS=ctest220,tiny bash tools/small run s8a0 s8ap s8as 0
WORKLOADS=ctest220,tiny bash tools/small run s8a2 s8ap s8as 2
```
