# The audit of missing diagnostics, run again (buster#5564, 2026-12-30)

The programs of [wavefront-semantics-6202-5564-2026-12-26](../wavefront-semantics-6202-5564-2026-12-26), each a violation of a C17 constraint that clang and gcc report. How many a driver
compiles without a word:

| tree | `buster-cc` | `buster-opt` |
| --- | ---: | ---: |
| `main` before buster#6712 | 148 | 143 |
| `main` at `ef7f31cd4` | 86 | 81 |
| with buster#7000, #6998, and the slices for #6492 and #6489 on top (`joined`) | **25** | **20** |

What is left in `joined` (`silent-joined-*.txt`), and why it isn't in those four:

| programs | what | where it belongs |
| ---: | --- | --- |
| 10, and 1 of the six below | faults in a `static inline` function that nothing uses, a failed `_Static_assert` in one | buster#6501: reading them costs time, so it's the owner's decision |
| 5, `buster-cc` only | a function body that uses a name which is only declared behind it | buster#6172 |
| 4 | structures and unions with a flexible array where C17 6.7.2.1p3 has none | GNU C has them: for `-pedantic`, buster#6493 |
| 3 | an incomplete type or `void` in an association of a `_Generic` | gcc and clang take them, as C2y does: for `-pedantic`, buster#6493 |
| 2 | the distance of a `char *` and a `signed char *`, and of a `long *` and a `long long *` | the drivers' words of those types are the same, and the walk that emits code has nothing else |

**Generators**, against clang 23, with the drivers' directory below `$S`:

- `genfuzz.py DRIVERS SEED N`: `_Generic` with a fault in any association, no match, duplicates, two defaults, as a value, a constant, an initializer and in `sizeof`. `main` compiles
  1,388 of the 2,865 invalid programs among the first 4,000. The slice for buster#6489: none of 24,000 differs (`genfuzz2.py`, without statement expressions, whose earlier
  statements nobody checks where only the type counts).
- `genscope.py`: associations whose types and expressions declare names that others use; values. `main` is wrong in 352 of 400 units, the slice in none.
- `callfuzz.py`: the arguments of direct calls, 47 types of parameters. `aicall.py`: such calls in functions that are expanded, with literals of all widths.
- `audit-run.sh CC OPT DIR` runs the programs, and `audlist.py DIR cc|opt` lists what is compiled silently.
