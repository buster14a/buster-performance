# Arithmetic builtin calls

[5752ce0ab](https://github.com/buster14a/buster/commit/5752ce0abef52f8c0fc373474ddd4a66a6db0702)
· [Driver hashes](hashes.txt) · [Environment and primary index](../README.md).

Across seven suites there are 112 independent translation units and
1,120 observations. In C17 with pedantic errors and GNU17, GCC 16.2.0
and Clang 23.1.4 pass all 448 reference executions. Buster refuses
all 672 translations across its two drivers and strict optimization.
No rejected call counts as an implemented operation. Multi-call tests
can stop at the first missing name. Consult the diagnostic column
before assigning evidence to an individual spelling.

| Source | Cases and results | Modes | Initial fixture by |
| --- | --- | --- | --- |
| [intmath](intmath/intmath.c) | [16](intmath/results.tsv) | c17 gnu17 | coordinator |
| [cexp10](cexp10/cexp10.c) | [16](cexp10/results.tsv) | c17 gnu17 | 261229-091257-11db |
| [cpowi](cpowi/cpowi.c) | [16](cpowi/results.tsv) | c17 gnu17 | 261229-091302-c411 |
| [covflow17](covflow17/covflow17.c) | [16](covflow17/results.tsv) | c17 gnu17 | 261229-092305-a197 |
| [ccarry17](ccarry17/ccarry17.c) | [16](ccarry17/results.tsv) | c17 gnu17 | 261229-092310-8650 |
| [cstdcg17](cstdcg17/cstdcg17.c) | [16](cstdcg17/results.tsv) | c17 gnu17 | 261229-092315-ea52 |
| [crotg17](crotg17/crotg17.c) | [16](crotg17/results.tsv) | c17 gnu17 | 261229-092321-7c64 |

The direct calls exercise 46 names. These are compiler builtins, so a
public header macro with a different expansion can behave differently.

| Work item | intmath cases | Separate suite | Required behavior |
| --- | --- | --- | --- |
| #6896 | 1–3 | cexp10 | Three exp10 precisions, finite ranges, input conversion, side effects, libm |
| #6897 | 4–6 | cpowi | Three integer exponent variants, negative powers, INT_MIN, type and evaluation count |
| #6898 | 7–9 | covflow17 | Eighteen typed add, subtract and multiply forms including the stored low part on overflow |
| #6899 | 10–11 | ccarry17 | Six carry and borrow forms, including multiword chains |
| #6900 | 12–14 | cstdcg17 | Fourteen unsigned bit operations, zero and full width boundaries |
| #6901 | 15–16 | crotg17 | Both rotations with nonnegative counts, result type, width reduction, single evaluation |

The fixture IDs identify DeepSeek Flash drafts. Coordinator changes
include comparing successive powers against exponents 2, 5 and 9 in
cpowi case 13, using unsigned rotation operands and making the exp10
interval checks reject NaNs. Results here use those checked sources.

## Reproduction

Use a fresh directory per suite with its linked source. Set NEW to
the directory containing the two drivers, ORACLE to the pinned GCC
and put the pinned Clang on PATH. Set SRC to the corresponding basename.
The first three suites link libm. For the other four omit `-lm`.

```bash
SRC=intmath.c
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
