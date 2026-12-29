# Standards reference index and evidence crosswalk

[24 C23 controls by clause](controls.tsv) · [Programs and exact results](../gates/6740/README.md)
· [Defect index](defects.tsv) · [Experimental C2y](experimental/README.md)

Use each row as a reference to check. A clause can contain multiple
rules. No unmatched clause has a passing status. The index covers the
numbered environment, language and library subclauses of the sources
below. The top-level clauses on scope, references, terms and conformance
also govern how to read them. Implementation-defined choices, individual
constraints, paragraph-level requirements, limits and optional annexes
need their own positive or diagnostic evidence. The library rows include
APIs supplied by the host. Distinguish a compiler requirement or resource
header from a libc requirement when assigning work.

| Edition or working text | Environment | Language | Library | Pages in PDF | Annex locations |
| --- | ---: | ---: | ---: | --- | --- |
| [ANSI X3.159-1989](fips.tsv) | 23 | 114 | 216 | 20–191 | Appendixes start on 192 |
| [C99 plus corrigenda, N1256](n1256.tsv) | 23 | 131 | 450 | 21–414 | [Annexes](n1256-annex.tsv) |
| [C11 draft, N1570](n1570.tsv) | 24 | 139 | 520 | 28–475 | [Annexes](n1570-annex.tsv) |
| [C17 comparison text, N2310](n2310.tsv) | 24 | 139 | 520 | 22–349 | [Annexes](n2310-annex.tsv) |
| [C23 draft, N3096](n3096.tsv) | 24 | 158 | 631 | 29–474 | [Annexes](n3096-annex.tsv) |
| [Post-C23 working text, N3220](n3220.tsv) | 28 | 175 | 633 | 24–472 | [Annexes](n3220-annex.tsv) |

The two rightmost fields of a main index row identify the subject and
its area. PDF page numbers count the cover as page one. The annex indexes
identify starting pages and nested locations in D, F, G, H, K and L when
present. Normative status differs by edition. For example D is normative
in N1570. F, G, H, K and L are normative in N3096. Apply conditional
requirements only when the corresponding facilities are claimed.

## Editions and evidence

