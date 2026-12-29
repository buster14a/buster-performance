# Arithmetic controls for GNU extended assembly

[Source](asm_control.c) · [120 results](results.tsv) ·
[Reduced cases](reduced.c) · [30 results](reduced.tsv)

All programs are ordinary unsigned arithmetic or empty templates using
x86-64 register operands. The template for case 9 only computes an
integer expression. All 12 controls passed on GCC 16.2.0 and Clang
23.1.4 in both C17 with pedantic errors and GNU17. In both modes
buster-cc, buster-opt and the strict optimizer at
[ddd68523f](../../README.md) passed only 7 and 12. The other ten cases
gave unsupported inline assembly diagnostics. These are valid inputs.
A diagnostic alone gives no credit for implementation.

| Case | Template and operands | Buster |
| ---: | --- | --- |
| 1 | addl with read/write register and cc | refused |
| 2 | subq with wraparound | refused |
| 3 | addl with tied input | refused |
| 4 | addq with named operands | refused |
| 5 | subl with i constraint | refused |
| 6 | movl and subl with early clobber | refused |
| 7 | Empty volatile template with read/write operand | passed |
| 8 | Escaped register, newlines and clobbers | refused |
| 9 | leaq with named inputs and scaled index | refused |
| 10 | movl and addl with n constraint | refused |
| 11 | Early clobber and semicolon separator | refused |
| 12 | Empty template with a matching constraint | passed |

The three smaller cases correspond to
[#6801](https://github.com/buster14a/buster/issues/6801),
[#6802](https://github.com/buster14a/buster/issues/6802) and
[#6803](https://github.com/buster14a/buster/issues/6803), respectively.
Both references accepted all three in both modes and returned zero.
All three Buster configurations refused all three in both modes.
The original fixture came from DeepSeek job `261229-024732-dd74`.

## Reproduce

Run in a fresh directory with `NEW` holding the [baseline](../../README.md)
drivers, `ORACLE` holding the GCC path and pinned Clang on PATH.
Run again separately with `SRC=reduced.c` and `LAST=3`, saving results.tsv
as reduced.tsv.

```bash
SRC=asm_control.c
LAST=12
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
```
