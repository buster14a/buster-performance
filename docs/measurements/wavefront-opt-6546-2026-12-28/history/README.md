# Why the optimizer saved too many declaration versions

On the first run with the record fixes, capture saved 4,979 versions across the eight corpora. The parent saved 40. The [logs by identifier](name-history-a0c43442d.tsv) put the increase in the three RAD unity files. Many of the extra names were intrinsic functions whose first declaration replaced an empty binding.

The lexer gives each new spelling a number. When a declaration changes, capture can ignore an identifier that no earlier body or deferred parameter list mentions. It records index bounds cheaply as it stores functions and scans only when it needs more information. Below the lower bound, `name_floor`, it assumes a previous body might use any identifier. For this reason it matters when that bound advances.

In [radbin](name-start-a0c43442d.tsv) the first 12 functions had 4,529 identifiers available. The [target trace](target-a0c43442d.tsv) shows that `mmx` and `sse2` were interned after functions 12 and 13. Those changes looked like two new lexer batches. By function 14 the lower bound had jumped from zero to 4,529. The [bounds at each save](name-bounds-a0c43442d.tsv) show the effect.

## Reduction and correction

In [named.c](named.c) eight member names have low numbers before any of the functions are stored. Two target attributes introduce new spellings. Later declarations of the eight unrelated global objects should require no saved versions. The earlier function needs the old declaration of `data`, which changes from an incomplete array to a complete one. The [negative control](negative-a0c43442d.log) saved nine versions. The [fixed test](fixed.log) saves one with either tile setting. The eight [objects](reduced.tsv) have the same digest.

The [trial patch](advance-all.patch) on `a0c43442d` advanced the bound at entry to each tile containing new identifiers. The final change in `d65ca5dab` snapshots the identifier count at entry and advances history only when storing a function. It retains the original policy for tiles containing just declarations. The three relevant lines of evidence are the [new bounds](../checks/name-bounds.tsv), [new history by identifier](../checks/name-history.tsv) and [new target strings](../checks/target.tsv).

| Revision | Saved versions | Swaps | Logical capture bytes |
| --- | ---: | ---: | ---: |
| Parent | 40 | 4,466 | 59,790,324 |
| First record fixes through `a0c43442d` | 4,979 | 5,464 | 39,975,409 |
| Advance at tile entry | 41 | 4,842 | 39,777,889 |
| Snapshot at tile entry | 41 | 4,842 | 39,777,889 |

All rows cover [1,594 matching objects](runs.tsv). The last change removes 4,938 entries and 197,520 logical bytes from the earlier prototype. The extra entry compared with the parent is `popcnt` in `lnk`. The string was interned as ID 6,472 after 547 functions. When the name later acquired a prototype after 6,577 functions, that ID was below the conservative bound of 27,940. Keeping that one version accounts for 40 bytes and 376 more swaps. The [old](tokens-a0c43442d.tsv) and [new](../checks/tokens.tsv) per-file counts let you check that the change leaves the token stores alone.

## Reproduction

Use the [build settings](../METHOD.md#inputs-and-compilers) on the named revisions. Build the two alternatives in separate copies of `a0c43442d` with `git apply advance-all.patch` or the source changes of `d65ca5dab`. Compare the object sets using the same eight-corpus driver. For the reduced case run `buster-opt --tile-target N --opt-report --opt-capture-stats --opt-strict -w -c -O2 named.c -o test.o` with N equal to 0 and 64. The negative unit test uses the test file from the final commit with the compiler from `a0c43442d`. The [work notes](../WORK.md) cover the diagnostic traces.

The [earlier vector run](vector-overlap-a0c43442d.log) hit the 120-second limit in the SQLite B2 execution check while several other experiments were running. In the [first run on the final revision](vector-timeout-d65ca5dab.log), four self-test fixtures also reached time limits. The diagnostic, error, reference and target checks did not complete. I retained both logs and reran the full gate in isolation with the original timeouts. See the [separate rerun](../checks/vector.log) for the result.
