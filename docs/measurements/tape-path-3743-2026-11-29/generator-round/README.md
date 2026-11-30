# The tape path's generator rebuilt around tables: its readings (buster#3743)

The owner asked for the tape path's generator rebuilt around tables, after
[the second round](../second-round/README.md) had put its hot code's size down as what bounds it. This is what two
changes took out, what an instruction and a misprediction turned out to be worth, where the mispredictions are by
the branch, and two attempts to have them predicted that made the compile slower. `docs/tape-path.md` in buster has
the design and what these readings mean ("The generator's round"). The protocol on the 9700X is the earlier
records': `benchpress`, every run under the lock by itself (`../second-round/scripts/lock.sh`), pinned to CPU 2, the
harness `tape_main.c` of `../fused/scripts` built by `mk.sh NAME`, the lock's waiting lines removed from the logs.

A build's name is a state of the path's sources:

| build | sources |
| --- | --- |
| g0 | main `acb962e33` (#3747 merged) |
| g1 | `592844352`: a local's load is its class's row; a free register by bit scans; the emitter steps past its optional bytes |
| g2 | `4d6d00b3e`: a plain store's instructions; every token pair's case by vectors at a refill |
| g3 | g2 with `scripts/seed.patch`: the statement's shape hashed into the branch history (the patch's comment is shorter than the built one's; the code is the same) |
| g2nj | g2 built with `-fno-jump-tables` |
| g4 | g2 with the statement-shape tier, its lookup's last select a jump |
| g5 | g2 with `scripts/shapes.patch`: the same tier, the lookup without a jump |

## The oracle and the counts (not the 9700X)

- `scripts/objs.sh BIN OUT` compiles a corpus by a harness, each unit for PIC and without: the repository's
  `tests/**/*.c` (4,918 files, of which the path takes 1,041), c-testsuite's 220 (212), 22 of the path's own (6;
  the rest are the front's cases, which have no `main` to keep), and `sqlite3.c` and `shell.c` with the 9700X job's
  options (the first); a line a unit and mode with the harness's status and the object's hash. `scripts/same.sh`
  builds the working tree and compares with the first generator's 10,324 lines: 2,518 objects of 1,260 units.
  Every state above gives the same lines. `scripts/gcheck.sh` adds `test-tape` built for CI's `vector` target and the static
  analyzer's command.
- `scripts/ginstr.sh TAG` counts the generator's instructions on `sqlite3.c`'s token stream under callgrind
  (`scripts/gen_main_cg.c`: the generator's own harness of `../generator`, built for haswell, with the path's
  AVX-512 intrinsics by bytes, since valgrind has none; the 64-token pair classing is counted by its emulation's
  call site only, and costs some 0.2 M in the real build). `results/ginstr.log` has a line a step: 72.312 M at main,
  70.505 M with the loads' rows, 69.968 M and 69.825 M with the immediate forms inlined and put back as they were
  (a table of their sizes had made `x++` and `if (x == 5)` cost more: the function left its callers and lost what
  the compiler folds for each constant operation), 68.429 M with the emitter's three stores (g1), 68.144 M with the
  plain store, 66.617 M with the pairs (g2).
- `scripts/shapes.sh TAG` counts one statement of each of 24 shapes (`scripts/mkshapes.py` writes them: 2,000 copies
  in a function, less the empty function); `results/shapes.log` has a line a step. `scripts/trace.sh SHAPE` gives one
  statement's instructions by source line.
- `results/lines-4d6d00b3e.txt`: the generator's instructions by source line over the whole stream, the 80 largest.
- `results/operand-shapes.txt`: how often each helper is called and with what (a throwaway counting build at main:
  an operand's kind and its type's class for `tape_cc_to_reg`, `tape_cc_load_into`, `tape_cc_store`,
  `tape_cc_binary`, a call's argument count, a member's base, a reduction's operator).
- `results/census.txt` (`scripts/dump_main.c`, `scripts/census.py`): the stream's 568,641 tokens inside function
  bodies as 77,407 pieces to a `;`, `{` or `}` outside parentheses, by the kinds they are made of: 10,894 shapes;
  the 16 commonest are 45.7% of the pieces and 23.5% of the tokens, 64 are 63.8% and 36.4%, 256 are 74.0% and
  48.1%, 4,096 are 90.4% and 81.3%. The 40 commonest by tokens follow.

## The harness on the 9700X

`results/stat-g2.log` (g0, g1, g2 in turn, twice: 30 whole processes each, then 31 compiles in a process):

| build | user cycles | instructions | mispredicted | a whole process | 31 in a process, a compile |
| --- | ---: | ---: | ---: | ---: | ---: |
| g0 | 65.50 to 65.65 M | 166.38 M | 787 to 788 K | 12.82 ms (and 13.28 +- 3.5%) | 12.47 ms |
| g1 | 64.65 to 64.73 M | 162.29 M | 776 to 777 K | 12.66 to 12.67 ms | 12.30 ms |
| g2 | 64.17 to 64.25 M | 160.97 M | 770 K | 12.58 to 12.60 ms | 12.21 to 12.23 ms |

5.41 M instructions and 17.7 K mispredictions fewer, 1.4 M cycles fewer: 0.26 cycles an instruction with a
misprediction at 18 cycles (0.2 and 18 fit as well; the two can't be told apart from three points).

**That split is superseded.** [The columns record](../../tape-columns-3743-2026-11-29/README.md) compiled the same
statements in several orders with the unchanged generator, so that only the mispredictions moved: a misprediction
of the generator is worth 46 to 52 cycles and an instruction about 0.17. Those two add up to the generator's whole
(68.7 M instructions and 420 K mispredictions for 31.5 to 32 M cycles), which 0.26 and 18 do not (25 M). The
readings below that count mispredictions are unchanged; where this page or the document turns them into cycles,
use the later price.

`results/stat-g3.log` (g2, g3) and `results/stat-g2nj.log` (g2, g2nj):

| build | user cycles | instructions | mispredicted |
| --- | ---: | ---: | ---: |
| g2 | 64.28 to 64.54 M | 160.97 M | 769 to 770 K |
| g3, the statement's shape in the history | 68.17 to 68.22 M | 162.87 M | 816 K |
| g2nj, compare trees | 65.22 to 65.29 M | 163.08 M | 815 K |

## The mispredicted branches, by the branch

`scripts/misses2.sh NAME`: `perf record -e branch-misses:u -c 1009 -j any,u` over 300 compiles, then the branch
records that carry the mispredicted flag by the function and the source line they jump from. The shares are of all
branch records; the flagged ones sum to 10.7% at g2, so a line's share of the mispredictions is its figure over that.
`results/misses2-g2.log`: the generator's functions have 67.2% of the flagged records and the front's 31.3%.

| the branch | of records | of mispredictions |
| --- | ---: | ---: |
| `c_tape_expr.c:2608`, the operand state's `switch (pairs[pos])` | 1.76% | 16.4% |
| `c_tape_cc.c:1957`, the statement's `switch (kind)` | 1.13% | 10.5% |
| `c_tape_expr.c:2785`, the operator state's `switch (k0)` | 0.59% | 5.5% |
| `c_tape_front.c:2258` and `:2264`, the lexer's names (one over 16 bytes; one not in its first slot) | 0.65% | 6.1% |
| `c_tape_values.c:444`, `tape_cc_load_into`'s test of a local | 0.32% | 3.0% |
| `c_tape_expr.c:1414`, the reduction's `switch (op.kind)` | 0.27% | 2.5% |
| `c_tape_types.c:441`, the member table's compare | 0.20% | 1.9% |
| `c_tape_cc.c:1439`, the statement end's `switch (control->kind)` | 0.19% | 1.8% |

`results/misses2-g3.log`, with the seed: the seed's jump (`c_tape_cc.c:1909`) 1.50%, the statement's switch 0.91%,
the operand's 1.54%, the operator's 0.56%; the flagged records sum to 11.3%.

## A statement-shape tier: built, measured, not landed

The owner's go-ahead for "one jump a statement on its whole shape" was taken as far as a measurement.
`scripts/shapes.patch` (against `4d6d00b3e`) is the tier: `tape_cc_stmts_of` looks every piece of a window up at
each refill (the positions of `;`, `{` and `}` by a compare and a `vpcompressd`; a piece's kinds, with the compound
assignments as one class and `++`/`--` as one, as a 16-byte key; a CRC; a two-way bucket; the shape written beside
the piece's first token through a masked store), and the statement loop jumps on that byte, a shape or a kind. A
shape's code pushes the operands and calls what the expression loop would have called (`tape_cc_member`,
`tape_cc_assign`, `tape_cc_incdec`), without the loop's jumps; it leaves a statement to the general way where a name
isn't one the loop pushes whole. 25 shapes: assignments of simple operands (`i = n ;`, `i -> i = i ;`,
`i = i -> i . i ;`, `* i = n ;`, the compound ones) and `i ++ ;`. By the census they take 7,337 of the stream's
79,621 pieces. The 2,518 objects stay the same bytes.

`results/stat-g4.log`, `results/stat-g5.log` (each against g2 in the same hold), `results/misses2-g5.log`:

| build | user cycles | instructions | mispredicted |
| --- | ---: | ---: | ---: |
| g2 | 64.18 to 64.24 M, and 64.57 to 64.77 M in g5's hold | 160.97 M | 769.7 to 770.5 K |
| g4, the lookup's select a jump | 65.82 to 65.87 M | 165.10 M | 779.0 to 779.3 K |
| g5, the lookup without a jump | 66.15 M | 166.20 M | 770.4 to 771.1 K |

- **The mispredictions did not move.** With 7,337 statements taking one jump where they took four or five, g5 has
  g2's count. By the branch: the operand switch from 16.4% of the mispredictions to 14.9%, the statement's jump
  (now on a shape or a kind) from 10.5% to 10.9%, the rest as they were. The jumps inside the commonest statements
  were already predicted; what is mispredicted is in the statements a table of shapes does not hold.
- **The lookup costs more than the shapes save.** 5.23 M instructions more: the piece loop is 42 instructions a
  piece over the stream's 90,796 pieces, the ends' loop 38 a block of 64 tokens, and the statement loop's turn grew.
  The shapes' code saves about 100 instructions a statement it takes (`results/shapes.log`, the lines `shapes-f1`
  and `shapes-f1b`: `x = 5;` 415 to 313 without the tier's own lines, 332 with its handler's). g4's 9 K more
  mispredictions were the lookup's own jump on "is this piece in the table", one piece in ten.
- **What it would take to pay.** The 7,337 statements cost about 4 M instructions in all at g2, 1 M cycles: less
  than the lookup's 1.5 M even if they compiled for nothing. With every family the census suggests (returns,
  conditions, calls, declarations: some 24 K statements, 14 M instructions) and code that emits each directly, the
  saving is at best about 2 M cycles against a lookup of 0.75 to 1.5 M.

## Selects for the tests that follow no pattern: built, measured, not landed

After [the columns record](../../tape-columns-3743-2026-11-29/README.md) priced a misprediction at 46 to 52 cycles,
the conditional branches `results/misses2-g2.log` names looked like 4 M cycles. Each was made a select or an unrolled
masked step, with the oracle's 2,518 objects unchanged (`scripts/same.sh`) and the front's gates passing for the two
changes in `c_tape_front.c`. A build is a patch against main `34903942f` (h0; its tape sources are `4d6d00b3e`'s):

| build | patch | what |
| --- | --- | --- |
| h1 | `scripts/selects-h1.patch` | `tape_cc_load_into`: the instruction with a memory operand and the constant's move both made and one kept by masks; the member table's lookup compares two slots and picks without a jump; a scope's undo is four masked steps and a loop for more |
| h2 | `scripts/selects-h2.patch` | h1 with the load's forms from a table of plans and its rest out of line, and the member table's rehash by a compress |
| h3 | `scripts/selects-h3.patch` | the lean forms (one line for a local and a register's operand in the load; two undo steps; the two-slot lookup; the rehash by a compress) and, in the lexer, the long name's tail compared for every name |
| h4 | `scripts/selects-h4.patch` | the lean forms without the long names', and the token copy 64 tokens a step |

A mask is put out of the compiler's sight by an empty `asm` with the value as an in-out register operand: without
that clang turned `a ^ ((a ^ b) & mask)`, `x & -cond` and groups of `cond ? a : b` back into jumps wherever an arm
had a load or a few instructions it could sink.

`results/selects/misses2-h1.log`: at h1 the load's test has 0.6% of the mispredictions (3.0% at h0), and the
member's compare and the scope's loop are off the list; the rehash (`c_tape_types.c:419`, `:422`) is still 2.3%.

**One placement** (`stat-h1.log`, `stat-h2.log`, each against h0 in the same hold):

| build | user cycles | instructions | mispredicted |
| --- | ---: | ---: | ---: |
| h0 | 64.22 to 64.33 M | 160.97 M | 769.7 to 770.1 K |
| h1 | 64.16 to 64.23 M | 166.00 M | 749.7 to 749.8 K |
| h2 | 64.54 to 64.58 M | 165.19 M | 747.1 K |

**Eight placements** (`scripts/sweep.sh`, `padstat.sh`: `tape_main.c` built with `-DPLACEMENT_PAD=` 0, 528, ... 3,696
bytes of nops ahead of all the code; a hold for each build and each placement's timing; 20 whole processes a
reading, two readings a build and placement; `sweep-a.log`, `sweep-b.log`, `sweep-c.log` are the summaries and
`sweep-*-pN.log` the readings):

| sweep | build | user cycles, mean (least to most) | instructions | mispredicted |
| --- | --- | ---: | ---: | ---: |
| a | h0 | 64.377 M (64.038 to 64.661) | 160.973 M | 771.5 K |
| a | h1 | 64.489 M (64.303 to 65.099) | 165.999 M | 750.9 K |
| a | h2 | 64.419 M (64.140 to 64.840) | 165.186 M | 747.6 K |
| b | h0 | 64.439 M (64.076 to 65.101) | 160.973 M | 771.6 K |
| b | h3 | 66.124 M (65.855 to 66.410) | 168.300 M | 746.0 K |
| c | h0 | 64.425 M (64.204 to 64.967) | 160.973 M | 771.6 K |
| c | h4 | 64.417 M (64.087 to 65.019) | 163.013 M | 750.1 K |

- **20 to 24 K mispredictions fewer and the same cycles.** h4 has 21.5 K fewer for 2.04 M instructions more and
  reads 0.008 M under h0; h1 and h2, with 4 to 5 M instructions more, read 0.04 to 0.11 M over it. Fitted to
  those three, an added instruction is under 0.1 cycles and a misprediction taken out of these tests under 10:
  nothing like the 0.17 and 46 to 52 of the columns record's order experiment. These tests resolve at once from
  registers, and the selects' instructions run beside the rest.
- **The lexer's long names.** h3's 5.3 M instructions over h4's are the tail compare for every name: 19
  instructions for each of the 284,270 names the name loop of `front_lex_text` looks up a `sqlite3.c` (the front's
  own counter, `count names` of a `-DBUSTER_FRONT_CENSUS` build; this line first said "about a million names", an
  inference from the instructions that the counter does not bear out). 1.7 M cycles more.
- **A placement is 1%.** One build's readings span 0.6 to 1.0 M cycles over the eight offsets, and h1 and h2 at
  the default one read 0.13 M under and 0.36 M over h0.

## The handler ahead (landed), and the lexer measured again

`results/ahead/`. The builds, each a state of the tape path's sources over main `34903942f` (h0):

| build | sources |
| --- | --- |
| d1 | buster `c62f0a949`: each hot handler of the expression loop's two states loads the next handler's address, from a table of labels, as it starts, and jumps there from a register |
| d2 | d1 with `scripts/statement-ahead.patch`: the same for the statement loop (the next statement's handler loaded before what ends the statement runs) |
| n1 | d1 with `scripts/names-ahead.patch`: in the lexer, a batch of 32 names hashed and each one's pair of slots prefetched before the first lookup |

Three sweeps of eight placements (`sweep-d.log`, `sweep-e.log`, `sweep-f.log`; the readings in `sweep-*-pN.log`):

| sweep | build | user cycles, mean (least to most) | instructions | mispredicted |
| --- | --- | ---: | ---: | ---: |
| d | h0 | 64.342 M (63.920 to 64.637) | 160.973 M | 771.7 K |
| d | d1 | 63.952 M (63.706 to 64.220) | 161.356 M | 776.0 K |
| e | h0 | 64.387 M (64.162 to 64.599) | 160.973 M | 771.6 K |
| e | d1 | 64.009 M (63.732 to 64.680) | 161.356 M | 775.8 K |
| e | d2 | 64.036 M (63.842 to 64.210) | 162.136 M | 776.1 K |
| f | h0 | 64.352 M (63.971 to 64.670) | 160.973 M | 771.3 K |
| f | d1 | 63.974 M (63.723 to 64.632) | 161.356 M | 776.2 K |
| f | n1 | 64.779 M (64.507 to 65.131) | 170.612 M | 791.8 K |

- **d1 is 0.38 to 0.39 M cycles under h0 in each sweep**, on 0.38 M instructions and 4.5 K mispredictions more: the
  one change of the generator's round after its tables that pays. d2 adds 0.78 M instructions and no cycles. n1
  adds 9.26 M instructions (32 for each of 284,270 names), 15.6 K mispredictions and 0.8 M cycles.
- **The product at `c62f0a949`** (`tree-c62f0a949.log`, `prod-5.log`; one placement): `-c --tape` 12.68 ms elapsed,
  64.20 to 64.22 M user cycles, 4.74 to 4.76 M kernel, 161.44 M instructions, 782 to 783 K mispredictions; `-c`
  16.88 ms, 84.19 M, 232.56 M instructions (the second turn; the first 21.1 ms +- 14% after the build).
  `selfcheck-c62f0a949.log` (`scripts/selfcheck.sh`): buster's own `parse` and `-fsyntax-only -Wall -Werror` of
  `main.c`, which read the labels as values, both status 0; `test-call-graph` 38 cases; `test-tape`.
  `check-call-graph`: 0 cycles.
- **The lexer at h0** (`prof-h0.log`, `annotate-h0.log`, `annotate-h0b.log`): `front_lex_text` 20.40% of the
  compile's cycles, `front_skip` 4.60%, `front_segment` 3.45%, the front's refill (`tape_cc_refill`) 3.20%,
  `front_lex_line` 2.28%, `tape_intern_slot` 1.87%. Of `front_lex_text`'s samples the name lookup's lines
  (`c_tape_front.c:2250` to `:2290`) are 28.9%, 3.8 M cycles for 284,270 names; the long name's jump and second
  compare (`:2258`, `:2262`) 3.9%, 0.5 M; no other line is above 2.3%. Of the refill's, the token copies
  (`:3062` to `:3066`) are 16.6%, 0.34 M, and a macro invocation's argument scan (`:6632` to `:6656`) 23%.

## A register left taken after a conditional (fixed; the oracle's lines change)

`results/registers/`. The columns session reported it on buster#3743: after `x = n > 4 ? (n - 4) / 2 : (n - 1) / 3;`
the next statement gets other registers. The first arm's value stayed on the value stack while the second arm was
compiled; the second arm's division evicted it from `rax` to another register, and the join overwrote the value
without freeing that register. Correct code (the values under a conditional are spilled before its branch), and a
call or a `return` freed everything; several in a row took up to four registers and then stored the dead value to a
slot each time (twelve in a row: 706 bytes of code, 628 after).

- **The fix** (`c_tape_expr.c`, the colon): once the first arm's value is in the result's register and the jump over
  the second arm is written, the register is free for the second arm's code and the value is no value of the
  expression there; the join puts the second arm's value in the register and takes it back. A second arm now
  computes straight into the result's register, and a call in it no longer stores the first arm's value.
- **Every statement, checked** (`scripts/registers-left.patch`, a throwaway check at a statement's end that the
  temporaries are all free): 4 statements of `sqlite3.c` before, as reported; none after, in the whole corpus
  (`tests/**/*.c`, c-testsuite, the path's own, `sqlite3.c`, `shell.c`).
- **The oracle.** 79 of the 2,518 objects change (`objects-changed.txt`), no unit's status. `sqlite3.c`'s text
  1,099,201 to 1,098,577 bytes. The lines of `scripts/same.sh`'s base are the fixed generator's from here on.
- **Run** (`gates.log`, not the 9700X): the generator's six own programs with clang's output, c-testsuite's 212 with
  their expected output, sqlite's four scripts in both configurations the same as clang's build, the windows of 1, 7 and 100
  tokens the same object, 60 fuzz seeds; `fuzz-61-500.log`: 440 more, all the same as clang's. `sanitizers.log`: `test-tape`
  for CI's `vector` target, the analyzer's command (0 findings), ASan+UBSan, MSan, TSan.
- **The compile** (`instructions.txt`, callgrind on the generator's harness): 4.4 K instructions more of 217.1 M.
- **The test** (`test-tape`'s orders): two functions of the same statements in another order must have the same
  size. Two of its three units fail on the generator before (110 and 111 bytes; 130 and 131).

## What one thread leaves idle: three measurements (nothing built)

`results/one-thread/`. The owner asked for far more speed, on one hardware thread ("a thread is useless if we fully
utilize the full core power"). What the one thread does not use, and two ways around the dispatch that do not work:

- **The core's second thread** (`smt-h0b.log`, `scripts/smt.sh`; main's harness, 40 whole compiles a turn, twice).
  Alone on CPU 4: 12.57 and 12.68 ms, 64.2 M user cycles, 5.0 M in the kernel. Two such loops at once on CPUs 4 and
  12, the two threads of one core: 18.93 ms each, 92.1 M user cycles, 10.3 to 10.7 M in the kernel, 844 to 851 K
  mispredicted. On two cores (4 and 6): 13.72 to 13.78 ms each, 65.6 to 66.0 M, 7.1 to 7.5 M in the kernel. So the
  one core does 1.33 times the compiles with its second thread: a quarter of it is idle while one thread compiles,
  which is the 18.7 M cycles the harness's own counter has the front end stalled (`ahead/prof-h0.log`), 770 K
  mispredictions at 22 to 24 cycles. (`smt-h0.log`: CPU 2, the jobs' CPU, has its sibling offline; that run has no
  pair.) Not to be used: the measure of what one thread can still take.
- **A dispatch the processor is told** (`dispatch4.log`, `scripts/gen4.py`, `scripts/dispatch4.sh`; the programs of
  `../dispatch/` beside it, sqlite3.c's 716,157 token kinds seen once a process). For a window of the stream a line
  of `call` instructions is written, one a token, and run once: a direct call's target is in its bytes and its
  return is the return stack's.

  | | cycles | instructions | mispredicted |
  | --- | ---: | ---: | ---: |
  | a jump at each handler's end | 11.34 M | 8.04 M | 312.0 K |
  | its target loaded a handler ahead | 9.28 M | 9.47 M | 313.0 K |
  | a jump for each pair of tokens, its target a handler ahead | 6.04 M | 4.89 M | 214.8 K |
  | a line of calls, the whole stream at once | 22.53 M | 14.95 M | 0.8 K |
  | a line of calls for 16,384 tokens, one buffer or two or eight | 23.69 to 23.88 M | 15.73 M | 1.0 K |
  | a line of calls for 1,024 tokens, eight buffers | 21.56 M | 15.77 M | 2.1 K |
  | a call for each pair, 8,192 pairs a line | 14.03 M | 7.59 M | 0.9 K |

  Nothing is mispredicted and it costs twice as much: a call the processor has not met is about 30 cycles (fetched
  as if no branch were there, found when it is decoded, from bytes written a moment ago), more than the 22 to 24 of
  a misprediction, and there is one a token where the jump misses 0.43 times a token. Not built.
- **A jump for fewer of the tokens** (`dispatch5.log`, `scripts/dispatch5.sh`; the owner's "did you try simd where
  actual mispredictions happen?"): the same programs on the stream with part of it taken out, as if masks had classed
  it and no jump were made for it. All 716,157 kinds: 314.8 K mispredictions. Without `( ) , ;` (466,770 left):
  227.7 K. Without those and the operands (223,960 left, operators and keywords): 139.8 K. The generator's jump on
  pairs (217 K in `../results/dispatch3.log`) is already where the second row is: a pair's handler pushes the
  operand without a jump of its own. The third row is a bound no generator reaches, since a call's `)` and `,` and
  a statement's `;` are work that a handler does. Between the two lie at most some 77 K mispredictions, 1.8 M cycles.
- **Lines that repeat** (`repeated-lines.txt`, `scripts/repeated-lines.py`): 45.4% of sqlite3.c's code lines are an
  earlier line token for token, with 25.9% of the tokens; most are `}`, `} else {`, `break;`, `return rc;`. Lines of
  six tokens or more that repeat hold 14.3% of the tokens. A memo of whole lines would reuse the statements that
  are already the cheapest. Not built.

## Wide statements: built, run, measured, not landed

`results/wide/`. The owner's question: "have you tried to simd away the mispredictions? you get wide computing plus
branchless". Not in the generator until this. Two measurements and a build:

- **The pot** (`pot.log`, `scripts/pot.patch`, `scripts/pot.sh`: a time-stamp reading around each outermost run of
  today's expression compiler, classed by the tokens it took; five processes). The expression compiler is 28% of the
  process: 360 K of the stream's 716 K tokens at 33 to 44 ticks a token. Expression statements made only of names,
  integer constants, members, calls, `=` and `+ - & ^ |`: 15,435 statements, 100,882 tokens, 6.9%; with every plain
  operator: 7,095 more, 66,674 tokens, 5.2%; conditions, returns and initializers of the same kinds: 8.0%; the rest
  (casts, strings, `sizeof`, `?:`): 8.2%. (The readings themselves cost: the timed build is 69.9 M cycles for 64.2 M.)
  `regular-statements.txt` (`scripts/regular-statements.py`): by kinds alone, 55% of the body tokens are in
  statements and heads of plain tokens, 63% with `&&` and `||`.
- **The build** (`scripts/wide-v0.patch`, on buster `8ccf1012d`): `c_tape_wide.c`, tried at each expression statement
  before `tape_cc_expr`. A statement's 64 tokens are classed by one `vpermi2b`; masks give its `;`, whether every
  token is plain, where an operand is expected and whether one stands there, the call's parentheses and the members'
  names; then code that knows the shape (`lvalue = expression;`, `lvalue op= expression;`, `f(arguments);`,
  `lvalue = f(arguments);`) compiles it with no operator stack and no jump on a token's kind, the right side first
  into rax, the left side's pointers through r10. Its code differs from today's and is as good or shorter.
  `taken-and-refused.txt`: it takes 13,898 of sqlite3.c's 26,400 expression statements, 87,078 tokens; 7,925 are
  refused for a token of another kind (`[` 3,012, `*` 1,319, a string 815, `sizeof` 378, `++` 338, ...), 1,837 for a
  unary operator or a grouping, 1,140 for no `;` in 64 tokens (72,960 tokens: the long ones), 695 by names or types.
  `gates.log`: `test-tape`, the own programs, c-testsuite's 212, sqlite's four scripts in both configurations, the
  windows of 1, 7 and 100 tokens the same object, 60 fuzz seeds: all pass.
- **The sweep** (`sweep-w.log`, eight placements, 16 readings a build; w0 is the same sources without the call):

  | | user cycles, mean (least to most) | instructions | mispredicted |
  | --- | ---: | ---: | ---: |
  | w0 | 64.278 M (63.772 to 67.273) | 161.361 M | 774.4 K |
  | w1, the wide statements | 65.949 M (65.280 to 69.610) | 163.551 M | 776.4 K |

  **1.7 M cycles more.** By function (`prof-w0.log`, `prof-w2.log`, w2 the same with its entry out of line):
  `tape_cc_expr` 12.31% to 9.68%, `tape_cc_call` 3.48% to 2.41%, `tape_cc_store` 1.88% to 1.23%, `tape_cc_reduce`
  2.50% to 2.01%, about 5.2% in all, 3.3 M cycles; `tape_wide_statement` 4.28%, `tape_wide_chain` 1.53%,
  `tape_cc_load_into` 0.4% more: 6.2%, 4.1 M. `annotate-w2.log`: no instruction of it stands out; it is some 300
  instructions a statement.
- **Why.** The statements masks can class are the plain ones, and for those today's path already costs 237 cycles a
  statement with few mispredictions (the statement-shape tier found the same); the work a token asks for (a
  binding, a member's lookup, the classes, an instruction's bytes) is the same either way, and masks don't do it.
  The mispredictions are in the statements that need the general expression compiler. A path that pays would have
  to do the same work in a third of the instructions for the plain statements, or take the general grammar without
  a jump; this build does neither.

## Where the front executes its instructions

`results/front-instructions/` (`scripts/instr.sh`: `instructions:u`, a sample every 100,003, 300 compiles in a
process; main's sources, the build w0 of the section above). Of the compile's 161.4 M instructions:
`front_lex_text` 24.9% (40 M), `front_skip` 4.5%, `front_segment` 3.8%, the generator's refill 3.6%, `front_lex_line`
2.4%, `front_engine` 2.3%, `tape_intern_slot` 1.9%, `front_substitute` 1.6%, `front_plan_use` 1.5%; `tape_cc_expr`
9.8% and `tape_cc_function` 6.7% for comparison. The front runs more instructions than the generator.
`census.txt` (the front's own counters): 69,313 text blocks, 36,725 blocks inside comments, 15,475 blocks with an
event, 691,189 tokens, 284,270 names; 55,315 blocks of skipped groups (3,482,457 bytes), 9,290 directives' lines read
there. So the lexer is about 40 instructions a token before its names and 42 a name, and a skipped block about 130
instructions (19,926 of them take the plain way, 11,186 are inside comments, the rest the full masks).

## The front and the kernel taken toward their floors: two changes built, neither lands

`results/front-floor/`. The owner's go-ahead for "the front to its floor, then the kernel". What was built and
measured on buster `8ccf1012d` (`scripts/front-skip-names.patch` has both changes):

- **Skipped groups** (`skip-blocks.txt`): of the 24,203 blocks that take the scan's general way, 12,535 hold nothing
  but comments' edges. s1 gives those a way of their own (the comments' mask and the line's carry, a subset of the
  general way's arithmetic; the front's gates and the skip fuzzers pass).
- **The names' loop**: in the lexer it reloads four pointers from the stack for each name, because the rare names'
  calls sit in the same function. s3 is s1 with the lookups in two loops: a first one in a function of its own that
  calls nothing and has no jump on a name (a name of 16 bytes or fewer found in its pair of slots is written; any
  other goes on a list), a second for the listed names (the gates pass; a new name keeps its id).

  | sweep | build | user cycles, mean (least to most) | instructions | mispredicted |
  | --- | --- | ---: | ---: | ---: |
  | s | s0, the base | 63.979 M (63.747 to 64.288) | 161.361 M | 774.5 K |
  | s | s1, the comments' way in skipped groups | 63.953 M (63.658 to 64.535) | 160.300 M | 777.9 K |
  | t | s0 | 64.210 M (63.792 to 65.364) | 161.361 M | 774.6 K |
  | t | s1 | 63.936 M (63.612 to 64.434) | 160.300 M | 777.7 K |
  | t | s3, and the names in two loops | 64.660 M (64.447 to 65.184) | 163.364 M | 768.0 K |

  s1: 1.06 M instructions fewer, 3.3 K mispredictions more (one more way a block can go), 0.03 and 0.27 M cycles
  less in the two sweeps: not told from nothing. s3: 9.7 K mispredictions fewer and 3.06 M instructions more (every
  name through the first loop, 18.6 K of them again through the second, the selects), 0.72 M cycles more. Neither
  lands.
- **The kernel** (`kern-w0.log`, `scripts/kern.sh`): 5.14 M cycles a compile, 926 page faults. By symbol:
  `clear_page_erms` 11.3%, `_raw_spin_lock` 5.8%, `unmap_page_range` 4.4%, `next_uptodate_folio` 4.2% and nothing
  else above 2.6%. By address: about 146 faults are the source's mapping (sixteen pages a fault), 60 the program's own
  pages, and some 670 are fresh base pages spread over more than fifteen spans: the generator's declarations 123,
  the object's tables at the end 111, the types 80, the members' tables 96, the symbols 77. Each span is a
  reservation of its own, so their touched pages cannot share a huge page; making each a huge span saves a sixth of
  a page fault's worth each (a huge page costs what 62 base pages do). No change found that is worth more than
  0.2 M cycles.
- **The lexer's blocks**: about 300 instructions a block of which 86 read or write the stack (22 vector compares,
  24 mask moves); no part of it is large (`../front-instructions/`). Not changed.

## The wide statements again, lean: counted against the general path, statement for statement

`results/wide-lean/`. The owner's "try the other ideas you mentioned", after the floor work. The first build lost
because it ran more instructions than it replaced, so the second (`scripts/wide-lean.patch`, on buster `8ccf1012d`)
loads operands by one instruction built as one word (`tape_x_rb_plain` with the class's load, no call of
`tape_cc_load_into`), has its operand's chain inline, and leaves objects at symbols to the general path. It takes
13,817 statements, 86,655 tokens; `gates.log`: every run gate passes.

One source built three ways (`dry-w4b.log`; ten processes each through the harness's wrapper, one placement, so the
cycles are a rough reading and the instructions an exact one):

| | instructions | user cycles | mispredicted |
| --- | ---: | ---: | ---: |
| the general path alone | 163.753 M | 67.22 M | 802.0 K |
| the wide statements compiled, thrown away, then the general path | 174.830 M | 71.30 M | 841.7 K |
| the wide statements | 164.956 M | 67.96 M | 798.9 K |

- **What the wide statements cost**: 11.08 M instructions, 4.07 M cycles and 39.7 K mispredictions for 26.4 K
  statements tried, 13.8 K of them taken.
- **What they replace**: 9.88 M instructions, about 3.3 M cycles and about 43 K mispredictions: the general path is
  **715 instructions, 240 cycles and three mispredictions a plain statement** of 6.3 tokens.
- So the lean build executes about as much as the general path does for the same statements, and mispredicts about
  as often (`misses2-w2.log`, the first build: the taken-or-refused test, the members' loop, the arguments' loop, name
  or constant). Classing a statement by masks removes the jumps on its tokens and none of what a token asks for: its
  binding, its type's class, a member's lookup, the conversion, the instruction's bytes. That work is the 700
  instructions, in either path.
- `l1-w0.log` (`scripts/l1.sh`): the compile's first-level cache load misses by function: the lexer 28% (the text
  and the names' slots), the generator's refill 10%, `tape_cc_expr` 6.7%; the bindings' loads are about 2.5% of
  them, so a prefetch of the next names' bindings (`scripts/binding-prefetch.patch`, objects unchanged) has little
  to hide. `annotate-gen-w0.log`: the expression loop's time is at its handlers' first instructions (after a jump
  guessed wrong) and at the members' lookup.
- **Not landed.** A wide path that pays must do a plain statement in a third of 715 instructions.
- **The two sweeps** (`sweep-v.log`, `sweep-u.log`; eight placements, 16 readings a build): the base 64.232 M user
  cycles and the lean wide statements (w3) 65.611 M, 1.38 M more on 1.20 M more instructions with the mispredictions
  equal (775.0 K and 774.3 K); the base 64.324 M and the bindings' prefetch (p1) 64.393 M, on 0.88 M more
  instructions.
- **Templates, counted and not built** (`templates-census.txt`): a statement's code kept as a template (its bytes
  with the places of each name's displacement and each symbol) and copied when a statement with the same key comes
  again would be 40 to 60 instructions a hit. With a key that is certainly right, 25% of the expression
  statements' tokens are in a statement seen before and 14% in one seen twice; with the loosest key a template
  could have, 51% and 40%. At the loose end that is some 10 M instructions saved for 3.4 M of keys and 0.9 M of
  copies, about 2 M cycles with the mispredictions it spares, and it needs every place a statement's code depends
  on found exactly. Not worth its risk.

## Skipped groups, passed without being followed (landed: buster#3769)

`results/quiet/`. The owner's "keep optimizing the recommended way" (the front and the kernel, by changes that keep
the tokens and the objects). Buster `9eb915459` over main `568d0ba38` (the tape path's sources of `dc92d31ae`).

**What was counted first** (the front's harness in the session's container, on its copy of the corpus, whose headers
give 13 tokens fewer than the 9700X's; `census-main.txt`): of `sqlite3.c`'s 55,340 skipped blocks, 11,170 are passed
inside a comment, 19,923 hold no mark of the scan's, and 24,203 take every mask; 48,495 of the 55,340 hold no `#`,
no `%:` and no `R"` that could start a raw string, 17,402 of them among the ones that take every mask. Also counted:
the names that leave their pair of slots in the lexer are 20,452 a compile, of which 11,767 are first sights, 6,593
are found in the probe after the pair (426 names, `yymsp` and `minor` 1,778 of them) and 2,092 are names of more
than 16 bytes that share their first 16 with another (`sqlite3VdbeAddOp1` to `4`): moving a found name into its pair
was sized at 0.2 M cycles and not built.

**The builds** (each the tape path's sources; `scripts/skip-direct-directives.patch` and
`scripts/directive-runs.patch` are the two not kept, over k2):

| build | sources |
| --- | --- |
| m0, n0 | main `dc92d31ae` |
| k1 | the quiet stretches and the two misses' fixes, before the proof's byte walks were bounded by the text's start |
| k2, j2 | buster `9eb915459`: k1, a comment's rest of a directive's line without the line's lexer, `#undef`'s name read as `#ifdef`'s |
| k3 | k2 and a directive read at its mark (`skip-direct-directives.patch`) |
| k4, j4 | k2 and the directive lines' byte loops as 64-byte runs, a directive's name looked up whole (`directive-runs.patch`) |
| k5 | k2 and the huge spans taken as every mapping gets them where the system's mode is `always` (below) |

**Sweeps** (`sweep-x.log`, `sweep-y.log`, `sweep-q.log`, eight placements, 16 readings a build; three ran at once
with other sessions' work on the machine, which is why some placements' highest readings stand apart):

| sweep | build | user cycles, mean (least to most) | instructions | mispredicted |
| --- | --- | ---: | ---: | ---: |
| x | m0 | 64.470 M (63.858 to 66.218) | 161.361 M | 774.7 K |
| x | k1 | 63.256 M (62.678 to 66.082) | 157.716 M | 759.3 K |
| y | n0 | 64.125 M (63.837 to 65.407) | 161.361 M | 774.6 K |
| y | k2 | 62.869 M (62.469 to 63.706) | 157.334 M | 757.9 K |
| q | j2 | 62.946 M (62.416 to 63.686) | 157.334 M | 757.6 K |
| q | j4 | 62.982 M (62.661 to 63.567) | 156.356 M | 734.3 K |

- **k2 is 1.26 M cycles under main, 2.0%** (k1 1.21 M): 4.03 M instructions and 16.7 K mispredictions fewer.
  `census-quiet.txt`: the masks follow 8,476 blocks, 46,376 are passed in 2,258 stretches, 19 stretches don't
  settle; the line's lexer is called 3,331 times where it was 4,368. `prof-k2.log`: `front_skip` 2.39% of the
  compile's cycles (4.60% at main), `front_lex_text` 20.69%, the front 47.6% and the generator 49.6%.
- **k3** (`stat-k3.log`, one placement): the masks follow 1,504 blocks and 8,334 of 9,310 directives are read at
  their marks; 157.156 M instructions, 0.18 M fewer than k2, the mispredictions and the cycles k2's. A proof of the
  state for each directive costs what the block's masks did. Not kept.
- **k4**: 0.98 M instructions and 23.3 K mispredictions fewer than k2, and 0.04 M cycles more. The mispredictions it
  removes are short byte loops' exits and a chain of compares on a word's length, a few instructions of wrong path
  each. Not kept.

**The fuzzer and its faults.** `scripts/quietfuzz.py`: units of `#if 0`, a stretch of random text with no `#`
(comment edges, literals, line comments, splices, the bytes that make marks), a line that is an `#else` or isn't, a
declaration that shows which, a comment's end and the `#endif`; clang's tokens through the front's oracle.
`fuzz.txt`: seven runs' tallies, 3,100 units, none differs (the runs after the fixes; about a third end the same
as clang's, the rest are refused by one or both). Two units of the first runs differed **on main**: the two misses
the pull request fixes (a `/` as a block's last byte before a splice and a `*`; an `R` as the last byte of a block
without a mark, before a quote). `scripts/quiet-faults.py` plants a fault in a check and builds the harness;
`faults.txt`: of 21 planted in the first round the fuzzer found 12 in 500 units each; `scripts/quietcases.py`, 89
directed units with the status each must have, finds every fault that changes a token (one fault left only makes a
stretch not settle: slower, the same tokens). Two checks that no fault could show were removed (a carry that an
open comment's carry implies; a case that the scan's eligibility excludes).

**The kernel, with the machine's memory in pieces** (`kern-k2.log`, 01:01 UTC on 2026-11-30; `/proc/buddyinfo` had
one free block of 2 MB and none larger, 51 GB of 64 in the page cache): the tape path's compile spent 10.57 M
cycles in the kernel where it has 5.1 M, with 1,312 page faults for 926 and `isolate_migratepages_block`,
`free_pcppages_bulk`, `__rmqueue_pcplist` and `set_pfnblock_bit` at the top of the kernel's profile. The spans
that ask for huge pages (`MADV_HUGEPAGE`) make each fault wait for a compaction that fails, and are then faulted in
as base pages. `prod-9eb915459.log`, `prod-9eb915459-b.log`: the product's turns that hour read 63.2 to 64.6 M user
cycles and 5.3 to 8.9 M in the kernel. k5 maps such a span afresh and asks for nothing where the system's mode is
`always`, so that a fault takes a huge page when one is at hand and a base page at once when none is;
`stat-k5.log`, taken when the machine had huge pages again, reads k2 and k5 alike (926 faults, 5.0 to 5.7 M and
5.1 M). `scripts/fragwatch.sh` waits for the pieces to come back and reads both; `fragwatch.log`: three times it saw one
free block, and each time, by when it held the lock (a CI job had it), the machine had 18 to 45 again, so all three
readings are of the ordinary state: 926 faults and 4.9 to 5.4 M in the kernel for either build (one turn of k2's
6.6 M). k5 has no reading with memory in pieces; buster#3771 carries it with that said, for the owner to decide. What k5 costs when no huge page
is to be had and nobody waits is bounded from above by a compile with huge pages off for its process
(`scripts/nothp.c`, `nothp.sh`; `nothp.log`): 2,729 faults, 7.40 to 7.45 M cycles in the kernel and 64.2 to 64.3 M
in user mode (1.4 M more than with huge pages: the identifier table's and the heap's addresses miss the TLB),
13.0 ms where the compile is 12.34 ms with huge pages and was 13.74 ms when it waited for them and got few
(64.35 M and 10.57 M). `scripts/huge-way.patch` is k5 with its test (`test-tape` compiles each program both ways
whatever the system's mode, and the generated unit once each way: the objects must be the same bytes).

## What the cycles are made of: a repetitive input, and the source against its preprocessed text

`results/pots/`. The owner's "only a first time compile; try harder thinking about a new design". Three readings on
the 9700X with k2 (buster `9eb915459`'s tape sources), none of them a change to the compiler.

**A compile that the predictor can follow** (`periodic.log`, `periodic-fn.log`; `scripts/mkperiodic.py`,
`periodic.sh`, `periodic-fn.sh`). `sq.c` is `sqlite3.c` preprocessed by clang (`-E -P`, the frozen headers and
definitions): 2,827,297 bytes, the same 716,157 tokens. Each `p-*.c` is `sq.c` followed by copies of a few of its own
functions, renamed copy by copy (250 copies of 1,400 to 3,200 tokens; `p-big.c` 30 copies of 22,582), so that the
same statements come in the same order again and again. Whole processes, ten each, twice in turn:

| input | user cycles | instructions | mispredicted | per added token: cycles, instructions, mispredictions |
| --- | ---: | ---: | ---: | --- |
| `sq.c` | 43.15 M | 106.42 M | 514.8 K | (60.2, 148.6, 0.72 a token of its own) |
| r1 | 64.69 M | 198.36 M | 553.9 K | 34.1, 145.6, 0.062 |
| r2 | 85.30 M | 262.05 M | 676.2 K | 52.2, 192.6, 0.20 |
| r3 | 60.05 M | 177.01 M | 547.0 K | 39.6, 165.5, 0.075 |
| r4 | 57.23 M | 166.73 M | 544.8 K | 39.7, 170.0, 0.085 |
| r5 | 70.29 M | 218.21 M | 589.2 K | 40.6, 167.2, 0.11 |
| r6 | 60.37 M | 175.69 M | 559.9 K | 51.4, 207.1, 0.14 |
| big | 75.01 M | 200.88 M | 784.0 K | 47.0, 139.4, 0.40 |

- With its branches predicted the same code retires 4.0 to 4.3 instructions a cycle; on `sq.c` itself 2.47. So
  **cycles = 0.24 x instructions + 34 x mispredictions** fits both `sq.c` (25.3 M + 17.5 M) and the source (157.3 M
  instructions and 755 K mispredictions: 37.5 M + 25.7 M for 62.9 M measured). Mispredictions are about 40% of the
  compile, and a compile with none, at today's instructions, would be 1.7 times as fast. (One count does not price
  one change: the rows above it in this file have changes that took 23 K of them out for nothing.)
- By stage (`periodic.log`'s profiles): on `sq.c` the front is 27.4% (11.8 M, 16.5 cycles a token) and the generator
  69.8% (30.1 M, 42 a token); in the repeated parts the generator is 20 to 28 cycles a token and the front about 11.
- By function (`periodic-fn.log`, cycles a token on `sq.c` and in r1's and r5's repeated part): `front_lex_text`
  14.3 and 9.7 to 10.9; `tape_cc_expr` 10.9 and 5.9 to 6.2; `tape_cc_function` 6.95 and 2.7 to 3.2.
- A period of 22,582 tokens is too long for the predictor: 0.40 mispredictions a token left.

**The front alone, on the source and on its preprocessed text** (`frontclock.log`; `scripts/frontclock.sh`; the
front's own harness over k5's sources, which are k2's for the front):

| | user cycles | instructions | mispredicted | the kernel's |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 30.37 M | 88.70 M | 298.7 K | 2.93 M |
| `sq.c` | 11.79 M | 37.27 M | 84.3 K | 0.78 M |

**Preprocessing is 18.6 M user cycles, 51.4 M instructions and 214 K mispredictions**: 30% of the compile, more
than the lexing of the code itself. The sections' clocks on the source (time-stamp ticks, the kernel's time in
them, as shares of 22.97 M): lexing 44.2% (10.15 M ticks; 9.12 M on `sq.c`, so the comments and everything else
the source has more of cost the lexer a tenth), macro uses at the refill ("resolve") 13.8%, definitions 10.3%, the
engine 8.0%, skipped groups 6.1%, includes 4.4%, conditions 3.8%, other directives 2.6%, the rest 6.7%. With the
counts of the same run (`frontclock.log`'s census): 5,764 definitions at about 600 cycles each, of which **468 are
ever expanded by the engine** (5,315 expansions, about 500 cycles each); 3,782 uses by plan, 8,042 calls of macros
that use no argument (51,038 argument tokens lexed and looked up for nothing) and 14,611 uses answered by a name's
slot, about 140 cycles a use over all of them; 1,693 conditions at about 750 cycles; 5,863 stops of the text's
lexer at a directive.

## A design by tiles, counted against the record (nothing built)

`results/pots/tiles.txt` (`scripts/tiles.py`, on the session's own machine: a count of tokens, no timing). The
owner's "did you try this?", with a design in which a "tile" is a run of expressions between changes to C's binding
or control state: its operations are lowered together in AVX-512 lanes by operation, the code is put down in source
order, a call, a short-circuit operator, a declaration, a control statement and a block's edge end the run, and macro
definitions are built at their first use. Its own test before building: a replay with the tiles' selections free
has to fit 26 M cycles with the front and the kernel for 2 GB/s, 52 M for 1 GB/s.

- **What of it was built before.** The masks over a statement's tokens: twice (the two "wide statements" sections
  above, 1.7 M and 1.4 M cycles more). The replay: `tape-columns-3743-2026-11-29`'s first pass with 24,132
  expression statements and 10,788 `if` heads set aside is the generator without their selection, 16.97 M of 31.9 M,
  and 0.6 M puts their 669,912 bytes in place (14.04 M and 0.6 M if setting them aside cost nothing). The lanes by
  operation and the definitions built at first use: never.
- **The test, from those readings** (M cycles a compile of `sqlite3.c`, user and kernel):

  | | front | generator | kernel | all | |
  | --- | ---: | ---: | ---: | ---: | --- |
  | today (`9eb915459` and #3771) | 30.4 | 32.5 | 5.0 | 67.9 | 0.77 GB/s |
  | every expression statement and `if` head selected for nothing | 30.4 | 18.2 | 5.0 | 53.6 | 0.97 GB/s |
  | and set aside for nothing | 30.4 | 15.2 | 5.0 | 50.6 | 1.03 GB/s |
  | the first of those with preprocessing free too (the front on `sq.c`) | 11.8 | 18.2 | 5.0 | 35.0 | 1.5 GB/s |

  26 M is out with the selection and the preprocessing both free. 52 M with today's front leaves the selector
  nothing to spend.
- **The tiles** (`sq.c`, the preprocessed text, sha256 `ceb2574bca027c38`...; the script's own tokens, 716,163
  for the front's 716,157). In function bodies: 23,851 expression statements that make code (242,198 tokens, 65,903
  operations: operators, members, subscripts, assignments and calls; 11,368 have a call, 451 a short-circuit) and
  8,028 that make none (expanded asserts); 8,804 declarations; 23,273 control statements (10,776 `if` heads of
  112,954 tokens, 4,283 returns, 1,097 `for` heads, 472 `while` heads, 1,383 case labels); 12,795 block edges.

  | what ends a run inside a body | tiles | statements | tokens | operations | statements a tile | operations a tile |
  | --- | ---: | ---: | ---: | ---: | ---: | ---: |
  | a call or a short-circuit, as the design has it | 8,216 | 12,249 | 92,946 | 31,780 | 1.49 | 3.87 |
  | a short-circuit alone | 13,905 | 23,400 | 231,926 | 63,649 | 1.68 | 4.58 |

  With the design's rule 5.0% of the tiles' operations are alone in theirs, 26.4% are in tiles of 2 or 3, 33.0% of 4
  to 7, 23.3% of 8 to 15, 8.8% of 16 to 31 and 3.4% of 32 or more; the tiles hold 32% of the 98,316 operations of
  the bodies' expressions, and at the expression statements' 51.6 cycles a token some 4.8 M cycles of today's
  generator. A whole body has 37.1 operations (the median 14): 1,407 bodies of fewer than 16 hold 9.3% of them, 923
  of 16 to 63 29.8%, 283 of 64 to 255 33.0% and 39 of more 28.0%.
- **What it says.** Sixteen lanes would be a quarter full, less at a step since a tile's operations wait for one
  another, and a tile's ceiling is 4.8 M of 67.9 M with a selector that costs nothing. The mispredictions the
  design aims at are where it says, in the statements that need the general grammar
  (`tape-columns-3743-2026-11-29/results/features.txt`: 3.9 a binary operator, 3.5 an assignment, 2.8 an argument,
  13 a conditional); its unit is what doesn't hold. Its other half, definitions built at first use, is the front
  work proposed in the section above.

## The product

`results/tree-4d6d00b3e.log`, `results/prod-4.log` (`../second-round/scripts/tree.sh`, `prod.sh`): one Release build
for `znver5` at `4d6d00b3e`, 30 runs each, twice in turn. The machine's load was 4.2 through the reading.

| | `-c` | `-c --tape` |
| --- | ---: | ---: |
| elapsed | 17.02 ms (the second turn; the first 21.6 ms +- 14%) | 12.77 and 12.64 ms |
| user cycles | 85.41 M (88.33 M) | 64.63 and 65.25 M |
| kernel cycles | 7.26 M (9.73 M) | 4.74 and 5.17 M |
| instructions | 243.32 M | 161.06 M |
| mispredicted branches | 893 K | 774 to 775 K |
| the object | 2,056,632 bytes | 1,449,648 bytes |

At #3747's `c8538956d` the tape path's row was 13.04 to 13.09 ms, 66.21 to 66.30 M, 4.76 to 4.91 M, 166.47 M and
788 K ([the second round](../second-round/README.md)).
