# Function scope, sequencing and standard headers

[Selector 1b5372a66](https://github.com/buster14a/buster-performance/tree/0bf6024706/docs/measurements/c-matrix-6739-2026-12-29/selector-1b5372a66)
· [Setup and compiler releases](../README.md)

All 128 programs passed with GCC 16.2.0, Clang 23.1.4, buster-cc and
buster-opt in each of two language modes. Strict optimization passes
127/128 in both modes. These results cover 1,280 observations. A
program that succeeds through fallback still needs a separate strict
check.

| Program | Cases | Modes | Original DeepSeek Flash job |
| --- | ---: | --- | --- |
| [cfptr90](cfptr90/cfptr90.c) | [16](cfptr90/results.tsv) | c90 gnu90 | 261229-112035-a8ea |
| [cunion99](cunion99/cunion99.c) | [16](cunion99/results.tsv) | c99 gnu99 | 261229-112040-ad3d |
| [cmblock11](cmblock11/cmblock11.c) | [16](cmblock11/results.tsv) | c11 gnu11 | 261229-112045-c3a8 |
| [cseq17](cseq17/cseq17.c) | [16](cseq17/results.tsv) | c17 gnu17 | 261229-112117-2d2a |
| [cstdarg90](cstdarg90/cstdarg90.c) | [16](cstdarg90/results.tsv) | c90 gnu90 | 261229-112941-5e96 |
| [cstdint99](cstdint99/cstdint99.c) | [16](cstdint99/results.tsv) | c99 gnu99 | 261229-112947-de34 |
| [cstddef11](cstddef11/cstddef11.c) | [16](cstddef11/results.tsv) | c11 gnu11 | 261229-112951-a3dc |
| [cwide95](cwide95/cwide95.c) | [16](cwide95/results.tsv) | iso9899:199409 gnu90 | 261229-113032-948d |

The C90 programs cover function pointers and variadic calls, the
1995 amendment controls wide characters in the initial C locale,
the C99 cases cover unions and integer constant macros, the C11
cases cover conversions in generic selections and stddef.h, and C17
checks sequencing. For the amendment, GNU90 is the comparison mode.

**Optimizer gap.** Case 5 of cfptr90 defines a function, shadows
it with an automatic integer and then declares the function again
in a nested block. The ordinary optimizer falls back and returns the
correct result. Strict optimization rejects the function with
`a local declaration of a function with no earlier one`. This remains
open even though this is a valid C90 program.

**Control correction.** The original cseq17 case 15 initialized each
of two separate integers to zero and post-incremented each once in
a function call. The original expected value for the second was two.
All five configurations returned failure in both modes. The corrected
expectation is one because the increments complete before entering
the callee. The [original source](earlier/cseq17.c) and
[original results](earlier/results.tsv) are preserved separately.
All 150 other rows remained identical. No project gate changed.

## Reproduction

Use a fresh directory per file, NEW set to the two driver binaries,
ORACLE set to the pinned GCC, and SRC to the C filename. Set MODES to
the quoted pair in the table. The output preserves first failures in
the optimizer listing alongside the link and run status.

```bash
LAST=16
TAGS="gcc clang cc opt strict"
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
            if [[ "$mode" != gnu* ]]; then flags+=(-pedantic-errors); fi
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
