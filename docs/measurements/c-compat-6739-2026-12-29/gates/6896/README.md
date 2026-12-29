# GNU base-ten exponential builtins on Linux x86-64

[Signed source](https://github.com/buster14a/buster/commit/7c859cc6b051709ba7f99327b319e9929101b649)
· [Gate log](wf_gates.log) · [Candidate hashes](binary-sha256.txt)
· [Earlier main](https://github.com/buster14a/buster/commit/5752ce0abef52f8c0fc373474ddd4a66a6db0702)
· [Earlier driver hashes](before-hashes.txt) · [Environment](../../README.md).

The new rows in `wf_library_builtins` map the three unary operations in
[cases.tsv](cases.tsv) to ordinary libm calls with matching result precision.
The project value test prints `exp10 7` for the extra calls. Clang
[at -O0](exp10-0.out) and [at -O2](exp10-2.out) agrees. All 16 local
Wavefront gates passed. The [exact module check](7c859cc6b-exact.log)
has seven inherited findings. The [comparison](7c859cc6b-combined.log)
uses the joined table from [#6883](https://github.com/buster14a/buster/pull/6883)
and [#6894](https://github.com/buster14a/buster/pull/6894) with the original
as the before table. Recheck the exact integrated head before qualification.

## Observations

In the two builds combined there are 2,572 observation rows. Each set has
320 direct examples, 120 call, type and initialization tests, 96 query
cells and 750 compile-only checks. C17 uses pedantic errors. GNU17 uses
its normal extension policy. For execution, see the expression and
tolerance in each source. These examples do not test a correct rounding
guarantee, errno, floating exceptions or every mathematical input.

| File | Earlier main | Candidate | Outcome for each normal driver and strict optimization |
|---|---|---|---|
| [cexp10.c](cexp10.c) | [0/16](cexp10-before.tsv) | [16/16](cexp10-after.tsv) | Both modes. GCC 16.2.0 and Clang 23.1.4 pass all. |
| [intmath.c](intmath.c) | [0/16](intmath-before.tsv) | [3/16](intmath-after.tsv) | Both modes. Cases 1–3 are the three new calls. Other rows belong to different families. |
| [calls.c](calls.c) C17 | [0/6](before-runtime-c17.tsv) | [3/6](runtime-c17.tsv) | Volatile arguments. The object imports the corresponding exp10, exp10f or exp10l symbol. |
| Same, GNU17 | [0/6](before-runtime-gnu17.tsv) | [3/6](runtime-gnu17.tsv) | The three new calls are optimized by buster-opt. The other three are integer powers in [#6897](https://github.com/buster14a/buster/issues/6897). |
| Return types | [0/6](before-type-gnu17.tsv) | [3/6](type-gnu17.tsv) | GCC and Clang agree on all six types and runtime results. |
| File-scope initialization | [0/6](before-initializer-gnu17.tsv) | [0/6](initializer-gnu17.tsv) | Clang also rejects all six. GCC accepts all six. No Buster folding credit. |

[Feature queries](queries.c) use both drivers and both references in
hosted and freestanding compilation. See [before](before-queries.tsv)
and [after](queries.tsv). The three exp10 spellings gain affirmative
`__has_builtin` results in every Buster setting. A 2 marks an unavailable
query operator. Neither driver provides `__has_constexpr_builtin`.
No freestanding runtime library is implied.

## Diagnostic gaps

[The new declarations](mathdecl6896.c) have five tests per spelling
in [both](mathdecl6896-before.tsv) [builds](mathdecl6896-after.tsv).
Only compile these. All three correct prototypes work and six calls
with the wrong arity are diagnosed in both modes. Cases 4, 9 and 14
conflict with the builtin type. GCC warns and Clang rejects them.
Buster accepts them silently, tracked in [#6889](https://github.com/buster14a/buster/issues/6889).

Case 15 supplies a struct to exp10l. Both drivers accept this incorrectly.
Strict optimization reports that B1 alone found the conversion error.
The float and double counterparts receive proper diagnostics.
The same problem occurs at cases 15, 30, 45 and 60 of
[the existing-function controls](mathdecl6888.c) for expl, sqrtl, sinl
and truncl. Their 600 [earlier](mathdecl6888-before.tsv) and
[candidate](mathdecl6888-after.tsv) observations match byte for byte.
See [#6888](https://github.com/buster14a/buster/issues/6888).
A fallback or optimization failure does not count as a language diagnostic.

## Reproduction

Follow the [pinned toolchain and environment](../../README.md). Set
NEW to the absolute driver directory and ORACLE to GCC. Use an empty
directory for each build and copy [calls.c](calls.c) and
[cases.tsv](cases.tsv) into it. Unprefixed names refer to the candidate.

```bash
set -euo pipefail
export LC_ALL=C
for form in 1 2 3;do
    case "$form" in
        1) kind=runtime; modes="gnu17 c17";;
        2) kind=type; modes=gnu17;;
        3) kind=initializer; modes=gnu17;;
    esac
    for mode in $modes;do
        out=$kind-$mode.tsv
        printf 'case\tname\tdriver\tcompile\tlink\trun\tundefined\tmain\tfirst_message\n' > "$out"
        while IFS=$'\t' read -r k name at rt input want init;do
            if [[ "$k" == case || ( "$form" == 3 && "$init" == 0 ) ]];then continue;fi
            for tag in gcc clang cc opt strict;do
                case $tag in
                    gcc) tool=("$ORACLE" -O2);;
                    clang) tool=(clang -O2);;
                    cc) tool=("$NEW/buster-cc");;
                    opt) tool=("$NEW/buster-opt" -O2 --opt-list --opt-verify);;
                    strict) tool=("$NEW/buster-opt" -O2 --opt-list --opt-verify --opt-strict);;
                esac
                opts=("-std=$mode" "-DFORM=$form" "-DBUSTER_CASE=$k")
                if [[ $mode == c17 ]];then opts+=(-pedantic-errors);fi
                o="$kind-$mode-$tag-$k.o"
                rc=0; link=-; run=-; undef=-
                timeout 20 "${tool[@]}" "${opts[@]}" -c calls.c -o "$o" > msg.log 2>&1 || rc=$?
                if [[ $rc == 0 ]];then
                    test -s "$o"
                    undef=$(nm -u "$o"|awk '{print $NF}'|sort -u|paste -sd, -)
                    if [[ "$form" != 2 ]];then
                        link=0
                        clang -no-pie "$o" -lm -o sample >> msg.log 2>&1 || link=$?
                        if [[ $link == 0 ]];then run=0;timeout 5 ./sample || run=$?;fi
                    fi
                else
                    test "$rc" = 1 && test ! -f "$o" || exit 1
                fi
                main=$(awk '/^wf_opt_fn:.* main /{print $4; exit}' msg.log)
                msg=$(awk '!/^wf_opt_fn:/{gsub(/\t/," ");s=substr($0,1,190);sub(/[[:space:]]+$/,"",s);print s;exit}' msg.log)
                printf '%d\t%s\t%s\t%d\t%s\t%s\t%s\t%s\t%s\n' "$k" "$name" "$tag" "$rc" "$link" "$run" "${undef:--}" "${main:--}" "${msg:--}" >> "$out"
            done
        done <cases.tsv
        wc -l "$out"
        awk -F'\t' 'NR>1{if($4!=0)r[$3]++;else if($5!="0"&&$5!="-")l[$3]++;else if($6!="0"&&$6!="-")w[$3]++;else p[$3]++} END{for(i in p) print i,p[i],r[i]+0,l[i]+0,w[i]+0}' "$out"|sort
    done
done
set -euo pipefail
export LC_ALL=C
awk -F '\t' 'BEGIN{print "unsigned char probe[] = {173,"}
NR>1{for(i=1;i<=2;i++){k=i==1?"__has_builtin":"__has_constexpr_builtin"
print "#ifndef " k "\n2,\n#elif " k "(" $2 ")\n1,\n#else\n0,\n#endif"}}
END{print "71};"}' cases.tsv > queries.c
printf 'driver\tmode\tenvironment\tcase\tname\tbuiltin\tconstexpr\n' > queries.tsv
for tag in gcc clang cc opt;do
    case $tag in
        gcc) tool=("$ORACLE" -O2);;
        clang) tool=(clang -O2);;
        cc) tool=("$NEW/buster-cc");;
        opt) tool=("$NEW/buster-opt" -O2 --opt-list --opt-verify);;
    esac
    for mode in c17 gnu17; do
        for model in hosted freestanding; do
            opts=("-std=$mode" "-f$model")
            if [[ $mode == c17 ]];then opts+=(-pedantic-errors);fi
            "${tool[@]}" "${opts[@]}" -c queries.c -o queries.o
            objcopy -O binary --only-section=.data queries.o queries.bin
            od -An -v -tu1 queries.bin | awk '{for(i=1;i<=NF;i++) print $i}' > answers
            awk -F '\t' -v t="$tag" -v mode="$mode" -v env="$model" '
                NR==FNR{row[NR]=$1;next}
                FNR==1{if(row[1]!=173||row[14]!=71)exit 1;next}
                {b=row[2*$1]; c=row[2*$1+1]; if (b!~/^[012]$/||c!~/^[012]$/)exit 1
                 print t "\t" mode "\t" env "\t" $1 "\t" $2 "\t" b "\t" c}
            ' answers cases.tsv >> queries.tsv
        done
    done
done
test "$(wc -l < queries.tsv)" = 97
awk -F '\t' 'NR>1&&$2=="gnu17" {k=$1" "$3;d[k]+=($6==1);c[k]+=($7==1);w[k]+=($7==2)}END{for(k in d) print k,d[k],c[k],w[k]}' queries.tsv|sort
```

For each of cexp10.c and intmath.c, use a fresh directory, set SRC to
the source file name, then run the following.

```bash
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c17 gnu17"
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > results.tsv
for k in $(seq 1 "$LAST"); do
    for tag in $TAGS; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for mode in $MODES; do
            flags=("-std=$mode" "-DBUSTER_CASE=$k")
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$k.$tag.$mode.o
            compile=0
            link=-
            run=-
            "${args[@]}" "${flags[@]}" -c "$SRC" -o "$obj" > "$obj.log" 2>&1 || compile=$?
            if [[ "$compile" = 0 ]]; then
                test -s "$obj"
                link=0
                clang -no-pie "$obj" -lm -o sample 2>> "$obj.log" || link=$?
                if [[ "$link" = 0 ]]; then
                    run=0
                    timeout 5 ./sample || run=$?
                fi
            else
                test ! -f "$obj"
            fi
            details=$(tr '\t' ' ' < "$obj.log" | paste -sd '|' -)
            printf '%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
```

For each compile-only source use a fresh directory and the same TAGS
and MODES. Set SRC to mathdecl6896.c and LAST to 15, then separately
use mathdecl6888.c and 60. Never link the invalid cases.

```bash
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > results.tsv
for k in $(seq 1 "$LAST"); do
    for tag in $TAGS; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for mode in $MODES; do
            flags=("-std=$mode" "-DBUSTER_CASE=$k")
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$k.$tag.$mode.o
            compile=0
            link=-
            run=-
            "${args[@]}" "${flags[@]}" -c "$SRC" -o "$obj" > "$obj.log" 2>&1 || compile=$?
            if [[ "$compile" = 0 ]]; then
                test -s "$obj"
            else
                test ! -f "$obj"
            fi
            details=$(tr '\t' ' ' < "$obj.log" | paste -sd '|' -)
            printf '%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
```

The initial cexp10.c examples were prepared by DeepSeek V4.1 Flash
in worker session 261229-091257-11db. The coordinator reviewed the
examples and ran the measurements.
