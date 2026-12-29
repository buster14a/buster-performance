# System V AMD64 C17 variadic calls

[Input](varargs.c) · [120 compilations](compile.tsv) ·
[300 linked pairs](runs.tsv) · [Pins and baseline](../../README.md)

Each of the 12 cases was split into caller and callee translation units.
Each side was built by GCC 16.2.0, Clang 23.1.4, buster-cc, buster-opt
and buster-opt with strict optimization. All 120 compilations succeeded,
the optimized functions showed no fallback and all 300 caller/callee
pairs returned zero. C17 with pedantic errors was used throughout.
The original fixture came from DeepSeek job `261229-030112-11e8`.

| Case | What crossed the boundary | Passed |
| ---: | --- | ---: |
| 1 | int, long, unsigned int and double | 25 |
| 2 | More than six integer arguments | 25 |
| 3 | More than eight floating arguments | 25 |
| 4 | Mixed arguments after both register classes fill | 25 |
| 5 | Pairs in registers and on stack | 25 |
| 6 | Three-long structures beside stack scalars | 25 |
| 7 | Union in the integer class and on stack | 25 |
| 8 | Named and variadic x87 long double, stack alignment | 25 |
| 9 | Narrow integer and floating promotions | 25 |
| 10 | Variadic function pointer | 25 |
| 11 | Independent va_copy lists across register exhaustion | 25 |
| 12 | Mixed aggregates, union, x87, narrow and other scalars | 25 |

The program observes values after standard promotions and list
operations. This covers the tested SysV ABI only. C23's one-argument
`va_start` is tracked separately under
[#6768](https://github.com/buster14a/buster/issues/6768).

## Reproduce

Create a fresh `$WORK/va-copy` containing the source, set `BASE`
to the baseline driver directory, `ORACLE` to the GCC executable and
use pinned Clang on PATH.

```bash
set -euo pipefail
cd "$WORK/va-copy"
export LC_ALL=C
printf 'case\tdriver\trole\texit\tdetails\n' > compile.tsv
printf 'case\tcaller\tcallee\tlink\trun\n' > runs.tsv
tags=(gcc clang cc opt strict)
for k in $(seq 1 12); do
    for tag in "${tags[@]}"; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2 -Wall -Wextra -Werror) ;;
            clang) args=(clang -O2 -Wall -Wextra -Werror) ;;
            cc) args=("$BASE/buster-cc") ;;
            opt) args=("$BASE/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$BASE/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for role in caller callee; do
            flags=(-std=c17 -pedantic-errors "-DBUSTER_CASE=$k")
            if test "$role" = caller; then flags+=(-DCALLER); else flags+=(-DCALLEE); fi
            obj=$k.$tag.$role.o
            rc=0
            "${args[@]}" "${flags[@]}" -c varargs.c -o "$obj" > "$obj.log" 2>&1 || rc=$?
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
                    timeout 5 ./pair || run=$?
                fi
            fi
            printf '%s\t%s\t%s\t%s\t%s\n' "$k" "$a" "$b" "$link" "$run" >> runs.tsv
        done
    done
done

```
