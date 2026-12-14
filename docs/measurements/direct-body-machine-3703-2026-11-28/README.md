# The body machine's reading (buster#3703, step 2): a prototype on a recording

[buster's `docs/direct-path-redesign.md`](https://github.com/buster14a/buster/blob/main/docs/direct-path-redesign.md)
allocates 27 cycles a token to reading `sqlite3.c`'s expressions, where today's generator spends 53 (18.8 M cycles
over 352,614 tokens, no code made). That is the largest allocation of its one-core plan, and nothing measured stood
behind it. Step 2 of [buster#3703](https://github.com/buster14a/buster/issues/3703) asks for a prototype that can
refute or confirm it: a body's tokens made into typed postfix records by passes, checked against a recording of what
the generator made of the same tokens.

**The gate.** Pass: 30 cycles a token or fewer over the expressions it takes, 90% or more of the expression tokens
taken, every type the recording's. Refuted: above 40 cycles a token, or under 80% taken.

**The result: refuted, on the cycles.**

| | gate | measured |
| --- | --- | --- |
| every taken expression's types | the recording's | **the recording's**: 0 differences over 104,541 operators, 93,715 names and 45,506 results in `sqlite3.c`, and over 47,919, 50,332 and 24,728 in musl's 1,011 direct units |
| expression tokens taken, `sqlite3.c` | 90% (refuted under 80%) | **93.60%** (330,055 of 352,614) |
| cycles a taken expression token, 9700X | 30 (refuted above 40) | **98.4** (32.47 M cycles a unit); 80 without the statements' walk |

The prototype reads a taken expression token for 98 cycles where the plan needs 30 and today's generator reads one
for 53. It is not a near miss: it runs 225 instructions and 1.63 mispredicted branches a taken token (141 and 1.02 a
body token), and today's whole reading runs 137 and 0.62 a token. Before a type is computed, the records alone
(the index, the names' facts, the roles, the operators' ends, the records, and the 2.7% of expressions the
reference parser reads) are 41 cycles a taken token: at the gate's refutation line without the sweep and without
the statements' walk. By the design's own rule, the generator's plan falls to its emitter's row and one core's plan
to about 0.78 GB/s, less what step 1's own result (−1.86 M cycles of its −4 M, on the issue) takes from that row.

What the number is and is not: it is one prototype, written in this record's session, exact against the recording,
restructured five times with the 9700X's counters (below), and its last three restructurings moved it by under 2%.
It is not a proof that no body machine reads at 30. What it does show is where such a machine's cycles go, and that
the two things the allocation assumed did not hold here: the checks are not bits of class tables (they read
constants' values, marks and tokens' shapes, at every operator), and most of the passes are loops of one
identifier, record, operator or statement at a time, each with its own mispredicted branches, not 64 tokens a step.

- **Host:** `benchpress` (Ryzen 7 9700X), every run under `~/buster-fast-bench/exclusive.sh` by itself, pinned to
  CPU 2 (`scripts/bp-run.sh`). The lock listed no other busy process at any of the runs; its lines that name the
  sessions a run waited for are removed from the files (`scripts/filter-results.sh`). `results/host.txt` has the
  load through the series and the busiest processes at its start (another session's job, under the lock then).
- **Unit:** the frozen `sqlite3.c` with the corpus's headers and predefines and the 9700X job's options, as in
  [the redesign's record](../direct-redesign-2850-2026-11-28); 1,355 units of the corpus's musl (Zig 0.14.1's
  musl 1.2.5) with the musl corpus job's options (`scripts/musl-dumps.sh`).
- **buster:** main `96d30523`.
- **Builds:** in a cloud container with CI's clang 23.1.4, `-march=znver5 -O3`, static, and shipped
  (`prototype/mk.sh`, `scripts/mk2.sh`).
- **Units of time:** cycles, instructions and mispredicted branches are user mode's counters around a round (a unit's
  2,675 bodies), medians of 31 rounds. The passes' split is in TSC ticks (a tick is 1.46 cycles: 32,659,316 cycles
  in 22,357,870 ticks).

## The recording

`patches/c_direct-recording.diff` on main `96d30523`: the redesign's record's instrumentation and this step's, all
under `-DBUSTER_DIRECT_DUMP`. With the macro the generator writes, beside the front's dump, a file of 64-byte records
(`gen.bin`) and its tables as it leaves them (complex types, members, parameters, symbols). The object it makes is
the product's, byte for byte, with the macro and without (`results/object-identity.txt`).

| record | what it holds |
| --- | --- |
| a body's begin and end | its token range, its function's symbol and type, and how it was compiled (a unit's body, a checked inline body, a deferred one) |
| a binding, an unbinding, a symbol's change | the name, the symbol, and the fact the generator holds: type, storage kind, place, use flags, fold class; a tag's binding |
| an expression's begin, result and end | its token range, the flags it was compiled with, its value (type, kind, constant, lvalue, marks) |
| a leaf | the identifier's token and the fact the generator used for it (a local's, a global's, a function's, an enumerator's, a builtin's, a flagged symbol's) |
| a node | each operator the generator reduced: its token, its result's value, the conversions it made, and which of the 28 cold checks it asked |
| an argument, a context | each argument's type before and its parameter's; a store's, a return's and a switch's target type |
| a value | `sizeof(type)`, `offsetof`, a string literal's array type and end |

`sqlite3.c`: 446,124 records for 2,675 bodies (526,309 tokens), 47,009 expressions (352,614 tokens), 110,963
operators and 97,056 identifier leaves (`results/census1.txt`). The loader (`prototype/rec.h`) replays the bindings
and compares every leaf's recorded fact with the replay's: 0 differ, after 2,895 corrections it writes itself for
file-scope symbols the generator changed without a binding (a completed type, a mark).

## The prototype

`prototype/`, C with AVX-512, standalone: `machine check DUMP...` and `machine time DUMP ROUNDS`. Two paths make the
same 32-byte records (`body.h`: operator, the distances back to its operands, its token, and the value: type, kind,
marks, the operator that made it, place, constant):

- **The reference path** (`twin.h`, `sweep.h`): a token at a time, a shunting-yard as the generator's, then each
  record's value by the generator's rules restated on records (its reduction rules, `fval_emit_binary`,
  `fval_store`, `fval_emit_call`, `fast_cc_check_implicit_conv` and the cold checks). It is the oracle between the
  recording and the vector passes, and the scalar baseline.
- **The vector passes** (`vec.h`, `sweep_fast.h`), a body at a time:

| pass | what it does | how |
| --- | --- | --- |
| the index | the brackets' depth, the identifiers that are no member's or tag's name | 64 tokens a step: compares, a prefix sum of bits in the register |
| the names' facts | each such identifier's fact, 16 bytes, as the body's bindings leave it where it stands | one loop over the identifiers; the bindings' places are a bitmap |
| the statements' walk | each statement, and each expression's range and context | a statement at a time; its end and its brackets' match by 64-byte compares of kinds and depths |
| the roles and the keys | each expression token's role (operand, prefix, binary, postfix, a type name's) and its key (depth and precedence) | 64 tokens a step: class by a permute, a cast's and `sizeof`'s type name by an add's carry, casts by rounds; then a closing bracket's opener by a compare backwards |
| the operators' ends | each operator's right end: the first token after it with a key at or below its own | a compare of 64 keys an operator |
| the records | each record's place in the postfix order by two prefix sums (records before a token, operators ending at it), and the records | prefix sums 64 a step; then a loop a class of record |
| the sweep | each operator's value and checks; each expression's context | the operators' records by compares of an operator byte a record; members' chains on names in one loop with no dispatch (the chains are a bitmap by an add's carry); the rest in postfix order by short rules, and by the reference path's full rule where an operand is not plain |

An expression with a token or a name outside the passes' tables (2.7% of them) is read by the reference parser
alone; one with a name whose use is the generator's own is refused unread. A statement is refused, and left to
today's generator, where any record of its expressions is refused or its context is.

## The check

`machine check` reads every body by both paths, compares the two paths' records byte for byte, and compares every
taken expression with the recording: each operator's result type, each leaf's type, each expression's value's type;
and, where the generator makes code, whether the value is a constant, the constant, whether it is an lvalue, its
marks and the operator that made it. `results/check-sqlite3.txt`, `results/check-musl.txt` (the container's build),
and `results/check-sqlite3-9700x.txt` (the timed binary, on the 9700X: the same lines).

| | `sqlite3.c` | musl's 1,011 direct units |
| --- | ---: | ---: |
| bodies | 2,675 | 10,687 |
| expression tokens the generator compiled in them | 352,614 | 358,897 |
| ... in expressions the walk finds with their ends | 352,531 (99.98%) | 339,150 (94.50%) |
| ... **in statements the machine takes** | **330,055 (93.60%)** | **205,165 (57.17%)** |
| operators checked, types that differ | 104,541, 0 | 47,919, 0 |
| leaves checked, that differ | 93,715, 0 | 50,332, 0 |
| expressions' values checked, types that differ | 45,506, 0 | 24,728, 0 |
| values checked where code is made; constancy, constant, lvalue, marks, operator that differ | 196,351; 0, 0, 0, 0, 0 | 97,088; 0, 0, 0, 0, 0 |
| records compared between the two paths, that differ | 263,258, 0 | 131,684, 0 |

Refused, by the statement's first reason, in expression tokens and their share:

| reason | `sqlite3.c` | musl |
| --- | ---: | ---: |
| a library call checked by its name or attributes (`memcpy`, a nonnull or format function's) | 9,006, 2.55% | 2,753, 0.77% |
| a token-shape check (precedence, parentheses, `sizeof`'s operand, a returned address) | 4,519, 1.28% | 2,668, 0.74% |
| modifications `-Wunsequenced` would look at | 3,389, 0.96% | 1,142, 0.32% |
| a builtin, `va_*`, `_Generic`, `offsetof` | 1,976, 0.56% | 551, 0.15% |
| a type name past a specifier's words and stars | 1,882, 0.53% | 1,080, 0.30% |
| a shape the reader doesn't parse (a brace initializer, a statement expression, `asm`) | 1,260, 0.36% | 416, 0.12% |
| a constant the generator looks at itself (a fold's dead arm, an index past an array) | 402, 0.11% | 4,051, 1.13% |
| a type outside the tables (`long double`, 128-bit) | 21, 0.01% | 120,559, 33.59% |
| a flagged symbol | 0 | 758, 0.21% |
| operands the tables question | 21, 0.01% | 7, 0.00% |

musl's share is its headers': `isnan`, `signbit` and their like expand to a `long double` call in every statement
that uses one (the 189 `math` and 68 `complex` units the direct path itself refuses are not in the 1,011), and 5.5%
of its tokens are brace initializers' elements, which the walk does not read. The gate's share is `sqlite3.c`'s.

**What the check verifies and what it does not.** A taken expression's types and values are the generator's:
verified, on 2,675 + 10,687 bodies. That the machine refuses every statement the full pipeline would question is
verified only where the recording can show it: every unit here compiled, so the generator questioned nothing in them,
and the recording says which cold checks each expression consulted (`check N` lines: in `sqlite3.c`'s taken
expressions, 4,658 implicit conversions looked at in full, 1,414 parenthesized equalities, 616 sequencing looks, 372
binary operand looks, 194 `sizeof` decays, 168 constants into bit-fields, ...). No program the direct path refuses
was run through the machine; step 2b's gate (the same object bytes) is what would catch a check the tables miss.

## The timing

`scripts/bp-final.sh`, and `scripts/bp-builds.sh` and `bp-missing.sh` for the runs whose wait for the lock ran out;
`results/time-vector.txt`, `time-vector-split.txt`, `time-reference.txt`, `counters-*.txt`, `profile-*.txt`
(the profiles are of a build with each pass out of line, `-DPASS_NOINLINE`). A round reads the unit's 2,675 bodies
from the recording's tokens and events, with the names' table reset before it; 31 rounds, medians.

| | cycles | instructions | mispredicted branches | cycles a taken expression token | a record | a body token |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| **the vector passes** | **32,471,349** | 74,244,627 | 538,844 | **98.38** | 114.2 | 61.7 |
| the reference path, a token at a time | 38,746,706 | 98,171,530 | 632,072 | 117.39 | 140.4 | 73.6 |
| today's generator, expressions with no code made (the redesign's record) | 18.8 M | | | 53 of its 352,614 | | |

The passes, read apart by the TSC (a second run, 32,659,316 cycles):

| pass | TSC ticks | share | cycles a taken expression token |
| --- | ---: | ---: | ---: |
| the index | 174,888 | 0.8% | 0.8 |
| the names' facts | 1,687,103 | 7.5% | 7.5 |
| the statements' walk | 4,243,951 | 19.0% | 18.8 |
| the roles and the keys | 2,415,305 | 10.8% | 10.7 |
| the operators' ends | 516,441 | 2.3% | 2.3 |
| the records | 3,566,477 | 16.0% | 15.8 |
| the reference parser's expressions (1,280 of 46,932) | 953,127 | 4.3% | 4.2 |
| the sweep | 8,399,339 | 37.6% | 37.2 |
| between the bodies (the file scope's events) | 401,239 | 1.8% | 1.8 |

**Which cycles the gate counts.** Today's 53 cycles a token are `fast_cc_expr`'s; the statements' loop is the plan's
other row (61 cycles a token today, 35 allocated, over 173,695 tokens). The walk here is that row's work in part
(it finds the statements and the expressions; it declares nothing, the bindings come from the recording): 6.2 M
cycles, 36 a token of the bodies' other tokens. Without it the expressions' own passes are **80 cycles a taken
token**, and 75 over all 352,614. Either way the reading is twice the 40 cycles above which the gate is refuted.

By a body's size (`--sizes`), in TSC ticks a body token: 75 under 32 tokens (623 bodies), 55, 51, 46, 41, 40, 36,
and 36 from 4,096 tokens (6 bodies, 65,798 tokens). A body's fixed cost is there (the median body has 76 tokens),
but the largest bodies still cost 52 cycles a token: the cost is the tokens', not the bodies'.

## Where the cycles go

- **The 64-a-step kernels are cheap, and they are a small part of the work.** The index and the operators' ends are
  3 cycles a taken token; the roles' pass is 11, part of it a loop a closing bracket. Everything else is one loop
  iteration an identifier (the facts), a record (the records), an operator (the sweep), a statement (the walk) or a
  token (the reference parser's expressions), and those are 83 of the 98 cycles.
- **The front end, not memory.** Of the 8 dispatch slots a cycle, 47% are empty for want of ops from the front end
  and 9% stall on the back end (`results/counters-vector.txt`); L1D misses are 2.4 a taken token, nearly all filled
  from L2. 104 K of the 539 K mispredictions are indirect branches: the sweep's dispatch on a record's operator
  and the walk's on a statement's first token.
- **The sweep is 37 cycles a taken token, 86 an operator record.** 142,314 operator records a round. 8.8% of them
  need the full rule (`results/sweep-rules-and-levels.txt`, 12,546 a round): every cast (3,282), unary minus
  (1,422), conditional (651), `+=` and `|=` (1,051), comma (362) and division (340); 746 of 1,074 `|` and 368 of 636
  `<<`, which fold constants; 593 of 13,352 calls and 297 of 16,096 stores. The short rules are not table lookups
  either: a store's is "the source's own type, or two plain scalars and no constant, or a small integer constant, or
  a null constant into a pointer", an argument's the same against its parameter, a comparison's reads both operands'
  kinds, marks, places and the operators that made them. By the profile (`results/profile-*.txt`), the loop that
  dispatches on a record's operator is 117 instructions, 56 cycles and 0.96 mispredicted branches an operator
  (110,273 a round), the members' loop without dispatch 86 instructions, 31 cycles and 0.30 a member (32,041; its
  table's probes average 1.09), and the contexts and the bitmaps the rest.
  That is what mirroring 28 checks costs when the checks read values.
- **The records are 16 cycles a taken token, 18 a record,** and 44 instructions a record: two or three loads of the
  prefix sums, a table byte, a 16-byte fact, and one or two stores, in a loop a class of record a 64-token block.
- **Instructions.** 225 a taken token against 137 a token for today's whole reading. A pass that writes its result
  to arrays for the next pass to load again pays for both ends; the fused generator keeps the same values in
  registers.

## What paid and what did not

Each build was timed when it was made and again at the end, the five in a row (`results/time-build-*.txt`), on the
9700X under the lock, 31 rounds. The table has the runs at the end; the first runs read 104.0, 97.6, 99.6, 99.6 and
99.3 cycles a taken token, so a build's reading moves by about 1.5% between sessions of the host.

| build | what changed | cycles a round | a taken token | instructions | mispredicted |
| --- | --- | ---: | ---: | ---: | ---: |
| the reference path | a token at a time; the full rule for every record | 38.75 M | 117.4 | 98.2 M | 632 K |
| v1 | the vector passes for the records; the reference path's sweep | 33.97 M | 102.9 | 79.6 M | 594 K |
| v2 | the sweep visits operators only, by short rules; an argument is a record | 32.73 M | 99.2 | 73.3 M | 526 K |
| v3 | one loop over a body's operators; the contexts from bitmaps | 32.71 M | 99.1 | 72.7 M | 555 K |
| v4 | the facts as one loop before the walk; members' chains as one loop; refusals unread | 32.81 M | 99.4 | 74.5 M | 541 K |
| v5 | the passes' pointers in locals; an operator's record as one store | 32.67 M | 99.0 | 74.2 M | 537 K |
| final | v5 with the harness's `--sizes` | 32.47 M | 98.4 | 74.2 M | 539 K |

- **Paid:** the vector passes for the records against a token at a time (−12%, and the sweep then is the larger
  half); the sweep on operators only with short rules (−4%).
- **Did not pay:** one loop over a body's operators in place of a loop an expression (v3). The members' chains typed
  with no dispatch (32,041 operators of 142,314 leave the dispatching loop; v4). The facts loaded in one loop over
  the body in place of a loop an expression (5.1 ticks a taken token against 4.9 before by the profile, for a
  simpler walk). An expression refused unread in place of parsed (the reference parser's share 5.4% to 4.3%).
  Pointers hoisted and stores merged (v5). Each removed work that a profile showed, and the total stayed within the
  1.5% a build moves by itself: with the front end the limit, a loop's mispredicted exit or dispatch sets its cost,
  not its instructions.
- **Not built: the sweep in rounds** (the design's "a record waiting only for the operands its rule reads"). An
  operator's level is one more than its operands' highest; a level's operators of one class are independent, so a
  round is a loop a class a level. Counted on the records (`results/sweep-rules-and-levels.txt`, after the members'
  chains): 113,316 operators a round in 28,757 groups of one level and class, 3.9 operators a group; 56% of them at
  level 1, 80% by level 2. The 17 bodies of 512 operators or more have 28 a group, the 1,385 bodies under 16 have
  1.5. So a round has no 16 records to put in a register in most bodies, and what it would save is the dispatch's
  mispredictions on three quarters of the operators: about 2 M cycles of 32 M, by an estimate of 20 to 25 cycles a
  misprediction, for a sort of the records by level. It would not reach the gate.

## What stays scalar, and why

- **The sweep's rules:** by the count above (3.9 operators a level and class in a body), and because 8.8% of the
  operators need a rule that reads values. The members' chains were the one class with enough records and a rule
  that is a lookup; their loop without dispatch changed nothing measurable.
- **The names' facts:** a 16-byte load an identifier from a 278 KB table, 5.1 ticks a taken token. A gather of
  table slots was measured for buster#3583 and cost more than the loads; not measured again here.
- **The records' stores:** a record's place is a prefix sum, but each record is its own 32-byte store at that place.
- **The statements' walk:** a statement's kind decides where the next begins; its searches (a `;` at the
  statement's depth, a bracket's match) are compares of 64 tokens.
- **A type name** (a cast's, `sizeof`'s) is read a token at a time by the reference path's reader.

## What a second attempt would have to show

The gate is not met, so what step 2b needs is not written. For the allocation to stand, a body machine would need
the sweep at a quarter of its cost here and the records and facts at a third, which means rules that are tables
(the checks that read values moved to a refusal bit at the leaf, at whatever share of expressions that costs) and
record construction that is not a loop iteration a record. Neither is shown by anything in this record. What is
shown: the tokens-to-postfix part of the design works as designed (keys, ends by compares, places by prefix sums:
exact on 395,000 records; 30 cycles a taken token for the index, the roles, the ends and the records, 37 with the
names' facts), and typing those records with the generator's checks costs as much again, where the generator's own
reading, parse and names included, is 53.

## Files

| | |
| --- | --- |
| `patches/c_direct-recording.diff` | the instrumentation, on main `96d30523` (`-DBUSTER_DIRECT_DUMP`; `-DBUSTER_DIRECT_NOCODE` is the redesign's record's) |
| `prototype/` | `rec.h` the recording's loader; `ftype.h` the generator's 32-bit types; `body.h` the records and tables; `twin.h` and `sweep.h` the reference path; `vec.h` and `sweep_fast.h` the vector passes; `check.h` and `machine.c` the check and the timing; `mk.sh` |
| `scripts/` | `mk2.sh`, `run2.sh`, `direct_main.c`, `features.txt`: the harness around `c_direct.c` and its run on `sqlite3.c`; `musl-dumps.sh`: musl's recordings; `bp-run.sh`, `bp-prof.sh`, `bp-final.sh`, `bp-builds.sh`, `bp-missing.sh`: the 9700X's runs; `filter-results.sh` |
| `census/` | the recording's counts (`rec.py` reads `gen.bin`) |
| `results/` | the checks, the timings, the counters, the profiles by function, the censuses |
