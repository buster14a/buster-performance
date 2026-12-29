# Scope, captured size and initializer lookup

[PR #6828](https://github.com/buster14a/buster/pull/6828) at
[62181ec8f](https://github.com/buster14a/buster/commit/62181ec8ffbe2f3bdfe6019e2b9940be6d1f7e17)
· [Driver hashes and earlier results](https://github.com/buster14a/buster-performance/tree/f0984e442d/docs/measurements/c-compat-6739-2026-12-29/gates/6763/review-62181ec8f)
· [Failed hosted call graph check](https://github.com/buster14a/buster/actions/runs/52461943902/job/162293128721)

The independent review found gaps outside the earlier controls.
The hosted vector draw reports a self-call in
`wf_c23_auto_stmt_end_cold`. The corrective change must walk statements
iteratively and pass that exact check. The 16 local compiler gates alone
do not establish CI success.

These 200 observations compare GCC 16.2.0, Clang 23.1.4 and both Buster
drivers, including the strict optimizer, on Linux x86-64.
The normal optimizer may fall back.

| Inputs | GCC and Clang | cc | opt | Strict opt |
| --- | --- | --- | --- | --- |
| [Scope](autoscope/results.tsv), GNU23 | 12/12 | 2/12 | 2/12 | 2/12 |
| [Live extents](autoextent/results.tsv), C23 and GNU23 each | 8/8 | 7/8 | 7/8 | 0/8 |
| [Invalid lookup](autoself/results.tsv), GNU23, diagnosed | 12/12 | 7/12 | 2/12 | 2/12 |

* [Scope](autoscope/autoscope.c) cases 7 and 9 pass. Case 9 verifies
  calls, with no inference about the optimizer's internal volatile
  metadata. The other ten programs wrongly diagnose self-reference
  after a completed statement or inside nested declarations.
* [Live extent](autoextent/autoextent.c) case 6 uses `_Atomic auto`.
  Both drivers reject the size of the variably modified type. The
  other qualifier cases pass the ordinary runs. These cases do not
  exhaust all type row and pointer propagation paths.
* [Invalid lookup](autoself/autoself.c) uses an identifier during
  inference after the loop's local declaration has left scope. cc
  accepts 1, 3, 5, 7 and 9. Both optimizer configurations accept
  1 through 10. Only 11 and 12 use an immediately braced loop body.
  This file was only translated, never linked or executed.

## Reproduce

Use the [pinned tools](../README.md) with `NEW` set to the candidate
driver directory. Start with a fresh directory per source.

```bash
TAGS="gcc clang cc opt strict"
MODES="gnu23"
LAST=12
if [[ $SRC == autoextent.c ]];then MODES="c23 gnu23"; LAST=8; fi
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
            if [[ "$compile" = 0 && $SRC == autoself.c ]]; then
                test -s "$obj"
            elif [[ "$compile" = 0 ]]; then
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
