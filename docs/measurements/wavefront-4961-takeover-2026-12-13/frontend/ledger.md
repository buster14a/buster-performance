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
| L-skip: skipped groups (`wf_warp_inactive_if`) | ~1.5 M | 0.42 c/B over 3.6 MB | 0.4 M | 0.11 c/B | today's warp alone 0.29 c/B; event-at-a-time candidate 0.40 c/B | candidate refuted (mispredicts) | kernel alone above 0.15 c/B on `sqlite3.c`'s skipped ranges: refuted |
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

### L-skip, the event-at-a-time warp: refuted (`skip-kernel/`)

- **The replay.** A dump of every `wf_warp_inactive_if` call of a `sqlite3.c` compile (`warp-dump.patch`) holds
  2,644 calls over 3,596,262 skipped bytes, with each call's bytes, its end and its 58 `#elif` results.
  `skipk.c` replays it through a kernel and checks every end against the recorded one. `gen_ref.py` turns
  today's warp into a byte-only copy for the reference.
- **The reference alone** (200 passes, warm in cache): 1.04 M cycles a pass, 0.29 cycles a byte, 4.14 M
  instructions (147 per 128-byte block), 1.9 K mispredicts. In the pipeline the warp costs about 1.5 M;
  the rest is cache misses on 2,644 runs that average 1.36 KB.
- **The blocks** of 128 bytes in skipped groups: 47.6% hold neither `#` nor `/`, 33.9% hold `/` only and
  18.4% a `#` (9,609 at line starts).
- **The candidate** (`cand_warp.inc`): outside comments, an OR of the `#` and `/` masks; each event handled
  alone; block comments jumped by a search for `*/`.
  - It matches all 2,644 ends.
  - It retires 1.87 M instructions a pass (−55%), but takes 15.2 K mispredicts against 1.9 K and costs 1.45 M
    cycles (+40%).
- **Why:** with events in about half of the blocks, a branch on a block's emptiness or on an event's kind
  mispredicts at nearly the 2p(1−p) maximum. The reference updates comment state with mask arithmetic and
  branches only on `#` (18%). A cheaper warp keeps that shape and cuts its instructions.

### L-skip, software prefetch in the warp: refuted

- **The test.** `_mm_prefetch` 512 B or 1 KB ahead, at entry and in the 128-byte loop, built with
  `-DBUSTER_WF_WARP_PREFETCH`.
- **The result.** `LEX` reads 9.742 and 9.743 M without it, 9.824 and 9.736 M at 512 B, and 9.690 and 9.759 M at
  1 KB (`--perf-stages`, two interleaved rounds). That is within noise.
- **What it means.** The warp's in-pipeline excess over the kernel alone (about 0.46 M) is not memory latency.
  The replay repeats identical data 200 times, so the predictor learns it there: the harness's mispredict
  counts are a lower bound, not a forecast.

## Directive cost by kind (`directives/`, measured 2026-12-13 at `37bbb96bf`)

- **The method.** A timing copy of the lexer (`directive-timing.patch`) takes `rdtsc` around each directive, with
  the warp's own time taken out. Five cold `sqlite3.c` compiles on the 9700X, pinned to core 2.
  - One TSC tick is 1.461 core cycles: 2.000 G `cycles:u` over 1.369 G ticks on a chain of dependent adds.
  - The counts match the census: 1,647 `if`, 3,008 `ifdef` and `ifndef`, 5,380 `define`, 333 `include`,
    229 `undef`.
- **The whole lexer**, in cycles per compile:
  - the main loop's own time is 4.33 M;
  - directives cost 6.06 M, including include system calls, with the warp taken out;
  - the warp costs 1.56 M over 2,644 calls.

| kind | visits | cycles each | total | note |
|---|---|---|---|---|
| `#include` | 333 | 5,730 | 1.91 M | wall time with system calls: 171 first includes take 1.70 M, 162 repeats 0.21 M |
| `#if` | 1,647 | ~880 | 1.45 M | 1,350 simple at ~420 plus ~65 dispatch; 280 fall back to the general evaluator at ~2,600 |
| `#define` with an integer | 2,739 | ~210 | 0.57 M | the call that registers it: 117 the first time, 61 when repeated |
| `#define` with a body | 2,029 | ~270 | 0.55 M | |
| `#ifdef`, `#ifndef` | 3,007 | ~97 | 0.29 M | |
| `#endif` | 2,358 | ~46 | 0.11 M | |
| empty `#define` | 579 | ~145 | 0.08 M | |
| `#undef` | 229 | ~255 | 0.06 M | |
| stop before a `#define` or `#include` | 795 | ~56 | 0.04 M | |
| `#else`, `#elif` | 414 | ~100 | 0.04 M | |
| outside the per-directive loop | 6,522 calls | ~136 | 0.89 M | includes the first source read after each warp |

