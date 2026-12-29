# Arithmetic, function declarators and output pointers

[Host tools and options](../README.md) · [Selector and hash evidence](https://github.com/buster14a/buster-performance/tree/d888a9aa8c/docs/measurements/c-compat-6739-2026-12-29/gates/6740/refresh-0bbee4378).

| Source | Cases and results | Dialects | DeepSeek Flash draft job |
| --- | ---: | --- | --- |
| [cckd23](cckd23/cckd23.c) | [16](cckd23/results.tsv) | c23 gnu23 | 261229-083957-62ba |
| [cfname17](cfname17/cfname17.c) | [16](cfname17/results.tsv) | c17 gnu17 | 261229-083952-54e0 |
| [cmodf](cmodf/cmodf.c) | [16](cmodf/results.tsv) | c17 gnu17 | 261229-083942-8410 |
| [csincos](csincos/csincos.c) | [16](csincos/results.tsv) | gnu17 | 261229-083947-9316 |

## Language and resource header

At [0bbee4378](https://github.com/buster14a/buster/commit/0bbee437848108b0f3b250adde99035ecbfb3c15),
all 160 checked-integer observations passed, including C23 with pedantic
errors and GNU23. The 16 examples check both the overflow flag and stored
value of `ckd_add`, `ckd_sub` and `ckd_mul` with integer widths up to
64 bits. Case 16 also checks one evaluation of each result pointer.
These complement the [15 earlier examples](https://github.com/buster14a/buster-performance/tree/0e0a5fe92b/docs/measurements/c-compat-6739-2026-12-29/gates/6740/review-5dbde77e6/checked).

The function examples cover `__func__`, adjusted array and function
parameters, composite types and promotion in old-style definitions.
The two Buster drivers, strict optimization and GCC 16.2.0 pass 16/16
in both modes. Clang 23.1.4 passes GNU17 and rejects 10–13 for deprecated
non-prototype declarations under C17 with `-pedantic-errors`.
See [160 observations](cfname17/results.tsv).

## Library output pointers

At [5752ce0ab](https://github.com/buster14a/buster/commit/5752ce0abef52f8c0fc373474ddd4a66a6db0702)
with [these hashes](hashes.txt), both reference compilers pass 16/16
modf cases per mode and 16/16 GNU17 sincos cases.

* [#6877](https://github.com/buster14a/buster/issues/6877). Both normal
  drivers pass modf cases 3, 4, 8 and 11. These use double. Strict
  optimization passes 3 and 8 only. Cases 4 and 11 also depend on
  signbit lowering. Track the float and long double output types and
  retest all widths, including negative zero and the pointer increment.
* [#6878](https://github.com/buster14a/buster/issues/6878). All Buster
  configurations reject every sincos example. Clang as well as GCC
  accepts all three GNU spellings. The test uses distinct outputs.
  Check single evaluation of inputs and outputs, precision and order
  when the calls are implemented.

## Reproduction

From a fresh directory for each source set SRC to its filename, MODES to
the dialects in the table, NEW to the given build and ORACLE to GCC 16.2.0
with the pinned Clang on PATH. The first example sets up cckd23.
Run the same loop using `clang -no-pie "$obj" -lm -o sample` for cmodf
and csincos.

```bash
SRC=cckd23.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c23 gnu23"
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
