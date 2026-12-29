# Further GNU17 value and type controls

[Selector 5dbde77e6](../../gates/6740/review-5dbde77e6/README.md)
on Linux x86-64. These are 64 additional controls, each compiled with
GCC 16.2.0, Clang 23.1.4, buster-cc, buster-opt with O2 and the same
optimizer under strict verification. Each reference passes all 64
programs. A refused translation gives no implementation credit.

| Control set | cc | opt | strict | Remaining work |
| --- | ---: | ---: | ---: | --- |
| [Half precision](chalf/chalf.c) · [results](chalf/results.tsv) | 0/16 | 0/16 | 0/16 | #6814. Check sizes, rounding at ties, conversion and calls |
| [Block labels](clabel/clabel.c) · [results](clabel/results.tsv) | 0/16 | 0/16 | 0/16 | #6779. Check local scope, shadowing and macros |
| [Integer register arithmetic](casm/casm.c) · [results](casm/results.tsv) | 0/16 | 0/16 | 0/16 | #6801. Check read/write outputs, tied, immediate and register arguments |
| [Quiet NaNs](cnan/cnan.c) · [results](cnan/results.tsv) | 3/16 | 3/16 | 3/16 | #6782. Preserve quiet bit, constructor type and payload through initializer and ordinary expression paths |

The three Buster configurations refuse every half, label and register
arithmetic case. For quiet NaNs, cases 6, 9 and 10 pass. Cases 7 and 8
run but return a wrong result for ordinary float expressions with
decimal or hexadecimal payload. The remaining eleven are refused.
This set checks the Linux x86-64 representation used by the references.
The payload spelling and encoding are implementation-dependent.
No test compares the high padding bits of an x87 long double.

## Reproduction

Use a fresh directory per source, with the corresponding name in SRC.
Set NEW to the [selector build](../../gates/6740/review-5dbde77e6),
ORACLE to the GCC binary and put Clang on PATH. Use one of chalf.c,
clabel.c, casm.c or cnan.c. These observations are specific to GNU17.

```bash
SRC=cnan.c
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
