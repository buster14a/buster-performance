# #4961: the body stage (`FUNC_BODY`) on `sqlite3.c`

All runs are on the 9700X under the host lock, pinned to core 2, at buster
`e5cdfa78c` (pull request #4982's head), built with the benchmark clang and
`-march=znver5`.

## Step 1: where the stage's cycles go

### Cost split

From `stages-bd0b.txt`, which ran `--perf-stages` with two measurement-only passes (`scripts/pass4.patch`, not on
the branch). The figures are per compile. A slot is one of the 8 dispatch slots a cycle has.

| stage | cycles | retiring | bad speculation | front end | back end | decoder ops | op-cache miss rate |
|---|---|---|---|---|---|---|---|
| `LEX` | 9.49 M | 26.0% | 17.8% | 42.5% | 14.0% | 7.5% | 14.4% |
| `INTERN` | 4.63 M | 42.1% | 11.7% | 27.0% | 19.0% | 8.3% | 11.8% |
| `PP` | 6.88 M | 23.7% | 16.9% | 42.4% | 17.3% | 8.8% | 15.9% |
| `FUNC_BODY` | 27.14 M | 19.0% | 10.3% | **68.3%** | 2.2% | **31.3%** | **38.5%** |

How each column is computed:

- **Bad speculation** is dispatched ops minus retired ops, from `de_src_op_disp.all` and `ex_ret_ops`.
- **Front end** and **back end** are empty dispatch slots, from `de_no_dispatch_per_slot`.
- **Decoder ops** is the share of dispatched ops that came from the x86 decoders (`de_src_op_disp.x86_decoder`)
  instead of the op cache.

**The body stage has two front-end costs:**

1. **Mispredicts.** There are 481 K a compile. Each costs its wrong-path slots plus the refill.
2. **Op-cache capacity.** A third of the stage's ops come through the decoders, four times the other stages' share.

**Where the hot code goes.** IBS op samples below, binned in 64-byte lines, show the lowering code's hot footprint:

| share of samples | code |
|---|---|
| 50% | 9.5 KB |
| 80% | 30.8 KB |
| 90% | 46.8 KB |

`LEX`'s and `INTERN`'s 90% each fit in about 6.5 KB.

**The footprint is spread out.** It covers about 30 functions:

| function | hot code |
|---|---|
| `wf_lower_function_body_fast` | 4.5 KB |
| `wf_lower_expr_complex` | 3.7 KB |
| `wf_emit_branch_clause` | 2.6 KB |
| `wf_emit_binop_slow` | 2.2 KB |
| `wf_lower_tile` | 2.1 KB |
| `wf_emit_call_expr` | 2.0 KB |

No inlined helper's copies add up to more than 1.7% of the samples.

### Mispredicts by site (IBS)

**Why IBS.** Branch records (`perf record -b`) hold only taken branches, so they miss branches mispredicted as taken
that fell through. This run used IBS op sampling instead (`scripts/ibsmisp.sh`):

- The binary is a `-g` copy of the production driver.
- There were 2,000 compiles, sampled every 200,000 dispatched ops.
- That gave 1,005,375 op samples, of which 157,529 were branches and 8,203 mispredicted branches.
- One mispredicted sample is about 100 mispredicts a compile.

`scripts/ibsagg.py` groups the samples by function and by source line (`ibs-bd0-agg.txt`; the raw counts for each
address are in `ibs-bd0.txt.xz`).

**Where they fall.**

- The lowering code (`c_wavefront_lower.c`) has 59.5% of all mispredicts.
- `wf_lower_function_body_fast` alone has 16.6%, and `wf_lower_expr_complex` 10.0%.
- After them the tail is long: `wf_emit_call_expr` 5.4%, `wf_emit_branch_clause` 2.9%, `wf_lower_expr_short` 2.0%,
  and 30 more functions at 0.5% to 2% each.

**The statement dispatch is the largest single group: about 850 samples, or 85 K mispredicts a compile.** clang
compiles the `if` chain on the first token's kind into a tree of compares:

| first test | executions a compile | taken | mispredicted |
|---|---|---|---|
| `k == WF_TOK_IDENT` | 74.8 K | 66% | 32% (23.8 K) |
| `KW_INT` | 48.6 K | 94% | 7% (3.4 K) |
| `RBRACE` | 43.0 K | 73% | 21% (9.0 K) |

The `if`/`while`/`return` compares at `:10869` mispredict 15 K times. The assignment test in the identifier arm
(`:10653`) mispredicts 6.5 K times.

**Other sites.** Each site below is 0.8 to 1.0% of all mispredicts:

- the `)` candidate loop of `wf_find_rparen_depth`, `:505`;
- the shape test in `wf_lower_expr_short`, `:3572`;
- the block end, `:10844`;
- `wf_emit_load_lval`, `:2137`;
- `wf_next_bit_inbounds`, `:454`;
- the atom tests in `wf_lower_expr_complex`, `:5557` and `:5558`.

### Statement census

From `census-bd0.txt`, made with a counting copy (`scripts/census.patch`). `sqlite3.c` has 74,243 statements.

| arm | count | share |
|---|---|---|
| identifier first | 27,113 | 36.5% |
| `}` | 12,500 | 16.8% |
| `if`/`while` | 11,088 | 14.9% |
| other, out of line | 9,939 | 13.4% |
| `(` | 5,841 | 7.9% |
| `return` | 4,232 | 5.7% |
| `;` | 2,239 | 3.0% |
| `int x =` | 1,291 | 1.7% |

The identifier arm splits further:

| identifier statement | count |
|---|---|
| call | 6,980 |
| other | 6,378 |
| assignment to a stack local | 4,875 |
| typedef declaration | 4,248 |
| assignment to a register local | 2,619 |
| `p->f =` | 1,585 |

**The next statement's class is nearly independent of the last one's.**

- Over the eight classes, the marginal entropy is 2.54 bits, and given the previous class it is 2.34 bits.
- Guessing the likeliest successor is right 38.3% of the time. Always guessing the commonest class is right 36.5%.
- So dispatching on the statement class is unpredictable whatever form the branch takes. The compare tree pays
  about 0.76 mispredicts a statement (565 samples, 56.5 K a compile). An estimate for a single indirect jump,
  predicted no better than the likeliest successor: it would mispredict about 60% of the time and save about 10 to
  15 K of those.

### What the front-end split rules out

- **Size flags.** The `-Os` probe (`stages/st-bd0-Os-*.txt`) leaves `FUNC_BODY` at 46.90 M instructions, against
  46.99 M at `-O3`. Its decoder share stays at 31%: the always-inline lowering code does not shrink under the flag.
  The profile-guided build (X4, in the takeover record) cut the stage's op-cache misses by only 2%. Neither size
  flags nor block order fix the footprint.
- **Resteers.** `bp_l2_btb_correct` is 213–315 K a compile and `bp_de_redirect` 17–24 K. At a few cycles each, they
  are a small part.
- **Placement noise.** Code placement alone moves `FUNC_BODY` by 0.3 M cycles and 10 K mispredicts at the same
  instructions (`stages/st-bd0-O3-p*.txt`). A change worth less than that is decided on instructions and
  mispredicts, not cycles.
- **Interference from the other stages is real but bounded.** With clang's preprocessed `sqlite3.i` as input,
  `LEX` and `PP` nearly vanish (`stages/st-bd0-i.txt`).
  - `FUNC_BODY` then reads 25.73 M cycles and 446 K mispredicts at the same 47.01 M instructions.
  - Its op-cache miss rate stays at 37.8%.
  - So the other stages' code costs `FUNC_BODY` about 1.4 M cycles, mostly in predictor state. The op-cache
    misses are the stage's own.

## Step 2: the mispredict sites

**2b, the `)` search** (`rparen-2b.patch`, `stages/st-bd1-*.txt`). This was one masked 64-byte compare of the paren
depths, ANDed with the `)` bits, in place of the candidate loop. Objects were identical on all 1,592 units.

| pad | cycles, head → 2b | mispredicts, head → 2b |
|---|---|---|
| 0 | 27.265 → 27.361 M | 484.4 → 468.8 K |
| 1,040 | 27.081 → 26.978 M | 474.9 → 475.8 K |
| 2,096 | 26.961 → 26.916 M | 478.2 → 472.9 K |

Mispredicts fell 6.7 K on average and instructions rose 71 K. Cycles fell 0.017 M on average, inside the
placement noise, so 2b was **reverted**.

**2a, the statement switch: not built.** The census bounds it at 10–15 K mispredicts, about 0.2 M cycles, below
the 0.3 M stop rule.

**The stop rule is met.** 2a to 2c together are capped near 0.3–0.5 M of the stage's 27 M, because each top site
is a split between two large arms and costs its entropy in any form.

## The tile size: kept, default 24,576 → 49,152 expanded tokens

Each tile runs `LEX`/`INTERN`/`PP` before the lowering stages. Fewer, larger tiles mean fewer switches, at the cost
of a larger working set. The engine must emit identical objects at every tile target, and `wf_gates`' `tile` gate
checks 4,096, 24,576 and 49,152.

**Warm, by tile target** (`stages/st-bd0-t*.txt`, `sqlite3.c`, cycles for the whole compile):

| tile target | 12,288 | 24,576 | 49,152 | 98,304 | 196,608 |
|---|---|---|---|---|---|
| cycles | 52.13 M | 51.72 M | 51.34 M | 51.29 M | 51.07 M |

**Cold, same binary, the flag set at run time** (so code placement is the same in every arm). The ratios are
medians of the per-round ratio to the default arm in the same run.

| unit | 49,152 | later tiles 98,304, first 24,576 (measurement knob, `scripts/tilegrow.patch`) |
|---|---|---|
| `sqlite3.c`, pad 0 | 0.9828, 0.9843, 0.9917, 0.9921, 0.9875, 0.9943 | 0.9887, 0.9945, 0.9943 |
| `sqlite3.c`, pad 1,040 | 0.9919, 0.9919 | 0.9875 |
| `sqlite3.c`, pad 2,096 | 0.9881, 0.9828 | 0.9883 |
| `shell.c` | 0.9916 | 0.9924 |
| RAD `raddbg_main.c` | 0.9952 | 1.0030 |
| `syn_macros_heavy.c` | 1.0015, 1.0019 | 1.0059, 1.0055 |
| Lua, one process (33 units) | 1.0081, 1.0045, 1.0021, 1.0024, 1.0035 | 1.0000, 1.0001 |
| musl, one process (1,336 units) | 0.9987 | unchanged by construction |
| c-testsuite, one process | 0.9992 | unchanged by construction |

**Reading the table.**

- In the Lua run with duplicate arms, a second default arm read 0.9965, so batch noise is about ±0.35%.
- The pool is not involved: its report shows `no_block=33` for Lua at both targets.
- Growing only the later tiles, at 49,152 (`pair-grow2.raw`, `pair-pol-*.raw`), gave 1.0009, 0.9898 and 0.9980.

**Verdict: 49,152.** Over the three placements it gives:

- `sqlite3.c` 1.2% faster on average, `shell.c` 0.8% and `raddbg_main.c` 0.5%;
- Lua's one-process batch 0.3 to 0.6% slower;
- musl and c-testsuite unchanged.

The grow policy spares Lua but costs RAD and the macro-heavy file.

**Checks on the change** (buster `c_wavefront.c`):

- objects identical on all 1,592 units (`tile/fixcmp-bd2.txt`);
- `wf_gates` all pass (`tile/bd2-gates.txt`).

**Across binaries.** The changed binary against head at three placements (`tile/pair-bd2.raw`, where the arms'
code placement differs) reads 1.0027, 0.9953 and 0.9835, a mean of 0.994.
