# C23 combined checks

This is evidence for a rehearsal on [the integrated selector](https://github.com/buster14a/buster/commit/5b55c5f91). The independent changes remain separate PRs. Their individual checkpoints are [auto](https://github.com/buster14a/buster/commit/03525a648), [keywords](https://github.com/buster14a/buster/commit/a781f1768), [typeof](https://github.com/buster14a/buster/commit/d51ead941) and [digit separators](https://github.com/buster14a/buster/commit/ae3abd142). The [final comparison tree](https://github.com/buster14a/buster/commit/c254798c6) resolves their overlaps for testing. Do not merge the comparison branch.

The [first run](ucombined-primary.log) used Clang 23.1.4 and the vector host profile. No QEMU result is claimed. Four CPUs were available. All default check groups passed across the separate runs below. There was no uninterrupted full pass. Paths use CHECKOUT and TMP, and trailing spaces are trimmed.

## Failures and changes

- The auto test required a header hit before the compiler had recorded the edge. It now reuses the first input after three warmup units and still requires the hit. [Both host profiles passed](auto-header.log). The [driver self-test](combined-wf-test.log) passed with that correction.
- The two GNU bit-field cases expected a superseded diagnostic. [The updated test](retrycombined-errors.log) still requires rejection and checks the exact new message. It covered 4,998 invalid and 1,587 valid inputs.
- [The optimizer test build](ucombined-opt.log) still referenced a type table removed from main. The replacement asserts the precise pointer type and checks the emitted volatile 64-bit load at both optimization levels. The [rebuilt test](ucombined-opt-rebuilt.log) passed the B1 suite. SQLite execution timed out under load, then matched all 42,346 functions [separately](isolated-combined-opt.log).

These last changes after [e3d08c8c5](https://github.com/buster14a/buster/commit/e3d08c8c5) affect tests only. The driver and B1 test executables were rebuilt as needed.

## Other checks

- The remaining interrupted self-test fixtures passed independently for [options](retrycombined-options.log), [driver](retrycombined-driver.log), [batch](retrycombined-batch.log), [references](retrycombined-references.log) and [Windows target types](retrycombined-target.log).
- The first separate [values run](retrycombined-values.log) could not write a control object. The temporary filesystem held two interrupted Clang vector outputs occupying 5.5 GB. Repeating with a disk-backed temporary directory [passed](disk-combined-values.log) all 312 units, 2,233 refusal rows, 65 tile targets and 39 feature macros.
- [Ten ordinary gates](ucombined-tile.log) and [C++ and calls](ucombined-cxx.log) passed.
- The [concurrent sanitizer run](ucombined-sanitizer.log) hit limits on the driver and B2. The [first isolated driver](isolated-combined-san.log) also timed out. With the driver on a dedicated CPU the [batch](sanitizer-batch.log) and [remaining driver checks](stack-alone.log) passed. [B2](isolated-combined-b2.log) passed separately with the original 40 inputs.
