# A dispatch skeleton over the engine's body tokens: reading each token's class once saves nothing on Zen 5, and neither does a script of calls (#5725, #5735)

> **Correction, 2026-12-22.** In this skeleton each token's work waits for the two tokens before it, which takes 30 cycles a
> token even with every branch predicted. That hides part of what a mispredict costs, so the cycles below understate the
> differences between the arms; the mispredict counts are unaffected. With independent work the threaded form is 2.1 cycles
> under the cascade on `sqlite3.c`, and the script 6.3 over the threaded form instead of 2.7 to 3.8: both verdicts stand.
> What this record did not measure is one jump for *several* tokens, which does lower the mispredicts. Both are in
> [the body mispredict record](../../wavefront-4961-body-mispredicts-2026-12-22/README.md).

Ryzen 7 9700X, CPU 2, pinned clang 23.1.4, one pass in a fresh process, the median of three processes a row. The stream is
the engine's own kind column of every function body (`buster-wf --record`, buster `e3336c2`): 542,541 tokens of
`sqlite3.c`, 1,444,835 of `raddbg_main.c`, 194,944 of Lua's 33 units. `skel.c` holds all arms.

Each token does the same work in every arm: about 120 instructions with two loads of recent operations, two or three
stores, and a loop over the operators it reduces. Only the choice of the next step differs:

- **a, cascade:** compare-and-branch tests in the lowerer's order (statement start, atom, call, postfix, infix, closers);
- **b, central:** one indirect call on (state, class);
- **c, threaded:** a handler per (state, class), each ending in its own indirect jump (`musttail`, state in registers);
- **d, script:** a generated `call rel32` a token, executed once.

## #5725: no-go

Syntax mispredicts a token (no semantic branch), and cycles a token, at the default placement (`arms.txt`):

| | a, cascade | b, central | c, threaded | the model |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 0.426, 39.7 | 0.406, 38.5 | 0.408, 37.9 | 0.30 to 0.33 |
| `raddbg_main.c` | 0.193, 34.6 | 0.210, 34.7 | 0.205, 33.5 | |
| Lua | 0.328, 37.8 | 0.331, 37.1 | 0.327, 36.4 | |

- The cascade lands inside the issue's validity gate (0.40 to 0.50). The threaded form needed 0.36 or less on
  `sqlite3.c` and 20% under the cascade everywhere: it is 4% under on `sqlite3.c`, level on Lua and 6% over on
  `raddbg_main.c`. Function alignments of 32 and 128 give the same (`placements.txt`: 0.407 and 0.417 on `sqlite3.c`).
- Its 1.1 to 1.8 cycles a token come from executing 15 fewer instructions, not from prediction.
- More training does not help: after five passes over the same stream the cascade misses 0.40 and the threaded form
  0.39. The limit is what the predictor can hold of a 542 K-token stream, not its cold start.
- With a branch on a fact about the name (a quarter of the identifiers) every arm rises by the same 0.09.

So the lowerer's syntax mispredicts are at the hardware's floor for a design that takes a token at a time, whatever the
shape of its dispatch.

## #5735: no-go

`script-sweep.txt`, `sqlite3.c`, against 38.1 to 38.2 cycles a token for the threaded arm of the same run:

| tokens written before they run | buffer | cycles a token | mispredicts | `bp_de_redirect` | `bp_redirects.resync` |
| ---: | --- | ---: | ---: | ---: | ---: |
| 64 | 64 KiB ring | 45.2 | 0.095 | 1.00 | 0.0146 |
| 800 | ring | 43.5 | 0.092 | 0.99 | 0.0005 |
| 2,400 | ring | 42.0 | 0.091 | 0.99 | 0.0003 |
| 12,000 | ring | 41.3 | 0.092 | 0.99 | 0.0004 |
| all | fresh pages, already mapped | 40.8 | 0.090 | 1.02 | 0.0016 |

- The mechanism works as proposed: every call is corrected at decode, one redirect a token, and there are no
  self-modifying-code clears from about 800 tokens ahead on. A dispatch no longer mispredicts.
- It costs more than it saves. A mispredict costs 24.7 cycles here (the slope between the runs with and without random
  semantic branches), so the pass would take 30.4 cycles a token without its dispatch misses. The script takes 10.4 to
  11.6 more, 1.5 of them for the generator: over the 8 the proposal needs, at its 11-cycle abandon line in a ring.
- Where the cycles go: after a decode redirect the handler comes through the decoders. Op-cache misses rise from 2.5 a
  token to 7.9 in a ring and 12.9 in fresh memory, L1I misses from 0.5 to 1.4 and 1.6.
- Break-even needs a dispatch that misses more than 42% of the time and nothing else to steer. Statement starts do (50 to
  73% in V4-B's model), and there are 75 K of them: at most 0.3 to 0.6 M cycles of `sqlite3.c`'s 50 M before the cost of
  parsing ahead. Not worth building.
