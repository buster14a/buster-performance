# C17 front-end audit across 0C and B1

For [buster#6202](https://github.com/buster14a/buster/issues/6202) and
[buster#5564](https://github.com/buster14a/buster/issues/5564), 26 December 2026.
[Measured source](https://github.com/buster14a/buster/tree/c107157f8182e09d4709a30cc589d6bdbf39ff30)
· [Reproduce a case](REPRODUCE.md) · [Rule ownership and proposed invariants](RULES.md)
· [Cost evidence and acceptance gates](COST.md) · [Summary counts](summary.tsv)

**The highest-return change is to make the answer to a C question independent of when and why
the driver asks it.** Keep the existing shared token walks, T1 types, C1 constants and separate
emitters. Resolve a declaration at its source position, decide an operation from its full C facts,
and request the effects its context permits. Keep validity separate from the ability of a backend to
emit code. The same three decisions cover a register-resident variable, the unused arm of a selection,
a delayed record definition and a call that B1 declines to optimize.

## Evidence at a glance

| Test population | 0C `buster-wf-cc -O0` | `buster-wf-opt -O2` | Intersection |
| --- | ---: | ---: | --- |
| 183 runnable programs, correct | 154 | 147 | 146 correct in both |
| Wrong, repeated exit | 22 | 27 | 20 wrong in both |
| Refused valid program | 7 | 9 | 7 refused in both |
| 401 diagnostic obligations, silent acceptance | 251 | 247 | 246 silent in both |
| Corresponding controls, fresh object and dependency file | 401 | 401 | All |
| 23,176 existing `wf_sema` cells, known failures | 7,397 | 7,401 | 7,370 shared failing cells |

These are deliberately chosen contrasts. **Do not add the populations or treat their fractions
as rates in user code.** There were 37 distinct runnable failures in the union. One program
(`mix-12`) yielded a wrong value in 0C and a false refusal in the optimizer. Seven programs ran
wrong only in the optimizer, one ran wrong only in 0C, and one was refused only in the optimizer
with 0C correct. For diagnostics, five silent misses were specific to 0C and one to the optimizer.
Both gave a message on the other 149. Some of those messages refer to a downstream symptom.

The new rows reproduce exactly on [7b7c81d0a](https://github.com/buster14a/buster/tree/7b7c81d0a91fcd162c4428dadeed119c34592afe)
after the B2 live-in change. [Hashes](receipts/recheck.txt) cover the two additional binaries and
all 13 output files. Counts of encounters and the `wf_gates` receipts use the first revision.
The audit changes no production code.

## Four observations that distinguish causes

1. **Binding is a source event.** In [visibility.tsv](visibility.tsv), `generic-enum-after`
   starts with `enum { K = 3 };` outside `main` and evaluates
   `int r = _Generic(0, int: K, default: sizeof(enum { K = 9 }));`. The return
   `10*r + K` is 39. Both drivers give 33. Moving the later declaration into an association
   type name (`generic-association-after`) gives 99 instead of 39. Dropping every unselected
   declaration and publishing every type name first fail in opposite directions.
2. **The type at definition can change storage.** After `extern int a[];` define
   `struct S { char c[_Generic(&a, int (*)[5]: 1, default: 2)]; };`.
   At that point the unknown-bound array is compatible with the five-element array.
   Put `int a[3];` before the first `struct S s;` and both drivers now report `sizeof s.c` as 2
   and reserve 2 bytes in ELF. The correct member size is 1. Moving only the demand for the
   record before completion fixes both observations. [104 observations](layout.tsv) cover four
   variants, both references, all three tile settings and four compilation arrangements.
3. **Joining two pointers can change a call's ABI.** For `int g(double)` let
   `int (*p)() = g; int (*q)(double) = g;`. The composite in `(c ? p : q)(3)` includes
   the prototype. Both point to `g`. C17 permits this combination since `double` survives default
   promotions. The optimizer puts 3 in [EDI](asm/fn-open-true-opt.asm#L44), but reversing the arms
   [converts to XMM0](asm/fn-open-reverse-opt.asm#L46). 0C and the references use the floating
   argument. The same lost type on `(c ? (void *)0 : p) + 1` with an `int *` selected changes
   [a four-byte step to one](asm/npc-step-opt.asm#L23). Both errors survive `--opt-verify`.
4. **Fallback can hide either an error or correct code.** In [calls.tsv](calls.tsv) both
   drivers diagnose `g(1)` after `int g(void);`. Both silently accept `(g)(1)` and a
   `p(1)` through `int (*p)(void)`. For `int g(int, ...); int f(void) { return g(); }`
   B1 gets as far as a count check, 0C's leaf path misses it on replay and ordinary optimization
   succeeds silently. In the opposite direction `npc-subscript` needs fallback to compile correctly.
   [Focused counts](focused.tsv) and the [raw output](results/calls.tsv) separate those paths.

## Existing matrix and change order

The [0C](receipts/sema-cc.txt) and [optimizing](receipts/sema-opt.txt) sema fixtures passed
with zero new, newly right or differently wrong cells. A green check means agreement with the
frozen inventory. [The optimizer overrides](https://github.com/buster14a/buster/blob/c107157f8182e09d4709a30cc589d6bdbf39ff30/tests/wavefront/sema/known-opt.tsv)
remove 27 failures and add 31. Looking only at the net four would hide 58 disagreements.

| Existing owner | 0C wrong / missing / false / abnormal | Optimizer wrong / missing / false / abnormal |
| --- | ---: | ---: |
| T4 redeclarations | 1 / 5,154 / 0 / 0 | 0 / 5,152 / 0 / 0 |
| C3 contexts and proofs | 12 / 161 / 1,046 / 0 | same |
| C4 expression typing | 8 / 372 / 0 / 0 | same |
| C2 static initializers | 4 / 17 / 269 / 0 | 4 / 17 / 268 / 0 |
| T5 limits | 28 / 0 / 50 / 0 | same |
| T2 declarators | 2 / 57 / 7 / 0 | same |
| C5 brace walk | 1 / 0 / 5 / 3 | 1 / 0 / 4 / 0 |
| O1 optimizing types | — | 18 / 13 / 0 / 0 |
| Outside those slices | 6 / 194 / 0 / 0 | 5 / 176 / 0 / 0 |

An abnormal end here belongs to a generated test program. The new audit saw no compiler signals.
The [names](receipts/names.txt) and [errors](receipts/errors-with-resource.txt) suites also passed
with their existing allowances. The [diagnostic pilot](receipts/diag-with-resource.txt) gets six
pairs right but matches the reference location on zero of six. Keep location visible as a
separate test target.

### Priority by coverage and cost

Order favors wrong results on defined programs, then reach across independent uses, then
the price of the narrowest fix. It is a priority order for *decisions and tests*. Preserve
[the existing slice dependencies](https://github.com/buster14a/buster/blob/c107157f8182e09d4709a30cc589d6bdbf39ff30/docs/c-types-and-constants.md#the-slices)
for the full migrations. Start the diagnostic contract in parallel so later rules can emit
messages consistently. Each count below is a witness or an exposure, never a promised number of
fixed cells. Some rows deliberately exercise the same fact from different places.

| Priority | Decision to unify | Direct evidence | Marginal cost risk and reason |
| ---: | --- | --- | --- |
| 1 | Generic selection, source order and all associations | 8 wrong in both, 4/5 false refusals, 13/22 direct pairs silent | Low on the corpus. 14/28 picker entries. Stress long and nested lists. |
| 2 | Conditional result and ABI, [#6148](https://github.com/buster14a/buster/issues/6148) | 7 optimizer-only wrong programs including 3 function calls | Low–medium. Specialize the join, 9,037 B1 reductions, keep both types. |
| 3 | C3 null proofs and evaluation demand, [#6158](https://github.com/buster14a/buster/issues/6158) and [#6161](https://github.com/buster14a/buster/issues/6161) | 7 wrong in both and 3 false refusals, 1,219 existing C3 cells | Medium. Reuse 20,923 0C constant visits, avoid folding ordinary values twice. |
| 4 | Definition-time record members, separate validation from layout | 2 wrong layouts, 36/52 crossed member cases silent in both | Medium for a position, high for full checking. 323,579 lazy 0C member tokens. |
| 5 | T4 entity, binding and publication | 28/28 same-scope conflicts silent, 2 escaped names, 5,155/5,152 T4 cells | Medium. 4,013/64,733 0C pushes see a previous value. File prototypes need separate measurement. |
| 6 | Definition-time names in bodies, [#6172](https://github.com/buster14a/buster/issues/6172) | 1 0C-only wrong result and 5 0C-only silent cases | Medium. Reuse per-name histories on late reads. |
| 7 | Declarator bounds and dimensions, [#6078](https://github.com/buster14a/buster/issues/6078) | 3 deep shapes fail, 5 negative extents and misplaced `static` silent | Low for cold extent validation, medium for changing type construction. |
| 8 | Callable and arity | 16/19 silent including direct variadic and computed callees | Low on indirect and leaf paths, higher on 84,262 direct 0C entries. |
| 9 | Initializer position and destination | 6/10 direct pairs silent, 12 legal override/continuation controls pass | Low at a designator, high per byte or dense element. Retain the scalar runs. |
| 10 | Modifiable and addressable designations | 30/31 silent plus recurring assignment cases | High. 51,891 inline 0C assignments and 6,999 statement shortcuts. |
| 11 | Contextual assignment conversion | 19/23 silent across fixed calls, assignments, casts and return form | High on all values, lower at known destinations. Separate policy-only rows. |
| 12 | Operator shapes, including [#6427](https://github.com/buster14a/buster/issues/6427) | 14/17 postfix and 14/24 other operand obligations silent | High on 197,281 member and 82,058 inline binary steps. |
| 13 | Statement control and labels | 6/20 silent including two verifier failures | Low for 1,268 switches. Keep common scalar tests inline. |
| 14 | Residual checking of unreferenced bodies | 10/10 silent, against 2/10 when forced, plus a missed static assertion | Highest risk. Up to 2.26 M saved 0C token occurrences here. Test prefix reuse and large single units first. |

T3 (specifier sets), C2 (static values), the rest of C4 and C5, then O1/O2 stay with the
existing tracker. The absence of a new T3 failure count gives no assurance of parity. Use the
phrase reader's keyword table for the cold reader and cross the keyword sets through both.
C2 should consume C1's address and object facts before C5 unifies the brace cursor. C4 replaces
the separate type parser after C3. Preserve [#6167](https://github.com/buster14a/buster/issues/6167)'s
`sizeof *&"abc"` test there. O1 then removes the second type/dimension authority while keeping
target alias metadata separate. O2 removes the optimizing constant and initializer readers after
the shared users cover them.

## How the tests were judged

Linux x86-64, AMD EPYC 9V74 cloud CPU, Clang 23.1.4 and GCC 14.2.0. Use the x86-64 Linux data
model, alignment and ABI for numeric sizes. The [runner](audit.c) made 11,901 compiler observations
on 183 programs and 412 diagnostic/control pairs. It ran the release optimizer at levels 1, 2 and
3, and separately with verification and strict no-fallback mode. The normal levels and verification
agreed on all 183 programs. Strict reported 16 fallback cases among the programs, four among
the 412 controls and 40 among the 247 silent C17 pairs. Of the latter 247, the other 207 stayed
silent even under strict. The verifier alone rejected five (`switch-float`, `switch-ptr`,
`unary-minus-ptr`, `unary-bit-float` and `ternary-arms`) for IR type errors. None is a
satisfactory front-end diagnostic.

### Programs

The [run](run.tsv), [values](values.tsv), [visibility](visibility.tsv) and [forms](forms.tsv)
tables contain complete independent programs and expected exits. The 37 failures have agreement
from Clang and GCC at `-O0` and `-O2` and from Clang with UBSan. Both executions matched for
each compiled program. References and sanitizers cross-check the review of the C rules.
They cannot prove defined behavior. Examples use initialized inputs, sequenced changes,
compatible prototypes, the correct default promotions and in-bounds or permitted one-past
pointer operations. Unevaluated division, increments and comma operators test their precise
contexts. No program depends for its expected result on evaluating an overridden side effect,
overflowing a signed value or calling through an incompatible function pointer.

Two reference exceptions are retained as controls, excluded from every Wavefront defect claim.
Clang pedantic-errors treats `(_Bool)2.5` in `ice-bool` as a GNU fold. C17 6.6p6 permits
an immediate floating constant cast to integer type. GCC and Wavefront return 1. GCC returns
7 for `replace-copy`. Clang and Wavefront preserve the untouched copied member and return 57
(6.7.9p19 and example 12). The depth rows demonstrate loss of an axis. The translation
limits in 5.2.4.1 concern minimum capacity. We test silent truncation separately from diagnostics.

### Diagnostic pairs

The C17 paragraph is recorded on each row, checked against [WG14 N2310, marked changes
to C17](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n2310.pdf) using the C17 text.
Under 5.1.1.3p1 one diagnostic per TU containing a syntax or constraint violation suffices.
An undeclared primary is a syntax error (6.5.1p2, footnote 94). `_Static_assert` also has its
own diagnostic requirement. Distinguish the language obligation from a project's choice to
refuse, Clang's default warning policy and location quality.

* **401** rows (381 `constraint`, 20 `warn`) test ISO diagnostic obligations.
  `warn` flags cases for severity review. The references' GNU settings sometimes warn, sometimes
  reject and sometimes accept silently, depending on the operation. For example, both warn at
  `assign-drop` and reject `assign-null` where the source is an integer variable.
  Both references diagnose all 401 in the strict runs except for Clang's silence on
  `const-array-of-records`. C17 6.3.2.1p1 explicitly includes member and element recursion.
  GCC diagnoses it and diagnoses `inc-bitfield` as a warning. A missing required message is
  counted only for success, empty captured streams and fresh products.
* **Three** `policy` rows isolate constraints imported by “as if” conversions in 6.7.9p11
  and 6.8.6.4p3. These are tracked separately. Different-scope incompatible declarations
  under 6.2.7p2 and duplicate external definitions under 6.9p5 are also unsuitable for
  inferring a mandatory diagnostic from an example of undefined behavior.
* **Eight** [extension pairs](profile.tsv) are kept outside the 401. All eight invalid ISO sides
  are silent in both Wavefront drivers even with `-pedantic`. The [CLI](https://github.com/buster14a/buster/blob/c107157f8182e09d4709a30cc589d6bdbf39ff30/tools/wavefront/wf_cli.c#L84-L90)
  currently discards that flag. Keep the project's GNU extensions usable and test their
  pedantic diagnostics separately. Preserve the supported warning-plus-object contract.
* The raw files in [results](results/) use the same basenames as the cases. In [summary.tsv](summary.tsv)
  `miss` means a wrong execution for a program and silent success for a diagnostic case.
  `strict_fallback` refers only to the tested side. All 412 controls compiled through both
  normal drivers. Every Wavefront refusal removed both stale products and every success
  replaced both in this run.

### Why use the same violation in several locations?

[contexts.tsv](contexts.tsv) crosses ten violations with eleven forms. Both drivers give a
message on eight live forms, three under ordinary `sizeof`, three in a generic key, eight
in a selected association, zero in an unselected one, zero in an uncalled static inline
body and eight after adding a call. Checking the skipped paths alone still leaves the const
assignment and floating index wrong in *all* positions. The conditional form has eight versus
seven messages. [records.tsv](records.tsv) crosses thirteen member faults with four demand
patterns. Only a failed assertion gets a message with an unused record or a pointer to it.
Seven do when a size or member is required. Six survive every demand. These separate
visit coverage from an absent rule. [generic.tsv](generic.tsv) separately locates the
128-type prefix at which duplicate detection fails.

[place.tsv](place.tsv), [calls.tsv](calls.tsv), [control.tsv](control.tsv),
[declarations.tsv](declarations.tsv) and [demand.tsv](demand.tsv) isolate each decision.
Use the paired valid unit and the corresponding valid execution too. A compiler that refuses
both sides has fixed nothing.

## Provenance

Original tests and measurement helpers for this audit. External compiler and system headers
and the project's verified corpus were used to build and measure. No copies of the reference
standard, header trees, corpus sources or binaries are included. The small disassemblies
come from compiling the programs here. [Reproduction and limitations](REPRODUCE.md)
cover the deployment paths, commands, headers, counters and controls.
