# Cost of putting a rule in the right place

The measurements below count opportunities to do work. The prices come from earlier, locked
9700X experiments. **No candidate patch was timed.** Use this order to decide what to try and
which design to reject early. Use the actual cold-process sweep to decide what ships.

## One core, bottom up

On SQLite at `f6e6788` the [stage ledger](../wavefront-4961-ceiling-2026-12-21/README.md)
measured 97.0 M retired **ops** in 45.8 M warm user cycles on Zen 5. The throughput floor for
that *fixed* work at eight retired ops/cycle is 12.125 M cycles. Sequential dependences, fetch,
load use and memory traffic limit achievable throughput. This floor says nothing about how many
ops the best design would need. Roundoff explains differences in the table.

| Stage, sole accounting owner | Warm M cycles measured | Retire-only M cycles at 8 ops/cycle | Branch misses K | Candidate work here |
| --- | ---: | ---: | ---: | --- |
| LEX | 9.6 | 2.2 | 129 | None |
| INTERN | 3.8 | 1.4 | 35 | None. Reuse existing identifiers. |
| PP | 5.3 | 1.2 | 67 | None per token. Keep the existing constant arithmetic. |
| STRUCT | 0.6 | 0.2 | 5 | None. Keep tile and span discovery. |
| FILE_SCOPE | 2.1 | 0.7 | 27 | File declarations, saved environments, record definitions and static initializers |
| FUNC_BODY | 22.2 | 5.5 | 378 | Operations, uses, local declarations, control and residual body checks |
| ENCODE and ELF_WRITE | 2.2 | 0.9 | 18 | Consume the same operation stream on unaffected code |
| Warm total | 45.8 | ~12.1 | ~658 | |
| Cold increment | 1.3 user plus 4.1 kernel | | | Process, page and file costs |

A shared helper is charged at the stage of its caller. Charge a late member read there once,
even if logically attributable to a file-scope definition. Count a saved-body check at the body
stage even when invoked from finalization. Record restored preamble pages, data traffic, code
pages and kernel costs independently. The 51.2 M cold-cycle illustration gives about 512 K cycles
at 1%. That is *one scale for the entire change*, never a budget to grant each rule.

The [pass-boundary experiments](../wavefront-pass-boundaries-5697-2026-12-26/README.md) include
a separate body baseline of 81.46 instructions, 0.869 branch misses and 49.24 cycles per token,
or ~1.65 IPC. Splitting it gave 194.48 instructions, 0.280 misses and 72.67 cycles per token.
Do not multiply one experiment's per-token measurements by another's token count and label it
measured. For small changes to the same loop a useful sensitivity calculation is

```text
delta cycles per token = 0.185 * delta instructions per token
                       + P * delta branch misses per token
                       + residual cycles per token
P = 27 for screening, with 25.6 to 35 as sensitivity endpoints
```

This fitted price already includes much of the cost of a miss. Do not add a second full
pipeline refill. Estimate the residual from changed dependencies, issue pressure, instruction
fetch, Op Cache, data-cache stalls (including L2DC), pages and kernel work. At zero residual
the illustrative 512 K cycles buy **either** 2.77 M extra instructions **or** about 14.6–20 K
extra mispredictions. For example, an extra test costing three instructions at 50,674 expression
entries and missing 2% of those times costs about 28.1 K + 27.4 K cycles at the central price
on the SQLite counts below. Doing that at every one of 542,541 body tokens costs about 594 K.
Both are hypotheses. They show why the placement matters more than a short source diff.

The 9700X has only 32 KiB of L1I. The stage study found that ~47 KB of body code covered 90%
of samples and one third of ops came through decoders. Track hot bytes, active lines and
Op Cache supply even if retired instructions go down. The [T1 experiments](../wavefront-types-6202-2026-12-24/README.md)
found a penalty of about 40 cycles per extra code line brought from beyond L2 on those runs.
They also found that asking about `f(void)` on every call and walking completeness for every
record assignment were visible costs. Three placements out of 128 needed an exception.
[Typed operations](../wavefront-typed-operations-6089-2026-12-24/README.md) cut B1 hot code from
25,176 to 23,368 bytes and measured SQLite mean/worst ratios of 1.0014/1.0076 for 0C and
0.9981/0.9996 for the optimizer. Those are precedents for how to measure a change. Future
patches have to pass their own gates.

