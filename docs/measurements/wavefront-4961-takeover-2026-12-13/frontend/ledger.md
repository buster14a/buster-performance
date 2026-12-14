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
| L-skip: skipped groups (`wf_warp_inactive_if`) | ~1.45 M (sub-stage) | 0.40 c/B over 3.6 MB | 0.4 M | 0.11 c/B | today's warp alone 0.29 c/B; event-at-a-time 0.40; lean in-shape 0.40 and 0.29 | refuted: the in-shape floor is today's warp | kernel alone above 0.15 c/B on `sqlite3.c`'s skipped ranges: refuted |
| L-dir: directives (handler ~2.27 M, `#if` ~1.31 M, include user part ~0.18 M) | ~3.76 M (sub-stages) | handler ~350 c and 7.6 mispredicts a visit; `#if` ~776 c a line | 0.8 M | 60 c a visit | `#if` hybrid: −18% a line, `LEX` −0.20 M | `#if` hybrid below its gates, reverted; handler open | kernel above 80 c a visit: refuted |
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
  | `#if`, sub-stages: today | 1.31 M | 2.59 M | 23.3 K |
  | `#if`, sub-stages: hybrid | 1.07 M | 2.15 M | 17.1 K |
  | `LEX` (`--perf-stages`, two interleaved rounds): `k12` | 9.70 to 9.72 M | 21.72 M | 137.3 to 137.9 K |
  | `LEX` (`--perf-stages`, two interleaved rounds): hybrid | 9.51 M | 21.31 M | 131.5 to 131.7 K |

  The sub-stage rows have the stage switches taken out, about 94 cycles and 145 instructions per visit. The visits
  are each build's own: 1,688 + 290 today, 1,688 + 46 hybrid. The runs' transitions differ, 34,758 against 34,270 an
  iteration. The mispredict column is raw.

**Verdict.** It is correct and cheaper, but below both gates:

- `#if` costs 18% less per line, not half;
- `LEX` is down 0.20 M, not 0.3 M.

By the keep rules it is reverted; the patch and its oracle (`mkoracle.py`, `oracle-run.sh`) stay here.

**Before a revival.** Every check above ran one process per unit, and two things were never run:

- batch equals single, where header replay and the preamble pool reuse the dependency records an evaluation writes;
- a header whose `#if` flips between the units of a batch, for each shape the hybrid takes, with a planted fault
  (a dropped record) that proves the check fires. What
remains of `#if` is the simple evaluator itself: about 520 cycles and 1,270 instructions a line, about half of it
lookups of macro names.

### Side finding: start-up frame registration (measured, not a front-end stage)

- **The cost.** In every process of the static driver, crtbegin's `frame_dummy` registers `.eh_frame`, and libgcc
  then classifies every FDE: `register_pc_range_for_object` → `classify_object_over_fdes`, about 1,600 FDEs, most of
  them libc's.
- **The fix tested.** Linking with `-Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info` and no-op
  wrappers. The compiler never unwinds, and an unwinder would still find FDEs through `.eh_frame_hdr`.
- **The result.** It saves 183 K instructions a process: an empty compile goes from 2.954 M to 2.772 M by `perf stat`.
  Wall time saved is 6 to 9 µs a process: the per-process lists below give 6.0 to 7.3 µs in one order and 7.1 to 8.7 µs
  in the other. An earlier "0.03 ms" came from task-clock rounded to two decimals and was wrong. `sqlite3.c`'s
  object is identical.
- **The unwinder still works.** `_Unwind_Backtrace` in a static test program (`../9700x/frame-registration/unwind-check.c`)
  walks 6 frames with the wrap and without it: FDEs are found through `.eh_frame_hdr`.
- **Where it matters.** About 0.1% of a `sqlite3.c` compile, but a few percent of a small unit compiled in its own
  process.
- **Landed** as buster `fa6b6f7b5`: no-op wrappers in `wf_cc.c`, and the flags in the guide's build lines and
  `wf_gates`' build gate. Receipts are in `../9700x/frame-registration/`.
  - Objects are identical for all 1,592 units.
  - **Cold `sqlite3.c`: not worse.** Paired over 31 rounds, the median ratios are 0.9968, 0.9947 and 0.9951 at three
    placements, but every upper quartile is above 1.0. With the order reversed (`krows-wrap-first.txt`) the task-clocks
    are equal within noise, and there are 5 fewer page faults.
  - **Compiled one process per unit:**

    | list | first order (`k12` first) | reversed (`krows-wrap-first.txt`) |
    |---|---|---|
    | c-testsuite's 220 units | 43.18 → 41.62 ms | 43.15 → 41.82 ms |
    | 500 empty units | 45.38 → 41.02 ms | 44.59 → 40.93 ms |
  - **Objects:** `fixcmp-k12-wrap.txt`; musl batches in given and reverse order are identical to `k12`'s.
  - **For later A/Bs:** benchpress's `build.sh` and `build-cc.sh` do not pass `--wrap`, and the `k12` baselines lack
    it. Build both arms with `build-cc2.sh`.

