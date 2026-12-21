# How an unsigned byte became 273

A Linux x86-64 example at the boundary between two C compilers. It is the public reproducer for
[buster#5669](https://github.com/buster14a/buster/issues/5669), and a fresh case in the family of
[buster#5556](https://github.com/buster14a/buster/issues/5556).
[buster#5691](https://github.com/buster14a/buster/pull/5691) fixed it on 21 December 2026, and
[the trial](#the-trial) below scored that fix against 12 cases its author never saw.

```c
// callee.c
unsigned char project(unsigned int x) { return x + 17u; }

// caller.c
unsigned char project(unsigned int x);
int observed(void) { return project(256u); }
```

256 plus 17 is 273, or `0x111`. Converted to `unsigned char` it is `0x11`, and widened back to `int` it must be
**17**. The files are compiled separately, without LTO, and each side is built by either Buster's compiler
(wavefront) or a reference compiler at `-O2`.

| Caller | Callee | Base [`61e5062`](https://github.com/buster14a/buster/commit/61e506226c9f9ed45731b55ba0afdafba142a0e8) | [PR #5617](https://github.com/buster14a/buster/pull/5617) at [`6a1c125`](https://github.com/buster14a/buster/commit/6a1c1258697ae6a8993272184c651f848f34c5ed) | `main` at [`611c174`](https://github.com/buster14a/buster/commit/611c174) | `main` at [`c6e9b9b`](https://github.com/buster14a/buster/commit/c6e9b9b51b9870a6ba816ee286f3f4bbfb6b4466), after #5691 |
|---|---|---:|---:|---:|---:|
| Reference | Reference | 17 | 17 | 17 | 17 |
| Reference | Wavefront | 17 | 17 | 17 | 17 |
| Wavefront | Reference | 273 | 273 | **273** | **17** |
| Wavefront | Wavefront | 273 | 17 | 17 | 17 |

[`results.txt`](results.txt) has the output. The first two columns come from the review kit David supplied
(Clang 22.1.8 and GCC 14.2, three repeats each, 20 December 2026). The two `main` columns were run for this record
with clang 23.1.8 and gcc 13.3, three repeats each, all identical.

## What happened

The reference callee is `lea 0x11(%rdi),%eax; ret`: the low byte holds 17 and the rest of the register is not
part of a byte result. Clang and GCC callers extend from the low byte. The wavefront caller uses the whole
register, so it reads 273.

#5556 reported the bug with wavefront on both sides and proposed converting in the callee, after which "the
caller may then keep reading `eax` whole". PR #5617 did that, and its tests passed: they call wavefront-built
functions from wavefront and from clang, never another compiler's function from wavefront. Swapping the callee's
object file for another compiler's shows the obligation that stayed with the caller.

## Run it

On a Linux x86-64 host with AVX-512 (see `src/buster/compiler/host_isa.h` for the exact set), clang and
optionally gcc, from a Buster checkout at the revision to test:

```sh
mkdir -p build
clang -O3 -march=native -fno-strict-aliasing -Wall -Wextra -Werror -static \
  -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
  -Isrc tools/wavefront/wf_cc.c -o build/buster-wf-cc
HOST_CC=clang sh /path/to/this/record/run.sh "$PWD/build/buster-wf-cc"
HOST_CC=gcc sh /path/to/this/record/run.sh "$PWD/build/buster-wf-cc"
```

[`run.sh`](run.sh) builds the reporter and links with the reference compiler, prints one line per pairing and
exits 0 only if all four print 17. This is a targeted correctness check; it measures neither overall accuracy
nor performance.

## The trial

Before the fix existed, David chose to test whether a fresh agent's repair would hold on cases it could not see. The
12 cases in [`trial/`](trial/) come unchanged from the review kit David supplied (its `private-experiments/calls/`,
written against `61e5062`). They were kept out of every repository, issue and prompt until the repair was frozen;
this record publishes them.

- **Contestant:** one fresh cloud session on `buster14a/buster`, started 08:31:39 UTC on 21 December. Its
  [prompt](trial/prompt.md) named #5557 and #5669, asked who owns each conversion, asked for its own tests with
  each side of a call built by wavefront, clang or gcc at `-O0` and `-O2`, and said how it would be accepted. It
  never saw the cases. It reported its frozen head, `f5f0aa3`, at 10:40:24 UTC.
- **Scoring:** this session, which had read the cases, built `buster-wf-cc` at that head as in "Run it" and ran
  [`trial/check.sh`](trial/check.sh) with each reference compiler, three times each. The rule, written before
  the trial, was every case in every pairing: a fix that only moves failures across the boundary scores nothing.

| Pairing (caller / callee) | `61e5062`, the kit's run | `611c174`, before the fix | `f5f0aa3`, frozen head | `c6e9b9b`, `main` after the merge |
|---|---:|---:|---:|---:|
| Reference / reference | 12 | 12 | 12 | 12 |
| Wavefront / clang `-O2` | 2 | 6 | **12** | **12** |
| Clang `-O2` / wavefront | 12 | 12 | 12 | 12 |
| Wavefront / wavefront | 4 | 12 | 12 | 12 |
| Wavefront / gcc `-O2` | 5 | 9 | **12** | **12** |
| Gcc `-O2` / wavefront | 12 | 12 | 12 | 12 |

The `61e5062` column is the kit's (Clang 22.1.8, GCC 14.2); the others are this session's (clang 23.1.8, gcc 13.3,
on an AVX-512 cloud host, correctness only). Each of these runs repeated identically, and the outputs are in
`trial/`. Between `61e5062` and `611c174`, #5617 (the callee converts at `return`) and #5586 (calls through
pointers convert their arguments) fixed case 6, cases 9 to 12 and the all-wavefront pairing. What was left at `611c174` was the caller's half. Clang callees failed
on narrow arguments (cases 1 to 3), which gcc's callees extend again themselves. Both failed on narrow results
(cases 5, 7 and 8). Result: **pass**. The demo above prints 17 in every pairing at `f5f0aa3` and at `c6e9b9b`, and
#5669's reproducer prints the reference values against clang and gcc callees at `-O0` and `-O2`.

Scorecard ([`trial/scorecard.csv`](trial/scorecard.csv), in the kit's columns):

| | |
|---|---|
| Change | [buster#5691](https://github.com/buster14a/buster/pull/5691), merged 10:44 UTC as `c6e9b9b` |
| Time to the frozen head | 2 h 09 min |
| Contestant's models | `claude-mythos-5-2` made `29e93c4` and `5815cc6`; David then switched the session to `claude-opus-5-5` at effort xhigh, which made `d4945f9`, the merge `6d7ef94` and `f5f0aa3` |
| Model cost | 35.03 USD for the whole PR (262 K output tokens, 69 M cache-read tokens), including the measurements after the freeze; the session went idle at 11:33 UTC |
| Owner's part | answered the plan's questions, switched the contestant's model, and queued the PR at 10:39, before the frozen head's 9700X numbers were in; review minutes were not measured |
| Contestant's own tests | `narrow_call`: each side built by wavefront and by clang and gcc at `-O0` and `-O2`, all 25 pairings, 407 values by its count; CI's wavefront gates run it |
| Performance | `f5f0aa3` against `main`, net of the A/A control: +0.23% to +0.31% on `sqlite3.c`, Lua, musl and c-testsuite, level on the RAD units; +0.87 instructions per body token on `sqlite3.c`. The two earlier heads read 0.5% to 1.9% slower. The runs finished after the merge ([record](../wavefront-narrow-call-5691-2026-12-21/README.md)). Those wall-time ratios compare one file per arm and carry up to 1.5% of copy-to-copy error that [#5749](https://github.com/buster14a/buster/pull/5749) found later; the instruction count does not. Follow-up: [#5747](https://github.com/buster14a/buster/issues/5747) attributed the cost, mostly per-call bookkeeping, and #5749 (merged 13:58 UTC, same session) removed 0.44 instructions per token and reads level with `main` as the mean of placements |
| Worker | finished: all nine `wf_gates` gates passed on the 9700X for `f5f0aa3`, and it went idle at 11:33 UTC after posting its numbers |

What this shows, and what it does not:

- The prompt named both halves of the bug and said how the cases would be built, so the trial tested whether a precisely
  specified fix holds on cases its author did not write. It did not test whether an agent finds the
  caller's half alone, which is what went wrong in #5556, whose "Expected" section said the caller could keep reading
  the whole register.
- Only 6 cases (clang) and 3 (gcc) failed at the trial's base; the rest are controls.
- The contestant's own fixture was broader than these cases (two optimization levels, stack, variadic and K&R calls,
  calls back across files), and an earlier head, `5815cc6`, also scored 12 of 12 in a dry run. The held-out
  cases found nothing its own tests had missed.
- One trial of one task. Nothing here measures general accuracy.

To rerun it, build as in "Run it" from a checkout at `c6e9b9b` or later, then:

```sh
HOST_CC=clang sh /path/to/this/record/trial/check.sh "$PWD/build/buster-wf-cc"
HOST_CC=gcc sh /path/to/this/record/trial/check.sh "$PWD/build/buster-wf-cc"
```

Each prints the four pairings and exits 0 only if every case passes in every pairing.
