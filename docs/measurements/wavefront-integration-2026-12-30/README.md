# Wavefront integration checks on 30 December 2026

These local checks apply to the linked commits. A checkpoint can be ahead of its open PR. The integration base was [5314f69e88](https://github.com/buster14a/buster/commit/5314f69e88). Full gate runs, source review, hosted checks and Ryzen 7 9700X qualification have separate verdicts.

## Checked arithmetic

At [51ad0a441](https://github.com/buster14a/buster/commit/51ad0a441) for [#6522](https://github.com/buster14a/buster/pull/6522), both drivers matched Clang across [5,512,704 input and type combinations](checked-arithmetic). The separate [fixture output](wide-test2.log) covers wide overflow, mixed atomic conversions, single evaluation and concurrent updates. The arithmetic comparison does not address the semantics of retrying an atomic compare-and-swap. That still needs independent source review.

## Isolated reruns

The local gate ran on a host with a four-CPU quota. The SQLite optimizer test reached its 120-second limit with other suites running on both [#6522](6522-sqlite.log) and [#6605 at fad625440](6605-sqlite.log). Running each original test executable with `--exec --dump sqlite3.wfir` on its own saved IR matched 42,346 functions over 3,271,810 inputs. For [#6677 at 1c45f4c44](6677-values.log), the value fixture reached its 300-second limit. Running `wf_gates --fixture values` separately with the saved compiler passed all 312 units. These checks do not constitute a single uninterrupted full run.

## Snapshot ownership

The [B1 operation families and T1 suite](b1plus.log) passed at [cb63af331](https://github.com/buster14a/buster/commit/cb63af331) for #6895. The snapshot test perturbs the source symbol or relocation and restores it between cases. It checks refusal of missing data, moved objects without a payload, a target beyond the imported set and an incomplete final pointer. A separate control retains a symbol with zero size.

## Driver fixtures

| Change | Revision and evidence |
| --- | --- |
| #6828 auto inference | [30d9d2595](options-6828.log) |
| #6831 pedantic diagnostics | [c977cb15a](options-6831.log), followed by a documentation change |
| #6837 keywords | [300c367d0](options-6837.log) |
| #6859 typeof | [761376fe9](options-6859.log) |
| #6874 digit separators | [ae3abd142](options-6874.log) |
| #6851 file and time macros | [d24994e8b](timedrv.log) |
| #6784 floating-point comparisons | [37924fd14](relation.log) |
| #6791 bit reversal, #6819 SSE shifts, #6816 unwind, #6848 labeled pack | [2a00d95ac, 8e8cdd1e3, fbad565cf and 92507f8b7 respectively](focused-fixtures.log) |

## Math library table

The [combined tree](https://github.com/buster14a/buster/commit/1ca698efc) for #6893, #6905 and #6914 adds all 15 names. The [library fixture](math-execution.log) matched Clang with both drivers. The optimizer ran with strict mode and verification. For `modules check buster-wf wf_opt_b1_test`, local libclang 22 needed the matching Clang 22 resource headers to parse the intrinsics. [Main](main-modules22.log) and the [combined tree](math-modules22.log) each reported the same five problems. This comparison covers only those two programs.

## Joining the C23 changes

The four PRs keep their own branches. The [first combined rehearsal](https://github.com/buster14a/buster/commit/3ccdac0ad) exposed [18 failures](c23/stack-all.log) in two fixtures despite the separate option suites passing. The generated lookup entries in #6837 still contained the token codes from before the two Boolean tokens were added. For example, `__builtin_va_start` read as `true` and `__builtin_offsetof` as `__builtin_va_end`.

[Regenerating the entries](https://github.com/buster14a/buster/commit/a781f1768) fixed [all 20 combinations](c23/fixed-keywords.log) of the two sources, five standard options and two drivers. The [updated rehearsal](https://github.com/buster14a/buster/commit/e3d08c8c5) passed the [whole options fixture](c23/stack-restored.log). The [small combined program](c23/combined.c) exercises macro overrides, inference, digit separators and `typeof_unqual` together. [Both drivers and Clang](c23/mixed.log) passed that program even before the lookup correction.

The optimizer tests also named a type table and deferred-declaration lists removed from main. The new tests assert types on actual declarations in the captured unit and inspect the capture and dialect resets. The [combined assertions](c23/stack-opt2.log) passed all 13 Opt-1 groups before the lookup correction. So did [#6859 at adaefec87](c23/opt-6859.log) and [#6828 at ae77f7ea0](c23/opt-6828.log) independently. The unsupported-option messages in those logs exercise expected rejections.

## Integrating #7052 after its merge

The merged main tree at [1c55876969](https://github.com/buster14a/buster/commit/1c55876969) equals the tree tested for #7052. The #6895 checkpoint [e5e04ca79](https://github.com/buster14a/buster/commit/e5e04ca79) has the exact tree of the rehearsal that [passed the string placement fixture, B1 operations and T1 tests](after-7052/aftertest.log). The #6605 checkpoint [db7d37aef](https://github.com/buster14a/buster/commit/db7d37aef) keeps the calls to both `wf_test_rela_tails` and `wf_test_const_string_work`. [Both passed for vector and v3](after-7052/6605-new.log).

## Local qualification for #6522

[51ad0a441](https://github.com/buster14a/buster/commit/51ad0a441) used Clang 23.1.4 and the vector host profile. No QEMU run is included. The logs substitute CHECKOUT and TMP for absolute paths and omit trailing spaces. All default checks passed across the runs below, with the original timeouts retained in the logs. There was no single uninterrupted green run.

- The [first run](gates-6522/u6522-primary.log) passed twelve gates, then timed out in the optimizer's SQLite execution. Its [isolated rerun](6522-sqlite.log) matched the IR. [C++ and calls](gates-6522/u6522-remain.log) passed.
- The [sanitizer run](gates-6522/u6522.log) timed out in the driver's self-test and in B2 execution. Running [the driver, batch and downstream checks](gates-6522/isolated-6522-san.log) separately passed, as did [B2 with 40 inputs](gates-6522/isolated-6522-b2.log). The driver rerun called the original gate routines in order without running the independent optimizer tests concurrently.
- The [generator](gates-6522/gen6522.log) matched 1,937 initializers, 6,000 expressions and 3,998 wide cases per driver. The known list accounts for the other 65 inputs. Neither driver had an unexpected failure.

## Local qualification for #6677

At [1c45f4c44](https://github.com/buster14a/buster/commit/1c45f4c44), the early IR check precedes the scan of physical moves. All default checks passed across the following staged runs with Clang 23.1.4 on the vector host. The logs substitute CHECKOUT and TMP for absolute paths and omit trailing spaces. No local QEMU result is claimed.

- The [first run](gates-6677/u6677-primary.log) timed out in the values suite. Its [separate run](6677-values.log) passed.
- The [other compiler suites](gates-6677/u6677-remain.log) reached the SQLite optimizer timeout. Its [separate execution](gates-6677/isolated-6677-opt.log) matched 42,346 functions.
- The [sanitizer run](gates-6677/u6677-save.log) timed out on the driver self-test. The [driver, batch and downstream tests](gates-6677/isolated-6677-san.log) passed outside the concurrent run. The [C++ and calls checks](gates-6677/u6677.log) also passed.

The three earlier timing misses on the previous PR revision remain a reason to hold the PR until review and fresh performance qualification are complete.

## Atomic destinations on #6522

A review of [51ad0a441](https://github.com/buster14a/buster/commit/51ad0a441) raised the possibility that a 16-byte object could reach a single-register compare-and-swap. The [caller](https://github.com/buster14a/buster/blob/51ad0a441/src/buster/compiler/lower.c#L13131-L13138) requires `wf_ty_atomic_rmw`. The [predicate](https://github.com/buster14a/buster/blob/51ad0a441/src/buster/compiler/lower.c#L10711-L10727) excludes 128-bit integers. [The floating-point test](https://github.com/buster14a/buster/blob/51ad0a441/src/buster/compiler/engine.h#L759-L762) excludes long double.

The [probe](atomic-destinations/assignments.c) and [harness](atomic-destinations/check.c) check a carry into bit 64, a long double addition and single evaluation of the address and right operand of a narrow assignment. Both drivers passed. The [C](atomic-destinations/cc.asm) and [optimized](atomic-destinations/opt.asm) disassemblies use `__atomic_fetch_add_16` for the wide integer and `__atomic_load` and `__atomic_compare_exchange` for long double. See the [symbol references](atomic-destinations/results.log). The narrow case checks evaluation counts in one thread. The threaded fixture above covers contention separately.

From the directory of the probe, with the two tested compilers on PATH, reproduce with the following commands.

```sh
buster-cc -c assignments.c -o cc.o
buster-opt -O2 -c assignments.c -o opt.o
for app in cc opt; do
    objdump -dr "$app.o" > "$app.asm"
    clang -Wno-atomic-alignment -no-pie check.c "$app.o" -latomic -o "$app-test"
    timeout 10 "./$app-test"
done
```

## Local selector checks at 5b55c5f91

The [selector](https://github.com/buster14a/buster/commit/5b55c5f91) and the [combined rehearsal](https://github.com/buster14a/buster/commit/e3d08c8c5) are different trees. These [gate logs](gates-6776) are for the selector alone with Clang 23.1.4 and the vector host profile. CHECKOUT and TMP stand for local paths. Trailing spaces are omitted. No QEMU result is claimed.

- The [first run](gates-6776/u6776-save.log) timed out in six parallel self-test fixtures. Separate runs passed for the [batch](gates-6776/retry6776-batch.log), [driver](gates-6776/retry6776-driver.log), [options](gates-6776/retry6776-options.log), [target](gates-6776/retry6776-target.log) and [references](gates-6776/retry6776-references.log) fixtures.
- [Values](gates-6776/retry6776-values.log) passed 312 units. Clang hit its 120-second limit on a separate vector-size control. On its own, `timeout 120 clang -w -c` accepted `int v __attribute__((vector_size(1ull << 33)));` and [the saved compiler rejected it with the expected message](gates-6776/large-vector.log).
- The [remaining ordinary gates](gates-6776/u6776-remaining.log) all passed. In the [sanitizer run](gates-6776/u6776.log), the driver and B2 execution timed out. The [isolated driver](gates-6776/isolated-6776-san.log) passed its self-test but reached a timeout in the all-values batch. The [batch and downstream checks](gates-6776/isolated-6776-batch.log) and [B2](gates-6776/isolated-6776-b2.log) passed separately. There was no uninterrupted full pass.
