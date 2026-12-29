# Module checks across three consecutive main revisions

The [four exact names](ownership.tsv) tracked by #6818 and #6855 are already
in the checker table after #6665. The separate table updates in #6821 and
#6857 are redundant. Neither is needed to reproduce these results.

| Buster merge | Modules in ten programs | Uses across modules | Exceptions in use | Problems |
| --- | ---: | ---: | ---: | ---: |
| [#6665](f35a959bf.log) | 80 | 19,744 | 231 | 0 |
| [#6786](96f196fa2.log) | 80 | 19,774 | 231 | 0 |
| [#6852](5752ce0ab.log) | 80 | 19,774 | 229 | 4 |

For the full SHA in each row of ownership.tsv, use a clean checkout and run
`build/modules check` from the Buster repository root with its unmodified
table. Check the names in `src/buster/tools/ci/modules.txt`. The two
earlier runs exit zero. The third exits one for #6875. Compare
`git diff 96f196fa2 5752ce0ab -- src/buster/compiler/lower_walk_body.c`.
The walk now discards the expression statement value through an inline helper.
It no longer calls the old helper or directly reads statement depth and writes
the last value. The module check must match the new boundary exactly.
