# Modifiable lvalues (buster#6496): what the check of each store costs, and the generators (2026-12-30)

`=`, the compound assignments, `++`, `--` and `&` have to look at each of a program's stores: whether it is to an object, and to one that isn't `const`. `sqlite3.c` has 18,000 stores and steps
in 3,540 scopes. `wf_bench --sweep` on the 9700X, `buster-cc`, five corpora, eight placements, each over its merge base. Averages, and the slowest of the 40.

| design | directory | sqlite3 | shell | lua33 | musl1336 | ctest220 | slowest |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| a call for each store that isn't a local's name (`54cf96b9e`) | `sweep-calls` | 1.0235 | 1.0138 | 1.0238 | 1.0208 | 1.0080 | 1.0281 |
| a log of the stores, read once per scope (`28f72ccc6`) | `sweep-log` | 1.0310 | 1.0204 | 1.0265 | 1.0229 | 1.0087 | 1.0352 |
| marks that names and values leave (`ea107edde`) | `sweep-marks-first` | 1.0170 | 1.0093 | 1.0208 | 1.0182 | 1.0067 | 1.0266 |
| marks, trimmed (`e151628f3`, whose code is the pull request's) | `sweep-cc` | 1.0118 | 1.0084 | 1.0200 | 1.0179 | 1.0067 | 1.0245 |

| marks of one operand, tested without a branch on the operator (`9fb060313`) | `sweep-cc-9fb060313` | 1.0098 | 1.0088 | 1.0156 | 1.0121 | 1.0042 | 1.0209 |
| the same, `buster-opt`: four tokens settle most stores | `sweep-opt-9fb060313` | 1.0111 | 1.0107 | 1.0149 | 1.0124 | 1.0083 | 1.0177 |

**On main's new walk** (buster#6997), over buster#7000's `e841bd100`, all eight corpora:

| design | directory | sqlite3 | shell | lua33 | musl1336 | ctest220 | raddbg | radbin | lnk | slowest |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| one mark for a statement, tested where an assignment is applied (`05fd59073`) | `sweep-cc-05fd59073` | 1.0137 | 1.0099 | 1.0166 | 1.0131 | 1.0037 | 1.0138 | 1.0110 | 1.0152 | 1.0224 |

Counted with Pin on `sqlite3.c`: marks of one operand, moved there as they were, +2.1% instructions; no marks and a look at the last tokens at each assignment +3.3% (1.028 timed); the
function's `const` locals marking all of its statements +2.6%; one mark for a statement +1.8% (1.016 timed), and +1.5% once casts, enums and literals no longer mark for nothing. The walk
reads 82,600 names and 29,600 members and applies 14,600 plain assignments. More than the marks cost what they did to the function around them: a second compare of the member cache's
key 270,000 instructions, and values that had to live across a call. `annot.py EXE BLOCKS FUNCTION` prints a function's instructions with how often each ran.

`buster-opt` with the trimmed marks (`e151628f3`), which looked at each store token by token: `report-opt-e151628f3.txt`, up to 1.0288.

All are over the 1% gate. What samples of cycles said about each:

- **Calls:** the time sat at the first bytes of the three functions, which had left the first caches between two stores. Mispredictions hardly changed.
- **Log:** 17 cycles for a note, without a branch, five notes per scope. Gathers don't pay for five.
- **Marks:** half of what is left is instructions in the walk: three for each of 77,758 names and numbers, two for each of 29,644 members, four for each assignment. The rest is 340 cold
  code lines of 64 bytes that a compile now reads, most of them once. A small unit feels those more: Lua's 33 files take 39 million cycles.
- **Marks of one operand:** 16 builds, each with a different half of the six parts, timed by turns at one placement (`factorial/`, `factfit.py` fits them). The marks that names,
  members, calls and casts leave cost 0 to 0.2% each. One branch, "does this operator assign?", cost 0.7 to 1.0%: it is asked at each of 25,000 operators of `sqlite3.c` and mispredicted
  for every eighth. The test has no such branch now. The marks of values cost 0.3 to 0.6%.
- A scan of each body's tokens, 64 at a time, in front of the walk cost 3% in instructions and wasn't timed.

## Generators

Each compares what the drivers accept and refuse with clang (`SCRATCH` stands for a directory with the drivers).

- `lvfuzz.py DIR SEED N`: 200 x N random nested expressions with `&`, `++`, `--` and assignments. `headfuzz.py DIR`: every store behind every head of a statement. `regnames.py CC OPT CLANG`:
  `register` in every place of a parameter list, crossed with declarators, names in parentheses and kinds of functions.
- `storefuzz.py DIR SEED N`, `storefuzz2.py DIR SEED N`: N random functions with a store each, to objects of 45 declared types with `const` at every level, through 20 kinds of steps.
- `slots.py DRIVER [TYPE...]`: 98 kinds of values of ten types as the target of 21 kinds of stores. Clang crashes on `++*h.n` for a complex array, and refuses `v++` for a vector, which gcc takes.
- `castp.py DRIVER`: 10,192 stores through casts, of which 4,303 are valid. The first design refused 864 of those after it had passed every gate.
- `atomst.py DRIVER`: 480 stores and steps of atomic objects. Clang refuses `p += 1` for an `int *_Atomic p`, which C17 6.5.16.2p1 allows.
- `gap.py DRIVERS SHOW`: 17 heads of a statement x 21 chains of prefix operators x 18 operands x 3 stores, 19,278 functions. It found that `*(long*)(void*)++p = 1` was refused and
  `!*++p = 1` and `(**p + i) = 1` were accepted, of which random stores had shown one in 25,000 functions.
- `register.py DRIVERS` with `register-rows.json`: 116 functions that declare the name of a `register` variable again. `many.py DRIVERS`: 1 to 3,000 functions with such a parameter, of
  five kinds, and 122 batches. `deep.py DRIVERS`: a `const` member up to 3,000 levels down.

**`0d51ccc46`, the last head that was timed, over `main`'s `5b305c1e2`** (`sweep-cc-0d51ccc46/`, `sweep-opt-0d51ccc46/`): `buster-cc` 1.0049 to 1.0194 on average, slowest 1.0248; `buster-opt` 1.0062 to 1.0158, slowest 1.0216. The maintainer accepted
that for buster#6998 alone on 2026-12-31 and wanted no more timings; it landed as `79412b83a`, on top of buster#7173. `regamp.py` crosses `&` as both operators with `register` names: 10,000 functions with the last form of the check, none differs but for one kind that clang itself takes in one spelling and refuses in another.
