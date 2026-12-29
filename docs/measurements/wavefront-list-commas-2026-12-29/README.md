# Commas inside a list's elements (buster#6727, buster#6717)

Change: [buster#6844](https://github.com/buster14a/buster/pull/6844). A comma in parentheses, in a subscript or between a `?` and its `:` ended an element, an argument or a declarator:
`sizeof((int[]){ f(1, 2), 3 })` was 12, and `int x[] = { a[i, 2], 3 };` had 12 bytes with `buster-opt`.

| directory | head | base | result |
| --- | --- | --- | --- |
| `sweep-cc/` | `dd2e7dfb2`, which is `8a4f7723a` merged with its base | `03f38a67a` | `buster-cc`: within 1%, 0.9992 to 1.0008 on average; slowest placement 1.0071, on SQLite. Over `a971d14ad` the build was refused: two functions of the base had the same address in a page at p0 and p1584 |
| `sweep-opt-over/` | `8a4f7723a` | `a971d14ad` | `buster-opt -O2`: **over 1%** on musl (1.0106 at p1584, 1.0052 on average) and c-testsuite (1.0126 at p0, 1.0044 on average); SQLite, its shell and Lua within 1% |
| `last-sweep-cc/` | `aafd2cd20`: the first head with `wf_may_have_comma_operator` inlined, merged with its base | `5c83b556c` | `buster-cc`: within 1%, 0.9995 to 1.0001 on average; slowest placement 1.0039 |
| `last-sweep-opt/` | `77b3e8c3b`: the same with `main` after buster#6665 | `f35a959bf` | `buster-opt -O2`: within 1%, 0.9997 to 1.0024 on average; slowest placement 1.0100, on musl, where the first pass read 1.0156 (and 1.0107 at p1056) |

**Why `buster-opt` was over.** It runs as many instructions as before (1.0002 on musl, 0.9998 on c-testsuite), so this is placement. `placement/arms.txt` has the counters of four versions at the eight placements, 4 file copies each, in one hold of 107 s
(29 rounds on musl, 76 on c-testsuite):

| version | musl, mean and slowest | c-testsuite, mean and slowest |
| --- | --- | --- |
| `head`, `8a4f7723a` | 1.0030, 1.0092 | 1.0043, 1.0149 |
| `fixed`: `wf_may_have_comma_operator` inlined, which stood among the hot functions with 130 bytes | 1.0012, 1.0048 | 1.0025, 1.0091 |
| `neutral`: `fixed` with 416 filler bytes in the cold text and `main`'s text of three functions that no unit here needs (`neutral.patch` over `8a4f7723a`), so that nearly all of the hot text has `main`'s addresses | 1.0013, 1.0077 | 1.0031, 1.0089 |

`arms2.sh SECONDS CORPUS COPIES` makes the raw file, `red2.py` the table, and `sh.py BASE HEAD` says by how many bytes the functions of two builds moved.

`cross.py DRIVER...` puts 20 forms with a comma of their own into 84 places inside functions, and 9 constant ones into 23 at file scope, and compares each unit with clang's: 1,887 units.
`cross-before.txt` is the code of `46ce16241` (built with `main` at `a37a2cb1e` in it), where 537 results of the two drivers differ, and `cross-after.txt` is `8a4f7723a`, with 6.
`lists.py SEED SECONDS DRIVER...` makes random lists, arguments and declarators from the same forms.
