# Attribute spellings, restrictions and exact feature answers

The [input pins](../../sources.sha256) identify GCC 16.2.0 and LLVM 23.1.4.
[Clang](clang-attributes.tsv) has 484 TableGen attribute records, expanded
to 632 rows including 36 without a spelling. [GCC](gcc-attributes.tsv)
has 153 top-level forms for 131 distinct names in the common and x86
attribute tables of `gcc/doc/extend.texi`. The two sections share two names.
These lists include declarations for other languages and targets.
The rows are candidates for classification. They do not measure Linux C support.

Each Clang row points to its declaration in `clang/include/clang/Basic/Attr.td`.
The argument field omits synthetic arguments and marks optional ones
with `?`. Preserve target, subject, language and spelling predicates
together. An absent predicate is not proof of applicability. The last field
names records in `AttrDocs.td`. GCC's declaration column strips Texinfo
markup and retains alternative forms. Neither set flattens suboptions such
as individual CPU feature strings into distinct attributes.

[Query set](attr-names.tsv) · [Flags, availability and failures](attr-runs.tsv) ·
[GCC](attr-gcc.tsv) · [Clang](attr-clang.tsv) · [buster-cc](attr-cc.tsv) ·
[buster-opt](attr-opt.tsv) · [selector cc](attr-mode-cc.tsv) ·
[selector opt](attr-mode-opt.tsv)

The two baseline drivers are from [ddd68523f](../../README.md).
The separate selector build is [3fb216ac2](../../gates/6740/README.md).
Columns keep C17 and C23 with pedantic errors separate from GNU17 and
GNU23. A dash means translation failed. A cell of 2 marks a missing query
operator, confirmed separately by the availability column. All other
numbers are **exact preprocessor values**. Each block contains an
unknown-name control.

| GNU17 query | Tested names | GCC positive | Clang positive | cc positive | opt positive |
| --- | ---: | ---: | ---: | ---: | ---: |
| `__has_attribute` | 438 | 132 | 366 | 22 | 22 |
| `__has_c_attribute` | 366 | 141 | 283 | absent | absent |
| `__has_declspec_attribute` | 41 | absent | 0 | absent | absent |

Clang accepts the declspec query without enabling MS extensions. No
tested spelling answered positively in this profile. In C23, GCC gives
202311 for all eight C spellings below. Clang gives these values.

| Spelling | Clang |
| --- | ---: |
| `deprecated` | 201904 |
| `fallthrough` | 201910 |
| `maybe_unused` | 202106 |
| `nodiscard` | 202003 |
| `noreturn`, `_Noreturn` | 202202 |
| `reproducible`, `unsequenced` | 0 |

Clang also reports 20230206 for `external_source_symbol` in the GNU query
and for `clang::external_source_symbol` in the C query. GCC's GNU query
answers 202311 for deprecated, fallthrough, noreturn, reproducible and
unsequenced. Compare exact values when implementing feature tests.

