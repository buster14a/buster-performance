# Integer builtin controls on Linux x86-64

[All 315 outcomes](results.tsv) · [Inputs and expected values](bit.c) ·
[Build at ddd68523f](../../README.md) · [Reference compilers](../../inventory/README.md)

Each result is a separate translation. `type` tests the expression type with
`_Generic`. `fold` asks whether the result of a constant invocation can be used
in a file-scope static assertion. That is a stronger requirement than ordinary
optimizer folding. `runtime` observes a volatile argument, verifies the effect
of a single increment, and compares an expected result on each of three inputs.
The clz and ctz inputs are all nonzero.

| Successful cases out of 21 | Type | Static assertion | Runtime |
| --- | ---: | ---: | ---: |
| GCC 16.2.0 | 21 | 21 | 21 |
| Clang 23.1.4 | 21 | 21 | 21 |
| buster-cc | 18 | 0 | 18 |
| buster-opt -O2 | 18 | 0 | 18 |
| buster-opt -O2, strict optimization | 18 | 0 | 18 |

Both Buster drivers reject `__builtin_clrsb`, `__builtin_clrsbl` and
`__builtin_clrsbll` in the runtime and type checks. Track those in
[#6757](https://github.com/buster14a/buster/issues/6757). Each other builtin
compiled and executed even under strict optimization. The static assertion
failures include both unrecognized names and rejections as nonconstant.
Recheck them on the new integer constant expression reader
[#6672](https://github.com/buster14a/buster/pull/6672). The tables distinguish
compile, link and process exit codes. A dash means no such step was run or
there was no diagnostic or listing.

## Reproduce

Use the baseline binaries in `BASE` and the GCC 16 executable in `ORACLE`.
In a clean scratch directory containing `bit.c`, use Bash.

```sh
set -euo pipefail
export LC_ALL=C
printf 'case\tbuiltin\tdriver\ttest\tcompile\tlink\trun\tdetails\n' > results.tsv
for k in {1..21}; do
    name=$(awk -v key="FIXTURE_$k" '$2==key {split($0,a,", "); print a[4]}' bit.c)
    test -n "$name"
    for tag in gcc clang cc opt strict; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2 -Wall -Wextra -Werror -pedantic-errors) ;;
            clang) args=(clang -O2 -Wall -Wextra -Werror -pedantic-errors) ;;
            cc) args=("$BASE/buster-cc") ;;
            opt) args=("$BASE/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$BASE/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for test in type fold runtime; do
            flags=(-std=c17 "-DBUSTER_CASE=$k")
            if [[ "$test" != runtime ]]; then flags+=("-DBUSTER_${test^^}"); fi
            obj=$k.$tag.$test.o
            compile=0
            link=-
            run=-
            "${args[@]}" "${flags[@]}" -c bit.c -o "$obj" > "$obj.log" 2>&1 || compile=$?
            if [[ "$compile" = 0 ]]; then
                test -s "$obj"
                if [[ "$test" = runtime ]]; then
                    link=0
                    clang -no-pie "$obj" -o sample 2>> "$obj.log" || link=$?
                    if [[ "$link" = 0 ]]; then
                        run=0
                        ./sample || run=$?
                    fi
                fi
            else
                test ! -f "$obj"
            fi
            details=$(tr '\t' ' ' < "$obj.log" | paste -sd '|' -)
            printf '%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$name" "$tag" "$test" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
```
