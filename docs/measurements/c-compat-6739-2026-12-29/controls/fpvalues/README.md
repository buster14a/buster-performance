# Floating constants at ddd68523f

[Initializer source](fp-init.c) · [60 initializer results](fixed.tsv) ·
[Expression and type source](fp.c) · [120 results](results.tsv) ·
[Builds](../../README.md) · [#5565](https://github.com/buster14a/buster/issues/5565)

Each pair lists **file-scope initializer / block expression and type** under
GNU17. Both GCC 16.2.0 and Clang 23.1.4 passed all cases. Buster passes nine
file-scope initializers and four block cases in each column. A separate
run of the file-scope initializer **with** a block-scope `_Generic` on
the same builtin in [results.tsv](results.tsv) shows why the expression
needs an independent test. Those rows are marked `static`. Their statuses
match the block column.

| Case | Call | Required result type | buster-cc | buster-opt -O2 | Strict optimizer |
| ---: | --- | --- | --- | --- | --- |
| 1 | `__builtin_nanf("")` | `float` | pass / pass | pass / pass | pass / pass |
| 2 | `__builtin_nan("")` | `double` | pass / refused | pass / refused | pass / refused |
| 3 | `__builtin_nanl("")` | `long double` | pass / refused | pass / refused | pass / refused |
| 4 | `__builtin_inff()` | `float` | pass / pass | pass / pass | pass / pass |
| 5 | `__builtin_inf()` | `double` | pass / pass | pass / pass | pass / pass |
| 6 | `__builtin_infl()` | `long double` | pass / refused | pass / refused | pass / refused |
| 7 | `__builtin_huge_valf()` | `float` | pass / refused | pass / refused | pass / refused |
| 8 | `__builtin_huge_val()` | `double` | pass / pass | pass / pass | pass / pass |
| 9 | `__builtin_huge_vall()` | `long double` | pass / refused | pass / refused | pass / refused |
| 10 | `__builtin_nansf("")` | `float` | refused / refused | refused / refused | refused / refused |
| 11 | `__builtin_nans("")` | `double` | refused / refused | refused / refused | refused / refused |
| 12 | `__builtin_nansl("")` | `long double` | refused / refused | refused / refused | refused / refused |

An initializer must give a value usable at translation time. For the block
test the expression also has to have the expected type in `_Generic`. The
value controls check self-inequality for NaNs and positive invariance under
doubling for infinity. These controls do not establish payload, signaling
bit, exception status, arbitrary string parsing or all constant-expression
contexts. Verify them separately and compare `__has_builtin` after lowering.

## Reproduction

Use the [pinned tools and builds](../../README.md) with the matching files
in a new directory. Set `NEW` to the baseline binaries, `ORACLE` to GCC 16.2.0
and put Clang 23.1.4 on PATH. The final column of each table of raw results
contains the diagnostics and optimizer listings separated by vertical bars.

```bash
SRC=fp.c
LAST=12
TAGS="gcc clang cc opt strict"
MODES="gnu17"
set -euo pipefail
export LC_ALL=C
printf 'case\tstorage\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > results.tsv
for k in $(seq 1 "$LAST"); do
    for storage in block static; do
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
            if [[ "$storage" == static ]]; then flags+=(-DBUSTER_STATIC); fi
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$k.$storage.$tag.$mode.o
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
            printf '%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$storage" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
done

```

```bash
SRC=fp-init.c
LAST=12
TAGS="gcc clang cc opt strict"
MODES="gnu17"
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > fixed.tsv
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
            flags=(-DBUSTER_STATIC "-std=$mode" "-DBUSTER_CASE=$k")
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=only.$k.$tag.$mode.o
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
            printf '%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> fixed.tsv
        done
    done
done
```
