# Conversions between records, against clang (buster#6664, 2026-12-28)

`gen.py` writes 17,774 units: 34 forms of a conversion (initializers, assignments, arguments, returns, `?:`, evaluated and not) for each
pair of 24 types with a structure or union on one side at least. `run.sh NAME COMMAND...` compiles each and keeps the exit
status, and `cmp.py NAME...` compares those with clang's (`clang.txt`). Run them in a directory of their own.

```sh
python3 -I gen.py
bash run.sh clang clang
bash run.sh main_cc PATH/buster-cc
python3 -I cmp.py main_cc
```

clang 23.1.8 accepts 1,505 units and refuses 16,269. The drivers were built at `-O0`; `buster-opt` ran with `-O2`.

| Compiler | invalid units that it accepts | valid ones that it refuses |
| --- | --- | --- |
| `buster-cc`, `main` at `9662e1a3` | 12,392 | 0 |
| `buster-opt`, the same | 11,636 | 0 |
| both, `claude/exciting-noether-fb7z4k-wip` at `26a610d0` | 785 | 40 |

What is left on that branch:

- **734, `static_init` and `file_init`:** a compound literal of another type initializes a static object. `main` accepts the same 734.
- **36 and the 40 valid ones, with `_Atomic` structures as members and elements:** the branch is from before buster#6649, which gave those
  types numbers of their own. `main` accepts the 40.
- **15, `assign_call` and `assign_literal`:** a function's result or a literal of type `_Atomic struct A` for a `struct A`. clang
  refuses these and C has no rule against them.
