# A body lowerer that jumps on several tokens at once: built, exact, slower (#5822, 2026-12-22)

Ryzen 7 9700X, CPU 2, pinned clang 23.1.4, buster main `0b259eb` with `-fno-pie` (#5821). Part of
[buster#4961](https://github.com/buster14a/buster/issues/4961). It answers
[buster#5822](https://github.com/buster14a/buster/issues/5822): does Wavefront's function-body stage gain from a lowerer
written around multi-token dispatch, the one mechanism that lowered syntax mispredicts in
[the skeleton](../wavefront-4961-body-mispredicts-2026-12-22/README.md)?

**Answer: no.** The lowerer was written, takes every function of all seven corpora, and emits the same 1,374 objects. It has
6% fewer mispredicts in function bodies on `sqlite3.c` and 5% fewer instructions, and it is slower everywhere: 1.6% in cold
processes on average, 0.9% when both lowerers get the best code layout found. It needs twice the hot code of today's
evaluator, in a stage whose code is already larger than the instruction cache. The issue's gate was a gain of 6% of
`FUNC_BODY` on `sqlite3.c` and 3% on `raddbg_main.c`, and "abandon" below half of that.

**A by-product is worth more than the rewrite was expected to be.** Ordering the blocks inside functions by a profile (LLVM
BOLT) makes *today's* driver 1.3% faster in cold processes: 1.0% on the four corpora the profile did not see, 1.6% on the
three it did. But the profile is worthless after three days of merges. See
[Block order from a profile](#block-order-from-a-profile).

## What was built

[`lowerer/`](lowerer): `c_wavefront_shape.c` and its hook into `c_wavefront_lower.c`. It has not been through the repository's
style or one-return checks.

- A vector pass gives each body token one of 128 shapes: what it is together with the tokens after it (`ID` before `=`,
  `INT` before `) ;`, `ID -> ID` before an operator, a statement start). 64 tokens a step.
- One handler a shape, in continuation-passing form (`preserve_none`, `musttail`), with the evaluator's state in registers and
  a jump of its own at its end. Statements, conditions, `return` values and expressions called from C (arguments,
  initializers, indices) are four contexts, each with its own pair of tables, so a shape such as `ID ;` ends the expression
  and goes on with what its caller does next.
- Calls, declarations, indices and rare constructs use today's helpers, and their expressions come back in through the
  fourth context. The body of a statement expression still goes through today's loop.
- The symbols were chosen by hand, about 90. In the skeleton they miss as rarely as 64 learned ones: 0.297 syntax
  mispredicts a token on `sqlite3.c` against 0.43 in today's order, 0.152 against 0.19 on `raddbg_main.c`.

## Result

`FUNC_BODY`, warm stage counters, mean of three rounds at three placements ([`stages.txt`](stages.txt)):

| | cycles M | instructions M | mispredicts K | L1I misses K | against today's |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c`, today's lowerer | 21.64 | 48.5 | 374 | 206 | |
| new, every handler with its own copy of the steps | 22.64 | 46.1 | 350 | 381 | +4.6% |
| new, shared steps | 22.41 | 46.7 | 354 | 318 | +3.5% |
| new, shared steps, nested expressions too | 22.41 | 46.1 | 352 | 344 | +3.6% |
| `raddbg_main.c`, today's lowerer | 54.87 | 161.2 | 590 | 782 | |
| new, every handler with its own copy of the steps | 57.01 | 160.5 | 558 | 976 | +3.9% |
| new, shared steps | 56.72 | 161.5 | 562 | 927 | +3.4% |
| new, shared steps, nested expressions too | 58.36 | 160.1 | 576 | 1,052 | +6.4% |

Cold processes, new against today's, four fresh copies of each file ([`cold.txt`](cold.txt)):

| | `sqlite3.c` | `shell.c` | `radbin` | `lnk` | Lua | musl | `raddbg` | mean |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| today's code layout | 1.022 | 1.020 | 1.014 | 1.013 | 1.012 | 1.009 | 1.021 | **1.016** |
| both laid out by BOLT | 1.005 | 1.005 | 1.005 | 1.014 | 1.007 | 1.010 | 1.016 | **1.009** |

## Why

**The code it needs.** Cache lines that hold 95% of the evaluator's and statement loop's executed operations
([`code-lines.txt`](code-lines.txt)):

| | today's | new, final |
| --- | ---: | ---: |
| `sqlite3.c` | 75 | 163 |
| `raddbg_main.c` | 71 | 151 |

The whole compiler needs 1,437 lines, 92 KB, for 90% of its operations, and the instruction cache holds 512. Every line more
is a miss more. The reduction step alone takes 36 lines, and the handlers for `ID -> ID` about 32.

**What it costs.** With a mispredict at 26 cycles and an instruction at a sixth, each version's change in cycles leaves 12 to
17 cycles for each extra L1I miss, on `sqlite3.c`, `raddbg_main.c` and `shell.c` alike. So on `sqlite3.c` the final version
saves 0.58 M cycles of mispredicts and 0.41 M of instructions, and pays 1.76 M.

**It could not have passed with free code either.** Without any instruction-cache cost the same counts give 3.9 to 4.8% on
`sqlite3.c` and 1.0 to 1.7% on `raddbg_main.c`, below the gate on both.

**The skeleton promised too much twice.** Its handlers did a fixed, shared 120 instructions of work, so it could not see the
code. And only 22 K of `sqlite3.c`'s mispredicts went, where its rates give 65 to 70 K. The likely reason is that the real
lowerer's branches on values sit between the jumps and in the history they are predicted from; this was not tested.

**A better layout does not rescue it.** With BOLT on both, `FUNC_BODY` is 1.6 to 2.0% slower on `sqlite3.c` and 5.6 to 6.0%
on `raddbg_main.c` ([`layout/stages-both-lowerers.txt`](layout/stages-both-lowerers.txt)).

## Block order from a profile

BOLT 23.1.8 rewrote the finished `buster-wf-cc` from branch records of cold runs (`perf record -j any,u`, about 60 K samples a
corpus) of `radbin_main.c`, Lua and `shell.c`. `sqlite3.c`, `lnk.c`, musl and `raddbg_main.c` were not in the profile. All 1,374
objects are identical. Cold, against the same build at three placements ([`layout/cold.txt`](layout/cold.txt)):

| | `sqlite3.c` | `lnk` | musl | `raddbg` | `radbin` | `shell.c` | Lua | mean |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `main` with `-fno-pie` | 1.002 | 0.988 | 0.978 | 0.989 | 0.988 | 0.990 | 0.974 | **0.987** |
| with the four options of [buster#5819](https://github.com/buster14a/buster/issues/5819) in both | 1.000 | 0.989 | 0.983 | 0.988 | 0.987 | 0.989 | 0.975 | **0.987** |
| the same, profile of all seven, one placement | 0.996 | 0.988 | 0.971 | 0.990 | 0.985 | 0.985 | 0.975 | 0.984 |

- **What pays is the order of the blocks inside functions**: 42 to 44% fewer taken branches. Over four corpora at one placement,
  blocks alone give 0.986, functions alone 0.998, and splitting cold blocks off adds nothing. Four ways to order the blocks
  differ by 0.4% ([`layout/variants.txt`](layout/variants.txt)).
- **`sqlite3.c` stays level** because its mispredicts rise by 2%, most of them in `wf_eval_expr`. Leaving that function as it is
  does not help: they appear elsewhere.
- **A stored profile ages in days.** Today's tree laid out with profiles of older ones, mean of seven corpora at two
  placements ([`layout/ageing.txt`](layout/ageing.txt)):

  | profile taken | merges since | samples in changed functions | time |
  | --- | ---: | ---: | ---: |
  | from the same tree | 0 | 0% | 0.986 |
  | 1 day earlier | 76 | 44% | 0.993 |
  | 3 days earlier | 149 | 80% | 1.000 |
  | 5 days earlier | 242 | 94% | 1.003 |

- **Clang alone gets about 60% of it.** The same records as a text profile for `-fprofile-sample-use`, branch weights only: 0.994,
  where BOLT gives 0.989 on that build ([`layout/clang-only.txt`](layout/clang-only.txt)). It is also about what perfect likelihood
  hints in the source could give. The avoidable taken branches are spread over some 4,300 sites, half of them in 150
  ([`layout/taken-branches.txt`](layout/taken-branches.txt)).
- The earlier study of profile-guided layout
  ([buster#5248](../wavefront-5248-layout-pgo-census-2026-12-17/README.md)) had no BOLT and got 0.6% from clang's instrumented
  profile, with `sqlite3.c` slower.

So it is worth having only if each release build takes its own profile, which is a decision about the build:
[buster#5908](https://github.com/buster14a/buster/issues/5908).

## What not to try again

- Multi-token dispatch for the body lowerer, unless the hot code of the whole stage first falls well below 32 KB.
- Judging a dispatch scheme by a skeleton whose work is shared: count the cache lines its handlers need.
- A table-driven reduction on its own: working out types and operators in the reduction takes 2.4 M of `sqlite3.c`'s 102 M
  instructions and 18 K mispredicts, about 1 M cycles in all, so even half of it is 1% ([`evaluator-regions.txt`](evaluator-regions.txt)).

## Files

- [`lowerer/`](lowerer): the final source, the first version (`.xz`, handlers with their own copies), the hook.
- [`stages.txt`](stages.txt), [`cold.txt`](cold.txt), [`code-lines.txt`](code-lines.txt),
  [`evaluator-regions.txt`](evaluator-regions.txt).
- [`layout/`](layout): BOLT's timings, variants, ageing, the avoidable taken branches by site.
- [`scripts/`](scripts): what ran on the 9700X (`fbstage.sh`, `pair.sh`, `lbr.sh`, `ibswait.sh`, `srcprof.sh`, `flagset.sh`,
  `objid.sh`, `corp.sh`) and in the container (`dobolt.sh`, `doboltcc.sh`, `stalebolt.sh`, the table makers).
