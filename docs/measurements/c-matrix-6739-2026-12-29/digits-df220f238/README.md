# Digit separators in macros on the T2 selector

[Revision df220f238](https://github.com/buster14a/buster/commit/df220f2387e14bdef2cbf623148f361a31d219a7)
· [PR #6874](https://github.com/buster14a/buster/pull/6874)
· [Selector](https://github.com/buster14a/buster-performance/tree/490f0f4fd7/docs/measurements/c-compat-6739-2026-12-29/gates/6740/t2-b42ba9848)
· [Earlier macro results](https://github.com/buster14a/buster-performance/tree/66c0309713/docs/measurements/c-matrix-6739-2026-12-29/review-c23)

The baseline and the revision use the identical macro sources. In
Linux x86-64 C23 and GNU23 each ordinary driver and the strict optimizer
now agrees with GCC 16.2.0 and Clang 23.1.4 in the 16 valid and six
invalid review cases. Earlier both drivers rejected cases 1–6 and
16, produced the wrong strings in 7–11, and accepted all six malformed
definitions. The table keeps rejection tests separate from successful
translation and execution.

| Input | Observation count | Result on df220f238 |
| --- | ---: | --- |
| [Stringization, splices and quotes](cmreview.c) | [160](cmreview.tsv) | All return zero |
| [Malformed # and ##](cmhashneg.c) | [60](cmhashneg.tsv) | All diagnosed during translation |
| [Integer, floating and macro cases](cdigit.c) | [160](cdigit.tsv) | All return zero |
| [Isolated translation cases](translation/) | [480](translation/results.tsv) | Earlier modes and C23 agree with both references as appropriate |
| [Whole edition comparison](edition.c) | [240](edition.tsv) | GCC and Clang 24/24. Buster 6/24 in ISO C23 and 7/24 in GNU23 in each configuration. Case 10 passes throughout. |

The translation-only inputs and all 480 exit classifications match the
[earlier record](https://github.com/buster14a/buster-performance/tree/4c25542a59/docs/measurements/c-compat-6739-2026-12-29/gates/6766).
The earlier record gives the original job identifiers for the focused
cases. No diagnostic-only input was linked or run. The two C17 modes
are controls for the treatment of separators before C23.

[Build and full gate log](wf_gates.log) · [Executable digests](binary-sha256.txt).
The unmodified [module check](df220f238-exact.log) still reports eight
inherited findings. The [combined table](df220f238-triplet.log) from
#6883, #6894 and #6909 reports zero with the same 19,879 uses.
Repeat after #6826 integration. No timing is attributed to this revision.

## Reproduction

Use the pinned paths in the [matrix introduction](../README.md) and
the checked executables above as `$NEW`. Use a separate directory for
each file. For cdigit, cmreview, cmhashneg and edition use the
corresponding base name plus .c as SRC, LAST of 16, 16, 6 or 24, and
`MODES="c23 gnu23"`. The six cmhashneg cases use only the compilation
portion. Omit diagnostic padding at end of line in the TSV.

```bash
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

For the 24 isolated inputs, work in a copy of translation and run

```bash
SRC=digits.c
LAST=24
TAGS="gcc clang cc opt strict"
MODES="c17 gnu17 c23 gnu23"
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
            "${args[@]}" "${flags[@]}" -c "$k.c" -o "$obj" > "$obj.log" 2>&1 || compile=$?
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
sed -i 's/[[:blank:]]\+$//' results.tsv
```
