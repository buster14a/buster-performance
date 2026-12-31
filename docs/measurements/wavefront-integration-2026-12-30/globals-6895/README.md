# Standalone global snapshots for Buster #6895

[Review head](https://github.com/buster14a/buster/commit/8e0888abbdce84b56b5df7691043ba8ad5eba384) with #7052 integrated at [e5e04ca79](https://github.com/buster14a/buster/commit/e5e04ca797536c3d540d76e2dfe5b36f0718113f). The trial merge with main at 5b305c1e2 is clean and has tree `ad597d10e4bab77c5b901ddae95cc0c37ab93d91`.

## Regression

A relocation in .tdata can target anonymous .data even when .data itself has no relocations. In a fault injection with a missing byte buffer, the old helper would allocate a symbol without populating its bytes. The [failing control](snapshot-guard-before.log) and [corrected run](snapshot-guard-after.log) use the same test. The regression checks the failure return, unchanged sentinel and unchanged symbol count. It is an injected inconsistent state, with no known ordinary source reproducer.

The B1 test command used `--op-families --run-b2 --t1-self-test`. The [test source](https://github.com/buster14a/buster/blob/8e0888abbdce84b56b5df7691043ba8ad5eba384/src/tests/compiler/opt/b1.c#L4842-L4932) also exercises a truncated initializer, a named section, an unavailable relocation target, a partial pointer at the end of a section, a zero-sized object and an exhausted backing store. The regular object-producing path keeps the original section. Only a detached module requires these copies.

## Staged checks

Clang 23.1.4 and pinned wavefront inputs. The vector build and self-tests began at e5e04ca79. The [initial log](u6895-primary.log) includes timeouts for the target build and value fixtures. Both ran separately on that revision. See [target](retry6895-target.log) and [values](retry6895-values.log). The additional standalone-only guard and B1 regression are in the subsequent [optimizer run](u6895-opt.log), which includes all 42,346 generated functions and 3,271,810 inputs. See [the other vector groups](u6895-tile.log), [C++ and calls](u6895-cxx.log), [sanitizers](u6895-san.log) and [the stage log](6895-progress.log). The sanitizer driver reached its local time limit. Its isolated run uses the same sanitizer binaries.

Logs use CHECKOUT, TMP and LOCAL for paths and omit trailing spaces. These are local correctness checks. Hardware measurements and hosted status are separate.

## Post-import rollback

[Fault injection](rollback-6895.c) calls the real object append path. It gives an imported symbol an existing object identity, places two later symbols in data and BSS, and then forces a failure on the third reference. The first run tries an imported symbol without a home. The second uses a global whose initializer needs five bytes but has four. Both [diagnostics and rollback checks](rollback-6895.log) passed under ASan, UBSan and leak detection. The harness asserts the original symbol count, section sizes, alignment, data bytes, relocation counts and pre-existing identity. It checks all new home slots after both refusals.

The initial harness expected two rollback entries on both refusals. The failed later symbol has its own slot too, so the corrected assertion expects exactly two entries for the missing import and three for the truncated new global. The object and all home slots must be restored in either case.

Run on the review revision from the compiler repository root with Clang 23.1.4 and `PROBE` pointing to the C file.

```bash
mapfile -d '' -t flags < <(BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
clang "${flags[@]}" -O0 -Isrc -Wall -Wextra -Werror -Wno-unused-function -Wno-undefined-internal -fno-strict-aliasing -fsigned-char -ffp-contract=off -ffunction-sections -fdata-sections -Wl,--gc-sections -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer "$PROBE" -o build/rollback -lm
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 build/rollback
```

## Supplemental checks

The [sanitizer driver and remaining checks](isolated-6895-san.log) passed in isolation. The [v3 optimizer gate](supplemental-6895-v3.log) timed out on the SQLite execution step. The [isolated retry](supplemental-6895-v3-exec.log) used that gate's `wf_opt_b2_test --exec --dump sqlite3.wfir` and passed on 3,271,810 inputs. See the [supplemental run log](supplemental-6895.log).

The [equivalence run](supplemental-6895-equiv.log) passed with `wf_gates --only equiv --arch vector --other-arch v3`. Each driver emitted identical object bytes across the two host versions for all 1,913 objects checked, 3,826 pairs in total. The separate comparison against Clang includes partial and undecided cases. See the categories in the log.
