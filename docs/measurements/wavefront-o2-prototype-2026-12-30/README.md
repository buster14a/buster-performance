# A prototype of buster-opt's constants and initializers on the engine's functions

For slice O2 of [buster#6202](https://github.com/buster14a/buster/issues/6202). The design that came out of it is the section
"buster-opt's constants and initializers" of buster's `docs/c-types-and-constants.md`. Base: `138f45326c`, which is O1
([buster#7005](https://github.com/buster14a/buster/pull/7005)) with its quick reader of local declarations. The prototype is
`64846a359c` on the branch `claude/sweet-lovelace-dhv39o-wip`. Its tests aren't written yet.

These are counts of instructions, comparisons of code and random programs, made in a cloud container. Nothing here is a timing for the
1% gate.

## Instructions

`counts.tsv` has callgrind's counts of a compile at `-O2` with x86-64-v3 builds. `ctest220`, `lua` and `musl1336` are one process each.
`buster-cc` takes 1.0000 of the base's for the first five units.

## The same code, and other code

All 2,532 objects of `buster-cc` are the same. `functions-O2.txt` and `functions-O1.txt` list `buster-opt`'s functions whose machine code
differs, without offsets, with their numbers of instructions before and after. At `-O2` 233 of 275 are shorter and 21 longer, in all
8,843 instructions fewer. 25 of them are in the corpora, and none in SQLite, Lua, `radbin`, zlib, libpng or PCRE2.

## Fallbacks and second readings

`mkcen.py` builds a driver that says which functions `-O0`'s copy of the reader reads a second time, and why. `census.py` runs it over
2,532 units.

| | Base | Prototype |
| --- | ---: | ---: |
| Functions that take `-O0`'s code | 1,858 | 1,732 |
| Functions of the samples that are read twice though B1 had their code | 575 | 155 |
| The same for the corpora | 40 | 34 |

`census-before.txt` and `census-after.txt` have the reasons, by the line of B1 that asked for the second reading. What is left is
inline assembly, but for 24 functions. In `lnk.c` that is nine functions with 3.9% of its tokens.

## Random programs

At `-O1` and `-O2`, with clang 23.1.8 and gcc 13.3 as references. None of `buster-opt`'s answers is wrong.

| Generator | Programs | |
| --- | ---: | --- |
| `wf_gen run --mode init`, cases 1 to 64,000 | 62,184 | One differs, by the address of a string literal |
| `autogen.py`, seeds 21 and 22 | 24,373 functions | Objects whose members are read by name, so that small structures stay in variables |
| `constgen.py`, seeds 41 to 43 | 55,495 functions | `sizeof`, `_Alignof`, `offsetof`, selections and builtins, as results and in constants |

- A build with ASan and UBSan found nothing in 4,866, 3,746 and 8,136 more of these, and in 332 files of `src/samples`.
- The first draft had one wrong answer that none of these generators could show: a vector whose lanes the lexer had packed. The test
  programs of [buster#6743](https://github.com/buster14a/buster/pull/6743) did. `autogen.py` writes such lists since then.
- Where `autogen.py` prints "as clang, not as gcc", a later designator names a part of what an expression gave. gcc drops the rest and
  clang keeps it. In a few of those clang is wrong by its own rule, and the generator says `WRONG` for all three drivers: after
  `.m = (S){ a }, .m.x = 0` `x` stays `a`, and after `.m = f(), .m.x = 5` a bit-field beside `x` is 0.
- `volatile.c` has 24 initializers with something `volatile`. 23 have as many volatile stores as before. `v17`, a vector without
  braces of its own, had none and has clang's one now.

The scripts have the paths of the session that ran them.