Neither Buster driver has the C query in this baseline or the selector
build. [#6773](https://github.com/buster14a/buster/issues/6773) covers the
standard attribute syntax and queries. Keep placement, argument checking,
actual effects and diagnostics as separate obligations for every spelling.

## Reproduce

Use the [inventory](../../inventory/README.md) toolchain paths with
`GCCDIR` set to the extracted gcc-16.2.0/gcc directory, `CLANGDIR` to
the LLVM source tree's clang directory, `LLVMREF` to the LLVM 23.1.4
binary release and `LLVM` to the LLVM 23.1.4 installed headers prefix.
Run beside [attrs.jq](attrs.jq). Use `BASE` and `MODE` for directories
containing the two baseline and selector drivers respectively, GCC
16.2.0 in `ORACLE` and Clang 23.1.4 on PATH. The C sources are generated.
The script stops a translation on an unclassified query value. Inspect
each nonzero status in attr-runs.tsv before counting.

```bash
set -euo pipefail
export LC_ALL=C
AT="$CLANGDIR/include/clang/Basic"
"$LLVMREF/bin/llvm-tblgen" -dump-json -I "$AT" -I "$CLANGDIR/include" -I "$LLVM/include" "$AT/Attr.td" > Attr.json
jq -r -f attrs.jq Attr.json > clang-attributes.tsv
awk '
BEGIN{ OFS="\t"; print "name","scope","source","declaration" }
NR==1827 || NR==8782 {level=0}
(NR>=1827 && NR<5696) || (NR>=8782 && NR<9785) {
    if($1=="@table"||$1=="@itemize"||$1=="@enumerate"||$1=="@multitable"||$1=="@ftable")level++
    if($1=="@end"&&$2~/^(table|itemize|enumerate|multitable|ftable)$/)level--
    if(level==1 && ($1=="@item"||$1=="@itemx")) {
        name=$2; sub(/[(].*/,"",name)
        line=$0; sub(/^@itemx? +/,"",line);gsub(/@var|@code|[{}]/,"",line)
        print name,NR<5696?"common":"x86","extend.texi:"NR,line
    }
}' "$GCCDIR/doc/extend.texi" > gcc-attributes.tsv
{
    awk -F'\t' 'NR>1 && $1~/^[_a-zA-Z][_A-Za-z0-9]*$/ {
        print "__has_attribute\t"$1
        print "__has_c_attribute\tgnu::"$1
    }' gcc-attributes.tsv
    awk -F'\t' 'NR>1 && $3~/^[_a-zA-Z][_A-Za-z0-9]*$/ {
        if ($4~/^(Clang|GNU|ClangGCC|GCC)$/) print "__has_attribute\t"$3
        if ($4=="Declspec") print "__has_declspec_attribute\t"$3
        if ($4=="C23") print "__has_c_attribute\t"($5=="-"?"":$5"::")$3
        if ($7==1 && ($4=="GCC"||$4=="ClangGCC")) print "__has_c_attribute\tgnu::"$3
        if ($7==1 && ($4=="Clang"||$4=="ClangGCC")) print "__has_c_attribute\tclang::"$3
    }' clang-attributes.tsv
    printf '__has_c_attribute\treproducible\n__has_c_attribute\tunsequenced\n'
    for m in __has_attribute __has_c_attribute __has_declspec_attribute; do
        printf '%s\tcompat_missing_attribute\n' "$m"
    done
} | sort -u > attr-names.tsv
for q in __has_attribute __has_c_attribute __has_declspec_attribute; do
    awk -F'\t' -v q="$q" '
        BEGIN{print "unsigned int observations[] = { 97,\n#ifdef "q"\n1,\n#else\n0,\n#endif"}
        $1==q{print "#ifdef "q"\n#if !"q"("$2")\n0,"
            n=split("1 202311 201904 201910 202003 202106 202202 20230206", v, " ")
            for(i=1;i<=n;i++)print "#elif "q"("$2") == "v[i]"\n"v[i]","
            print "#else\n#error unclassified attribute query value\n#endif\n#else\n2,\n#endif"}
        END{print "98 };"}
    ' attr-names.tsv > "$q.c"
done
set -euo pipefail
export LC_ALL=C
printf 'driver\tmode\tquery\tcompile\tavailable\tpositive\tfirst_diagnostic\n' > attr-runs.tsv
for tag in gcc clang cc opt mode-cc mode-opt; do
    case "$tag" in
        gcc) args=("$ORACLE" -O2) ;;
        clang) args=(clang -O2) ;;
        cc) args=("$BASE/buster-cc") ;;
        opt) args=("$BASE/buster-opt" -O2) ;;
        mode-cc) args=("$MODE/buster-cc") ;;
        mode-opt) args=("$MODE/buster-opt" -O2) ;;
    esac
    cols=(attr-names.tsv)
    for mode in c17 gnu17 c23 gnu23; do
        flags=("-std=$mode")
        if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
        col="$tag-$mode"
        cols+=("$col")
        : > "$col"
        for q in __has_attribute __has_c_attribute __has_declspec_attribute; do
            rc=0
            rows=$(awk -v q="$q" '$1==q{n++}END{print n}' attr-names.tsv)
            "${args[@]}" "${flags[@]}" -c "$q.c" -o sample.o > test.log 2>&1 || rc=$?
            avail=-
            yes=-
            if test "$rc" = 0; then
                objcopy -O binary --only-section=.data sample.o data.bin
                od -An -v -tu4 data.bin | awk '{for(i=1;i<=NF;i++)print $i}' > answers
                avail=$(sed -n '2p' answers)
                awk -v rows="$rows" -v avail="$avail" '
                    NR==1{if ($1!=97)exit 1;next}
                    NR==2{if ($1!=0&&$1!=1)exit 1;next}
                    NR==rows+3{if($1!=98)exit 1;next}
                    {if(avail ? ($1!~/^(0|1|202311|201904|201910|202003|202106|202202|20230206)$/) : $1!=2)exit 1; print $1}
                    END{if(NR!=rows+3)exit 1}
                ' answers > plain
                cat plain >> "$col"
                if test "$avail" = 1; then yes=$(grep -vc '^0$' plain || :); fi
            else
                awk -v q="$q" '$1==q{print "-"}' attr-names.tsv >> "$col"
            fi
            msg=$(head -1 test.log | tr '\t' ' ')
            printf '%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$tag" "$mode" "$q" "$rc" "$avail" "$yes" "${msg:--}" >> attr-runs.tsv
        done
    done
    {
        printf 'query\tname\tc17\tgnu17\tc23\tgnu23\n'
        paste "${cols[@]}"
    } > "attr-$tag.tsv"
done
cmp attr-cc.tsv attr-opt.tsv
cmp attr-mode-cc.tsv attr-mode-opt.tsv
```
