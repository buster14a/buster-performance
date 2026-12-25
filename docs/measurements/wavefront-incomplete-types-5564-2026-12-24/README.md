# Incomplete types are errors in both drivers

[buster#5564](https://github.com/buster14a/buster/issues/5564), [#6154](https://github.com/buster14a/buster/issues/6154),
[#6376](https://github.com/buster14a/buster/pull/6376) at `53dc0dcf4` over `main` at `6b009f654`. Both drivers refuse a value, a definition, a member, a step and a `sizeof` of a struct
or union without a body, and a file-scope object can get its type from a later declaration.

## Compile time

`wf_bench --sweep` on the Ryzen 7 9700X, eight placements:

| | | `sqlite3.c` | `shell.c` | Lua, 33 files | `radbin_main.c` | `lnk.c` |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| `buster-wf-cc` | mean | 1.0033 | 1.0031 | | | |
| | slowest placement | 1.0059 | 1.0081 | | | |
| `buster-wf-opt -O2` | mean | 0.9988 | | 1.0001 | 1.0003 | 0.9992 |
| | slowest placement | 1.0016 | | 1.0041 | 1.0043 | 1.0009 |

`cc/` and `opt/` have the tables, manifests and logs. The samples were `raw.tar.xz`, see `ARCHIVED.tsv`.

## The names of stored functions

[#6339](https://github.com/buster14a/buster/pull/6339) marked every name that a stored function uses, which cost 1.1 million instructions on Lua's 33 files. Nearly every declaration of a header
asks for a name when glibc's inline functions stand before it. The marks are made when a declaration asks now, for all the functions stored since the last time, and that takes back
0.9 million.

## The same objects

2,143 units through `buster-wf-cc` (SQLite, Lua, musl, c-testsuite, the fixtures) and SQLite, Lua, 1,309 files of musl and the RAD Debugger's five programs through `buster-wf-opt -O2` give
`main`'s objects. `scripts/verfuzz3.py` changes tokens in valid files, runs two versions of a driver over each, and lets clang judge where they differ.
