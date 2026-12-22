# Wavefront: qualifiers of function types and `restrict` in `_Generic` (buster#6008)

A signature keeps a word for each parameter, its type with the qualifiers behind its pointers, and a type's extras have
`restrict` and every pointer level. Signatures are written for every function a unit calls or defines, and extras for every
declaration, so the change was swept for time.

## Time

The sweep of the PR's second head, `9e00905b`, is queued on the 9700X; its table comes with the next commit. `first-head/` has
the first head's.

## Correctness

`scripts/gen.py SEED N` (from `wavefront-5959-type-extras-2026-12-22`, with `restrict` added) and `scripts/genf.py SEED N`
(function types) write C files that ask `_Generic` for a type and its near neighbours; `DEEP=3` adds up to three pointers.
`scripts/run.sh GEN "DRIVER" "SEEDS" N NAME` compares them with clang 23, and `scripts/reg.sh NAME BASE HEAD` lists the checks
that are right with BASE and wrong with HEAD:

| files | checks | wrong, base | wrong, head | right on base, wrong on head |
| --- | ---: | ---: | ---: | ---: |
| `gen.py`, seeds 1 to 4, 500 | 16,757 | 2,462 | 0 | 0 |
| `genf.py`, seeds 1 to 20, 105 | 18,691 | 13,565 | 48 | 0 |
| `DEEP=3 gen.py`, seeds 11 to 13, 500 | 21,035 | 5,436 | 0 | 0 |
| `DEEP=3 genf.py`, seeds 31 to 60, 35 | 9,147 | 7,080 | 904 | 0 |

What is wrong on the head is a qualifier behind the third pointer of a function's parameter, which a signature's word has no
bits for (11 of the 48), or a function whose result points to an array or a function (buster#6041; 37 of the 48). Some seeds
of `genf.py` are refused by both (buster#6041's last case) and not counted.

`first-head/` is the PR's first head, `219e9b7a`, which took a level from `const` and `volatile` to make room for `restrict`:
132 of the first two rows' checks were right on the base and wrong there.
