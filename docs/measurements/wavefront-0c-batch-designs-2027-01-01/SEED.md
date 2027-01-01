# A first design for the whole compiler, to be beaten

Written on 1 January 2027 from the records, a census of `sqlite3.c` and a look at the hot source. Nothing of it is built. It is one more answer for
`prompts/combine.md`, and the batch's designs don't get to see it, so that they don't follow it.

**The idea: prove once, then run short code.** C's rare cases are asked about at every token today, in branches that are predicted well but cost instructions,
registers and room in the instruction cache. Most functions have none of them. So ask once for a function, with vectors, and let the plain ones run through a
walk that can't express the rest. The fused walk stays: every split of it into passes that was built lost.

## Budget, `sqlite3.c`, M cycles

Today is the profile of 30 December by kind of work at 5.46 GHz. All savings are assumed unless a source is named.

| Part | today | here | what changes |
| --- | ---: | ---: | --- |
| Function bodies | 16.8 | 12.0 | 1 (2.6), 2 and 3 together (2.2) |
| Preprocessor | 10.0 | 8.6 | 4 |
| Lexer and names | 7.9 | 7.2 | 5 |
| Declarations | 4.5 | 4.0 | 1, for runs of them |
| Kernel | 3.3 | 2.6 | 6 |
| Code, object and the rest | 4.6 | 4.3 | follows from 1: fewer fields to keep |
| **Sum** | **47.1** | **38.7** | **1.34 GB/s, from 1.10** |

**It doesn't reach 2 GB/s,** and I have no mechanism that does. My probability that the 9700X shows half of this saving is about one in four.

## The parts

1. **Two walks: a plain one and today's** (2.6 M). The scan that finds `&name` in a body (`wf_scan_addr_taken`) reads every name of it already. It also ORs what the
   names' bindings and the token kinds say: volatile, atomic, register, bit-field structures, floats, vectors, `long double`, variable length, statement
   expressions. A function with none of them takes the plain walk: `place_mark`, the register and atomic tests, the checks of a store and the cases behind them
   aren't compiled into it. From 95 to about 75 instructions a body token.
   *Against it:* two walks in the instruction cache if kinds of functions alternate; members' types aren't known from the names, so a struct has to carry the
   OR of its members. RAD should gain more, with 138 instructions a token.
   *Kill:* delete the checks from a copy of today's walk, keep the functions whose code stays the same, and time it. Under 1.2 M on `sqlite3.c`, stop.
2. **What an operand becomes, chosen by one load** (1.5 M). Binary operators already read their forms from a table. Conversions, loads and widening, arguments
   and the slower postfix forms still branch. Of 293 K mispredictions in bodies about 154 K are of that kind, not C's syntax (record of 21 December). A third of
   them gone at 37 cycles, less the instructions of the tables.
   *Against it:* nine local tries in December were level or slower, since a removed branch had also told the predictor what comes next.
   *Kill:* one of them, arguments, in the engine. If total mispredictions don't fall by 10 K, stop.
3. **A call as a plan kept with its prototype** (1.1 M). Direct calls and their arguments take about 5% of the compile in six functions. The prototype's first use
   writes the registers, widths and conversions once; a call whose arguments are names, constants or members runs it.
   *Against it:* #5689 found no gain in facts kept at call sites, and 2 and 3 count partly the same misses. Together I count 2.2 M, not 2.6.
   *Kill:* the six functions' cycles with every argument a constant, as a bound.
4. **One scan for lines that matter** (1.4 M). Directive lines, skipped groups, `#if` and newlines take about 7% in five functions, each with its own search through the
   same text. One mask of line starts with `#`, made by the lexer's own pass over the 64 bytes, would serve all.
   *Against it:* two designs that decoded a whole directive line at once were slower, so this one may only find lines, not read them.
   *Kill:* drop all but the lexer's search in a copy of the file whose skipped groups are blank. Under 0.7 M, stop.
5. **Names again** (0.7 M): the last few names of a function are asked first, by vectors, before the hashed table. Small, and the last to try.
6. **Pages** (0.7 M): the object's pages reuse those of the finished tile and raw tokens. Partly done since #6997.

## What I had and dropped

- **Each name's meaning beside its token.** It is there: a local's binding is its ready value, one load away. Nothing is left to win.
- **Replacing one-token macros while interning.** Done already: 13,510 of `sqlite3.c`'s 28,243 macro stops are replaced in place.
- **Leaving out `((void)0)`.** 9% of the body tokens are what `assert` leaves (48,861 of 549,313). With an empty `assert` the lowering read 2% less on a cloud Xeon, but a
  second copy of the same file differed as much in all. At most 1%, and not shown.
