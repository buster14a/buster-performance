# Static tables' entries on the tape path: Zydis's rows in the RAD Debugger, on the 9700X

[buster#3900](https://github.com/buster14a/buster/pull/3900) reads a static table's one-token entries without the expression engine, writes a bit-field's unit by its own size's load and store, and sends a plain constant for a bit-field past the cold conversion check. `raddbg_main.c`, the largest of the RAD Debugger's five Linux units, compiles by `--tape` in 79.9 ms where it took 85.6 ms, with 7.8% fewer user cycles, and every object is the same bytes.

The units are the frozen bundle of [tape-rad-9700x-2026-12-01](../tape-rad-9700x-2026-12-01/) (raddebugger `5b0d5f6`), compiled from `raddebugger/build` with its `options.sh`. "Before" is `main` at `76a77abcd` with [buster#3883](https://github.com/buster14a/buster/pull/3883), which put the units back on the path ([its record](../tape-rad-w-3820-2026-12-01/)); "after" is that tree with this change. Both are Release builds for `znver5`, timed under the 9700X's lock on CPU 2.

## Where the time was

A census build of the path (per-file clocks and counts, [the patch](scripts/scaffold-census.patch), [its output](census/), summed by [`census-sum.py`](scripts/census-sum.py)) and `perf record -e cycles:u -c 100003` gave this for `raddbg_main.c` before the change:

- `third_party/zydis/zydis.c` is 11.9 MB, 94% of it table rows: 1.45 M of the unit's 6.3 M tokens, and a quarter of its time. Its members are bit-fields.
- `tape_cc_constant`, `tape_cc_expr`, `tape_cc_init_store` and `tape_cc_initializer` held 6,968 of 32,169 samples, 21.7% ([the profile](9700x/profile/fix-raddbg_main.report)).
- In `tape_cc_init_store`, 51.8% of the samples sat on the instruction after the reload of a word of the stack ([the annotation](9700x/profile/fix-tape_cc_init_store.annotate.txt), at `4b54582`). The unit had been copied there by a size known only at run time, in pieces, and the load of the whole word waited for them to retire.

After the change the four functions hold 4,388 of 29,577 samples ([the profile](9700x/profile/tables-raddbg_main.report)).

## On the 9700X

**Eight placements of each tree** (`./build.sh shifts`, the tape unit's code moved by 0 to 3,696 bytes), five rounds, every unit by every build in turn within a round, one process a reading ([`bp-ab.sh`](scripts/bp-ab.sh), [the readings](9700x/sweep/runs.tsv), [summed](9700x/sweep/summary.txt)). Each figure is the mean over the placements of each placement's median:

| unit | before | after | | user cycles before | after | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 14.82 ms | 14.82 ms | 0.0% | 61.05 M | 61.01 M | -0.1% |
| `raddbg_server_main.c` | 16.55 ms | 16.49 ms | -0.3% | 68.77 M | 68.77 M | 0.0% |
| `radbin_main.c` | 24.46 ms | 24.43 ms | -0.1% | 105.88 M | 105.60 M | -0.3% |
| `lnk.c` | 27.97 ms | 27.94 ms | -0.1% | 124.31 M | 124.10 M | -0.2% |
| `raddbg_main.c` | 85.55 ms | 79.94 ms | -6.6% | 394.57 M | 363.68 M | -7.8% |
| the five | 169.35 ms | 163.61 ms | -3.4% | 754.58 M | 723.17 M | -4.2% |
| `sqlite3.c` | 13.86 ms | 13.80 ms | -0.4% | 68.46 M | 68.32 M | -0.2% |

`raddbg_main.c` runs 1,339.2 M instructions for 1,487.7 M and mispredicts 2,284 K branches for 2,416 K. `sqlite3.c` runs 162.854 M instructions for 162.977 M, inside the half percent that `tools/ci/compile-instructions-tape.txt` (162,960,162) allows.

**The default placement**, fifteen rounds ([the readings](9700x/default-placement/runs.tsv), [summed](9700x/default-placement/summary.txt)): `raddbg_main.c` 80.25 ms before and 74.44 ms after (-7.2%), the five units 156.41 and 150.54 ms (-3.8%).

The sweep's times are longer than the default placement's, taken minutes before it, because the machine had fewer huge pages to give by then: the kernel had 79 M cycles of `raddbg_main.c`'s compile in the sweep and 52 M at the default placement, for both trees alike. The user cycles are the comparison.

**The objects are the same.** Each run's first step compiles every unit by every build and hashes the objects ([default placement](9700x/default-placement/objects.txt), [sweep](9700x/sweep/objects.txt)). All agree but one of the sweep's sixteen `lnk.c` objects: the unit embeds `__TIME__`, and that compile fell in the next second. `-g` objects were compared apart, in a cloud container: all five the same, with `sqlite3.c`'s.

## Two mistakes, and how they were found

The first version of this change was measured before it was proved, and was wrong twice. Both mistakes kept every object the same and passed `test-tape` as it stood.

1. **An entry took the shape of the entry before it.** The engine clears `TapeCC.last`, the last operation's shape, as an expression starts (`tape_cc_push_op`), and the store's checks read it. The token's way didn't clear it: a `0` for a pointer after a `-16` left the path as "an integer 0 an operation made", and `0xffffffffu` after a `-1` passed as one unary minus made. Merged with `main`, all five units left the path.
2. **A constant an address's truth made passed as plain.** `0 && &x` is the constant 0 with the address's mark, which a `_Bool` bit-field's store must refuse (`-Wpointer-bool-conversion`). The shortcut past the cold check looked at the value alone.

What found the second, and would have found the first, is [`tables_fuzz.py`](scripts/tables_fuzz.py): random static tables (rows of bit-fields, integers, floating members and pointers; entries of one token and of operations, in any order; scalars declared together; tables in functions) compiled by the tree before and the tree after, with `-w` and without. The path's reason for leaving, the exit status, what is printed and the object's hash must be the same.

- **10,000 units, none differs** ([seeds 41 to 44](fuzz/)): 5,905 written by the path, 4,095 left, for 19 reasons.
- **Five faults planted in the change, one build each** ([`plant.sh`](scripts/plant.sh)), 600 units a build, every one found ([the outputs](fuzz/)): the two mistakes above (140 and 8 comparisons differ), a signed field's sign bit counted as room (6), an entry of one token whatever follows it (549), a 4-byte unit's other fields dropped (248). The generator's first form found the second mistake in 2 comparisons of 1,200, and only as another reason for leaving; aimed at one-bit fields it finds a unit the faulty build writes.
- **Sixteen faults** planted one at a time each fail `test-tape` ([`faults.sh`](scripts/faults.sh), [its output](faults.txt)), the two mistakes among them: the tables' program has a `0` for a pointer after a negated entry, and two refusals are the cases above.

The differential (`test-tape --differential`, the correctness inventory's two rows) gives every one of `tests/`'s 5,061 files and c-testsuite's 220 the verdict it had: 43 differ, 4,515 leave and 503 are written; 0, 22 and 198.

## What the fuzzer found on `main`

Judged by the full pipeline (`--no-direct`), 145 of the 5,905 units the path wrote are units the full pipeline prints a warning for. The tree before and the tree after agree on each: these are [#3820](https://github.com/buster14a/buster/issues/3820)'s to close, not this change's. Four families, each with a reproduction in [`main-gaps/`](main-gaps/) ([the verdicts](main-gaps/gaps.txt), `main` at `76a77abcd` with #3883):

| file | what the path writes silently | the full pipeline's warning |
| --- | --- | --- |
| `address-truth.c` | `1 \|\| &x` and `0 && &x` as a static integer's initializer, or in a bit-field that isn't a `_Bool`'s | `-Wpointer-bool-conversion` |
| `null-made.c` | `0 * 5`, `(1 - 1)`, `+0`, `'\0'` and `K * 0` as a static pointer's initializer | `-Wnon-literal-null-conversion` |
| `constant-truth.c` | `1 ? 300 : 3` and `1 << 13` as a static `_Bool`'s initializer | `-Wtautological-constant-compare` |
| `after-return.c` | `(1, 2)` as a file-scope initializer after a function whose body ends in a `return` | `-Wunused-value` |

The last is not about tables: after a function that ends in a `return`, the path still takes what follows at file scope for unreachable, and the check that a comma's left operand has an effect is one it makes only where code is evaluated.

## Files

- `9700x/sweep/`, `9700x/default-placement/`: `runs.tsv` (round, unit, build, then `perf stat`'s counts for one process), `objects.txt`, the busiest processes, load and memory before and after, and `summary.txt`. `9700x/remeasure.log` is the run's own log.
- `9700x/profile/`: `raddbg_main.c` by each tree: the per-symbol cycle profile of eight compiles, `perf stat` of fifteen, `--time-stages`, `strace -c`, and `tape_cc_init_store`'s annotation.
- `census/`: five runs of each unit by the census build (`clock`, `count` and `file` lines; a file's columns are its bytes and tokens, then ticks by what the front was doing). It predates [buster#3866](https://github.com/buster14a/buster/pull/3866), so `raddbg.meta.h`'s hexadecimal assets weigh more in it than they do now.
- `fuzz/`: `clean-*.txt` are the four seeds against the change; `planted-*.txt` the five faulty builds.
- `main-gaps/`: the four reproductions and `gaps.txt`.
- `scripts/`: what ran. `remeasure.sh` and `profile.sh` are the 9700X's drivers; `ab-sum.py` and `ab-sweep.py` sum `runs.tsv`.
