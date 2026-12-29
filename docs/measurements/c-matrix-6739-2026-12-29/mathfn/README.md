# 183 floating-point library builtins

[Source revision](https://github.com/buster14a/buster/commit/9484ea1fca1580fad62047b2f4e4bd0fb643bb53)
· [Driver hashes](sums.txt) · [Environment](../README.md)
· [Signatures](../index/common.tsv) · [Per-name results](../status/samples.tsv).

Use the name and case number in [cases.tsv](cases.tsv) to find the test in
[calls.c](calls.c), the compiler outcomes and the [next check](plan.tsv).
The selected names span 61 families, each in float, double and long double.
The input column names a primary input. See EXPR for all types, additional
inputs and output pointers. The source checks a single ordinary value per
name on Linux x86-64, assuming round-to-nearest and gradual underflow.
This cannot cover every exception, rounding case or accuracy guarantee.

## Direct observations

| Experiment | Programs per configuration | GCC 16.2.0 | Clang 23.1.4 | cc | opt | strict opt |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [GNU17 call](runtime-gnu17.tsv) | 183 | 177 | 183 | 158 | 158 | 158 |
| [C17 pedantic call](runtime-c17.tsv) | 183 | 177 | 183 | 158 | 158 | 158 |
| [GNU17 type](type-gnu17.tsv) | 183 | 177 | 183 | 160 | 160 | 160 |
| [GNU17 static initializer](initializer-gnu17.tsv) | 171 | 150 | 21 | 9 | 9 | 9 |

The table counts successful observations out of 3,600 commands. All
unsuccessful entries are compile refusals. Every linked test returned
zero. The two call modes agree for each compiler on the first eight columns.
The call uses volatile arguments where applicable. NaN uses an empty literal
payload. The type test uses a generic selection or a void type comparison
and emits an object only. For the initializer, constants replace volatile
arguments and the program checks the initialized result. It excludes
frexp, modf, remquo and sincos because those forms write through pointers.

The undefined column lists undefined symbols from the compiled object.
For cc, 153 of the 158 successful runtime probes have one. For opt and
strict opt the count is 155. Only cc emits ceil and floor without an
undefined symbol. Both drivers also emit fabs, fabsf and nanf without one.
An empty list cannot by itself identify an instruction or prove folding.
All 158 successful opt and strict opt runtime tests report optimized main.
The nine successful Buster initializers cover fabs, copysign and nan
at all three precisions. No successful initializer has undefined symbols.

[2,928 query observations](queries.tsv) cover C17 and GNU17 hosted and
freestanding. A 2 denotes a missing query operator, 1 affirmative and
0 negative. Answers were stable across these four profiles for each driver.
GCC answers yes to 177 builtin names, Clang to 183 and each Buster driver
to 158, matching their call results name by name. Clang answers yes for
21 constant-evaluation queries, exactly the 21 successful initializers here.
The other compilers lack this query operator. No freestanding linkage is
inferred from a query.

## Gaps and disagreements

* #6876 covers nine missing forms of nexttoward, scalbln and remquo.
  #6877 tracks the two missing modf output widths. #6878 covers three sincos
  calls, #6879 three roundeven calls.
* #6880 covers the six fmaximum_num and fminimum_num calls. Clang accepts
  all six. GCC rejects the explicit builtin spelling at these pins. This
  says nothing about an unprefixed declaration from a C library.
* #6782 covers NaNs. Buster accepts the type and static initializer for
  nan and nanl yet rejects both in ordinary expressions. The passing nanf
  control covers only the empty payload.
* Clang accepts the sincos calls under C17 with pedantic errors even though
  its declaration metadata marks the functions for GNU languages. Treat
  actual call, registration, feature query and target availability separately.

## Reproduce

Use the [pinned tools](../README.md) with ORACLE set to the GCC executable
and NEW to the directory holding both Buster binaries. Work in a fresh
directory containing calls.c and cases.tsv. Run the scripts in Bash.
The first diagnostic is truncated for indexing. Exact statuses, symbol
names, optimized main and source inputs are retained separately.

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
```

```bash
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
                FNR==1{if(row[1]!=173||row[368]!=71)exit 1;next}
                {b=row[2*$1]; c=row[2*$1+1]; if (b!~/^[012]$/||c!~/^[012]$/)exit 1
                 print t "\t" mode "\t" env "\t" $1 "\t" $2 "\t" b "\t" c}
            ' answers cases.tsv >> queries.tsv
        done
    done
done
test "$(wc -l < queries.tsv)" = 2929
awk -F '\t' 'NR>1&&$2=="gnu17" {k=$1" "$3;d[k]+=($6==1);c[k]+=($7==1);w[k]+=($7==2)}END{for(k in d) print k,d[k],c[k],w[k]}' queries.tsv|sort
```
