# What reading each body token's class once would cost in mispredicts: 0.31 to 0.33 a token against the lowerer's 0.46 (model, not hardware)

Part of [buster#4961](https://github.com/buster14a/buster/issues/4961). A census of `sqlite3.c`'s token stream, run in a
cloud container (2026-12-21). **Counts only: no timing, no hardware counter, no engine change.** Every predictor here
is a software model, and the figure it is compared with is a model too.

**Question.** The body lowerer consumes syntax piecemeal: after an identifier it tests for a call, then for a postfix
operator, then looks the infix operator up, and helpers test the same token again. The records hold that its syntax
mispredicts are fixed by the token stream's entropy. If a lowerer instead learned each token's class through one
predicted transfer per token (a handler per grammar state and class, the next handler chosen by the next token's
class), how many of those transfers would a one-pass predictor miss?

**Answer.** 0.30 to 0.33 misses per body token: 164 K to 176 K on 542,365 body tokens, 169 K to 177 K with the count of
precedence reductions predicted as well. The 39 syntax sites of today's lowerer were simulated at 249.3 K
([V4-B](../wavefront-5484-v4b-stream-entropy-census-2026-12-18/README.md)), 0.46 per body token. Model against model
the gap is 73 K to 80 K mispredicts, 29% to 32% of the syntax share and 20% to 22% of `FUNC_BODY`'s 364.2 K; at Zen 5's
25.6 to 35 cycles each that is 1.9 M to 2.8 M of `sqlite3.c`'s 41.1 M user cycles. It is an upper bound on what
restructuring the consumption of syntax can save, and the 9700X has not measured any of it.

It also sets a floor. The semantic mispredicts (114.9 K in V4-B's split: types, widths, storage classes, register
state) are untouched, so a lowerer that works a token at a time and learns in one pass does not go under about
284 K to 292 K `FUNC_BODY` mispredicts on this unit, 78% to 80% of today's.

## The stream

`scripts/prepare.sh WORKDIR` builds it: the SQLite 3.50.4 amalgamation (`sqlite3.c`, 9,282,866 bytes, SHA-256
`e3f5d6901e7492af4a1fc8c4d745cae84c264942524c3fbfc02b82a5ca8818c8`), `clang -E -P` with the container's headers
(Ubuntu clang 23.1.8, glibc 2.39), then `clang -Xclang -dump-tokens`. The dump is 685,153 lines (SHA-256
`c9577f95731741099683949691bdc960021277d17ce909ff91b63870da75924a`; 7.6 MB, not stored). A function body is a `{` at
depth 0 that follows `)`: 2,554 bodies, 542,365 body tokens.

It matches the engine's own stream:

| | this census | records |
|---|---:|---:|
| body tokens | 542,365 | 542,731 ([replay bound](../wavefront-4961-replay-bound-2026-12-21/README.md), `611c174`) |
| functions | 2,554 | 2,544 |
| kind entropy given 1 / 2 / 4 previous tokens, bits | 2.493 / 1.863 / 1.346 | 2.494 / 1.858 / 1.352 (V4-B) |

Two alphabets: clang's exact kinds (91 in bodies), and 44 classes that merge kinds the lowerer handles through one
table-driven path (binary arithmetic operators, comparisons, compound assignments, type keywords and qualifiers,
`.`/`->`, `&&`/`||`, `!`/`~`, `++`/`--`, string and character literals). Identifiers are one class: whether a name is
a typedef, a local or a function is semantic and stays out of the target.

## Predictors

`scripts/census.py`, output in [out/census.txt](out/census.txt) (deterministic; a few minutes):

- **In sample**, k previous tokens: the plug-in entropy and the miss rate of always guessing each context's most
  frequent successor. Fitted on the stream it scores, so optimistic at long k; it is here to check the stream against
  V4-B.
- **One pass, longest match, unbounded**: predict the most frequent successor seen so far for the longest context that
  has occurred, then update. No table limit.
- **One pass, tagged tables**: nine tables for history lengths 0, 1, 2, 3, 4, 6, 8, 12 and 16 tokens, 256 to 16,384
  entries each, 12-bit tags, the longest hit predicts, a miss allocates one entry in a longer table, 2-bit confidence
  and usefulness counters. A plain TAGE-style target predictor; not a model of Zen 5's.
- **Semantic noise**: the same, with one extra bit per identifier token in the history (fixed per name, set for half
  or a fifth of the names), standing in for the lowerer's binding-class branches between two dispatches.
- **Reductions**: an operator-precedence walk gives, at each infix operator and closer, how many pending operators it
  reduces (0, 1, 2 or 3+); a second set of tables predicts that count from the history and the current class.

## Results

Misses per body token, merged classes (the one-pass rows for exact kinds are within 0.006 of these):

| Predictor | misses / body token | misses |
|---|---:|---:|
| in sample, 4 previous tokens | 0.335 | |
| in sample, 8 previous tokens | 0.226 | |
| one pass, longest match up to 4 | 0.357 | 193,474 |
| one pass, longest match up to 8 | 0.307 | 166,532 |
| one pass, longest match up to 16 | 0.311 | 168,738 |
| tagged tables 9 x 256 | 0.324 | 175,815 |
| tagged tables 9 x 512 | 0.314 | 170,415 |
| tagged tables 9 x 1,024 | 0.308 | 167,275 |
| tagged tables 9 x 4,096 | 0.302 | 163,982 |
| 9 x 512 to 9 x 4,096 with the name bit in history | 0.307 to 0.325 | 166,384 to 176,144 |
| 9 x 512 to 9 x 4,096, next class plus reduction count | 0.313 to 0.325 | 169,490 to 176,509 |
| today's 39 syntax sites, V4-B's simulated trace | 0.459 | 249.3 K |

- Capacity matters little: 2,304 entries reach 0.324 and 36,864 reach 0.302.
- History past eight tokens buys nothing in one pass: the contexts are too many to learn from 542 K tokens.
- The reduction count is nearly determined once the class is known: 185,982 reduce points, 5.5 K to 6.1 K misses.
- Where the tagged tables (9 x 1,024) miss, by previous class:

| after | misses | rate | share of body tokens |
|---|---:|---:|---:|
| identifier | 63,878 | 0.454 | 0.260 |
| `;` | 25,650 | 0.534 | 0.088 |
| `)` | 11,788 | 0.199 | 0.109 |
| `(` | 9,814 | 0.173 | 0.105 |
| `}` | 8,747 | 0.688 | 0.023 |
| `,` | 7,827 | 0.338 | 0.043 |
| `=` | 7,822 | 0.400 | 0.036 |
| `{` | 7,501 | 0.491 | 0.028 |
| number | 5,554 | 0.137 | 0.075 |

  What follows an identifier is 38% of the misses and what starts the next statement (after `;`, `{`, `}`) another 25%.

## Reading it against the records

- V4-B concluded from a first-order Fano bound on statement descriptors, and from a simulated predictor's 49.6% to 73.2%
  miss on statement dispatch, that `FUNC_BODY`'s mispredicts sit on an information floor. That shows a dispatch per
  statement fails (4 to 5 bits per dispatch). Per token the stream carries 1.3 bits given four tokens, and a one-pass
  learner misses 0.31, not 0.46.
- The gap is consistent with the hardware censuses: a third of `FUNC_BODY`'s mispredicts lie in a flat tail of 1,247 to
  2,013 addresses ([#5491's census](../wavefront-5491-fb-semantic-bmiss-census-2026-12-18/README.md)), which is what
  one fact tested at many sites looks like, and no single-site change has cleared 1%.
- It does not revive what was measured and lost. [Kind lookahead](../wavefront-4961-kind-lookahead-2026-12-19/README.md)
  resolves the same branches sooner without changing how many miss; the 41 statement shapes move the misses into one
  dispatch a statement. Neither consumes a token's class once.
- The instruction side is separate: the pushes and spills a handler-per-state form would remove are the ones
  [the data-movement record](../wavefront-5687-data-movement-2026-12-21/README.md) sizes, and they are not counted
  here.

## Limits

- Both sides of the comparison are models. `FUNC_BODY`'s measured total is 364.2 K; its split into 249.3 K syntax and
  114.9 K semantic is V4-B's simulation of 39 sites, and the 164 K to 177 K here is a TAGE-style model over token
  classes. Zen 5's indirect predictor may hold fewer contexts or learn them more slowly than the model, and its history
  also carries every other taken branch of a handler.
- The stream is clang's over glibc 2.39 headers and SQLite 3.50.4, not the engine's kind column over the benchmark's
  `sqlite3.c`. Body tokens differ by 0.07% and the entropies by under 0.01 bit.
- The 44 classes are my reading of which kinds share a path. The exact 91 kinds give the same rates, so the result does
  not hang on the merge.
- The precedence walk is simplified (casts, the conditional operator and declarations are approximated); its term is
  0.011 per token.
- One unit. `raddbg_main.c` spends 42% of `FUNC_BODY`'s uops in the cold C17 helpers
  ([LBR gate](../wavefront-5230-5250-lbr-gate-2026-12-17/README.md)), where this census says nothing.
- A count of mispredicts is not cycles: handlers, their code bytes against the 10.5 KB hot section, and the dispatch's
  own instructions are unmeasured.

## What would settle it

[buster#5725](https://github.com/buster14a/buster/issues/5725): a dispatch skeleton on the 9700X over the engine's real kind column: the same class stream through a compare-and-branch
cascade in today's test order, through one central indirect jump, and through per-state tables with tail calls, each
handler carrying a filler body of the lowerer's size and branch density. The cascade must land near 0.46 for the
skeleton to mean anything; the threaded form at or under 0.36 is a go, at or over 0.42 closes the syntax term for
token-at-a-time designs.

## Files

- [scripts/prepare.sh](scripts/prepare.sh): download, check, preprocess and dump the tokens.
- [scripts/census.py](scripts/census.py): the census; `python3 -I scripts/census.py WORKDIR/kinds.txt`.
- [out/census.txt](out/census.txt): its output for the dump above.