## Visits on c107157f8

[events.tsv](events.tsv) has the 16 driver-by-corpus rows. Each driver built 1,594 units.
0C census counted 12,732,201 expanded tokens and 3,457,197 body tokens. The compiler builds
for function/line counts and for word partitions each produced **all 3,188 release objects
byte for byte** ([manifests](receipts/objects.tsv), [method](REPRODUCE.md)). Each driver
was compared with its own release. These are counts on the stated inputs and headers.
They are neither dynamic counts in the *generated* programs nor a distribution of all C.

| Event | 0C | Optimizing process | What can afford a slow check |
| --- | ---: | ---: | --- |
| Main expression walk | 334,125 | 319,105 B1 plus 5,271 0C | Avoid walking a second time for every value. |
| `wf_bind_push` | 64,733 | 85,852 | Only 4,013 / 2,285 find a nonzero previous binding. Other publication sites also need checks. |
| File phrase reader | 40,882 | — | Keep first declarations packed. |
| Prototype materialization | 5,334 | 5,176 | Check a second signature at publication, intern adjusted parameters. |
| `wf_eval_array_bound_cold` | 1,128 | 324 | Validate before narrowing. Other dimension loops bypass this hook. |
| Record body parse | 5,700 | 6,206 | Compute member facts when checking a definition. |
| `wf_infer_expr_type_cold` | 9,041 | 7,158 | Replace duplicate dispatch. |
| `wf_eval_const_expr_named_cold` | 20,923 | 36,805 | Ask for proof only at context boundaries. |
| `wf_generic_pick_cold` | 14 | 28 | Entirely in c-testsuite. All-association validation belongs here. |
| Ternary reduction | 5,116 | 9,037 B1 plus 58 0C | Compare the semantic result, including types of arms that emit no code. |
| Hot direct call entry | 84,262 | 83,205 B1 plus 881 0C | Use an existing count/signature on the direct path. |
| Indirect call sites | 1,280 | 1,214 B1 | 0C sum of `lower:12155` and `:14415`, B1 signature hook. Use one resolver. |
| Variadic leaf helper | 4,171 | 17 0C | Check the fixed minimum here as well. |
| Switch dispatch/close | 1,268 | 1,266 B1 plus 6 0C | Keep cases with the switch. |
| Member step | 197,281 inline | 200,849 B1 hook | Fold base shape into the existing guard. |

The hooks are intentionally labeled by what they count. There were seven visits per driver
across all eight processes to `wf_declare_again_cold`. This says little about *all* redeclarations.
For example, the [earlier census](../wavefront-type-constant-contracts-2026-12-23/)
found 1,626 second file declarations among 6,471 SQLite declarations. Count phrase hits,
prototype merges, tags, and forced slow paths separately. A total of 140 optimizer
`wf_opt_codegen_check` visits and 100 `wf_b1_refuse` visits have different meanings. There
is no one-to-one relationship between a hook count and a distinct source construct.

## Where packed types help

[shapes.tsv](shapes.tsv) partitions dynamic pairs by their current word bits. These are
upper bounds on fast-path candidates, before checking extra codes, semantic category, qualifiers,
decay, bit-field properties, null proofs or dialect.

| Site | Total | Both words <8 | Both set pointer bits, equal words | Both set, different | Only one set | Other |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 0C `=` in expression | 65,840 | 32,993 | 19,247 | 1,327 | 2,061 | 10,212 |
| Of those, assigned inline | 51,891 | 29,505 | 19,247 | 1,080 | 2,059 | 0 |
| Separate 0C statement shortcut | 6,999 | 5,847 | 813 | 16 | 323 | 0 |
| 0C inline binary | 82,058 | 72,497 | 2,506 | 398 | 6,657 | 0 |
| 0C ternary | 5,116 | 2,693 | 1,249 | 61 | 575 | 538 |
| B1 `=` in walk | 36,515 | 15,969 | 11,504 | 407 | 1,884 | 6,751 |
| B1 short statement success | 5,550 | 4,537 | 651 | 16 | 267 | 79 |
| B1 ternary after decay | 9,037 | 5,879 | 2,012 | 29 | 573 | 544 |

