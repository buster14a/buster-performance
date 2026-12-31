# Cost of requesting a type before its first use

[Main result](../README.md) · [Paired counts](matched.tsv) · [Eligible names](slots.tsv) · [Assembly and IR checks](verified.txt)

This experiment holds the implementation fixed and changes which names it asks about before lowering the stored bodies. All six variants use the resolved declaration reader. All six walk the same ranges and test the same volatile data word. One uses normal demand after the walk. Four request a single class of types during the walk. The last requests all four classes. Each request uses the production cache, so the totals include any later savings from precomputed results.

All six variants reproduced **1,594 objects and 1,594 O2 B1 dumps each**. Repeating the six object batches in reverse order at the same paths matched the first pass exactly. Across the eight batches the walk alone used 3,933,944,869 estimated driver instructions. Forcing all eligible types raised that to 3,963,913,217, or 29,968,348 additional instructions.

## Difference from the same walk with ordinary demand

| Batch | Functions | Typedefs | Objects | Fields | All | All relative to walk |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| c-testsuite | +162,109 | +1,515,085 | +111,643 | −12,883 | +1,740,141 | +2.620% |
| musl | +5,525,677 | +10,150,502 | +3,310,663 | +1,341,327 | +20,064,496 | +2.100% |
| Lua | +326,974 | +1,491,718 | +73,580 | +43,361 | +1,925,117 | +1.085% |
| SQLite | +576,000 | +70,712 | +15,791 | −7,246 | +653,291 | +0.170% |
| SQLite shell | +119,728 | +56,486 | +6,066 | −16,750 | +163,455 | +0.144% |
| RAD Debugger | +622,982 | +2,598,070 | +383,794 | +375,820 | +3,597,670 | +0.270% |
| radbin | +422,760 | +347,929 | +76,337 | +76,490 | +908,562 | +0.276% |
| lnk | +499,390 | +325,341 | +62,987 | +21,152 | +915,616 | +0.159% |

Typedefs cost the most on the two small-file batches. On the SQLite units, forcing complete function types costs the most. Precomputing existing fields alone is slightly cheaper on c-testsuite and the two SQLite units. Each class runs in isolation, so adding the four deltas would count some shared work twice.

## Why the production compiler skips the walk

The [slot census](slots.tsv) visits 16,466,597 identifier positions and 10,613 physical fields. Of the 376,021 bindings, 104,296 have types eligible for a request and 271,725 refer to a pending frontend list. These totals reconcile with the [binding census](../reuse/names.tsv) separately on each workload. The pending count here includes empty lists. It exceeds the [nonempty count](../reuse/lists.tsv) by 542.

In the musl batch the upper bound for identifier positions grows from 748 to 14,695 as names accumulate. Checking the range on each input visits 15,768,942 positions for 67,145 eligible names. The release compiler has no such pass. The walk is an experimental control and its instruction count includes changes to generated code for the driver. Only comparisons within the six arms isolate the effect of precomputing types. The separate [origin experiment](../origin/README.md) distinguishes main-file and include-file names.

## Repeat

Use the [procedure for the initial prototype](../../prefill/README.md#repeat) with the resolved source and the [merged build flags](../METHOD.md). The same [insertion](../../prefill/prefill.inc), [mask](../../prefill/mask.c) and [slot counter](../../prefill/slots.inc) apply. Check all six sets of objects and reader dumps against the merged parent. For the matched comparison run the counted drivers at the same path with fresh output directories in the order 0, 1, 2, 4, 8, 15, 15, 8, 4, 2, 1, 0. Decode the logs as in the [paired comparison](../METHOD.md#work-counts). The [initial counts](counts.tsv) retain a pass with distinct paths.

The [driver text hashes](drivers.sha256) agree. The [single differing byte](cmp-octal.txt) is at one-based position 6,234,625, corresponding to `wf_experiment_mask` in `.data`. The readers differ at position 2,949,825 and have the same text as each other. See the [link and comparison record](verified.txt). The tests skip pending prototype lists and use only physical fields that already exist. Neither group requires completing a record just for the experiment.
