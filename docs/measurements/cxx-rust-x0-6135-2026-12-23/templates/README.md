# X0.2: how to instantiate templates

**Copy the definition's typed tape.** A template's definition is read once, and its results are kept, with the parts that wait
for arguments marked. An instance is then a pass over those entries. Against reading the definition's tokens again for every
instance, this costs **0.39 to 0.62** as much from a cold start and **0.15 to 0.20** after a header image, on five units and
eight code placements (0.68 at the worst placement). All tables are in [`results.md`](results.md).

| | Containers | LLVM's headers |
| --- | ---: | ---: |
| Reading again costs, of the plan's budget | 15.8% | 28.9% |
| … after a header image | 74.8% | 36.4% |
| Copying saves, of the budget | 12.6% | 24.1% |
| … after a header image | 60.0% | 30.3% |
| It keeps | 540 KiB | 632 KiB |

A table of settled results beside the tokens, the third method, loses to reading again from a cold start (1.18 to 1.24) and
gains nothing after an image (0.99 to 1.06).

- **Most of the cost is in classes, not functions:** their members' declarations take 5.7 of the 7.3 M cycles on
  `containers`, 20.6 of 25.3 M on `llvm`.
- **With the assumed 1,000 cycles** for each overload that a definition would have to choose, reading again costs 16.4% and
  29.7%. The conclusion doesn't depend on that charge.
- **Names bound at the definition or later:** binding all of them once the whole unit is declared, with a limit on what each
  may see, costs 0.95 to 0.98 of binding them at the definition, and at most one definition a unit binds differently. Without
  the limit 4% to 16% do (`binding.tsv`).

## Which expressions wait

**Type and value are counted apart, and in both directions.** An expression that clang lets wait and the prototype takes for
settled is the dangerous error: a copy would miss something it needs, and look faster for it. The other direction only costs
time.

| Compared with clang | Expressions | Falsely settled | Falsely waiting |
| --- | ---: | ---: | ---: |
| The five units of the timings (`answers.tsv`) | 312,398 | **0** | 534 (0.17%) |
| The 12 other units, looked at only after the rules were done (`answers-held-out.tsv`) | 781,476 | **0** | 1,370 (0.18%) |

The five units have 1,313 non-type parameters, 665 `sizeof` and `alignof`, 139 `sizeof...`, 982 traits, `noexcept` and
`requires`, 21,893 members of something that waits and 27,932 members of the template's own class (`named.tsv`).
`values.cpp` has the small cases: `N + 1`, `sizeof(T)`, a constant member that depends on `T`, an array whose length does.

- By type alone, 36 expressions in the 12 units are taken for settled that clang lets wait: four uses of one member of an
  anonymous union, in a header that nine units share. They are marked as waiting for their value.
- **The timed rule is more careful than C++ asks** where clang is: a class's own member functions, members of its settled
  bases, and names from a `using` inside the body all wait. By the standard's rule alone (`answers-standard.tsv`), 0.03% to
  0.10% are settled that clang lets wait.
- About 6% of clang's expressions have no counterpart: operators' own names, parenthesized lists and pack expansions. Their
  parts are compared.

**All methods give the same result:** one digest for each of 29,120 instances. All 78 planted faults were found. The prototype
reads 99.6% to 100% of the tokens in template bodies.

## What is left out

- Overload resolution, deduction, conversions and constants, in every method, since that work is the same in all. So the cycles
  here are not those of a whole C++ reader.
- Expressions inside the types of a class's members (array bounds, `decltype`, constant arguments), in copying only. They are 5%
  to 10% of the members' tokens. If a copy spent as much on them as reading does, it would cost 0.45 to 0.64 of reading again.

## Corrected on 2026-12-23

The first version of this result (commit `598b34146e`) was timed with a prototype that had two faults. A review of
buster#6136 named the first.

- It compared only types with clang, and marked only those on the tape. Counted as above, 4,322 of 312,388 expressions were
  falsely settled, 304 of them by type. Copies now also fill in what waits for its value: parameters, members, sizes.
- After an image, the copying method had no definitions to copy from, and everything was still in the caches. It showed 0.09 to
  0.16. The definitions' results are there now before the clock starts, and the caches are emptied for every method.

Every measured run now comes right after the same uncounted one, because a process whose tables get no 2 MiB pages is up to a
fifth slower in its first pass. The ranking of the methods didn't change.

## The files

`read.c` is the prototype; `read_names.h`, `read_decls.h`, `read_exprs.h` and `read_base.h` are its parts, `read_keep.h` the two
methods that keep results, `read_time.h` the timed passes. `read_pause.h` and `read_trace.h` belong to X0.5. `key.cpp` is the
clang plugin that writes the answers. `differences.tsv` lists every expression that waits falsely.

```sh
X0=CORPUS GEN=GENERATED templates/tapes.sh X0_CXX TAPES; X0=CORPUS templates/key.sh KEY.so KEYS
templates/build.sh OUT 0 528 1056 1584 2112 2640 3168 3696
templates/answers.sh OUT/read-check TAPES KEYS WORK UNIT...                 # and read-check-standard
GEN=GENERATED templates/values.sh X0_CXX KEY.so OUT/read-check WORK
exclusive.sh templates/time.sh PAD; templates/methods.py OUT_DIR > templates/results.md
```
