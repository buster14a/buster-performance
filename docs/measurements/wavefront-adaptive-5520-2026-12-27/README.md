# Which functions should Wavefront optimize?

**Keep the current -O2 policy.** Restricting full optimization to
functions with visible repetition and small helpers buys compile time,
but every rule in the [original experiment](PLAN.md) loses over 1% on
at least one whole program. A more conservative rule passes that screen
on a newer main. Its compile saving is too small to distinguish from
variation between rounds and its executables are larger.

This answers one part of [Buster #5520](https://github.com/buster14a/buster/issues/5520).
I used the [December 27 whole-program suite](../wavefront-opt-whole-6092-2026-12-27/)
from #6092 and rebuilt stock Buster in both comparisons. The earlier
scoreboard used a different revision. Clang -O2 supplies the expected
outputs here. All ratios below use the corresponding stock Buster -O2
as the denominator.

## Measured frontier

The two costs are elapsed time to compile all C sources to objects and
elapsed time to run the generated programs. Lower is better on both.
An arm is on the frontier if no other choice is at least as good on both
and strictly better on one. I give each of the six programs equal weight
in both geometric means. Code size is a separate diagnostic.

![Program runtime versus build time. The 352-token point is closest to stock among the adaptive frontier points.](frontier.svg)

[First comparison](results.tsv) at [e03e5b4b8](https://github.com/buster14a/buster/commit/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f),
sorted by build time. The last column excludes p0 as a policy choice.

| Arm | Build | Run | .text | Worst run | Frontier |
| --- | ---: | ---: | ---: | ---: | --- |
| o0 · stock -O0 | 0.4667 | 1.3973 | 1.2612 | 1.7541 | yes |
| p1 · repeat or protected | 0.8957 | 1.1411 | 1.0373 | 1.3521 | yes |
| none · -O2 -fno-inline | 0.9333 | 1.1115 | 0.9377 | 1.3810 | yes |
| p2 · also ≤64 | 0.9401 | 1.0726 | 1.0564 | 1.1531 | yes |
| o1 · stock -O1 | 0.9486 | 1.0599 | 0.9343 | 1.1478 | yes |
| p3 · also ≤160 | 0.9696 | 1.0226 | 1.0468 | 1.0655 | yes |
| p4 · also ≤352 | 0.9856 | 1.0100 | 1.0257 | 1.0344 | yes |
| p5 · restrict inlining | 0.9939 | 1.0323 | 0.9898 | 1.1086 | no |
| p0 · features only | 0.9985 | 0.9992 | 1.0000 | 1.0027 | control |
| main · stock -O2 | 1.0000 | 1.0000 | 1.0000 | 1.0000 | yes |

Both p3 and p4 beat p5 on both axes. With **all** points included,
p0 displaces main. Yet p0 produced the very same 61 verified objects
and 48 executables and executed 0.16% more compiler instructions
(geometric mean of per-program ratios). Its 0.08% apparent runtime win
measures noise. The endpoints and tiny differences deserve caution.

### Generated program time relative to stock -O2

| Arm | SQLite | Lua | bzip2 | zlib | radbin | radlink |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| main (ms) | 270.64 | 217.94 | 67.52 | 99.18 | 143.77 | 465.86 |
| o0 | 1.4389 | 1.4344 | 1.3474 | 1.0521 | 1.7541 | 1.4502 |
| o1 | 1.0473 | 1.0626 | 0.9988 | 1.0009 | 1.1478 | 1.1102 |
| none | 1.1272 | 1.0654 | 1.0000 | 1.0009 | 1.3810 | 1.1361 |
| p0 | 1.0012 | 0.9959 | 0.9989 | 1.0002 | 0.9963 | 1.0027 |
| p1 | 1.2117 | 1.1714 | 0.9986 | 1.0024 | 1.3521 | 1.1491 |
| p2 | 1.1060 | 1.1280 | 1.0000 | 1.0034 | 1.1531 | 1.0548 |
| p3 | 1.0655 | 1.0275 | 0.9962 | 1.0013 | 1.0074 | 1.0396 |
| p4 | 1.0344 | 1.0082 | 0.9975 | 1.0015 | 1.0074 | 1.0116 |
| p5 | 1.0343 | 1.0115 | 1.0000 | 1.0019 | 1.1086 | 1.0414 |

The aggressive p1 rule saves 10.43% building and costs 14.11% running.
The compression programs barely move under p1, while radbin loses 35.21%.
At p4, build time falls 1.44% and runtime rises 1.005%. Omitting any
one layout puts the runtime loss between 0.89% and 1.19%. SQLite alone
rules this out. It saves 0.80 ms building (38.75 to 37.95 ms), then
costs 9.30 ms on **one** run, with 5.2% more retired user instructions.
Every layout loses at least 2.4% on SQLite. Even the much smaller
1.16% radlink loss pushes a second program over the screen.

## What changes in a function

[The experiment](policy.patch) makes the decision at capture time in
`wf_opt_store_tokens` and the existing per-function eligibility test.
In the 64-token copy loop, OR three masked vector compares for `for`,
`while` (including `do`) and `goto`. This favors dispatch loops and
also protects forward jumps. Check potential direct builtins with the
existing identifier mask, the next token and a name check on matching
lanes until a reason to keep the body is found. The body length is
already available. There is no extra body traversal, profile, IR
construction for the decision or workload-specific input.

* **p0** collects the same features and keeps -O2 everywhere.
* **p1** keeps the normal path for a repeat marker, `always_inline` or
  a direct builtin-family call. Other bodies take the existing -O0
  route used by the function bisector. All ordinary compatibility
  checks remain in force.
* **p2, p3, p4** also keep bodies of at most 64, 160 or 352 tokens
  respectively. The endpoints are one vector and the ordinary inliner's
  candidate limit.
* **p5** keeps full optimization but allows discretionary inlining
  only in callers with a repeat marker. Required expansions retain
  their normal checks.

The original versions are pinned in the [plan](PLAN.md) and its
[correction before timing](https://github.com/buster14a/buster-performance/commit/647f466037db7517bca5be3850af5c35320a9e3b).
Lua exposed a real constraint. Optimized headers used
`__builtin_constant_p` in a body the plain path could not lower.
I added the direct-call guard and a [vector boundary test](checks/boundary.c).
All six modes passed that test, and the patched compiler passed
[13 capture groups](checks/opt_test.log) and [25 IR groups](checks/ir.log).
These are experimental switches. The guard covers the observed case
and does not prove that the two paths support every combination of
headers, attributes and builtins. Strict mode checks selected functions.
The intentional -O0 bodies are outside that guarantee.

### What the compiler emitted

The [function reader](census.c) records 19,305 captured definitions,
including repeated headers and unused functions. Of the 3,819 standalone
optimized bodies in p0, 1,541 have the marker. They account for 1,157,591
of 1,496,204 tokens (77%). Only 12 more are protected by p1. Counting
functions alone overstates the available savings.

| Arm | Verified optimized | Plain | No standalone body | Tokens in plain bodies |
| --- | ---: | ---: | ---: | ---: |
| p0 | 3,819 | 0 | 15,486 | 0 |
| p1 | 1,737 | 3,931 | 13,637 | 424,382 |
| p2 | 3,083 | 1,835 | 14,387 | 356,412 |
| p3 | 3,707 | 679 | 14,919 | 239,208 |
| p4 | 3,876 | 177 | 15,252 | 125,688 |
| p5 | 4,787 | 0 | 14,518 | 0 |

Skipping work changes inlining and which out-of-line copies survive.
For example, p4 actually optimizes 57 **more** standalone bodies than
p0. An absent body can still contribute instructions to a caller.
[SQLite](data/st.functions) keeps `sqlite3VdbeExec` in every arm.
Even p4 demotes `sqlite3GetVarint`, `sqlite3MemCompare` and
`sqlite3VdbeSerialGet`. A helper with no local loop can run on every
iteration in its caller. The aggregate measurements cannot attribute
a regression to any single helper.

## Conservative follow-up

After inspecting initial results including SQLite and RAD, I tried
moving the cutoff to 1,023. This preserves the medium-sized helpers
above and still skips large, apparently straight-line functions. This
is an exploratory choice, with the same workloads and fresh measurements.
Both drivers were rebuilt at [560d650c9](https://github.com/buster14a/buster/commit/560d650c9f636f49f7e87ac10687f62c8c5779d1).
Stock generated the same 60 objects and the same timestamp-normalized
radlink object as in the first comparison. I used the new stock timings
throughout this section.

| Program | Plain bodies | Build ratio | Run ratio | Run range across layouts |
| --- | ---: | ---: | ---: | ---: |
| SQLite | 3 | 0.9967 | 1.0029 | 1.0009–1.0047 |
| Lua | 1 | 1.0079 | 0.9973 | 0.9851–1.0054 |
| bzip2 | 0 | 1.0066 | 0.9990 | 0.9966–1.0010 |
| zlib | 2 | 1.0000 | 0.9999 | 0.9897–1.0083 |
| radbin | 8 | 0.9846 | 1.0051 | 0.9960–1.0233 |
| radlink | 4 | 0.9909 | 1.0063 | 0.9835–1.0314 |

Only 18 standalone bodies (47,497 tokens) took the plain path. Twelve
belong to RAD, including two copies of `cv2r_rdi_reg_code_from_cv_reg_code`.
The eight bzip2 executables matched stock byte for byte. Across programs,
compilation took **0.997765×**, runtime **1.001742×**, and .text
**1.007613×**. Both choices are nondominated on those first two point
estimates. Dropping one compile round at a time gives 0.994631–1.000780,
which includes parity. Dropping one layout gives 1.001166–1.002151
for runtime. The largest program mean loss is 0.63% on radlink, with
a 3.14% loss in one layout. See the [second comparison](follow/results.tsv),
where p4 is the reused switch for this rule.

## Checks and limitations

Both comparisons used benchpress's Ryzen 7 9700X under the exclusive
lock on CPU 2. Ten interleaved rounds per arm each compile 61 translation
units in fresh processes. Sum per program within each round and take
the median. This includes driver startup and object output. Linking is
outside the timer. The fixed [SQLite compile budget](BUDGET.md) is a
separate test with different headers and target.

For execution, take the median of four rounds per layout. Sum the five
Lua script medians before averaging geometrically over eight layout
pairs (padding and object order). Every run checked SQLite's verification
hash, the corresponding Lua stdout, compression stream, RDI file or
radlink EXE, PDB and RDI against the reference as appropriate. Reference
streams also round-tripped. The two comparisons cover 6,100 + 1,220
compilations and 3,200 + 640 checked executions. I verified optimized
bodies outside timing and compared objects from verification against the
final timed round, allowing for radlink's recorded build date and time.

[Reproduction instructions](REPRODUCE.md) cover the inputs, patches,
driver hashes, checks and raw records. [frontier.c](frontier.c) rejects
missing or duplicate samples and event coverage below 99.5%. The first
table in each TSV includes milliseconds, layout extrema, .text bytes
and user cycles, instructions, branches and misses. The second gives
ratios, the worst program, leave-one-out ranges, SQLite object costs
and the two rankings. These ranges describe sensitivity, with no
confidence level implied.

The 1% per-program runtime screen was chosen for this experiment.
The layouts vary the generated programs. Each compiler had one placement.
There is no compiler placement qualification, `wf_bench --sweep` result
or proposed default change here. A next test could reuse known call
edges from loop sites to protect repeatedly invoked helpers, then measure
whether the remaining work pays for even that extra bookkeeping.
