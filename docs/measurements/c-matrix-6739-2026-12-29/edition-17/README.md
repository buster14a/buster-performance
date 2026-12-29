# Additional C17 language and ABI controls

[Integrated selector at 0bbee4378](https://github.com/buster14a/buster/commit/0bbee437848108b0f3b250adde99035ecbfb3c15)
· [Gate and driver evidence](https://github.com/buster14a/buster-performance/tree/d888a9aa8c/docs/measurements/c-compat-6739-2026-12-29/gates/6740/refresh-0bbee4378) · [Environment](../README.md).

All 64 cases per mode returned zero on each of GCC 16.2.0, Clang 23.1.4,
buster-cc, buster-opt with verification and buster-opt with verification
and fallback disabled. The two modes were C17 with pedantic errors and
GNU17, giving 640 results. These are Linux x86-64 LP64 observations.

| Source | Cases and results | Dialects | DeepSeek Flash draft job |
| --- | ---: | --- | --- |
| [caddr17](caddr17/caddr17.c) | [16](caddr17/results.tsv) | c17 gnu17 | 261229-082856-f661 |
| [cconv17](cconv17/cconv17.c) | [16](cconv17/results.tsv) | c17 gnu17 | 261229-082900-3143 |
| [cva17](cva17/cva17.c) | [16](cva17/results.tsv) | c17 gnu17 | 261229-082905-1458 |
| [ccontrol17](ccontrol17/ccontrol17.c) | [16](ccontrol17/results.tsv) | c17 gnu17 | 261229-082910-b35d |

* Address constants cover static array and member addresses, one-past
  pointers, function pointer initializers and null pointers.
* Conversion cases check the resulting type in a generic selection and
  computed values for promotions, usual arithmetic conversions, suffixes
  and conditional expressions.
* Variadic calls exercise default promotions, pointers, aggregate and
  long double arguments, copies, restart, forwarding, stack overflow
  arguments and independent cursors. The double sum is returned as
  double. The mixed list names all five trailing arguments.
* Preprocessing cases check line numbers and filenames, date expansion,
  empty arguments, pasting, stringization, indirection and conditional
  inclusion. The line directive tests its own logical filename.

Use the Bash commands below for each source from a fresh directory, with
`SRC` set to the filename, `NEW` to the 0bbee4378 gate output and
`ORACLE` to the pinned GCC. The first assignment selects caddr17.

```bash
SRC=caddr17.c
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
