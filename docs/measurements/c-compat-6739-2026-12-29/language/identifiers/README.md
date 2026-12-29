# Clang __is_identifier keyword probes

[Selector 5dbde77e6](../../gates/6740/review-5dbde77e6) ·
[130 run outcomes](runs.tsv) · [Input hashes](inputs.sha256) ·
[Registered tokens and controls](registrations.tsv) · [Source](identifiers.c)

This set probes 506 distinct token spellings including names drawn from
C++, Objective-C and other modes as controls for C. Each profile is compiled
as C only. All hosted and freestanding answers match within a profile.
A 1 means the token is usable as an identifier according to this query,
a 0 means it is a keyword, and a dash means there was no answer.
The run table distinguishes absent operators from failed translation.

| Compiler | ISO profiles | GNU profiles | Experimental profiles |
| --- | --- | --- | --- |
| Clang 23.1.4 | [C90, C95, C99, C11, C17, C23](clang-iso.tsv) | [GNU90 through GNU23](clang-gnu.tsv) | [C2y and GNU2y](clang-experimental.tsv) |
| GCC 16.2.0 | [absent](gcc-iso.tsv) | [absent](gcc-gnu.tsv) | [absent](gcc-experimental.tsv) |
| buster-cc | [absent](cc-iso.tsv) | [absent](cc-gnu.tsv) | [mode error](cc-experimental.tsv) |
| buster-opt | [absent](opt-iso.tsv) | [absent](opt-gnu.tsv) | [mode error](opt-experimental.tsv) |
| strict optimizer | [absent](strict-iso.tsv) | [absent](strict-gnu.tsv) | [mode error](strict-experimental.tsv) |

In Clang, inline and restrict become keywords at C99. From C17 to C23,
11 answers change, for alignas, alignof, bool, constexpr, false, nullptr,
static_assert, thread_local, true, typeof and typeof_unqual.
GNU90 also treats asm, inline and typeof as keywords compared to C90.
The GNU17 differences are asm and typeof. GNU23 differs by asm only.
The check guards on defined(__is_identifier), so a missing operator
cannot be confused with a negative answer. The [declaration controls](../../controls/selector)
exercise a separate question, whether the compiler can also parse the
surrounding uses.

## Reproduce

Use the [manual inventory inputs](../manual/README.md) with the pinned GCC
and LLVM source trees. Set NEW to the selector driver directory, and ORACLE
to GCC 16.2.0. Use a fresh directory. Include only source-level identifiers
from registration records. The keyword tables contain non-C entries and
are not intended to define the language rules. The decoder checks both
sentinels, presence, length and the range of all answer bytes.

```bash
set -euo pipefail
export LC_ALL=C
tk="$CLANGDIR/include/clang/Basic/TokenKinds.def"
gg="$GCCDIR/c-family/c-common.cc"
sha256sum "$tk" "$gg"|sed -E 's#  .+/#  #' > inputs.sha256
{
    printf 'name\tfile\tline\tclass\n'
    awk -F '[()]' '$1 ~ /^(KEYWORD|ALIAS|PPKEYWORD|OBJC_AT_KEYWORD|CXX_KEYWORD_OPERATOR|TYPE_TRAIT_[12N]|UNARY_EXPR_OR_TYPE_TRAIT|EXPRESSION_TRAIT|ARRAY_TYPE_TRAIT|NOTABLE_IDENTIFIER|[A-Z0-9]+_KEYWORD|CXX11_UNARY_EXPR_OR_TYPE_TRAIT)$/ {
        split($2,x,",")
        gsub(/[[:space:]"]/, "", x[1])
        if(x[1] ~ /^[a-zA-Z_][a-zA-Z0-9_]*$/ && x[1]!="not_keyword" && x[1]!="not_notable")
            print x[1],"TokenKinds.def",NR,$1
    }' OFS='\t' "$tk"
    awk -F '"' 'NR>=395 && NR<649 && $1~/^[ \t]*[{][ \t]*$/ && $2~/^[a-zA-Z_][a-zA-Z0-9_]*$/ {
        print $2,"c-common.cc",NR,"c_common_reswords"
    }' OFS='\t' "$gg"
    printf 'ordinary_name_24\tcontrol\t0\tidentifier\n'
} > registrations.tsv
tail -n +2 registrations.tsv | cut -f1 |sort -u > names
{
    printf '#if defined(__is_identifier)\nunsigned char probe[] = { 97, 1,\n'
    awk '{printf "#if __is_identifier(%s)\n1,\n#else\n0,\n#endif\n",$1}' names
    printf '98 };\n#else\nunsigned char probe[] = { 97, 0, 98 };\n#endif\n'
} > identifiers.c
set -euo pipefail
export LC_ALL=C
n=$(wc -l < names)
printf 'driver\tmode\tenvironment\texit\tquery\tidentifiers\tkeywords\tfirst_message\n' > runs.tsv
for tag in gcc clang cc opt strict; do
    case "$tag" in
        gcc) args=("$ORACLE" -O2) ;;
        clang) args=(clang -O2) ;;
        cc) args=("$NEW/buster-cc") ;;
        opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
        strict) args=("$NEW/buster-opt" -O2 --opt-list --opt-strict --opt-verify) ;;
    esac
    for series in iso gnu experimental; do
        case "$series" in
            iso) modes='c90 iso9899:199409 c99 c11 c17 c23' ;;
            gnu) modes='gnu90 gnu99 gnu11 gnu17 gnu23' ;;
            experimental) modes='c2y gnu2y' ;;
        esac
        { echo name; cat names; } > ids
        cols=(ids)
        for mode in $modes; do
            for env in hosted freestanding; do
                key=$tag.$mode.$env
                out=$key.o
                rc=0
                flags=("-std=$mode" "-f$env")
                if [[ "$mode" != gnu* ]]; then flags+=(-pedantic-errors); fi
                "${args[@]}" "${flags[@]}" -c identifiers.c -o "$out" > "$key.log" 2>&1 || rc=$?
                query=error yes=- no=-
                echo "$mode.$env" > "$key"
                if test "$rc" = 0;then
                    objcopy -O binary --only-section=.data "$out" data.bin
                    od -An -v -tu1 data.bin |awk '{for(i=1;i<=NF;i++)print $i}' > answers
                    if test "$(paste -sd , answers|cut -c1-8)" = "97,0,98";then
                        query=absent
                    else
                        query=present
                        awk -v n="$n" 'NR==1{if($1!=97)exit 1;next} NR==2{if($1!=1)exit 1;next} NR==n+3{if($1!=98)exit 1;next} $1!=0&&$1!=1{exit 1} {print} END{if(NR!=n+3)exit 1}' answers >> "$key"
                        yes=$(grep -c '^1$' "$key")
                        no=$(grep -c '^0$' "$key")
                    fi
                else
                    test ! -f "$out"
                fi
                if test "$query" != present;then awk '{print "-"}' names >> "$key"; fi
                msg=$(head -1 "$key.log" |tr '\t' ' ')
                printf '%s\t%s\t%s\t%d\t%s\t%s\t%s\t%s\n' "$tag" "$mode" "$env" "$rc" "$query" "$yes" "$no" "${msg:--}" >> runs.tsv
                cols+=("$key")
            done
        done
        paste "${cols[@]}" > "$tag-$series.tsv"
    done
done
for s in iso gnu experimental;do cmp "cc-$s.tsv" "opt-$s.tsv";cmp "cc-$s.tsv" "strict-$s.tsv";done
```
