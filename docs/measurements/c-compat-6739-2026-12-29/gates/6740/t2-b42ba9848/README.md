# Selector after the T2 declaration and type changes

[Signed source](https://github.com/buster14a/buster/commit/b42ba9848ec26a7eb366af3eaec2702ee474122c)
· [16 gates](wf_gates.log) · [Hashes](binary-sha256.txt) · [Cache tests](cache-tests.log)
· [Procedure and test sources](../refresh-0bbee4378/README.md).

The new main parent includes the changes to variably modified types in
[#6694](https://github.com/buster14a/buster/pull/6694). The same six
tables were rebuilt in clean directories using the procedure for
0bbee4378 and the binaries listed here. Each file compares byte for
byte with the corresponding earlier result. There are 973 data rows.

| Comparison | Result |
|---|---|
| [Dialect macros](dialects.tsv) | 128 rows. Both drivers match the reference profile through C23 in 60/60 cases each. Four experimental C2y profiles each are unsupported. |
| [Edition controls](edition.tsv) | 240 rows. Both drivers and strict optimization pass 5/24 C23 cases and 6/24 in GNU23. |
| [Checked integer arithmetic](checked.tsv) | 150/150 calls and types pass. |
| [Translation phases](ctran90.tsv) | 160 rows. All five configurations pass 16/16 in C90 and 14/16 in GNU90. |
| [Trigraph modes](trigraph.tsv) | 135 rows. GCC, Clang, both drivers and strict optimization agree on cases 3–5 in nine other modes. |
| [C99 integer header](cstdint.tsv) | 160/160 pass. |

## Separate module checks

[At this exact head](b42ba9848-exact.log) the unchanged checker reports
eight inherited findings in 19,846 uses. Comparing with the table from
[#6883](https://github.com/buster14a/buster/pull/6883) and
[#6894](https://github.com/buster14a/buster/pull/6894) leaves
[one stale entry](b42ba9848-combined.log). The
[three-way correction](b42ba9848-triplet.log) additionally includes
[#6909](https://github.com/buster14a/buster/pull/6909) using
`build/modules --table NEW check --before OLD`, with NEW from
[c79797ab1](https://github.com/buster14a/buster/commit/c79797ab14445e158f1379e29a707ae0b9cd7d08)
and OLD from this head. That comparison has no findings.

A separate [signed integration](https://github.com/buster14a/buster/commit/5cba5b4b1a10663230ed5f1d95fc12515b92fe91)
joins the selector, the three table changes and main through
[#6887](https://github.com/buster14a/buster/pull/6887). It retains
the new scope fields. The [plain check](ad71-all.log) and
[comparison against ad71cd414](ad71-before.log) on this integration
both report zero problems in 19,856 uses.

Rerun the exact module gate, source review, hosted CI and applicable
performance qualification on the final candidate. Earlier hardware
results are specific to their recorded commit.
