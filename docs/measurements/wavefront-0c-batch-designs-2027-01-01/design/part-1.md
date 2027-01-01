# Part 1: function bodies by reduction rounds and column kernels

**Result, 1 January 2027: NO-GO.** The chain passed its experiment ([RESULT-1.md](RESULT-1.md)); operators that leave cost 303 and 246 cycles instead of about 70 and ended the design ([RESULT-2.md](RESULT-2.md)). The text below is the plan as it was.

Saves **5.6 M cycles on `sqlite3.c`** (12%) and **7.4 M on `raddbg_main.c`** (4%), predicted. The instructions, the mispredictions and the micro-ops it produces are counted with a program that exists
([`count/`](count)); cycles on the 9700X are not. Marks as in [`whole.md`](whole.md): **(M)** measured there, **(C)** counted on Zen 4, **(A)** assumed.

## 1. The mechanism

1. A chunk of up to 6,144 body tokens becomes a stream of one class byte and one 16-bit index a token, in which operands are values already.
2. A round finds every operator with finished operands from its neighbours alone (the class two places before and behind decides who binds tighter), lists it and compresses the consumed tokens out; about 15 rounds empty the chunk.
3. A count over the token at which each operator ends gives its place in today's order, and the number of waiting left operands gives its register.
4. The list is split by kind, and one kernel a kind computes 16 operators at a time into rows of four micro-ops, which are then pressed together.
5. What a kernel doesn't know goes, one operator at a time, to the function that lowers it today.

**What it removes, not moves.** Today's walk asks at each token: is this an operand, which operator follows, does it bind tighter, which form do its operands have, which path lowers it? These are 250,500 of the
312,000 mispredictions in `sqlite3.c`'s bodies and 30.3 of 43.7 M instructions **(C)**. None of these questions becomes a question somewhere else: precedence is a byte comparison, the kind of operator is a
compress mask, the form is a table index. What is left to predict is how often each loop runs: 15 rounds, and 11 kinds a round.

Instructions hardly fall: 55.8 a body token in today's walk, 48.9 in what replaces it. They become vector instructions, which cost more each. The gain is the mispredictions alone.

## 2. Data and hot loops

Sizes and lifetimes are in [`whole.md`](whole.md), section 2. The round, the places and a kernel are there in section 3. The rest:

**Marks** (`count/marks.h`). What a declaration drops (its type, stars and array sizes) and where it separates, the same for lists in braces, labels and `case`. A region is one addition: with `at` the first tokens of declarations, the carry runs from each to its semicolon, over as many vectors as it takes.

```c
ar = _addcarry_u64(ar, ~semi, at, &s);      reg  = ~semi & ~s;             // a declaration, from its type to its semicolon
sepd = comma & reg & base & ~in_list;       prun = reg & ~(assign | sepd);  // base: at the declaration's own depth of parentheses
ap = _addcarry_u64(ap, prun, start, &s);    part = prun & ~s;              // a declarator, up to its `=`
drop = part & ~(identifier & part & ~type & before_end);                   // all of it but the name
```

Lists have a loop of their own that matches braces and drops designators; one in `raddbg_main.c` has about 350 tokens, and lists like it hold 19% of its body tokens. A statement with a rare token goes through a plain walk: 126 on `sqlite3.c`, 423 on `raddbg_main.c`.
Compared with a plain walk over everything, all marks are the same on `sqlite3.c` but 47, which change nothing, and in all five programs as many statements have today's micro-ops as with the plain walk's marks **(C)**.

**Stream** (`count/stream4.h`, 2.2 KB). Three additions with carry find the tokens of a cast, of `sizeof (type)` and of a declaration's type: a run of type tokens and stars that starts behind `(` carries into its `)`.

```c
u64 type = type_keyword | typedef_name | after_struct, run = type | star, start = type & ~(run << 1 | c);
carry = addcarry_u64(carry, run, start & (lparen << 1 | c), &t);  u64 cast = t & ~run & rparen;   // the ) of every cast among 64 tokens
zmm cls = permutex2var_epi8(CLASS, kind, CLASS + 64);                                              // binary or prefix by what stands before
cls = mask_mov_epi8(cls, may_be_prefix & ~after_value | cast | postfix, permutex2var_epi8(CLASS2, kind, CLASS2 + 64));
u64 keep = ~(type_inside | member_name | open_of_cast | doubled_separator);
storeu(C + o, maskz_compress_epi8(keep, cls)); storeu(I + o, maskz_compress_epi16(keep, index_or_value_number)); ...
```