- The [NIST publication](https://nvlpubs.nist.gov/nistpubs/Legacy/FIPS/fipspub160.pdf)
  contains the C89 text followed by a rationale. Use the clauses from the
  standard, not the rationale, to check a requirement. The C89 numbering
  differs from the later ISO numbering.
- [WG14's status page](https://www.open-std.org/jtc1/sc22/wg14/) lists
  [C90](https://www.iso.org/standard/17782.html) and its
  [1995 amendment](https://www.iso.org/standard/23909.html) without
  corresponding draft links. Keep their exact published wording open.
  Include the two technical corrigenda. Check digraphs, the alternative
  spellings in `iso646.h`, wide and multibyte facilities and the 199409L
  predefine separately. The [driver probe](../gates/6740/README.md) only
  measures profile data.
- The [WG14 documents](https://www.open-std.org/jtc1/sc22/wg14/www/docs/)
  are public reference texts. N2310 is a marked-up working document after
  C17. N3096 predates the published C23 text. N3220 already includes work
  from the next cycle. Preserve their different clause numbers. For example
  inferred types are in 6.7.9 and 6.7.10 respectively. None of these indexes
  establishes that a draft and published ISO edition agree in every detail.
- [controls.tsv](controls.tsv) joins each numbered case in
  [edition.c](../gates/6740/edition.c) to its primary references. It uses
  `3fb216ac2`, ISO C23 with pedantic errors, GNU23 and both production
  drivers. A pass records a successful program for this one input. A
  refused valid program is a gap. A wrong size is an execution failure.
  Other contexts, declarations and diagnostics remain open.
- [Defects](defects.tsv) records 178 C90 reports, 145 C99 reports and
  104 entries in N2396. Resolve each relative reference under the WG14
  document directory. Review status and adoption by edition independently.
  An open issue, a defect report and an adopted corrigendum have different
  force.

## Reproduction

[WG14 and compiler hashes](../sources.sha256) · [Further reference hashes](additional.sha256)

Use `fipspub160.pdf` from NIST and the numbered PDFs, `c90_drs.html`,
`c99_drs.html` and `n2396.htm` from the WG14 document directory in a fresh
scratch directory. The table extraction uses Poppler, Bash and awk. It
keeps heading metadata only. The C89 scan needs corrections for line
numbers and optical recognition errors. The sequence check catches
missing parents, skipped siblings and duplicates. A missing final child
would require comparison with the source. Keep the N3998 outputs in
`experimental/` as above.

```bash
set -euo pipefail
export LC_ALL=C
for spec in 'fips 20 191' 'n1256 21 414' 'n1570 28 475' 'n2310 22 349' 'n3096 29 474' 'n3220 24 472' 'n3998 28 515'; do
    read -r x start finish <<< "$spec"
    file=$x
    if test "$x" = fips; then file=fipspub160; fi
    pdftotext -layout "$file.pdf" "$x.txt"
    awk -v start="$start" -v finish="$finish" -v x="$x" '
        BEGIN {
            n=1
            print "clause\tpdf_page\tarea\ttopic"
        }
        /\f/ {n++}
        x=="fips" {
            if ($0~/^ *[0-9]+ +[234][.,]/) sub(/^ *[0-9]+ +/,"")
            sub(/3[.]1[.]2,1 Scopes/,"3.1.2.1 Scopes")
            sub(/3[.]8,2 Source/,"3.8.2 Source")
            sub(/3[.]5[.]4[.]I   Pointer/,"3.5.4.1 Pointer")
            sub(/3[.]5[.]4[.]Z Array/,"3.5.4.2 Array")
        }
        n>=start && n<=finish &&
            ((x=="fips" && /^ *[234]\.[0-9]+(\.[0-9]+)*[[:space:]]+/) ||
             (x!="fips" && /^ *[567]\.[0-9]+(\.[0-9]+)*[[:space:]]+/)) &&
            !/AMERICAN NATIONAL|X3[.]159|NATION.AL STAND|NATIO.*STA[DNR]|[.][ ][.][ ][.]/ {
            id=$1
            $1=""
            sub(/^ +/,"")
            sub(/ +$/,"")
            if (/^(through |—|and |for declarators|shows )/) next
            if (x=="fips") {
                sub(/ReJation!/,"Relational")
                sub(/ReJationa!/,"Relational")
                sub(/loglO/,"log10")
                sub(/put char/,"putchar")
                if (id=="4.10.1.3") sub(/atoi/,"atol")
                sub(/Idiv/,"ldiv")
                sub(/westombs/,"wcstombs")
                sub(/f loat/,"float")
                sub(/set jmp/,"setjmp")
                sub(/clocale/,"<locale")
                sub(/Cmath/,"<math")
                sub(/Cctype/,"<ctype")
                gsub(/ *[,.] *h>/,".h>")
            }
            if (id in seen) exit 2
            seen[id]=1
            k=split(id,level,".")
            p=level[1]
            for (j=2;j<=k;j++) {
                if (level[j]>1 && !((p "." (level[j]-1)) in seen)) exit 3
                if (j>2 && !(p in seen)) exit 4
                p=p "." level[j]
            }
            area=(level[1]==2||level[1]==5)?"environment":(level[1]==3||level[1]==6)?"language":"library"
            print id"\t"n"\t"area"\t"$0
        }' "$x.txt" > "$x.tsv"
done
for x in n1256 n1570 n2310 n3096 n3220 n3998; do
    awk 'BEGIN{n=1;print "clause\tpdf_page"}/\f/{n++}
        {sub(/F[.]10[.]8[.]1The/,"F.10.8.1 The"); sub(/F[.]10[.]6[.]8The/,"F.10.6.8 The")}
        /^ *H[.]12[.]5 +[(]see / {next}
        /^ *Annex [A-Z] *$/ {print $2"\t"n}
        /^ *[A-Z]\.[0-9]+(\.[0-9]+)*[[:space:]]+/ && !/\. *\. *\./ && n>320 {
            if ($1 ~ /^[DFGHKL]\./ && !seen[$1]++) print $1"\t"n
        }' "$x.txt" > "$x-annex.tsv"
done
{
    printf 'source\tissue\treference\n'
    for series in c90 c99; do
        sed -nE 's|^.*href="[^"]*/(dr_([0-9]+)[.]html?)".*|\2\t\1|p' "$series"_drs.html |
            awk -v s="$series" -F'\t' '{print s"\t"$1"\t"$2}'
    done
    grep -oE 'href="#dr_[0-9]+"' n2396.htm |
        sed -E 's/^.*dr_([0-9]+)".*/\1/' | sort -nu |
        awk '{print "n2396\t"$1"\tn2396.htm#dr_"$1}'
} > defects.tsv
```
