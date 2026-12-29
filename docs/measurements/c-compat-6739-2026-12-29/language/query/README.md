# Clang diagnostic records and language queries

[Groups](groups.tsv) · [Diagnostics](diagnostics.tsv) ·
[Feature declarations](features.tsv) · [1,707 probes](test-names.tsv) ·
[180 translations](test-runs.tsv)

This register is derived from Clang 23.1.4's `Diagnostic.td` and
`Features.def`. It includes 7,355 diagnostic records in all supported
languages and targets, 1,203 group records and 277 declarations covering
251 feature identifiers. Keep source locations, group relationships,
the default severity, system-header and macro settings and the Werror
exception together. Diagnostics without a group still count as records.
The register includes C++, target-specific and driver entries. It does
not assert that every entry is a C obligation. No diagnostic text is
needed to identify the records.

The probes ask both feature operators about every name plus a negative
control. The warning set prefixes each nonempty group name with `-W`
and includes an absent control. A group can be a remark. Clang does not
report every entry as a warning.

[Clang](test-clang.tsv) · [GCC](test-gcc.tsv) · [cc](test-cc.tsv) ·
[opt](test-opt.tsv) · [selector cc](test-mode-cc.tsv) ·
[selector opt](test-mode-opt.tsv)

The baseline is [ddd68523f](../../README.md) and the separate mode selector
is [5dbde77e6](../../gates/6740/review-5dbde77e6/README.md).
The ISO profiles request pedantic errors. Their GNU counterparts use
the same edition without pedantic errors. A dash means translation failed,
2 means the operator was absent, 0 negative and 1 positive. Each driver
pair agrees throughout.

| GNU17 query | Count | GCC 16.2.0 positive | Clang 23.1.4 positive | Buster positive |
| --- | ---: | ---: | ---: | ---: |
| `__has_feature` | 252 | 10 | 61 | 4 |
| `__has_extension` | 252 | 13 | 78 | 4 |
| `__has_warning` | 1,203 | absent | 1,186 | absent |

Buster advertises c_alignas, c_alignof, c_generic_selections and
c_static_assert through both operators in all selectable modes.
The references return 0 for those feature names in C99, 1 in C11.
The extension answers in GNU99 are 1, and with C99 pedantic errors
they are 0. For c_fixed_enum Clang answers 1 for the C23 feature test
and GCC answers 0. Neither answer alone establishes enum semantics.

Track the edition and extension distinction in
[#6807](https://github.com/buster14a/buster/issues/6807), the missing
warning query in [#6808](https://github.com/buster14a/buster/issues/6808)
and the existing user-macro override problem in
[#6418](https://github.com/buster14a/buster/issues/6418). Tests of a
particular warning need the diagnostic itself, severity, suppression
and output products in both drivers.

## Reproduce

Use the [attribute inventory environment](../attributes/README.md) and
[diagnostic.jq](diagnostic.jq), with `MODE` holding the review build
identified above. Start in an empty directory with the jq file.
The sentinels, lengths, operator-presence flags and value ranges are
checked before writing each column.

```bash
set -euo pipefail
export LC_ALL=C
AT="$CLANGDIR/include/clang/Basic"
"$LLVMREF/bin/llvm-tblgen" -dump-json -I "$AT" -I "$CLANGDIR/include" -I "$LLVM/include" "$AT/Diagnostic.td" > Diagnostic.json
jq -r --arg kind group -f diagnostic.jq Diagnostic.json > groups.tsv
jq -r --arg kind diagnostic -f diagnostic.jq Diagnostic.json > diagnostics.tsv
awk -F'[(,]' 'BEGIN{OFS="\t";print "name","kind","source"}
    /^(FEATURE|EXTENSION)\(/ {if($2!~/^[A-Za-z_][A-Za-z0-9_]*$/)exit 1;print $2,$1,"Features.def:"FNR}
' "$AT/Features.def" > features.tsv
{
    awk -F'\t' 'NR>1{print "__has_feature\t"$1; print "__has_extension\t"$1}' features.tsv
    awk -F'\t' 'NR>1 && $3!="-"{print "__has_warning\t\"-W"$3"\""}' groups.tsv
    printf '__has_feature\tcompat_missing_feature\n__has_extension\tcompat_missing_feature\n__has_warning\t"-Wcompat-missing-warning"\n'
} | sort -u > test-names.tsv
for q in __has_extension __has_feature __has_warning; do
    awk -F'\t' -v q="$q" '
        BEGIN{print "unsigned int observations[] = { 97,\n#ifdef "q"\n1,\n#else\n0,\n#endif"}
        $1==q{print "#ifdef "q"\n#if "q"("$2")\n1,\n#else\n0,\n#endif\n#else\n2,\n#endif"}
        END{print "98 };"}
    ' test-names.tsv > "$q.c"
done
set -euo pipefail
export LC_ALL=C
printf 'driver\tmode\tquery\tcompile\tavailable\tpositive\tfirst_diagnostic\n' > test-runs.tsv
for tag in gcc clang cc opt mode-cc mode-opt; do
    case "$tag" in
        gcc) args=("$ORACLE" -O2) ;;
        clang) args=(clang -O2) ;;
        cc) args=("$BASE/buster-cc") ;;
        opt) args=("$BASE/buster-opt" -O2) ;;
        mode-cc) args=("$MODE/buster-cc") ;;
        mode-opt) args=("$MODE/buster-opt" -O2) ;;
    esac
    cols=(test-names.tsv)
    for mode in c90 gnu90 c99 gnu99 c11 gnu11 c17 gnu17 c23 gnu23; do
        flags=("-std=$mode")
        if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
        col="$tag-$mode"
        cols+=("$col")
        : > "$col"
        for q in __has_extension __has_feature __has_warning; do
            rc=0
            rows=$(awk -v q="$q" '$1==q{n++}END{print n}' test-names.tsv)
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
                    {if(avail ? ($1!=0&&$1!=1) : $1!=2)exit 1; print $1}
                    END{if(NR!=rows+3)exit 1}
                ' answers > plain
                cat plain >> "$col"
                if test "$avail" = 1; then yes=$(grep -c '^1$' plain || :); fi
            else
                awk -v q="$q" '$1==q{print "-"}' test-names.tsv >> "$col"
            fi
            msg=$(head -1 test.log | tr '\t' ' ')
            printf '%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$tag" "$mode" "$q" "$rc" "$avail" "$yes" "${msg:--}" >> test-runs.tsv
        done
    done
    {
        printf 'query\tname\tc90\tgnu90\tc99\tgnu99\tc11\tgnu11\tc17\tgnu17\tc23\tgnu23\n'
        paste "${cols[@]}"
    } > "test-$tag.tsv"
done
cmp test-cc.tsv test-opt.tsv
cmp test-mode-cc.tsv test-mode-opt.tsv
```
