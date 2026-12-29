# GNU C language controls at ddd68523f

[Independent cases](gnu.c) · [200 compile, link and execution results](results.tsv)
· [Source and toolchain](../../README.md)

Each cell lists **ISO C17 with pedantic errors / GNU17**. A pass means
the driver produced code that ran successfully. In the first position
it can indicate a missing diagnostic. A refusal of a valid extension
leaves implementation work open. A fallback means a successful run
where the listing reports O0. Strict optimization forbids fallback.

| Case | Construct | GCC | Clang | buster-cc | buster-opt -O2 | Strict optimizer |
| ---: | --- | --- | --- | --- | --- | --- |
| 1 | Omitted middle operand and side effects | refused / pass | refused / pass | pass / pass | pass / pass | pass / pass |
| 2 | Statement expression | refused / pass | refused / pass | pass / pass | pass / pass | pass / pass |
| 3 | `__typeof__` without evaluation | pass / pass | pass / pass | pass / pass | pass / pass | pass / pass |
| 4 | `__auto_type` inference | pass / pass | refused / pass | pass / pass | fallback / fallback | refused / refused |
| 5 | Local labels and computed goto | refused / pass | refused / pass | refused / refused | refused / refused | refused / refused |
| 6 | Inclusive `case` range | refused / pass | refused / pass | pass / pass | pass / pass | pass / pass |
| 7 | Range designator | refused / pass | refused / pass | pass / pass | pass / pass | pass / pass |
| 8 | Anonymous structure (C11) | pass / pass | pass / pass | pass / pass | pass / pass | pass / pass |
| 9 | Empty structure layout | refused / pass | refused / pass | pass / pass | pass / pass | pass / pass |
| 10 | Flexible array member (C99) | pass / pass | pass / pass | pass / pass | pass / pass | pass / pass |
| 11 | Zero-length trailing array | refused / pass | refused / pass | pass / pass | pass / pass | pass / pass |
| 12 | Packed and aligned layout | pass / pass | pass / pass | pass / pass | pass / pass | pass / pass |
| 13 | Cast to union by member type | refused / pass | refused / pass | pass / pass | fallback / fallback | refused / refused |
| 14 | Capture-free nested function | refused / pass | refused / refused | refused / refused | refused / refused | refused / refused |
| 15 | `__extension__` suppressing diagnostics | pass / pass | pass / pass | pass / pass | pass / pass | pass / pass |
| 16 | Byte arithmetic on `void *` | refused / pass | refused / pass | pass / pass | pass / pass | pass / pass |
| 17 | Complex component lvalues | refused / pass | refused / pass | pass / pass | fallback / fallback | refused / refused |
| 18 | Variable-length structure member | refused / pass | refused / refused | refused / refused | refused / refused | refused / refused |
| 19 | Block-local label | refused / pass | pass / pass | refused / refused | refused / refused | refused / refused |
| 20 | Label address and computed goto | refused / pass | refused / pass | pass / pass | pass / pass | pass / pass |

Both Buster drivers run 16 of 20 GNU17 cases. The strict optimizer runs
13 of 20. Both references run 18 common GNU17 cases. Only GCC accepts the
nested function and variable-length structure member. A C99 flexible
member is a different construct, tested separately here. GCC accepts
`__auto_type` with pedantic errors while Clang diagnoses it. Their choices
reverse for a block-local label without a computed jump.

The combined dispatch in case 5 fails at `__label__`. The two independent
controls at the end show why this cannot establish a computed-goto failure.
Case 19 needs local labels. Case 20 succeeds without them. ISO mode currently
accepts several extensions silently even where both references diagnose
them, including cases 1, 2, 6, 7, 9, 11, 13, 16, 17 and 20.
See [#6493](https://github.com/buster14a/buster/issues/6493).

DeepSeek job `261229-014645-6ede` supplied cases 1–17. The coordinator
added cases 18–20 and checked the results across all profiles.

## Reproduction

Use the [pinned tools and builds](../../README.md) with the matching files
in a new directory. Set `NEW` to the baseline binaries, `ORACLE` to GCC 16.2.0
and put Clang 23.1.4 on PATH. The final column of each table of raw results
contains the diagnostics and optimizer listings separated by vertical bars.

```bash
SRC=gnu.c
LAST=20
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
