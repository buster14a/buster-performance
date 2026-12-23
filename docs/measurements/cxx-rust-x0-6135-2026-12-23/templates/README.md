# X0.2: how to instantiate templates

**Copy the definition's typed tape.** A template's definition is read once, and its results are kept, with the parts that wait
for arguments marked. An instance is then a pass over those entries. Against reading the definition's tokens again for every
instance, this costs **0.40 to 0.62** as much from a cold start and **0.09 to 0.16** after a header image, on all five units
and at all eight code placements. All tables are in [`results.md`](results.md).

| | Containers | LLVM's headers |
| --- | ---: | ---: |
| Reading again costs, of the plan's budget | 15.4% | 27.8% |
| … after a header image | 41.1% | 18.7% |
| Copying saves, of the budget | 13.6% | 22.6% |
| … after a header image | 34.4% | 16.1% |
| It keeps | 540 KiB | 632 KiB |

A table of settled results beside the tokens, the third method, loses to reading again: 1.20 to 1.23 as much cold.

- **Most of the cost is in classes, not functions:** their members' declarations take 5.5 of the 7.1 M cycles on
  `containers`, 19.8 of 24.3 M on `llvm`.
- **With the assumed 1,000 cycles** for each overload that a definition would have to choose, reading again costs 16.2% and
  28.9%. The conclusion doesn't depend on that charge.
- **Names bound at the definition or later:** binding all of them once the whole unit is declared, with a limit on what each
  may see, costs 0.967 to 0.980 of binding them at the definition. That is too little to decide anything, and 2 to 22
  definitions a unit bind differently.

## Why the comparison holds

- **The prototype knows what waits.** It decides for each expression whether its type waits for the arguments, from the
  declared types alone, and was compared with clang on five units: 0.11% to 0.20% of the expressions differ (`answers.tsv`,
  each one in `differences.tsv`). The limit was 1%. By the standard's own rule, which the design uses, 1.8% to 3.3% differ
  from clang (`answers-standard.tsv`): clang makes every member function of the template's own class wait, and members of its
  settled bases.
- **It reads nearly everything:** 99.6% to 100% of the tokens in template bodies. The limit was 80%.
- **All methods give the same result:** one digest for each of 29,120 instances. All 78 planted faults were found.

**Left out in every method:** overload resolution, deduction, conversions and constants, since that work is the same in all.
So the cycles here are not those of a whole C++ reader.

## The files

`read.c` is the prototype; `read_names.h`, `read_decls.h`, `read_exprs.h` and `read_base.h` are its parts, `read_keep.h` the two
methods that keep results, `read_time.h` the timed passes. `read_pause.h` and `read_trace.h` belong to X0.5. `key.cpp` is the
clang plugin that writes the answers.

```sh
X0=CORPUS GEN=GENERATED templates/tapes.sh X0_CXX TAPES; X0=CORPUS templates/key.sh KEY.so KEYS
templates/build.sh OUT 0 528 1056 1584 2112 2640 3168 3696
templates/answers.sh OUT/read-check-clang TAPES KEYS WORK                  # and read-check, by the standard's rule
exclusive.sh templates/time.sh PAD; templates/methods.py OUT_DIR > templates/results.md
```
