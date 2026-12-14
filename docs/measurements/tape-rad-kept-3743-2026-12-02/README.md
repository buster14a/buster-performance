# Macros met inside other macros' expansions keep their expansions: the RAD Debugger's units on the 9700X

buster#3743's seventh round, after buster#3943. The macro engine copies an object-like macro's *kept expansion* where its tokens go straight to the tape (`front_engine_kept`), but made none there: a kept expansion came only from a use of the macro in the text. `raddbg_main.c`'s `rd_regs_lit_init_top` holds 55 uses of `rd_regs()`. It is used only inside `rd_cmd`, `rd_push_regs` and `rd_set_autocomp_regs`, whose uses go to the engine because their arguments invoke macros. So each use substituted it and its 55 `rd_regs()` again: 17,416 of the unit's 45,940 substitutions ([census](census/summary.txt)). Now the engine lists an object-like macro it substituted there with none kept this epoch. Once it is done with the text's use (`front_expand_hit`) the expansion is kept, as a use in the text would keep it, and the next use copies it.

**`raddbg_main.c` takes 2.4% fewer user cycles over eight placements and 2.1% less time.** The other units and `sqlite3.c` are the same within 0.1%. Every object is the same bytes.

The units are the frozen bundle of [tape-rad-9700x-2026-12-01](../tape-rad-9700x-2026-12-01/). "Before" (`pr6`) is `main` 1c43124ad with #3943's three commits. Release builds for `znver5`, timed under the 9700X's lock on CPU 2, five rounds at each of eight placements ([`bp-ab.sh`](scripts/bp-ab.sh), summed by [`ab-sweep.py`](scripts/ab-sweep.py)).

## Two parts measured apart

The first form also cleared the names flagged `BUSTER_FRONT_SLOT_CACHED` in an epoch when the epoch ends, so that a name met only by out-of-date expansions ends no later epoch. Each part was measured on its own ([`kept-only.patch`](scripts/kept-only.patch), [`flags-only.patch`](scripts/flags-only.patch), [both](scripts/both.patch); [`measure-epoch.sh`](scripts/measure-epoch.sh), [`measure-ablate.sh`](scripts/measure-ablate.sh)):

| user cycles, eight placements | `pr6` | kept expansions | | flags cleared | | both | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 50.02 M | 50.01 M | -0.0% | 50.18 M | +0.4% | 50.23 M | +0.2% |
| `raddbg_server_main.c` | 57.29 M | 57.36 M | +0.1% | 57.49 M | +0.3% | 57.60 M | +0.5% |
| `radbin_main.c` | 92.17 M | 92.12 M | -0.1% | 91.90 M | -0.1% | 92.08 M | +0.1% |
| `lnk.c` | 109.75 M | 109.66 M | -0.1% | 109.64 M | -0.0% | 109.61 M | -0.1% |
| `raddbg_main.c` | 331.24 M | **323.16 M** | **-2.4%** | 330.41 M | +0.0% | 323.07 M | -2.1% |
| the five | 640.48 M | 632.30 M | -1.3% | 639.63 M | +0.1% | 632.58 M | -1.0% |
| `sqlite3.c` | 68.82 M | 68.87 M | +0.1% | 69.03 M | +0.2% | 68.65 M | +0.4% |

Each column is against its own sweep's `pr6` ([kept](9700x/sweep-kept/summary.txt), [flags](9700x/sweep-flags/summary.txt), [both](9700x/sweep-epoch/summary.txt)); the table's `pr6` column is the kept sweep's. The flags' clearing took nothing off and cost the small units 0.3% to 0.45%, so the pull request keeps the kept expansions alone. Their instructions: `raddbg_main.c` 1,259.1 M to 1,216.0 M (-3.4%); the other units within 0.03 M; `sqlite3.c` -0.03 M. A small unit makes some 70 kept expansions this way and copies them about twice each; `raddbg_main.c` makes 76 and copies them 1,044 times ([census](census/summary.txt)).

## Correctness

