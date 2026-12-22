# The fastest C compiler for one Zen 5 thread: seven designs against Wavefront, and what is left (2026-12-21/22)

Part of [buster#4961](https://github.com/buster14a/buster/issues/4961). Ryzen 7 9700X, one pinned thread, SMT sibling
offline, pinned clang 23.1.4, every run under the host lock. "0C" as in the project's guide: a cold process, one thread,
C17, a standalone object, nothing kept between runs. Marks: **(M)** measured, **(E)** estimated, **(B)** a bound.

## Answer

**Wavefront's design won.** One pass over cache-resident tiles, vector kernels up to the syntax tree's edge and a one-pass
evaluator behind it, beat every replacement tried here:

- Two data-parallel body lowerers were built into the engine and emit the same functions. One is 2.1 times slower than the
  scalar lowerer on the functions it takes, the other makes the whole stage 1.28 times slower.
- Two new ways to choose the next step, a handler per state and class and a generated script of calls, gain nothing or lose
  on the hardware.
- A free, perfect pass that removes comments before the lexer would save 5% of `sqlite3.c` and under 1% of `shell.c`.

**What did win is smaller:** the scan of skipped `#if` groups now asks about their text only where a `#` can matter
([buster#5816](https://github.com/buster14a/buster/pull/5816)), and a search that ran on every declaration runs only when the
parsed type calls for it ([buster#5818](https://github.com/buster14a/buster/pull/5818)). Together, cold, over three code
placements **(M)**:

| | `sqlite3.c` | `radbin_main.c` | `lnk.c` | musl, 1,336 units | `raddbg_main.c` | `shell.c` | Lua, 33 units |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| time to `main`'s | 0.980 | 0.986 | 0.988 | 0.993 | 0.996 | 0.996 | 0.998 |
| cold wall | 8.75 ms | 9.43 ms | 12.04 ms | 25.65 ms | 33.23 ms | 3.29 ms | 7.72 ms |

`sqlite3.c` runs at 1.09 GB/s of source. Objects are identical to `main`'s. [`final/`](final/summary.txt)

**What is left:** about 1.2 times on `sqlite3.c`, to 1.3 GB/s **(E)**, in pieces of a percent or two. A compiler that takes
C a token at a time on this core ends near 1.4 times, 1.55 GB/s **(B)**.

## Where the cycles go

`sqlite3.c`, warm stage counters, `main` at `f6e6788`; 97.0 M ops retired in 45.8 M cycles **(M)**.

| | cycles M | retiring at 8 ops a cycle | back-end stalls | the rest | mispredicts K | the rest, a mispredict |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `LEX` | 9.6 | 2.2 | 1.8 | 5.7 | 129 | 44 |
| `INTERN` | 3.8 | 1.4 | 0.6 | 1.8 | 35 | 52 |
| `PP` | 5.3 | 1.2 | 0.9 | 3.1 | 67 | 46 |
| `STRUCT` | 0.6 | 0.2 | 0.2 | 0.2 | 5 | |
| `FILE_SCOPE` | 2.1 | 0.7 | 0.3 | 1.1 | 27 | 41 |
| `FUNC_BODY` | 22.2 | 5.5 | 0.9 | 15.8 | 378 | 42 |
| `ENCODE`, `ELF_WRITE` | 2.2 | 0.9 | 0.6 | 0.6 | 18 | |

Instructions are 27% of the time, back-end stalls 12%, and 61% is front-end refill and wrong-path work after 658 K
mispredicts. A cold process adds 1.3 M user cycles and 4.1 M in the kernel. `raddbg_main.c` is less one-sided: 1,280 K
mispredicts over 482 M instructions at an IPC of 3.2.

**What a mispredict costs, and what of it can be had back:**

- 25.6 cycles bare, 34 in an ideal dispatch loop over a real operation stream, 42 in `FUNC_BODY`. The last 8 bound what code
  footprint costs there: 90% of the stage's samples lie in 47 KB, and a third of its ops come through the 4-wide decoders.
  That is at most 3 M cycles **(B)**; profile-guided layout got back 0.6% (#5248).
- In the lowering code a mispredicted branch completes a median 11 to 12 cycles after dispatch, against a minimum of 6
  ([`mispredicts/`](mispredicts/resolve-time-sqlite.txt)). Resolving earlier is worth at most 1.3 M cycles **(B)**.
- In vector code the branch waits 28 to 61 cycles for its mask, and that time is not lost: the core is finishing the previous
  block. Making the lexer's worst branch ready an iteration early (16.5 K misses, 36 cycles each) saved 0.04 M cycles
  instead of 0.4 M ([`small-refuted/`](small-refuted/lexer-block-ahead.diff)). A branch-free encoder group removed 72% of
  the encoder's misses for no gain.
- So in mispredict-bound code one mispredict is worth 200 or more instructions and an instruction costs an eighth of a
  cycle; in port-bound vector code a mispredict is nearly free and an instruction costs a quarter
  ([`entropy/shade.c`](entropy/shade-output.txt)).

**How many mispredicts are needed.** 15 static branches hold a quarter of them, 66 half, 284 three quarters
([`mispredicts/`](mispredicts/sites-sqlite.txt)). The stream itself sets the count: over the real operation stream one jump
an operation misses 0.64 times on `sqlite3.c`, 0.35 on `raddbg_main.c`, 0.62 on Lua; a predictor that remembers every context
it has seen still misses 0.53, 0.25 and 0.50. By token, today's order of tests misses 0.42, and a handler per grammar state
and class 0.41 (below).

## The designs, and what refuted each

| Design | Built | Result on the 9700X | Why |
| --- | --- | --- | --- |
| **A. Kind-partitioned kernels** ([`design-a/`](design-a)): a SIMD parse gives every operator its place in evaluation order, nodes are sorted by height and kind, each kind has a branch-free kernel, a commit pass compresses the slots | in the engine; 0 differing functions of 2,317, whole objects identical | 1,641 functions of `sqlite3.c`: scalar 7.4 M cycles, batched 15.7 M; 16.2 M instructions to 31.3 M, mispredicts 131 K to 275 K | A batch is 700 KB, so each node's six to eight lines come from L2 (L1D misses 67 K to 767 K). Kernels cost 57 to 130 cycles a node. 60% of the mispredicts sit in the passes that stay serial: scopes, control, calls |
| **E'. Predecoded evaluator** ([`design-e/`](design-e)): the same parse, then one threaded executor on the engine's own state, L1-resident | in the engine; 0 differing functions of 3,709; Lua and `shell.c` objects identical, `sqlite3.o` differs in the register saves of two functions | `FUNC_BODY` 21.9 to 28.0 M cycles. On the part it covers the evaluator takes 6.34 M against 5.95 M | Precedence climbing already sits at the entropy floor: tokens and operations carry the same decisions. The parse, 4.9 M, comes on top |
| **C. Clean text first** ([`clean-pass/`](clean-pass/output.txt)): remove comments and splices, then lex dense code | the upper bound: lex text already cleaned | `LEX` 8.6 to 6.5 M on `sqlite3.c`, 4.56 to 4.47 M on `shell.c`, before paying for the pass | A pass costs 0.1 to 0.2 cycles a byte (E), 1 to 2 M: nothing is left |
| **Learned statement templates** ([`memo/`](memo)) | census inside the engine | 54% of `sqlite3.c`'s statements repeat a shape with its leaf types, holding 41% of the tokens | At most 4 M of 22 M before probes (B), and hits and misses alternate on 36 to 41% of the lookups |
| **S. Encoder trailing the lowerer** ([`trailing-encoder/`](trailing-encoder)): encode 16 operations a statement in the shadow of its mispredicts | in the engine, identical objects | all stages 45.7 to 46.0 M | A 31-instruction kernel is half free before an unpredictable jump; a 2 KB one is limited by the front end it hides behind |
| **Threaded handlers**, one a (state, class) ([`dispatch-skeleton/`](dispatch-skeleton), [#5725](https://github.com/buster14a/buster/issues/5725)) | skeleton over the engine's tokens | syntax mispredicts a token 0.426 to 0.408 on `sqlite3.c`, 0.193 to 0.205 on `raddbg_main.c`, level on Lua | Zen 5's indirect predictor does not hold what the model (0.31) does, warm or cold |
| **A script of calls** ([#5735](https://github.com/buster14a/buster/issues/5735)): each decision written as a `call`, corrected at decode instead of execution | same skeleton | dispatch stops mispredicting, and the pass goes from 38.2 to 40.8 cycles a token at best | Every decode redirect also leaves the op cache: 10 to 12 cycles a token against 0.41 of 24.7 |

Smaller things that did not pay: deferring the interner's misses out of its loop (+0.23 M on `sqlite3.c`; the resolver
mispredicts instead), a vector filter and a one-word compare in the skipped-group scan, `assert` expansions (0.15 M in all).
Build flags that convert more branches and place blocks differently gain 0.4% on average over 21 cells
([`flags/`](flags/screen.txt)).

## Stage by stage, `main` to the two pull requests

Cycles M / instructions M / mispredicts K, warm **(M)**. Stages not listed are unchanged.

| | `sqlite3.c`, `main` | with both | `raddbg_main.c`, `main` | with both |
| --- | ---: | ---: | ---: | ---: |
| `LEX` | 9.62 / 18.43 / 129 | **8.64 / 17.30 / 117** | 26.3 / 67.5 / 226 | 26.2 / 66.5 / 230 |
| `FILE_SCOPE` | 2.10 / 6.41 / 27 | **2.05 / 6.34 / 26** | 16.3 / 75.4 / 80 | **15.7 / 72.1 / 79** |
| `FUNC_BODY` | 22.1 / 49.57 / 378 | 21.9 / 49.55 / 376 | 55.6 / 164.6 / 594 | 55.4 / 164.4 / 588 |
| all stages | 45.8 / 104.2 / 659 | **44.5 / 102.9 / 643** | 152.0 / 481.7 / 1,282 | 151.0 / 477.3 / 1,280 |

## What full 0C can reach on `sqlite3.c`

Now: 44.5 M cycles in the stages, 1.3 M more in a cold process, 3.9 M in the kernel: 49.8 M.

| | now | attainable (E) | bound for a token at a time (B) | on what evidence |
| --- | ---: | ---: | ---: | --- |
| `FUNC_BODY` | 21.9 | 17.5 to 18.5 | 14 | its 222 K syntax misses stay (the skeleton); half, or all, of the other 154 K become data; a fifth of the instructions go |
| `LEX` | 8.6 | 7.2 to 7.7 | 6.1 | the cleaned text's `LEX`; about a third of the stage is directives |
| `PP` | 5.2 | 4.3 to 4.6 | 3.5 | 67 K misses at 46 cycles |
| `INTERN` | 3.8 | 3.0 | 2.5 | its kernels run at an IPC of 4, so only fewer instructions help: 26 a name today |
| other stages | 5.0 | 4.4 | 3.9 | `FILE_SCOPE`, `ENCODE`, `STRUCT`, `ELF_WRITE` |
| cold start and kernel | 5.2 | 4.8 to 5.2 | 4.8 | 3.9 M kernel cycles: process start, page clearing, the output's pages |
| **sum** | **49.8** | **41 to 43.5, 1.2x, 1.3 GB/s** | **about 35, 1.4x, 1.55 GB/s** | |

- The bound assumes that only syntax mispredicts are left in the bodies. No design here or in the earlier records reaches it.
- An ideal data-parallel evaluator, with kernels at 16 cycles an operation in L1 and the parse at its measured 8 cycles a
  token, would replace 8.6 M of evaluation by 7.3 M: 1.03 times overall. Design A's kernels cost 57 cycles at best.
- Conformance has a price that this budget leaves out: the 55 merges of 2026-12-21, mostly correctness, moved `sqlite3.c`
  by +1.2% instructions and +1.7% cycles.

## What the prototypes leave out

- **Design A** takes 1,747 of `sqlite3.c`'s 2,543 functions, 174 of `shell.c`'s and 396 of Lua's. A function with a `switch`,
  a block-scope `static`, `extern` or `typedef`, inline assembly, an attribute, a builtin or `va_arg` goes to the scalar
  lowerer whole, and an unusual statement in a function it takes runs through the scalar statement code. The comparison above
  is over the same functions in both arms.
- **Design E'** evaluates 73% of `sqlite3.c`'s body tokens. A function with inline assembly, an attribute, a builtin,
  `__typeof__`, `va_arg` or a prefixed character constant keeps the scalar evaluator.
- **The parse kernel alone** (`parse-kernels/`) is exact on `sqlite3.c` and Lua. On the other corpora it loses its depth
  after a construct it hands over, until the batch ends; the engine's versions restart at each function and are exact.
- **The skeleton** does a token's work with a fixed 120 instructions. It measures how the next step is chosen, not lowering.
- Neither design saw `-g`, optimized output or a second target. None of this is a full compiler's throughput.

## From here to production

1. Merge #5816 and #5818.
2. Keep the architecture. Spend on semantic mispredicts in `FUNC_BODY` where a decision can become data at under about 200
   instructions a miss: `mispredicts/sites-sqlite.txt` ranks the branches by address and line.
3. Directives in `LEX`: a third of the stage, long tail, no single site over 0.2 M.
4. Header declarations: 9% of user time on average, 16% on musl. A prototype costs about 170 instructions and most are never
   used. Binding a name to its unparsed tokens, with a vector check of their form, could halve that (E, 1.5 to 2% on
   average); it needs every lookup of an unbound name to know the new state.
5. Do not re-open without a new mechanism: threaded dispatch, fused dispatch inside today's structure
   ([measured since](../wavefront-4961-body-mispredicts-2026-12-22/README.md): it pays only in a lowerer written around it),
   kind partition, a separate parse, statement memos,
   text cleaning, earlier resolution, trailing kernels.

## Why it stops there

C hands the compiler about one surprise a token on `sqlite3.c` and one every two or three on `raddbg_main.c`, and this core
charges 25 to 50 cycles for each. The surprises are in the source, not in the code that reads it: precedence climbing,
predecoded operations, one jump a state and tests in sequence all pay about the same number. Turning a decision into data
removes it, and costs a pass over memory that no longer fits in L1, or a parse that costs as much as it saves. The rest is
kernels at an IPC near 4, bound by two shuffle and compare ports, and a long tail: on average over the seven corpora only the
evaluator (11%) and the lexer's core (7%) hold more than 4% of user time
([`profiles/`](profiles/cold-user-share.txt)).

## Files

- [`skip-scan/`](skip-scan), [`fn-typedef-gate/`](fn-typedef-gate): the evidence of the two pull requests.
- [`design-a/`](design-a), [`design-e/`](design-e), [`trailing-encoder/`](trailing-encoder): sources and hooks, against
  buster `e3336c2`. [`parse-kernels/`](parse-kernels): the standalone SIMD parse, its scalar reference and the census of body
  expressions. [`entropy/`](entropy): the operation stream, dispatch, predictor bound, greedy fusion and shadow programs.
- [`final/`](final), [`flags/`](flags), [`profiles/`](profiles), [`mispredicts/`](mispredicts), [`small-refuted/`](small-refuted),
  [`scripts/`](scripts); [`log.md`](log.md) is the working log, kept as written.
- The token traces are not stored: `buster-wf --record FILE.wfr` with the corpora's flags (`scripts/corp.sh`) makes them, and
  `parse-kernels/census.c` and `entropy/opstream.c` read them.
