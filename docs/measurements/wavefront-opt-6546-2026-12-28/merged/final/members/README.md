# Optional fix for late record completion

This change is **outside the #6546 comparison**. It applies to the final branch at `86a243a03`. The [patch check](patch.txt) verifies the SHA-256 digest of `6546-final-member-qualifiers.patch` and the resulting tree against `a0b92745e` on `codex/6546-final-members`.

An inner record or a local record can be completed after B1 takes its first snapshot of field qualifiers. Ignoring the actual type of a member discovered later can let B1 discard a volatile read whose value goes unused. The issue predates this prototype. The separate change asks the frontend about that physical field and the selected layer of its type.

The [six-function control](../../../members/unused.c) exercises direct, nested and pointer fields, an ordinary field and repeated accesses. The [64 object checks](objects.tsv) include GCC and Clang. The merge and `86a243a03` each lost the direct read in six of 16 configurations and the nested and pointer reads in all 16. With the separate patch every count matches the reference compilers. Compare the [earlier instructions](demand.s) and [new instructions](follow.s) with the [IR flags](flags.tsv). The added assertions [fail on the unpatched build](negative.log).

| Optimization | Pinned IR files changed | Volatile load flags added | Volatile store flags added | Pinned objects changed |
| --- | ---: | ---: | ---: | ---: |
| O0 | — | — | — | 0 |
| [O1](ir-O1.changes) | 86 | 217 | 75 | [4](obj-main-O1.delta) |
| [O2](ir-O2.changes) | 22 | 105 | 38 | 0 |
| O3 | — | — | — | 0 |

The [earlier investigation](../../members/README.md) identifies the eight changed functions in SQLite and three musl files. Repeating the comparison with the corrected alias rules gave identical object and dump manifests, down to each entry in the change lists. Restoring the 435 flags in a diagnostic copy reproduces the earlier pinned bytes. Of 273 supplemental files, all objects match. One [O1 flag](extra-O1.changes) is restored, and [three O2 pointer loads](extra-O2.changes) in `tq_deep_levels` take the conservative alias class. The independent [audit](../../../audit.c) checks that the two records agree.

The [qualifier test](head.log) covers 158 functions. Six still have explicit known-wrong results. These involve arrays, a compound literal, copying an entire aggregate and an atomic builtin. The [capture checks](capture.log), [B1 operation families](op-fam.log), [modules check](modules.txt) and [sign-off audit](dco.txt) passed.
