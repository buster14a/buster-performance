# A return in an unbraced loop at a function's end (buster#6715)

Change: [buster#6718](https://github.com/buster14a/buster/pull/6718). `int r(void) { while (1) return 7; }` never returned with `buster-cc`.

| directory | head | base | result |
| --- | --- | --- | --- |
| `sweep-cc/` | `8ab354f8d` | `5204aa485` | `buster-cc`: within 1% on SQLite (0.9978 on average) and its shell (1.0001); slowest placement 1.0049 |
| `sweep-opt/` | `8ab354f8d` | `5204aa485` | `buster-opt -O2`: within 1%, 0.9998 and 0.9996; slowest placement 1.0041 |

`walk.py SEED SECONDS DRIVER...` makes functions of nested control statements, mostly without braces, and compares what they do with clang's code. Each `return` calls a
function that leaves a trace, since many of these functions run off their end, where the value is undefined. With the fix 13,960 functions in 349 files agree in both drivers; without it 83 of 102 files don't.
