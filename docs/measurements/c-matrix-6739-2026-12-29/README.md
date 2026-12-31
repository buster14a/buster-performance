# Buster C compatibility matrix

[31 December handoff and source tips](handoff/README.md) · [2,140 current control results](recheck-121f20e2c/README.md)

[Coordination and live scoreboard](https://github.com/buster14a/buster/issues/6739)
· [Pinned references and builds](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29)
· [Original declarations and queries](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29/inventory)
· [Compiler headers](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29/headers)
· [Standard editions and experimental C2y](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29/standards).

Use each row's revision, mode and flags. Compare the language, constant
expression, runtime and lowering observations independently. A compiler
can fold an expression even when it cannot lower an ordinary call.
An optimizer refusal or fallback never counts as strict optimization.
These are measured subsets on Linux x86-64. The applicable set is still
being reconciled across editions, languages, target features and headers.

## Reproducible observations

* [Work and exact evidence per builtin and compiler header name](status/README.md)
* [Main after #6672, C23 variadics and assertions, eight SSE2 header functions](observations/README.md)
* [Name-by-name builtin signatures, ISA guards, dialect queries and compiler header links](index/README.md)
* [SSE2 saturation, average, multiply-add, byte differences and narrowing](arithmetic/README.md)
* [C90, C99, C11 and C23 controls in ISO and GNU modes](editions/README.md)
* [Arithmetic, C95 tokens, compound literals, generic selection, TLS and unions](edition-more/README.md)
* [x86 declarations, macro visibility and type queries at 9484ea1fc](header-types/README.md)
* [C23 inference review, scopes and variable extents at 62181ec8f](inference/README.md)
* [Pointer types, alignment, short circuiting, calls, floating and UCN controls](edition-next/README.md)
* [Module ownership and the new statement expression hooks](modules/README.md)
* [183 math library builtins, static initialization, lowering and queries](mathfn/README.md)
* [Held C23 variadic and character constant candidates](c23-holds/README.md)
* [Statements, qualifiers, UTF literals, C23 initializers and integer headers](edition-width/README.md)
* [Math builtin calls and declaration diagnostics](math-diagnostics/README.md)
* [Every GNU17 project semantic cell and the reference picks](sema-5752/README.md)
* [C17 addresses, conversions, variadic calls and preprocessing](edition-17/README.md)
* [ISO clause index, amendment and correction locators, per-case results and experimental C2y](clauses/README.md)
* [Floating environment module dependencies](modules/6892/README.md)
* [Wrapped checked arithmetic, function types, modf and sincos](output-parameters/README.md)
* [Explicit arithmetic builtins, carry, overflow, powers and generic bit operations](direct-arithmetic/README.md)
* [Digit separator and variable-size typeof review reproductions](review-c23/README.md)
* [C90 string literals, C99 designators and macros, C17 declarations and atomics](objects/README.md)
* [Variable-size type fields and the combined module check on T2](modules/6908/README.md)
* [Compound literal identity, static storage and constexpr forms](compound-storage/README.md)
* [Sequencing, enum constants, numerical operations and identifier spellings](edition-operators/README.md)
* [Hosted and freestanding C11 and C17 headers and fast integer ABI differences](free-headers/README.md)
* [C23 digit separators in macro definitions, spelling and translation](digits-df220f238/README.md)
* [Builtin and target macro queries across five x86-64 architecture settings](isa-profiles/README.md)
* [Leading and trailing zero counts on 16-bit operands](short-counts/README.md)
* [Selector, header replay and module checks after #6826](selector-1b5372a66/README.md)
* [C90 function scope, argument sequencing and four standard headers](function-scope/README.md)
* [Prototype lookup ownership after #6866](modules/6923/README.md)
* [Earlier keyword and return diagnostics](keywords-94cdd1281/README.md)
* [Six earlier local gate logs and variable bounds](earlier-gates/README.md)
* [Additional candidate C fixtures](candidate-fixtures/README.md)
