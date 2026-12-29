# Per-name work and evidence

[Project scoreboard](https://github.com/buster14a/buster/issues/6739#issuecomment-8169079930)
· [Signatures, dialects and feature queries](../index/README.md)
· [Function types and macro visibility](../header-types/README.md)

Each of the 8,491 builtin candidates and 7,897 x86 header names has a row.
These source lists overlap and include aliases, implementation helpers,
language-specific declarations and target-specific entries. They are
open inventories. Their sizes cannot establish an applicable feature count.
No row assigns conformance credit for a refusal or for a feature query.

| Table | Rows | Interpretation |
| --- | ---: | --- |
| [Common](common.tsv) | 4,069 | Target-independent, library, atomic and language candidates |
| [x86](x86.tsv) | 4,406 | Target registrations and related names |
| [Experimental](c2y.tsv) | 16 | Names restricted to Clang's C2Y_LANG in these inputs |
| [Compiler header API](header.tsv) | 7,897 | Union of the pinned function and function-like lists |
| [Selected cases](samples.tsv) | 277 | Results for 234 builtin names and 40 API names, with two builds for each of the three sign counts |

## Reading a row

The provisional `inspect` category identifies the next applicability check.
`declaration` in a builtin row locates the physical line in
[common](../index/common.tsv) or [x86](../index/x86.tsv), with GCC type and
instruction keys and Clang type, language and feature strings. Use
[names.tsv](../index/names.tsv) for registration sites. The four digits
in `query_0` give hosted GNU17 `__has_builtin` results for GCC 16.2.0,
Clang 23.1.4, buster-cc and buster-opt at `ddd68523f` in that order.
Other modes, freestanding and constant-evaluation queries are separate
[per-name profiles](../index/README.md#dialects-hosted-and-freestanding).
The experimental table is only the subset with the explicit Clang language
guard. Experimental mode observations exist for the other names too.

In an API row, `macro_0` gives the GCC bit, then the common Clang and
Buster bit from the [20-profile comparison](../header-types/macros/runs.tsv).
The generator verifies the equality before combining columns.
`clang_fn_line` is the line in
[the Clang -O2 list](https://github.com/buster14a/buster-performance/blob/dadfa01207/docs/measurements/c-compat-6739-2026-12-29/headers/O2/clang-fns.tsv),
or zero without a declaration probe. The three declaration outcomes
are Clang, cc and opt at `9484ea1fc`. P requires all three type checks.
R records a rejected probe, including Clang's nine direct-call restrictions.
The [header index](../index/README.md) locates both compilers' forms,
target attributes and direct builtin mentions. The 1,037 half-format
first errors point to #6814 or #6872 without claiming that the scalar
implementation alone resolves each declaration.

`evidence` refers only to the sample sets below. A dash means no sample
in this join. The [wider scoreboard](https://github.com/buster14a/buster/issues/6739#issuecomment-8169079930)
also tracks other suites. A number in `issue_or_pr` locates a Buster
issue or PR. #6739 is the outstanding inventory queue. #5565 is the
shared atomic tracker. Neither assigns work to an existing claimant.

## Sample semantics

[Sample fields](samples.tsv) are independent. In each field read cc,
opt, then strict opt. P means all sampled observations for that field
passed. R means refusal, L link failure, W incorrect execution, M mixed
outcomes and a dash no test. The query digits are actual answers. The
assertion and static initializer columns are distinct. A type P in a
runtime program requires the program including its type condition to
succeed. Check the original logs before interpreting opt results as B1
lowering. A fall back to O0 never establishes strict optimization.

| Evidence | Revision | Test and lower-level evidence |
| --- | --- | --- |
| [mathfn](../mathfn/README.md) | 9484ea1fc | 183 calls per dialect, separate type and initializer checks, hosted GNU17 queries |
| [bits](../observations/bits/results.tsv) | a971d14ad | C17 result type, integer static assertion and volatile runtime independently |
| [reverse](https://github.com/buster14a/buster-performance/tree/dadfa01207/docs/measurements/c-compat-6739-2026-12-29/gates/6753) | c97f249f3 | Four widths, expression, assertion and initializer in ISO and GNU modes |
| [sign](https://github.com/buster14a/buster-performance/tree/dadfa01207/docs/measurements/c-compat-6739-2026-12-29/gates/6757/review-489b8a128) | 489b8a128 | Three widths, including the branch's missing assertion path |
| [relations](https://github.com/buster14a/buster-performance/tree/dadfa01207/docs/measurements/c-compat-6739-2026-12-29/gates/6742/review-164e4e38a) | 164e4e38a | Six predicates, three precisions. See the [subsequent verification](https://github.com/buster14a/buster-performance/tree/dadfa01207/docs/measurements/c-compat-6739-2026-12-29/gates/6742/review-7655c9856) for the updated PR |
| [rotations](https://github.com/buster14a/buster-performance/tree/dadfa01207/docs/measurements/c-compat-6739-2026-12-29/gates/6756) | a975291aa | Four calls together, with width and side-effect checks. Each failed assertion names the rejected builtin |
| [shifts](https://github.com/buster14a/buster-performance/tree/dadfa01207/docs/measurements/c-compat-6739-2026-12-29/headers/shifts) | d2b5f3ee1 | Direct and header cases, direct vector initializer and query, two modes and [object scans](https://github.com/buster14a/buster-performance/blob/dadfa01207/docs/measurements/c-compat-6739-2026-12-29/headers/shifts/lowering.tsv) |
| [multiply](../observations/operations.tsv) | d2b5f3ee1 | Eight integer multiply and min/max header operations with four inputs each |
| [arithmetic](../arithmetic/README.md) | d2b5f3ee1 | Sixteen more operations with four inputs each, including an independent packed-initializer blocker |

The query columns for reverse, sign, relations and rotations use the
hosted GNU17 columns from the named head's query differences. The
sign-count assertion passes on a971d14ad while the runtime test fails.
The earlier sign branch produces the opposite pair of outcomes.
A [separate local combination](https://github.com/buster14a/buster-performance/tree/dadfa01207/docs/measurements/c-compat-6739-2026-12-29/integration/bits) checks the two
changes together. No combination result replaces either exact observation.

## Reproduce

From this directory set `PERF` to the absolute path of the companion
[compatibility record](https://github.com/buster14a/buster-performance/tree/dadfa01207/docs/measurements/c-compat-6739-2026-12-29) in the same checkout. Use a disposable
copy of the record to regenerate the five TSVs. Both pinned compilers
produced byte-identical tables. The generator validates the expected
source sizes, names, source groups, profile equivalence and key joins.

```bash
set -euo pipefail
export LC_ALL=C
clang -std=c17 -O2 -Wall -Wextra -Werror -pedantic-errors -DOLD="\"$PERF\"" status.c -o status
./status
wc -lc *.tsv
```
