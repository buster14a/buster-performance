# System V AMD64 calling convention, Linux LP64

[Source pin and build](../../README.md) · [Caller and callee](abi.c) ·
[Declarations](abi.h) · [Compile results and optimizer listings](compile.tsv) ·
[Each link and execution](runs.tsv)

All 60 compilations succeeded. All 150 programs linked and returned zero.
There are six tests, with 25 caller/callee combinations each. Of the 150
programs, 24 use only reference compilers and 126 involve Buster. Count the
two optimizer policies separately. Every function in the strict policy
has an `optimized verified` listing. No optimizer fallback was needed on
these inputs.

| Case | What crosses the boundary | Observation required by `main` |
| --- | --- | --- |
| 1 | Eight `long` arguments, ten `double` arguments in a separate call | Weighted sums −118 and −40.0, including stack arguments |
| 2 | Mixed 16-byte record between scalars, returned by value | Two integers 23 and −1 and a double 19.125 |
| 3 | 24-byte record passed and returned by value | Three longs 17, 43 and 26, with two other arguments intact |
| 4 | Signed and unsigned byte and short parameters and returns | Weighted sum 270755 and correctly extended return values |
| 5 | Array parameters, pointer to row, mutable and const pointers | Sum 390 and the expected two stores visible in the caller |
| 6 | Alternating variadic integers and doubles via `stdarg.h` | Weighted sum −20 |

`gcc` and `clang` use the [inventory pins](../../inventory/README.md).
`cc` is buster-cc, `opt` is buster-opt -O2 with verification and listing,
and `strict` adds --opt-strict. The object producer changes on each side.
Clang always links without PIE. This does not cover vector or long double
calling conventions, packed or over-aligned aggregates, register exhaustion
by mixed records, other linking modes or other targets.

## Reproduce

Use the Clang resource path from the baseline. Set `BASE` to the baseline
binary directory, `ORACLE` to GCC 16.2.0 and `WORK` to an empty scratch
directory. From here in Bash run

```sh
mkdir "$WORK/abi"
cp abi.c abi.h "$WORK/abi/"
set -euo pipefail
cd "$WORK/abi"
export LC_ALL=C
printf 'case\tdriver\trole\texit\tdetails\n' > compile.tsv
printf 'case\tcaller\tcallee\tlink\trun\n' > runs.tsv
tags=(gcc clang cc opt strict)
for k in 1 2 3 4 5 6; do
    for tag in "${tags[@]}"; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2 -Wall -Wextra -Werror -pedantic-errors) ;;
            clang) args=(clang -O2 -Wall -Wextra -Werror -pedantic-errors) ;;
            cc) args=("$BASE/buster-cc") ;;
            opt) args=("$BASE/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$BASE/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for role in caller callee; do
            flags=(-std=c17 "-DBUSTER_CASE=$k")
            if test "$role" = caller; then flags+=(-DBUSTER_CALLER); fi
            obj=$k.$tag.$role.o
            rc=0
            "${args[@]}" "${flags[@]}" -c abi.c -o "$obj" > "$obj.log" 2>&1 || rc=$?
            details=$(tr '\t' ' ' < "$obj.log" | paste -sd '|' -)
            printf '%s\t%s\t%s\t%d\t%s\n' "$k" "$tag" "$role" "$rc" "${details:--}" >> compile.tsv
            if test "$rc" = 0; then test -s "$obj"; else test ! -f "$obj"; fi
        done
    done
    for a in "${tags[@]}"; do
        for b in "${tags[@]}"; do
            link=-
            run=-
            if test -f "$k.$a.caller.o" && test -f "$k.$b.callee.o"; then
                link=0
                clang -no-pie "$k.$a.caller.o" "$k.$b.callee.o" -o pair || link=$?
                if test "$link" = 0; then
                    run=0
                    ./pair || run=$?
                fi
            fi
            printf '%s\t%s\t%s\t%s\t%s\n' "$k" "$a" "$b" "$link" "$run" >> runs.tsv
        done
    done
done
```
