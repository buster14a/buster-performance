# Commas inside a list's elements (buster#6727, buster#6717)

Change: [buster#6844](https://github.com/buster14a/buster/pull/6844). A comma in parentheses, in a subscript or between a `?` and its `:` ended an element, an argument or a declarator:
`sizeof((int[]){ f(1, 2), 3 })` was 12, and `int x[] = { a[i, 2], 3 };` had 12 bytes with `buster-opt`.

| directory | head | base | result |
| --- | --- | --- | --- |
| `sweep-cc/` | `dd2e7dfb2`, which is `8a4f7723a` merged with its base | `03f38a67a` | `buster-cc`: within 1%, 0.9992 to 1.0008 on average; slowest placement 1.0071, on SQLite. Over `a971d14ad` the build was refused: two functions of the base had the same address in a page at p0 and p1584 |

`cross.py DRIVER...` puts 20 forms with a comma of their own into 84 places inside functions, and 9 constant ones into 23 at file scope, and compares each unit with clang's: 1,887 units.
`cross-before.txt` is `46ce16241`, where 569 results of the two drivers differ (38 of them in the first version of the `asm` place, whose instruction neither driver has), and `cross-after.txt` is `8a4f7723a`, with 6.
`lists.py SEED SECONDS DRIVER...` makes random lists, arguments and declarators from the same forms.
