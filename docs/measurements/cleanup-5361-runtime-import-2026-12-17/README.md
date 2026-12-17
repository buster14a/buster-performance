# The C runtime's import removed: does the linker's speed change? (buster#5361)

2026-12-17, the 9700X, under the lock, one hold a run.

**Question.** The second piece of [buster#5361](https://github.com/buster14a/buster/issues/5361) deletes `runtime.c`'s
import of the C runtime (`runtime_import` and its static, static-PIE and shared forms, with their bindings, global
names, references, groups and pieces: 2,656 lines with their tests), which nothing but tests and benchmarks had called
since buster#5156. The linker's home unit emitted that code, so its other functions are compiled in a smaller unit:
on these two builds `foreign_parse` now inlines `import_object_groups` (6,414 to 7,111 instructions),
`foreign_driver_link`'s frame is smaller (`Runtime` holds paths alone), and the home unit's copies of
`executable_write`, `executable_write_scripted`, `executable_chunks` and `executable_count_frames` come out with other
register allocation from the same source. Does any benchmark of what is left get slower?

**Answer.** No. Each benchmark's median ratio is within 0.7% of 1, and `benchmark-foreign`, the production linker's,
is at or under 1 on all eight rows.

| Benchmark | Shared rows | Median ratio, head / base | Least | Greatest |
| --- | ---: | ---: | ---: | ---: |
| `benchmark-executable` | 263 | 0.9974 | 0.968 | 1.067 |
| `benchmark-import` | 14 | 0.9976 | 0.892 | 1.007 |
| `benchmark-link --linkers link-foreign` | 60 | 0.9982 | 0.951 | 1.049 |
| `benchmark-foreign` | 8 | 0.9936 | 0.978 | 0.998 |

A row is one timed line of a benchmark's output; its value is the median of the five rounds, and the ratio is the
head's median over the base's. `rows.txt` has all 345 shared rows and the five the head no longer has.

`benchmark-import` prints instruction counts: its 14 shared rows are between 0.996 and 1.004 of the base's, ten of
them within 0.1% (the three `import_object` rows 0.3 to 0.4% fewer, the archives' up to 0.4% more).

The rows more than 3% apart:

| Row | Base | Head | Ratio |
| --- | ---: | ---: | ---: |
| `benchmark-executable`, checked (`patch_other`), 64 KB | 6.430 ns | 6.862 ns | 1.067 |
| the same, 1,024 KB | 6.867 ns | 7.286 ns | 1.061 |
| the same, 65,536 KB | 7.652 ns | 8.003 ns | 1.046 |
| `benchmark-executable`, unwind shapes, a CIE with a personality | 3.547 | 3.671 | 1.035 |
| `benchmark-executable`, unwind shapes, two CIEs, no LSDA | 2.135 | 2.067 | 0.968 |
| `benchmark-executable`, 1 worker, new file | 2.100 | 2.200 | 1.048 |
| `benchmark-executable`, 64 workers, unwind tables, entries | 1.110 | 1.184 | 1.067 |
| `benchmark-executable`, 180,000 workers, in place | 3,207.9 | 3,106.8 | 0.968 |
| `benchmark-import`, libc.so.6's exports' index, lookups | 5.75 µs | 5.13 µs | 0.892 |
| `benchmark-import`, the table it replaced, lookups | 4.08 µs | 3.78 µs | 0.926 |
| `benchmark-import`, libgcc_eh.a | 0.16 µs | 0.15 µs | 0.938 |
| `benchmark-link`, 1 worker in 4 units, dynamic (three rows) | | | 0.954 to 0.964 |
| `benchmark-link`, 1 worker in 4 units, static | 2,330.0 | 2,215.3 | 0.951 |
| `benchmark-link`, 1 worker in 4 units, shared | 1,000.2 | 1,048.9 | 1.049 |

The three `patch_other` rows are slower in every one of the five rounds (6.41 to 6.46 ns against 6.84 to 6.90 at
64 KB); the index's lookups are faster in the same way, with the same instructions (60.07 a lookup in both). Both are
kernels whose source did not change, in a unit whose code moved: where a loop lands, as the first cleanup record here
(`cleanup-5341-dead-entries-2026-12-17`) found for a change that only moved code. The record did not rebuild with
other placements to separate that from the recompiled functions.

## The rows the head no longer has

`runtime objects` and `static runtime objects` (`import_object` over the imported runtime's objects), and
`runtime_import`, `runtime_import_static` and `runtime_import_static_pie` end to end: they timed the deleted import.
The libraries', archives' and script's rows stay; the head reads those files from the paths `runtime_discover` finds.

## What was run

- **Base**: `1e4ea699`, buster#5380's head when the run started (main `7ea90a90` with `debug.c` deleted). **Head**:
  `62444cee` on `claude/gracious-dirac-veia9j-5361-runtime`, that tree with the one commit. Both trees were shipped as
  `git archive` and built on the 9700X with `./build.sh --config Release`, each build under its own hold (16.1 s and
  16.0 s). `build/compiler`'s SHA-256: base
  `1b81c3076bdebb0259e4057e38485e9b8d6b061d8d3e40fb3d2173368dd93640`, head
  `585f671c63a455062ccbfaa18350f8aa296c4535abbf38108fab07d89bad7fae`.
- **Runs**: `run.sh`. Five rounds; in each, the four benchmarks in turn, base then head on odd rounds and head then
  base on even ones; every run through `exclusive.sh` on its own (`timeout -k 5 600`). 40 runs, all exit 0
  (`out/status.txt`). Other sessions' holds ran between them (the `.err` files hold the waits).
- **Reading**: `awk -f rows.awk out/*.base.?.txt out/*.head.?.txt` prints the rows more than 3% apart, the rows only
  one arm has and each benchmark's summary; `-v verbose=1` prints every row (`rows.txt`), `-v metric=instructions`
  compares the instruction counts of the rows that print one. Rows are matched by name, not line number, since the
  head has fewer.
- **Code**: both binaries were copied off the host and compared function by function (objdump, addresses
  normalized): 3,835 function instances in the base, 3,745 in the head; the production functions whose code differs
  are the ones the question names, with `foreign_library_mentioned`, `import_library_find` and the search's own
  (`runtime_find_file`, `runtime_probe`, `runtime_read`, `runtime_discover_interpreter`).

## Files

- `run.sh`: the script as it ran on the 9700X.
- `out/BENCHMARK.ARM.ROUND.txt` and `.err`: each run's output and `exclusive.sh`'s lines; `out/build.*.txt`, the builds.
- `rows.awk`, `rows.txt`: the comparison and its full output.
