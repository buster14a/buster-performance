# buster-opt's constants and initializers come from the engine (O2 of buster#6202)

[The pull request](https://github.com/buster14a/buster/pull/7016), head `dc59f322c3` over `main` at `f821eb1cf0`, which has #7005 (O1). `review/` has the
patch of `b1_sink.c`, for tools that get none from GitHub because of its size.

## Compile times on the 9700X

Head against `main`, whole comparisons by `wf_bench --sweep` at eight placements. `sweep-cc/`, `sweep-opt/` and `sweep-cxx/` have the reports, the
manifests and the samples.

| | `buster-cc` | slowest place | `buster-opt` | slowest place |
| --- | ---: | ---: | ---: | ---: |
| sqlite3 | **1.0005** | 1.0050 | **0.9933** | 0.9970 |
| shell | **0.9989** | 1.0060 | **0.9959** | 0.9992 |
| lua33 | **0.9998** | 1.0029 | **0.9952** | 1.0021 |
| musl1336 | **1.0002** | 1.0026 | **1.0016** | 1.0074 |
| ctest220 | **0.9985** | 1.0023 | **0.9880** | 0.9897 |
| raddbg | **0.9989** | 1.0018 | **0.9853** | 0.9886 |
| radbin | **0.9992** | 1.0008 | **0.9951** | 0.9967 |
| lnk | **0.9998** | 1.0035 | **0.9944** | 0.9971 |

`buster-cxx` over the headers: **0.9993**, slowest place 1.0027.

## Run times of what `buster-opt` makes

`runtime/same-objects.txt`: the programs of the `runtime` profile compile to the same 74 objects with the drivers `buster-opt+0` of the sweep above, whose
hashes it names. So there is nothing to time.

## Objects at this head

`buster-cc` makes `main`'s object for each of 2,398 units. `objects/` has the functions of `buster-opt` whose machine code differs, with the number of their
instructions in both and the first two that differ, by O1's `scripts/objclass.py`. The design document gives the reason for each kind
([O2's section](https://github.com/buster14a/buster/blob/dc59f322c3/docs/c-types-and-constants.md)).

## A struct with more than 32,768 members

The table that finds members was full there, and each designator read the whole list. It grows now. Members of lists that were read, for a struct
with a designator for each member, counted by `scripts/member-steps.sh LIMIT` with the old limit (13) and the new one (15), a power of two of sets of four:

| Members | old, in order | old, backwards | new, either way |
| ---: | ---: | ---: | ---: |
| 8,192 | 8,196 | 8,196 | 8,196 |
| 16,384 | 16,388 | 16,388 | 16,388 |
| 32,768 | 1,073,741,828 | 953,188,356 | 32,772 |
| 36,864 | 1,358,954,500 | 1,222,815,748 | 36,868 |
| 40,960 | 1,677,721,604 | 1,526,702,084 | 40,964 |
| 49,152 | 2,415,919,108 | 2,234,204,164 | 49,156 |

Static and automatic objects have the same counts. The largest number of members that a unit of the corpora puts into the table is between 3,072 and
4,096, in `raddbg_main.c`.

## Generators

Each compares programs with clang, and `autogen.py` with gcc as well. They need `buster-cc` and `buster-opt` in each DIR.

- `scripts/autogen.py SEED SECONDS DIR...`: functions whose objects stay in variables, with every kind of initializer.
- `scripts/constgen.py SEED SECONDS DIR...`: functions that ask for constants.
- `scripts/biggen.py SEED COUNT DIR...`: structs of 30,000 to 44,000 members.
- `scripts/plant.py`: the 19 faults that were planted in O2's code, one at a time.
