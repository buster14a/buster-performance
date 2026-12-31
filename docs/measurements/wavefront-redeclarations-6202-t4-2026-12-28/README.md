# Redeclarations at file scope (buster#6202, T4, buster#6665), 2026-12-28

The wavefront compiler had no rule for a file-scope name that is declared again. buster#6665 adds one, and most of its work is to compare a
function's definition with its prototype: 1,372 times in `sqlite3.c`. This record has what that cost and how the cost was found.

All times are from `benchpress`, a Ryzen 7 9700X, under its lock.

## Sweeps of `buster-cc` from before the review ended

| Head over base | Report | `sqlite3.c` mean | Slowest placement of all |
| --- | --- | ---: | --- |
| `1f4400d16` over `5f6794715` | `sweep-cc-first/report.md` | 1.0051 | 1.0112, Lua at p528, twice |
| `8e897b542` over `1c4e6c05d` | `sweep-cc-second/report.md` | 1.0062 | 1.0109, `sqlite3.c` at p2112, twice |

Both are over the gate of 1.01. Between them the instructions on `lobject.c`, counted one by one, had gone from +0.18% to +0.10%, and the
times didn't follow.

## Sweeps of `buster-cc` after a review

| Head over base | Report | `sqlite3.c` mean | Slowest placement of all |
| --- | --- | ---: | --- |
| `061352c98` over `e0c6b1fbe` | `sweep-cc-third/report.md` | 1.0038 | 1.0100, musl at p3696: within the gate |
| `bff1619c5` over `02fd8c2d1` | `sweep-cc-fourth/report.md` | 1.0057 | 1.0106, `sqlite3.c` at p1584, twice: over it |
| `49be18325` over `e896d92e6` | `sweep-cc-fifth/report.md` | 1.0026 | 1.0146, musl at p3168, twice: over it (musl's mean is 1.0085) |
| `dd1a7b4b6` over `9484ea1fc` | `sweep-cc-sixth/report.md` | 1.0032 | 1.0097, Lua at p1584: within the gate. It landed (buster#6665). musl's mean is 1.0042 |

`buster-opt` at `49be18325` is within the gate: `sqlite3.c` 1.0037, `shell.c` 1.0026 and Lua 1.0026 on average, 1.0079 at the slowest
(`sweep-opt-first/report.md`). The head that landed is, too: 1.0025, 1.0012 and 1.0016, 1.0064 at the slowest (`sweep-opt-second/report.md`).
`sweep-opt-do-condition` belongs to buster#6850, a fix of `buster-opt` that came out of this work: 0.9998 on both.
`sweep-cc-hidden-scopes` and `sweep-opt-hidden-scopes` belong to buster#6887 (`e40b33c73` over `5752ce0ab`), which keeps a function's tags
while a declaration of the file is read from inside of it: 1.0010 to 1.0033 in `buster-cc`, 1.0063 at the slowest, and 0.9979 and 0.9982 in
`buster-opt`, 1.0075 at the slowest.
`sweep-cc-blocks` and `sweep-opt-blocks` belong to buster#6700 (`103b3d077` over `0ec2b18bc`), the names of blocks and parameter lists:
1.0045 to 1.0055 in `buster-cc`, 1.0083 at the slowest, and 0.9993 and 1.0020 in `buster-opt`, 1.0077 at the slowest.
`sweep-cc-linkage` and `sweep-opt-linkage` belong to buster#6952 (`e1d32da5e` over `c794aeb0b`), what blocks declare with linkage: 0.9966 to
1.0001 in `buster-cc`, 1.0031 at the slowest, and 1.0013 and 1.0000 in `buster-opt`, 1.0060 at the slowest.
`sweep-cc-statements` and `sweep-opt-statements` belong to buster#6970 (`c4648fe28` over `a5e5817d5`), tags that end with their statement: 0.9986 to
1.0026 in `buster-cc`, 1.0068 at the slowest, and 1.0031 and 1.0017 in `buster-opt`, 1.0097 at the slowest.
`sweep-cc-later-tags` and `sweep-opt-later-tags` belong to buster#6989 (`097e13554` over `b697bdf1d`), tags that the file declares behind a
function: 0.9991 to 1.0017 in `buster-cc`, 1.0049 at the slowest, and 1.0014 and 1.0009 in `buster-opt`, 1.0044 at the slowest. Its hot
functions grow by 37 bytes. The first version had the comparison inline, 170 bytes in two of them, and Lua at +0.45% cycles over main in
`count4.sh`, where its predecessor had +0.17%.
`sweep-cc-vm-params` and `sweep-opt-vm-params` belong to buster#6996 (`69dafa57c` over `fa15a94c5`), a parameter's type that takes the size of
one in front of it: 0.9997 to 1.0017 in `buster-cc`, 1.0052 at the slowest, and 0.9996 and 0.9992 in `buster-opt`, 1.0034 at the slowest.
`sweep-cc-list-tags` and `sweep-opt-list-tags` belong to buster#6999 (`325114b5c` over `4b9722fe1`), tags in a list's sizes and second
definitions: 0.9986 to 1.0005 in `buster-cc`, 1.0067 at the slowest, and 0.9994 and 1.0007 in `buster-opt`, 1.0047 at the slowest.
`sweep-cc-unread` and `sweep-opt-unread` belong to buster#7001 (`7de329cad` over `ef7f31cd4`), names in the unread parts of operands and in
front of readers that look ahead: 0.9994 to 1.0037 in `buster-cc`, 1.0084 at the slowest, and 0.9991 and 1.0019 in `buster-opt`, 1.0056 at the
slowest. Two of the eight places of main's `buster-opt` had one page offset there, so `scripts/shimsweep.sh` put the same 64 bytes into both
sides at p528. That is why the manifest names two commits which no branch has.
`sweep-cc-read-again`, `sweep-opt-read-again` and `sweep-cxx-read-again` belong to buster#7001's final head (`349ad009e` over `0c50033cd`), where
whoever begins to read text puts the names aside that it has declared before: 1.0023 to 1.0071 in `buster-cc`, 1.0099 at the slowest, 1.0017 and 1.0011
in `buster-opt`, 1.0079 at the slowest, and 1.0005 in `buster-cxx`. `cc.layout` was main's, so the changed lines had no counts.
`sweep-*-read-again-merged` are the same for its merge, `050e9117b` over `98cde024a`: 1.0018 to 1.0049 in `buster-cc`, 1.0096 at the slowest, 1.0021 and
1.0016 in `buster-opt`, 1.0085 at the slowest, and 1.0002 in `buster-cxx`.

## The same change, over the gate after a merge (buster#6970)

| Head over base | Reports | Lua's mean | Slowest of `buster-cc` | Slowest of `buster-opt` |
| --- | --- | ---: | --- | --- |
| `c4648fe28` over `a5e5817d5` | `sweep-*-statements` | 0.9997 | 1.0068, Lua | 1.0097 |
| `c163af9b1` over `7bb719935`, only a merge of main | `sweep-*-statements-merged` | 1.0048 | **1.0127**, Lua at p2640, twice | 1.0071 |
| `faa3403d3` over `7bb719935` | `sweep-*-statements-placed` | 1.0009 | 1.0071, musl | 1.0064 |
| `7ee6e5e27` over `7bb719935`, the head that goes in | `sweep-*-statements-final` | 1.0023 | 1.0087, musl at p2112 | 1.0030 |

The change is the same 111 bytes in a hot function and 2.7 KB of new cold ones in the first two rows, and Lua takes 0.02% more instructions in
all four. `scripts/count4.sh` counts arms by turns at the sweep's eight placements, Lua over main:

| | Cycles | Mispredictions |
| --- | ---: | ---: |
| `c163af9b1` | +0.42% | +0.60% |
| the hot function's `for` only without a tag: +42 bytes in place of 111 | +0.39%, +0.34% | +0.51%, +0.49% |
| and the functions that hardly any unit runs in `.text.wf_cold` | +0.22%, +0.17% | +0.19%, +0.22% |

So it wasn't the hot function. The new cold functions stood among cold functions that every unit runs a few times, and moved those.

**The second row's fix made worse code.** It sent a `for` in a function with a local struct to another reader, which I took for a copy of the hot
one. That kept `int i = 0` in memory. No unit of the corpora has it, so all objects were main's. The reviewer asked for a comparison of both
routes: `for-headers/gen.py` makes 3,312 functions, each with a local struct and without, and `compare_with_main.py` compares them with main's
bytes. `for-headers/small.c` is the smallest one: with `-DT` it has the struct, and both ways have to give the same loop. Both routes have one
reader now, and all 6,624 are main's bytes in both drivers.

## Three places for one check (buster#6700)

Each stored prototype is asked whether its list has a name twice. First the check stood inline in the three readers that store prototypes.
That was 896 more bytes in `wf_lower_tile` and `wf_fs_phrase_run`. As a loop over what a tile has stored, once a tile, it takes a few more
instructions and less time. Four placements each, one copy, `perf stat` (`cycles:u`), over `main`:

| | `sqlite3.c` | `shell.c` | Lua | musl |
| --- | ---: | ---: | ---: | ---: |
| inline: instructions | 1.0034 | 1.0036 | 1.0024 | 1.0051 |
| inline: cycles | 1.0069 | 1.0063 | 1.0065 | 1.0096 |
| inline: L1I misses | 1.0743 | 1.0665 | 1.0926 | 1.0724 |
| a loop: instructions | 1.0038 | 1.0041 | 1.0030 | 1.0064 |
| a loop: cycles | 0.9990 | 0.9999 | 0.9976 | 1.0048 |
| a loop: L1I misses | 1.0147 | 1.0325 | 0.9874 | 0.9783 |

The sweep of the head with the loop reads 0.5% higher than these four pairs. One copy of a file at four placements isn't enough for a gate.

`scripts/isamp.sh` samples instructions by function. The program is deterministic, so a fixed period hits the same instructions in every run,
and the rows by function are worthless then. `scripts/jit.c` runs a random number of instructions before it starts the compiler, which fixes
that. It pointed at `wf_parse_fn_params_cold`, and counting calls showed that every prototype was bound twice.

The third was within the gate, but another session found a regression in that head, so it never landed.

## The instructions of the fourth sweep's head, by source line

`sqlite3.c` took 0.529% more instructions than on main, 584,000 of 110.4 million (`scripts/count.sh`, `perf stat`, the same in every run),
with the same page faults and branch misses within 0.6%. Nearly all of them are in the file's declarations: `scripts/cut_bodies.py` cuts
the 2,608 function bodies out of the preprocessed file, and `scripts/step.c` counts how often each address runs then. That took 40
minutes in a container. `scripts/lines.py` gives the counts to source lines, with a build that has `-g1` and the same code, and
`scripts/cmp.py` compares two builds by the text of their lines.

| Where | `bff1619c5` over main | |
| --- | ---: | --- |
| All of the file without bodies | +658,509 | of 15.9 million |
| `wf_declare_fn_by_tokens` | +196,051 | 1,372 calls |
| `wf_lower_tile` | +145,393 | 56 for each definition, in many places: 15 of them for one flag |
| `wf_parse_fn_params_cold` | +85,888 | marks that a list of plain parameters doesn't need |
| Prototypes that are read since the definition is spelled differently | about 150,000 | 46 of them |

`c2b5b19e5` takes 0.370% more than main on `sqlite3.c`, 0.201% on `shell.c` (0.280% before) and 0.207% on Lua (0.255%).

## musl pays by code lines

The fifth sweep's head took only 0.46% more instructions than main on musl, but 0.85% more time. musl is one process with 1,336 units of about
19 microseconds, and each walks through 5,570 different code lines of 64 bytes, 350 KB, so L1I never has them. `scripts/codelines.py` counts them
from the stepper's counts over every eighth unit: main 5,568 a unit, that head 5,608.

| Function | Code lines a unit over main |
| --- | ---: |
| `wf_declare_fn_by_tokens` | +11.3 |
| `wf_lower_tile` | +10.3 |
| `wf_parse_struct_spec_cold` | +4.6 |
| The comparison by types and what it calls | about +10 |

Three plain cases took that comparison by types: 188 of 425 have a tag among the parameters, 95 are `(void)`, and most of the other 142 have
`_Complex`. `95f5fafd0` settles them by the tokens. It also drops a range check from the loop that resets the last unit's 575 macros.

Counted once at each of the eight pads (`scripts/cntp.sh`: one file for each build, so a single cell is off by up to 1%):

| Over main, mean of eight pads | Instructions before | Cycles before | Instructions after | Cycles after |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3.c` | +0.39% | +0.34% | +0.40% | -0.37% |
| `shell.c` | +0.22% | +0.34% | +0.23% | +0.34% |
| Lua | +0.21% | +0.08% | +0.08% | -0.18% |
| musl | +0.46% | +0.88% | -0.22% | +0.23% |

**The order of the hot functions had changed, too.** LLVM emits the functions of one section in the order of the call graph's cycles, and a new
call edge made the page-aligned `wf_lower_function` the last instead of the first, with a hole of 3.4 KB in front of it. Pinning it took 0.2% to
0.4% off at p1584 and nothing at p0. L1I misses vary by 15% between placements for other reasons, too.

## Where the time went

Cycle samples (`scripts/sample2.sh`, `perf record -e cycles -c 200003` over 4 file copies of each program) by function, in thousands of
cycles for one compile of `sqlite3.c`, which takes 52,700:

| Head | New functions together | `wf_declare_fn_by_tokens` | All, over main |
| --- | ---: | ---: | ---: |
| `fde0ee916` (`samples/sqlite3-fde0ee916.txt`, one placement) | 236 | 139 | 1.0057 |
| `f7412e7f0`, both lists in one vector, four placements | 181 | 118 | 1.0039 (1.0030 to 1.0053) |

- **The comparison waits more than it works.** 190 instructions a call became 135, and 101 cycles became 86. Two misses on the stored
  prototype and the latency of the chain are the rest.
- **314 of the 1,372 prototypes had been read already**, for a call. Those went through a general comparison by types, at about 270 cycles each with everything around it.
  They compare the parameters' words now and keep the binding.
- **Lua's 33 units** at `8716b16bd` (`samples/lua33-8716b16bd.txt`): 1.0047 over four placements, 1.0081 at the slowest. main's own four
  differ by 0.8%, and the head's by 0.06%.

A single placement misled twice here: the unchanged functions move by up to 90 thousand cycles each, more than most new ones cost.
Instructions sampled at a fixed period (`instructions:u`) are right in total and wrong by function, since every run takes the same samples.

## Checks

`scripts/` has the generators that found what the suites didn't. Each compares with clang and gcc and counts what it compared.

| Script | What it makes | Found |
| --- | --- | --- |
| `late_matrix.py` | a function that names a tag, and another kind of the same tag before or behind it, for every way in which a function is read | 380 valid units of 1,000 refused by a head that every suite and a review had passed |
| `lists_rand.py` | programs whose parameter lists declare tags and enumerators, run and compared by what they print | 603 of 1,028 wrong on main |
| `VM=1 lists_rand.py` | the same with sizes that the function's entry computes, and names on both sides of a call | 539 of 1,021 wrong on main, 259 on `061352c98`, none of 8,239 on `a42060c84` |
| `batch_lists.py` | such units together in one process and alone | nothing |
| `seqs.py`, `krs.py`, `pairs.py` | sequences of declarations, old-style definitions, all pairs of declarations | the counts are in the pull request |
| `scopes_rand.py` | functions and objects that blocks declare with linkage, for the third pull request | wrong conversions of a call, on main |
| `stmts_rand.py` | tags and enumerators in the headers and the unbraced bodies of statements | a `do`'s condition that reads the body's variables, in `buster-opt` on main (buster#6850) |
| `dorand.py` | loops and variables that hide each other | the same: 499 of 1,200 wrong on main, none with the fix |
| `twice_rand.py` | constants and values that declare a name behind a use of an outer one | text that is read twice: 419 of 1,107 wrong on main, none in constants with the fix |
| `hidden_rand.py` | functions with tags, enumerators and variables of their own around the first use of a declaration of the file that needs others | the caller's tags are lost: 394 of 976 wrong on main, none of 4,019 with buster#6887 |
| `forms.py` | each clause pair in a plain, `static`, inline, expanded and captured function | nothing: 882 units right in both drivers |
| `dsunits.py` | runs units that another writer made from the standard's text | names that outlive their statement: 41 of 60 wrong on main |
| `names_rand.py` | variables, parameters, typedefs and enumerators with the names of another file's functions and objects, which blocks declare again | a prototype bound a second time over a variable: 360 of 1,500 wrong on a head that a review had cleared, 189 on main, none of 8,200 on `103b3d077`; and valid units that `buster-opt` refused since buster#6902 |
| `stm.sh` | 52 forms of a tag in a statement's header or body, and a use behind it | 40 wrong on main, none with buster#6970 |
| `marks.py`, `marks2.py` | text that is read twice inside statement expressions, and in every header and unbraced body, then a variable and another statement | 332 of 1,504 wrong on main. The first head of buster#6970 left a mark behind in 712 of 1,520, without a wrong value: a check that printed them found that, not the values |
| `lists_scope.py` | a tag or an enumerator in 23 forms of an initializer and something behind it | the braces of a list ended the scope: 312 of 660 wrong on main, 29 with buster#6970 |
| `uneval_scope.py` | the same in 30 unevaluated operands and 16 contexts | names in the parts that nobody reads aren't declared: 2,977 of 4,320 wrong, also with buster#6970 |
| `cleanups.py` | statements that end names and cleanups at one place | nothing |
| `empty_list.py` | `int x() { ... }` with prototypes and `int x();` in blocks and in the file, in every order | 145 of 897 that both clang and gcc refuse are accepted, and no valid one is refused |
| `opv.sh`, `opw.sh` | operands whose end and type take a reading of their own | wrong sizes on main |
| `r4.sh` | functions that name or complete a tag which the file declares behind them | 4 for 9, on main |
| `waiting_tags.py` | a struct's body that names a new tag early, one of a list's own later, and the file's behind it, on both sides of 64 tokens | 16 of 384 wrong on main, none with buster#6989 |
| `clocks.py` | a prototype, a body that is read late and a tag, in five orders | the same words of two prototypes taken for the same types: 532 of 2,000 wrong on main, 352 on buster#6989's first head, none now |
| `vmparams_rand.py` | parameters whose types take the sizes of earlier ones, in prototypes and old-style definitions | main refused all 355 of the first 400 units that clang and gcc agree about; none is wrong with buster#6996 |
| `listtags_rand.py` | two or three declarations of one function whose lists declare tags, in a type or only in a size | main refuses 986 of 1,883 valid ones |
| `redecl.txt` with `tab.sh` | 55 of those by hand | main refuses 20 valid ones |
| `twice_matrix.py` | a tag or an enumerator defined twice in one scope, in every pair of places, and a control with two names for each | main takes 5,877 of 12,540 that C17 forbids, and refuses no control |
| `pos.py` | a legal or a second definition at the same token positions of a late body or list and of the file's text | nothing in 960 units |
| `order_matrix.py` | a name that a skipped part of a `_Generic` or a `__builtin_choose_expr` declares, in a later association's type or behind a string that gives an array its size | main gets 1,462 of 2,198 wrong and takes 119 of 418 invalid ones |
| `ahead_matrix.py` | a use and a hiding declaration in one expression, list or declaration, in both orders, some 220 forms | main gets 154 of 1,938 wrong in `buster-cc` and 144 in `buster-opt`; none is wrong with buster#7001, which refuses 36 with `asm` by name |
| `open_array.py` | `int x[] = { 1, 2, 3 };` and other declarations of x, in blocks and in the file, in every order; `FORM` and `KIND` change the definition and the functions | main (`050e9117b`) takes 296 of 488 invalid ones in `buster-cc` and 320 in `buster-opt` |
| `again_matrix.py` | 81 kinds of expressions with two holes, filled in 15 ways with uses in front of a hiding declaration, inside of it and behind it, in 21 contexts that read their text more than once | main (`0c50033cd`) gets 4,525 of 21,003 wrong in `buster-cc` and 4,154 in `buster-opt`; none is wrong with buster#7001 |
| `again_batch.py` | units of that in one process, forwards and backwards, against the object that each gives alone | nothing in 6 x 400 |
| `reduce.py` | no generator: cuts a failing file down | |
| `protos.sh` | 29 forms of a list with a name twice | a second declaration like the first was never looked at |
| `later.sh` | 90 programs whose block declares a function in front of the file's prototype | nothing in the 75 valid ones |
| `places_scale.py` | units with N objects, N prototypes and N late bodies, N from 1,000 to 16,000, and up to 40,000 definitions with an empty list | buster#7015's first head took 127 ms where main takes 20; its second takes 22 |
| `unread_errors.py` | 14 errors, each with a valid control, in 35 parts of operands that nobody evaluates, in 10 contexts | main (`2b3f55126`) takes 2,735 of 4,004 invalid units in each driver |
| `proto_tags.py` | tags of another kind in prototypes that nobody calls | main (`2b3f55126`) takes 302 of 2,411 invalid units in each driver |
| `unread_rand.py` | random expressions, literals, statements and declarations in operands that nobody evaluates | main (`2b3f55126`) takes 95 of 140 invalid units |

Block declarations against the file's (buster#7015): `sweep-{cc,opt,cxx}-block-lists` compare `423784206` with `050e9117b`, and
`sweep-{cc,opt,cxx}-block-lists-merged` its merge with `f821eb1cf` against that. All rows are within 1%: the slowest placement reads 1.0068 and 1.0055.

The copies of macro calls (buster#7017, a fault that the merge queue's fuzzer found beside buster#7015): `sweep-{cc,opt,cxx}-macro-copies` compare
`82724c2a9` with `5314f69e8`, buster-cc and buster-opt on eight corpora. All rows are within 1%.
`sweep-{cc,opt,cxx}-scope-notes` compare its second head, `f82b11f3b`, with the same base: the walk to a name's scope isn't repeated for each declarator.
All rows are within 1%. `again_scale.py BINDIR...` times declarations that name 1,000 to 8,000 things again.
`sweep-{cc,opt,cxx}-scope-notes-landed` compare buster#7017 as it landed, `0805d055`, with `1c5587696`, and `sweep-{cc,opt,cxx}-block-lists-joined`
buster#7015's last head, `704aa2ef2`, with `0805d055`. All rows are within 1%.
`objects-buster-*.txt.xz` have the first 16 digits of the SHA-256 of each object that both drivers write for the 1,725 corpus files and `speedtest1.c` (`objreceipt.sh`), for the
base and the head: `0805d055` and `704aa2ef2` for buster#7015, `ed2971085` and `c944b513e` for buster#7172. All are the same but for `lnk.o`, which has the time in it.
`sweep-{cc,opt,cxx}-unread-errors` compare buster#7172's head `c944b513e` with `ed2971085`. All rows are within 1%.

`build-times-7172` compares the builds of buster#7172 (`c944b513e`) with those of `ed2971085`: all pass, with the wall time of the clean Release build open.

`sweep-{cc,opt,cxx}-unread-errors-landed` compare buster#7172 as it landed, `80efe20b3`, with `2f64f4989`. All rows are within 1%.

`excess.py BINDIR...` has values without a place in their object, right and wrong, in five places: 575 units that clang and gcc take and 610 that both refuse. main
(`80efe20b3`) and buster#7000 (`7d0801c04`) miss 6, a statement expression outside of functions.

`objects-buster-7017-0805d055f.txt.xz` is the same receipt for buster#7017 as it landed, over `1c5587696`.
