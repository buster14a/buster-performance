# Selector after merging 5752ce0ab

[Signed integration](https://github.com/buster14a/buster/commit/0bbee437848108b0f3b250adde99035ecbfb3c15)
· [16 gates](wf_gates.log) · [Hashes](binary-sha256.txt) · [Cache tests](cache-tests.log)
· [Original procedure](../README.md) · [Previous head](../review-5dbde77e6/README.md).

The new lazy declaration test and the two selector groups all run.
The optimizer now checks 16 groups. The [exact module check](modules.log)
reports the same four findings as the parent main. [Table comparison](joined.log)
uses only the correction from [#6883](https://github.com/buster14a/buster/pull/6883)
and reports zero. The exact check must be clean on the integrated candidate.
The earlier timing evidence only applies to 5dbde77e6.

| Source | Results with this head |
| --- | --- |
| [profile.c](../profile.c) | [128 rows](dialects.tsv), byte-identical to 5dbde77e6. Both drivers match the Clang data for 60 profiles through C23. The four C2y profiles each are separate unsupported options. |
| [edition.c](../edition.c) | [240 rows](results.tsv), 5/24 in C23 with pedantic errors and 6/24 in GNU23 in both drivers and strict optimization. |
| [checked.c](../review-5dbde77e6/checked/checked.c) | [150 rows](checked.tsv), all pass. |
| [Translation phases](ctran90/ctran90.c) | [160 rows](ctran90/results.tsv), 16/16 in C90 and 14/16 in GNU90 for every compiler. |
| [Trigraph cases 3–5](ctran90/ctran90.c) | [135 additional rows](ctran90/modes.tsv), all five configurations agree across nine further modes. |
| [Integer header](cstdint/cstdint.c) | [160 rows](cstdint/results.tsv), all 16 pass per configuration in C99 and GNU99. |

Both references and all three Buster configurations translate the trigraphs
in cases 3 and 4 under C90, the 1995 amendment, C99, C11 and C17 in strict
mode. They reject the programs in C23 and every GNU mode here. Case 5 checks
that splicing does not cause a second trigraph pass. It runs in every mode.
The remaining translation controls include expansion, comments, paste,
stringization and suppression. The fixture drafts came from DeepSeek Flash
jobs `261229-081217-a647` and `261229-081212-7f07`.

Use the original procedure for the option table, edition and checked arithmetic
with `NEW` now set to the output of this head. The six status columns for
the last two suites are identical to the earlier head. In fresh directories
run each of these assignments with the
[checked arithmetic loop](../review-5dbde77e6/README.md#checked-integer-arithmetic)
starting at `set -euo pipefail`. Use `[[ "$mode" != gnu* ]]` for pedantic
selection so the ISO amendment gets pedantic errors. In the last run start
the loop at 3 and save the table as modes.tsv.

```bash
SRC=ctran90.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c90 gnu90"

SRC=cstdint.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c99 gnu99"

SRC=ctran90.c
LAST=5
TAGS="gcc clang cc opt strict"
MODES="iso9899:199409 c99 gnu99 c11 gnu11 c17 gnu17 c23 gnu23"
```