**`#if` in detail:**

- **The simple evaluator** (`wf_try_eval_if_flat`) costs 422 cycles on its first run and 218 when the same
  line is run again at once. Half of the first run is cache misses on the macro tables.
- **The general evaluator** (`wf_pp_eval_if_cold`) runs 290 times. Its 680 K cycles split into:
  - lexing the line: 205 K, about 70 cycles a token;
  - rewriting `defined` and `__has_*` queries: 146 K, of which the six `__has_include` probes take 68 K;
  - macro expansion: 200 K;
  - the second query rewrite: 31 K;
  - evaluation: 96 K.
- **The shapes that fall back:**
  - `__GLIBC_USE (X)`: 135, ~1,320 cycles each;
  - `__GNUC_PREREQ (a, b)`, alone or with `__glibc_*`: 73;
  - macros whose value is another name or an expression, such as `__TIMESIZE == 64`,
    `__BYTE_ORDER == __LITTLE_ENDIAN` and `GCC_VERSION>=5004000`: 41;
  - values with a suffix: 13;
  - `__has_include`: 6;
  - `?:`: 4.
- **Repeats.** The 1,630 evaluated lines hold only 644 distinct texts; the 855 repeats cost 0.37 M.

**What it changes.** The ledger's L-dir row (1.6 M) was about half the user cost of directives: `#if` alone is 1.45 M,
the defines 1.2 M, and `#ifdef`/`#endif` 0.4 M.

### `LEX` split in the gate's units (`directives/substages.patch`, `stages-substages-sqlite3.txt`)

- **The method.** Five temporary sub-stages in `--perf-stages`, warm, five reps:
  - `L.DIR`, the directive handler;
  - `L.WARP`, the warp;
  - `L.IF_FLAT`, `wf_try_eval_if_flat`;
  - `L.IF_COLD`, `wf_pp_eval_if_cold`;
  - `L.INCLUDE`, `wf_pp_handle_include_cold`.
- **Every rep sees the same work.** The calls are exact multiples of one compile's counts across 21 compiles,
  so header replay does not hide the glibc fallbacks.
- **The switch cost.** Each extra stage switch costs about 94 cycles and 145 instructions in user mode. That is
  the difference against the stage table without the sub-stages: 2.16 M cycles over 22,954 extra
  transitions. The figures below take it out, half for each side of a switch. Corrected, they add up to 9.72 M,
  the stage table's `LEX`.

| part of `LEX` | cycles | instructions | mispredicts (raw) | per visit |
|---|---|---|---|---|
| main loop | ~4.5 M | ~10.4 M | 67.7 K | |
| directive handler, its own | ~2.27 M | ~4.34 M | 49.7 K | 6,522 calls: ~350 cycles, 7.6 mispredicts |
| warp | ~1.45 M | ~3.98 M | 19.9 K | 2,644 calls |
| `#if`, simple evaluator | ~0.69 M | ~1.33 M | 13.7 K | 1,688 evaluations: ~410 cycles, ~790 instructions |
| `#if`, general evaluator | ~0.62 M | ~1.26 M | 9.6 K | 290 evaluations: ~2,130 cycles, ~4,350 instructions |
| include, user part | ~0.18 M | ~0.47 M | 2.4 K | 333 |

What it says:

- `#if` costs 1.31 M, through instructions more than cache misses: the simple evaluator spends about 20
  instructions per character.
- The directive handler's own 2.27 M covers dispatch, define registration, `#ifdef` lookups and line scans. It
  mispredicts at 7.6 a visit.

### L-skip, lean warps in today's shape: refuted (`skip-kernel/cand2_warp.inc`, `cand3_warp.inc`, `skipk2.c`)

Both candidates find comment boundaries with masks that look behind:

- an open is marked at its `*`, and a close or `//` at its second byte;
- the previous block's last bytes are carried in, so no scalar lookahead loads are needed;
- an open and a close that share a byte show up as adjacent events, and take the exact path;
- a slow block is resolved by one pass over its events in order.

Both match all 2,644 recorded ends. On the 9700X, 200 passes, per pass:

| warp | cycles | instructions | mispredicts |
|---|---|---|---|
| today's | 1.04 M | 4.14 M | 1.7 to 2.1 K |
| `cand2`: a separate find-`*/` loop inside comments | 1.43 M | 3.95 M | 11.6 to 12.0 K |
| `cand3`: one branch-free path, state in registers | 1.05 M | 4.46 M | 1.2 K |

**Why:**

- **`cand2`.** Comments in skipped groups are short: 4,506 entries average two blocks each. Both the branch
  into the comment loop and the loop's exit flip nearly every time.
- **`cand3`.** The plain block compiles to about 95 instructions, as today's warp does. Shifting in the carries
  and finding the last open and close over 128 bits cost what the lookahead loads cost.