A rule covering plain integers and **proven** identical simple pointers could at most cover
48,752 of the 51,891 inline 0C assignments on those two tests alone. At least 3,139 would
need a different proof, such as a literal null, or a full check. Conversely a policy sending
every pointer-bit case out of line would divert 22,386. Do not assume the former bound is
achievable. The missing qualifiers in a storage word are part of the bug. B1's 45,651
`wf_sink_try_fast_assign` entries include attempts and operations other than this shortcut.
Its 136,543 `wf_b1_store_to_lval` calls include internal stores. A semantic check at that
primitive alone would both miss exits and reject valid initialization.

## The cost of reaching declarations that nobody uses

At the end of each TU [saved.h](saved.h) reads the held-function and lazy-record descriptors.
The values below count retained token spans still marked un-emitted and lazy. Some have had
partial checks. Preamble rows can occur in many units. B1 and 0C also store different spans.
These figures estimate exposure. They do not measure unchecked tokens, unique source tokens,
or the cost of a proposed implementation.

| Input | 0C body tokens in census | 0C held, un-emitted tokens | Optimizer held, un-emitted tokens | 0C lazy member tokens |
| --- | ---: | ---: | ---: | ---: |
| SQLite | 542,541 | 203 | 47,865 | 6,867 |
| shell | 149,579 | 203 | 6,685 | 2,570 |
| Lua | 194,944 | 0 | 31,458 | 26,928 |
| musl | 296,188 | 1,118,005 | 1,158,416 | 257,174 |
| c-testsuite | 37,658 | 609 | 23,708 | 13,561 |
| RAD Debugger | 1,446,272 | 369,184 | 428,544 | 8,004 |
| radbin | 309,885 | 395,332 | 419,250 | 4,422 |
| lnk | 480,130 | 377,614 | 436,005 | 4,053 |
| Total | 3,457,197 | 2,261,150 | 2,551,931 | 323,579 |

In musl alone 11,270 of 15,534 un-emitted 0C bodies and 5,405 of 9,770 lazy records
are in the restored prefix as counted here. In radbin the un-emitted spans exceed the
census body count without preamble reuse. A design justified only on SQLite can fail in
opposite ways. Measure actual residual visits after reuse on both of these before committing
to a general check-only traversal. Reuse a result only when tokens, point-of-definition
environment, target and dialect agree. A missed budget requires a different implementation
or an explicit scope decision. It never makes a syntactically invalid declaration valid.

## Acceptance measurements

* Before coding record the parent, a fixed series base, options, hypothesis, counters and
  expected direction for the specific changed sites. First count the proposed guard's true,
  false and unknown outcomes and inspect generated assembly. Time production builds free of
  these probes. Track hot bytes, new loads, branches and working set. Keep the 0C hot sections
  from growing and `.text.wf_opt_b1` at most 24,576 bytes without `vzeroupper`.
* Use [the project's official sweep](https://github.com/buster14a/buster/blob/c107157f8182e09d4709a30cc589d6bdbf39ff30/docs/commands/wavefront-timing.md)
  under the 9700X lock. Set `BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk`.
  Run `buster-wf-cc` and separately `BUSTER_SWEEP_DRIVER=buster-wf-opt` at `-O2`.
  Use eight placements, 25 main/head/head/main rounds, four fresh copies per build.
  Remeasure a cell above 1.01 with eight copies. The deciding slowest placement must
  be at most 1.01. Include the main-again and spread controls. Report each driver
  against its parent and check cumulative cost against the fixed `BUSTER_SWEEP_BASE`.
* Keep all 1,594 unaffected objects identical by driver or list and explain each intended
  change with a program, assembly and test. Check emitted performance on any changed hot code.
  Include cold user and kernel costs. Avoid a win paid for with a new fallback, refusal,
  skipped subtree or different program. For small or dense new constructs, add stress inputs
  to expose worst cases separately from the acceptance corpora.
