# Preprocessor controls in C17 and GNU17

[Baseline and pins](../../README.md) · [16 cases](pp_vendor.c) ·
[160 results](results.tsv) · [5 reduced cases](pp_small.c) · [50 results](small.tsv)

Each case was compiled and, on success, linked and run separately. The two
Buster drivers and the strict optimizer agreed on the statuses below.
A pass here only covers what the program checks. C17 uses pedantic errors.
The ISO column records the outcome with **that flag**. Acceptance of an
extension can itself reveal a missing diagnostic.

| Case | Observable | GCC 16.2.0 C17 / GNU17 | Clang 23.1.4 C17 / GNU17 | Buster ddd68523f C17 / GNU17 |
| ---: | --- | --- | --- | --- |
| 1 | Named variadic macro, omitted | refused / pass | refused / pass | pass / pass |
| 2 | Named variadic macro, explicitly empty | refused / pass | refused / pass | pass / pass |
| 3 | Comma pasting, omitted vs empty vs present | refused / pass | refused / pass | wrong / wrong |
| 4 | `__VA_OPT__`, including argument expanding to nothing | refused / pass | refused / pass | pass / pass |
| 5 | `_Pragma` pack through a macro and a second expansion | pass / pass | pass / pass | pass / pass |
| 6 | `__COUNTER__` in a condition, rescan, pasted name | pass / pass | refused / pass | pass / pass |
| 7 | Direct `__has_include`, found and absent | pass / pass | pass / pass | pass / pass |
| 8 | Quoted, angled, constructed and absent include names | pass / pass | pass / pass | pass / pass |
| 9 | Two builtin names and one absent name | pass / pass | pass / pass | pass / pass |
| 10 | Positive unused and deprecated attribute queries and an absent name | pass / pass | pass / pass | pass / pass |
| 11 | C attribute queries with minimum dates | pass / pass | pass / pass | refused / refused |
| 12 | `__BASE_FILE__` suffix | pass / pass | pass / pass | pass / pass |
| 13 | `__FILE_NAME__` basename | pass / pass | pass / pass | refused / refused |
| 14 | `__INCLUDE_LEVEL__` at top level | pass / pass | pass / pass | refused / refused |
| 15 | Statement expression under `__extension__` | pass / pass | pass / pass | pass / pass |
| 16 | `__is_identifier` for a name and keywords | refused / refused | pass / pass | refused / refused |

GCC reports `202311` for `__has_attribute(deprecated)`, Clang reports 1.
The feature test uses positivity. Clang diagnoses `__COUNTER__` as a C2y
extension under the C17 flags. GCC accepts it. This is separate from
testing experimental mode selection. Neither reference accepts case 4
under these ISO flags. Its omission of an argument is also an extension
before C23, so the result does not isolate `__VA_OPT__` alone.

The small cases isolate four issues in GNU17. In order, they check
the spaces in `"7, 8, 9"` ([#6799](https://github.com/buster14a/buster/issues/6799)),
timestamp length, primary include depth, basename
([#6798](https://github.com/buster14a/buster/issues/6798)), then the
Clang keyword test ([#6800](https://github.com/buster14a/buster/issues/6800)).
The first four passed GCC and Clang, the fifth passed only Clang.
Both Buster drivers refused all five. For the C attribute query see
[#6773](https://github.com/buster14a/buster/issues/6773) and for the diagnostic
machinery see [#6493](https://github.com/buster14a/buster/issues/6493).

## Reproduce

Use the [baseline build](../../README.md) directory as `NEW` and GCC 16.2.0
as `ORACLE`. Use Clang 23.1.4 on PATH. Start in a fresh directory with
both C files. For the reduced run use a second clean directory, replace
`SRC` with `pp_small.c` and `LAST` with 5, and save results.tsv as small.tsv.

```bash
SRC=pp_vendor.c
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
