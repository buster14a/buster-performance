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
  refuses these and gcc 13 accepts them.

## Static objects from compound literals (`static/`)

`static/gen.py` writes 10,137 units: a literal of each of 31 types for an object of each, as a whole object (file scope, `static` in a function and
in an inline one, parentheses) and as a member or an element. `run.sh` above compiles them. `cmp.py COUNT NAME...` compares the verdicts with
clang's and `vals.py NAME COMMAND...` the size and the bytes of the object. `new` is `f23f03eb`, the change for buster#6664, and the last
rows are that change on `main` at `9662e1a3` with buster#6657 (`29b5372c`) merged in.

| Compiler | invalid units that it accepts | valid ones that it refuses | objects compared | with other bytes than clang's |
| --- | --- | --- | --- | --- |
| `buster-cc`, `main` at `9662e1a3` | 4,336 | 560 | 405 | 19 |
| `buster-opt -O2`, the same | 4,393 | 555 | 340 | 10 |
| `buster-cc`, `new` | 566 | 551 | 414 | 2 |
| `buster-opt -O2`, `new` | 566 | 551 | 344 | 0 |
| `buster-cc`, `new` with #6657 | not counted | 4 | 961 | 2 |
| `buster-opt -O2`, `new` with #6657 | not counted | 4 | 877 | 0 |

- **The 566 invalid ones:** gcc 13 accepts all but 44 with `-w -flax-vector-conversions`. Those 44 give a static pointer or `long` in a function the
  address of a literal, which is no conversion between records.
- **The valid ones that `new` refuses** have a literal of a scalar or complex type for a value, which #6657 reads. The last four are
  `{ (I4){ 1 } }` for a vector.
- **The 2 objects** are GNU C's empty structure, 0 bytes with gcc and 1 with clang.

## Automatic objects (`automatic/`)

`automatic/gen.py DIR` needs `static/gen.py` beside it as `g0.py`, and the drivers of the base and the change in `DIR/newmm` and `DIR/new0`. 9,052
functions with the same types. Of the 1,029 that clang takes, `main` refuses 18 (`buster-cc`) and 2 (`buster-opt`), and `new` none. The values are equal
but for `char* = (char[4])`, which prints an address, and `int = (_Complex double)` with a designator, which buster#6656 repairs.

## Literals inside literals (`random/`)

`fz.py DIR FROM TO` writes a program for each seed, 40 static objects of random nested types whose initializers have compound literals wherever C
allows them, and prints each object's size and what its pointers lead to. It compares `DIR/buster-cc` and `DIR/buster-opt -O1` and `-O2` with
clang. A second object behind each shows an overlap. `ck.c` reads constants back from objects that literals made, and has open arrays whose elements
name more literals. `cz.c` has complex objects from literals of other arithmetic types. Both need buster#6657.

| Compiler | seeds | same as clang | clang refuses the program | ours refuses it | different |
| --- | --- | --- | --- | --- | --- |
| buster#6711 `b3ae1d99` with #6657 `40c1104d` | 0 to 399 | 386 | 14 | 0 | 0 |
| buster#6711 `b3ae1d99` | 400 to 559 | 149 | 11 | 0 | 0 |
| `main` at `9662e1a3` | 0 to 59 | 2 | 1 | 57 | 0 |

## The tree with buster#6657 (`349c24bc`)

`main` at `57eacc58`, which has #6657, against buster#6711 with it merged in. The same generators.

| Compiler | invalid static units that it accepts | valid ones that it refuses | objects compared | with other bytes |
| --- | --- | --- | --- | --- |
| `buster-cc`, `main` | 4,560 | 21 | 944 | 19 |
| `buster-opt -O2`, `main` | 4,617 | 16 | 865 | 10 |
| `buster-cc`, #6711 | 790 | 4 | 961 | 2 |
| `buster-opt -O2`, #6711 | 790 | 4 | 877 | 0 |

No valid unit that `main` takes is refused by #6711, neither here nor among the 1,029 valid automatic ones, of which `main` refuses 18 and 2. gcc accepts
all but 16 of the 790, and none of the 16 has a structure or an array for the whole object. `random/fz.py` for the seeds 1000 to 1299: 290 programs as with
clang, 10 that clang refuses.

## The final form (`fe7642c2`)

`random/fz.py` has complex numbers, vectors of two types, `__extension__`, empty lists and earlier declarations since then, and a fifth argument puts the objects
into functions. `random/lines.sh < random/counts.txt` compares single lines with clang and gcc: what one value of a list fills.

| Compiler | objects | seeds | same as clang | clang refuses the program | ours refuses it | different |
| --- | --- | --- | --- | --- | --- | --- |
| buster#6711 `fe7642c2` | static | 5000 to 5299 | 276 | 24 | 0 | 0 |
| buster#6711 `fe7642c2` | in functions | 7000 to 7249 | 250 | 0 | 0 | 0 |
| `main` at `57eacc58` | in functions | 7000 to 7039 | 29 | 0 | 11 | 0 |

The static and automatic units of the sections above give the same counts as `349c24bc`: 790 and 4, no valid unit that `main` takes refused, and no other bytes.

## Compile time on the 9700X (`sweep/`)

`sweep/cc` is `wf_bench --sweep` of `buster-cc` for the head that the review of buster#6711 cleared, `c3a4bc41be40bcd8fa468fa4d13bb779d0c8dc10`, over its
merge base `d7d6075c3e5d7bd157021c6c7c8153ec508f2e3e`: manifest, raw samples, log and `report.txt`. Within the 1% gate: sqlite3 1.0006 and shell
1.0007 on average, slowest placement 1.0055.

`sweep/opt` is `buster-opt -O2` for the same head and base. Within the gate: sqlite3 0.9981 and shell 0.9985 on average, slowest placement
1.0057.

`sweep/same-code-df65cb54.txt` compares the timed head with `df65cb54`, which has `main` at `1c0dde19` (buster#6718) merged in. In each driver one
function changed, #6718's, and one is new. Of the functions that `same-code` calls hot, `buster-cc`'s five in the main text and
`buster-opt`'s other four stay at their addresses, and the rest lie 64 bytes further on.
