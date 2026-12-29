# Scalar sign counts after the vector argument correction

[Candidate](https://github.com/buster14a/buster/commit/489b8a12843158a02dd02461ec233bd8d92bf77b) ·
[16 passing gates](wf_gates.log) · [Binary hashes](binary-sha256.txt) ·
[90 scalar observations](results.tsv) · [Query runs](query-runs.tsv) ·
[Query differences](changes.tsv)

The [original procedure](../README.md) with this new candidate
produces a byte-identical scalar table. Both ordinary drivers and strict
optimization pass expression and file-scope initialization. All three
still reject these static assertions in C17 and GNU17. In a separate
[local combination](../../../integration/bits/README.md) with the
shared constant reader, the assertions pass. The three sign counts
are the only added names in the 8,491-name query experiment.

## Vector and scalar boundary

[Control](vector/vector.c) · [75 observations](vector/results.tsv)

Each of the three variants was tested with five configurations in GNU17.
Forms 1 and 2 supply an equal-width or a wider vector directly, form 3
uses an equal-width vector inside `sizeof`, and form 4 passes a vector
literal to a file-scope initializer. All 60 invalid translations produced
a diagnostic and left no object. The 15 explicit equal-width casts in
form 5 compiled, linked and returned zero for three inputs each. Only
this last form was linked or run.

Use a fresh directory with vector.c, the original toolchain and
`NEW` set to the revised binary directory.

```bash
set -euo pipefail
export LC_ALL=C
printf 'case\tform\tdriver\tcompile\tobject\tlink\trun\tdiagnostic\n' > results.tsv
for k in 1 2 3; do
    for form in 1 2 3 4 5; do
        for tag in gcc clang cc opt strict; do
            case "$tag" in
                gcc) args=("$ORACLE" -O2) ;;
                clang) args=(clang -O2) ;;
                cc) args=("$NEW/buster-cc") ;;
                opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
                strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
            esac
            obj=$k.$form.$tag.o
            compile=0
            link=-
            run=-
            present=no
            "${args[@]}" -std=gnu17 -DBUSTER_CASE="$k" -DFORM="$form" -c vector.c -o "$obj" > "$obj.log" 2>&1 || compile=$?
            if test -s "$obj"; then present=yes; fi
            if test "$form" = 5 && test "$compile" = 0; then
                link=0
                clang -no-pie "$obj" -o sample 2>> "$obj.log" || link=$?
                if test "$link" = 0; then
                    run=0
                    timeout 5 ./sample || run=$?
                fi
            fi
            msg=$(tr '\t' ' ' < "$obj.log" | paste -sd '|' -)
            printf '%d\t%d\t%s\t%d\t%s\t%s\t%s\t%s\n' "$k" "$form" "$tag" "$compile" "$present" "$link" "$run" "${msg:--}" >> results.tsv
        done
    done
done
wc -l results.tsv
```
