# Members `[0]` and `[]`, and operands of `sizeof` (buster#6495, #6499; PR 6975)

2026-12-29. Head d6361d39d over main 802d7571c.

- `sweep-cc/`, `sweep-opt/`: `wf_bench --sweep` on the Ryzen 7 9700X, both drivers, after the review. Within the 1% gate: the slowest placement reads
  1.0091 for `buster-cc` (`shell.c` at p528) and 1.0054 for `buster-opt -O2` (`sqlite3.c` at p0). `results.tar.xz` has the raw samples; `results.sha256` is of the
  archive that came from the machine.
- `tools/zero.py`, `rows.py`, `inits.py`: the generators of buster#6916, with arrays without elements and flexible members. They compare what a program
  prints with clang's.
- `tools/definitions.py`: 1,225 units with a type defined inside `__builtin_types_compatible_p`, in 35 contexts, against clang. `tools/depth.py` and
  `nest.py`: operands of `sizeof` in one another, up to and beyond the limit of 255.

The scripts need `S`, a scratch directory with the drivers in directories below it, and most take those directories as arguments.

What the review's question about depth found besides: array sizes that vary, nested in one another, take twice as long with each level on `main`, too
(`sizeof(char[sizeof(char[... y ...])])`: 0.12 s at 16 levels, 15 s at 23). The reader of constants reads such a size as an integer first and then again in full.
