# The writers' DWARF-unit inputs removed: does anything get slower? (buster#5361)

2026-12-17, the 9700X, under the lock, one hold a run.

**Question.** The third piece of [buster#5361](https://github.com/buster14a/buster/issues/5361) removes
`ObjectOptions.debug` from the object writer and `ExecutableOptions.debug` from the executable writer, the inputs for
the DWARF units of `debug.c`, which the first piece deleted: 888 lines, among them `object_debug_valid` and
`object_fill_debug` in `object_build`'s path and `executable_debug_valid` and `executable_debug_sections` in
`executable_write`'s. Both option structs get smaller, so every function that reads them has other displacements, and
`object_build` loses the blocks that tested for a descriptor (seven copies of 5,265 to 8,188 instructions in the
base's units, four of 2,937 to 5,034 in the head's). Does a benchmark of either writer, of the assembler that calls the object writer, or of the linker
get slower?

**Answer.** No. The object writer's build is faster, as its code is shorter; the rest is within 1.3% of 1 either way.

| Benchmark | Shared rows | Median ratio, head / base | Least | Greatest |
| --- | ---: | ---: | ---: | ---: |
| `benchmark-object-writer` | 7 | 0.9808 | 0.944 | 1.017 |
| `benchmark-executable` | 263 | 1.0017 | 0.941 | 1.036 |
| `benchmark-link --linkers link-foreign` | 60 | 1.0004 | 0.959 | 1.022 |
| `benchmark-foreign` | 8 | 1.0128 | 1.000 | 1.016 |
| `benchmark-assembler` (total of its 21 passes, ms) | 1 | 1.0007 | | |

A row is one timed line of a benchmark's output; its value is the median of the five rounds, and the ratio is the
head's median over the base's. `rows.txt` has all 339. `benchmark-assembler` prints a table that `rows.awk` doesn't
read: its totals over the five rounds are 1.423 to 1.451 ms in the base (median 1.430) and 1.405 to 1.462 in the head
(1.431), and its `object` column is 0.009 ms in every run of both.

The object writer's rows:

| Row | Base | Head | Ratio |
| --- | ---: | ---: | ---: |
| prepare, once for the link | 93.92 | 95.51 | 1.017 |
| build (count, place, fill) | 14.17 | 13.37 | 0.944 |
| build, then write | 16.27 | 15.55 | 0.956 |
| write in place | 9.35 | 9.27 | 0.991 |
| write a new file | 22.70 | 22.78 | 1.004 |
| object in place, in all | 25.57 | 24.85 | 0.972 |
| object in a new file, in all | 39.01 | 38.26 | 0.981 |

`benchmark-foreign` is 1.1 to 1.6% slower on six of its eight rows and the same on two. It times `foreign.c`'s
resolution (open, indices, headers, symbols, resolve), whose functions' code is identical in the two builds (compared
function by function, below): the functions that changed in `link-foreign`'s path are `foreign_driver_flow`,
`foreign_driver_link` and `foreign_driver_symbols`, which fill the smaller `ExecutableOptions`, and the writer's. The
piece before this one moved the same eight rows the other way by 0.2 to 2.2%
(`cleanup-5361-runtime-import-2026-12-17`, whose head is this record's base), and this head is within 1.2% of that
record's base on every row: where the same loops land. The record did not rebuild with other placements to show it.

The rows more than 3% apart, beside the object writer's: `benchmark-executable`'s `patch_other` kernel at 64 KB and
1,024 KB (0.941 and 0.945, back to where it was before the previous piece), its 64 workers' unwind table entries
(0.944), its references of a static runtime's mix, 4 a block (1.036), and three of `benchmark-link`'s one-worker
shared-library rows (0.959 to 0.967).

## What was run

- **Base**: `62444cee`, the second piece (the build `cleanup-5361-runtime-import-2026-12-17` measured as its head,
  SHA-256 `585f671c63a455062ccbfaa18350f8aa296c4535abbf38108fab07d89bad7fae`). **Head**: `055e7dc0` on
  `claude/gracious-dirac-veia9j-5361-writers`, that tree with the one commit, shipped as `git archive` and built on
  the 9700X with `./build.sh --config Release` under its own hold (15.9 s), SHA-256
  `24216337544f7f02ee1e2a5f160754fbe1a48ac3f8ed98593aa68cdfb3f90266`.
- **Runs**: `run.sh`. Five rounds; in each, the five benchmarks in turn, base then head on odd rounds and head then
  base on even ones; every run through `exclusive.sh` on its own (`timeout -k 5 600`). 50 runs, all exit 0
  (`out/status.txt`).
- **Reading**: `awk -f rows.awk out/*.base.?.txt out/*.head.?.txt`; `-v verbose=1` prints every row (`rows.txt`).
- **Code**: both binaries were copied off the host and compared function by function (objdump, addresses
  normalized): 115 function names differ, most of them the assembler's and the tests', which pass or read the two
  option structs; outside tests, benchmarks and the assembler they are `object_build`, `object_count_sections`,
  `object_write_units`, `executable_write`, `executable_write_scripted`, `executable_chunks`, `executable_allocate`,
  `executable_capture_write`, `executable_debug_sections_valid`, five of the linker script's (`executable_script_*`),
  the three `foreign_driver_*` above and `main_command`. `executable_debug_valid` and `executable_debug_sections` are
  gone.

## Files

- `run.sh`: the script as it ran on the 9700X (its `base` is the directory `head` of the previous record's run).
- `out/BENCHMARK.ARM.ROUND.txt` and `.err`: each run's output and `exclusive.sh`'s lines; `out/build.head.txt`.
- `rows.awk`, `rows.txt`: the comparison and its full output.
