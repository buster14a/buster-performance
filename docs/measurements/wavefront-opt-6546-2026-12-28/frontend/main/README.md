# Which findings still apply to main?

**Keep the compiler that landed in [#7005](https://github.com/buster14a/buster/pull/7005).** It removed the extra type table and the grammar that populated it. [#7016](https://github.com/buster14a/buster/pull/7016) also moved initializer and constant decisions to the engine. The [measured branch](../README.md) preserves a controlled experiment against the earlier [#6786 merge](https://github.com/buster14a/buster/commit/96f196fa2bb077c881eb0ba32e10f01ab003cb7b). Applying it over current main would reintroduce a type table.

I checked [`121f20e2c`](https://github.com/buster14a/buster/tree/121f20e2cd45f65504e7a6a24e8e15cac48b23d1) on December 31. See the [tree ID](revision.txt) and [driver hashes](drivers.sha256). This snapshot is independent of the two historical arms. There is no expectation that an IR format without the old alias tags will reproduce old serialized fields.

## Demand and one thread

The [unit driver](https://github.com/buster14a/buster/blob/121f20e2cd45f65504e7a6a24e8e15cac48b23d1/src/buster/compiler/unit.c#L4474-L4513) enables header demand for C in a batch. [The optimizer driver](https://github.com/buster14a/buster/blob/121f20e2cd45f65504e7a6a24e8e15cac48b23d1/src/buster/app/opt.c#L274) sets batch mode for more than one input. A single unity input still reads its headers in full. Duplicate optimizer parsing is gone in either case. The [retained entry list](https://github.com/buster14a/buster/blob/121f20e2cd45f65504e7a6a24e8e15cac48b23d1/src/buster/compiler/opt/capture.c#L1233-L1239) supports evaluating variably modified parameter bounds when entering the function.

With the [same eight pinned workloads](default-batch.log), O2 objects matched across all three arms in [fresh processes](default-obj.sha256) and [one process per workload](default-batch.sha256). The comparisons used the default driver, the same driver with `--no-demand`, and the default driver linked with a [trap for pthread_create](../../thread.c). The deliberate thread creation exited 97. All [9,564 compiler outputs](results.txt) passed. This checks the single-thread path under these inputs. It does not measure cycles.

| Batch | Files | Default `waited` | Default `full` | Forced `waited` | Forced `full` |
| --- | ---: | ---: | ---: | ---: | ---: |
| c-testsuite | 220 | 1,000 | 54 | 0 | 2,012 |
| musl | 1,336 | 31,096 | 457 | 0 | 62,449 |
| Lua | 33 | 1,519 | 227 | 0 | 3,181 |

These are [default](default-stats.txt) and [forced](full-stats.txt) frontend counters. A decision to wait and a subsequent materialization can both affect the counters. They cannot be subtracted to count optimizer parses. All five single-input unity runs say `none`.

## Review controls carried over

* The [21-case generator](controls.sh) extracts the prototype's own gate code for 12 held prototypes, six volatile typedef chains up to depth 300, and three redeclarations including both volatile orders. All [21 objects](types-0-default.sha256) were identical across default and forced header reads with both the default and 64-token tile sizes.
* The [60 execution results](cases.tsv) compare Clang's output and exit status with Buster at O1 and O2, at both tile sizes. They include the six bounded C controls, two completion orders with 4,096 held functions each, and seven current value fixtures. These exercise [per-declarator alignment and VLA extents](https://github.com/buster14a/buster/pull/7005#issuecomment-8221504337), [constant facts at scope exit](https://github.com/buster14a/buster/pull/7005#issuecomment-8226200228), old-style parameters, hidden names and inline scopes. See [the run log](controls.log).
* [#6940](https://github.com/buster14a/buster/pull/6940) and #7005 addressed member qualifiers. In all [16 combinations](members.tsv) of completion order, strict aliasing, tile size and level, the [member test](../../members/unused.c) has one access for each discarded volatile read, none for the ordinary field, two reads and two writes in the final pair. The [older experimental fix](../../merged/final/members/README.md) can stay separate.
* The [load controls](loads.sh) ran with GCC and Clang callers at O1 through O3, at both tile sizes, with strict optimization and IR verification. The [30 objects](loads.tsv) passed [36,458,496 calls](loads.log) including the inferred types, atomic types and every pointer mask through eight levels. This is a runtime check on the new implementation. The metadata tests in [the original experiment](../README.md#more-than-one-alias-layer) concern the older IR.
* [The project's own tests](engine.log) passed all 12 optimizer capture groups and all 27 IR groups on this snapshot. The engine's work checks also passed for redeclarations, member lookup, const strings and nested type questions. The [member test](https://github.com/buster14a/buster/blob/121f20e2cd45f65504e7a6a24e8e15cac48b23d1/src/tests/compiler/driver.c#L2256-L2324) uses 40,000 fields, forward and reverse designators and both automatic and static objects. It covers the [capacity concern in #7016](https://github.com/buster14a/buster/pull/7016#issuecomment-8229499584).
* The two exact scope programs from [#7005's review](https://github.com/buster14a/buster-performance/tree/e30a2ecc615daa19bdf43271f555d9daf2809d5c/docs/measurements/wavefront-o1-types-2026-12-30/programs) returned `5 8` and `206` with Clang and this Buster build at O1 through O3, with both tile sizes. [All 12 executions matched](published.log).

## The published 9700X results for #7005

The following measurements belong to [`a123f711b7`](https://github.com/buster14a/buster/commit/a123f711b781967ab47ec00a3bfc6295ecdba452) against [`9a3377c2fe`](https://github.com/buster14a/buster/commit/9a3377c2fef1ce4ba3a083be931105428b6e5ed5). I [read the existing raw samples locally](published.sh) with that head's own `wfs_print`. The [three comparisons](published.log) reproduced the original reports from 64 optimizer placement files, 64 plain C files and eight C++ files. The [optimizer sweep](https://github.com/buster14a/buster-performance/blob/e30a2ecc615daa19bdf43271f555d9daf2809d5c/docs/measurements/wavefront-o1-types-2026-12-30/sweep-opt/report.txt) records elapsed nanoseconds for compilation. Ratios divide head by base.

| O2 workload | Mean ratio across eight placements | Slowest ratio |
| --- | ---: | ---: |
| c-testsuite | 0.8254 | 0.8300 |
| musl | 0.6496 | 0.6553 |
| Lua | 0.8371 | 0.8406 |
| SQLite | 0.9515 | 0.9544 |
| SQLite shell | 0.9553 | 0.9601 |
| RAD Debugger | 0.9448 | 0.9481 |
| radbin | 0.9288 | 0.9361 |
| lnk | 0.9490 | 0.9536 |

Every observed compiler placement was under 1.01. The [original record](https://github.com/buster14a/buster-performance/tree/e30a2ecc615daa19bdf43271f555d9daf2809d5c/docs/measurements/wavefront-o1-types-2026-12-30#objects-at-this-head) also reports changes in 572 functions at O2. That PR included changes to local declarations, fallback and alias information. The byte-identical pinned comparison in this handoff is confined to the historical prototype and its own base.

**Runtime of the generated SQLite program.** I also checked the [qualification comment](https://github.com/buster14a/buster/pull/7005#issuecomment-8229743907) from the three original runtime files. There are 25 paired runs per placement on the default speedtest1 mix. Dividing the median cycles of head by the median cycles of base at each placement gives 0.987529, 1.019810 and 1.007157. Their median is 1.007157. **One placement exceeds 1.01.** These samples measure the generated program. Neither these numbers nor the throughput numbers measure `e1ac7d45c` or `121f20e2c`.

## Repeat locally

Use a local Buster repository containing [`121f20e2c`](revision.txt) and [the final prototype](../README.md#source-and-reproduction). [The rebuild](build.log) and [fresh directory check](rebuilt.log) repeated the driver, control and object comparisons. Run from the measurement directory on the [recorded toolchain](../../METHOD.md) with vector support. The build and control commands use source files only. The last group needs the [input root](../../corpora.txt). The build uses a fresh directory, checks both driver hashes and extracts only the test input factory from the prototype.

```bash
tmp=$(mktemp -d)
bash frontend/main/build.sh "$REPO" "$tmp/main"
bash frontend/main/controls.sh "$tmp/main" "$tmp/main/prototype" "$tmp/controls"
bash frontend/main/loads.sh "$tmp/main" "$tmp/loads"
bash frontend/main/work.sh "$tmp/main" "$tmp/engine" > "$tmp/engine.log"
cmp "$tmp/engine.log" frontend/main/engine.log
cmp "$tmp/controls/cases.tsv" frontend/main/cases.tsv
cmp "$tmp/controls/members.tsv" frontend/main/members.tsv
cmp "$tmp/loads/results.tsv" frontend/main/loads.tsv

bash frontend/main/check.sh "$tmp/main" "$I" "$tmp/corpora"
for mode in obj batch; do
    cmp "$tmp/corpora/default-$mode.sha256" "frontend/main/default-$mode.sha256"
done
```

To verify the published reports and the two archived scope programs, set `PERF` to a local buster-performance repository with [the reports](https://github.com/buster14a/buster-performance/commit/e30a2ecc615daa19bdf43271f555d9daf2809d5c) and [the archived samples](https://github.com/buster14a/buster-performance/commit/c59fc6d6526aae2ad8505ee39c48233678487e2b) in its history. The Buster repository must also contain the head of #7005. The script runs only the local reader and the scope controls. It does not launch a new sweep.

```bash
bash frontend/main/published.sh "$REPO" "$PERF" "$tmp/main" "$tmp/published" > "$tmp/reports.log"
cmp "$tmp/reports.log" frontend/main/published.log
```
