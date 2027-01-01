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

## Replay

After [the clean build](../REPLAY.md), run `make -f "$rec/successor/Makefile" relink` from the directory containing `t4s`, `t4p` and `src`. The Makefile consumes the recorded [orders and scripts](orders), checks the direct prefixes and number of scanners, compares program hashes to both sets of [placement checks](places) and does not change any original image. [All 112 images reproduced](relink.log). The corrected release recipe always preserves `cc.ld`.

The [original probe](run_screen.sh) needs the campaign staging path, the same input hash and a private `neon/successor/bins` directory under the stage with the added images. Its arguments are the tag, level (`0` or `2`), repeat count and ordered arm names from the plan. Use one exclusive hold for each tag and level. The probe verifies the placements under the direct hold, copies images to equal-length paths and verifies the hashes of the lists and the count of launched processes. See the [hold receipts](logs).

The raw files are split only at line boundaries. Concatenating each numbered set in lexical order recovers the original output byte for byte. The [reader](groups.c) checks each slot, rotation, stack shape, list identity, reported kernel totals, object lengths, zero major faults and complete source coverage. The main `make replay` verifies the per-stream hashes, replays these groups and compares the resulting table. `delta_medians` compares averages of within-file medians. `delta_launch_mean` divides the difference of raw sums by the total number of launches. `positive_medians` counts file and pad combinations with a higher median. The final two columns count files with increases on at least five pads or on all eight.
