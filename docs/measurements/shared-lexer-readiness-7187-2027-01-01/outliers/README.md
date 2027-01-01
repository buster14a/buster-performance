# Why some optimized files still fault more

**The nine repeated increases in Trial 4 are associated with directive processing.** [Individual file counts](../FAULTS.md) show one or two extra median faults on each of eight placements for nine optimized sources. The traces show why moving a single table was insufficient.

* On [00129](traces/t4s-p0-00129.txt) the shared route first enters the regions containing `wf_register_define_ex` at `0x6bd6d0` and `wf_unregister_define` at `0x6cead0`. The [private scanner](traces/t4p-p0-00129.txt) stays in optimizer code for those operations.
* On [00125](traces/t4s-p0-00125.txt), which includes `<stdio.h>`, the extra code spans three 64 KiB regions. Look at `wf_hash_starts_line_cold`, `wf_hdr_rec_note_include_cold` and `wf_lookup_ident_ro_hash`. Compare the [private path](traces/t4p-p0-00125.txt). The two paths save different numbers of faults in read-only data and optimizer code. The net increase is smaller than the count of distinct added code regions.
* The shared scanner uses the direct driver's directive helpers. The optimizer keeps its own preprocessor, including its macro expansion path. Ordering the entire set of reachable functions together interleaves code for both purposes. A block needed only for direct macro expansion can displace an include or symbol-table helper from the region already reached by optimized startup.

The [index](traces/index.tsv) covers both programs at two pads on 13 inputs. It records object hashes and trace lengths. The [hold](logs/probe-t4-outliers.log) is separate from the time comparison. These individual `perf` samples identify accesses. They cannot establish a typical count by themselves.

## Which alternatives helped

Neon tested three ways to group functions. D1 moves the macro-expansion group back with the direct code and ranks the remaining lexer and directive helpers together. D2 also moves 17 token-scanning helpers near the tile core. D5 leaves the direct prefix in place and reorders only the last group before optimizer text. It puts unranked functions first, then the ranked macro expansion helpers, then the ranked common functions. Seven frequently used token helpers lie near the optimizer entry. No placement has a separate order.

| Shared image vs Trial 4 shared | Repeats | Direct Δ faults/file | Optimized Δ faults/file | Optimized file-pad medians above its own private control |
|---|---:|---:|---:|---:|
| D1 | 3 | +0.1824 | −0.1424 | 77 of 1,760 |
| D2 | 3 | +0.1568 | −0.3210 | 66 of 1,760 |
| D5 | 5 | +0.0206 | −0.2300 | 52 of 1,760 |

These are separate paired **screens**, with normal ASLR and unbatched ctest220. The two middle columns divide the difference of the raw sums by the number of launches within the same screen. The final column compares the two programs in each new design using each file's median. In the five-repeat rotation Trial 4 had 145 positive optimized medians. D5 had 52 and no file was positive at six or more pads. Its absolute direct mean was higher at six pads. D5 had 238 positive direct file-pad medians versus its own private control. This narrows the cause and suggests a possible improvement. It does not show zero increases on individual files, nor does it qualify D5 for throughput. Trial 4 remains the frozen candidate.

[All pad results](../tables/tails.tsv) · [Raw reports](https://github.com/buster14a/buster-performance/tree/60c6e4db99/docs/measurements/shared-lexer-readiness-7187-2027-01-01/outliers/raw) · [Holds](logs) · [Original order inputs](orders) · [48 independently reproduced links](relink.log)

## Reproduce

After [the clean release build](../REPLAY.md), in the same disposable build directory run `make -f "$rec/outliers/Makefile" relink`. The [recipe](Makefile) changes only the two order inputs in each experiment and reuses the release objects and linker scripts. It checks the common direct prefix, the one-versus-two tile core count and all executable hashes.

Stage the resulting images and Trial 4 images together. Use the same seven-byte `int x;` fixture at 32 names `int/01.c` through `int/32.c`, in that order. Use the same 220-source list as the primary experiment. Each [screen](https://github.com/buster14a/buster-performance/tree/60c6e4db99/docs/measurements/shared-lexer-readiness-7187-2027-01-01/outliers/raw) records the exact order. Within a placement, repeat the arm sequence three times for Trial 4, D1 and D2, then in a separate experiment five times for Trial 4 and D5. Use the private and then the shared image in each pair. The two levels use separate holds. Copy each image to an equal-length temporary path in `/dev/shm` ending in `b_ARM`. Use the [child launcher](../../shared-lexer-7187-2027-01-01/tools/child-faults) instrument `tools/fault-child` on CPU 2 for ctest220 then 32 tiny launches, with the corresponding list, count and prefix (`00` or `E2`).

```sh
tools/fault-child --bin "$file" --list "$list" \
    --expect-list-sha256 "$(sha256sum "$list" | cut -c1-64)" \
    --expect-count "$count" --out "$work/out.o" --prefix "$prefix" \
    --verify --report-rusage
```

[The C reader](../tools/tails.c) checks all 153,216 child records for order, shape, output size, no major faults and agreement with the launcher's child totals. In the tiny rows a unit is a position among identical inputs. The principal child experiment has 28 observations per file and the time experiment has its own schedule. Neither is pooled with the screens.
