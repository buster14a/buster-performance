# SSE2 packed shifts in emmintrin.h

[Per-name matrix](matrix.tsv) · [640 observations](results.tsv) ·
[320 object scans](lowering.tsv) · [Source](shift.c)

These results apply to the [dword candidate d2b5f3ee1](../../gates/6787/review-d2b5f3ee1)
on Linux x86-64. The table joins each public header name and underlying
builtin with the Clang 23.1.4 signature and ISA, the GCC 16.2.0 type
selector and machine pattern, and function-level evidence. Operand types
and registration sites come from the [pinned inventory](../../inventory).
The last columns record matching shift mnemonics seen anywhere in the
direct GNU17 test object, so local instruction selection needs separate
inspection when several instructions appear.

The set has 16 operations. Eight use an int count and eight use a vector
count. For the latter, the count is the entire unsigned low 64 bits.
The high half must have no effect. Every data lane uses that same count.
The operation shifts left or right, truncating to the lane width.
Arithmetic right shift sign-fills, including for counts at or beyond
the lane width. Other out-of-range counts produce zero. The controls
verify single evaluation, compare each lane with a defined unsigned C
calculation and include the boundaries for all three widths. They include
counts above 32 bits for the vector forms. AVX-512 qword arithmetic right
shift is a separate ISA requirement and outside this SSE2 set.

| Form | GCC | Clang | buster-cc | buster-opt | strict |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1. Direct dynamic call | 16 | 16 | 5 | 5 | 5 |
| 2. Public API dynamic call | 16 | 16 | 5 | 5 | 5 |
| 3. Static vector initialization | 0 | 16 | 3 | 3 | 3 |
| 4. Positive feature query | 16 | 16 | 3 | 3 | 3 |

Counts are per mode. C17 with pedantic errors agrees with GNU17 throughout
these runs. A no answer in form 4 comes from a dedicated preprocessor
check. For the qword scalar counts the calls run but queries are negative
and static initialization fails (#6832). All three dword scalar-count forms
pass (#6787). The three word scalar-count and all eight vector-count
operations still need implementation. Both references support the call
forms. GCC rejects the static initializer even for constant operands.

A [separate header control](cshiftq.c) with [80 results](public.tsv)
uses immediate counts in cases 1 to 8, passing everywhere. Cases 9 to 16
use the distinct vector-count qword interfaces. Only the references pass
those. This is separate from the variable scalar count tests above.

## Reproduction

Set PERF to the [evidence root](../../README.md), NEW to the d2b5f3ee1
driver directory, ORACLE to GCC 16.2.0, with Clang 23.1.4 on PATH.
Run the following in a fresh directory with shift.c.

```bash
SRC=shift.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c17 gnu17"
set -euo pipefail
export LC_ALL=C
printf 'case\tform\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > results.tsv
for k in $(seq 1 "$LAST"); do
    for form in 1 2 3 4; do
    for tag in $TAGS; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for mode in $MODES; do
            flags=("-std=$mode" "-DFORM=$form" "-DBUSTER_CASE=$k")
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$k.$form.$tag.$mode.o
            compile=0
            link=-
            run=-
            "${args[@]}" "${flags[@]}" -c "$SRC" -o "$obj" > "$obj.log" 2>&1 || compile=$?
            if [[ "$compile" = 0 ]]; then
                test -s "$obj"
                link=0
                clang -no-pie "$obj" -o sample 2>> "$obj.log" || link=$?
                if [[ "$link" = 0 ]]; then
                    run=0
                    timeout 5 ./sample || run=$?
                fi
            else
                test ! -f "$obj"
            fi
            details=$(tr '\t' ' ' < "$obj.log" | paste -sd '|' -)
            printf '%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$form" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
done

printf 'case\tform\tdriver\tmode\tundefined\tshift_mnemonics\n' > lowering.tsv
for file in *.o; do
    u=$(nm -u "$file" |awk '{print $NF}'|sort -u|paste -sd , -)
    ins=$(objdump -d --no-show-raw-insn "$file"|awk '$2~/^v?ps(ll|ra|rl)[wdq]$/ {print $2}'|sort -u|paste -sd , -)
    printf '%s\t%s\t%s\n' "$(echo "${file%.o}"|tr . '\t')" "${u:--}" "${ins:--}" >> lowering.tsv
done
set -euo pipefail
export LC_ALL=C
awk '/^#define DIRECT /{d=$3} /^#define PUBLIC /{print ++i,d,$3}' OFS='\t' shift.c > case-ids
awk -F '\t' '
   BEGIN{OFS="\t";print "case","builtin","header_api","clang_signature","isa","clang_source","gcc_type","gcc_pattern","gcc_source","cc_call","cc_header","cc_static","cc_query","opt_call","opt_header","opt_static","opt_query","strict_call","strict_header","strict_static","strict_query","cc_op","opt_op"}
   FILENAME~/clang-BuiltinsX86.tsv$/ {decl[$1]=$3 OFS $4 OFS $2;next}
   FILENAME~/gcc-x86.tsv$/ {gcc[$1]=$3 OFS $6 OFS $2;next}
   FILENAME=="results.tsv" && FNR>1 {
       if ($5!=0) v=($2==4?"no":"refused");else if ($6!=0)v="link error";else if ($7!=0)v="wrong";else v=($2==4?"yes":"pass")
       key=$1 SUBSEP $2 SUBSEP $3
       if((key in done)&&done[key]!=v)error=1
       done[key]=v;next
   }
   FILENAME=="lowering.tsv" && FNR>1 && $2==1 && $4=="gnu17" {ops[$1,$3]=$6;next}
   FILENAME=="case-ids" {
       k=$1
       if(!($2 in decl)||!($2 in gcc))error=1
       printf "%s\t%s\t%s\t%s\t%s", k,$2,$3,decl[$2],gcc[$2]
       for(i=1;i<=3;i++){
           tag=i==1?"cc":(i==2?"opt":"strict")
           for(j=1;j<=4;j++){if(!done[k,j,tag])error=1;printf "\t%s",done[k,j,tag]}
       }
       print "",(ops[k,"cc"]?ops[k,"cc"]:"-"),(ops[k,"opt"]?ops[k,"opt"]:"-")
   }
   END{if(error)exit 1}
' "$PERF/inventory/clang-BuiltinsX86.tsv" "$PERF/inventory/gcc-x86.tsv" results.tsv lowering.tsv case-ids > matrix.tsv
awk -F '\t' 'NF!=23|| (NR>1&&$5!="sse2") {exit 1} END{if(NR!=17)exit 1}' matrix.tsv
```

For the additional header controls use a fresh directory with cshiftq.c
and save the resulting results.tsv as public.tsv.

```bash
SRC=cshiftq.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="gnu17"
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
                clang -no-pie "$obj" -o sample 2>> "$obj.log" || link=$?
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
