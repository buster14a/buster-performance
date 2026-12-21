# A payoff model for vectorization proposals, fitted to the SIMD records and scored on held-out ones (2026-12-21)

Part of [buster#4961](https://github.com/buster14a/buster/issues/4961). Strict `0C` single-core compile throughput.
No engine change: a dataset of measured rows from the records, a fit, a validation on records the fit never saw, one
input census run in a cloud container, and predictions written down before anything is built.

Revisions read: buster `da64b94016ebf1955bc159c2084f91431dac440a`, buster-performance
`398f74009120a3d57822fafc90c2a373207d22b0` (both `origin/main` on 2026-12-21).

## Result

1. **Counters price cycles.** `Δcycles = a·Δinstructions + P·Δmispredicts`, with `a` = 0.12 for branch-free
   straight-line instructions, 0.185 for ordinary engine code, and `P` = 35 cycles, fitted on engine A/B rows recorded
   up to 12-18, predicts the 61 rows of the nine experiments recorded 12-19..21: the sign is right on 40 of the 41
   rows that are outside their placement noise, and 56 of 61 are within max(2σ, 30%) once L1I and L2 misses are priced
   at fixed hardware figures. Pricing every instruction at the engine's IPC gets 36 of 41 and 41 of 61.
2. **One mispredict is worth 100 to 300 branch-free instructions** (`P / a`: 103 from the pooled fit, 292 from the
   engine fit). Every rejected guard in the records sits far on the wrong side of that rate and every accepted
   unconditional kernel on the right side.
3. **A guard's mispredicts can be predicted from the input alone.** A cold two-bit counter indexed by the guard's own
   last outcomes, run over a dump of the predicate, gives 13.2–13.8 K for `guard16` on `sqlite3.c` and 3.0–3.2 K on
   `shell.c`. The 9700X measured 12.3–12.5 K and 3.13 K ([#5221's record](../wavefront-5221-lex-intern-9700x-2026-12-20/README.md),
   which the fit and the census never read). The census is six lines of hook and 20 seconds in a container.
4. **The pooled fit does not identify `P`** (18.5, 10..41 over record resamples): M1's standalone kernel pairs pull
   it down. The engine-only fit (35) is the one that closes the measured whole-compile budget (94%) and that the
   records' three independent estimates agree with. That choice was made after seeing both sets' validation scores;
   both are printed. The only clean test left is prospective, and it is specified below.
5. **Prediction written down now:** the "0 or 1 label, 0 or 1 branch" fast path proposed for `wf_encode_flush` in
   [buster#5240](https://github.com/buster14a/buster/issues/5240) would add 16.1–17.4 K mispredicts on `sqlite3.c`
   (47% of 16-mop chunks hold two or more labels and 46% two or more branches) and cost 0.55–0.80 M user cycles, for
   a saving of at most 0.02 M.

## What the rows are

| Status | What it covers here | Rows |
|---|---|---|
| Implemented (merged, on `main`) | the AVX-512 redesign, lex directives (#5100), batched define (#5271), rolling T1M, bulk static init (#5234), lazy members (#5487), template SoA (#5270), warm-be diet (#5486), B2 Arm B (#5523, optimizing path); the linker's kernels | `impl` in `deltas.tsv` |
| Experimental prototypes (disposable arms, never merged) | flat path, the 7-site branchless bundle (#5491), kind lookahead, fused operand routing (#5505, five arms), `guard16` / `masked16` / `drop2nd` (#5221), and the standalone kernels of M1, V3.5-A, V4-A, V4-C | `proto` in `deltas.tsv`, all of `arms.tsv` |
| Proposed designs (nothing built) | #5240 (encoder side records), #5678 (K-Match by rule), #5620 (stage batching), #5697 (a pass-boundary rule), #5696 (a branch-entropy ledger) | predictions only |
| Historical (code deleted in #5156, #5383, #5396) | the #2924 scalar-twin gates: disassembler, branch sizing, dominators, dataflow | cross-checks only, not fitted |

`deltas.tsv`: 78 engine A/B rows (arm minus base; instructions, mispredicts, cache misses where recorded, cycles,
placement noise). `arms.tsv`: 48 standalone kernel arms, from which `fit.py` takes 34 arm-minus-base pairs. Split by
record date: **construction** = recorded up to 2026-12-18 (48 rows after three latency-bound rows are set aside, 9
records), **validation** = 2026-12-19..21 (61 rows, 9 records). Every number was checked to occur in its record.
Experiments whose records give no mispredict delta (#5099, #5239, #5322) are not rows; they are cited below.

## The model

### 1. Pricing: counters to cycles

```
Δcyc:u = a_bf·ΔI_bf + a_mix·ΔI_mix + P·ΔM + 10·ΔL1I + 50·ΔL2 (+ chain, see 2.3)
Δcyc:k = 0.26 M per MiB of memory first touched
```

| Term | Value | Source |
|---|---|---|
| `a_bf`, a branch-free straight-line instruction (vector kernel, cmov form, masked store, tight predictable loop) | 0.12 cycles (0.12..0.18) | fitted; Zen 5 dispatches 8 a cycle, and this engine is bound by mispredicts, not by dispatch |
| `a_mix`, an instruction of ordinary engine code | 0.185 (0.145..0.25) | fitted |
| `P`, a mispredict, all in (refill, wrong-path work, the late condition) | 35 (35..45) | fitted on engine rows; 34.7 in the body-shapes shuffle, 34–40 in the replay bound, 25.6 + 5 a dependent load in `mispredict.c`; `guard16`'s held-out rows imply 43–46 |
| an L1I miss | 10 | fixed, not fitted; #5270's seven placement pairs imply 1.2..20.6, median 7.9 |
| an L2 data miss | 50 | fixed, not fitted; #5487's rows imply 22..70, #5271's 158 |
| kernel, a MiB first touched | 0.26 M | #5487's three unity corpora: −1.602 M for −5.95 MiB, −1.084 for −4.08, −1.051 for −4.10 (held-out rows, not fitted) |

Not double counting: `P` already holds the refill, the wrong-path instructions (92 a mispredict on `sqlite3.c`) and the
front-end bubble, so none of those is added again. `a` already holds L1-hit loads and stores, so loads and stores are
not priced beside instructions. L1D misses that the prefetcher or out-of-order overlap hides cost nothing extra (rolling
T1M removed 73 K of them and its cycles are explained by instructions and mispredicts alone); only L2 misses and
misses on a dependent chain are charged. A change is priced once, in the stage that executes it.

Closure on the whole compile (`sqlite3.c` at `611c174`, [#5687's record](../wavefront-5687-data-movement-2026-12-21/README.md)):
95.4 M instructions × 0.185 = 17.6 M, 596.8 K mispredicts × 35 = 20.9 M, together 38.5 M of the measured 41.13 M
user cycles (94%): 27.9 + 33.0 of 64.9 cycles a token. The pooled coefficients close 77%.

### 2. Predicting the counters before building

For a kernel that handles `W` lanes a step and replaces per-item work on `N` items:

```
ΔI = N·[ c·(K_v + K_mat)/(W·ρ) − c·k_s + g ]        ΔM = N·[ m_g − c·h·(1 − e) ]
```

| Feature | Symbol | How it enters | How to obtain it, and what that costs |
|---|---|---|---|
| Lane occupancy | `ρ`, coverage `c` | divides the kernel's cost; break-even `ρ* = a_bf·(K_v + K_mat) / (W·(a_mix·k_s + P·h))` | dump the predicate, count useful lanes a step (`runs.py`): a hook and a container run |
| Materialization | `K_mat` | instructions to put items into lanes and results back: 2 a field through an L1 buffer; a `zmm` gather is 64 µops, a scatter 88, a compress to memory 8 | read off the design and the µop table in `docs/coding-style.md`: free |
| Dependency depth | chain | if the kernel's standalone IPC is under about 2, price it by its measured cycles, not by `a` | a 50-line standalone bench on dumped input, one 9700X hold |
| Branch entropy | `m_g`, `h`, `e` | `m_g` = guard mispredicts an evaluation; `h` = mispredicts an item in the replaced code; `e` = 1 if the consumer still branches per item on the same predicate | `m_g`: `runs.py` on the dumped predicate. `h`: one branch-miss profile of the replaced code (exists per stage; #5696 would give it per site) |
| Instruction footprint | `ΔB` | bytes executed per item at steady state, both paths if both stay live; 10 cycles a predicted L1I miss; `hot_be` has no room (10,455–10,575 B against a cliff near 10.5 KB) | section sizes of a compiled arm: minutes. The miss count itself needs the 9700X |
| Producer-consumer locality | bytes between producer and consumer | under 32 KiB: free beyond `K_mat`; past L2 and not sequential: 50 cycles a line; first touch: 0.26 M a MiB | sizes from the design; the L2 misses need a run |

Three consequences, each checked against rows the fit did not use:

**2.1 A guard needs to save `P/a × m_g` instructions an evaluation.** With `P/a` = 100..292:

| Guard | minority share | `m_g` (census) | must save, instr. an evaluation | saves | measured |
|---|---:|---:|---:|---:|---|
| lexer `ntok > 32` (on `main`) | 0.1% | 0.001 | 0.1–0.3 | a 64 B store | kept |
| lexer `ntok > 16` (`guard16`) | 22% | 0.23 | 23–67 | 4 | +0.53 M, NO-GO |
| encoder `n_lbl > 4` (on `main`) | 3.7% | 0.039 | 4–11 | a 16-entry spill loop | kept |
| encoder `n_lbl > 1`, `n_br > 1` (#5240's 0/1 path) | 47%, 46% | 0.47, 0.44 | 44–137 each | about 11 µops | not built: predicted below |
| #5505 whole-expression guard | 46.8% | up to 0.46 (transitions a call, its census) | up to 46–134 | nothing net: two passes replace one | +0.55..+5.2 M, NO-GO |

**2.2 Unconditional masked work is cheap; a guard is not.** `masked16` added 307 K instructions to `sqlite3.c`'s
lexer and cost 0.035 M cycles (0.11 each); `guard16` removed 199 K and cost 0.53 M. Below about 50 instructions a
step, always doing the work beats testing whether to. Occupancy counts lanes of the kernel's input: the lexer writes
11.6 tokens into 64 output lanes (18%) and is still right, because its input is 64 bytes of 64.

**2.3 A mispredict is removed only if its information is consumed as data.** A vector front end whose consumer
still dispatches per item keeps the entropy (`e` = 1): #5505's tree walk, kind lookahead, V4-A's lookups. And a
kernel with a loop-carried chain is priced by the chain: `kA2_cand128` retires 60% fewer instructions and 46% fewer
mispredicts than `kA1_warp64` and takes the same cycles (IPC 0.97); #5505's four `VPERMB` rounds take 45 cycles a
64-token window at IPC 1.7. The two-term model over-predicts such rows; they are marked `chain` and left out of the fit.

**Margin.** Placement moves `cyc:u` by 0.3–1.0 M on these units (#5491's bundle: +0.73, −0.12, −0.38 M at three
pads from the same code). A predicted gain under 2σ cannot be confirmed by a cycle A/B; decide it on
instructions and mispredicts, which are exact, and on hot bytes.

## Fit and validation

`python3 fit.py --bootstrap 400` → [fit_output.txt](fit_output.txt), per-row predictions in
[predictions.tsv](predictions.tsv). Least absolute deviation of (prediction − measured) / max(σ, 15% of measured),
exhaustive grid, construction rows only.

| Construction set | rows | `a_bf` | `a_mix` | `P` | validation: sign right (of 41 beyond σ) | within max(2σ, 30%) (of 61) | median error |
|---|---:|---:|---:|---:|---:|---:|---:|
| pooled (pre-declared) | 48 | 0.180 | 0.215 | 18.5 | 40 | 49 | 0.37 M |
| engine A/B rows | 17 | 0.120 | 0.185 | 35.0 | 40 | 56 | 0.28 M |
| standalone kernels | 31 | 0.170 | 0.265 | 10.0 | 38 | 44 | 0.41 M |
| baseline: every instruction at IPC 2.32 | — | 0.431 | 0.431 | 0 | 36 | 41 | 0.32 M |
| baseline: 0.20 an instruction, the 25.6 floor | — | 0.20 | 0.20 | 25.6 | 40 | 50 | 0.27 M |
| baseline: no change | — | 0 | 0 | 0 | 18 | 35 | 0.55 M |

(All with the L1I and L2 figures applied where a record has those columns; without them the engine fit scores 40
and 52.) By verdict, on validation rows: all 33 rows of rejected arms are predicted slower; of the 28 rows of merged
changes 22 are predicted faster, and the other 6 are #5270's `p1040` cells, where L1I misses rose and the measured
cycles were themselves between −0.36 and +0.49 M.

What this does and does not show:

- Any sensible coefficients get the sign: the counters carry the decision. The hand rule "0.20 and 25.6" is as good
  as the pooled fit. What the fit adds is the split of `a` (0.12 against 0.185, which `masked16` and bulk static init
  confirm: 0.037 predicted against 0.035 measured, −4.69 against −4.99) and a `P` near 35–45 rather than 25.6.
- The 61 rows are nine experiments. Rows of one experiment share causes; the effective sample is nine.
- The five misses: #5505 `pB2` on musl and #5270 on musl `p0` (L1I misses of ±190–210 K priced at 10 are too much
  there: musl's batch pays less per miss), #5270 raddbg `p1040`, and `guard16` / `masked16` on raddbg (both measured
  about zero where +0.2 was predicted).
- #5505's arms are under-predicted by 15–30% on `sqlite3.c` and raddbg. Their Op-Cache misses rose by up to
  1.74 M, which the model does not price. An Op-Cache term near one cycle a miss would close it; that figure comes from validation rows and is not
  used.
- The class of each row (`bf` or `mix`) is my reading of its design, set before fitting.
- Sensitivity, engine fit on the validation rows: an L1I miss at 0, 3, 4.5, 8, 10 or 15 cycles gives 50, 55, 56, 55,
  56, 52 of 61 within the band (median error 0.30, 0.22, 0.23, 0.25, 0.28, 0.29 M); `P` at 30, 35, 41 or 45 gives 54,
  56, 56, 55. The sign count is 40 of 41 throughout. The rows do not separate an L1I miss at 3 from one at 10, nor
  `P` at 35 from 45. An earlier review of #5221's 88 stage rows, in another session today, read 0.19 an instruction
  and 30–41 a mispredict off that record, and 2.7–4.5 cycles an L1I miss off placement pairs: inside these ranges.

### Blind check of the entropy feature

[census/](census/): `hooks.diff` writes one byte per event from `wf_lex_tile_core` (tokens a 64-byte block) and
`wf_encode_flush` (labels and branch patches a 16-mop chunk); `runs.py` reads a stream and a threshold and prints the
minority share, transitions, run lengths and the mispredicts of a cold two-bit counter indexed by the last `k`
outcomes. Built from buster `da64b940` in a cloud container (these are input statistics; no timing is taken there).

| `ntok > 16` | blocks | true | mean run (true / false) | predicted mispredicts | 9700X, `guard16` | predicted Δcyc (4 instr. saved a short block, `P` 35–45) | measured |
|---|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3.c` | 58,174 | 12,801 (22.0%) | 1.75 / 6.2 | 13.2–13.8 K | +12.30 K (lexer), +12.50 K (stage), +11.90 K (cold) | +0.44..+0.60 M | +0.53 M, +0.50 M |
| `shell.c` | 14,166 | 3,071 (21.7%) | 1.73 / 6.3 | 3.0–3.2 K | +3.13 K | +0.10..+0.14 M | +0.13 M, +0.10 M |

The instruction side agrees too: 11,095 short blocks × 4 = 44.4 K on `shell.c` against 44.0 K measured; 181.5 K
against 198.7 K on `sqlite3.c` (the record's base is `a8718545`).

### Cross-checks outside the engine (not fitted)

- Linker, implemented (`docs/object-writer-and-linker.md`, "SIMD: what pays"): a rare-relocation batch costs 40
  ticks a step against 14 for one scalar relocation and 27 for two, so `ρ*` = 40 / (8 × 13.5) = 0.37, three lanes of
  eight; the record says the batch is ahead from four of eight. Gather plus scatter loses to scalar stores (0.70
  against 0.54 ns a fixup) and gather alone wins (0.42): materialization at 88 µops a scatter is the whole difference.
- Historical #2924 gates: the bit-matrix dataflow solver used 41% fewer instructions and lost 1.10× on functions of
  at most 64 values, at IPC 2.78 against 5.20 — the chain rule of 2.3; it won on large functions, where occupancy of
  its 512-bit rows is high.
- B2 Arm B against Arm A (optimizing path, implemented): −193.2 M instructions and −1,882 K mispredicts predict
  −101.6 M cycles; −87.1 M measured (17% over, `P` there is nearer 27).

## What is new against the backlog

- [buster#5697](https://github.com/buster14a/buster/issues/5697) (filed today, unclaimed) asks for a cost rule
  fitted to five pass boundaries and two forward predictions. This record is a superset of its first half: 48 fitted
  rows and 61 held-out ones against five, with coefficients, intervals and the cases where it fails. It does not
  replace #5697's two predictions; the (κ, ℓ) surface below is this model's entry for the first.
- [buster#5696](https://github.com/buster14a/buster/issues/5696) prices branches that exist, from an LBR capture on
  the 9700X. The census here prices a branch that does not exist yet, from the input, in a container. They meet at
  `h`, the mispredicts of the code a proposal replaces.
- The reviews on #5240 and the records' "bottom-up bounds" already reason this way with guessed rates ("say 20% at
  25 cycles"). The new parts are the measured exchange rate, the split of `a`, and that the guessed rates can be
  replaced by a census: #5240 assumed labels in about 35% of chunks and branches in 25%; they are in 75% and 72%.

## Predictions written before anything is built

`sqlite3.c`, 18,437 encoder chunks (`shell.c`, 5,145), from [census/census_output.txt](census/census_output.txt);
`P` 35–45; mispredict ranges are the counter predictor's over history lengths 0 to 16, as in the blind check.

| Arm in `wf_encode_flush` | Δmispredicts, `sqlite3.c` | `shell.c` | Δcyc:u, `sqlite3.c` |
|---|---:|---:|---:|
| Probe: the test `n_lbl > 1` guarding nothing | +8.5..+9.0 K | +2.2..+2.3 K | +0.30..+0.40 M |
| #5240's 0/1 fast path, one test for labels and one for branches | +16.1..+17.4 K | +4.1..+4.6 K | +0.55..+0.80 M |
| the same with one combined test (`n_lbl > 1 \|\| n_br > 1`, true in 68%) | +6.3..+9.7 K | +1.7..+2.8 K | +0.22..+0.44 M |
| #5240's Variant A: skip the side records when a chunk has none (11.4% of chunks) | +2.3..+4.2 K | +0.6..+1.4 K | +0.08..+0.19 M |
| branch-free ceiling of the whole item (11 µops a chunk at 0.12) | 0 | 0 | −0.02 M |

For [buster#5678](https://github.com/buster14a/buster/issues/5678) (K-Match by rule, optimizing path, second in
priority to `0C`): with `h` = 0.49 mispredicts a row in `wf_b2_soa_match` itself, κ the share of them a key
determines, ℓ the rows per (rule, window) batch at two mispredicts a batch, and a skeleton of `c` cycles a row,

```
Δcycles a row = c + 2P/ℓ − P·h·κ          K-Match = 11.04 M + 0.2821 M × Δ
```

At `P` 27–35 it pays only if κ > 0.23–0.45 for `c` = 4–6, and then only for ℓ above 2P / (P·h·κ − c): 5–8 rows at
κ = 1, 15–27 at κ = 0.5 with `P` = 35 (more at 27). Per-function batches (111 rows over more than 82 rules) are
mostly below that, which is the first point of the comment on the issue, in numbers. At κ = 0.7, ℓ = 50, `c` = 5: 9.5 M cycles and about 107 K
mispredicts.

## The experiment

1. **Tool** (about a day): the hook as a macro compiled out by default (section sizes equal to `main`'s, objects
   identical), and `runs.py` as a C tool beside `wf_bench`, with a guide section. No 9700X time.
2. **Probe arm** (half a day, 6 short lock holds: two units × three placements): `n_lbl > 1` as a real branch around
   one dead store.
3. **0/1 arm** (a day, 6 holds): the fast path as #5240's comment of 12-17 specifies it, objects identical.

Accept the model if all of:

- the probe's Δmispredicts is 7.0–10.5 K on `sqlite3.c` and 1.8–2.8 K on `shell.c`, and its Δcyc:u is +0.25..+0.47 M
  on `sqlite3.c` (three-placement median, `ENCODE` stage rows agreeing);
- the 0/1 arm adds at least 12 K mispredicts and at least 0.4 M user cycles on `sqlite3.c`;
- over the next five vectorization A/Bs recorded after today, whatever they are, the pricing is within max(2σ, 30%)
  on at least 80% of rows and has the sign of at least 90% of rows beyond σ.

Abandon, in order of what each would kill:

- the probe measures under 5 K or over 13 K: an own-history census does not predict Zen 5's predictor at a second
  site; drop the entropy feature and keep only the pricing;
- the 0/1 arm is faster at two of three placements: the exchange rate is wrong where it decides, and the model with it;
- one later change predicted slower by more than 2σ measures faster by more than 2σ: the screen must not gate work;
- sign accuracy on new rows under 75%: no better than calling everything by the base rate.

Engineering cost: about three days of work and twelve lock holds of a few minutes. The 0/1 arm is built to lose;
its value is that it closes #5240's second part with a measurement either way.

## Limits

- Scope is changes that keep objects byte-identical: every row has object parity. A change that trades compile
  cycles for generated code (#5239: `.text` −16%, compile +0.23%) needs a run-time term this model does not have.
- Wall time is not modelled beyond `cyc:u` and the first-touch term; it follows cycles at the 9700X's fixed
  frequency in these records.
- The census ran on `sqlite3.c` and `shell.c` only (the corpus `tools/ci/fetch-corpus.sh` pins); RAD's units and musl
  were not dumped.
- Container: Intel Xeon with AVX-512, clang 23.1.8. Nothing here is a timing from it.

## Files

- [deltas.tsv](deltas.tsv), [arms.tsv](arms.tsv): the dataset, one source record per row.
- [fit.py](fit.py), [fit_output.txt](fit_output.txt), [predictions.tsv](predictions.tsv).
- [runs.py](runs.py), [census/](census/): `hooks.diff`, `wf_runs_dump.c`, `run.sh`, the six dumped streams and
  `census_output.txt`.
- [SHA256SUMS](SHA256SUMS).