**Names and scopes** (`count/ctl.h`, 2.4 KB) are in `whole.md`, section 3. A function's locals are bound in the name table once, when the function starts, so the loop over the values has no stop in it. Of a name that is declared twice the last
declaration is bound, and a check of 32 uses a turn sends a use outside that block one declaration back. Stopping the loop at each such name instead costs about the same, but then nothing has put the slots in.

**Calls** (`count/vpass.h`, 9.2 KB unrolled). Today's order of arguments depends on how many of them have to be computed. 64 arguments of about 26 calls at once; `S` marks the first argument of each call, `E` the last, `x` those to compute:

```c
u64 xp = x | E, first = xp & ~(xp - S) & x;            // subtracting 1 at each call's start borrows up to its lowest set bit and never past E
u64 x2 = x & ~first, xq = x2 | E, below = ~xq & (xq - S);                                   // the places before the second one
u64 many = (((x2 & ~E) + ~E) | x2) & E;                // the sum carries into E when a call has a second one
u64 M = (many << 1) - pdep(pext(many, E), S);          // every place of those calls: each computed argument waits in the frame and is loaded at the end
zmm call = add(popcnt_epi8(and(shuffle(S), BELOW)), before), place = sub(iota, permutexvar(call, maskz_compress(S, iota)));   // argument number
```

**Split** (4.0 KB unrolled): a handle becomes a record of 16 bytes and goes to its kind's list with one store; the code is in `whole.md`, section 3. Behind each list stand 16 empty records, because a kernel always reads 16. **Press** (0.5 KB): `compress_epi64(test(row))` for two rows a turn.

**Kernels** (27.5 KB): binary, assignment, member, prefix and cast, index, argument, call, condition and return, leaf, `++`/`--`, compound assignment. Each round runs the kernels that have work; arguments run as one batch behind all rounds, because nothing reads what they leave. All of a
chunk's code is 54 KB and runs once from front to back.

**An operator that leaves** keeps its row and its planned register. Its kernel sets a bit; after the kernel, a loop over the set bits calls today's function with the operands' values and writes the result's value. So its users in
later rounds see nothing unusual. More than four micro-ops go to a side buffer whose place the row holds **(A, not built)**.

### The rules that give today's micro-ops

All of them were read from `lower.c` and `lower_walk_expr.c` at `9d4cb47a9` and checked with the comparison. They are what the kernels and passes implement:

1. An operator's register is the number of left operands that wait in its context: r8, r9, r10, rsi, rdi, rdx, rcx, rax. Each call's arguments and each index are a context of their own.
2. The last operator of a context writes the register in which the result is needed: rax for a statement, an index or a return, the parameter's register for the first computed argument. Parentheses around a whole context change nothing, except behind a prefix operator.
3. Arguments of one token (a local, a constant, a string) are loaded behind all computed ones. One computed argument goes straight to its register. From the second on, each computed one goes through rax into a frame slot, and all are loaded at the end.
4. A call's result stays in rax if nothing waits there, otherwise it moves to its register; `char` and `short` are extended first.
5. An index goes to r11 and is extended there; strides of 1, 2, 4, 8 use `lea`, others `shl` or `imul`. A constant index only changes the displacement.
6. A comparison in front of a condition stays in the flags. `&&` and `||` put their jump at the operator.
7. A constant takes the size of its place; an `int` that goes to 64 bits is extended in place; `char` and `short` in registers are narrowed.

**Check (C).** Operation, size, registers and immediates have to be equal; symbol numbers, labels and frame slots are not compared. Statements that are an expression, an `if`, a `while` or a `return`:

| | `sqlite3.c` | `lnk.c` | `raddbg_main.c` |
| --- | ---: | ---: | ---: |
| such statements, share of body tokens | 43,758, 79% | 20,726, 59% | 44,330, 62% |
| of them without an operator that leaves | 36,603 | 11,671 | 23,364 |
| of those, with the same micro-ops | **99.3%** | **95.9%** | **91.6%** |

