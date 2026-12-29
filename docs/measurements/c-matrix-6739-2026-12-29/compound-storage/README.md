# Storage classes in C23 compound literals

The draft locators are N3096 6.5.2.5 and N3220 6.5.3.6. These are
independent from C23 declarations of named constexpr objects (#6771).
The Buster build is [0bbee4378](https://github.com/buster14a/buster/commit/0bbee437848108b0f3b250adde99035ecbfb3c15)
with [these hashes](../objects/hashes.txt). Every status below is the
same in ISO C23 with pedantic errors and GNU23. The two suites
contain 220 observations in total.

## [Storage and constants](cstatic23/cstatic23.c) · [Results](cstatic23/results.tsv)

* GCC 16.2.0 passes 15 cases. It rejects the array subscript in the
  static assertion in case 13. Keep that case distinct from checks
  on a scalar or a selected member.
* Clang 23.1.4 accepts case 6, an ordinary const compound literal
  with no storage-class specifier, and rejects the remaining syntax.
* Both Buster drivers pass cases 1–4, 6–8 and 11. Case 5 rejects a
  static address initializer. Cases 9 and 10 translate but give
  wrong values after revisiting the same literal. Cases 12–16 are
  refused at the constexpr specifier. Strict opt accepts only case 6.

DeepSeek Flash job `261229-093603-9e4a` prepared the first suite.

## [Repeated evaluation](litlife/litlife.c) · [Results](litlife/results.tsv)

Each case observes the address on the Linux x86-64 target, reads the
current object, and increments it on each of three iterations. Exit
bit 1 indicates an incorrect initial value, bit 2 an address change
and bit 4 a lost update. The test only dereferences the object of
the current iteration.

| Forms | GCC | Clang | cc | opt | Strict opt |
| --- | --- | --- | --- | --- | --- |
| 1–3, static scalar, array and struct compound literals | 0 | refused | 4 | 4 via fallback | refused |
| 4–6, corresponding named static objects | 0 | 0 | 0 | 0 optimized | 0 optimized |

The address is stable in the three failing forms. A stable address
alone does not demonstrate static duration. Verify initialization
once per object and independence across occurrences in #6910. Check
the constexpr rules separately under #6911.

## Reproduction

Use the [pinned environment](../README.md) with ORACLE set to the
reference GCC, the pinned Clang on PATH and NEW set to the Buster
driver directory. Use a fresh directory per file. Set SRC=litlife.c
and LAST=6 for the second file.

```bash
SRC=cstatic23.c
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
