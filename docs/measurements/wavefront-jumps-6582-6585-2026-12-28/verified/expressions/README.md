# Labels in a statement expression

The first links in B1 skipped all previously visited bindings except
those outside a statement expression. The exception matters for the
initializer in progress. Setting the SSA flag at its end undoes the
effect of a label inside it. But keeping all enclosing bindings on
the slow path still cost a pass per label.

Generate braced and separate with ../../extended.c at 64, 128, 256
and 512. They put N labels in one expression or one in each of N,
after N locals. Use the same -std=gnu17 driver and counter commands
as in the surrounding directory. Step counts in the last eight B1
rows of guarded-before.tsv were N × (N+3) and N × (N+2). The change
clears just the top skip link as a statement expression returns.
guarded-after.tsv measures 2N+2 and 3N respectively. Every one of
the 16 objects matched unmodified main and ran, before and after.

For the negative control, omit only the reset of
`fc->loc_undo[saved_loc - 1u].entered` in wf_sink_eval_rare_atom.
The new after_expression in src/samples/compiler/opt/exec/verified.c
then fails --opt-strict --opt-verify as in mutation.txt. Global
linkage matters here because otherwise the whole function can go
away. The two unmodified and changed -O2 --wf-opt objects were
identical at e12516856ab84e121fd5ef3aff2c1425deb70d38339c66d4be475b3ee29da69e
and ran like Clang -O2 (verified.txt).

first-gate.txt records the run on 72ff6a424. With equiv still running
the sanitized IR suite reached its 120 s process limit. Running that
binary alone with the same timeout, ASAN_OPTIONS=detect_leaks=1:halt_on_error=1
and UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 passed all 25
groups. The separate MSan, TSan and equivalence gates passed too.
supplement.txt records the 884 sources per reader under ASan and
UBSan at tile target 31. Expected statuses match with either
buster-wf-san or buster-opt-san --wf-opt -O2. The Flash successes,
the alignment cases and the four clipped programs also ran.