- **The objects are the same**: the five units' and `sqlite3.c`'s, plain and `-g`, compiled in a cloud container by the tree before and by the change.
- **`test-tape`'s new program** has `INNER`, an object-like macro met only inside `OUTER`'s expansion, whose uses go to the engine (`OUTER(X(1))`). Its expansion is kept, copied, and made again after `Y`, `X` and `plain_name` are defined, undefined, pushed and popped; `USES_A` and `USES_B` are kept apart. The result is clang 23.1's at `-O0` and `-O2 -fwrapv`, and under its undefined-behaviour sanitizer.
- **The fuzzer** ([`kept_fuzz.py`](scripts/kept_fuzz.py)) writes random units of object-like macros used inside function-like and object-like ones, with `#define`, `#undef`, `push_macro`/`pop_macro` and X-macro redefinitions between the uses, and arguments that invoke macros, which send the uses to the engine. `main` and the change compile each, plain, with `-w` and with `-w -g`: the status, what was printed, the reason for leaving and the object must be the same. That gave 3,200 units with both parts and 2,100 with the kept expansions alone ([outputs](fuzz/)), every one written by the path, none differing. The first form of the fuzzer seldom sent a use to the engine, and it missed a planted fault (below); the arguments that invoke macros were added for that, and a further 2,100 units ran with them.
- **Faults** ([`faults.py`](scripts/faults.py)). For both parts ([log](faults/both-form.txt)): the epoch not ended and a name not flagged were caught by `test-tape` and the fuzzer, and the kept expansion's met macros not checked by `test-tape`. The list not emptied and the kept path tried inside trials too change nothing: an epoch's end finds every cache out of date, and a trial always has a frame. For the kept expansions alone ([log](faults/kept-form.txt)): a stale kept expansion copied was caught by `test-tape`'s new program, then by the aimed fuzzer (71 of 200 units). The met macros not checked was caught by `test-tape`. The wanted expansions never made only gives up the gain.

## A plan's plain uses (the pull request's second commit)

Zydis's tables hold 146,569 uses of `ZYDIS_NOTMIN(x)` (`#define ZYDIS_NOTMIN(x) , x`), each a plan's use (`front_plan_use`): 3.4% of `raddbg_main.c`'s profile and 7.8% of a unit of Zydis alone ([`tiny-plan/kept`](9700x/tiny-plan/kept/zy.report)). The use's checks are for plans that make tokens (a `##`'s) and for arguments that hold tokens of the front's own kinds, and it zeroed its scratch for made tokens each time. A use with neither, which all of these are, now goes to `front_plan_use_plain`: the plan's tokens are counted, the room reserved, and the plan's tokens and the arguments copied. It writes the same tokens `front_plan_use` writes for such a use ([`plan-src.patch`](scripts/plan-src.patch), [`measure-plan.sh`](scripts/measure-plan.sh)).

Against the kept expansions' tree (`kept`), eight placements ([summed](9700x/sweep-plan/summary.txt)):

| | user cycles, `kept` | plain uses | | instructions, `kept` | plain uses |
| --- | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 50.02 M | 50.02 M | -0.0% | 150.5 M | 149.0 M |
| `raddbg_server_main.c` | 57.32 M | 57.27 M | -0.1% | 170.5 M | 168.6 M |
| `radbin_main.c` | 91.92 M | 91.83 M | -0.1% | 294.2 M | 291.0 M |
| `lnk.c` | 109.55 M | 109.43 M | -0.1% | 324.9 M | 320.7 M |
| `raddbg_main.c` | 323.04 M | 321.54 M | **-0.5%** | 1,216.0 M | 1,199.0 M |
| the five | 631.85 M | 630.08 M | -0.3% | | |
| `sqlite3.c` | 68.44 M | 68.43 M | -0.0% | 171.2 M | 170.7 M |

Every unit runs fewer instructions: `raddbg_main.c` 17 M (-1.4%), the other RAD units 1.0% to 1.3%, `sqlite3.c` 0.5 M (-0.3%). The cycles fall less. A unit of Zydis alone (`tiny/zy.c`, one placement, 60 runs: [`kept`](9700x/tiny-plan/kept/zy.stat), [plain uses](9700x/tiny-plan/plan/zy.stat)) takes 85.85 M to 84.74 M user cycles (-1.3%) and 418.6 M to 410.0 M instructions (-2.0%). In its profile `front_plan_use`'s 7.8% became `front_plan_use_plain`'s 4.7%, while `tape_cc_refill`, where the use's dispatch (`front_expand_fast`) is inlined, rose from 4.7% to 6.7% ([annotations](9700x/annotate-zydis/), [`bp-annotate.sh`](scripts/bp-annotate.sh)). The five units' profiles with both commits are in [`profile-plan`](9700x/profile-plan/).

- **The objects are the same**: the five units' and `sqlite3.c`'s, plain and `-g`, before and after.
- **Fuzzers.** The lazy macros' fuzzer ([`macros_fuzz.py`](scripts/macros_fuzz.py)), which writes pastes and arguments of several tokens, ran 1,400 units of `main` (6297a6f08) against the change ([seed 61](fuzz/out-61.txt), [seed 62](fuzz/out-62.txt)), and the kept-expansion fuzzer 600 more ([seed 71](fuzz/out-71.txt)): no difference.
- **Faults** ([`faults_plan.py`](scripts/faults_plan.py), [log](faults/plain-plan.txt)). Plain taken where an argument holds a front kind, plain taken for a plan that makes tokens, an argument one token short, and the invocation not consumed: `test-tape` caught all four. On the first two its run never ended. The generator spun in `tape_cc_pairs_of` on the tokens the faults wrote, and each run was stopped by hand; `test-tape` takes 3.4 s. The kept-expansion fuzzer also caught the last (64 of 120 units).
