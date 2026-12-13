# Front-end rewrite: lever ledger (#4961, opened 2026-12-13)

The owner chose the front-end rewrite toward M2's stage gates on `sqlite3.c`
([claim](https://github.com/buster14a/buster/issues/4961#issuecomment-7670356972)).

| stage | now | gate |
|---|---|---|
| `LEX` | 9.72 M | 4.0 M |
| `INTERN` | 4.66 M | 2.0 M |
| `PP` | 6.84 M | 2.5 M |
| front-end mispredicts | about 300 K | 60 K |

Measured at buster `37bbb96bf` on the 9700X; the stage tables are `stages-k12.txt` and `stages-k12-sqlite3i.txt`.

## What `LEX` spends

- **Token path alone.** On `clang -E -P` output, `sqlite3.i` (2,797,074 bytes, no comments, directives or
  skipped groups), `LEX` is 1.26 M cycles: 0.45 cycles a byte, IPC 4.19, 7.5 K mispredicts.
- **The census** of `sqlite3.c` (9,507,037 bytes): 13,898 directives, 3,596,262 bytes in skipped groups
  (110,221 lines) and 702,361 expanded tokens. The directives by kind:
  - 5,380 `define`, 229 `undef`, 333 `include` or `include_next`;
  - 1,647 `if`, 1,730 `ifdef`, 1,278 `ifndef`, 83 `elif`, 791 `else`, 2,427 `endif`.
- **Earlier lexer counters** (`../counters/counts-sqlite3.txt`, `../counters/x1-special-iterations.txt`):
  - the main loop runs 63,113 iterations of 64 bytes, 28,849 of them special;
  - the block-comment warp runs 6,332 times through 1,909,551 bytes.
- **Profile** (warm, 40 compiles, `cycles:u`), as shares of the compile:
  - `wf_lex_tile_core` 8.2%, hottest at token emission (compresses, the kind permute and the 32-bit position
    stores) and classification;
  - `wf_warp_inactive_if` 2.8%, its 128-byte loop;
  - `wf_handle_directive` 2.1%, the dispatch and the next-line scan;
  - `wf_try_eval_if_flat` 0.9%, `wf_is_macro_defined` 0.4%.

## Levers

Unit costs are in-pipeline. Budgets sum to about 3.7 M against the 4.0 M gate; no single lever reaches it.

| lever | now | unit now | budget | unit budget | kernel alone | verdict | stop rule |
|---|---|---|---|---|---|---|---|
| L-skip: skipped groups (`wf_warp_inactive_if`) | ~1.5 M | 0.42 c/B over 3.6 MB | 0.4 M | 0.11 c/B | to build | open | kernel alone above 0.15 c/B on `sqlite3.c`'s skipped ranges: refuted |
| L-dir: directive visits (dispatch, `#if` evaluation, `defined`) | ~1.6 M | ~115 c a visit | 0.8 M | 60 c a visit | to build | open | kernel above 80 c a visit: refuted |
| L-cmt: comments and other specials in the main loop | ~2.8 M | ~97 c a special iteration | 0.6 M | ~20 c | X1 (masks carried in the loop) refuted | open: a pass that finds comment and string ranges first, then the loop jumps them | pass above 0.1 c/B, or instructions rising |
| L-tok: plain token path | ~1.3 M | 0.45 c/B | 1.3 M | hold | none | hold | none |

## Rules

- **Scoring.** A change is scored on `LEX` + `INTERN` + `PP` and the front-end mispredicts, with `FUNC_BODY`
  and `ENCODE` as the untouched control. Work moved from one front-end stage to another earns nothing.
- **Before keeping a change:**
  - objects identical;
  - `wf_gates` 9/9;
  - the tile sweep (`tests/wavefront/values/check.sh`) and the preamble fixtures pass;
  - musl batch equals single in three orders;
  - paired cold time is not worse at three placements.
- **Paper first.** Each candidate's inner step is written and its instructions counted before it is built.
  At today's 21.7 M instructions, 4.0 M cycles needs IPC 5.4, so `LEX` needs about a third fewer
  instructions, not only fewer branches.

## Verdicts

None yet.
