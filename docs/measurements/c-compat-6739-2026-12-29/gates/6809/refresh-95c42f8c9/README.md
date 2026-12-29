# Pack labels interleaved with STDC pragmas

[95c42f8c9](https://github.com/buster14a/buster/commit/95c42f8c925e2ebc09573c3a783e6ce87c162088)
· [16 gates](wf_gates.log) · [Hashes](binary-sha256.txt) · [#6848](https://github.com/buster14a/buster/pull/6848).

The merge through 7bceb3c6e retains the STDC branch and uses the actual
STDC tag in the pack field checks. A named stack operation is handled
only in the pack branch.

## Observations

The three [prior series](../README.md) total 440 candidate tuples,
one per combination of program, mode and driver. The earlier total of
600 also included 160 [selector baseline](../cpack/selector.tsv)
observations. The latest candidate repeats the 440 and ten additional
unmatched-pop checks, 450 total. The separate diagnostic integration
on the prior head is excluded. No program was dropped.

| Series | Rows | Result per Buster configuration and mode |
| --- | ---: | --- |
| [Labelled layouts](cpack/results.tsv) | 160 | 16/16 |
| [Pragmas](pragmas/results.tsv) | 120 | 9/12, cases outside this scope under #6810 and #6811 |
| [Macro save and restore](cmacros/results.tsv) | 160 | 10/16, with the pragma operator still tracked separately |
| [Unmatched label](policies.tsv) | 10 | Both drivers agree with Clang. GCC warns and pops. |
| [STDC interleaving](packenv/results.tsv) | 80 | 8/8, including strict opt, also GCC and Clang |

The first three tables match the case, driver, dialect and exit statuses
from [68395ab1f](../review-68395ab1f/README.md). The unmatched policy
table matches byte for byte. The new [interleaving cases](packenv/packenv.c)
combine named pack frames, direct and macro pragmas, FENV_ACCESS and
FP_CONTRACT with layout assertions. In all cases a half-ULP addition
rounds up under FE_UPWARD and back to 1 under FE_DOWNWARD. They cover
an inline definition and an ordinary function.

[The exact module check](95c42f8c9-exact.log) reports seven issues
inherited from the parent. [The comparison](95c42f8c9-combined.log)
with the #6883 and #6894 table fixes reports zero. The [T2 base](https://github.com/buster14a/buster-performance/tree/7f3bda72b7/docs/measurements/c-matrix-6739-2026-12-29/modules/6908)
also requires #6909. No timing here.

## Reproduction

Use the [prior recipe](../README.md) and [unmatched policy recipe](../unmatched/README.md)
with NEW set to this build. For the last series use a fresh directory
with packenv.c, the pinned GCC as ORACLE and Clang first on PATH.

```bash
SRC=packenv.c
LAST=8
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
                clang -no-pie "$obj" -lm -o sample 2>> "$obj.log" || link=$?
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
