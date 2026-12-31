# Buster C handoff · 31 December 2026

[Coordinator handoff](https://github.com/buster14a/buster/issues/6739#issuecomment-8253651846) · [Scoreboard](https://github.com/buster14a/buster/issues/6739#issuecomment-8169079930)
· [Source guide](https://github.com/buster14a/buster/blob/121f20e2cd45f65504e7a6a24e8e15cac48b23d1/docs/c-compatibility.md)
· [Recheck on main](../recheck-121f20e2c/README.md)
· [Full matrix index](../README.md)

**Coverage is incomplete.** The reference point is
[121f20e2c](https://github.com/buster14a/buster/commit/121f20e2cd45f65504e7a6a24e8e15cac48b23d1) on Linux x86-64.
The 12:05 UTC GitHub snapshot records 26 non-draft PRs, 11 merged and
15 open. The 15 have newer maintainers. Their current PR discussion
and the project's queue decide admission. Never fast-forward the
December 29 C23 branch stack over those heads.

| Handoff file | Use |
| --- | --- |
| [pull-requests.tsv](pull-requests.tsv) | Exact heads and bases, merge state, check counts, review and takeover links for all 26 PRs |
| [work.tsv](work.tsv) | 47 released work items with attribution, selected source, merge base, conflicting paths, release link and next step |
| [branches.tsv](branches.tsv) | 63 source tips, including 19 alternatives and intermediate integrations. Select a row by issue and immutable commit |
| [Additional C cases](../candidate-fixtures/README.md) | 15 sets of candidate controls, their authorship and any historical runs |
| [Earlier gate logs](../earlier-gates/README.md) | Six earlier runs and strict refusal evidence for variable bounds |
| [Keyword diagnostic history](../keywords-94cdd1281/README.md) | The failing and fixed aggregate diagnostic and the corrected supplemental fixture |

## First decisions

1. **Check the last claim on the issue.** This session released its
   coordination and integration scopes. Other owners' claims stand.
   No job from this session is using the 9700X. The work list contains
   43 checkpoints for further integration, one archived implementation
   whose fixtures are going to [#6957](https://github.com/buster14a/buster/issues/6957), and three
   issues without a source change. A checkpoint is not a PR.
2. **Reproduce the original gap on the current main branch.** The shared
   constant path changed in [#7016](https://github.com/buster14a/buster/pull/7016). All four module
   table PRs have merged. At the pinned revision, 30 unfinished tips
   conflict in lower.c, 29 in pp.c and 22 in lower_constant.c.
   Start with just one independently useful change and its tests.
   Cases that cross translation units need the real caller and callee ABI.
3. **Check both drivers and both mode families.** Keep regular optimized
   fallback, strict refusal, correct rejection and wrong value as distinct
   outcomes. Test query, declaration, expression type, folding, emitted
   instructions or helper, ISA and public header separately. Run the
   required local gates, use hosted CI before machine qualification and
   qualify a final source-cleared candidate through the shared queue.
   Copy no timing verdict to a changed head.
4. **Update the feature row with exact evidence.** The
   [standards map](../clauses/README.md), [name index](../index/README.md),
   [per-name status](../status/README.md), [header types](../header-types/README.md)
   and [ISA profiles](../isa-profiles/README.md) use different snapshots.
   Keep [experimental C2Y](../clauses/experimental.tsv) outside the
   through-C23 denominator. An inventory entry, a refused translation or
   a positive query alone supplies no implementation credit.

## Trackers

* [#5630](https://github.com/buster14a/buster/issues/5630) covers independent reference and validation
  profiles. Record compiler, linker and optimizer results separately.
* [#6202](https://github.com/buster14a/buster/issues/6202) closed. Its shared type, constant and
  initializer rules are the starting point for the remaining work.
* [#5564](https://github.com/buster14a/buster/issues/5564) remains the diagnostic tracker. The
  [earlier 23,176-case runs](../sema-5752/README.md) predate later T4
  work and [#7172](https://github.com/buster14a/buster/pull/7172). Retain the matching valid cases.
* [#5565](https://github.com/buster14a/buster/issues/5565) covers builtins, atomics and library
  support. See [the fresh observations](../recheck-121f20e2c/README.md)
  before using any December 29 refusal count.

## Selected source by issue

The conflict count is a Git merge result, independent of how much of
the feature works. The last column identifies the next verification
or design decision. Check the issue for later changes.

| Issue | Feature | Checkpoint | Conflicted files | What to check next |
| --- | --- | --- | ---: | --- |
| [#5915](https://github.com/buster14a/buster/issues/5915) | Universal character names | [d7f72a86c](https://github.com/buster14a/buster/commit/d7f72a86ca92812818a47729db8a010c84cdc795) | 3 | Recheck C99 escapes against raw UTF-8 and C23 identifier rules. Keep the 40 reported improved token cells in the suite until both drivers agree with pinned references. Track normalization separately. |
| [#6758](https://github.com/buster14a/buster/issues/6758) | 128-bit byte swap | [427334e0a](https://github.com/buster14a/buster/commit/427334e0aead9ba22aa5301f642d69625fe03b35) | 4 | Verify the unsigned 128-bit signature, byte positions, query and static initializers. Keep the GCC extension separate from Clang availability. |
| [#6767](https://github.com/buster14a/buster/issues/6767) | C23 bit-precise integers | [2da6e881a](https://github.com/buster14a/buster/commit/2da6e881a1aaae619574ac3596f230f3e9b3eade) | 12 | Start from the BSS integration, then audit signed and unsigned widths, integer promotions, static storage and SysV calling convention separately. Preserve the active constant path from #7016. |
| [#6768](https://github.com/buster14a/buster/issues/6768) | C23 ellipsis-only functions | [b81afd6ed](https://github.com/buster14a/buster/commit/b81afd6ed82a23c788a746da61dd5023ff0f878b) | 10 | Repeat the C23 va_start controls and GNU17 old-style float calls in openargs cases 2, 3 and 9. The original implementation produced wrong values in optimized execution even with verification enabled. |
| [#6769](https://github.com/buster14a/buster/issues/6769) | UTF-8 character constants | [e20090bee](https://github.com/buster14a/buster/commit/e20090beecfeee8a448a76ff88ba8ea16525e46d) | 2 | Recheck C17 rejection and the C23 character type, then confirm the existing diagnostics in cases 17 and 18. Keep UTF-8 string types in #6830. |
| [#6770](https://github.com/buster14a/buster/issues/6770) | Fixed underlying enum types | [059dcba41](https://github.com/buster14a/buster/commit/059dcba4193fe70a06b666c8617bd22e5d50824c) | 8 | Preserve the defined flag when merging with the current tag walk. Exercise forward declarations, the actual representation and full-width enumerators at the signed and unsigned limits. |
| [#6771](https://github.com/buster14a/buster/issues/6771) | C23 constexpr objects | [8a64e97a3](https://github.com/buster14a/buster/commit/8a64e97a3b434a70accb07179fe293a35f6409a4) | 9 | Reconcile the T4 checkpoint with #7016 before repeating block and file-scope initializers, address constants and diagnostics. Keep constexpr compound literals in #6911. |
| [#6772](https://github.com/buster14a/buster/issues/6772) | C23 nullptr | [465ad43b9](https://github.com/buster14a/buster/commit/465ad43b9b20c41b16a4bfa09537b4336801d971) | 9 | Check conversion and generic selection with the refreshed type rules. Recheck stddef.h with #6859 because typeof(nullptr) needs both features. |
| [#6773](https://github.com/buster14a/buster/issues/6773) | C23 attributes | [c53eef731](https://github.com/buster14a/buster/commit/c53eef731903ebf887e663c9f848bbf23a4cd2ae) | 15 | Compare nodiscard semantics, placement and __has_c_attribute dates to the pinned attribute tables. Parsing an attribute alone leaves its behavior unverified. |
| [#6779](https://github.com/buster14a/buster/issues/6779) | GNU local labels | [d1f608306](https://github.com/buster14a/buster/commit/d1f608306c043923b0a880e070dee8206848d122) | 8 | Check nested statement expressions, duplicate names and jumps across scopes in both drivers. Keep computed-goto and ordinary label resolution working. |
| [#6782](https://github.com/buster14a/buster/issues/6782) | NaN and infinity builtins | [aa36ad1c3](https://github.com/buster14a/buster/commit/aa36ad1c3f32856edcd8b112cc7fefc9e610a8b0) | 6 | Check constant and nonconstant expressions, NaN payloads, sign bits, return widths and floating exceptions. Signaling NaNs have separate work in #6783. |
| [#6800](https://github.com/buster14a/buster/issues/6800) | Identifier query | [61eec5f2d](https://github.com/buster14a/buster/commit/61eec5f2d3bcdc3cedfd18d096cad821fb48a14c) | 6 | Rebase the keyword lookup on the live selector and regenerated predefines. Retest the 506 spellings by mode, including identifiers that become keywords only in C23. |
| [#6801](https://github.com/buster14a/buster/issues/6801) | GNU asm register arithmetic | [43a4f155a](https://github.com/buster14a/buster/commit/43a4f155abb2b8756e4e8999c299847eedf60fdf) | 3 | Use the fixtures and applicable diagnostics in #6957 step 3. Leave the standalone template lowering parked. Confirm both drivers after step 4 before closing #6801. |
| [#6808](https://github.com/buster14a/buster/issues/6808) | Clang warning query | No changes | — | Start from the pinned warning groups and the current diagnostics. Test valid, unknown, malformed and concatenated strings inside and outside conditional directives. Report only genuinely supported warning groups. |
| [#6810](https://github.com/buster14a/buster/issues/6810) | Saving and restoring macros | [efbad68ae](https://github.com/buster14a/buster/commit/efbad68ae77664cebbfc02db35586d14b3e1819f) | 3 | Replay direct and macro-expanded pragmas across repeated inclusions, undefined names and nested saves. Preserve the current demand-driven header reader. |
| [#6811](https://github.com/buster14a/buster/issues/6811) | Weak aliases | [14fd50e41](https://github.com/buster14a/buster/commit/14fd50e41cb888ee7f59e13956ae30fc08062255) | 3 | Check defined function and object targets, ELF binding and external calls. Keep the direct pragma and _Pragma expansion rules distinct, including renamed targets. |
| [#6814](https://github.com/buster14a/buster/issues/6814) | Scalar half precision | [00d53cb13](https://github.com/buster14a/buster/commit/00d53cb13b68814b9a7357eb95679e1cf5e8fb6f) | 15 | Reconcile storage, conversions, call ABI, software helpers and static initialization. Retest the 764 half-precision header declarations after integration. The 273 bfloat16 cases belong to #6872. |
| [#6830](https://github.com/buster14a/buster/issues/6830) | UTF-8 string literals | [f87afe319](https://github.com/buster14a/buster/commit/f87afe319a0cbd9b2a4c8a8b4c10dc50f5d836f5) | 3 | Test C23 element types, concatenation and array initialization with #6769. Separate the character constants from the string cases 5, 6 and 15. |
| [#6832](https://github.com/buster14a/buster/issues/6832) | SSE2 qword shifts | [dbe51403f](https://github.com/buster14a/buster/commit/dbe51403f8389097185b30e97d035b5144b13479) | 4 | Port onto the current #6819 changes. Check scalar counts through and beyond 64, feature queries, static folding and public header forms. |
| [#6846](https://github.com/buster14a/buster/issues/6846) | SSE2 word shifts | [c3af1a118](https://github.com/buster14a/buster/commit/c3af1a11876f142a23cf9d751744973987a8978a) | 4 | This work builds on #6832. Test immediate and variable counts at 0, 15, 16 and larger values plus the public wrapper and static initializer. |
| [#6847](https://github.com/buster14a/buster/issues/6847) | SSE2 shifts by vector counts | [d46bf6e4a](https://github.com/buster14a/buster/commit/d46bf6e4a2ad17affdadc4940d9d04b34362c899) | 5 | Carry #6832 as a dependency. Check the low 64-bit count and ignored high lanes across the eight packed shift forms, including oversized counts. |
| [#6853](https://github.com/buster14a/buster/issues/6853) | SSE2 high products | [0998522e6](https://github.com/buster14a/buster/commit/0998522e6a3078eb801306d1ac2b8977641601e8) | 3 | Verify signed and unsigned high halves using contrasting negative and maximum lanes. Compare constant evaluation, direct queries and public intrinsics. |
| [#6854](https://github.com/buster14a/buster/issues/6854) | Integer elementwise minimum and maximum | [b747cbe8d](https://github.com/buster14a/buster/commit/b747cbe8dac1823fcf1682162c414641b997fee3) | 4 | Check signedness, equal lanes, admitted vector element types and the SSE2 wrapper results. Distinguish ordinary optimization from a fallback. |
| [#6860](https://github.com/buster14a/buster/issues/6860) | Constant evaluation query | [6e51732a4](https://github.com/buster14a/buster/commit/6e51732a4489dd60258fa6f9ca97267339a951b7) | 7 | Match each positive __has_constexpr_builtin answer to an actual supported constant expression. Rerun the C17 and C23 query tables after #7016 and keep C2Y separate. |
| [#6861](https://github.com/buster14a/buster/issues/6861) | Saturating addition and subtraction | [94f8060ad](https://github.com/buster14a/buster/commit/94f8060ad0ec3f632d0754adc2faa8835e8ec788) | 4 | Retest signed and unsigned scalar and vector limits, feature queries and public SSE2 forms. Compare constant folding against the current engine. |
| [#6862](https://github.com/buster14a/buster/issues/6862) | Rounded vector averages | [8bfac3fdd](https://github.com/buster14a/buster/commit/8bfac3fdd4730b8c7887e17e8c03c3cecc7fa641) | 3 | Verify odd sums, overflow boundaries and the unsigned byte and word forms through both the builtins and SSE2 headers. |
| [#6863](https://github.com/buster14a/buster/issues/6863) | Byte sum of absolute differences | [9fdd3b544](https://github.com/buster14a/buster/commit/9fdd3b544ea8226f0751ee11f9d8f5e00c714cfe) | 2 | Verify the two independent eight-byte groups and zero lanes against scalar sums. Check the direct query, header form, folding and lowering. |
| [#6864](https://github.com/buster14a/buster/issues/6864) | Pairwise multiply-add | [03601a81a](https://github.com/buster14a/buster/commit/03601a81a920c27b0a2958456e49dc84ba131771) | 3 | Check signed adjacent word pairs and the exceptional minimum-word product sum in the doubleword result. Preserve the specified packed wrapping behavior. |
| [#6865](https://github.com/buster14a/buster/issues/6865) | Narrowing vector packs | [9208d6e40](https://github.com/buster14a/buster/commit/9208d6e40448cd245b20f5c60d8a8963cbec8e68) | 3 | Verify the saturation boundaries and the order of the two source vectors for each signed input pack, including the unsigned destination variant. |
| [#6867](https://github.com/buster14a/buster/issues/6867) | C23 resource queries | [a47fa96aa](https://github.com/buster14a/buster/commit/a47fa96aa70dfe7b7f37a6a4743ded89d510368e) | 5 | Test found, empty, missing and parameterized resources with actual local fixtures and repeated header reads. Keep all three status constants synchronized with #6868. |
| [#6868](https://github.com/buster14a/buster/issues/6868) | C23 resource inclusion | [6d5dcfa49](https://github.com/buster14a/buster/commit/6d5dcfa4961ef2e650dc299bc5e7930ec3578f6a) | 6 | Build on #6867. Exercise byte order, limits, prefix, suffix and if_empty with direct and expanded parameters. Check missing resources and skipped conditionals separately. |
| [#6869](https://github.com/buster14a/buster/issues/6869) | Variable array sizes | [bb1051105](https://github.com/buster14a/buster/commit/bb105110526baab1f9f701b7ab10c2b6b9505da4) | 3 | Preserve the T2 changes when porting to the current expression reader. Test dynamic sizeof and side effects under strict optimization before layering #6870. |
| [#6870](https://github.com/buster14a/buster/issues/6870) | Saved variable array bounds | No changes | — | Resume from the #6869 dependency only. Capture each typedef extent once and verify changing bounds, shadowing and nested scopes in cvlasize. The interrupted work added no independent source. |
| [#6877](https://github.com/buster14a/buster/issues/6877) | Typed modf outputs | [aa62fc6e6](https://github.com/buster14a/buster/commit/aa62fc6e65185de544afb53990b8327cc5580bdd) | 1 | Check float and long double output pointers, return width, integral and fractional parts, and mismatched pointer diagnostics. Preserve the existing double form. |
| [#6878](https://github.com/buster14a/buster/issues/6878) | GNU sincos outputs | [608102cb5](https://github.com/buster14a/buster/commit/608102cb509c2a7ad1b025c5ffe06104754da64a) | 2 | Check both output pointer types, argument order, volatile inputs and the emitted math-library calls. Integrate with the live declarations and #6888. |
| [#6880](https://github.com/buster14a/buster/issues/6880) | Numeric extrema | [562d81e31](https://github.com/buster14a/buster/commit/562d81e319172aaee48e8e780400651c272d2616) | 5 | The recovered work was interrupted before a build verdict. Recheck quiet and signaling NaNs, signed zero, single evaluation and all three widths with #7016. Validate query answers only after behavior works. |
| [#6882](https://github.com/buster14a/buster/issues/6882) | Rounding-mode query | [49587b82f](https://github.com/buster14a/buster/commit/49587b82f6cede75e44ef15141e2c357c9ae6046) | 4 | Retest float.h and __builtin_flt_rounds under each supported floating-point rounding mode. Keep runtime mode changes observable and repeat the freestanding header controls. |
| [#6888](https://github.com/buster14a/buster/issues/6888) | Math argument constraints | [6bd21ca2d](https://github.com/buster14a/buster/commit/6bd21ca2de4b04269f2afc69c4f3641ba552c7a4) | 5 | Reproduce incompatible argument cases, especially struct arguments to long double functions. Compare with #6889 and preserve the positive calls in #6893, #6905 and #6914. |
| [#6889](https://github.com/buster14a/buster/issues/6889) | Math declaration compatibility | [98fa0d35c](https://github.com/buster14a/buster/commit/98fa0d35c193f3082975b83a7dc4ebb58a2d4151) | 9 | Recheck conflicting explicit declarations on cold and repeated header reads. Preserve the live declaration tracker, positive aliases and #6888 diagnostics. |
| [#6897](https://github.com/buster14a/buster/issues/6897) | Integer-exponent powers | [75dc0ea04](https://github.com/buster14a/buster/commit/75dc0ea04816d113cc06d2df1b79af56c317a91e) | 5 | Validate all three powi signatures with negative and zero exponents, helpers and library references. Record the GCC and Clang static initializer disagreement. |
| [#6898](https://github.com/buster14a/buster/issues/6898) | Typed overflow builtins | [9dadb0329](https://github.com/buster14a/buster/commit/9dadb0329d981bd3da6d90104866bfcbed0316f3) | 4 | Retest all 18 fixed signatures for conversions, overflow flags and the stored result. Compare typed pointers with the generic forms and C23 checked arithmetic. |
| [#6899](https://github.com/buster14a/buster/issues/6899) | Carry and borrow | [026550062](https://github.com/buster14a/buster/commit/0265500623e7e20b75a807b42a3ebe243922913e) | 3 | Check output pointers, nonzero carry inputs and conversions at all five widths. Keep Clang-only short forms separate from GCC queries and record strict fallbacks. |
| [#6900](https://github.com/buster14a/buster/issues/6900) | Generic bit operations | [96ea0aeef](https://github.com/buster14a/buster/commit/96ea0aeefb8d54c9f61eb243c348ee7dd85c7119) | 7 | Verify zero inputs, integer ranks, type-preserving floor and ceiling, and static folding. Keep the direct builtins distinct from stdbit.h wrappers. |
| [#6901](https://github.com/buster14a/buster/issues/6901) | Generic rotations | [b08dfdb9c](https://github.com/buster14a/buster/commit/b08dfdb9cadc1ea2a794ad45e436f53f8cb5d18a) | 7 | Layer on #6900. Check unsigned ranks and nonnegative counts including full widths. Keep the separate fixed-width queries from #6789 intact. |
| [#6910](https://github.com/buster14a/buster/issues/6910) | Static compound literal lifetime | [50942501a](https://github.com/buster14a/buster/commit/50942501ae3e7856fb85cfb36d02457e46ff2f61) | 6 | Use repeated visits to the same literal to check address identity and persistence of mutations. Keep automatic lifetime and #6911 constant contexts distinct. |
| [#6917](https://github.com/buster14a/buster/issues/6917) | Short leading and trailing zero counts | [efd20c9e7](https://github.com/buster14a/buster/commit/efd20c9e727819933ffb8925eaa11d6a24777b30) | 2 | Retain the Clang int result and the GCC short result as separate observations. Repeat baseline, LZCNT and BMI profiles and check the promoted argument type. |
| [#6919](https://github.com/buster14a/buster/issues/6919) | Nested block function prototypes | No changes | — | cfptr90 case 5 and cfuncproto90 case 10 still hit strict refusal on 121f20e2c. Restore the outer integer after the inner prototype. Keep the two typedef failures in #7189 separate. |

## Additional tracked gaps

These have their own issue discussions. Check the live owner before taking any of them.

* [#6780](https://github.com/buster14a/buster/issues/6780) — Wavefront lacks GCC’s GNU C nested function definitions
* [#6781](https://github.com/buster14a/buster/issues/6781) — Wavefront rejects GCC variable-length structure members
* [#6783](https://github.com/buster14a/buster/issues/6783) — Wavefront lacks signaling NaN builtins for float, double and long double
* [#6807](https://github.com/buster14a/buster/issues/6807) — Wavefront reports C11 features in earlier strict C modes and conflates __has_feature with __has_extension
* [#6835](https://github.com/buster14a/buster/issues/6835) — Wavefront silently accepts omitted C17 macro arguments and GNU named variadics with pedantic errors
* [#6872](https://github.com/buster14a/buster/issues/6872) — Wavefront lacks scalar __bf16 storage, conversion and arithmetic on Linux x86-64
* [#6881](https://github.com/buster14a/buster/issues/6881) — Wavefront: accept C23 empty initialization of variable length arrays
* [#6911](https://github.com/buster14a/buster/issues/6911) — Wavefront: implement constexpr compound literals in C23 constant contexts
* [#7189](https://github.com/buster14a/buster/issues/7189) — A local function declaration through a typedef in strict optimization

## Reproducing the source checks

With the named objects available, take BASE from the linked main revision
above and TIP from work.tsv. From a current checkout with the repository's
DCO tool built, run these read-only comparisons. Git merge-tree writes
its resulting tree to the object store. Exit 1 and the file list indicate
a conflicted merge. All 44 comparisons here returned that status.

```bash
git merge-base "$BASE" "$TIP"
git rev-list --count "$BASE..$TIP"
build/dco audit --base "$BASE" --head "$TIP"
git merge-tree --write-tree --name-only "$BASE" "$TIP"
```

All 44 local histories passed sign-off audit. For #6880 the local
single commit on 0c6c3389b was published using the GitHub app.
Its Git tree was checked against the local tree
`4cd3302c06fcf880d68fc9a1b8244fe65de69f84`. The app commit has
the same parent, message and sign-off trailer. Its local and published
commit IDs differ. No build result is asserted for that recovery.
Worker thread IDs in work.tsv identify the corresponding T3 Code
Neon sessions. Use the linked issue and branch history for attribution
when carrying code forward. The new evidence stays on
`codex/compat-6739` in buster-performance.
