# Experimental C2y

[N3998 clause index](n3998.tsv) · [Annex page index](n3998-annex.tsv) ·
[Option tests](../../gates/6740/README.md) · [Query tests](../../inventory/README.md)

Use [N3998](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3998.pdf) as a
dated working draft. Keep proposals, compiler extensions and adopted wording
separate. At `3fb216ac2` neither driver accepts the four C2y and GNU2y
option/environment combinations. No C2y conformance credit follows from
an earlier GNU extension with the same spelling. GCC 16.2.0 reports
202500L, Clang 23.1.4 reports 202400L. Neither value establishes an
implementation of this draft.

| Draft location | What to check | Current boundary |
| --- | --- | --- |
| 6.2.6.3 | Pointer and null pointer representations | Check against each target ABI |
| 6.4.5 | Integer, floating and character literal rules | Compare the mechanisms with C23 before treating a renamed heading as a change |
| 6.5.4.5 | `_Countof` on complete arrays and variably modified arrays | Test constant evaluation, single evaluation and constraints |
| 6.6.2 | Constant range expressions | Compare the GNU range extensions with the draft rules |
| 6.10.10.2.1 | `__COUNTER__` in expansion and rescan | Check cached headers, skipped groups and bounds |
| 6.11.5 | Future directions for octal integer literals | Keep the distinction between obsolescence and mandatory diagnostics |
| 7.18.19 | Bit and byte utility for 8-bit memory reversal | Verify the header, integer types and runtime behavior separately |

The table names examples to check in the full 912-row main-clause index.
It is not a list of all changes. Use [the source recipe](../README.md)
to reconstruct the page references.
