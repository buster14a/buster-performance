# Where C decisions diverge

This is a map of [the measured revision](https://github.com/buster14a/buster/tree/c107157f8182e09d4709a30cc589d6bdbf39ff30/src/buster/compiler)
and a proposed contract for testing replacements. Paths below omit `src/buster/compiler/c_wavefront_`.
Compare [the existing type and constant design](https://github.com/buster14a/buster/blob/c107157f8182e09d4709a30cc589d6bdbf39ff30/docs/c-types-and-constants.md)
and [the one-front-end design](https://github.com/buster14a/buster/blob/c107157f8182e09d4709a30cc589d6bdbf39ff30/docs/wavefront-one-front-end.md).
The first type and constant slices T1 and C1 have landed. So have the common token walks,
part of typed emission, and checks when B1 stops. Start with those.

## Trace one fact from source to use

| Rule | Where the answer can change | Check that discriminates the paths |
| --- | --- | --- |
| Identity and compatibility | `type.c:1215–1294` knows compatibility and composite types. `lower.c:15830` saves a prior binding for undo. `:32307` picks one type on incompatibility. File phrases, lazy prototypes and B1's local fast table can publish independently. | `local-shadow-param`, `duplicate-array-alias`, `fn-promote`, `object-escaped` and `fn-block-prototype` separate scope, sameness and compatibility. |
| Point of declaration | `lower.c:32261,37641` retains some replaced object types using the number of held functions. `type.c:1360` cannot see a late record in 0C. `base.h:4555` retains a lazy member span. `lower.c:5562` suspends scopes, which by itself cannot restore the old file environment. | `fn-held-prototype` changes only when the function is held. `record-then-array` and [the same header in four units](layout.tsv) change the size at first demand. |
| Members, shape and extent | `lower.c:4970,5285,5763` read widths, members and lazy candidates. `:3505,5149,5468,32360,34433,36454` use several size paths. Negative values can become zero. An eight-word dimensions buffer drops later axes at `:32346ff`. | Compare `width-negative.unused`, `width-large.field`, `bad-bound.size`, `bound-param`, `array-9` and `mix-12`. An unknown bound, GNU zero and an invalid bound are three outcomes. |
| Designation and store | `base.h:1307–1344,1653ff` uses `LVAL` for storage. A register-resident mutable local can lack it. `walk_body.c:145–154,197–234` and `opt_b1_sink.c:255` bypass expression reduction. `walk_expr.c:459–528`, `lower.c:10042` and `opt_b1_common.c:3949ff` emit stores. The register flag of `WfExprInfo` has no producer in this revision. | `const-local` hits `walk_body:234` alone in 0C. `const-deref` hits `walk_expr:488`. In `rvalue-sum` a value also reaches inline assignment. See [focused counts](focused.tsv). |
| Operators and conversion | `walk_expr.c:353–403,528–568` takes packed shortcuts. `lower.c:9952–10038` shares `wf_arith` on other paths. `lower.c:17515` recomputes expression facts. B1 projects to IR kinds. `wf_type_promote` and `wf_type_arithmetic` already exist. | `distance-rank`, `assign-deep`, `arrow-record` and `join.cond`. Equal size, same pointer depth or matching IR kinds prove too little. |
| Callable and arguments | `lower.c:7415,11955,12133,12818` and `c17_cold.c:8453–8472` differ for direct, variadic leaf and indirect calls. `opt_b1_common.c:5076–5142,5242ff` can supply a default signature or count only direct calls. | `direct-zero` is diagnosed. `parenthesized`, `indirect-zero` and `varargs-direct` are silent. All corresponding well-typed calls with a `double` formal convert correctly in isolation. |
| Conditional result | `type.c:1295` has most of the type rule but also recovers to `void` or a pointer for mismatches. Some callers discard the validity result. `lower.c:13747,15128,17530` rebuilds a type from a word or skips the join. `opt_b1_sink.c:2111` picks `wf_ty_common` after decay. | `npc-step` changes element size. `fn-open-true` changes ABI location. Both have arm-reversed controls. |
| Constants and type-only queries | `constant.c:98–139,533,1014ff` can distinguish a known value, an accepted constant expression and ISO proof. `lower.c:3118,3482,17646ff`, `opt.c:2177` and `opt_b1_c17.c:1745` have other entries for constant or type demand. | `null-ice-op` versus `null-void-object`, `ice-dead-comma` versus `enum-div`, `sizeof(++n)` versus `sizeof(int[++n])`. |
| Generic association | `c17_cold.c:5045–5120` remembers the first 128 types and can return a recovery span. `:5153` requires a valid pick, `:5186` tests truthiness. `opt_b1_c17.c:1694–1707` undoes control declarations and ignores the status. | `generic-enum-after` drops a binding. `generic-association-after` sees it too soon. `generic-duplicate-129` loses a duplicate between two non-matching arms. |
| Statements and switches | `lower.c:15739,16027,16120,30087,30351` and `opt_b1_sink.c:2814,3726ff` turn a value into control flow or cases by different routes. | `switch-float` becomes an IR verifier error only on request. `switch-default` and `case-outside` need a lexical owner. `switch-bit` must still promote. |
| Initializer position | `lower.c:19051,20284,20338ff,20720,24166` and `opt_b1_sink.c:4276–4452ff` maintain different cursors. The first designator reader maps a negative low endpoint to zero before offset arithmetic. | `bad-inner-index` exceeds only one row of a larger object. `brace-array` crosses a row legitimately. `replace-copy` and `replace-whole` require different replacement units. |
| Missing work | `lower.c:33667,33797,37712` and `opt.c:5237–5355` defer and revisit referenced bodies. `opt_codegen.c:255,676,745` replays a check for refusal, error wording or unread input. | Every `*.unused` expression fault is silent. `*.forced` restores eight messages. Two faults need a new *rule*, even on a visited path. |

## Three decisions to share

**1. What does this name or type mean here?** Reuse the type word plus its T1 code, the type rows,
signature tables, tag identities and existing undo mechanism. A declaration transition takes
namespace, lexical scope, source position, prior visible binding, linked entity if any, full
declared type and storage facts. It returns a binding, any new immutable entity version and a
reason on conflict. Same-type, compatible-type, composite-type and permitted conversion are
distinct questions. A repeat typedef asks for sameness, and a linked redeclaration asks for
compatibility. Never conflate a target footprint with a language type.

Keep the common first file binding as its own entity. On a collision or block declaration
with linkage, split the two. The visible composite uses the declaration in scope. An entity's
end-of-unit definition, symbol and linkage checks need every declaration. At block exit remove
the binding even when the symbol survives. Put the definition's parameters in the outer body
scope and keep each prototype's tags local to its list. Enter ordinary names after their
declarator, before the initializer, tag names just after the tag, enumerators after their defining
enumerator and completeness just after the closing brace. Keep a separate namespace per record.

Use the same position for a late definition as for an immediate reading. On a change append
a replacement for the affected identity. Save a position with a held body, lazy member list
or deferred signature. Suspend unrelated block scopes, restore the referenced names at that
position, set the completeness horizon and discard or key caches whose answer can change.
Restore in reverse even on error. Use stable TU/preamble-relative references, never scratch
tile addresses. Keep in-scope block state for nested materialization. Initializing a use of
`typedef int A[]` completes that object only. A shared type row must stay immutable.

**2. Is the operation legal, and what are the result and conversions?** Use the existing
`WfExprInfo` in `type.c:1019ff` and, on demand, C1's `WfConst`. An operation consumes the
*unconverted* designation plus the context. Apply lvalue, array and function conversions
where that operator calls for them. Produce a result category and full type, operand conversion
targets, and the facts required by the next consumer. Include a reason and offending token on
a failed check. Retain the C type only until the last C use. The emitters own registers, storage,
mops, IR IDs, SSA, target calling convention and recipes for a requested conversion. They must
get the **same semantic decision** before lowering.

| Consumer | Smallest sufficient answer |
| --- | --- |
| `=`, `op=`, `++`, `--`, `&`, `sizeof` | Object/function/value/void, effective type and inherited qualifiers, register provenance, actual bit-field designation separate from promotion width, completeness, recursive const-member summary. A store's result is a converted value. Initialization is its own use. |
| Binary, unary and postfix | Allowed operator shape, promotion/common type or independent promoted shift types, pointer target and checked step, member identity or rejection. Keep the existing `wf_arith` entry and extend its coverage. |
| Implicit conversion | Destination type and source facts, context (assignment, fixed argument, initialization, return), qualifier/compatibility result, null proof, conversion and diagnostic class. A cast asks a different question. |
| `?:` | Scalar test, both arm types even when one has no code, both null proofs, merged target qualifiers and composite type/prototype, both conversions and result category. Return validity separately from any recovery type. |
| Call | Function after conversion, valid result, open/exact/variadic signature, adjusted fixed types, fixed count, tail promotions. A missing signature is unresolved, never evidence of an open prototype. |
| Declaration or initializer | Extent kind and checked value, member or index path from the current brace root, subobject bounds, next cursor, override region, storage duration and constant context. Validate before computing byte offsets. |
| Control | Scalar/integer constraint before lowering. A switch owns its promoted key type, default-present bit, converted case set, labels and variably modified scope marks. |

**3. Which effects are required?** Use the existing design's `TYPE`, `SIZES` and `VALUE` modes.
Every mode parses, resolves names and checks applicable constraints. Type demand suppresses
runtime evaluation and symbol references. It preserves lexical declarations and still satisfies
independent mandatory constant contexts. A held function needs ordinary body semantics with
**emission disabled**. Treating its entire body as an unevaluated operand could incorrectly
legalize an evaluated operation inside an enumerator. Keep reachability, constant demand and
the permission to emit separate.

* In an ordinary `sizeof`, generic control or unchosen association, check the expression and
  retain any declarations. Do not execute side effects. Evaluate a required VLA size once at the
  point specified for that use. Save its slot for repeated size or pointer-step uses. Avoid
  tests whose only outcome depends on the unspecified choice in 6.7.6.2p5.
* A conditional checks both arms. Suppress value-only faults in an unevaluated branch using C1's
  three-valued facts. Never turn off operand constraints. A local holding zero has no integer
  constant expression proof. A literal zero and `(void *)(2 - 2)` do. A GNU-only proof must
  remain distinguishable. Use the same context table for the typer, constants and both drivers.
* In `_Generic`, read the control and each type name and expression **in sequence**. At the
  selection point save the candidate expression's interval, input environment and checked result.
  A preceding `default` may lose to a later match. If emission requires replay, let it see the
  original bindings and reuse declaration identities keyed by source occurrence. Return to the
  post-list bindings, retaining selected value effects exactly once. Cache nested results to
  avoid repeatedly reparsing enclosing selections. A single shared cursor must respect nested
  `?:` middle operands, including commas and assignments (buster#6360).

## Keep the hot representation

The two instantiations of `walk_expr.c` share token order and precedence. `walk_body.c` shares
statement order. Preserve this shape. Use three small rule interfaces at existing declaration,
reduction and demand sites. In pseudocode the contract is

```text
publish(scope, position, declaration, prior binding, entity) -> visible binding, version, reason
decide(operation, context, left facts, [right facts]) -> result facts, conversion targets, reason
require(context, facts, [constant]) -> accepted, accepted with message, invalid, or unresolved
```

These are logical boundaries. Keep the existing specialized type and constant functions behind
them. Specialize modes and operation families at compile time. A positive shortcut is an inline
subset of the corresponding rule. Put that predicate in the same source as the rule, reuse
the existing guard and give it a slow, authoritative answer whenever proof is missing. In a
test build force that answer even on successes and compare facts, status and **both** conversions
before emission. Include an intentionally broken shortcut to check that this test can fail.

* Keep `WfVal` at 8 bytes and `WfB1Val` at 16. The register, `LVAL`, displacement, SSA kind
  and `WfOptType` fields are storage facts. There is no assumed spare bit. A first implementation
  can keep the current designation in the producer's locals through its postfix loop, then
  consume it at `&`, increment or the push of an assignment. Check the left side *before* evaluating
  the right. Only save the outstanding target type and unusual facts needed at reduction.
  For `?:` keep the first arm's type and proof with the pending join. Parentheses and selected
  generic arms forward designation. A computed value clears it even when its storage is reused.
* For a pending exceptional operand, use a small side slot keyed by absolute walk-stack index
  (`sb + vsp` or the operator index), with ownership tied to stack depth and the walk's lifetime.
  Default case means a proven representation. Unknown input must demand the slow answer. Reuse
  the live operator's class guard to decide whether to read the slot. If a producer can lose the
  distinction, preserve it at that producer or take the slower walk before destructive lowering.
  Do not depend on retyping text after a name has changed. Check recursion, spill, pop, reuse
  of the same slot, statement expressions, suspended scopes, inlining, rejection and retry.
  This storage choice is a hypothesis to qualify with [the counts and gate](COST.md).
* Populate exceptional declaration properties once. An ordinary local may use the short
  statement form only with a mutable binding and an admissible source. A const-qualified
  declaration that shares the same representation must be excluded from that success path.
  Keep a recursive const-subobject fact only on completed record definitions. Pointee const
  never makes a record containing a mutable pointer unassignable. Preserve top-level parameter
  qualifiers in the body while adjusting the signature for compatibility.
* Keep constant payloads on demand. A request for a null proof, ICE or address is keyed by
  source occurrence, environment, context and dialect. Store the proof on the pending operand
  only while needed. Do not copy a 48-byte `WfConst` to every value. Keep the SIMD token and
  phrase kernels, the micro-op ring and the B1 sink. Avoid another whole-TU token stream,
  general-purpose AST, per-node callback, or independent verifier that parses C.

## Failure and replay

Return a rule-specific reason with the original token and any prior declaration. Format it
out of line. Distinguish C invalidity, a supported extension requiring a message in a
selected dialect, a valid construct unsupported by B1, and a resource or internal failure.
A missing proof is a request to resolve, never a successful check or a hard C error.

`wf_opt_codegen_word_error` asks 0C to replay some B1 failures. For `varargs-direct` the
[focused counts](focused.tsv) show one B1 process count check, one wording replay, a check
walk and two 0C leaf visits. Ordinary optimization succeeds silently. With `--opt-strict` it
reports inability to optimize. Conversely `npc-subscript` and `npc-member` are **valid**
and work through fallback. Forcing all B1 complaints to be final would break those controls.

A decision made by the shared rule is final for that occurrence. The diagnostic renderer
can still select the first enclosing error. Preserve the existing fallback for unsupported
lowering. Rewind output, references, speculative bindings, cache entries and partially
constructed IR on abandoned attempts. A successful type-only walk retains legitimate declarations.
Deduplicate messages across capture, inlining, retries and replay by source occurrence plus
rule. Preserve macro locations and prior declaration sites. Do not make a check conditional
on reachability, `--opt-verify` or whether a function survived emission.

## Tests for every implementation

1. Port the small witnesses with their controls to the matching repository fixture. Keep each
   required diagnostic in a separate TU, check the intended token and message category, and verify
   the valid change immediately adjacent to it. Test the public drivers directly as well as
   `--opt-verify`. Use `--opt-strict` to expose fallback separately. Check warnings keep fresh
   object and dependency outputs, hard refusals remove seeded outputs, and there is no signal,
   timeout, verifier error or unintended extra reference. Never run the invalid unit.
2. Run the same rule with and without the shortcut, constant versus dynamic inputs, a skipped
   versus emitted use, either order of interchangeable operands and before versus after scope
   changes. For late reads use unrelated same-spelling names, nested tags, forward/reverse
   batches, restored and disabled preambles, 4096/24576/49152 tile targets and a large case
   forcibly split across a tile. Compare object bytes within each driver.
3. Run [the existing fixtures](REPRODUCE.md#existing-repository-tests) plus the owning
   `wf_gates` suites, values, runtime and sanitizer coverage. Update the exact repaired
   `known.tsv`, `known-opt.tsv` or `KNOWN` entries, without blessing collateral changes.
   Add a negative control that bypasses the proposed rule in one producer. Prove the tests
   notice it. Complete [the performance checks](COST.md#acceptance-measurements).