### Where the directive handler and the warp mispredict (`directives/lbrmisp-dir-warp.txt`)

Branch records (`perf record -b`, 40 compiles), by the mispredicted branch's source line:

- **The handler:**
  - the blank-line loop after each directive, `c_wavefront_lex.c:1846`, the largest single source;
  - the dispatch `switch (d2)`, 1601;
  - the space check after `#`, 1587;
  - `#ifdef`/`#ifndef`'s third byte, 1746.
- **The warp:**
  - the `#`-block branch, 727;
  - the directive-candidate tests, 864 and 869;
  - the event loop, 825;
  - the half-0 hit, 763;
  - the plain-path test, 734.

### What the shared index would have to close (arithmetic for the next phase)

- **Fixed costs.** The plain token path is 1.3 M on preprocessed text. An index pass over all 9.5 MB at L-cmt's stop
  rule of 0.1 cycles a byte costs 0.95 M.
- **What is left.** Against the 4.0 M gate, that leaves about 1.75 M for everything else in `LEX`.
- **What it must cover.** Directives (handler 2.27 M, `#if` 1.31 M, include 0.18 M) cost 3.76 M today, and this
  phase took 18% off `#if` alone.
- **The conclusion.** The index can pay only if directive handling also drops by about half, in addition to the main
  loop's specials and the warp moving onto the index. Whether to fund that phase is the owner's call.

### After the owner's direction: throughput first

The owner asked to focus on throughput rather than on added correctness work.

- **Re-landed: the `#if` hybrid** (buster `e5cdfa78c`). Objects are identical for all 1,592 units and `wf_gates` is
  9/9. `LEX` goes from 9.75 to 9.46 M cycles, with 6 K fewer mispredicts.
- **Refuted, reverted.**

  | change | result |
  |---|---|
  | `PP`: prefetch the table entries of the next two macro stops in a 64-token window (27,209 stops a compile) | `PP` 6.85 → 6.98–7.00 M, +0.36 M instructions, +6.5 K mispredicts from the new branches. The stops are not bound by lookup latency. |
  | `LEX`: the blank-line and indent runs after a directive from one 64-byte mask scan instead of byte loops | 3.6 to 4.3 K fewer mispredicts but +0.19 M instructions; `LEX` +0.02 to +0.12 M |
- **Where `FUNC_BODY` (27 M, 475 K mispredicts) mispredicts most** (branch records, `wf_lower_function_body_fast` and
  the expression code): the statement dispatch (`c_wavefront_lower.c:10627`, identifier statements; `:10869`,
  `if`/`while`) and the expression parser's identifier test (`:5558`). These are dispatch decisions with no cheap
  branch-free form.

### `INTERN`: larger identifier caches (refuted, reverted)

- **Where it starts.** `sqlite3.c` interns 267,420 identifiers a compile; 93.5% hit the T1 caches, so about 17,400
  miss.
- **Warm effect.** Doubling T1M (9 to 24 bytes) or T1S (1 to 8 bytes), or both, raises the hit rate to 94.0–94.4%
  and cuts warm `INTERN` by 0.12–0.29 M, `LEX` by up to 0.12 M and `PP` by up to 0.10 M (`--perf-stages`).
- **Wall time.** Neither survives:
  - Cold `sqlite3.c` loses 0.2 to 0.6% (paired), since zeroing the larger tables costs about what the misses saved.
  - A version that enlarges the caches only for batches of 256 or more units, timed against a build with the same
    link line, reads 1.0021 on musl's 1,336-unit batch, with objects identical.
  - An earlier 0.991 came from binaries built with different flags.
- **The rest of the misses** are mostly first sightings of an identifier, which no cache size removes.

### L-dir, the directive handler at `931c5d5a8`: refuted for incremental work (`directives-2/`)

The owner chose the handler after the PP profile. At the head it is unchanged: 2.25 M cycles, 4.36 M instructions and
48.8 K mispredicts over 6,522 calls, after the switch correction.

- **The dispatch is at its entropy floor; the tail is not, but its mask-step forms lose.**
  - The dispatch keeps about 6.9 K misses given the previous kind (2.07 bits). Its line scales to about 6 to 8.5 K
    of the 48.8 K.
  - Given the directive's kind and the blank lines after it, the tests after a directive could keep about 6.8 K.
    Their lines scale to about 12 to 19 K.
  - Every mask-step form tried gave back the misses it saved.
- **Registration is a cache miss on a new name's T1 slot.** 89% of defines are a name's first sighting. Probe
  chains are short: 1.26 sets a call, no growth. A first integer registration costs 80 ticks against 42 when
  repeated. The whole integer registration is about 0.25 M cycles, about 0.15 M of it the first touch.
- **The tail as one mask step, again.** The same result as the earlier entry above: fewer mispredicts, but `LEX`
  +0.05 to +0.27 M. I had missed that entry.
- **Verdict.** The incremental levers add up to about 0.3–0.5 M, far from the 80-cycles-a-visit stop rule against 345
  now. What is left is the shared index, which is the owner's call.

