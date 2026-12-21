# A trace miner for the wavefront compiler: what recurring computation is worth, and what can be automated

2026-12-21. buster `da64b94016eb` (main), buster-performance `398f74009120` when the work started. Cloud container,
no 9700X time: every number below is a count or a model, and each says which. Part of
[buster#4961](https://github.com/buster14a/buster/issues/4961).

The question: can an offline system watch the compiler run, find expensive computation that recurs, write a
specialized C or AVX-512 implementation of it, show the two equivalent and price the change, and how much of the
project's by-hand performance work would that replace?

## Result

1. **The observing, pricing and checking can be automated, and are, here.** One traced compile of `sqlite3.c` takes
   20–27 s in a cloud container and yields exact instruction counts per instruction, function, loop and stage, a
   modelled branch predictor's mispredicts per branch, every call's and loop iteration's inputs and outputs, value
   redundancy per load and store, and a cache model. The model's mispredicts are within 1.5–7% of the 9700X's on the
   large units, and its change for a merged pull request ([buster#5515](https://github.com/buster14a/buster/pull/5515))
   has the sign and size of that pull request's 9700X A/B on instructions and mispredicts.
2. **The speedups such a system can find on today's main are small.** Each class of recurring pattern it can price is
   worth at most 0.04–1.4% of `sqlite3.c`'s modelled user cycles before any code is written, the classes overlap, and
   the one kernel taken through every stage (generated, proved on 438 million cases, 1,721 objects identical) was worth
   0.03%. No class approaches the 10% bar of the 2026-12-21 goal review.
3. **The larger use is as a ledger.** Between 2026-12-19 and main the same instrument shows `raddbg_main.c` gaining
   40.7 K mispredicts (3.6%), 24 K of them at one new branch in the identifier table's probe loop, and 15 M
   instructions in spelled-literal decoding; `sqlite3.c` gained 2.75 M instructions (2.9%). Those drifts are larger
   than any pattern the miner can propose a kernel for.

## What exists, by status

| Part | Status |
| --- | --- |
| `tool/valtrace.cpp` (Pin tool), `tool/distill.c` (miner report), `tool/fndiff.c` (ledger of two builds), `harness/` | implemented, run on five units and five builds |
| `tool/synth.c` (kernel generator, class "scan"), its equivalence program | prototype: one loop class, two variants |
| The kernel in `wf_float_init_expr_end_cold` (`synth/candidate.patch`) | experiment, not proposed for merging (0.03%) |
| Tickets handed to a session, the batch gate, promotion of the tools to `buster/tools/wavefront/` | proposed (the experiment below) |
| The cache model's L1I count | implemented, **not** calibrated: direction only (below) |
| Memoizing statements, shapes or macro expansions ([#5318](https://github.com/buster14a/buster/issues/5318), [#5132](https://github.com/buster14a/buster/issues/5132)), the earlier compile path | historical, refuted or deleted; this record's counts agree with their refutations |

## The instrument

`harness/trace.sh UNIT NAME` runs the lean `buster-wf-cc` and then the same driver, with the stage hook on, under Pin
(Intel SDE 9.58.0's kit), with a fixed environment, no address randomization and a fixed command line, and compares
the two objects; every run here passed. The tool keeps, on line:

- per instruction: executions, taken count, mispredicts of a modelled predictor by engine stage (TAGE, 12 tagged tables
  of 2^12 entries, histories 4–640, a 2^14 bimodal table, a tagged indirect predictor), whether its result ever
  varied, rereads of unchanged memory, silent stores;
- per call and per loop iteration ("region invocation"): a hash of its inputs (registers and memory read before
  written, with addresses: "strict"; the loaded non-pointer values in order, without addresses: "content"; its control
  flow alone: "path"), its outputs, and credit for a repeat given to the outermost repeating invocation only, so that
  nested repeats are not counted twice;
- a cache model of Zen 5's L1I, L1D and L2 geometry, LRU, without prefetch or op cache.

`distill` turns one trace into a report (`reports/*.report.tsv`). Cycles are modelled as
`0.19 x instructions + 30 x mispredicts`, the rule that fits every recorded stage row within 4%
(`wavefront-0c` goal review). It leaves out the front end (L1I, op cache), store forwarding and the kernel.

### Calibration against the 9700X's records

| Unit | Instructions (this) | Recorded | Mispredicts (model) | Recorded |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 96.33 M | 95.4–96.1 M at `611c174` | 588–589 K | 596.8 K (`perf stat -r 15`), 636.6 K cold |
| `sqlite3.c`, FUNC_BODY | | | 361.6 K | 361–363 K |
| `sqlite3.c`, LEX | | | 98.2 K | 129.0 K |
| `shell.c` | 30.30 M | | 160.9 K | 161,972 |
| `raddbg_main.c` | 496.0 M | 474 M (other include paths) | 1.183 M | 1.21 M |
| `vfprintf.c` (musl) | 4.05 M | | 23.3 K cold model, 14.8 K after itself | 19,615 back to back |

The recorded rows are from other commits and another clang (23.1.4; here 23.1.8), so this calibrates the model's
size, not its last percent. Two builds of the same source at different paths read 588,076 and 589,313 mispredicts:
the predictor's tables are indexed by address, so **the model's own noise is about 0.2% of mispredicts**, a few
hundred per function.

A/B check, [buster#5515](https://github.com/buster14a/buster/pull/5515) (its parent `a724ab86` against its merge
`c008fbf6`, record `wavefront-5486-warm-be-diet-m13-2026-12-19`, placement p0):

| | 9700X instr. | Model instr. | 9700X mispredicts | Model | 9700X user cycles | Model cycles | L1I 9700X | L1I model |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `raddbg_main.c` | −2.13 M | −1.75 M | −17.8 K | −14.8 K | −2.40 M | −0.78 M | −93.3 K | −307 K |
| `sqlite3.c` | +0.36 M | +0.40 M | −7.5 K | −6.2 K | −0.28 M | −0.11 M | −43.1 K | −3.4 K |

Instructions and mispredicts agree in sign and within about 20%. The two-term model sees a third to 40% of that pull
request's gain in cycles: the rest was front end, which the L1I model gets right in sign and wrong by 3x and 12x. So:
**the instrument can accept or reject a change on instructions and mispredicts; it cannot price code placement**, and
the static limits (`.text.wf_hot_be` at most 10,500 B, `.text.wf_warm_be` at most 28,672 B) and the 9700X stay the
judges of that.

## What recurs, and what it is worth (main, `sqlite3.c`; `raddbg_main.c` in parentheses)

Modelled user cycles: 35.94 M = 18.30 M instructions' + 17.64 M mispredicts' (129.74 M = 94.24 + 35.50). Every
percentage below is of that total. The classes overlap (a hammock inside a memoized call, a reread inside a scalar
loop): **they are not to be summed**; their union is below their sum, and the right-hand column is what is left after
the cost of the information each needs.

| Class | Gross, if it cost nothing | Net of its own costs | Costs counted |
| --- | ---: | ---: | --- |
| Exact recomputation (strict repeats: 8.5% of 2.01 M invocations) | 3.39 M instr. + 10.9 K mispredicts = 2.70% (4.72%) | **0.04%** (0.08%) | key 3 instr./input word + 12, replay 2/output word, insert on a miss, the hit/miss branch's mispredicts x 30 |
| Recomputation on equal content (an upper bound for any key) | 12.8 M instr. + 60.9 K mispredicts, about 12% | **at most 1.10%** (1.60%), nested regions counted twice; best single region 0.39% (0.29%) | the same |
| Hammocks made branch-free (20.4 K of 588 K mispredicts sit at hammocks) | 1.70% | **1.15%** over 223 sites, +1.0 M instr. (0.42%) | the arm run every time and a select; **not** the bytes added to hot sections |
| Tight scalar loops (at most 24 instr., no call) made free | 2.65% of instr. = 1.4% (6.19% = 4.5%) | per loop: see the kernel below | a kernel's fixed cost per call, peeled steps |
| Rereads of unchanged memory, not stack | 3.64% of instr. = 1.9% | unknown: only if the instruction goes | — |
| Silent stores | 2.01% of instr. = 1.0% | unknown | — |
| Results that never varied in the run | 3.81% of instr. = 1.9% | unknown | — |
| Work the same in every process (bakeable start-up) | 0.8–1.1% of instr. | — | measured by matching one process's signatures in another's |

Where the mispredicts are: 85.3% (82.7%) at branches whose arms are far apart (dispatch on token kind and on what an
expression is), 10.1% at loop back-edges, 3.5% at hammocks and diamonds, 1.1% indirect. The top 10 branches hold 22.5%,
the top 100 64.1%, the top 1,000 95.1%.

What-ifs no hardware counter gives (`sqlite3.c`, 589.3 K cold): predictor trained by the same compile first 581.5 K
(−1.3%); trained by `shell.c` 582.9 K (−1.1%); tables a quarter the size 629.9 K (+7%); 4x 561.8 K (−4.4%); 16x
551.8 K (−6.1%). **The mispredicts are the input's entropy, not predictor capacity or cold training**: a predictor 16
times larger removes 6%. For a small unit training matters: `vfprintf.c` 23.4 K cold, 14.8 K after itself (−36%),
21.2 K after `qsort.c` (−9%), 21.1 K after `sqlite3.c` (−10%), so an "after itself" arm flatters a small unit's
mispredicts by about 30% against any real build order.

Why exact reuse nets nothing: the inputs of a region that repeats are 1 to 47 words, the regions that repeat are 40
to 250 instructions, and a key over the inputs costs what it saves. Reuse pays only where the key is already at hand.
Statement- and function-sized regions do not repeat at all (strict or content), which is what #5318 and #5132 found
by hand.

The miner ranked first, on `raddbg_main.c` and blind, `wf_pp_spell_lit_value_cold` (107,876 calls, 15.8 M
instructions, 89% content repeats, 31.7 input words a call): the function that
[buster#5704](https://github.com/buster14a/buster/issues/5704), filed the same day from an IBS census, is about
(its estimate, 105–111 K calls; `sqlite3.c`: 7,168 counted against 6.6–7.0 K estimated). That issue has an owner; the
counts are here for it.

## One kernel through every stage

Ticket: `wf_float_init_expr_end_cold`, a scalar scan over token kinds to the first `,` `}` `;` outside parentheses
(18 instructions an element; `raddbg_main.c` 2,583 calls, 10.7 elements a call, 439,666 instructions, 470
mispredicts).

1. **Synthesis.** `synth scan NAME STOPS OPEN CLOSE` emits the scalar loop, an AVX-512 kernel and the equivalence
   program from the loop's class (`synth/variant_scan.h`): 64 kinds a step, three compare masks, the nesting walked
   over the parenthesis bits only.
2. **Equivalence.** The generated program checks the masks against the scalar tests for all 256 byte values, compares
   kernel and loop on every string of the four classes up to 11 elements across a block boundary at every limit, on
   20 M random arrays and on nestings to depth 300: 438,053,064 cases, equal (`synth/check.log`); a one-token mutant of
   the kernel is caught after 462 cases. Then `harness/parity.sh`: 1,721 objects (sqlite3, shell, Lua, musl,
   c-testsuite, raddbg) byte-identical between the two compilers, 59 units refused by both alike.
3. **Measurement, first variant: rejected.** Instructions in the function 439,666 -> 448,782. The miner had reported
   the loop's trip count wrongly (it counted exits at the back-edge; the loop leaves from its middle), and the scanned
   tokens hold a parenthesis every third element, so walking them one by one is the scalar loop again. Both are now
   read from the trace (`distill` counts entries at the loop's header).
4. **Second variant** (`synth scanp ... 2`, `synth/wf_scan_float_init_end.h`): the depth before all 64 elements at
   once, an exclusive prefix sum in six `vpermb` steps, two elements peeled. Same checks, same parity.

| | Function instr. | Function mispredicts | Whole compile, model |
| --- | ---: | ---: | ---: |
| `raddbg_main.c` | 439,666 -> 315,115 (−28%) | 470 -> 143 | −33.5 K cycles of 129.7 M: **−0.026%** |
| `sqlite3.c` | 63,611 -> 34,519 (−46%) | 290 -> 72 | −12.1 K cycles of 35.9 M: **−0.034%** |

The whole-compile totals moved by −53 K and −10 K model cycles, the difference being mispredicts that moved in
functions the change did not touch (the 0.2% above), and the L1I model reads +4.7 K misses on `sqlite3.c` from the
moved code, which at 4.5 cycles would cancel the gain. **A correct, equivalent, 28–46% leaner kernel in a function
that holds 0.07–0.09% of the compile is worth nothing that any instrument, this one or the 9700X, can see.** The whole
class is bounded the same way: every tight scalar loop made free is 1.4% of `sqlite3.c`.

## The ledger: two days of main

`fndiff` over traces of `a724ab86` (2026-12-19) and main (`reports/drift_*.fndiff.tsv`):

- `sqlite3.c`: 93.57 M -> 96.33 M instructions (+2.9%), 584.6 K -> 588.1 K mispredicts: +0.63 M model cycles (+1.8%).
- `raddbg_main.c`: 505.2 M -> 496.0 M instructions, 1,142.8 K -> 1,183.5 K mispredicts (+3.6%). Inside that:
  `wf_pp_spell_lit_value_cold` +13.8 M instructions and +8.4 K mispredicts with `wf_parse_int_slow_ext` +6.5 M (calls
  16,642 -> 107,876): +4.15 M model cycles, 3.2% of the compile, the subject of #5704; and
  `wf_intern_resolve_t1_mask_cold` +1.8 M instructions and **+26.2 K mispredicts**, of which 24,073 are at one branch,
  the probe loop's set test (`c_wavefront_intern.c:3149`), now executed 82,040 times where the branch after it runs
  50,911 times (about 1.6 probes a lookup; on 2026-12-19 the corresponding branch ran 51,202 times with 4,934
  mispredicts): +1.1 M model cycles, 0.87%. Its cause is not investigated here.

These are model readings of container builds; the instruction counts are exact, the mispredict growth at one branch
is a hundred times the model's noise. Nobody proposed them: the ledger of two traces lists them.

## How much of the by-hand work this replaces

Of December's 126 wavefront records here, 37 are censuses or profiles by name, and most of the rest carry one. What a
session does by hand, and what the instrument does instead:

| Step | Today | With the instrument |
| --- | --- | --- |
| Census: count a pattern over a corpus | a session writes counters or an IBS/LBR script per question, 9700X lock | one trace, every count at once, no lock; **automated** for instruction, mispredict, repeat, redundancy and loop-shape questions |
| Pricing a candidate before writing it | arithmetic from a census | `distill`'s net columns, with the candidate's own costs; **automated** |
| Writing the change | a session | a session, from a ticket; a generator only for narrow classes (one, here); **not automated** |
| Equivalence | `wf_gates`, object parity | the same, plus an exhaustive or bounded check where the change is a pure kernel; **automated** once the kernel is cut out |
| Accept or reject on instructions and mispredicts | 9700X A/B, placements, 1% noise | two traces, 1–2 minutes, exact instructions, 0.2% mispredict noise; **automated** |
| Accept or reject on placement, L1I, op cache, store forwarding, kernel time, wall time | 9700X | 9700X; **not replaced** |
| Finding drift | sweeps of main | `fndiff` per merge; **automated** |
| Deciding what to build (pass boundaries, data layout, the 10% levers) | review | not touched |

So the instrument takes over the counting, the pricing, the first gate and the drift watch, which is most of the hours
and most of the lock time, and none of the ideas. It does not find a large lever because, at this granularity, there
is none: 85% of mispredicts are the input's entropy at dispatch branches, and the instructions that repeat are too
short to key.

## Experiment

**Claim to test:** a batch of small changes, each accepted by the deterministic gate alone, adds up to a gain the
9700X can see, and the model predicts its size. If true, sub-noise changes become decidable and stop costing a locked
A/B each; if false, the gate is not worth keeping.

- **Batch:** the miner's top tickets on main that are not owned elsewhere, at most 12: the type-specifier parse
  (`wf_parse_fast_type_warm`, 14,742 calls, 95.8% content repeats), `wf_fold_int_binop_impl`, the 20 best hammock
  sites outside `.text.wf_hot_be`, reloads of engine fields in `wf_eval_expr` and the constant vectors loaded per call
  in `wf_encode_flush`, the lexer's comment loop (4,967 back-edge mispredicts on `sqlite3.c`), the scan kernels, and
  the interner branch above. #5704's change counts toward the batch when its owner lands it.
- **Gate per ticket** (cloud, under five minutes, no lock): objects identical over the corpus; the kernel check where
  there is a kernel; model cycles down in the changed functions on `sqlite3.c`, `raddbg_main.c`, `shell.c` and a musl
  sample; hot and warm section sizes not larger.
- **Acceptance of the batch** (one 9700X A/B, three placements, the usual arms): `sqlite3.c` and `raddbg_main.c` user
  cycles each down by at least 1.0% at 3 of 3 placements; the 9700X's instruction delta within 10% of the model's and
  its mispredict delta within 30%; no corpus slower by more than 0.3%.
- **Prediction now:** the tickets listed sum to about 0.6–0.8 M model cycles on `sqlite3.c` (1.7–2.2%) and 1.5–2.0 M
  on `raddbg_main.c` (1.2–1.5%) if each delivers its net column; half of that is the expected outcome.
- **Cost:** tickets with source lines and per-call distributions and musl batch tracing, one session-day; the
  changes, two to three session-days; one 9700X hold per placement, about 30 minutes of lock in all.
- **Abandon if** the batch's model sum stays under 1.0% on either unit after 12 tickets (the list is exhausted: stop,
  and keep only the ledger); or the 9700X shows less than half the model's sum or the other sign on any unit (the gate
  does not predict: keep per-change A/Bs); or more than a third of the tickets fail parity or the size limits.

## Not done

No 9700X run: the absolute calibration rests on records from other commits and clang 23.1.4. The cache model has no
prefetcher and no op cache. Only `sqlite3.c`, `shell.c`, `lvm.c`, `raddbg_main.c` and two musl units were traced, not
a musl batch. The memo costs are a model (3 instructions an input word, and so on), not a built memo. Tickets are not
yet emitted as files; the report is the ticket.

## Files

- `tool/`: `valtrace.cpp`, `distill.c`, `fndiff.c`, `synth.c`, `makefile`. `harness/`: `build.sh` (lean and traced
  drivers from a tree), `trace.sh`, `parity.sh`.
- `reports/`: `main_*.report.tsv` and `.summary` (main), `cand_*` (the kernel), `pre5515_*`/`post5515_*`,
  `pr5515_*.fndiff.tsv`, `drift_*.fndiff.tsv`, `cand_*.fndiff.tsv`, the predictor what-ifs (`sq_*`, `vf_*`).
- `synth/`: the generated kernels, `check.c`, `check.log`, `candidate.patch`.
- `provenance.txt`: revisions, toolchain, commands, hashes. Traces (`.sites`, 7 MB a unit) are not kept: `trace.sh`
  remakes them in 20–60 s.