Known reasons for the rest: thread-local variables, which have to leave and don't yet (most of `raddbg_main.c`); `x = y;`, for which today has a shortcut; a few values that the recording lacks. A plain recursive parser found the same
operators with the same operands in the same order: on `sqlite3.c` all of 208,531 but 6, on `lnk.c` 66 and on `raddbg_main.c` 131 differ, by block-scope type names that the recording doesn't mark and calls with more than 30 arguments.
Two programs that I hadn't seen while writing the kernels: `shell.c` has 41.8 instructions and 19.4 cycles a body token here and the same micro-ops in 98.9%, `radbin_main.c` 38.5, 18.5 and 92.5% **(C)**.

## 3. Instructions and mispredictions a body token

| stage | `sqlite3.c` before | after | `raddbg_main.c` before | after |
| --- | ---: | ---: | ---: | ---: |
| today's walk over expressions and statements | 55.8 / 0.462 (C) | – | 58.1 / 0.266 (C) | – |
| names: one value an operand; scopes and slots of locals | in the walk | 3.0 / 0.011 (C) | in the walk | 3.4 / 0.005 (C) |
| marks of declarations, labels and lists | in the walk | 6.8 / 0.011 (C) | in the walk | 8.2 / 0.017 (C) |
| stream and leaves | – | 7.1 / 0.001 (C) | – | 6.9 / 0.001 (C) |
| rounds | – | 6.8 / 0.002 (C) | – | 8.1 / 0.002 (C) |
| calls | – | 2.9 / 0.006 (C) | – | 2.6 / 0.005 (C) |
| places and registers, split | – | 11.6 / 0.004 (C) | – | 11.2 / 0.004 (C) |
| kernels and press | – | 12.0 / 0.014 (C) | – | 11.7 / 0.012 (C) |
| jumps and labels, by a stack as today | in the walk | 4.3 / 0.058 (C) | in the walk | 2.9 / 0.025 (C) |
| their micro-ops between the rows | – | 1.2 / 0.000 (A) | – | 0.8 / 0.000 (A) |
| functions for single operators | 12.6 / 0.060 (C) | 6.7 / 0.038 (A) | 29.2 / 0.089 (C) | 26.3 / 0.097 (A) |
| local declarations, starts and ends of functions, unchanged | 12.2 / 0.053 (C) | 10.9 / 0.045 (A) | 16.7 / 0.045 (C) | 15.4 / 0.040 (A) |
| **sum** | **80.6 / 0.575** | **73.3 / 0.188** | **104.0 / 0.399** | **97.5 / 0.208** |

Before and after are counts on Zen 4. The sum for `sqlite3.c` times 542,731 tokens is 43.7 M instructions and 312 K mispredictions before, 39.8 M and 102 K after.

## 4. Predicted cycles

On the 9700X a program needs 0.989 of the instructions and 0.94 of the mispredictions counted here. Prices: scalar code 0.19 cycles an instruction (fitted in the record), a misprediction in a body 37 **(M)** `replay/RESULTS.md`,
and for the new passes 0.58 of their cycles here without mispredictions, 14 each here. Two estimates agree on that ratio: today's own AVX-512 functions, and the limits of each loop on both CPUs with the waits of those functions ([whole, section 4](whole.md#4-the-budget)). The chain needs 20.1 and
20.6 cycles a body token here, medians of five runs, so 12.4 and 12.6 there; the marks need 2.4 and 3.0 here, 1.7 and 2.2 there. At the very least, if nothing ever waited, Zen 5 would need 6.4 for the chain without the marks **(C)** [`count/limits/`](count/limits).

| M cycles | `sqlite3.c` | `raddbg_main.c` |
| --- | ---: | ---: |
| mispredictions: 293 to 96 K, 542 to 283 K, at 37 | −7.3 | −9.6 |
| work: 43.3 M scalar instructions to 26.5 M in the marks and the chain, by their cycles, and 12.4 M scalar; 148.5 M to 72.2 M and 64.5 M | +1.5 | +4.9 |
| waits: what stays scalar keeps its share | −0.7 | −4.9 |
| the passes' 54 KB from L2 once a chunk, 89 and 240 chunks, 8 cycles a line **(A)** | +0.6 | +1.7 |
| which names are types, and the type of each cast: from the recording, not built **(A)** | +0.2 | +0.5 |
| **sum** | **−5.6** | **−7.4** |

