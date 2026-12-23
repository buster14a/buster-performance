# Wavefront: evidence for one set of type rules and one constant evaluator (buster#4961)

What [docs/c-types-and-constants.md](https://github.com/buster14a/buster/blob/main/docs/c-types-and-constants.md) in buster
states with numbers or about clang and gcc. Everything is a count or an answer. Nothing here was timed.

- **Where:** a cloud container (4 CPUs, AVX-512), Ubuntu's clang 23.1.8 and gcc 13.3.
- **What:** buster `e5e2dd1`, with the test matrix of buster#6200. The corpora are the ones that `tools/ci/fetch-pinned.c`
  pins, with the flags of `tools/wavefront/wf_bench_corpora.c`.

## 1. How often the engine is wrong: `wf_sema`

`wf_sema-cc.txt` and `wf_sema-opt.txt` are the output of `wf_sema --check` for `buster-wf-cc` and for
`buster-wf-opt --wf-opt -O2`: 21,248 forms in their places, judged against clang's and gcc's frozen answers.

| Driver | Right | Wrong value | Missing refusal | False refusal | Abnormal end |
| --- | ---: | ---: | ---: | ---: | ---: |
| `buster-wf-cc` | 12,312 | 2,024 | 5,911 | 995 | 6 |
| `buster-wf-opt -O2` | 12,318 | 2,021 | 5,911 | 996 | 2 |

The lines `known, SLICE:` split them by the slice of the design that owns the fix.

## 2. Which types need a row: the census

The design keeps most types in a word and 12 bits of qualifiers, and gives the others a numbered row, at most 16,383 a unit.
`census.c` takes each type of a unit from clang's libclang, applies that rule, and counts the rows and who holds them. It
doesn't read the engine, whose type word has already lost that a type was an enum or an `aligned` typedef.

| Corpus | Units | Most rows in a unit | of them for declarations | Names with a row | Members | Parameters | File declarations |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite | 2 | 47 | 23 | 9 of 27,044 | 40 of 4,677 | 3 of 16,481 | 3 of 5,503 |
| Lua | 33 | 23 | 9 | 154 of 24,224 | 28 of 22,936 | 263 of 27,715 | 78 of 18,173 |
| musl | 1,361 | 10 | 9 | 182 of 360,909 | 31 of 204,297 | 55 of 447,063 | 143 of 280,462 |
| RAD Debugger | 5 | 609 | 413 | 2,898 of 217,925 | 828 of 32,082 | 1,403 of 130,388 | 1,097 of 31,957 |
| buster-wf-cc and buster-wf-opt | 2 | 108 | 46 | 236 of 100,276 | 112 of 7,479 | 120 of 46,278 | 74 of 2,826 |

- **1,282 of the 1,403 units need no row.** The most, 609, is `raddbg_main.c`: 335 enums, 95 pointers to one of the others, 58
  qualified ones, 52 functions that return one, 29 with qualifiers behind a pointer to an array or a function, 19 aligned
  typedefs, 18 arrays and 3 arrays of no elements.
- **Rows for expressions count too,** whether or not the engine would ask for them, so these are upper bounds.
- **Names declared again** at file scope, which the design checks against the first: 1,626 of 6,471 in `sqlite3.c`, 3,639 of
  22,274 in `raddbg_main.c`. No unit has an `extern` in a block.

`census.tsv` has every unit. The 121 types that it couldn't name are `__bf16` and clang's own functions. `check.c` has one
declaration of each kind, and `check.expected` the 17 rows that the rule gives by hand.

```sh
clang -std=c17 -O2 -Wall -Wextra -Werror census.c -o census /usr/lib/x86_64-linux-gnu/libclang-23.so.1
./census --rows check check.c | awk -F'\t' '$3 != "in place" && NF==5 {print $2 "\t" $3 "\t" $5}' | diff - check.expected
./census.sh "$PWD/census" INPUTS BUSTER > census.tsv   # INPUTS from `fetch-pinned wavefront INPUTS`, both absolute
```

## 3. How cold the rules are: calls

`calls.tsv` counts the calls of the functions that the design replaces, from a build with `count-calls.diff` on top of
`e5e2dd1`. Its object for `sqlite3.c` is the plain driver's. Compiling `sqlite3.c` (269,376 lines) makes 246 calls of the typer,
277 of the integer evaluator, 313 of the address evaluator, 174 of the general declarator reader and 8,769 of `wf_bind_push`.

## 4. What clang and gcc do

`facts.sh` asks both compilers again for each line of `facts.tsv`: the 32 statements of the design that no cell of `wf_sema`
has. All hold.
