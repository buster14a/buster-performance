# GCC's C torture `execute` tests on buster-wf-cc (buster#5637)

Every program of GCC 13.2.0's `gcc.c-torture/execute` (1,613) and its `ieee` directory (67), compiled by `buster-wf-cc`
and run, on 2026-12-22. `execute/builtins`, whose tests need their own support library, is not included.

**Not a 9700X record, and nothing here is a timing.** A cloud container ran everything (4 virtual CPUs, Ubuntu clang
23.1.8, gcc 13.3.0). Every number is a count.

- buster `main` at `c03ccb09c84aceaa3ea5f724cae41b9f562ce1c4`, built with the guide's command and `-march=native`.
- `gcc-13.2.0.tar.xz` from ftp.gnu.org, SHA-256 `e275e76442a6067341a27f04c5c6b83d8613144004c0413528863dc6b5c743da`.
  The tests are GPL-licensed parts of GCC; none is copied here, only their names and results.

## Method

1. **As written.** Each test with its own `dg-options` for x86-64, linked by clang with GNU ld. References: gcc `-O0`
   and clang `-O0` (with old C allowed). Each program ran in its own directory with no network and an 8 s limit.
2. **Patched.** A refused test was copied and changed until it compiled or met a refusal the script doesn't know:
   missing prototypes added, `__builtin_X` mapped to libc's `X`, the implicit `int` written out, options about
   optimization dropped, and in a second pass a few floating builtins replaced by expressions. The references ran the
   patched copy too. The `patch` column says what was changed.

A pass is exit status 0: the tests check themselves and call `abort`.

## Result

| Class | Programs |
| --- | ---: |
| Passes as written | 551 |
| Refused with a diagnostic, passes once patched | 978 |
| Refused with a diagnostic, also after the patches | 76 |
| Refused, and fails once patched | 47 |
| Compiles as written, then wrong or doesn't link | 28 |
| **Total** | **1,680** |

gcc passes 1,676 as written and clang 1,609; both pass 1,608, of which `buster-wf-cc` passes 546 as written and 964
more once patched.

The first refusal of the 1,101 refused programs: a builtin (402), implicit `int` (371), an undeclared function (263),
an option (38), other (27).

The 75 failures by cause:

| Cause | Programs | Issue |
| --- | ---: | --- |
| Nested functions accepted (clang refuses them) | 12 | buster#5858 |
| Variable length arrays: zero-sized objects 6, a parameter's size not evaluated 3, in a struct (gcc only) 6 | 15 | buster#5560 |
| Vectors: casts to and from integers, block-scope types | 7 | buster#5573 |
| Empty `asm` template with a tied output | 5 | buster#5856 |
| `alias` of an object | 3 | buster#5855 |
| Side effects in `__builtin_expect`, `va_end` | 2 | buster#5862 |
| Label difference in a static initializer | 1 | buster#5857 |
| `aligned` on a function | 1 | buster#5861 |
| Hand-written `offsetof` through a cast to `unsigned` | 1 | buster#5590 |
| `typeof` in `va_arg` | 1 | buster#5565 |
| `always_inline` without an external definition | 1 | buster#5830 |
| **Not defects:** an option the patch dropped 12 (11 of them `-fgnu89-inline`), gcc-only behaviour where clang agrees with Wavefront 9, a change made by the patch 3, a test that relies on undefined behaviour or a builtin 2 | 26 | |

Two refusals are of valid C17: buster#5859 (`930513-1`) and buster#5860 (`921019-1`).

## Compared with 2026-12-20

That run (buster#5584 to #5592) counted 1,397 passes of 1,591 programs, with its own set of patches, so the counts
don't compare exactly. What changed is the kind of result: the constructs that used to compile to nothing are refused.

## Files

- `results/results.tsv`: one row a program: class, cause or message, both references, options, patch.
- `scripts/`: `t.py` (as written), `p.py` and `q.py` (the two patch passes), `final.py` (classes; `NEW` there became the
  issue numbers above). They hold the container's paths.
