# C23 inferred declarations after T2 and second review

[Exact source](https://github.com/buster14a/buster/commit/83e2d1c130b39ecff916de2fb04d50ac2672bd0f)
· [Selector](https://github.com/buster14a/buster-performance/tree/490f0f4fd7/docs/measurements/c-compat-6739-2026-12-29/gates/6740/t2-b42ba9848)
· [16 gates](wf_gates.log) · [Driver hashes](binary-sha256.txt)
· [Previous review](../review-62181ec8f/README.md)
· [Second review cases before the fix](https://github.com/buster14a/buster-performance/tree/f9b140c7d3/docs/measurements/c-matrix-6739-2026-12-29/inference).

All 16 gates passed on Linux x86-64. The call graph and hosted checks
run separately. [Exact module ownership](83e2d1c13-exact.log) retains
the eight findings from the selector. [With the three pending corrections](83e2d1c13-triplet.log)
there are zero findings among 19,908 uses. The [procedure](https://github.com/buster14a/buster-performance/tree/490f0f4fd7/docs/measurements/c-compat-6739-2026-12-29/gates/6740/t2-b42ba9848)
is the same, using this head as the original and the table from
c79797ab1 as the comparison. Verify again on the final integrated head.

## Results

805 observations. The first six suites compile, link and execute valid
programs or record the first failing stage. In the final two suites the
programs are invalid. They are only compiled. Columns for Buster show
numbers of correct results per mode. The ISO mode adds pedantic errors.
Strict optimization here is a separate Buster setting that forbids
fallback, independent of the language dialect.

| Source | Results | Modes | buster-cc | buster-opt | Strict optimization |
|---|---|---|---:|---:|---:|
| [Core](cauto.c) | [160](cauto.tsv) | C23, GNU23 | 16/16 | 16/16 | 16/16 |
| [Scopes](autoscope.c) | [60](autoscope.tsv) | GNU23 | 12/12 | 12/12 | 12/12 |
| [Live extents](autoextent.c) | [80](autoextent.tsv) | C23, GNU23 | 8/8 | 8/8 | 0/8 |
| [Variable-size operands](autovla.c) | [120](autovla.tsv) | C23, GNU23 | 11, 12 of 12 | 11, 12 of 12 | 6, 7 of 12 |
| [GNU forms](autognu.c) | [25](autognu.tsv) | GNU23 | 5/5 | 5/5 | 4/5 |
| [Edition controls](edition.c) | [240](edition.tsv) | C23, GNU23 | 6, 7 of 24 | 6, 7 of 24 | 6, 7 of 24 |
| [Invalid declarators](autonegs.c) | [60](autonegs.tsv) | C23, GNU23 | 6/6 | 6/6 | 6/6 |
| [Self references](autoself.c) | [60](autoself.tsv) | GNU23 | 12/12 | 12/12 | 12/12 |

GCC 16.2.0 and Clang 23.1.4 pass all valid examples here. The refreshed
implementation accepts both previously refused shadowing cases and
evaluates the variable extents for atomic types. No invalid self-reference
compiled in either driver. These results cover the tested constraints
only. A strict optimizer failure is not a correct language diagnostic.
The eight extent cases require fallback. The ISO failure in autovla.c
is case 7, a nested prototype using the ISO spelling of typeof before
[#6859](https://github.com/buster14a/buster/pull/6859) is integrated.
Retest after that combination, the new BSS implementation in
[#6827](https://github.com/buster14a/buster/pull/6827) and the batch
reader in [#6826](https://github.com/buster14a/buster/pull/6826).

## Reproduction

Use the [pinned toolchain](../../../README.md). Copy the chosen source
into a new directory, set SRC to its file name and NEW to the absolute
driver directory. ORACLE is GCC. Put Clang 23.1.4 on PATH. Use the first
loop for valid programs and the second for compile-only diagnoses.

```bash
TAGS="gcc clang cc opt strict"
MODES="c23 gnu23"
case "$SRC" in
    cauto.c) LAST=16 ;;
    autoscope.c) LAST=12; MODES=gnu23 ;;
    autoextent.c) LAST=8 ;;
    autovla.c) LAST=12 ;;
    autognu.c) LAST=5; MODES=gnu23 ;;
    edition.c) LAST=24 ;;
    *) exit 2 ;;
esac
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

```bash
TAGS="gcc clang cc opt strict"
case "$SRC" in
    autonegs.c) LAST=6; MODES="c23 gnu23" ;;
    autoself.c) LAST=12; MODES=gnu23 ;;
    *) exit 2 ;;
esac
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
            else
                test ! -f "$obj"
            fi
            details=$(tr '\t' ' ' < "$obj.log" | paste -sd '|' -)
            printf '%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
```
