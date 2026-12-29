# GNU attribute behavior and ELF symbols

[Source](attr_control.c) · [160 outcomes](results.tsv) ·
[90 ELF observations](symbols.tsv) · [Feature queries](../README.md)

At [ddd68523f](../../../README.md), buster-cc and buster-opt with
`-O2 --opt-list --opt-verify` passed 16/16 in each mode. Strict
optimization passed 15/16 in each. The ordinary optimizer used baseline
code for three cleanup functions. The strict optimizer refused case 7.
All 32 Clang 23.1.4 programs passed. GCC 16.2.0 passed all GNU17
programs. With C17 and pedantic errors it diagnosed the implicit
transparent-union argument conversions in case 6.

| Case | Attribute and observation |
| ---: | --- |
| 1 | Packed layout, offsets and reads |
| 2 | Aligned global, local and member, packed plus aligned |
| 3 | Integer mode widths, alignment and value |
| 4 | vector_size layout and arithmetic |
| 5 | Under-aligned vector types |
| 6 | Transparent union passed by pointer members or as union |
| 7 | Cleanup on nested scope exit, break and return |
| 8 | Absent and defined weak symbols |
| 9 | Visibility of callable functions |
| 10 | Object and function alias identity |
| 11 | Used result and unused declarations |
| 12 | may_alias accesses to an aligned byte buffer |
| 13 | Const function arithmetic |
| 14 | Pure function reading changed memory |
| 15 | Constructor order by priority |
| 16 | Noreturn via longjmp |

The ELF observations check that the weak reference is WEAK/UND and the
definition WEAK/FUNC, each visibility matches, and the two pairs of
aliases have the same section and value as their respective definitions.
All ten compiler/profile combinations agreed on these properties.
Runtime calls by themselves cannot prove symbol binding. Cases 11,
13, 14 and 16 provide positive usage examples. They leave misuse
diagnostics and optimization effects open. The fixture started in
DeepSeek job `261229-024727-9d04`.

## Reproduce

Use the [baseline build](../../../README.md) directory as `NEW`, the
GCC 16.2.0 executable as `ORACLE`, Clang 23.1.4 on PATH and a fresh
directory containing the source.

```bash
SRC=attr_control.c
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
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\tmode\tname\ttype\tbinding\tvisibility\tsection\tvalue\n' > symbols.tsv
for k in 8 9 10; do
    for tag in gcc clang cc opt strict; do
        for mode in c17 gnu17; do
            readelf -Ws "$k.$tag.$mode.o" |
                awk -v c="$k" -v d="$tag" -v m="$mode" '
                    BEGIN{OFS="\t"}
                    $8~/^attr_(weak|visibility|alias)_/ {print c,d,m,$8,$4,$5,$6,$7,$2}' |
                sort -k4,4 >> symbols.tsv
        done
    done
done
```
