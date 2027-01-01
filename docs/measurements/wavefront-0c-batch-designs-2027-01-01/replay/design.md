# What a whole function costs once it is predicted

This is a measurement, not a change to the compiler. It is the second experiment of
[buster#4961](https://github.com/buster14a/buster/issues/4961): is the part of function bodies that was never replayed slow because of
mispredictions, or because it is work? There are no `refute-*.md` for it. In `experiment.md`, steps 1, 3 and 5 hold as they stand; the
steps here replace 2, 4 and 6.

## The question

The [record of 21 December](../../wavefront-4961-replay-bound-2026-12-21/README.md) ran simple statements six times in a row. On
`sqlite3.c` the sixth run took 0.42 of the first. That covered 60% of `sqlite3.c`'s body tokens and 20% of `raddbg_main.c`'s: no
declarations, `for`, `switch`, `case`, jumps or function entry and exit. On `sqlite3.c` those cost about 54 cycles a token, and no record says why.

## The method: repeat functions in the source

The old census rolled the engine's state back after each statement. A whole function changes bindings, frame slots, read-only data,
relocations and dozens of fields, and a list of them goes stale. So leave the compiler alone and repeat the function in its input:

    int f(int a) { ... }
    int f__r1(int a) { ... }                  lowered: run 2
    static inline int f__r2(int a) { ... }    never used: read and kept, not lowered

`copies.py IN.i OUT.c K J [GROUP [NAMES]]` writes K copies behind each definition, the first J lowered. All J of one K have the same
length and the same tokens but for that word, so lexer, names, memory plan and tables do the same work. What is left between J - 1 and J
is the lowering of every function once more, right after the same function. Object size still grows with J, so count user cycles or use
a warm engine; cold wall time also holds the output's pages and is useless here.

**The first run.** With GROUP larger than the number of functions, each copy stands behind all the originals, thousands of functions
away. Its cost stands for a first run, and can be had for any set of functions with NAMES.

**Checked on 1 January** on a cloud Xeon with `buster` at `0552739f60`, for `sqlite3.c`, `shell.c` and `lnk.c`:
- With J = 0 the object is the original's, byte for byte (`cmp`): for `sqlite3.c` with K = 1 and 5 and with GROUP over all, for the
  other two with K = 1.
- Each lowered copy has as many bytes of code as its original (`same.py`), but for `main`, which has an implicit `return 0`.
- Functions with `always_inline` aren't copied: 1 of `sqlite3.c`'s 2,608, and 5,308 of `lnk.c`'s 7,806, most of them intrinsics.
- `lnk.c` needs `__alignof` replaced by `__alignof__` after preprocessing (buster#6842).
- `raddbg_main.c` was not tried: its headers in `@rad/local` weren't at hand.

## What the Xeon says

`buster-wf --bench-warm`, lowering and encoder together, `sqlite3.c`, lower quartile of 17 to 19 passes, two cores. It is **not** the 9700X
and not a result:

| | ms for all functions | over the first run |
| --- | ---: | ---: |
| first run (copy behind all originals) | 10.1 | 1 |
| copy 64 functions behind | 8.9 | 0.88 |
| copy 8 functions behind | 7.3 | 0.72 |
| second run, right behind | 6.7 to 7.0 | 0.68 |
| third, fourth, fifth | 6.2, 6.0, 5.9 | 0.61, 0.60, 0.58 |
| sixth | 5.6 | 0.55 |

## Steps on the 9700X

Build `buster-wf` from today's `main` with the flags of `docs/commands/wavefront.md`. Inputs: `sqlite3.c`, `raddbg_main.c` and `lnk.c`,
preprocessed with `clang -E -P` and the flags of `src/buster/tools/dev/corpora.h`; files in `/dev/shm`. NAMES is always the list of
functions in the original's own object, so that nothing is lowered that the original leaves out. Use `--perf-stages 3`: its first pass
has no stage switches, and its stage rows part `FUNC_BODY` from `ENCODE`. Hold the lock for less than two minutes at a time.

1. **Controls.** `cmp` and `same.py` for each input. Compile J = 0 from two copies of the same file: the difference is the noise.
2. **The first run is a first run.** The step from J = 0 to 1 with GROUP over all functions, in `FUNC_BODY`, has to be within 5% of the
   original's own `FUNC_BODY` in a file without copies. If it isn't, find out why before going on: the rest divides by it.
3. **Whole functions.** K = 5, J = 0 to 5: cycles, instructions and mispredictions of runs 2 to 6. Instructions have to be the same in
   each run within 1%; if not, the runs don't do the same work. Repeat J = 4 and 5 with K = 9 to see whether the cost still falls.
4. **Which part.** Put each function's tokens into *simple* (statements that begin with a name, a unary operator, `(`, `if`, `while` or
   `return`: what December replayed) and *other* (all else in the body). Sort the functions by their share of *other* and cut them into
   12 groups of equal tokens. For each group measure the first run (GROUP over all, J = 1) and the sixth (K = 5, J = 5 less J = 4).
5. **Function entry.** The same with every body replaced by `{}`: the cost of a function that holds nothing, first and sixth.
6. **The fit.** For each of the two runs: cycles = a * simple tokens + b * other tokens + entry * functions, with entry from step 5.
   Give intervals from resampled groups. `b6 / b1` is the answer.

## What decides

| `b6 / b1` | meaning | what follows |
| --- | --- | --- |
| 0.5 or less | the unreplayed part is slow because of mispredictions and cold code | declarations and entry are worth a design; price it from step 3's mispredictions |
| 0.7 or more | it is work | no further project on predicting bodies; count its instructions instead |
| between, or an interval that spans both | not decided | report both shares in cycles, and no recommendation |

Also report the bound for any design that only improves prediction: (first run less sixth run) of all functions, in M cycles and as a
share of a cold compile. On `sqlite3.c` bodies take 3.07 of 8.66 ms, so a ratio of 0.5 would bound it at about 18%. It is a bound, not
a forecast: no known mechanism reaches it.

**Written down before the run** (a guess from the two tables above): whole functions 0.50 on `sqlite3.c` and 0.55 on `raddbg_main.c` in
`FUNC_BODY`, and `b6 / b1` near 0.6, which would leave the question open.

## What it can't tell

- A later run also finds its data and code in the first-level caches. Divide the cycles saved by the mispredictions saved: 26 to 35 is
  prediction, and what is above that is caches and fetch.
- The string literals, prototypes and types of a copy are already known, so a little work is missing from runs 2 to 6. The instruction
  counts of step 3 show how much.
- `--perf-stages` compiles the file several times in one process. The first pass of a cold process may mispredict more.
- It says what perfect prediction would be worth, not how to get it.
