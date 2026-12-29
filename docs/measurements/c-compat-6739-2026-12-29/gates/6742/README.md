# Unordered comparisons at 2717ed4dd

[Change for #6742](https://github.com/buster14a/buster/commit/2717ed4dd7fbabbb0c593dda3e81f902a4509f7b)
· [Full local gate](wf_gates.log) · [Binary hashes](binary-sha256.txt) ·
[Values and side effects](results.tsv) · [Floating exceptions](fenv/results.tsv)

All 16 gates passed on a clean export based on `5de6907c3`, including
QEMU and ASan/UBSan. Use the [same build](../6741/README.md) with the
candidate source. The project fixture covers the public math macros,
feature queries, mixed types, conversions, argument diagnostics and
constant initializers. The optimizer fixture checks three additional
binary128 fallbacks. These are still gaps in optimized lowering.

[relation.c](relation.c) runs each predicate at float, double and long
double precision with volatile operands, side effect counters and a
`_Generic` result-type test. Its nine input pairs include signed zeros,
infinities and quiet NaNs. It tests both argument orders. The expected
answer uses ordinary comparisons in a separate function. The initial
control came from DeepSeek job `261229-014649-eb8d`. The coordinator
separated the NaN prerequisite and added the exception tests.

[fenv/exceptions.c](fenv/exceptions.c) clears the exception flags, invokes
each predicate on a quiet NaN in either or both positions, then checks the
value and `FE_INVALID`. It never uses an ordinary NaN comparison to get
the expected result. The programs passed on Linux x86-64 at default
floating-point settings. This result is specific to these builds and inputs.

| Case | Builtin | Value and type | Quiet NaN and invalid flag |
| ---: | --- | ---: | ---: |
| 1 | `__builtin_isgreater` | 30/30 | 15/15 |
| 2 | `__builtin_isgreaterequal` | 30/30 | 15/15 |
| 3 | `__builtin_isless` | 30/30 | 15/15 |
| 4 | `__builtin_islessequal` | 30/30 | 15/15 |
| 5 | `__builtin_islessgreater` | 30/30 | 15/15 |
| 6 | `__builtin_isunordered` | 30/30 | 15/15 |

There were 180 successful value runs across ISO C17 with pedantic errors
and GNU17, and 90 successful exception runs in ISO C17 with pedantic errors.
Each group uses GCC 16.2.0, Clang 23.1.4, buster-cc, buster-opt -O2 and
buster-opt -O2 with fallback forbidden. The strict rows each have a
verified optimized function. These totals exclude the following prerequisite.

The [original control](prerequisites/relation.c) used `__builtin_nan("")`.
Each reference ran 36/36. Each Buster configuration refused 36/36
([diagnostics](prerequisites/results.tsv)). [#6782](https://github.com/buster14a/buster/issues/6782)
tracks ordinary expression support. Both successful controls above use the
x86-64 representation of a binary64 quiet NaN instead. Also outstanding are
integer constant contexts ([#6672](https://github.com/buster14a/buster/issues/6672)),
in-body `__builtin_constant_p` ([#6123](https://github.com/buster14a/buster/issues/6123))
and strict optimization of binary128 and wide atomic operands.

## Additional controls

In fresh directories with the named source, set `NEW` to the candidate
gate output and `ORACLE` to GCC 16.2.0. Use the pinned Clang on PATH.
Run the first block in each directory with a copy of `relation.c` and
the second with `exceptions.c`. The last column records messages and
optimizer listings with vertical bars between lines.

```bash
SRC=relation.c
LAST=6
TAGS="gcc clang cc opt strict"
MODES="c17 gnu17"
set -euo pipefail
export LC_ALL=C
printf 'case\tprecision\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > results.tsv
for k in $(seq 1 "$LAST"); do
    for prec in 1 2 3; do
    for tag in $TAGS; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for mode in $MODES; do
            flags=("-std=$mode" "-DBUSTER_CASE=$k" "-DBUSTER_PRECISION=$prec")
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$k.$prec.$tag.$mode.o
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
            printf '%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$prec" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
done
```

```bash
SRC=exceptions.c
LAST=6
TAGS="gcc clang cc opt strict"
MODES="c17"
set -euo pipefail
export LC_ALL=C
printf 'case\tprecision\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > results.tsv
for k in $(seq 1 "$LAST"); do
    for prec in 1 2 3; do
    for tag in $TAGS; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for mode in $MODES; do
            flags=("-std=$mode" "-DBUSTER_CASE=$k" "-DBUSTER_PRECISION=$prec")
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$k.$prec.$tag.$mode.o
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
            printf '%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$prec" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
done
```
