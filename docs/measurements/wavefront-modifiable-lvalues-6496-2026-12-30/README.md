# Modifiable lvalues (buster#6496): what the check of each store costs, and the generators (2026-12-30)

`=`, the compound assignments, `++`, `--` and `&` have to look at each of a program's stores: whether it is to an object, and to one that isn't `const`. `sqlite3.c` has 18,000 stores and steps
in 3,540 scopes. `wf_bench --sweep` on the 9700X, `buster-cc`, five corpora, eight placements, each over its merge base. Averages, and the slowest of the 40.

| design | directory | sqlite3 | shell | lua33 | musl1336 | ctest220 | slowest |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| a call for each store that isn't a local's name (`54cf96b9e`) | `sweep-calls` | 1.0235 | 1.0138 | 1.0238 | 1.0208 | 1.0080 | 1.0281 |
| a log of the stores, read once per scope (`28f72ccc6`) | `sweep-log` | 1.0310 | 1.0204 | 1.0265 | 1.0229 | 1.0087 | 1.0352 |
| marks that names and values leave (`ea107edde`) | `sweep-marks-first` | 1.0170 | 1.0093 | 1.0208 | 1.0182 | 1.0067 | 1.0266 |
| marks, trimmed (`e151628f3`, whose code is the pull request's) | `sweep-cc` | 1.0118 | 1.0084 | 1.0200 | 1.0179 | 1.0067 | 1.0245 |

All are over the 1% gate. What samples of cycles said about each:

- **Calls:** the time sat at the first bytes of the three functions, which had left the first caches between two stores. Mispredictions hardly changed.
- **Log:** 17 cycles for a note, without a branch, five notes per scope. Gathers don't pay for five.
- **Marks:** half of what is left is instructions in the walk: three for each of 77,758 names and numbers, two for each of 29,644 members, four for each assignment. The rest is 340 cold
  code lines of 64 bytes that a compile now reads, most of them once. A small unit feels those more: Lua's 33 files take 39 million cycles.
- A scan of each body's tokens, 64 at a time, in front of the walk cost 3% in instructions and wasn't timed.

## Generators

Each compares what the drivers accept and refuse with clang (`SCRATCH` stands for a directory with the drivers).

- `storefuzz.py DIR SEED N`, `storefuzz2.py DIR SEED N`: N random functions with a store each, to objects of 45 declared types with `const` at every level, through 20 kinds of steps.
- `slots.py DRIVER [TYPE...]`: 98 kinds of values of ten types as the target of 21 kinds of stores. Clang crashes on `++*h.n` for a complex array, and refuses `v++` for a vector, which gcc takes.
- `castp.py DRIVER`: 10,192 stores through casts, of which 4,303 are valid. The first design refused 864 of those after it had passed every gate.
- `atomst.py DRIVER`: 480 stores and steps of atomic objects. Clang refuses `p += 1` for an `int *_Atomic p`, which C17 6.5.16.2p1 allows.
