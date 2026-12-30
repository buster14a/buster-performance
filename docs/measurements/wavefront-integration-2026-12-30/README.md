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