With a ratio of 0.50 the savings are 6.6 and 10.2 M, with 0.64 they are 4.9 and 5.3 M. At Zen 4's own price 0.5 M is left on `sqlite3.c`, and `raddbg_main.c` loses 7.1 M; there the part pays up to a ratio of 0.79. That one number decides, and it can be measured without touching the compiler.

**What changed the chain's price (C).** Two passes used many more cycles than their instructions suggested, because a compress is one instruction and several operations. Splitting by kind compressed up to eight columns for each of 12 kinds: 4.1 cycles a body token here. Moving whole
records takes 1.7. The rounds compressed four columns for ten handles a window; compressing the places once and looking the columns up saves another 0.7 to 1.0. Together that is 12% of the chain's cycles on all three programs, with every micro-op unchanged.
Three things didn't help: letting operators that nobody reads wait for the chunk's end (the lists that remain are then as thin as before), chunks of 4,096 and of 8,000 tokens.

**If this part fails,** the whole still reaches 46.2 M on `sqlite3.c` and 185.7 M on `raddbg_main.c`: part 3 falls with it, part 2 and the kernel's row don't.

## 5. C17 cases that break it

| case | detection | cost |
| --- | --- | --- |
| a form that a kernel doesn't know: structures by value, bit-fields, floating point, `/ %`, `_Atomic`, `__int128`, mixed widths, indirect calls | the kernel tests type words against a mask of known forms; the result is one bit an operator | 0.033 (`sqlite3.c`), 0.093 (`lnk.c`), 0.091 (`raddbg_main.c`) operators a body token leave **(C)**; 200 to 290 instructions and 1.1 mispredictions each **(A)** |
| a call while an operand waits in a register | the prefix sum of waiting operands at the call | 346 on `sqlite3.c`; today's push and pop, by the fallback |
| more than eight waiting operands | 4 bits of count, tested once a chunk | none seen; today's walk |
| `?:` and comma as values, statement expressions, `_Generic`, `asm`, builtins with types | `?:` is listed by the rounds and leaves; the others stay in the stream | 1,246 `?:` on `sqlite3.c`; 0.06% of its tokens are left over |
| a name that is a type only in its block | the names pass runs before the stream and knows the scope | in its instructions |
| a name declared twice in a function | the use lies outside the block of the last declaration, then of the one before: 32 uses a turn | 2,358 of 53,273 uses on `sqlite3.c`, 25,348 of 106,172 on `raddbg_main.c`; counted; all find the declaration that today's compiler gives them **(C)** |
| a declaration behind a use in the same block (`x = 1; { int x; … }`, or `x` meaning an outer name first) | the declaration's range starts at its own token, not at the brace | none |
| order of side effects, `volatile` | rows stand in today's order | none |
| errors | a value without a type (0) always leaves | today's walk for the function, with today's messages |

## 6. The cheapest experiment

It needs no new code. Build [`count/`](count) on the 9700X, bring the recordings of the three programs, and run each once in a fresh process:

```sh
taskset -c 5 ./pipe4 sqlite3 6144 first
```

The line "WITH THE MARKS" gives instructions, mispredictions and **cycles a body token** from the marks to the pressed micro-ops, over 89 chunks that the process has never seen. Predicted: 47.2 instructions, 0.04 mispredictions, 15.2 cycles with the code's way from L2. Here the first pass needs 22.2 to 24.4 in five runs, a repeated one 22.4.

**Kill: more than 20 cycles a body token on `sqlite3.c`, marks included.** That would take nearly half of the saving. Between 17 and 20, look first at the pass that misses its price (the program prints each) before building more.

The second experiment, before the compiler changes: let today's functions lower the operators that leave, from the same program, and compare whole functions. It tests the assumption of 200 instructions an operator.

RESULT: {"title": "Function bodies by reduction rounds and 16-wide column kernels", "sqlite3_mcycles": -5.6, "raddbg_mcycles": -7.4, "confidence": 0.35, "kill": "count/pipe4 first on the 9700X: more than 20 cycles a body token from the marks to the pressed micro-ops on sqlite3.c"}
