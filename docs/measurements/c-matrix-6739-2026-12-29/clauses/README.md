# ISO C clause and observation ledger

[Clause index](clauses.tsv) · [Experimental C2y](experimental.tsv)
· [669 examples, paired by mode](cases.tsv) · [Pass counts](suites-by-mode.tsv)
· [Suite mapping](suites.tsv) · [Amendment draft](n325.tsv)
· [Corrections](corrections.tsv) · [Program](clauses.c).

Of 4,083 source locators in the comparison set, 109 have linked examples
and 3,974 remain unaudited in this ledger. Another 912 locators from
N3998 are in the separate experimental table. Each key is a document and
a clause. Repeated headings in different editions stay distinct. These
are **not** counts of unique language features or conformance percentages.

| Source | Locators | With linked examples | Interpretation |
| --- | ---: | ---: | --- |
| FIPS reproduction of ANSI X3.159-1989 | 353 | 15 | C90 controls, using the ANSI numbering |
| N325 | 111 | 3 | Amendment ballot draft, C95 controls |
| N1256 | 604 | 17 | C99 with corrigenda |
| N1570 | 683 | 15 | C11 draft |
| N2310 | 683 | 9 | Early C2x working text, comparison only for C17 |
| N3096 | 813 | 25 | C23 draft |
| N3220 | 836 | 25 | Early C2y working text, second locator for C23 topics |
| N3998 | 912 | 0 | Separate experimental C2y inventory |

An EXAMPLES link associates a suite with selected topics or a named
`edition.N` case with its two draft clause numbers. It never certifies a
whole clause. The CSV-like lists of locators in the TSV cells describe
the group, not every individual assertion. Elemental requirements,
diagnostics, implementation choices and annexes need more links.
The [original reference record](https://github.com/buster14a/buster-performance/tree/f45b31337d/docs/measurements/c-compat-6739-2026-12-29/standards)
has the annex locations, version caveats and defect index.

## Observations

| Family of modes | Cases | GCC 16.2.0 | Clang 23.1.4 | cc | opt | strict opt | Both Buster drivers |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| ISO with pedantic errors | 669 | 669 | 667 | 617 | 617 | 578 | 617 |
| GNU | 669 | 667 | 667 | 616 | 616 | 577 | 616 |

The 6,690 observations include 6,291 zero exits, 375 compiler rejections
and 24 nonzero program exits. The 24 are cembed cases 13–16 in both modes
under all three Buster configurations. These return a failure indicator
for unavailable feature queries. Each reference also rejects the two
trigraph forms in GNU90. The two ISO status disagreements are cfunc90
case 12 and ccall99 case 5. See the [earlier modes](../editions/README.md)
and [additional calls](../edition-next/README.md). GNU90 is the comparison
for `iso9899:199409`. Each table row gives the actual mode.

* P means compile, link and run succeeded. R means rejection, L means a
  link failure, W a nonzero program exit and E an exceptional status.
  Only P contributes to the table above. A rejected positive example
  cannot establish diagnostic correctness. Reference agreement compares
  these status codes only.
* Read path relative to [this record](../README.md) and append
  `/results.tsv`. An initial @ instead selects the
  [original record](https://github.com/buster14a/buster-performance/tree/d888a9aa8c/docs/measurements/c-compat-6739-2026-12-29) under
  `gates/`. Use suite, case, driver and mode to recover the exact
  command result and messages. The sources and build procedures are in
  the corresponding measurement directories. The two builds are
  [5dbde77e6](https://github.com/buster14a/buster-performance/tree/0e0a5fe92b/docs/measurements/c-compat-6739-2026-12-29/gates/6740/review-5dbde77e6)
  and [0bbee4378](https://github.com/buster14a/buster-performance/tree/d888a9aa8c/docs/measurements/c-compat-6739-2026-12-29/gates/6740/refresh-0bbee4378).
  Results for an individual feature branch do not replace these observations.
* The 24 edition cases use only the case names, numbers, locators and issue
  references from the original controls file. Their statuses come from
  the raw 5dbde77e6 rerun. A dash in the issue column for other suites
  means the mapping lives at suite level.

## Additional WG14 documents

The [document log](https://www.open-std.org/jtc1/sc22/wg14/www/wg14_document_log.htm)
identifies these records. [File hashes](documents.sha256) pin the public PDFs.
The tables contain factual locators. The page number counts from the first PDF
page. The comparison column for C90 is a topic match against the earlier
ANSI index. For example, ISO 7.1.7 and ANSI 4.1.6 both concern use of
library functions. The correction rows group edits to the same locator
on one page. No test credit is assigned by these links.

* [N325](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n325.pdf)
  is the February 1994 ballot text. The scan repeats material on PDF
  pages 12 and 14, and 40 and 42. There is a gap after 4.6.2.1.
  The next identifiable numbered subsection in the table is 4.6.2.3.2.
  Do not fill missing entries by assuming later editions are identical.
  The index includes alternative spellings, the version macro and wide
  character interfaces. Many library functions belong to the host.
* [N423](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n423.pdf)
  is the official C90 Technical Corrigendum 1. Its 29 page and locator
  pairs include diagnostics, compatibility, initialization, macro pasting,
  library adjustments and Annex G.
* [N440](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n440.pdf)
  is the July 1995 ballot proposal for C90 Technical Corrigendum 2.
  Its 29 pairs remain provisional. Check the final text before treating
  a proposed change as normative.
* [N1606](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1606.pdf)
  records the 201112L version corrections to 6.10.8.1 and 6.10.8.3.
  The latter concerns the optional bounds-checking library.

Verification against final ISO editions, especially the 1995 amendment
and C17, remains open. No missing text was inferred from inaccessible files.

## Reproduction

Use a fresh directory with clauses.c, suites.tsv, n325.tsv and
corrections.tsv. Set PERF and MATRIX to the roots of the two measurement
records in the same checkout of this evidence branch, and ORACLE to GCC
16.2.0. Use the pinned Clang on PATH. The inputs and mappings are reviewed
data. Both compilers produce identical output tables. Each suite is checked
for a complete case by mode by driver grid, duplicate inputs, valid
locators and consistent compile, link and execution status.

```bash
set -euo pipefail
export LC_ALL=C
flags=(-std=c17 -O2 -Wall -Wextra -Werror -pedantic-errors)
clang "${flags[@]}" clauses.c -o index-clang
./index-clang "$PERF" "$MATRIX"
mkdir clang-tables
cp {cases,clauses,suites-by-mode,experimental}.tsv clang-tables/
"$ORACLE" "${flags[@]}" clauses.c -o index-gcc
./index-gcc "$PERF" "$MATRIX"
for f in cases.tsv clauses.tsv suites-by-mode.tsv experimental.tsv;do cmp "$f" "clang-tables/$f";done
wc -lc *.tsv
awk -F '\t' 'NR>1{k=$3~/^gnu/?"gnu":"iso";for(i=4;i<=11;i++)a[k,i]+=$i} END{for(i=4;i<=11;i++)print i,a["iso",i],a["gnu",i]}' suites-by-mode.tsv
awk -F '\t' 'NR>1{for(i=8;i<=12;i++)k[$i]++} END{for(i in k)print i,k[i]}' cases.tsv
```