- **What is left.** About 40% of the instructions are in blocks with a `#`: 4,750 slow blocks and 8,316
  directive checks.

**Verdict.** This shape has reached its floor at about 0.29 cycles a byte alone. Reaching the 0.11 budget
needs a different algorithm, such as one index of comment and directive positions shared with the main
loop (lever L-cmt), not a tighter warp.

### L-dir, `#if` evaluation: below its gates, not kept (`if-eval/`)

Three builds, each checked for correctness before it was timed.

**1. 64-byte scans in the simple evaluator** (whitespace runs, short-circuit skips, identifier ends).

- Objects are identical over all 1,592 units.
- `LEX` loses 0.29 M instructions but only about 0.05 M cycles, within noise.

**2. A token-based evaluator replacing it** (`token-evaluator-pp.patch`): the line becomes tokens, macros are
expanded (object-like and function-like, `##` between names), and the result is evaluated with
`wf_pp_eval_apply_cold`.

- An oracle build ran the general evaluator beside it on every accepted line of all 1,592 units:
  0 mismatches over 399,872 evaluations.
- On `sqlite3.c` only 70 lines a compile fell back, against 290.
- It was still slower: `LEX` went up 0.1 to 0.35 M across versions.
  - Every token pays for the tokenizer's dispatch, a copy and a parser step.
  - A synthetic `#if !defined(A) && !defined(B) && !defined(C)` cost about 1,800 instructions more per line
    than the old character-level evaluator.

**3. A hybrid** (`hybrid.patch`): the old evaluator stays the only line evaluator, and only a macro name that is
not a plain integer is expanded alone (with its call). The expansion is taken only when it is atomic: one number,
or a prefix operator or parenthesized expression over the whole expansion. That keeps C's precedence. A lazily
stored macro whose body is a plain integer uses the value it already carries (`BUSTER_WF_MAC_HAS_INT`).

- **Correctness:**
  - the oracle found 0 mismatches over 400,528 evaluations in 1,592 units;
  - objects are identical;
  - `shapes.c`, 66 lines, matches clang;
  - `sqlite3.c` falls back 46 times a compile, against 290.
- **Cost:**

  | | cycles | instructions | mispredicts |
  |---|---|---|---|
  | `#if`, sub-stages: today | 1.31 M | 2.88 M | 23.3 K |
  | `#if`, sub-stages: hybrid | 1.07 M | 2.40 M | 17.1 K |
  | `LEX` (`--perf-stages`, two interleaved rounds): `k12` | 9.70 to 9.72 M | 21.72 M | 137.3 to 137.9 K |
  | `LEX` (`--perf-stages`, two interleaved rounds): hybrid | 9.51 M | 21.31 M | 131.5 to 131.7 K |

  The sub-stage rows have the stage switches taken out (switch counts are equal in both builds).

**Verdict.** It is correct and cheaper, but below both gates:

- `#if` costs 18% less per line, not half;
- `LEX` is down 0.20 M, not 0.3 M.

By the keep rules it is reverted; the patch and its oracle (`mkoracle.py`, `oracle-run.sh`) stay here. What
remains of `#if` is the simple evaluator itself: about 520 cycles and 1,270 instructions a line, about half of it
lookups of macro names.

### Side finding: start-up frame registration (measured, not a front-end stage)

- **The cost.** In every process of the static driver, crtbegin's `frame_dummy` registers `.eh_frame`, and libgcc
  then classifies every FDE: `register_pc_range_for_object` → `classify_object_over_fdes`, about 1,600 FDEs, most of
  them libc's.
- **The fix tested.** Linking with `-Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info` and no-op
  wrappers. The compiler never unwinds, and an unwinder would still find FDEs through `.eh_frame_hdr`.
- **The result.** It saves 183 K instructions, 30 to 50 K user cycles and about 0.03 ms of task-clock a process. An
  empty compile goes from 0.26 to 0.23 ms; `sqlite3.c`'s object is identical.
- **Where it matters.** About 0.1% of a `sqlite3.c` compile, but a few percent of a small unit compiled in its own
  process.
- **Landed** as buster `fa6b6f7b5`: no-op wrappers in `wf_cc.c`, and the flags in the guide's build lines and
  `wf_gates`' build gate. Receipts are in `../9700x/frame-registration/`.
  - Objects are identical for all 1,592 units.
  - Paired cold `sqlite3.c`, 31 rounds, gives median ratios of 0.9968, 0.9947 and 0.9951 at three placements.
  - Compiled one process per unit, c-testsuite's 220 units go from 43.18 to 41.62 ms and 500 empty units from
    45.38 to 41.02 ms.
  - `perf stat` on `sqlite3.c` (15 runs, three rounds): task-clock goes from 10.32–10.43 to 10.28–10.30 ms, with 5
    fewer page faults.
