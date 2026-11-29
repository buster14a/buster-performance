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
